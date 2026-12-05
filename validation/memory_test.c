#include "memory.h"
#include "pipe.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static unsigned received;
static uint64_t clock_now, completed;
static uint64_t times[64];
static unsigned fills;
void memory_fill(unsigned token, uint32_t address, int data)
{ (void)address; (void)data; received=token; completed=clock_now; assert(token<64); times[token]=clock_now; ++fills; }
static void request(uint32_t address, uint64_t start, unsigned latency)
{
    received=0;
    unsigned token=memory_request(address,1,start);
    assert(token);
    for (clock_now=start;clock_now<=start+latency;++clock_now) {
        memory_tick(clock_now);
        if (received) break;
    }
    assert(received==token);
    assert(completed==start+latency);
}
int main(void)
{
    memory_init();
    request(0,0,259); /* closed row, stage resumes cycle 260 */
    request(0,260,14); /* L2 hit, resumes 275 */
    request(256,275,159); /* same bank/row, resumes 435 */
    request(65536,435,359); /* same bank, conflicting row */
    memory_init();
    unsigned d=memory_request(0,1,0), i=memory_request(32,0,0);
    for(clock_now=0;clock_now<400;++clock_now) memory_tick(clock_now);
    assert(d && i && received==i);
    assert(times[d]==259 && times[i]==309); /* shared data bus serializes banks */
    memory_init();
    fills=0;
    for (int j=0;j<16;++j) assert(memory_request(0,1,0));
    assert(!memory_request(32,0,0)); /* free MSHR required even before probe */
    for(clock_now=0;clock_now<259;++clock_now) memory_tick(clock_now);
    clock_now=259;
    memory_begin(clock_now);
    assert(fills==1);
    assert(memory_request(0,1,259)); /* same-cycle free slot permits L2 hit */
    for(clock_now=259;clock_now<6000;++clock_now) memory_tick(clock_now);
    assert(fills==17);
    assert(memory_request(0,1,6000));
#if REFRESH_INTERVAL > 0
    memory_init();
    for(clock_now=0;clock_now<1000;++clock_now) memory_tick(clock_now);
    request(0,1000,454); /* refresh blocks read until cycle 1200 */
#endif
    puts("memory: closed/hit/conflict and concurrent-bank requests PASS");
    memory_init();
    return 0;
}
