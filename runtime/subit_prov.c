#include "subit_prov.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Open-addressing hash set keyed by report id; records stored inline,
   tombstones as a second id set. Prototype-grade, not tuned. */
typedef struct {
    uint64_t *keys;
    SfRecord *vals;   /* NULL for tombstone set */
    uint8_t *used;
    size_t cap, len;
} IdSet;

struct SfLog {
    IdSet reports;
    IdSet tombs;
};

static uint64_t hash64(uint64_t x) {
    x ^= x >> 33; x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL;
    return x ^ (x >> 33);
}
static void set_init(IdSet *s, int with_vals) {
    s->cap = 1024; s->len = 0;
    s->keys = malloc(s->cap * sizeof(uint64_t));
    s->used = calloc(s->cap, 1);
    s->vals = with_vals ? malloc(s->cap * sizeof(SfRecord)) : NULL;
    if (!s->keys || !s->used || (with_vals && !s->vals)) abort();
}
static void set_grow(IdSet *s) {
    IdSet n;
    n.cap = s->cap * 2; n.len = 0;
    n.keys = malloc(n.cap * sizeof(uint64_t));
    n.used = calloc(n.cap, 1);
    n.vals = s->vals ? malloc(n.cap * sizeof(SfRecord)) : NULL;
    if (!n.keys || !n.used || (s->vals && !n.vals)) abort();
    for (size_t i = 0; i < s->cap; i++) {
        if (!s->used[i]) continue;
        size_t h = hash64(s->keys[i]) & (n.cap - 1);
        while (n.used[h]) h = (h + 1) & (n.cap - 1);
        n.used[h] = 1; n.keys[h] = s->keys[i];
        if (n.vals) n.vals[h] = s->vals[i];
        n.len++;
    }
    free(s->keys); free(s->used); free(s->vals);
    *s = n;
}
/* Returns 1 if inserted. */
static int set_put(IdSet *s, uint64_t key, const SfRecord *val) {
    if ((s->len + 1) * 10 > s->cap * 7) set_grow(s);
    size_t h = hash64(key) & (s->cap - 1);
    while (s->used[h]) {
        if (s->keys[h] == key) return 0;
        h = (h + 1) & (s->cap - 1);
    }
    s->used[h] = 1; s->keys[h] = key;
    if (s->vals && val) s->vals[h] = *val;
    s->len++;
    return 1;
}
static int set_has(const IdSet *s, uint64_t key) {
    size_t h = hash64(key) & (s->cap - 1);
    while (s->used[h]) {
        if (s->keys[h] == key) return 1;
        h = (h + 1) & (s->cap - 1);
    }
    return 0;
}

SfLog *sf_log_new(void) {
    SfLog *log = malloc(sizeof *log);
    if (!log) abort();
    set_init(&log->reports, 1);
    set_init(&log->tombs, 0);
    return log;
}
void sf_log_free(SfLog *log) {
    if (!log) return;
    free(log->reports.keys); free(log->reports.used); free(log->reports.vals);
    free(log->tombs.keys); free(log->tombs.used);
    free(log);
}
int sf_log_add(SfLog *log, SfRecord rec) {
    return set_put(&log->reports, rec.id, &rec);
}
int sf_log_retract(SfLog *log, uint64_t report_id) {
    return set_put(&log->tombs, report_id, NULL);
}
size_t sf_log_merge(SfLog *dst, const SfLog *src) {
    size_t added = 0;
    for (size_t i = 0; i < src->reports.cap; i++)
        if (src->reports.used[i])
            added += set_put(&dst->reports, src->reports.keys[i],
                             &src->reports.vals[i]);
    for (size_t i = 0; i < src->tombs.cap; i++)
        if (src->tombs.used[i])
            added += set_put(&dst->tombs, src->tombs.keys[i], NULL);
    return added;
}
size_t sf_log_records(const SfLog *log) { return log->reports.len; }
size_t sf_log_tombstones(const SfLog *log) { return log->tombs.len; }
size_t sf_log_active(const SfLog *log) {
    size_t n = 0;
    for (size_t i = 0; i < log->reports.cap; i++)
        if (log->reports.used[i] && !set_has(&log->tombs, log->reports.keys[i]))
            n++;
    return n;
}
void sf_log_derive(const SfLog *log, SfState *state) {
    sf_clear(state);
    for (size_t i = 0; i < log->reports.cap; i++) {
        if (!log->reports.used[i]) continue;
        if (set_has(&log->tombs, log->reports.keys[i])) continue;
        SfRecord *r = &log->reports.vals[i];
        if (r->prop < state->n) sf_report(state, r->prop, (SfValue)r->value);
    }
}
size_t sf_log_reputation(const SfLog *lg, const int8_t *truth,
                         size_t n_props, double *weights, size_t n_sources) {
    uint64_t *ok = calloc(n_sources, sizeof(uint64_t));
    uint64_t *tot = calloc(n_sources, sizeof(uint64_t));
    if (!ok || !tot) abort();
    for (size_t i = 0; i < lg->reports.cap; i++) {
        if (!lg->reports.used[i]) continue;
        if (set_has(&lg->tombs, lg->reports.keys[i])) continue;
        SfRecord *r = &lg->reports.vals[i];
        if (r->prop >= n_props || r->source >= n_sources) continue;
        int8_t tr = truth[r->prop];
        if (tr < 0) continue;
        /* A report is correct if its polarity matches truth:
           T-report on true prop, F-report on false prop. B reports
           count as half-correct via tot only. */
        tot[r->source]++;
        if ((tr == 1 && r->value == SF_T) || (tr == 0 && r->value == SF_F))
            ok[r->source]++;
    }
    size_t seen = 0;
    for (size_t s = 0; s < n_sources; s++) {
        if (!tot[s]) { weights[s] = 0.0; continue; }
        seen++;
        double p = (ok[s] + 2.0) / (tot[s] + 4.0);
        double w = log(p / (1.0 - p));
        weights[s] = w < -4.0 ? -4.0 : w > 4.0 ? 4.0 : w;
    }
    free(ok); free(tot);
    return seen;
}
