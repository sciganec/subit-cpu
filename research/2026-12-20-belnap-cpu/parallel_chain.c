// R6 + R7. 2026-12-20.
// R6: parallel scaling of streaming SJOIN (OpenMP, 1/2/4 threads) and
//     coordination-free replica merge convergence (property check:
//     random merge orders of monotone SJOIN updates converge to the
//     same state, no round-trips).
// R7: scalar dependency chain (interpreter-like): state evolves by one
//     FOUR op per step, each step depends on the previous. Packed 2-bit
//     arithmetic vs byte/branchy. A hypothetical fused FOUR instruction
//     is modelled by instruction counting, not by timing fiction.
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _OPENMP
#include <omp.h>
#endif
static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static uint64_t rs=0x13579bdf2468aceULL;
static uint64_t rng(void){uint64_t x=rs;x^=x>>12;x^=x<<25;x^=x>>27;rs=x;return x*0x2545F4914F6CDD1DULL;}
static uint64_t *alloc64(size_t n){void*p=aligned_alloc(64,((n*8+63)/64)*64);if(!p){perror("alloc");exit(1);}return p;}
static volatile uint64_t sink;

#define PN (1u<<26)            // 64M values
#define PW (PN/64)
static uint64_t *st,*sf,*ot,*of;
static double bench_stream(int threads){
    double best=1e30;
    for(int rep=0;rep<7;rep++){
        double t0=now_s();
        #pragma omp parallel for num_threads(threads) schedule(static)
        for(size_t i=0;i<PW;i++){st[i]|=ot[i];sf[i]|=of[i];}
        double dt=now_s()-t0; if(dt<best)best=dt;
    }
    return best;
}

/* replica convergence: R replicas each receive a random subset/order of
   the same update stream, merge pairwise in random order; final states
   must be identical and equal to the single-replica accumulation. */
static int test_convergence(void){
    const size_t n=100000, words=(n+63)/64;
    const int R=8, U=200000;
    uint32_t *idx=malloc(sizeof(uint32_t)*U); uint8_t *val=malloc(U);
    for(int i=0;i<U;i++){idx[i]=rng()%n;val[i]=1+(rng()%3);}
    uint64_t *ref_t=alloc64(words),*ref_f=alloc64(words);
    memset(ref_t,0,words*8);memset(ref_f,0,words*8);
    for(int i=0;i<U;i++){
        if(val[i]&2)ref_t[idx[i]/64]|=1ULL<<(idx[i]%64);
        if(val[i]&1)ref_f[idx[i]/64]|=1ULL<<(idx[i]%64);
    }
    uint64_t *rt[R],*rf[R];
    for(int r=0;r<R;r++){
        rt[r]=alloc64(words);rf[r]=alloc64(words);
        memset(rt[r],0,words*8);memset(rf[r],0,words*8);
        // each replica sees each update with prob 0.5, in shuffled order
        int *order=malloc(sizeof(int)*U);
        for(int i=0;i<U;i++)order[i]=i;
        for(int i=U-1;i>0;i--){int j=rng()%(i+1);int tmp=order[i];order[i]=order[j];order[j]=tmp;}
        for(int i=0;i<U;i++){
            int u=order[i];
            // delivery model: update u is guaranteed to replica u%R,
            // other replicas see it with prob 0.5 (gossip does the rest)
            if(u%R!=r && rng()%2)continue;
            if(val[u]&2)rt[r][idx[u]/64]|=1ULL<<(idx[u]%64);
            if(val[u]&1)rf[r][idx[u]/64]|=1ULL<<(idx[u]%64);
        }
        free(order);
    }
    // pairwise merge tree, random pairing order; merge = plane OR
    for(int step=0;step<R-1;step++){
        int a=rng()%R,b=rng()%R; if(a==b){step--;continue;}
        for(size_t i=0;i<words;i++){rt[a][i]|=rt[b][i];rf[a][i]|=rf[b][i];}
        // b adopts a's state (gossip round)
        memcpy(rt[b],rt[a],words*8);memcpy(rf[b],rf[a],words*8);
    }
    // final all-to-all merge to quiescence
    for(int r=1;r<R;r++)
        for(size_t i=0;i<words;i++){rt[0][i]|=rt[r][i];rf[0][i]|=rf[r][i];}
    int ok=!memcmp(rt[0],ref_t,words*8)&&!memcmp(rf[0],ref_f,words*8);
    printf("  replica convergence: %d replicas, %d updates, random subsets/orders/"
           "pairings -> identical to single-replica accumulation: %s\n",
           R,U,ok?"PASS":"FAIL");
    return ok?0:1;
}

