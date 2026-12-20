/* SUBIT-CPU provenance subsystem (v0.5 design, C API).
 *
 * Reports are immutable records; retraction is a tombstone record,
 * never a mutation. A replica log is a set of report records plus a
 * set of tombstone ids; merge is set union (commutative, associative,
 * idempotent), so replicas converge without coordination once every
 * record has reached at least one replica (property-tested in
 * research/2026-12-20-belnap-cpu/retraction_v05.py).
 *
 * The FOUR state and reputation counters are derived views over
 * active (non-tombstoned) reports. Provenance is therefore never
 * inferred from the FOUR value; it is read from the log.
 */
#ifndef SUBIT_PROV_H
#define SUBIT_PROV_H

#include "subit_four.h"

typedef struct {
    uint64_t id;        /* globally unique report id (caller-assigned) */
    uint32_t prop;      /* proposition index */
    uint32_t source;    /* source id */
    uint32_t epoch;     /* caller epoch/version */
    uint8_t value;      /* SfValue code 1..3 */
} SfRecord;

typedef struct SfLog SfLog;

SfLog *sf_log_new(void);
void sf_log_free(SfLog *log);

/* Add a report record. Duplicate ids are ignored (idempotent);
   returns 1 if added, 0 if already present. */
int sf_log_add(SfLog *log, SfRecord rec);
/* Retract a report by id (tombstone). Retracting an unknown id is
   recorded anyway, so tombstones can arrive before their report.
   Returns 1 if newly tombstoned. */
int sf_log_retract(SfLog *log, uint64_t report_id);
/* Merge src into dst (set union). Returns records+tombstones added. */
size_t sf_log_merge(SfLog *dst, const SfLog *src);

size_t sf_log_records(const SfLog *log);
size_t sf_log_tombstones(const SfLog *log);
size_t sf_log_active(const SfLog *log);

/* Derived view: clear `state` and accumulate all active reports.
   State must have a sidecar if counters are wanted. */
void sf_log_derive(const SfLog *log, SfState *state);

/* Reputation: per-source correct/total over resolved propositions.
   truth[prop] is 1 if the proposition is true, 0 if false, -1 if
   unresolved (skipped). Fills weights[source] = log(p/(1-p)) with
   Laplace smoothing, clamped to [-4, 4]; sources beyond n_sources
   are ignored. Returns number of sources with at least one
   resolved report. */
size_t sf_log_reputation(const SfLog *log, const int8_t *truth,
                         size_t n_props, double *weights,
                         size_t n_sources);

#endif
