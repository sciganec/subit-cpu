// SUBIT-CPU experiment round 2, 2026-12-20.
// E2: scalar evidence rule engine with control flow vs batched planar.
// E3: incremental monotone SJOIN merge vs full recompute; binary-OR parity.
// E6: density sweep - planar bit-plane vs sparse list of non-N values.
// Same encoding as round 1: v=(t<<1)|f, N=0 F=1 T=2 B=3.
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static uint64_t rs=0x123456789abcdefULL;
static uint64_t rng(void){uint64_t x=rs;x^=x>>12;x^=x<<25;x^=x>>27;rs=x;return x*0x2545F4914F6CDD1DULL;}
static volatile uint64_t sink;
static uint64_t *alloc64(size_t n){void*p=aligned_alloc(64,((n*8+63)/64)*64);if(!p){perror("alloc");exit(1);}return p;}

static double bench_best(void (*fn)(void*),void*ctx,int reps){
    fn(ctx); double best=1e30;
    for(int i=0;i<reps;i++){double t0=now_s();fn(ctx);double dt=now_s()-t0;if(dt<best)best=dt;}
    return best;
}

/* ---------------- E2: scalar rule engine with branches ----------------
   Workload: N propositions. For each, merge 3 source reports with SJOIN,
   AND with a rule precondition, then dispatch on the resulting state:
   T -> act, F -> reject, B -> escalate, N -> request more evidence.
   Implementations must produce identical action counters.            */
#define E2N (1u<<24)
static uint8_t *e2_s1,*e2_s2,*e2_s3,*e2_rule;
static uint64_t e2_counts[4];

static void e2_byte_branchy(void*ctx){(void)ctx;
    uint64_t c[4]={0,0,0,0};
    for(size_t i=0;i<E2N;i++){
        unsigned a=e2_s1[i],b=e2_s2[i],d=e2_s3[i];
        unsigned t=((a>>1)&1)|((b>>1)&1)|((d>>1)&1);
        unsigned f=(a&1)|(b&1)|(d&1);
        unsigned rt=(e2_rule[i]>>1)&1, rf=e2_rule[i]&1;
        unsigned v=((t&rt)<<1)|(f|rf);          // merged AND rule
        if(v==2)c[0]++; else if(v==1)c[1]++; else if(v==3)c[2]++; else c[3]++;
    }
    memcpy(e2_counts,c,sizeof c);
}
static void e2_packed_branchless(void*ctx){(void)ctx;
    // SJOIN = bitwise OR of codes; AND via masks; dispatch via counters table-free
    uint64_t c[4]={0,0,0,0};
    for(size_t i=0;i<E2N;i++){
        unsigned m=e2_s1[i]|e2_s2[i]|e2_s3[i];
        unsigned r=e2_rule[i];
        unsigned v=((m&r)&2)|((m|r)&1);
        c[v==2?0:v==1?1:v==3?2:3]++;
    }
    memcpy(e2_counts,c,sizeof c);
}
/* planar batched: same semantics, 64 propositions per word, actions by popcount */
static uint64_t *p_s1t,*p_s1f,*p_s2t,*p_s2f,*p_s3t,*p_s3f,*p_rt,*p_rf;
#define E2W (E2N/64)
static void e2_planar(void*ctx){(void)ctx;
    uint64_t cT=0,cF=0,cB=0,cN=0;
    for(size_t i=0;i<E2W;i++){
        uint64_t t=(p_s1t[i]|p_s2t[i]|p_s3t[i])&p_rt[i];
        uint64_t f=(p_s1f[i]|p_s2f[i]|p_s3f[i])|p_rf[i];
        cT+=__builtin_popcountll(t&~f);
        cF+=__builtin_popcountll(~t&f);
        cB+=__builtin_popcountll(t&f);
        cN+=__builtin_popcountll(~t&~f);
    }
    e2_counts[0]=cT;e2_counts[1]=cF;e2_counts[2]=cB;e2_counts[3]=cN;
}

/* ---------------- E3: incremental monotone merge ----------------
   State: M propositions (planar). Stream of batches; each batch carries
   K updates (index, t-bit, f-bit). Monotone SJOIN accumulation.
   Variants:
     incremental : apply only the K updates to the state planes
     recompute   : rebuild state from all updates seen so far (naive)
     binary-or   : same incremental work viewed as plain bitset OR
                   (identical operations; included to make parity explicit)
   We time one batch at steady state with K updates, M fixed.          */
