/* Differential/property tests for every public operation (v0.6 gate).
 * Build: gcc -O2 -Wall -Wextra -o tests tests.c subit_four.c
 */
#include "subit_four.h"
#include "subit_prov.h"
#include "subit_ref.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t rs = 0xabcdef0123456789ULL;
static uint64_t rng(void) {
    uint64_t x = rs; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; rs = x;
    return x * 0x2545F4914F6CDD1DULL;
}
static int fails = 0;
char *ref_capture_buf = 0;
static void ref_emit_capture(const char *line, void *ctx) {
    (void)ctx;
    strcat(ref_capture_buf, line);
    strcat(ref_capture_buf, "\n");
}
#define CHECK(cond, name) do { \
    if (!(cond)) { printf("FAIL %s\n", name); fails++; } \
} while (0)

static unsigned ref_and(unsigned a, unsigned b) {
    return ((((a >> 1) & 1) & ((b >> 1) & 1)) << 1) | ((a & 1) | (b & 1));
}
static unsigned ref_or(unsigned a, unsigned b) {
    return ((((a >> 1) & 1) | ((b >> 1) & 1)) << 1) | ((a & 1) & (b & 1));
}

static void step_spread(SfState *s, void *ctx) {
    /* monotone: value i takes SJOIN of i and i-1 (chain propagation) */
    (void)ctx;
    for (size_t i = s->n - 1; i > 0; i--)
        sf_report(s, i, sf_get(s, i - 1));
}

