/*
 * Computer Architecture - Professor Onur Mutlu
 *
 * MIPS pipeline timing simulator
 *
 * Chris Fallin, 2012
 */

#ifndef _CACHE_H_
#define _CACHE_H_

#include <stdint.h>

typedef struct
{
    int sets, ways;
    int log2sets;
    int log2block;

    uint8_t *present;
    uint32_t *tag;
    uint8_t *dirty;
} cache_t;

cache_t *cache_new(int sets, int ways, int block);
void cache_destroy(cache_t *c);

int cache_probe(cache_t *c, uint32_t addr);
int cache_update(cache_t *c, uint32_t addr);
/* Returns whether insertion evicted a dirty block; victim is its byte address. */
int cache_insert(cache_t *c, uint32_t addr, int dirty, uint32_t *victim);
void cache_mark_dirty(cache_t *c, uint32_t addr);

#endif
