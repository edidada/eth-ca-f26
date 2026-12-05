/* Cycle reservations implement the complete DRAM command sequence atomically.
 * Inclusive interval endpoints follow the handout's cycle-254 completion example. */
#include "memory.h"
#include "cache.h"
#include "pipe.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

typedef struct Reservation {
    uint64_t first, last;
    int resource; /* 0 command bus, 1 data bus, 2..9 banks */
    struct Reservation *next;
} Reservation;
typedef struct Request {
    uint32_t address;
    uint64_t arrival, serial;
    int data, write, refresh, slot;
    struct Request *next;
} Request;
typedef struct {
    int valid, data, done;
    unsigned token;
    uint32_t address;
    uint64_t fill;
} MSHR;
static cache_t *l2;
static MSHR misses[16];
typedef struct Hit {
    MSHR event;
    struct Hit *next;
} Hit;
static Hit *hits;
static Request *queue;
static Reservation *reservations;
static int row[8];
static unsigned next_token;
static uint64_t serial, refresh_number;
static unsigned long long l2_hits,l2_misses,reads,writes,refreshes;
void memory_stats(void)
{
    printf("L2Hits: %llu\nL2Misses: %llu\nDRAMReads: %llu\nDRAMWrites: %llu\nRefreshes: %llu\n",l2_hits,l2_misses,reads,writes,refreshes);
}

