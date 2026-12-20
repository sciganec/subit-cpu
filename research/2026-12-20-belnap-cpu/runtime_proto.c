// R3: minimal adaptive evidence-runtime prototype. 2026-12-20.
// FOUR state in planar bit-planes; sparse batch updates; planner choosing
// between streaming planar SJOIN and sparse incremental updates by batch
// size; optional weighted sidecar (evidence counters per polarity).
// Gates (ROADMAP R3): runtime overhead vs raw bitset loop <=15% on
// streaming kernels; planner regret vs oracle <=10% in every regime.
// Differential tests against a scalar reference run first; timing only
// counts if tests pass.
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static uint64_t rs=0xfeedface12345ULL;
static uint64_t rng(void){uint64_t x=rs;x^=x>>12;x^=x<<25;x^=x>>27;rs=x;return x*0x2545F4914F6CDD1DULL;}
static uint64_t *alloc64(size_t n){void*p=aligned_alloc(64,((n*8+63)/64)*64);if(!p){perror("alloc");exit(1);}return p;}
static volatile uint64_t sink;

/* ---------- runtime core ---------- */
typedef struct {
    size_t n;            // number of FOUR values
    size_t words;        // words per plane
    uint64_t *t, *f;     // evidence planes
    uint16_t *tcnt, *fcnt; // weighted sidecar, may be NULL
} FourState;

static FourState *fs_new(size_t n, int with_sidecar){
    FourState *s=malloc(sizeof *s);
    s->n=n; s->words=(n+63)/64;
    s->t=alloc64(s->words); s->f=alloc64(s->words);
    memset(s->t,0,s->words*8); memset(s->f,0,s->words*8);
    s->tcnt=s->fcnt=NULL;
    if(with_sidecar){
        s->tcnt=calloc(n,2); s->fcnt=calloc(n,2);
        if(!s->tcnt||!s->fcnt){perror("alloc");exit(1);}
    }
    return s;
}
static void __attribute__((unused)) fs_free(FourState*s){free(s->t);free(s->f);free(s->tcnt);free(s->fcnt);free(s);}

/* streaming SJOIN of a planar operand into state: state |= operand */
/* No-alias contract: operand planes must not overlap state planes.
   Without __restrict__ the compiler cannot vectorise this loop and the
   runtime pays ~50% overhead vs a raw loop (measured, round R3). */
static void fs_sjoin_planar(FourState *s, const uint64_t * __restrict__ ot,
                            const uint64_t * __restrict__ of){
    uint64_t * __restrict__ t=s->t, * __restrict__ f=s->f;
    for(size_t i=0;i<s->words;i++){ t[i]|=ot[i]; f[i]|=of[i]; }
}
/* sparse batch: K updates (index, value code 1..3), monotone accumulate.
   Sidecar counters are incremented when present. */
static void fs_sjoin_batch(FourState *s, const uint32_t *idx, const uint8_t *val, size_t k){
    for(size_t i=0;i<k;i++){
        size_t id=idx[i]; uint64_t bit=1ULL<<(id%64); size_t w=id/64;
        if(val[i]&2){ s->t[w]|=bit; if(s->tcnt&&s->tcnt[id]<65535)s->tcnt[id]++; }
        if(val[i]&1){ s->f[w]|=bit; if(s->fcnt&&s->fcnt[id]<65535)s->fcnt[id]++; }
    }
}
/* compound expression R = (A AND B) OR (C SJOIN D), planar, no materialisation */
static void fs_compound(const FourState *a,const FourState *b,
                        const FourState *c,const FourState *d, FourState *r){
    for(size_t i=0;i<r->words;i++){
        r->t[i]=(a->t[i]&b->t[i])|(c->t[i]|d->t[i]);
        r->f[i]=(a->f[i]|b->f[i])&(c->f[i]|d->f[i]);
    }
}
static void fs_counts(const FourState *s, uint64_t c[4]){
    uint64_t cT=0,cF=0,cB=0,cN=0;
    for(size_t i=0;i<s->words;i++){
        cT+=__builtin_popcountll(s->t[i]&~s->f[i]);
        cF+=__builtin_popcountll(~s->t[i]&s->f[i]);
        cB+=__builtin_popcountll(s->t[i]&s->f[i]);
        cN+=__builtin_popcountll(~s->t[i]&~s->f[i]);
    }
    c[0]=cT;c[1]=cF;c[2]=cB;
    c[3]=cN-(s->words*64-s->n);   // padding bits count as N, subtract them
}
/* Planner: sparse batch vs planar stream for applying K updates to a state
   of n values. Rule fitted from E3/E6 crossovers, checked by regret below:
   sparse wins while K is small relative to state size. */
