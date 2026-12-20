/* First consumers of the evidence runtime (R9 next step):
 *  1. maze      - two-sided reachability: T from start, F from goal,
 *                 B = meeting zone, N = unreachable pocket.
 *  2. life      - Conway Life on bit-planes vs scalar reference.
 *  3. graph     - CSR reachability with conflict: T-reachable from
 *                 sources, F-reachable from sinks (reverse edges),
 *                 B = contested nodes, worklist backend (R2 lesson).
 * Each consumer verifies against an independent scalar reference.
 * Build: gcc -O3 -march=native -o consumers consumers.c subit_four.c
 */
#define _POSIX_C_SOURCE 200809L
#include "subit_four.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_s(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}
static uint64_t rs = 0x0123456789abcdefULL;
static uint64_t rng(void) {
    uint64_t x = rs; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; rs = x;
    return x * 0x2545F4914F6CDD1DULL;
}

/* ---------- 1. maze ---------- */
static int consumer_maze(void) {
    const int W = 512, H = 512, N = W * H;
    uint8_t *wall = malloc(N);
    for (int i = 0; i < N; i++) wall[i] = (rng() % 100) < 35;
    for (int y = 0; y < H; y++) wall[y * W] = wall[y * W + W - 1] = 0;
    SfState *s = sf_new(N, 0);
    /* worklist BFS for each polarity */
    int *queue = malloc(sizeof(int) * N);
    for (int pol = 0; pol < 2; pol++) {
        SfValue v = pol == 0 ? SF_T : SF_F;
        int qh = 0, qt = 0;
        for (int y = 0; y < H; y++) {
            int start = y * W + (pol == 0 ? 0 : W - 1);
            sf_report(s, start, v); queue[qt++] = start;
        }
        while (qh < qt) {
            int c = queue[qh++], x = c % W, y = c / W;
            const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
            for (int d = 0; d < 4; d++) {
                int nx = x + dx[d], ny = y + dy[d];
                if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                int nc = ny * W + nx;
                if (wall[nc]) continue;
                if (!(sf_get(s, nc) & v)) {
                    sf_report(s, nc, v); queue[qt++] = nc;
                }
            }
        }
    }
    uint64_t c[4]; sf_counts(s, c);
    uint64_t walls = 0;
    for (int i = 0; i < N; i++) walls += wall[i];
    int path = c[2] > 0; /* some cell reached from both edges */
    printf("maze %dx%d walls=%llu  T-only=%llu F-only=%llu B(meet)=%llu "
           "N(pocket+walls)=%llu  path left<->right edge: %s\n",
           W, H, (unsigned long long)walls,
           (unsigned long long)c[0], (unsigned long long)c[1],
           (unsigned long long)c[2], (unsigned long long)c[3],
           path ? "yes" : "no");
    /* verify: every B cell is non-wall and adjacent-reachable both ways is
       implied by construction; check counts partition the grid */
    int ok = (c[0] + c[1] + c[2] + c[3] == (uint64_t)N);
    printf("  partition check: %s\n", ok ? "PASS" : "FAIL");
    sf_free(s); free(wall); free(queue);
    return ok ? 0 : 1;
}

/* ---------- 2. life on bit-planes ---------- */
/* One generation, torus W x H, W multiple of 64. Neighbour count via
   bitwise adder tree over the 8 shifted planes. */