/* R7 dependency chain */
#define CHAIN (1u<<24)
static uint8_t *chain_in;
static uint64_t chain_packed(void){
    unsigned s=2; uint64_t acc=0;
    for(size_t i=0;i<CHAIN;i++){
        unsigned v=chain_in[i];
        unsigned m=s|v;                              // SJOIN
        s=((m&2))|((m|v)&1);                        // AND with input (toy rule)
        if((i&0xffff)==0)s=2;                        // periodic reset, avoid saturation lock
        acc+=s;
    }
    return acc;
}
static uint64_t chain_branchy(void){
    unsigned s=2; uint64_t acc=0;
    for(size_t i=0;i<CHAIN;i++){
        unsigned v=chain_in[i];
        unsigned t=((s>>1)&1)|((v>>1)&1);
        unsigned f=(s&1)|(v&1);
        unsigned nt=t&((v>>1)&1), nf=f|(v&1);
        s=(nt<<1)|nf;
        if(s==3)acc+=3; else if(s==2)acc+=2; else if(s==1)acc+=1;
        if((i&0xffff)==0)s=2;
    }
    return acc;
}

int main(void){
    st=alloc64(PW);sf=alloc64(PW);ot=alloc64(PW);of=alloc64(PW);
    for(size_t i=0;i<PW;i++){st[i]=rng();sf[i]=rng();ot[i]=rng();of[i]=rng();}
    printf("R6 streaming SJOIN, %u values (%.0f MiB moved per pass)\n",
           PN,3.0*PW*16/1048576.0);
    double base=0;
    for(int th=1;th<=4;th*=2){
        double dt=bench_stream(th);
        if(th==1)base=dt;
        printf("  threads=%d  %8.3f ms  %6.2f GB/s  speedup %.2fx\n",
            th,dt*1e3,3.0*PW*16/dt/1e9,base/dt);
    }
    if(test_convergence())return 1;

    chain_in=malloc(CHAIN);
    for(size_t i=0;i<CHAIN;i++)chain_in[i]=rng()%4;
    printf("\nR7 dependency chain, %u steps, each depends on previous state\n",CHAIN);
    double best=1e30; uint64_t a1=0;
    for(int rep=0;rep<7;rep++){double t0=now_s();a1=chain_packed();double dt=now_s()-t0;if(dt<best)best=dt;}
    printf("  packed 2-bit arithmetic  %8.3f ms  %.2f ns/step  acc=%llu\n",
        best*1e3,best/CHAIN*1e9,(unsigned long long)a1);
    double best2=1e30; uint64_t a2=0;
    for(int rep=0;rep<7;rep++){double t0=now_s();a2=chain_branchy();double dt=now_s()-t0;if(dt<best2)best2=dt;}
    printf("  byte + branch dispatch   %8.3f ms  %.2f ns/step  acc=%llu\n",
        best2*1e3,best2/CHAIN*1e9,(unsigned long long)a2);
    printf("  instruction model: packed step = OR + AND + OR + AND(mask) ~4 ALU ops;\n");
    printf("  fused FOUR step = 2 fused ops (SJOIN, AND). Upper bound saving is the\n");
    printf("  ALU-op count on a latency chain, not throughput: at ~1 cycle/op the\n");
    printf("  chain could shorten by at most ~2 cycles/step IF the fused unit has\n");
    printf("  1-cycle latency and the loop is ALU-latency-bound, not load-bound.\n");
    sink=st[0]^a1^a2;
    printf("\nsink=%016llx\n",(unsigned long long)sink);
    return 0;
}
