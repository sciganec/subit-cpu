#include "subit_four.h"

#include <stdlib.h>
#include <string.h>

static uint64_t *alloc64(size_t words) {
    void *p = aligned_alloc(64, ((words * 8 + 63) / 64) * 64);
    if (!p) abort();
    return p;
}

SfState *sf_new(size_t n, int with_sidecar) {
    SfState *s = malloc(sizeof *s);
    if (!s) abort();
    s->n = n;
    s->words = (n + 63) / 64;
    s->t = alloc64(s->words);
    s->f = alloc64(s->words);
    s->tcnt = s->fcnt = NULL;
    if (with_sidecar) {
        s->tcnt = calloc(n, sizeof(uint16_t));
        s->fcnt = calloc(n, sizeof(uint16_t));
        if (!s->tcnt || !s->fcnt) abort();
    }
    sf_clear(s);
    return s;
}

void sf_free(SfState *s) {
    if (!s) return;
    free(s->t); free(s->f); free(s->tcnt); free(s->fcnt); free(s);
}

void sf_clear(SfState *s) {
    memset(s->t, 0, s->words * 8);
    memset(s->f, 0, s->words * 8);
    if (s->tcnt) memset(s->tcnt, 0, s->n * sizeof(uint16_t));
    if (s->fcnt) memset(s->fcnt, 0, s->n * sizeof(uint16_t));
}

SfValue sf_get(const SfState *s, size_t i) {
    int t = (s->t[i / 64] >> (i % 64)) & 1;
    int f = (s->f[i / 64] >> (i % 64)) & 1;
    return (SfValue)((t << 1) | f);
}

void sf_report(SfState *s, size_t i, SfValue v) {
    uint64_t bit = 1ULL << (i % 64);
    if (v & 2) {
        s->t[i / 64] |= bit;
        if (s->tcnt && s->tcnt[i] < 65535) s->tcnt[i]++;
    }
    if (v & 1) {
        s->f[i / 64] |= bit;
        if (s->fcnt && s->fcnt[i] < 65535) s->fcnt[i]++;
    }
}

void sf_sjoin_batch(SfState *s, const uint32_t *idx, const uint8_t *val,
                    size_t k) {
    for (size_t i = 0; i < k; i++) sf_report(s, idx[i], (SfValue)val[i]);
}

void sf_sjoin_planar(SfState *s, const uint64_t *restrict ot,
                     const uint64_t *restrict of) {
    uint64_t *restrict t = s->t, *restrict f = s->f;
    for (size_t i = 0; i < s->words; i++) { t[i] |= ot[i]; f[i] |= of[i]; }
}

void sf_and(const SfState *a, const SfState *b, SfState *r) {
    for (size_t i = 0; i < r->words; i++) {
        r->t[i] = a->t[i] & b->t[i];
        r->f[i] = a->f[i] | b->f[i];
    }
}
void sf_or(const SfState *a, const SfState *b, SfState *r) {
    for (size_t i = 0; i < r->words; i++) {
        r->t[i] = a->t[i] | b->t[i];
        r->f[i] = a->f[i] & b->f[i];
    }
}
void sf_sjoin(const SfState *a, const SfState *b, SfState *r) {
    for (size_t i = 0; i < r->words; i++) {
        r->t[i] = a->t[i] | b->t[i];
        r->f[i] = a->f[i] | b->f[i];
    }
}
void sf_smeet(const SfState *a, const SfState *b, SfState *r) {
    for (size_t i = 0; i < r->words; i++) {
        r->t[i] = a->t[i] & b->t[i];
        r->f[i] = a->f[i] & b->f[i];
    }
}
void sf_not(const SfState *a, SfState *r) {
    /* NOT swaps channels; copy via temporaries so r may alias a. */
    for (size_t i = 0; i < r->words; i++) {
        uint64_t t = a->t[i], f = a->f[i];
        r->t[i] = f; r->f[i] = t;
    }
}

void sf_counts(const SfState *s, uint64_t c[4]) {
    uint64_t cT = 0, cF = 0, cB = 0, cN = 0;
    for (size_t i = 0; i < s->words; i++) {
        cT += __builtin_popcountll(s->t[i] & ~s->f[i]);
        cF += __builtin_popcountll(~s->t[i] & s->f[i]);
        cB += __builtin_popcountll(s->t[i] & s->f[i]);
        cN += __builtin_popcountll(~s->t[i] & ~s->f[i]);
    }
    c[0] = cT; c[1] = cF; c[2] = cB;
    c[3] = cN - (s->words * 64 - s->n); /* padding bits */
}

int sf_planner_use_sparse(size_t n, size_t k) {
    return k * 256 < n; /* R3 measured crossover: K < n/256 */
}

SfDecision sf_decide(const SfState *s, size_t i, int sidecar_margin) {
    if (s->tcnt && sidecar_margin > 0) {
        int d = (int)s->tcnt[i] - (int)s->fcnt[i];
        if (d >= sidecar_margin) return SF_ACT_T;
        if (-d >= sidecar_margin) return SF_ACT_F;
    }
    switch (sf_get(s, i)) {
        case SF_T: return SF_ACT_T;
        case SF_F: return SF_ACT_F;
        case SF_B: return SF_ESCALATE;
        default:   return SF_ASK_MORE;
    }
}

/* ---- v0.6 contract completion ---- */

int sf_validate(const SfState *s) {
    int bad = 0;
    size_t rem = s->words * 64 - s->n;
    if (rem) {
        uint64_t mask = (~0ULL << (64 - rem));
        if ((s->t[s->words - 1] & mask) || (s->f[s->words - 1] & mask))
            bad |= 1;
    }
    if (s->tcnt) {
        for (size_t i = 0; i < s->n; i++) {
            int tb = (s->t[i / 64] >> (i % 64)) & 1;
            int fb = (s->f[i / 64] >> (i % 64)) & 1;
            if ((s->tcnt[i] > 0) != tb || (s->fcnt[i] > 0) != fb) {
                bad |= 2;
                break;
            }
        }
    }
    return bad;
}

void sf_report_make(const SfState *s, int sidecar_margin, SfReport *out) {
    sf_counts(s, out->counts);
    out->decisions[0] = out->decisions[1] =
        out->decisions[2] = out->decisions[3] = 0;
    for (size_t i = 0; i < s->n; i++)
        out->decisions[sf_decide(s, i, sidecar_margin)]++;
    out->valid = sf_validate(s) == 0;
}

void sf_publish(SfState *live, SfState *next) {
    uint64_t *t = live->t, *f = live->f;
    uint16_t *tc = live->tcnt, *fc = live->fcnt;
    live->t = next->t; live->f = next->f;
    live->tcnt = next->tcnt; live->fcnt = next->fcnt;
    next->t = t; next->f = f; next->tcnt = tc; next->fcnt = fc;
}

int sf_fixed_point(SfState *s, SfStep step, void *ctx, int max_iters) {
    uint64_t *pt = malloc(s->words * 8), *pf = malloc(s->words * 8);
    if (!pt || !pf) abort();
    for (int it = 1; it <= max_iters; it++) {
        memcpy(pt, s->t, s->words * 8);
        memcpy(pf, s->f, s->words * 8);
        step(s, ctx);
        if (!memcmp(pt, s->t, s->words * 8) &&
            !memcmp(pf, s->f, s->words * 8)) {
            free(pt); free(pf);
            return it;
        }
    }
    free(pt); free(pf);
    return -1;
}