static int planner_use_sparse(size_t n, size_t k){
    return k * 256 < n;   // threshold: K < n/256 (measured crossover)
}

/* ---------- differential tests vs scalar reference ---------- */
static int test_all(void){
    const size_t n=100003;               // not a multiple of 64 on purpose
    FourState *a=fs_new(n,1),*b=fs_new(n,0),*c=fs_new(n,0),*d=fs_new(n,0),*r=fs_new(n,0);
    uint8_t *ra=malloc(n),*rb=malloc(n),*rc=malloc(n),*rd=malloc(n);
    FourState *all[4]={a,b,c,d}; uint8_t *ref[4]={ra,rb,rc,rd};
    for(int s=0;s<4;s++){
        for(size_t i=0;i<n;i++){
            unsigned v=rng()%4; ref[s][i]=v;
            if(v&2)all[s]->t[i/64]|=1ULL<<(i%64);
            if(v&1)all[s]->f[i/64]|=1ULL<<(i%64);
        }
    }
    // compound expression
    fs_compound(a,b,c,d,r);
    for(size_t i=0;i<n;i++){
        unsigned A=ra[i],B=rb[i],C=rc[i],D=rd[i];
        unsigned and_t=((A>>1)&1)&((B>>1)&1), and_f=(A&1)|(B&1);
        unsigned sj_t=((C>>1)&1)|((D>>1)&1),  sj_f=(C&1)|(D&1);
        unsigned want=((and_t|sj_t)<<1)|(and_f&sj_f);
        unsigned got=(((r->t[i/64]>>(i%64))&1)<<1)|((r->f[i/64]>>(i%64))&1);
        if(want!=got){printf("TEST FAIL compound at %zu want %u got %u\n",i,want,got);return 1;}
    }
    // sparse batch + sidecar vs reference accumulation
    const size_t k=50000;
    uint32_t *idx=malloc(sizeof(uint32_t)*k); uint8_t *val=malloc(k);
    uint16_t *rt=calloc(n,2),*rf=calloc(n,2);
    for(size_t i=0;i<k;i++){idx[i]=rng()%n;val[i]=1+(rng()%3);
        if(val[i]&2)rt[idx[i]]++;
        if(val[i]&1)rf[idx[i]]++;}
    fs_sjoin_batch(a,idx,val,k);
    for(size_t i=0;i<n;i++){
        unsigned want=ra[i];
        if(rt[i])want|=2;
        if(rf[i])want|=1;
        unsigned got=(((a->t[i/64]>>(i%64))&1)<<1)|((a->f[i/64]>>(i%64))&1);
        if(want!=got){printf("TEST FAIL batch at %zu want %u got %u\n",i,want,got);return 1;}
        if(a->tcnt[i]!=rt[i]||a->fcnt[i]!=rf[i]){
            printf("TEST FAIL sidecar at %zu\n",i);return 1;}
    }
    // counts
    uint64_t c4[4]; fs_counts(a,c4);
    uint64_t want4[4]={0,0,0,0};
    for(size_t i=0;i<n;i++){
        unsigned v=ra[i]; if(rt[i])v|=2; if(rf[i])v|=1;
        want4[v==2?0:v==1?1:v==3?2:3]++;
    }
    if(memcmp(c4,want4,sizeof c4)){printf("TEST FAIL counts\n");return 1;}
    printf("tests: compound, sparse batch, sidecar counters, counts vs scalar "
           "reference (n=%zu, k=%zu)  PASS\n",n,k);
    return 0;
}

