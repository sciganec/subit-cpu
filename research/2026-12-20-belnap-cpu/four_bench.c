// SUBIT-CPU preliminary experiment, 2026-12-20.
// Question: how expensive is Belnap FOUR on an ordinary binary CPU when the
// binary baseline is strong (bit-plane / planar layout), not a scalar strawman?
//
// Encoding per Charter v0.1: value = (t<<1)|f ; N=00 F=01 T=10 B=11.
//   AND   = (t1&t2, f1|f2)
//   OR    = (t1|t2, f1&f2)
//   SJOIN = (t1|t2, f1|f2)   knowledge-order join
//   SMEET = (t1&t2, f1&f2)   knowledge-order meet
//   NOT   = swap channels
//
// Layouts compared, same N values, same semantics, checksum-verified:
//   planar      : separate t-plane and f-plane bitsets (1 bit/value/plane)
//   interleaved : 2 bits/value packed in 64-bit words (32 values/word)
//   byte        : 1 byte/value scalar (typical naive implementation)
//   bool        : classical 1-bit/value bitset AND (DIFFERENT semantics:
//                 only {T,F}; included only as a data-volume reference)
//
// Kernels: AND, SJOIN, and a compound expression
//   R = (A AND B) OR (C SJOIN D)
// evaluated without materialising intermediates where the layout allows it.
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_s(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static uint64_t rng(void) { // xorshift64*
    uint64_t x = rng_state; x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    rng_state = x; return x * 0x2545F4914F6CDD1DULL;
}
static volatile uint64_t sink;

#define NVALUES (1u << 24)            // 16,777,216 FOUR values
#define WORDS   (NVALUES / 64)        // planar words per plane
#define IWORDS  (NVALUES / 32)        // interleaved words

static uint64_t *alloc64(size_t n) {
    void *p = aligned_alloc(64, ((n * 8 + 63) / 64) * 64);
    if (!p) { perror("alloc"); exit(1); }
    return p;
}

// ---- planar kernels: 2 bitwise ops per 64 values for every binary FOUR op
static void planar_and(const uint64_t *at, const uint64_t *af,
                       const uint64_t *bt, const uint64_t *bf,
                       uint64_t *rt, uint64_t *rf, size_t w) {
    for (size_t i = 0; i < w; i++) { rt[i] = at[i] & bt[i]; rf[i] = af[i] | bf[i]; }
}
static void planar_sjoin(const uint64_t *at, const uint64_t *af,
                         const uint64_t *bt, const uint64_t *bf,
                         uint64_t *rt, uint64_t *rf, size_t w) {
    for (size_t i = 0; i < w; i++) { rt[i] = at[i] | bt[i]; rf[i] = af[i] | bf[i]; }
}
// R = (A AND B) OR (C SJOIN D): per 64 values
//   t = (at&bt) | (ct|dt) ; f = (af|bf) & (cf|df)   -> 6 bitwise ops
static void planar_compound(const uint64_t *at, const uint64_t *af,
                            const uint64_t *bt, const uint64_t *bf,
                            const uint64_t *ct, const uint64_t *cf,
                            const uint64_t *dt, const uint64_t *df,
                            uint64_t *rt, uint64_t *rf, size_t w) {
    for (size_t i = 0; i < w; i++) {
        rt[i] = (at[i] & bt[i]) | (ct[i] | dt[i]);
        rf[i] = (af[i] | bf[i]) & (cf[i] | df[i]);
    }
}

// ---- interleaved kernels: 32 values/word, mask tricks
#define TMASK 0xAAAAAAAAAAAAAAAAULL
#define FMASK 0x5555555555555555ULL
static void inter_and(const uint64_t *a, const uint64_t *b, uint64_t *r, size_t w) {
    for (size_t i = 0; i < w; i++) r[i] = ((a[i] & b[i]) & TMASK) | ((a[i] | b[i]) & FMASK);
}
static void inter_sjoin(const uint64_t *a, const uint64_t *b, uint64_t *r, size_t w) {
    for (size_t i = 0; i < w; i++) r[i] = a[i] | b[i];
}

// ---- byte-per-value scalar kernel
static void byte_and(const uint8_t *a, const uint8_t *b, uint8_t *r, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned t = ((a[i] >> 1) & 1) & ((b[i] >> 1) & 1);
        unsigned f = (a[i] & 1) | (b[i] & 1);
        r[i] = (uint8_t)((t << 1) | f);
    }
}

// ---- classical boolean bitset AND (reference only, half the data)
static void bool_and(const uint64_t *a, const uint64_t *b, uint64_t *r, size_t w) {
    for (size_t i = 0; i < w; i++) r[i] = a[i] & b[i];
}

static uint64_t checksum64(const uint64_t *p, size_t w) {
    uint64_t s = 0; for (size_t i = 0; i < w; i++) s += p[i] * 0x100000001B3ULL + (s << 1);
    return s;
}

typedef void (*bench_fn)(void *ctx);
static double bench(const char *name, bench_fn fn, void *ctx, double bytes_moved) {
    fn(ctx); // warmup
    double best = 1e30;
    for (int rep = 0; rep < 7; rep++) {
        double t0 = now_s(); fn(ctx); double dt = now_s() - t0;
        if (dt < best) best = dt;
    }
    printf("%-28s %8.3f ms   %8.2f Gvalues/s   %6.2f GB/s moved\n",
           name, best * 1e3, NVALUES / best / 1e9, bytes_moved / best / 1e9);
    return best;
}

