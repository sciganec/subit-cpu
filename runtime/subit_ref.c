#include "subit_ref.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NREG 8

typedef struct {
    unsigned char *v;      /* value codes */
    unsigned short *tc, *fc;
} Reg;

static unsigned op_and(unsigned a, unsigned b) {
    return ((((a >> 1) & 1) & ((b >> 1) & 1)) << 1) | ((a & 1) | (b & 1));
}
static unsigned op_or(unsigned a, unsigned b) {
    return ((((a >> 1) & 1) | ((b >> 1) & 1)) << 1) | ((a & 1) & (b & 1));
}
static unsigned op_sjoin(unsigned a, unsigned b) { return a | b; }
static unsigned op_smeet(unsigned a, unsigned b) { return a & b; }
static unsigned op_not(unsigned a) {
    return ((a & 1) << 1) | ((a >> 1) & 1);
}

static int fail(char *err, size_t cap, const char *msg, int line) {
    if (err && cap) snprintf(err, cap, "%s", msg);
    return line;
}

int sf_ref_run(const char *program, SfRefEmit emit, void *ctx,
               char *err, size_t err_cap) {
    Reg regs[NREG];
    memset(regs, 0, sizeof regs);
    size_t n = 0;
    int declared = 0, rc = 0, lineno = 0;
    char *copy = malloc(strlen(program) + 1);
    if (!copy) abort();
    strcpy(copy, program);
    for (char *line = strtok(copy, "\n"); line;
         line = strtok(NULL, "\n")) {
        lineno++;
        char *hash = strchr(line, '#');
        if (hash) *hash = 0;
        char op[16]; int a, b, d; char vs[4];
        if (sscanf(line, " %15s", op) != 1) continue;   /* blank */
        if (!strcmp(op, "STATE")) {
            long nn;
            if (declared || sscanf(line, " %*s %ld", &nn) != 1 || nn <= 0) {
                rc = fail(err, err_cap, "bad STATE", lineno); break;
            }
            n = (size_t)nn; declared = 1;
            for (int r = 0; r < NREG; r++) {
                regs[r].v = calloc(n, 1);
                regs[r].tc = calloc(n, sizeof(unsigned short));
                regs[r].fc = calloc(n, sizeof(unsigned short));
                if (!regs[r].v || !regs[r].tc || !regs[r].fc) abort();
            }
            continue;
        }
        if (!declared) { rc = fail(err, err_cap, "STATE first", lineno); break; }
        if (!strcmp(op, "REPORT")) {
            long i;
            if (sscanf(line, " %*s %d %ld %3s", &a, &i, vs) != 3 ||
                a < 0 || a >= NREG || i < 0 || (size_t)i >= n) {
                rc = fail(err, err_cap, "bad REPORT", lineno); break;
            }
            unsigned v = !strcmp(vs, "T") ? 2 : !strcmp(vs, "F") ? 1
                       : !strcmp(vs, "B") ? 3 : !strcmp(vs, "N") ? 0 : 9;
            if (v == 9) { rc = fail(err, err_cap, "bad value", lineno); break; }
            regs[a].v[i] |= v;
            if ((v & 2) && regs[a].tc[i] < 65535) regs[a].tc[i]++;
            if ((v & 1) && regs[a].fc[i] < 65535) regs[a].fc[i]++;
        } else if (!strcmp(op, "AND") || !strcmp(op, "OR") ||
                   !strcmp(op, "SJOIN") || !strcmp(op, "SMEET")) {
            if (sscanf(line, " %*s %d %d %d", &d, &a, &b) != 3 ||
                d < 0 || d >= NREG || a < 0 || a >= NREG ||
                b < 0 || b >= NREG) {
                rc = fail(err, err_cap, "bad binary op", lineno); break;
            }
            unsigned (*fn)(unsigned, unsigned) =
                !strcmp(op, "AND") ? op_and : !strcmp(op, "OR") ? op_or
                : !strcmp(op, "SJOIN") ? op_sjoin : op_smeet;
            for (size_t i = 0; i < n; i++)
                regs[d].v[i] = fn(regs[a].v[i], regs[b].v[i]);
            memset(regs[d].tc, 0, n * sizeof(unsigned short));
            memset(regs[d].fc, 0, n * sizeof(unsigned short));
            for (size_t i = 0; i < n; i++) {
                if (regs[d].v[i] & 2) regs[d].tc[i] = 1;
                if (regs[d].v[i] & 1) regs[d].fc[i] = 1;
            }
        } else if (!strcmp(op, "NOT")) {
            if (sscanf(line, " %*s %d %d", &d, &a) != 2 ||
                d < 0 || d >= NREG || a < 0 || a >= NREG) {
                rc = fail(err, err_cap, "bad NOT", lineno); break;
            }
            for (size_t i = 0; i < n; i++) {
                regs[d].v[i] = op_not(regs[a].v[i]);
                regs[d].tc[i] = regs[a].fc[i];
                regs[d].fc[i] = regs[a].tc[i];
            }
        } else if (!strcmp(op, "CLEAR")) {
            if (sscanf(line, " %*s %d", &a) != 1 || a < 0 || a >= NREG) {
                rc = fail(err, err_cap, "bad CLEAR", lineno); break;
            }
            memset(regs[a].v, 0, n);
            memset(regs[a].tc, 0, n * sizeof(unsigned short));
            memset(regs[a].fc, 0, n * sizeof(unsigned short));
        } else if (!strcmp(op, "COUNTS")) {
            if (sscanf(line, " %*s %d", &a) != 1 || a < 0 || a >= NREG) {
                rc = fail(err, err_cap, "bad COUNTS", lineno); break;
            }
            long c[4] = {0, 0, 0, 0};   /* T F B N */
            for (size_t i = 0; i < n; i++)
                c[regs[a].v[i] == 2 ? 0 : regs[a].v[i] == 1 ? 1
                  : regs[a].v[i] == 3 ? 2 : 3]++;
            char buf[96];
            snprintf(buf, sizeof buf, "COUNTS %d %ld %ld %ld %ld",
                     a, c[0], c[1], c[2], c[3]);
            if (emit) emit(buf, ctx);
        } else if (!strcmp(op, "DECIDE")) {
            long i; int margin;
            if (sscanf(line, " %*s %d %ld %d", &a, &i, &margin) != 3 ||
                a < 0 || a >= NREG || i < 0 || (size_t)i >= n) {
                rc = fail(err, err_cap, "bad DECIDE", lineno); break;
            }
            const char *dec;
            int diff = (int)regs[a].tc[i] - (int)regs[a].fc[i];
            if (margin > 0 && diff >= margin) dec = "ACT_T";
            else if (margin > 0 && -diff >= margin) dec = "ACT_F";
            else dec = regs[a].v[i] == 2 ? "ACT_T"
                     : regs[a].v[i] == 1 ? "ACT_F"
                     : regs[a].v[i] == 3 ? "ESCALATE" : "ASK_MORE";
            char buf[96];
            snprintf(buf, sizeof buf, "DECIDE %d %ld %s", a, i, dec);
            if (emit) emit(buf, ctx);
        } else {
            rc = fail(err, err_cap, "unknown instruction", lineno); break;
        }
    }
    for (int r = 0; r < NREG; r++) {
        free(regs[r].v); free(regs[r].tc); free(regs[r].fc);
    }
    free(copy);
    return rc;
}
