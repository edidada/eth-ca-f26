#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <getopt.h>
#include <assert.h>
#include <dpu.h>
#include "../support/common.h"
#include "../support/params.h"
int main(int argc,char **argv)
{
    struct Params p=input_params(argc,argv);
    if(!p.input_size || p.n_reps<=0 || p.n_warmup<0) return 2;
    struct dpu_set_t set,dpu;
    DPU_ASSERT(dpu_alloc(NR_DPUS,NULL,&set));
    uint32_t n;DPU_ASSERT(dpu_get_nr_dpus(set,&n));
    DPU_ASSERT(dpu_load(set,"./bin/dpu_code",NULL));
    unsigned per=(p.input_size+n-1)/n;
    if((uint64_t)per*8>60ull*1024*1024) return 2;
    int64_t *x=calloc(n*per,sizeof(*x)),*expected=calloc(n,sizeof(*expected));
    assert(x && expected);
    for(unsigned i=0;i<p.input_size;++i) { x[i]=(int64_t)(i%17)-8; expected[i/per]+=x[i]; }
    for(int rep=0;rep<p.n_warmup+p.n_reps;++rep) {
        unsigned i;
        DPU_FOREACH(set,dpu,i) {
            unsigned valid=i*per<p.input_size ? p.input_size-i*per:0;
            if(valid>per) valid=per;
            dpu_arguments_t arg={.size=valid*8,.transfer_size=per*8,.kernel=kernel1};
            DPU_ASSERT(dpu_copy_to(dpu,"DPU_INPUT_ARGUMENTS",0,&arg,sizeof(arg)));
            DPU_ASSERT(dpu_copy_to(dpu,DPU_MRAM_HEAP_POINTER_NAME,0,x+i*per,per*8));
        }
        DPU_ASSERT(dpu_launch(set,DPU_SYNCHRONOUS));
        DPU_FOREACH(set,dpu,i) {
            int64_t value;
            DPU_ASSERT(dpu_copy_from(dpu,"REDUCTION_RESULT",0,&value,sizeof(value)));
            if(value!=expected[i]) { fprintf(stderr,"reduction mismatch dpu=%u got=%lld expected=%lld\n",i,(long long)value,(long long)expected[i]);return 1; }
#if defined(CYCLES) || defined(INSTRUCTIONS)
            dpu_results_t counts[NR_TASKLETS];
            DPU_ASSERT(dpu_copy_from(dpu,"DPU_RESULTS",0,counts,sizeof(counts)));
            for(unsigned t=0;t<NR_TASKLETS;++t) printf("COUNT rep=%d dpu=%u tasklet=%u value=%llu\n",rep,i,t,(unsigned long long)counts[t].count);
#endif
        }
    }
    printf("PASS reduction=%d elements=%u dpus=%u tasklets=%u\n",REDUCTION,p.input_size,n,NR_TASKLETS);
    free(x);free(expected);DPU_ASSERT(dpu_free(set));return 0;
}
