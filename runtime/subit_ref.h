/* SUBIT-CPU reference interpreter (v0.6 contract).
 *
 * A deliberately naive scalar interpreter: registers are byte arrays,
 * every operation is computed element by element from the (t,f)
 * definitions. It exists as the independent semantic reference for
 * differential testing of the optimised library, not for speed.
 *
 * Program text, one instruction per line, '#' comments:
 *   STATE n            declare proposition count (first, once)
 *   REPORT r i v       register r, proposition i, value N|F|T|B
 *   AND|OR|SJOIN|SMEET d a b
 *   NOT d a
 *   CLEAR r
 *   COUNTS r           emit "COUNTS r T F B N"
 *   DECIDE r i margin  emit "DECIDE r i ACT_T|ACT_F|ESCALATE|ASK_MORE"
 * Registers 0..7, created empty by STATE. Sidecar counters are tracked
 * per register from REPORT instructions (for DECIDE margin).
 */
#ifndef SUBIT_REF_H
#define SUBIT_REF_H

#include <stddef.h>

typedef void (*SfRefEmit)(const char *line, void *ctx);

/* Execute program text. Returns 0 on success, else the 1-based line
   number of the first error; err receives a short message. */
int sf_ref_run(const char *program, SfRefEmit emit, void *ctx,
               char *err, size_t err_cap);

#endif
