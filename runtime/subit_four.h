/* SUBIT-CPU evidence runtime, v0.3 prototype library.
 *
 * FOUR (Belnap) state as the external contract, weighted sidecar as
 * internal precision, planar/sparse/worklist backends chosen by a planner.
 * Direction selected by research/2026-12-20-belnap-cpu (roadmap R9):
 * this is a software runtime on binary hardware, not a native FOUR CPU.
 *
 * Value codes: N=0 (no evidence), F=1 (negative), T=2 (positive),
 * B=3 (both). A value is the pair (t,f); code = (t<<1)|f.
 *
 * No-alias contract: operand planes passed to streaming kernels must not
 * overlap destination planes (restrict). Measured in R3: without it the
 * compiler cannot vectorise and the runtime pays for nothing.
 */
#ifndef SUBIT_FOUR_H
#define SUBIT_FOUR_H

#include <stddef.h>
#include <stdint.h>

typedef enum { SF_N = 0, SF_F = 1, SF_T = 2, SF_B = 3 } SfValue;

typedef struct {
    size_t n;              /* number of FOUR values */
    size_t words;          /* uint64 words per plane */
    uint64_t *t, *f;       /* evidence planes */
    uint16_t *tcnt, *fcnt; /* weighted sidecar, NULL if disabled */
} SfState;

SfState *sf_new(size_t n, int with_sidecar);
void sf_free(SfState *s);
void sf_clear(SfState *s);

SfValue sf_get(const SfState *s, size_t i);
/* Monotone accumulation of one report: state[i] = SJOIN(state[i], v).
   Sidecar counters increment when present. */
void sf_report(SfState *s, size_t i, SfValue v);

/* Sparse batch of reports (idx[k], val[k]). */
void sf_sjoin_batch(SfState *s, const uint32_t *idx, const uint8_t *val,
                    size_t k);
/* Streaming planar SJOIN: s |= operand planes. */
void sf_sjoin_planar(SfState *s, const uint64_t *restrict ot,
                     const uint64_t *restrict of);
/* Whole-state binary ops into r (r may not alias a or b). */
void sf_and(const SfState *a, const SfState *b, SfState *r);
void sf_or(const SfState *a, const SfState *b, SfState *r);
void sf_sjoin(const SfState *a, const SfState *b, SfState *r);
void sf_smeet(const SfState *a, const SfState *b, SfState *r);
void sf_not(const SfState *a, SfState *r);

/* Counts in order T, F, B, N. */
void sf_counts(const SfState *s, uint64_t c[4]);

/* Planner: apply k sparse updates to an n-value state sparsely, or build
   a planar operand and stream it? Threshold measured in R3/E6. */
int sf_planner_use_sparse(size_t n, size_t k);

/* Decision routing (R5): what to do with one value.
   ACT_T / ACT_F: evidence is one-sided enough.
   ESCALATE: B, conflicting evidence needs a resolver.
   ASK_MORE: N, no evidence yet, request more.
   With sidecar counts, |tcnt-fcnt| >= margin acts even under conflict
   (sidecar mode); without sidecar this is pure FOUR routing. */
typedef enum { SF_ACT_T, SF_ACT_F, SF_ESCALATE, SF_ASK_MORE } SfDecision;
SfDecision sf_decide(const SfState *s, size_t i, int sidecar_margin);

#endif