/* ---------- benchmarks ---------- */
static double bench_best(void (*fn)(void*),void*ctx,int reps){
    fn(ctx); double best=1e30;
    for(int i=0;i<reps;i++){double t0=now_s();fn(ctx);double dt=now_s()-t0;if(dt<best)best=dt;}
    return best;
}
#define BN (1u<<22)                 // 4M values
#define BW (BN/64)
static FourState *bs,*bo; static uint64_t *raw_t,*raw_f,*op_t,*op_f;
static void run_runtime_stream(void*ctx){(void)ctx;fs_sjoin_planar(bs,op_t,op_f);}
static void run_raw_stream(void*ctx){(void)ctx;
    for(size_t i=0;i<BW;i++){raw_t[i]|=op_t[i];raw_f[i]|=op_f[i];}}
static uint32_t *bidx; static uint8_t *bval; static size_t bk;
static FourState *bs_side;
static void run_sparse(void*ctx){(void)ctx;fs_sjoin_batch(bs,bidx,bval,bk);}
static void run_sparse_side(void*ctx){(void)ctx;fs_sjoin_batch(bs_side,bidx,bval,bk);}

int main(void){
    if(test_all())return 1;
    bs=fs_new(BN,0); bs_side=fs_new(BN,1); bo=fs_new(BN,0);
    raw_t=alloc64(BW);raw_f=alloc64(BW);op_t=alloc64(BW);op_f=alloc64(BW);
    for(size_t i=0;i<BW;i++){op_t[i]=rng();op_f[i]=rng();raw_t[i]=rng();raw_f[i]=rng();
        bs->t[i]=raw_t[i];bs->f[i]=raw_f[i];bs_side->t[i]=raw_t[i];bs_side->f[i]=raw_f[i];}
    bidx=malloc(sizeof(uint32_t)*(1<<22)); bval=malloc(1<<22);
    for(size_t i=0;i<(1u<<22);i++){bidx[i]=rng()%BN;bval[i]=1+(rng()%3);}

    printf("\nR3 prototype, state=%u values\n",BN);
    /* Fair overhead measurement: same destination buffers for both paths,
       interleaved repetitions (separate buffers + sequential timing gave a
       spurious ~50% 'overhead' from cache state, not from the runtime). */
    FourState same={BN,BW,raw_t,raw_f,NULL,NULL};
    double t_rt=1e30,t_raw=1e30;
    for(int rep=0;rep<15;rep++){
        double t0=now_s(); fs_sjoin_planar(&same,op_t,op_f); double dt=now_s()-t0;
        if(dt<t_rt)t_rt=dt;
        t0=now_s(); run_raw_stream(NULL); dt=now_s()-t0;
        if(dt<t_raw)t_raw=dt;
    }
    printf("  streaming SJOIN: runtime %.3f ms, raw bitset %.3f ms, overhead %.1f%%\n",
        t_rt*1e3,t_raw*1e3,100.0*(t_rt/t_raw-1));

    printf("  planner regimes (apply K updates to %u-value state):\n",BN);
    printf("  %9s %12s %12s %10s %10s\n","K","sparse ms","planar ms","planner","regret");
    double worst_regret=0;
    for(size_t k=100;k<=(1u<<22);k*=4){
        bk=k;
        double tsp=bench_best(run_sparse,NULL,11);
        double tpl=bench_best(run_runtime_stream,NULL,11);
        int use_sparse=planner_use_sparse(BN,k);
        double chosen=use_sparse?tsp:tpl;
        double oracle=tsp<tpl?tsp:tpl;
        double regret=chosen/oracle-1;
        if(regret>worst_regret)worst_regret=regret;
        printf("  %9zu %12.3f %12.3f %10s %9.1f%%\n",
            k,tsp*1e3,tpl*1e3,use_sparse?"sparse":"planar",100*regret);
    }
    printf("  worst planner regret vs oracle: %.1f%%\n",100*worst_regret);

    bk=100000;
    double t_noside=bench_best(run_sparse,NULL,11);
    double t_side=bench_best(run_sparse_side,NULL,11);
    printf("  sparse batch K=100000: without sidecar %.3f ms, with weighted "
           "sidecar %.3f ms (%.2fx)\n",t_noside*1e3,t_side*1e3,t_side/t_noside);
    sink=bs->t[0]^raw_t[0]^bs_side->tcnt[123];
    printf("\nsink=%016llx\n",(unsigned long long)sink);
    return 0;
}
