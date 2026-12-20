// v0.7: planner threshold out of sample. Threshold K < n/256 was fitted
// at n=4M (R3). Measure sparse-vs-planar regret at other state sizes.
// Build: gcc -O3 -march=native -o planner_oos planner_oos_v07.c ../../runtime/subit_four.c -I../../runtime
#define _POSIX_C_SOURCE 200809L
#include "subit_four.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static double now_s(void){struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);return ts.tv_sec+ts.tv_nsec*1e-9;}
static uint64_t rs=0x77aa55cc33f00fULL;
static uint64_t rng(void){uint64_t x=rs;x^=x>>12;x^=x<<25;x^=x>>27;rs=x;return x*0x2545F4914F6CDD1DULL;}

int main(void){
    const size_t sizes[]={1u<<18,1u<<20,1u<<24};
    double worst=0;
    for(int si=0;si<3;si++){
        size_t n=sizes[si];
        SfState *s=sf_new(n,0);
        uint64_t *ot=malloc(s->words*8),*of=malloc(s->words*8);
        for(size_t i=0;i<s->words;i++){ot[i]=rng();of[i]=rng();}
        size_t kmax=n/4;
        uint32_t *idx=malloc(sizeof(uint32_t)*kmax);
        uint8_t *val=malloc(kmax);
        for(size_t i=0;i<kmax;i++){idx[i]=rng()%n;val[i]=1+(rng()%3);}
        printf("n=%zu\n",n);
        for(size_t k=100;k<=kmax;k*=4){
            double tsp=1e30,tpl=1e30;
            for(int rep=0;rep<11;rep++){
                double t0=now_s(); sf_sjoin_batch(s,idx,val,k);
                double dt=now_s()-t0; if(dt<tsp)tsp=dt;
                t0=now_s(); sf_sjoin_planar(s,ot,of);
                dt=now_s()-t0; if(dt<tpl)tpl=dt;
            }
            int use_sparse=sf_planner_use_sparse(n,k);
            double chosen=use_sparse?tsp:tpl;
            double oracle=tsp<tpl?tsp:tpl;
            double regret=chosen/oracle-1;
            if(regret>worst)worst=regret;
            printf("  K=%8zu sparse %8.3f ms planar %8.3f ms planner %s regret %.1f%%\n",
                   k,tsp*1e3,tpl*1e3,use_sparse?"sparse":"planar",100*regret);
        }
        sf_free(s); free(ot); free(of); free(idx); free(val);
    }
    printf("worst out-of-sample planner regret: %.1f%% (gate <=10%%): %s\n",
           100*worst, worst<=0.10?"PASS":"FAIL");
    return worst>0.10;
}