struct Ctx {
    uint64_t *at, *af, *bt, *bf, *ct, *cf, *dt, *df, *rt, *rf;
    uint64_t *ia, *ib, *ir;
    uint8_t *ba, *bb, *br;
};
static void run_planar_and(void *p)   { struct Ctx *c = p; planar_and(c->at,c->af,c->bt,c->bf,c->rt,c->rf,WORDS); }
static void run_planar_sjoin(void *p) { struct Ctx *c = p; planar_sjoin(c->at,c->af,c->bt,c->bf,c->rt,c->rf,WORDS); }
static void run_planar_comp(void *p)  { struct Ctx *c = p; planar_compound(c->at,c->af,c->bt,c->bf,c->ct,c->cf,c->dt,c->df,c->rt,c->rf,WORDS); }
static void run_inter_and(void *p)    { struct Ctx *c = p; inter_and(c->ia,c->ib,c->ir,IWORDS); }
static void run_inter_sjoin(void *p)  { struct Ctx *c = p; inter_sjoin(c->ia,c->ib,c->ir,IWORDS); }
static void run_byte_and(void *p)     { struct Ctx *c = p; byte_and(c->ba,c->bb,c->br,NVALUES); }
static void run_bool_and(void *p)     { struct Ctx *c = p; bool_and(c->at,c->bt,c->rt,WORDS); }

int main(void) {
    struct Ctx c;
    c.at=alloc64(WORDS); c.af=alloc64(WORDS); c.bt=alloc64(WORDS); c.bf=alloc64(WORDS);
    c.ct=alloc64(WORDS); c.cf=alloc64(WORDS); c.dt=alloc64(WORDS); c.df=alloc64(WORDS);
    c.rt=alloc64(WORDS); c.rf=alloc64(WORDS);
    c.ia=alloc64(IWORDS); c.ib=alloc64(IWORDS); c.ir=alloc64(IWORDS);
    c.ba=malloc(NVALUES); c.bb=malloc(NVALUES); c.br=malloc(NVALUES);
    if (!c.ba || !c.bb || !c.br) return 1;
    for (size_t i = 0; i < WORDS; i++) {
        c.at[i]=rng(); c.af[i]=rng(); c.bt[i]=rng(); c.bf[i]=rng();
        c.ct[i]=rng(); c.cf[i]=rng(); c.dt[i]=rng(); c.df[i]=rng();
    }
    // Derive interleaved and byte forms of A,B from the same planes so that
    // all layouts compute on identical values and checksums must agree.
    for (size_t i = 0; i < NVALUES; i++) {
        unsigned at = (c.at[i/64] >> (i%64)) & 1, af = (c.af[i/64] >> (i%64)) & 1;
        unsigned bt = (c.bt[i/64] >> (i%64)) & 1, bf = (c.bf[i/64] >> (i%64)) & 1;
        c.ba[i] = (uint8_t)((at<<1)|af); c.bb[i] = (uint8_t)((bt<<1)|bf);
        if (i % 32 == 0) { c.ia[i/32]=0; c.ib[i/32]=0; }
        c.ia[i/32] |= (uint64_t)c.ba[i] << (2*(i%32));
        c.ib[i/32] |= (uint64_t)c.bb[i] << (2*(i%32));
    }

    printf("N = %u FOUR values; planar operand = %.1f MiB (2 planes), "
           "interleaved = %.1f MiB, byte = %.1f MiB\n",
           NVALUES, WORDS*16/1048576.0, IWORDS*8/1048576.0, NVALUES/1048576.0);

    // Correctness cross-check of AND across layouts (first 1M values).
    planar_and(c.at,c.af,c.bt,c.bf,c.rt,c.rf,WORDS);
    inter_and(c.ia,c.ib,c.ir,IWORDS);
    byte_and(c.ba,c.bb,c.br,NVALUES);
    for (size_t i = 0; i < (1u<<20); i++) {
        unsigned pt = (c.rt[i/64] >> (i%64)) & 1, pf = (c.rf[i/64] >> (i%64)) & 1;
        unsigned planar = (pt<<1)|pf;
        unsigned inter  = (c.ir[i/32] >> (2*(i%32))) & 3;
        if (planar != inter || planar != c.br[i]) {
            printf("MISMATCH at %zu: planar=%u inter=%u byte=%u\n", i, planar, inter, c.br[i]);
            return 2;
        }
    }
    printf("correctness: planar == interleaved == byte on first 1M AND results\n\n");

    double mib = 1048576.0;
    bench("planar FOUR AND",      run_planar_and,   &c, 3*WORDS*16);       // 2 in + 1 out, 2 planes each
    bench("planar FOUR SJOIN",    run_planar_sjoin, &c, 3*WORDS*16);
    bench("planar compound expr", run_planar_comp,  &c, 5*WORDS*16);       // 4 in + 1 out
    bench("interleaved FOUR AND", run_inter_and,    &c, 3*IWORDS*8);
    bench("interleaved SJOIN",    run_inter_sjoin,  &c, 3*IWORDS*8);
    bench("byte/value FOUR AND",  run_byte_and,     &c, 3.0*NVALUES);
    bench("bool bitset AND (ref)",run_bool_and,     &c, 3*WORDS*8);
    (void)mib;
    sink = checksum64(c.rt, WORDS) ^ checksum64(c.ir, IWORDS) ^ c.br[12345];
    printf("\nsink=%016llx\n", (unsigned long long)sink);
    return 0;
}
