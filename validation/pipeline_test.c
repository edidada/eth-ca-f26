/* White-box fixture controls exact branch/fill cycle without changing course tests. */
#include "../lab1/src/pipe.c"
int RUN_BIT=1;
uint32_t stat_cycles,stat_inst_retire,stat_inst_fetch,stat_squash;
uint32_t mem_read_32(uint32_t address) { (void)address; return 0; }
void mem_write_32(uint32_t address,uint32_t value) { (void)address; (void)value; }
static void cleanup(void)
{
    free(pipe.decode_op); free(pipe.execute_op); free(pipe.mem_op); free(pipe.wb_op);
    cache_destroy(pipe.icache); cache_destroy(pipe.dcache);
    memset(&pipe,0,sizeof(pipe));
}
static void branch_case(uint32_t target,int canceled)
{
    pipe_init();
    for(stat_cycles=0;stat_cycles<259;++stat_cycles) pipe_cycle();
    assert(pending_i && !cache_probe(pipe.icache,0x400000));
    pipe_recover(1,target);
    pipe_cycle();
    assert(!pending_i);
    assert(cache_probe(pipe.icache,0x400000)==!canceled);
    /* Canceled fills still populated the L2, so the old address is a hit. */
    unsigned token=memory_request(0x400000,0,260);
    assert(token);
    for(stat_cycles=260;stat_cycles<274;++stat_cycles) memory_tick(stat_cycles);
    assert(fill_count==0);
    memory_tick(274);
    assert(fill_count==1 && fills[0].token==token);
    cleanup();
}
int main(void)
{
    branch_case(0x400020,1);
    branch_case(0x400004,0);
    puts("pipeline: same-cycle redirect cancels cross-block fill, preserves same-block fill PASS");
    memory_init();
    return 0;
}