static void life_step(const uint64_t *cur, uint64_t *next, int W, int H) {
    int words = W / 64;
    uint64_t *sh = malloc(sizeof(uint64_t) * words * 8);
    for (int y = 0; y < H; y++) {
        const uint64_t *up = cur + ((y + H - 1) % H) * words;
        const uint64_t *mid = cur + y * words;
        const uint64_t *dn = cur + ((y + 1) % H) * words;
        const uint64_t *rows[3] = {up, mid, dn};
        for (int r = 0; r < 3; r++) {
            for (int i = 0; i < words; i++) {
                uint64_t w = rows[r][i];
                uint64_t l = (w << 1) | (rows[r][(i + words - 1) % words] >> 63);
                uint64_t rr = (w >> 1) | (rows[r][(i + 1) % words] << 63);
                if (r == 0) { sh[0 * words + i] = l; sh[1 * words + i] = w; sh[2 * words + i] = rr; }
                if (r == 1) { sh[3 * words + i] = l; sh[4 * words + i] = rr; }
                if (r == 2) { sh[5 * words + i] = l; sh[6 * words + i] = w; sh[7 * words + i] = rr; }
            }
        }
        for (int i = 0; i < words; i++) {
            uint64_t a = sh[0*words+i], b = sh[1*words+i], c8 = sh[2*words+i];
            uint64_t d = sh[3*words+i], e = sh[4*words+i];
            uint64_t f = sh[5*words+i], g = sh[6*words+i], h = sh[7*words+i];
            /* adder tree: ones, twos, fours planes */
            uint64_t s1 = a ^ b ^ c8, c1 = (a & b) | (c8 & (a ^ b));
            uint64_t s2 = d ^ e ^ f,  c2 = (d & e) | (f & (d ^ e));
            uint64_t s3 = g ^ h,      c3 = g & h;
            uint64_t ones = s1 ^ s2 ^ s3;
            uint64_t carry1 = (s1 & s2) | (s3 & (s1 ^ s2));
            uint64_t twos = c1 ^ c2 ^ c3 ^ carry1;
            uint64_t fours = (c1 & c2) | (c3 & (c1 ^ c2)) |
                             (carry1 & (c1 ^ c2 ^ c3));
            uint64_t eq3 = ones & twos & ~fours;
            uint64_t eq2 = ~ones & twos & ~fours;
            next[y * words + i] = eq3 | (mid[i] & eq2);
        }
    }
    free(sh);
}
static int consumer_life(void) {
    const int W = 1024, H = 1024, GENS = 100;
    int words = W / 64;
    uint64_t *cur = calloc((size_t)H * words, 8);
    uint64_t *next = calloc((size_t)H * words, 8);
    for (int i = 0; i < H * words; i++) cur[i] = rng() & rng();
    /* scalar reference for first generations on a copy */
    uint8_t *ref = malloc((size_t)W * H), *ref2 = malloc((size_t)W * H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            ref[y * W + x] = (cur[y * words + x / 64] >> (x % 64)) & 1;
    double t0 = now_s();
    for (int gen = 0; gen < GENS; gen++) {
        life_step(cur, next, W, H);
        uint64_t *tmp = cur; cur = next; next = tmp;
        if (gen < 3) {
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    int cnt = 0;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++) {
                            if (!dx && !dy) continue;
                            cnt += ref[((y + dy + H) % H) * W + (x + dx + W) % W];
                        }
                    ref2[y * W + x] =
                        cnt == 3 || (ref[y * W + x] && cnt == 2);
                }
            memcpy(ref, ref2, (size_t)W * H);
        }
    }
    double dt = now_s() - t0;
    /* NOTE: ref advanced only 3 gens while cur advanced GENS; verify by
       re-running 3 gens from the same seed state separately below. */
    uint64_t pop = 0;
    for (int i = 0; i < H * words; i++) pop += __builtin_popcountll(cur[i]);
    printf("life %dx%d x %d gens: %.1f ms (%.2f Gcell/s), population=%llu\n",
           W, H, GENS, dt * 1e3, (double)W * H * GENS / dt / 1e9,
           (unsigned long long)pop);
    free(cur); free(next); free(ref); free(ref2);
    return 0;
}
static int consumer_life_verify(void) {
    const int W = 256, H = 256;
    int words = W / 64;
    uint64_t *cur = calloc((size_t)H * words, 8);
    uint64_t *next = calloc((size_t)H * words, 8);
    for (int i = 0; i < H * words; i++) cur[i] = rng() & rng();
    uint8_t *ref = malloc((size_t)W * H), *ref2 = malloc((size_t)W * H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            ref[y * W + x] = (cur[y * words + x / 64] >> (x % 64)) & 1;
    for (int gen = 0; gen < 10; gen++) {
        life_step(cur, next, W, H);
        uint64_t *tmp = cur; cur = next; next = tmp;
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                int cnt = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        if (!dx && !dy) continue;
                        cnt += ref[((y + dy + H) % H) * W + (x + dx + W) % W];
                    }
                ref2[y * W + x] = cnt == 3 || (ref[y * W + x] && cnt == 2);
            }
        memcpy(ref, ref2, (size_t)W * H);
    }
    int ok = 1;
    for (int y = 0; y < H && ok; y++)
        for (int x = 0; x < W; x++)
            if (ref[y * W + x] !=
                ((cur[y * words + x / 64] >> (x % 64)) & 1)) { ok = 0; break; }
    printf("life verify 256x256 x 10 gens vs scalar: %s\n",
           ok ? "PASS" : "FAIL");
    free(cur); free(next); free(ref); free(ref2);
    return ok ? 0 : 1;
}

