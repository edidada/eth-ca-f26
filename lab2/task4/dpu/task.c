#include <stdint.h>
#include <defs.h>
#include <mram.h>
#include <alloc.h>
#include <barrier.h>
#include <handshake.h>
#include <mutex.h>
#include <perfcounter.h>
#include "../support/common.h"
#include "../support/cyclecount.h"
__host dpu_arguments_t DPU_INPUT_ARGUMENTS;
__host dpu_results_t DPU_RESULTS[NR_TASKLETS];
__host int64_t REDUCTION_RESULT;
static int64_t partial[NR_TASKLETS];
BARRIER_INIT(sync,NR_TASKLETS);
MUTEX_INIT(sum_lock);
int main(void)
{
    unsigned id=me();
    if(!id) {
        mem_reset(); REDUCTION_RESULT=0;
#if defined(INSTRUCTIONS)
        perfcounter_config(COUNT_INSTRUCTIONS,true);
#elif defined(CYCLES)
        perfcounter_config(COUNT_CYCLES,true);
#endif
    }
    barrier_wait(&sync);
#if defined(CYCLES) || defined(INSTRUCTIONS)
    perfcounter_count counter; counter_start(&counter);
#endif
    int64_t *buffer=mem_alloc(BLOCK_SIZE);
    int64_t sum=0;
    for(unsigned offset=id*BLOCK_SIZE;offset<DPU_INPUT_ARGUMENTS.size;offset+=NR_TASKLETS*BLOCK_SIZE) {
        unsigned bytes=DPU_INPUT_ARGUMENTS.size-offset;
        if(bytes>BLOCK_SIZE) bytes=BLOCK_SIZE;
        mram_read((__mram_ptr void *)((uint32_t)DPU_MRAM_HEAP_POINTER+offset),buffer,bytes);
        for(unsigned j=0;j<bytes/sizeof(int64_t);++j) sum+=buffer[j];
    }
    partial[id]=sum;
#if REDUCTION == 3
    mutex_lock(sum_lock);
    REDUCTION_RESULT+=sum;
    mutex_unlock(sum_lock);
    barrier_wait(&sync);
#elif REDUCTION == 2
    /* Non-power-of-two tasklet counts are valid: missing partners are skipped. */
    for(unsigned stride=1;stride<NR_TASKLETS;stride*=2) {
        if(id%(2*stride)) { handshake_notify(); break; }
        if(id+stride<NR_TASKLETS) {
            handshake_wait_for(id+stride);
            partial[id]+=partial[id+stride];
        }
    }
    if(!id) REDUCTION_RESULT=partial[0];
#elif REDUCTION == 1
    barrier_wait(&sync);
    for(unsigned stride=1;stride<NR_TASKLETS;stride*=2) {
        if(id%(2*stride)==0 && id+stride<NR_TASKLETS) partial[id]+=partial[id+stride];
        barrier_wait(&sync);
    }
    if(!id) REDUCTION_RESULT=partial[0];
#else
    barrier_wait(&sync);
    if(!id) {
        for(unsigned j=0;j<NR_TASKLETS;++j) REDUCTION_RESULT+=partial[j];
    }
#endif
#if defined(CYCLES) || defined(INSTRUCTIONS)
    DPU_RESULTS[id].count=counter_stop(&counter);
#endif
    return 0;
}
