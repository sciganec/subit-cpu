// R2: graph evidence propagation to fixed point. 2026-12-20.
// Grid 1024x1024, 20% walls. T-seeds on the left edge, F-seeds on the right
// edge. Propagation rule: a cell accumulates t-evidence if any neighbour has
// it, likewise f (monotone SJOIN over neighbours). Fixed point partitions
// the grid into T-only / F-only / B (reached by both) / N (unreached).
// Variants: planar bit-plane iteration (whole-grid shifts), scalar worklist
// queue, and incremental re-propagation after a small batch of new seeds
// vs full recompute. All variants must agree on T/F/B/N counts.
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static uint64_t rs=0xabcdef1234567ULL;
static uint64_t rng(void){uint64_t x=rs;x^=x>>12;x^=x<<25;x^=x>>27;rs=x;return x*0x2545F4914F6CDD1DULL;}
static uint64_t *alloc64(size_t n){void*p=aligned_alloc(64,((n*8+63)/64)*64);if(!p){perror("alloc");exit(1);}return p;}

#define W 1024
#define H 1024
#define N (W*H)
#define RW (W/64)          // words per row
#define WORDS (H*RW)

static uint64_t *allowed;  // 1 = not a wall
static uint8_t *wall;

/* one planar propagation step for one plane; returns changed word count */
static size_t planar_step(const uint64_t *in, uint64_t *out){
    size_t changed=0;
    for(int y=0;y<H;y++){
        const uint64_t *row=in+(size_t)y*RW;
        const uint64_t *up=y>0?in+(size_t)(y-1)*RW:NULL;
        const uint64_t *dn=y<H-1?in+(size_t)(y+1)*RW:NULL;
        uint64_t *orow=out+(size_t)y*RW;
        const uint64_t *arow=allowed+(size_t)y*RW;
        for(int x=0;x<RW;x++){
            uint64_t v=row[x];
            v|=row[x]<<1; if(x>0)v|=row[x-1]>>63;          // from left neighbour
            v|=row[x]>>1; if(x<RW-1)v|=row[x+1]<<63;       // from right neighbour
            if(up)v|=up[x];
            if(dn)v|=dn[x];
            v&=arow[x];
            orow[x]=v;
            changed+=(v!=row[x]);
        }
    }
    return changed;
}
static int planar_propagate(uint64_t *t,uint64_t *f,uint64_t *tmp){
    int iters=0;
    for(;;){
        size_t ct=planar_step(t,tmp); memcpy(t,tmp,WORDS*8);
        size_t cf=planar_step(f,tmp); memcpy(f,tmp,WORDS*8);
        iters++;
        if(!ct&&!cf)break;
    }
    return iters;
}
static void counts_planar(const uint64_t*t,const uint64_t*f,uint64_t c[4]){
    uint64_t cT=0,cF=0,cB=0,cN=0;
    for(size_t i=0;i<WORDS;i++){
        cT+=__builtin_popcountll(t[i]&~f[i]);
        cF+=__builtin_popcountll(~t[i]&f[i]&allowed[i]);
        cB+=__builtin_popcountll(t[i]&f[i]);
        cN+=__builtin_popcountll(~t[i]&~f[i]&allowed[i]);
    }
    c[0]=cT;c[1]=cF;c[2]=cB;c[3]=cN;
}

/* scalar worklist: state byte per cell, queue of cell indices */
static uint8_t *state; static int32_t *queue;
static void scalar_propagate(void){
    size_t qh=0,qt=0;
    for(int i=0;i<N;i++) if(state[i]&&!wall[i]) queue[qt++]=i;
    while(qh<qt){
        int i=queue[qh++]; int x=i%W,y=i/W; uint8_t v=state[i];
        const int nb[4]={i-1,i+1,i-W,i+W};
        const int ok[4]={x>0,x<W-1,y>0,y<H-1};
        for(int k=0;k<4;k++){
            if(!ok[k])continue;
            int j=nb[k];
            if(wall[j])continue;
            uint8_t nv=state[j]|v;
            if(nv!=state[j]){state[j]=nv;queue[qt++]=j;}
        }
    }
}
static void counts_scalar(uint64_t c[4]){
    memset(c,0,4*8);
    for(int i=0;i<N;i++){ if(wall[i])continue;
        c[state[i]==2?0:state[i]==1?1:state[i]==3?2:3]++; }
}

static void seed_planes(uint64_t*t,uint64_t*f){
    memset(t,0,WORDS*8);memset(f,0,WORDS*8);
    for(int y=0;y<H;y++){
        t[(size_t)y*RW]|=1ULL;                    // left edge x=0
        f[(size_t)y*RW+RW-1]|=1ULL<<63;           // right edge x=1023
    }
    for(size_t i=0;i<WORDS;i++){t[i]&=allowed[i];f[i]&=allowed[i];}
}
static void seed_scalar(void){
    memset(state,0,N);
    for(int y=0;y<H;y++){ state[y*W]=2; state[y*W+W-1]=1; }
    for(int i=0;i<N;i++) if(wall[i]) state[i]=0;
}