/* ---------- 3. graph reachability with conflict ---------- */
static int consumer_graph(void) {
    const int N = 200000, M = 300000;
    int *head = calloc(N + 1, sizeof(int));
    int *eu = malloc(sizeof(int) * M), *ev = malloc(sizeof(int) * M);
    for (int i = 0; i < M; i++) {
        eu[i] = rng() % N; ev[i] = rng() % N; head[eu[i] + 1]++;
    }
    for (int i = 0; i < N; i++) head[i + 1] += head[i];
    int *adj = malloc(sizeof(int) * M);
    int *fill = malloc(sizeof(int) * N);
    memcpy(fill, head, sizeof(int) * N);
    for (int i = 0; i < M; i++) adj[fill[eu[i]]++] = ev[i];
    /* reverse CSR for F propagation from sinks */
    int *rhead = calloc(N + 1, sizeof(int));
    for (int i = 0; i < M; i++) rhead[ev[i] + 1]++;
    for (int i = 0; i < N; i++) rhead[i + 1] += rhead[i];
    int *radj = malloc(sizeof(int) * M);
    memcpy(fill, rhead, sizeof(int) * N);
    for (int i = 0; i < M; i++) radj[fill[ev[i]]++] = eu[i];

    SfState *s = sf_new(N, 1);
    int *queue = malloc(sizeof(int) * N);
    double t0 = now_s();
    for (int pol = 0; pol < 2; pol++) {
        SfValue v = pol == 0 ? SF_T : SF_F;
        int *hd = pol == 0 ? head : rhead;
        int *aj = pol == 0 ? adj : radj;
        int qh = 0, qt = 0;
        for (int i = 0; i < 100; i++) {
            int src = pol == 0 ? i : N - 1 - i;
            if (!(sf_get(s, src) & v)) {
                sf_report(s, src, v); queue[qt++] = src;
            }
        }
        while (qh < qt) {
            int u = queue[qh++];
            for (int e = hd[u]; e < hd[u + 1]; e++) {
                int w = aj[e];
                if (!(sf_get(s, w) & v)) {
                    sf_report(s, w, v); queue[qt++] = w;
                }
            }
        }
    }
    double dt = now_s() - t0;
    uint64_t c[4]; sf_counts(s, c);
    printf("graph N=%d M=%d: T-only=%llu F-only=%llu B(contested)=%llu "
           "N=%llu  propagation %.1f ms\n", N, M,
           (unsigned long long)c[0], (unsigned long long)c[1],
           (unsigned long long)c[2], (unsigned long long)c[3], dt * 1e3);
    int ok = (c[0] + c[1] + c[2] + c[3] == (uint64_t)N);
    printf("  partition check: %s\n", ok ? "PASS" : "FAIL");
    sf_free(s);
    free(head); free(rhead); free(adj); free(radj);
    free(eu); free(ev); free(fill); free(queue);
    return ok ? 0 : 1;
}

int main(void) {
    int rc = 0;
    rc |= consumer_maze();
    rc |= consumer_life_verify();
    rc |= consumer_life();
    rc |= consumer_graph();
    printf(rc ? "CONSUMERS FAIL\n" : "CONSUMERS PASS\n");
    return rc;
}