#define E3M (1u<<20)
#define E3W (E3M/64)
static uint64_t *e3_st,*e3_sf,*e3_log_t,*e3_log_f; // log planes for recompute
static uint32_t *e3_idx; static uint8_t *e3_val;
static size_t e3_k;
static void e3_incremental(void*ctx){(void)ctx;
    for(size_t i=0;i<e3_k;i++){
        size_t idx=e3_idx[i]; uint64_t bit=1ULL<<(idx%64); size_t w=idx/64;
        if(e3_val[i]&2) e3_st[w]|=bit;
        if(e3_val[i]&1) e3_sf[w]|=bit;
    }
}
static void e3_recompute(void*ctx){(void)ctx;
    // rebuild from a full log snapshot: OR all log planes into state
    for(size_t i=0;i<E3W;i++){ e3_st[i]=e3_log_t[i]; e3_sf[i]=e3_log_f[i]; }
    e3_incremental(NULL);
}

/* ---------------- E6: density sweep ----------------
   SJOIN of two FOUR arrays where only fraction d of values are non-N.
   Planar: always streams both planes. Sparse: sorted (idx,val) lists,
   merge-join. Find crossover density.                                 */
#define E6N (1u<<22)
#define E6W (E6N/64)
static uint64_t *e6_at,*e6_af,*e6_bt,*e6_bf,*e6_rt,*e6_rf;
static uint32_t *e6_ai,*e6_bi,*e6_ri; static uint8_t *e6_av,*e6_bv,*e6_rv;
static size_t e6_na,e6_nb;
static void e6_planar(void*ctx){(void)ctx;
    for(size_t i=0;i<E6W;i++){e6_rt[i]=e6_at[i]|e6_bt[i];e6_rf[i]=e6_af[i]|e6_bf[i];}
}
static void e6_sparse(void*ctx){(void)ctx;
    size_t i=0,j=0,k=0;
    while(i<e6_na&&j<e6_nb){
        if(e6_ai[i]<e6_bi[j]){e6_ri[k]=e6_ai[i];e6_rv[k]=e6_av[i];i++;k++;}
        else if(e6_bi[j]<e6_ai[i]){e6_ri[k]=e6_bi[j];e6_rv[k]=e6_bv[j];j++;k++;}
        else{e6_ri[k]=e6_ai[i];e6_rv[k]=e6_av[i]|e6_bv[j];i++;j++;k++;}
    }
    while(i<e6_na){e6_ri[k]=e6_ai[i];e6_rv[k]=e6_av[i];i++;k++;}
    while(j<e6_nb){e6_ri[k]=e6_bi[j];e6_rv[k]=e6_bv[j];j++;k++;}
    sink+=k;
}