int main(int argc,char**argv){
    int wallpct=argc>1?atoi(argv[1]):42;
    allowed=alloc64(WORDS); wall=malloc(N); state=malloc(N);
    queue=malloc(sizeof(int32_t)*4*N);
    uint64_t *t=alloc64(WORDS),*f=alloc64(WORDS),*tmp=alloc64(WORDS);
    memset(allowed,0,WORDS*8);
    for(int i=0;i<N;i++){
        wall[i]=((int)(rng()%100)<wallpct);
        if(!wall[i]) allowed[i/64]|=1ULL<<(i%64);
    }
    printf("R2 grid %dx%d, walls %d%%, T-seeds left, F-seeds right\n",W,H,wallpct);

    /* full propagation, planar */
    double best=1e30; int iters=0; uint64_t cp[4];
    for(int rep=0;rep<5;rep++){
        seed_planes(t,f);
        double t0=now_s(); iters=planar_propagate(t,f,tmp); double dt=now_s()-t0;
        if(dt<best)best=dt;
    }
    counts_planar(t,f,cp);
    printf("  planar full        %8.3f ms  iters=%d  T/F/B/N=%llu/%llu/%llu/%llu\n",
        best*1e3,iters,(unsigned long long)cp[0],(unsigned long long)cp[1],
        (unsigned long long)cp[2],(unsigned long long)cp[3]);
    double planar_full=best;

    /* full propagation, scalar queue */
    best=1e30; uint64_t cs[4];
    for(int rep=0;rep<5;rep++){
        seed_scalar();
        double t0=now_s(); scalar_propagate(); double dt=now_s()-t0;
        if(dt<best)best=dt;
    }
    counts_scalar(cs);
    printf("  scalar queue full  %8.3f ms           T/F/B/N=%llu/%llu/%llu/%llu  match=%d\n",
        best*1e3,(unsigned long long)cs[0],(unsigned long long)cs[1],
        (unsigned long long)cs[2],(unsigned long long)cs[3],!memcmp(cp,cs,sizeof cp));
    double scalar_full=best;

    /* incremental: from fixed point, add a batch of K new T-seeds in a
       central patch, re-propagate. Compare incremental (start from current
       state) vs full recompute (seeds + patch from scratch).             */
    for(int K=10;K<=10000;K*=10){
        // patch cells: deterministic pseudo-random central cells
        int cells[10000]; int got=0;
        uint64_t save=rs;
        while(got<K){
            int x=400+rng()%224, y=400+rng()%224, i=y*W+x;
            if(!wall[i]) cells[got++]=i;
        }
        rs=save;
        // incremental planar
        best=1e30; int iiters=0;
        for(int rep=0;rep<5;rep++){
            seed_planes(t,f); planar_propagate(t,f,tmp);       // to fixed point
            for(int k=0;k<K;k++) t[cells[k]/64]|=1ULL<<(cells[k]%64);
            double t0=now_s(); iiters=planar_propagate(t,f,tmp); double dt=now_s()-t0;
            if(dt<best)best=dt;
        }
        uint64_t ci[4]; counts_planar(t,f,ci);
        double inc_planar=best;
        // full recompute planar with patch included from the start
        best=1e30;
        for(int rep=0;rep<5;rep++){
            seed_planes(t,f);
            for(int k=0;k<K;k++) t[cells[k]/64]|=1ULL<<(cells[k]%64);
            double t0=now_s(); planar_propagate(t,f,tmp); double dt=now_s()-t0;
            if(dt<best)best=dt;
        }
        uint64_t cf2[4]; counts_planar(t,f,cf2);
        double full_planar=best;
        // incremental scalar queue: only patch cells enqueued
        best=1e30;
        for(int rep=0;rep<5;rep++){
            seed_scalar(); scalar_propagate();
            size_t qt=0;
            for(int k=0;k<K;k++){ if(!(state[cells[k]]&2)){state[cells[k]]|=2;queue[qt++]=cells[k];} }
            double t0=now_s();
            size_t qh=0;
            while(qh<qt){
                int i=queue[qh++]; int x=i%W,y=i/W; uint8_t v=state[i];
                const int nb[4]={i-1,i+1,i-W,i+W};
                const int ok[4]={x>0,x<W-1,y>0,y<H-1};
                for(int kk=0;kk<4;kk++){
                    if(!ok[kk])continue;
                    int j=nb[kk];
                    if(wall[j])continue;
                    uint8_t nv=state[j]|v;
                    if(nv!=state[j]){state[j]=nv;queue[qt++]=j;}
                }
            }
            double dt=now_s()-t0;
            if(dt<best)best=dt;
        }
        uint64_t cis[4]; counts_scalar(cis);
        printf("  K=%5d new seeds: planar-incr %8.3f ms (iters=%d)  planar-full %8.3f ms  "
               "scalar-incr %8.3f ms  match=%d/%d\n",
            K,inc_planar*1e3,iiters,full_planar*1e3,best*1e3,
            !memcmp(ci,cf2,sizeof ci),!memcmp(ci,cis,sizeof ci));
        printf("           incr/full ratio planar=%.2fx  scalar-incr vs scalar-full=%.1fx\n",
            full_planar/inc_planar,scalar_full/best);
    }
    printf("  (planar full baseline %.3f ms, scalar full %.3f ms)\n",
        planar_full*1e3,scalar_full*1e3);
    return 0;
}
