/* Freestanding runtime for the C demo hosts.
 *
 * The loader stub unpacks the program to 0x500000 and calls rt_entry() (placed
 * first by payload.ld) with ld.so's r_debug structure.  SDL2 and libGL entry
 * points are found by walking the link map and searching each library's GNU
 * hash table, so no dynamic relocations or symbol names are needed.
 *
 * The including file provides imports.h (tools/imports.py) and demo_main(). */
#ifndef RT_H
#define RT_H

#include "api.h"
#include "imports.h"

typedef struct LinkMap {
    u64 addr;
    char *name;
    u64 *ld;
    struct LinkMap *next, *prev;
} LinkMap;

typedef struct {
    int version;
    LinkMap *map;
} RDebug;

static void *rt_lookup(LinkMap *m, unsigned h) {
    for (; m; m = m->next) {
        const unsigned *gh = 0;
        const char *symtab = 0;
        for (const u64 *d = m->ld; d[0]; d += 2) {
            if (d[0] == 6) symtab = (const char *)d[1];
            if (d[0] == 0x6ffffef5) gh = (const unsigned *)d[1];
        }
        if (!gh) continue;
        unsigned nbuckets = gh[0];
        const unsigned *buckets = gh + 4 + gh[2] * 2;
        const unsigned *chain = buckets + nbuckets - gh[1];
        unsigned i = buckets[h % nbuckets];
        if (!i) continue;
        do {
            if (!((chain[i] ^ h) >> 1))
                return (void *)(m->addr + *(const u64 *)(symtab + i * 24 + 8));
        } while (!(chain[i++] & 1));
    }
    return 0;
}

static LinkMap *rt_libs;

/* resolve the next batch of imports; libraries loaded in the meantime are seen */
static void rt_load(void) {
    static const unsigned *h = rt_hashes;
    static void **out = (void **)&rt;
    while (*h) *out++ = rt_lookup(rt_libs, *h++);
    h++;
}

static void demo_main(void);

__attribute__((section(".text.entry"), used)) void rt_entry(RDebug *dbg) {
    rt_libs = dbg->map->next->next; /* skip the executable and the vDSO */
    rt_load();
    demo_main();
    sys_exit(0);
}

/* gcc may emit calls to these even in freestanding code */
__attribute__((used)) void *memset(void *d, int c, u64 n) {
    char *p = d;
    while (n--) *p++ = (char)c;
    return d;
}
__attribute__((used)) void *memcpy(void *d, const void *s, u64 n) {
    char *p = d;
    const char *q = s;
    while (n--) *p++ = *q++;
    return d;
}

#endif
