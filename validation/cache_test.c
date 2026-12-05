#include "cache.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    cache_t *c = cache_new(2, 2, 32);
    uint32_t victim = 0xffffffff;
    assert(!cache_insert(c, 0, 1, &victim));
    assert(!cache_insert(c, 64, 0, &victim));
    assert(cache_probe(c, 4)); /* sub-block address promotes dirty block */
    assert(!cache_insert(c, 128, 0, &victim)); /* evicts clean 64 */
    assert(!cache_probe(c, 64));
    assert(cache_insert(c, 192, 0, &victim));
    assert(victim == 0);
    assert(!cache_probe(c, 0));
    cache_mark_dirty(c, 128);
    assert(!cache_insert(c, 256, 0, &victim)); /* evicts clean 192 */
    assert(cache_insert(c, 320, 0, &victim));
    assert(victim == 128);
    assert(!cache_insert(c, 32, 1, &victim)); /* independent set */
    assert(cache_probe(c, 320));
    assert(cache_probe(c, 32));
    assert(cache_update(c, 320));
    assert(!cache_update(c, 384));
    cache_destroy(c);
    puts("cache: LRU, dirty promotion, victim address, independent sets PASS");
    return 0;
}
