#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <assert.h>
#include <math.h>
#include <dpu.h>
#include "../support/common.h"
#include "../support/timer.h"
#include "../support/params.h"
#ifndef DPU_BINARY
#define DPU_BINARY "./bin/dpu_code"
#endif
static void transfer(struct dpu_set_t set, void *buffer, unsigned stride,
                     unsigned offset, bool to_dpu)
{
    struct dpu_set_t dpu;
    unsigned i;
#ifdef SERIAL
    DPU_FOREACH(set,dpu,i) {
        if(to_dpu) DPU_ASSERT(dpu_copy_to(dpu,DPU_MRAM_HEAP_POINTER_NAME,offset,(char *)buffer+i*stride,stride));
        else DPU_ASSERT(dpu_copy_from(dpu,DPU_MRAM_HEAP_POINTER_NAME,offset,(char *)buffer+i*stride,stride));
    }
#else
    DPU_FOREACH(set,dpu,i) DPU_ASSERT(dpu_prepare_xfer(dpu,(char *)buffer+i*stride));
    DPU_ASSERT(dpu_push_xfer(set,to_dpu?DPU_XFER_TO_DPU:DPU_XFER_FROM_DPU,
               DPU_MRAM_HEAP_POINTER_NAME,offset,stride,DPU_XFER_DEFAULT));
#endif
}
static T reference(T x,T y,T alpha)
{
#if OP == 1
    return y+x;
#elif OP == 2
    return y-x;
#elif OP == 3
    return y*x;
#elif OP == 4
    return y/x;
#else
    return y+alpha*x;
#endif
}
int main(int argc,char **argv)
{
    struct Params p=input_params(argc,argv);
    if(!p.input_size || p.n_reps<=0 || p.n_warmup<0) return 2;
    struct dpu_set_t set,dpu;
    DPU_ASSERT(dpu_alloc(NR_DPUS,NULL,&set));
    uint32_t n;
    DPU_ASSERT(dpu_get_nr_dpus(set,&n));
    DPU_ASSERT(dpu_load(set,DPU_BINARY,NULL));
    unsigned per=(p.input_size+n-1)/n;
    unsigned stride=(per*sizeof(T)+7u)&~7u;
    if(2ull*stride>60ull*1024*1024) return 2;
    unsigned slots=stride/sizeof(T);
    T *x=calloc(n,stride),*y=calloc(n,stride),*initial=calloc(n,stride),*expected=calloc(n,stride);
    assert(x && y && initial && expected);
    dpu_arguments_t *args=calloc(n,sizeof(*args));
    assert(args);
    for(unsigned d=0;d<n;++d) {
        unsigned first=d*per;
        unsigned valid=first<p.input_size ? p.input_size-first:0;
        if(valid>per) valid=per;
        args[d]=(dpu_arguments_t){.size=valid*sizeof(T),.transfer_size=stride,.kernel=kernel1,.alpha=p.alpha};
        for(unsigned j=0;j<valid;++j) {
            unsigned k=d*slots+j;
            x[k]=(T)(1+(first+j)%7);
            initial[k]=(T)(1+(first+j)%13);
#if defined(FLOAT) || defined(DOUBLE)
            x[k] *= (T)0.25;
            initial[k] *= (T)0.125;
#endif
            expected[k]=reference(x[k],initial[k],p.alpha);
        }
    }
    Timer timer={0};
    for(int rep=0;rep<p.n_warmup+p.n_reps;++rep) {
        memcpy(y,initial,n*stride);
        unsigned index;
        DPU_FOREACH(set,dpu,index) DPU_ASSERT(dpu_copy_to(dpu,"DPU_INPUT_ARGUMENTS",0,&args[index],sizeof(*args)));
        if(rep>=p.n_warmup) start(&timer,1,rep-p.n_warmup);
        transfer(set,x,stride,0,true); transfer(set,y,stride,stride,true);
        if(rep>=p.n_warmup) { stop(&timer,1); start(&timer,2,rep-p.n_warmup); }
        DPU_ASSERT(dpu_launch(set,DPU_SYNCHRONOUS));
        if(rep>=p.n_warmup) { stop(&timer,2); start(&timer,3,rep-p.n_warmup); }
        transfer(set,y,stride,stride,false);
        if(rep>=p.n_warmup) stop(&timer,3);
        for(unsigned d=0;d<n;++d) {
            for(unsigned j=0;j<args[d].size/sizeof(T);++j) {
                unsigned k=d*slots+j;
                double a=(double)y[k],b=(double)expected[k];
                if(!isfinite(a) || fabs(a-b)>1e-6*(1+fabs(b))) {
                    fprintf(stderr,"mismatch DPU %u element %u: %.17g != %.17g\n",d,j,a,b); return 1;
                }
            }
        }
#if defined(CYCLES) || defined(INSTRUCTIONS)
        DPU_FOREACH(set,dpu,index) {
            dpu_results_t counts[NR_TASKLETS];
            DPU_ASSERT(dpu_copy_from(dpu,"DPU_RESULTS",0,counts,sizeof(counts)));
            for(unsigned t=0;t<NR_TASKLETS;++t)
                printf("COUNT rep=%d dpu=%u tasklet=%u value=%llu\n",rep,index,t,(unsigned long long)counts[t].count);
        }
#endif
    }
    printf("PASS elements=%u dpus=%u tasklets=%u bytes_per_dpu=%u\n",p.input_size,n,NR_TASKLETS,stride);
    printf("CPU-DPU ");print(&timer,1,p.n_reps);
    printf("DPU Kernel ");print(&timer,2,p.n_reps);
    printf("DPU-CPU ");print(&timer,3,p.n_reps); puts("");
    free(x);free(y);free(initial);free(expected);free(args);
    DPU_ASSERT(dpu_free(set));return 0;
}
