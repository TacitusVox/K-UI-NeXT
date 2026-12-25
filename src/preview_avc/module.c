/* SPDX-License-Identifier: GPL-3.0-only */
#include "module.h"
#include <errno.h>
#include <setjmp.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static struct kui_avc_host *host;
struct block {
    struct block *next, *prev;
    void *raw;
    size_t size, requested;
};
static struct block *head;
static size_t live;
/* Reuse one slot in the fixed decoder image for large codec buffers.
 * Keeping these off the heap avoids holes when a buffer grows. The slot
 * still counts against the allocation limit. host->peak tracks heap only.
 * 327 KiB fits the 334355-byte request and leaves room for packet pages.
 * The linker checks the resident image plus the largest page together. */
static _Alignas(32) uint8_t slot[327u * 1024u];
static size_t occupied;
static jmp_buf failed;

/* Route codec allocation (including realloc) to the host. Keep an ownership
 * list for every exit, including an allocation failure inside a codec. */
static void *aligned(size_t align, size_t n) {
    if(align < 32) align = 32;
    if(n > host->limit || align>4096 || (align & (align-1))) goto exhausted;
    size_t size = n + align-1 + sizeof(struct block);
    if(size > host->limit-live-occupied) goto exhausted;
    void *raw;
    if(!occupied && size >= 256u * 1024u && size <= sizeof(slot)) {
        raw = slot;
        occupied = size;
    } else {
        raw = host->allocate(size);
    }
    if(!raw) goto exhausted;
    struct block *p = (struct block *)(((uintptr_t)raw + sizeof(*p) + align-1) & ~(align-1))-1;
    *p = (struct block){head, NULL, raw, size, n};
    if(head) head->prev = p;
    head = p;
    if(raw != slot) live += size;
    if(live > host->peak) host->peak = live;
    return p+1;
exhausted:
    host->exhausted = 1;
    return NULL;
}
void *malloc(size_t n) { return aligned(32,n); }
int posix_memalign(void **out,size_t align,size_t n) {
    void *p = aligned(align,n);
    if(!p) return ENOMEM;
    *out = p;
    return 0;
}
void free(void *ptr) {
    if(!ptr) return;
    struct block *p = (struct block *)ptr-1;
    if(p->prev) p->prev->next = p->next;
    else head = p->next;
    if(p->next) p->next->prev = p->prev;
    if(p->raw == slot) {
        occupied = 0;
    } else {
        live -= p->size;
        host->release(p->raw);
    }
}
void *realloc(void *ptr,size_t n) {
    if(!n) { free(ptr); return NULL; }
    void *out = malloc(n);
    if(ptr && out) {
        struct block *p = (struct block *)ptr-1;
        size_t len = p->requested;
        memcpy(out,ptr,len<n?len:n);
        free(ptr);
    }
    return out;
}
void *calloc(size_t count,size_t n) {
    if(n && count>SIZE_MAX/n) return NULL;
    void *data=malloc(count*n);
    return data ? memset(data,0,count*n) : NULL;
}

void abort(void) { longjmp(failed,1); }

__attribute__((section(".text.entry")))
int kui_avc_run(struct kui_avc_host *h,unsigned index) {
    host=h;
    int ok = setjmp(failed) ? 0 : kui_avc_decode_clip(&h->io,&h->clip);
    while(head) free(head+1);
    return ok;
}

/* Keep even the codec's newlib formatting helpers on the same heap. */
#include <sys/reent.h>
void __assert_func(const char *f,int l,const char *fn,const char *e) { abort(); }
void *_malloc_r(struct _reent *r, size_t n) { return malloc(n); }
void _free_r(struct _reent *r, void *p) { free(p); }
void *_realloc_r(struct _reent *r, void *p, size_t n) { return realloc(p,n); }
void *_calloc_r(struct _reent *r, size_t count, size_t n) { return calloc(count,n); }
