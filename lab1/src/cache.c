/*
 * Computer Architecture - Professor Onur Mutlu
 *
 * MIPS pipeline timing simulator
 *
 * Chris Fallin, 2012
 */

#include "cache.h"
#include <stdlib.h>
#include <stdio.h>

//#define DEBUG
//#define TEST

#define log2(i) (__builtin_ffs( (i) ) - 1)

cache_t *cache_new(int sets, int ways, int block)
{
    cache_t *c = calloc(sizeof(cache_t), 1);

    c->sets = sets;
    c->ways = ways;
    c->log2sets = log2(sets);
    c->log2block = log2(block);

    c->present = calloc(sizeof(uint8_t), sets * ways);
    c->tag = calloc(sizeof(uint32_t), sets * ways);
    c->dirty = calloc(sizeof(uint8_t), sets * ways);

    return c;
}

void cache_destroy(cache_t *c)
{
    if (c) {
        free(c->present);
        free(c->tag);
        free(c->dirty);
        free(c);
    }
}

int cache_probe(cache_t *c, uint32_t addr)
{
    uint32_t block = (addr >> c->log2block);
    uint32_t set = block & ((1UL << c->log2sets) - 1);

    uint8_t *setpres = &c->present[c->ways * set];
    uint32_t *settag = &c->tag[c->ways * set];

    /* on a hit, promote the block to the MRU position (way 0) */
    for (int i = 0; i < c->ways; i++) {
        if (setpres[i] && (settag[i] == block)) {
            uint8_t dirty = c->dirty[c->ways * set + i];
            for (int j = i; j > 0; j--) {
                setpres[j] = setpres[j-1];
                settag[j] = settag[j-1];
                c->dirty[c->ways * set + j] = c->dirty[c->ways * set + j-1];
            }
            setpres[0] = 1;
            settag[0] = block;
            c->dirty[c->ways * set] = dirty;
            return 1;
        }
    }

    return 0;
}

int cache_insert(cache_t *c, uint32_t addr, int dirty, uint32_t *victim)
{
    uint32_t block = addr >> c->log2block;
    unsigned base = (block & (c->sets - 1)) * c->ways;
    if (cache_probe(c, addr)) {
        c->dirty[base] |= !!dirty;
        return 0;
    }
    int slot = c->ways - 1;
    for (int i = 0; i < c->ways; ++i)
        if (!c->present[base+i]) { slot = i; break; }
    int writeback = c->present[base+slot] && c->dirty[base+slot];
    if (writeback && victim)
        *victim = c->tag[base+slot] << c->log2block;
    for (int i = slot; i > 0; --i) {
        c->present[base+i] = c->present[base+i-1];
        c->tag[base+i] = c->tag[base+i-1];
        c->dirty[base+i] = c->dirty[base+i-1];
    }
    c->present[base] = 1;
    c->tag[base] = block;
    c->dirty[base] = !!dirty;
    return writeback;
}

int cache_update(cache_t *c, uint32_t addr)
{
    int hit = cache_probe(c, addr);
    if (!hit) cache_insert(c, addr, 0, NULL);
    return hit;
}

void cache_mark_dirty(cache_t *c, uint32_t addr)
{
    if (cache_probe(c, addr))
        c->dirty[((addr >> c->log2block) & (c->sets - 1)) * c->ways] = 1;
}

#ifdef TEST

int main()
{
    cache_t *c = cache_new(1, 4, 64);

    int seq[] = { 1, 2, 3, 4, 5, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5, 2, 3, 4, 5 };

    int i;
    for (i = 0; i < sizeof(seq)/sizeof(int); i++) {
        cache_probe(c, 64 * seq[i]);
    }

    cache_destroy(c);
}

#endif