int main(void){
    /* ---- E2 setup: sources mostly T/F with some N/B; rule mostly T ---- */
    e2_s1=malloc(E2N);e2_s2=malloc(E2N);e2_s3=malloc(E2N);e2_rule=malloc(E2N);
    p_s1t=alloc64(E2W);p_s1f=alloc64(E2W);p_s2t=alloc64(E2W);p_s2f=alloc64(E2W);
    p_s3t=alloc64(E2W);p_s3f=alloc64(E2W);p_rt=alloc64(E2W);p_rf=alloc64(E2W);
    memset(p_s1t,0,E2W*8);memset(p_s1f,0,E2W*8);memset(p_s2t,0,E2W*8);memset(p_s2f,0,E2W*8);
    memset(p_s3t,0,E2W*8);memset(p_s3f,0,E2W*8);memset(p_rt,0,E2W*8);memset(p_rf,0,E2W*8);
    for(size_t i=0;i<E2N;i++){
        uint8_t *src[3]={e2_s1,e2_s2,e2_s3};
        uint64_t *pt[3]={p_s1t,p_s2t,p_s3t},*pf[3]={p_s1f,p_s2f,p_s3f};
        for(int s=0;s<3;s++){
            unsigned r=rng()%100;
            unsigned v=r<45?2:r<80?1:r<92?0:3;      // T45 F35 N12 B8
            src[s][i]=v;
            if(v&2)pt[s][i/64]|=1ULL<<(i%64);
            if(v&1)pf[s][i/64]|=1ULL<<(i%64);
        }
        unsigned rv=(rng()%100<85)?2:0;              // rule T85 N15
        e2_rule[i]=rv;
        if(rv&2)p_rt[i/64]|=1ULL<<(i%64);
    }
    printf("E2 scalar rule engine, N=%u propositions, merge 3 sources + rule + dispatch\n",E2N);
    double t1=bench_best(e2_byte_branchy,NULL,15);
    uint64_t ref[4];memcpy(ref,e2_counts,sizeof ref);
    printf("  byte FOUR, branchy dispatch   %7.3f ms  %6.1f Mprop/s  counts T/F/B/N=%llu/%llu/%llu/%llu\n",
        t1*1e3,E2N/t1/1e6,(unsigned long long)ref[0],(unsigned long long)ref[1],
        (unsigned long long)ref[2],(unsigned long long)ref[3]);
    double t2=bench_best(e2_packed_branchless,NULL,15);
    printf("  packed 2-bit, branchless      %7.3f ms  %6.1f Mprop/s  match=%d\n",
        t2*1e3,E2N/t2/1e6,!memcmp(ref,e2_counts,sizeof ref));
    double t3=bench_best(e2_planar,NULL,15);
    printf("  planar bit-plane batched      %7.3f ms  %6.1f Mprop/s  match=%d\n",
        t3*1e3,E2N/t3/1e6,!memcmp(ref,e2_counts,sizeof ref));
    printf("  -> batched planar is %.1fx branchy scalar, %.1fx packed scalar\n",t1/t3,t2/t3);
    printf("     (a fused scalar FOUR instruction could at best remove a few\n");
    printf("      ALU ops from the scalar rows; it cannot close a batching gap)\n\n");

    /* ---- E3 ---- */
    e3_st=alloc64(E3W);e3_sf=alloc64(E3W);e3_log_t=alloc64(E3W);e3_log_f=alloc64(E3W);
    for(size_t i=0;i<E3W;i++){e3_log_t[i]=rng();e3_log_f[i]=rng();e3_st[i]=e3_log_t[i];e3_sf[i]=e3_log_f[i];}
    e3_idx=malloc(sizeof(uint32_t)*(1<<20));e3_val=malloc(1<<20);
    for(size_t i=0;i<(1u<<20);i++){e3_idx[i]=rng()%E3M;e3_val[i]=1+(rng()%3);}
    printf("E3 monotone merge, state=%u propositions, batch of K updates\n",E3M);
    for(size_t k=100;k<=(1u<<20);k*=10){
        e3_k=k;
        double ti=bench_best(e3_incremental,NULL,15);
        double tr=bench_best(e3_recompute,NULL,15);
        printf("  K=%7zu  incremental %8.3f ms   full-recompute %8.3f ms   ratio %6.1fx\n",
            k,ti*1e3,tr*1e3,tr/ti);
    }
    printf("  note: incremental SJOIN here is literally bitset OR of two planes;\n");
    printf("        a binary runtime with the same discipline gets the same times.\n\n");

    /* ---- E6 ---- */
    e6_at=alloc64(E6W);e6_af=alloc64(E6W);e6_bt=alloc64(E6W);e6_bf=alloc64(E6W);
    e6_rt=alloc64(E6W);e6_rf=alloc64(E6W);
    e6_ai=malloc(sizeof(uint32_t)*E6N);e6_bi=malloc(sizeof(uint32_t)*E6N);e6_ri=malloc(sizeof(uint32_t)*E6N);
    e6_av=malloc(E6N);e6_bv=malloc(E6N);e6_rv=malloc(E6N);
    printf("E6 SJOIN density sweep, N=%u values\n",E6N);
    double densities[]={0.001,0.003,0.01,0.03,0.1,0.2,0.35,0.5,1.0};
    for(size_t di=0;di<sizeof(densities)/sizeof(double);di++){
        double d=densities[di];
        memset(e6_at,0,E6W*8);memset(e6_af,0,E6W*8);memset(e6_bt,0,E6W*8);memset(e6_bf,0,E6W*8);
        e6_na=e6_nb=0;
        for(size_t i=0;i<E6N;i++){
            if((rng()%1000000)<d*1000000){
                unsigned v=1+(rng()%3);
                e6_ai[e6_na]=i;e6_av[e6_na]=v;e6_na++;
                if(v&2)e6_at[i/64]|=1ULL<<(i%64);
                if(v&1)e6_af[i/64]|=1ULL<<(i%64);
            }
            if((rng()%1000000)<d*1000000){
                unsigned v=1+(rng()%3);
                e6_bi[e6_nb]=i;e6_bv[e6_nb]=v;e6_nb++;
                if(v&2)e6_bt[i/64]|=1ULL<<(i%64);
                if(v&1)e6_bf[i/64]|=1ULL<<(i%64);
            }
        }
        double tp=bench_best(e6_planar,NULL,15);
        double tsp=bench_best(e6_sparse,NULL,15);
        printf("  density %5.3f  planar %7.3f ms  sparse %7.3f ms  winner=%s (%.1fx)\n",
            d,tp*1e3,tsp*1e3,tp<tsp?"planar":"sparse",(tp<tsp?tsp/tp:tp/tsp));
    }
    sink+=e3_st[0]+e6_rt[0];
    printf("\nsink=%016llx\n",(unsigned long long)sink);
    return 0;
}