int main(void) {
    const size_t n = 100003; /* not a multiple of 64 */
    SfState *a = sf_new(n, 1), *b = sf_new(n, 0), *r = sf_new(n, 0);
    uint8_t *ra = malloc(n), *rb = malloc(n);
    for (size_t i = 0; i < n; i++) {
        ra[i] = rng() % 4; rb[i] = rng() % 4;
        if (ra[i]) sf_report(a, i, (SfValue)ra[i]);
        if (rb[i]) sf_report(b, i, (SfValue)rb[i]);
    }
    CHECK(sf_validate(a) == 0 && sf_validate(b) == 0, "validate clean");

    struct { const char *name; void (*fn)(const SfState *, const SfState *, SfState *);
             unsigned (*ref)(unsigned, unsigned); } ops[] = {
        {"and", sf_and, ref_and},
        {"or", sf_or, ref_or},
        {"sjoin", sf_sjoin, NULL},   /* ref: a|b */
        {"smeet", sf_smeet, NULL},   /* ref: a&b */
    };
    for (int o = 0; o < 4; o++) {
        ops[o].fn(a, b, r);
        int ok = 1;
        for (size_t i = 0; i < n && ok; i++) {
            unsigned want = ops[o].ref ? ops[o].ref(ra[i], rb[i])
                          : o == 2 ? (unsigned)(ra[i] | rb[i])
                                   : (unsigned)(ra[i] & rb[i]);
            if (sf_get(r, i) != (SfValue)want) ok = 0;
        }
        CHECK(ok, ops[o].name);
    }
    sf_not(a, r);
    int ok = 1;
    for (size_t i = 0; i < n && ok; i++) {
        unsigned want = ((ra[i] & 1) << 1) | ((ra[i] >> 1) & 1);
        if (sf_get(r, i) != (SfValue)want) ok = 0;
    }
    CHECK(ok, "not");

    /* counts + structured report partition */
    SfReport rep;
    sf_report_make(a, 2, &rep);
    CHECK(rep.counts[0] + rep.counts[1] + rep.counts[2] + rep.counts[3] == n,
          "counts partition");
    CHECK(rep.decisions[0] + rep.decisions[1] + rep.decisions[2] +
          rep.decisions[3] == n, "decisions partition");
    CHECK(rep.valid, "report valid");

    /* planner threshold */
    CHECK(sf_planner_use_sparse(1 << 20, 100) == 1, "planner sparse");
    CHECK(sf_planner_use_sparse(1 << 20, 1 << 20) == 0, "planner planar");

    /* atomic publication swaps views */
    SfState *live = sf_new(64, 0), *next = sf_new(64, 0);
    sf_report(live, 0, SF_T);
    sf_report(next, 1, SF_F);
    sf_publish(live, next);
    CHECK(sf_get(live, 1) == SF_F && sf_get(live, 0) == SF_N, "publish");
    CHECK(sf_get(next, 0) == SF_T, "publish old view preserved");

    /* exact fixed point: chain of 1000, seed at 0, spreads right */
    SfState *chain = sf_new(1000, 0);
    sf_report(chain, 0, SF_T);
    int iters = sf_fixed_point(chain, step_spread, NULL, 2000);
    CHECK(iters > 0 && iters <= 1000, "fixed point converges");
    CHECK(sf_get(chain, 999) == SF_T, "fixed point reached end");
    CHECK(sf_validate(chain) == 0, "fixed point valid");

    /* validation catches padding corruption */
    chain->t[chain->words - 1] |= (1ULL << 63);
    if (chain->n % 64) CHECK(sf_validate(chain) & 1, "validate padding");

    /* provenance: merge convergence + retraction + reputation */
    {
        SfLog *l1 = sf_log_new(), *l2 = sf_log_new(), *ref = sf_log_new();
        for (uint64_t id = 0; id < 2000; id++) {
            SfRecord rec = {id, (uint32_t)(rng() % 100),
                            (uint32_t)(rng() % 5), 0,
                            (uint8_t)(1 + rng() % 3)};
            sf_log_add(ref, rec);
            if (id % 2) sf_log_add(l1, rec); else sf_log_add(l2, rec);
            if (id % 7 == 0) { sf_log_retract(ref, id); sf_log_retract(l1, id); }
        }
        /* duplicate add is idempotent */
        SfRecord dup = {0, 0, 0, 0, SF_T};
        CHECK(sf_log_add(ref, dup) == 0, "prov duplicate idempotent");
        /* tombstone before report */
        sf_log_retract(l2, 999999);
        SfRecord late = {999999, 0, 0, 0, SF_T};
        sf_log_add(l2, late);
        CHECK(sf_log_active(l2) == sf_log_records(l2) - 1,
              "prov tombstone before report");
        sf_log_merge(l1, l2);
        sf_log_merge(l2, l1);
        SfState *s1 = sf_new(100, 1), *sref = sf_new(100, 1);
        sf_log_derive(l1, s1);
        sf_log_derive(ref, sref);
        uint64_t c1[4], cref[4];
        sf_counts(s1, c1); sf_counts(sref, cref);
        /* l1 has one extra tombstoned record, views must match */
        CHECK(!memcmp(c1, cref, sizeof c1), "prov merge convergence");
        CHECK(sf_validate(s1) == 0, "prov derived valid");
        /* reputation: source 0 always right, source 1 always wrong */
        SfLog *lr = sf_log_new();
        int8_t truth[100];
        for (int i = 0; i < 100; i++) truth[i] = i % 2;
        for (uint64_t id = 0; id < 100; id++) {
            SfRecord good = {10000 + id, (uint32_t)id, 0, 0,
                             (uint8_t)(truth[id] ? SF_T : SF_F)};
            SfRecord bad = {20000 + id, (uint32_t)id, 1, 0,
                            (uint8_t)(truth[id] ? SF_F : SF_T)};
            sf_log_add(lr, good); sf_log_add(lr, bad);
        }
        double w[2] = {0, 0};
        CHECK(sf_log_reputation(lr, truth, 100, w, 2) == 2,
              "prov reputation sources");
        CHECK(w[0] > 2.0 && w[1] < -2.0, "prov reputation signs");
        sf_log_free(l1); sf_log_free(l2); sf_log_free(ref); sf_log_free(lr);
        sf_free(s1); sf_free(sref);
    }

    /* reference interpreter differential vs library */
    {
        static char captured[8192];
        captured[0] = 0;
        /* build a random program and the library equivalent */
        const size_t m = 500;
        SfState *R[3];
        for (int r = 0; r < 3; r++) R[r] = sf_new(m, 1);
        char prog[65536]; size_t off = 0;
        off += snprintf(prog + off, sizeof prog - off, "STATE %zu\n", m);
        const char *vn[4] = {"N", "F", "T", "B"};
        for (int k = 0; k < 800; k++) {
            int r = rng() % 2, i = rng() % m, v = 1 + rng() % 3;
            off += snprintf(prog + off, sizeof prog - off,
                            "REPORT %d %d %s\n", r, i, vn[v]);
            sf_report(R[r], i, (SfValue)v);
        }
        const char *ops[4] = {"AND", "OR", "SJOIN", "SMEET"};
        int o = rng() % 4;
        off += snprintf(prog + off, sizeof prog - off, "%s 2 0 1\n", ops[o]);
        if (o == 0) sf_and(R[0], R[1], R[2]);
        else if (o == 1) sf_or(R[0], R[1], R[2]);
        else if (o == 2) sf_sjoin(R[0], R[1], R[2]);
        else sf_smeet(R[0], R[1], R[2]);
        off += snprintf(prog + off, sizeof prog - off,
                        "COUNTS 2\nDECIDE 0 7 2\nDECIDE 2 7 0\n");
        char err[64] = {0};
        ref_capture_buf = captured;
        int rc = sf_ref_run(prog, ref_emit_capture, 0, err, sizeof err);
        CHECK(rc == 0, "ref runs capture");
        uint64_t c[4]; sf_counts(R[2], c);
        char want[128];
        snprintf(want, sizeof want, "COUNTS 2 %llu %llu %llu %llu",
                 (unsigned long long)c[0], (unsigned long long)c[1],
                 (unsigned long long)c[2], (unsigned long long)c[3]);
        CHECK(strstr(captured, want) != NULL, "ref counts match library");
        const char *dn[4] = {"ACT_T", "ACT_F", "ESCALATE", "ASK_MORE"};
        snprintf(want, sizeof want, "DECIDE 0 7 %s", dn[sf_decide(R[0], 7, 2)]);
        CHECK(strstr(captured, want) != NULL, "ref decide match library");
        /* error reporting */
        rc = sf_ref_run("STATE 10\nBOGUS 1\n", 0, 0, err, sizeof err);
        CHECK(rc == 2, "ref error line");
        for (int r = 0; r < 3; r++) sf_free(R[r]);
    }

    printf(fails ? "TESTS FAIL (%d)\n" : "TESTS PASS\n", fails);
    return fails != 0;
}
