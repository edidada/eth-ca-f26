#ifndef MEMORY_H
#define MEMORY_H
#include <stdint.h>
void memory_init(void);
void memory_stats(void);
/* Returns a positive request token, or zero when all 16 MSHRs are occupied. */
unsigned memory_request(uint32_t address, int data, uint64_t cycle);
/* Retire due fills before new probes; tick also calls this for standalone use. */
void memory_begin(uint64_t cycle);
void memory_tick(uint64_t cycle);
void memory_writeback(uint32_t address, uint64_t cycle);
/* Implemented by pipeline; canceled requests still populate L2. */
void memory_fill(unsigned token, uint32_t address, int data);
#endif