static int available(int resource, uint64_t first, uint64_t last)
{
    for (Reservation *p = reservations; p; p = p->next)
        if (p->resource == resource && first <= p->last && p->first <= last)
            return 0;
    return 1;
}
static void reserve(int resource, uint64_t first, uint64_t last)
{
    assert(available(resource, first, last));
    Reservation *p = malloc(sizeof(*p));
    assert(p);
    *p = (Reservation){first,last,resource,reservations};
    reservations = p;
}
static void enqueue(uint32_t address, int data, int write, int refresh,
                    int slot, uint64_t arrival)
{
    Request *p = calloc(1,sizeof(*p));
    assert(p);
    *p = (Request){address,arrival,serial++,data,write,refresh,slot,NULL};
    Request **tail = &queue;
    while (*tail) tail = &(*tail)->next;
    *tail = p;
}
void memory_init(void)
{
    cache_destroy(l2);
    l2 = cache_new(512,16,32);
    while (queue) { Request *p=queue; queue=p->next; free(p); }
    while (reservations) { Reservation *p=reservations; reservations=p->next; free(p); }
    while (hits) { Hit *p=hits; hits=p->next; free(p); }
    memset(misses,0,sizeof(misses));
    for (int i=0;i<8;++i) row[i]=-1;
    next_token=0; serial=refresh_number=0;
    l2_hits=l2_misses=reads=writes=refreshes=0;
}
void memory_writeback(uint32_t address, uint64_t cycle)
{
    uint32_t victim;
    if (cache_insert(l2,address,1,&victim))
        enqueue(victim,0,1,0,-1,cycle+5);
}
unsigned memory_request(uint32_t address, int data, uint64_t cycle)
{
    int i;
    for (i=0;i<16 && misses[i].valid;++i) {}
    if (i==16) return 0;
    unsigned token=++next_token;
    assert(token);
    MSHR m={1,data,0,token,address & ~31u,UINT64_MAX};
    if (cache_probe(l2,address)) {
        ++l2_hits;
        Hit *event=malloc(sizeof(*event));
        assert(event);
        m.fill=cycle+14;
        *event=(Hit){m,hits};
        hits=event;
    } else {
        ++l2_misses;
        misses[i]=m;
        enqueue(address & ~31u,data,0,0,i,cycle+5);
    }
    return token;
}
static int bank_of(Request *p) { return (p->address>>5)&7; }
static int row_of(Request *p) { return p->address>>16; }
static int commands(Request *p)
{
    int bank=bank_of(p);
    if (p->refresh) return row[bank]<0 ? 2:3;
    return row[bank]<0 ? 2 : (row[bank]==row_of(p) ? 1:3);
}
static int schedulable(Request *p, uint64_t now)
{
    int n=commands(p), bank=bank_of(p);
    if (!available(bank+2,now,now+100*n-1)) return 0;
    for (int i=0;i<n;++i)
        if (!available(0,now+100*i,now+100*i+3)) return 0;
    return p->refresh || available(1,now+100*n,now+100*n+49);
}
static int preferred(Request *a, Request *b)
{
    if (!b) return 1;
    if (a->refresh != b->refresh) return a->refresh>b->refresh;
    if (!a->refresh) {
        int ah=row[bank_of(a)]==row_of(a), bh=row[bank_of(b)]==row_of(b);
        if (ah!=bh) return ah>bh;
    }
    if (a->arrival!=b->arrival) return a->arrival<b->arrival;
    if (a->write!=b->write) return a->write<b->write;
    if (a->data!=b->data) return a->data>b->data;
    return a->serial<b->serial;
}
void memory_begin(uint64_t now)
{
    Reservation **rr=&reservations;
    while (*rr) {
        Reservation *p=*rr;
        if (p->last<now) { *rr=p->next; free(p); }
        else rr=&p->next;
    }
    Hit **hit=&hits;
    while (*hit) {
        Hit *p=*hit;
        if (p->event.fill<=now) {
            *hit=p->next;
            memory_fill(p->event.token,p->event.address,p->event.data);
            free(p);
        } else hit=&p->next;
    }
    /* Complete fills before probes so freed MSHRs can be reused this cycle. */
    for (int i=0;i<16;++i) {
        MSHR m=misses[i];
        if (!m.valid) continue;
        /* DRAM notification arrives on the final data-transfer cycle, five
         * cycles before L2 insertion; do not mark done at scheduling time. */
        if (m.fill!=UINT64_MAX && now>=m.fill-5) misses[i].done=1;
        if (m.fill>now) continue;
        m=misses[i];
        if (m.done==1) {
            uint32_t victim;
            if (cache_insert(l2,m.address,0,&victim))
                enqueue(victim,0,1,0,-1,now+5);
        }
        misses[i].valid=0;
        memory_fill(m.token,m.address,m.data);
    }
}
void memory_tick(uint64_t now)
{
    memory_begin(now);
#if REFRESH_INTERVAL > 0
    if (now && now % REFRESH_INTERVAL == 0) {
        uint32_t address=((refresh_number/8)%65536)<<16;
        address|=(refresh_number%8)<<5;
        ++refresh_number;
        enqueue(address,0,0,1,-1,now);
    }
#endif
    int blocked[8]={0};
    for (Request *p=queue;p;p=p->next)
        if (p->refresh && p->arrival<=now) blocked[bank_of(p)]=1;
    Request *best=NULL;
    for (Request *p=queue;p;p=p->next) {
        if (p->arrival>now || (!p->refresh && blocked[bank_of(p)])) continue;
        if (p->refresh) {
            int earlier=0;
            for (Request *q=queue;q!=p;q=q->next)
                if (q->refresh && bank_of(q)==bank_of(p)) earlier=1;
            if (earlier) continue;
        }
        if (schedulable(p,now) && preferred(p,best)) best=p;
    }
    if (!best) return;
    if (best->refresh) ++refreshes;
    else if (best->write) ++writes;
    else ++reads;
    int n=commands(best), bank=bank_of(best);
    for (int i=0;i<n;++i) reserve(0,now+100*i,now+100*i+3);
    reserve(bank+2,now,now+100*n-1);
    if (!best->refresh) reserve(1,now+100*n,now+100*n+49);
    row[bank]=best->refresh ? -1:row_of(best);
    if (!best->refresh && !best->write) {
        misses[best->slot].fill=now+100*n+49+5;
    }
    Request **link=&queue;
    while (*link!=best) link=&(*link)->next;
    *link=best->next;
    free(best);
}
