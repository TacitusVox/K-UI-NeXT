/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/native_scan_index.h"
#if KUI_NATIVE_SCAN_INDEX || KUI_NATIVE_SCAN_INDEX_SHADOW
#include <stdlib.h>
#include <string.h>
#if KUI_NATIVE_SCAN_INDEX_SHADOW
#include <stdio.h>
#endif
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
bool kui_native_scan_test_no_memory;
int kui_native_scan_test_mutation;
static unsigned long mutation_count;
static size_t held=KUI_SCAN_DONE;
#define MUTATION(KIND) (kui_native_scan_test_mutation==KUI_SCAN_MUTATE_##KIND)
#else
#define MUTATION(KIND) 0
#endif
/* Postings are halfword numbers within 128 KiB pages, so two bytes each,
 * with a directory of each class's first posting in each page. */
enum {CLASSES=16,PAGE_SHIFT=17,ATTACHED=1,BUILT=2,REFUSED=3};
#define END UINT32_MAX
static struct {
    const uint8_t *base;
    size_t bytes;
    uint32_t *dir;
    const uint16_t *post;
    uint32_t entries,pages;
    uint8_t state;
} index_;
static uint16_t h16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t w32(const uint8_t *p) {return (uint32_t)h16(p)|(uint32_t)h16(p+2)<<16;}
/* The candidate classes of one halfword: its top nibble, then exact checks. */
static unsigned classify(uint16_t op) {
    const unsigned high=op>>8;unsigned m=0u;
    switch(op>>12) {
    case 0x2u:
        if(op==0x2fe6u) m=KUI_SCAN_2FE6|KUI_SCAN_P2;
        else if(op==0x2f86u || op==0x20e9u || op==0x251bu) m=KUI_SCAN_P2;
        break;
    case 0x4u:
        if((op&0xffu)==0x0bu) m=KUI_SCAN_JSR|(op==0x420bu?KUI_SCAN_420B:op==0x430bu?KUI_SCAN_430B:0u);
        else if(op==0x432bu) m=KUI_SCAN_432B;
        else if(op==0x4f22u) m=KUI_SCAN_4F22;
        break;
    case 0x6u: if(op==0x6242u || op==0x6122u) m=KUI_SCAN_P2; break;
    case 0x7u: if(op==0x741fu) m=KUI_SCAN_741F; break;
    case 0x8u:
        if(high==0x89u || high==0x8bu || high==0x8du ||
           (high==0x8fu && !MUTATION(CLASS))) m=KUI_SCAN_TRANS;
        break;
    case 0x9u: m=KUI_SCAN_MOVW|(op==0x9028u?KUI_SCAN_9028:0u); break;
    case 0xau: case 0xbu: m=KUI_SCAN_TRANS; break;
    case 0xcu: if(high==0xc7u) m=KUI_SCAN_TRANS; break;
    case 0xdu:
        m=KUI_SCAN_MOVL|(high==0xd3u?KUI_SCAN_D3XX:high==0xd1u?KUI_SCAN_D1XX:op==0xd206u?KUI_SCAN_D206:0u);
        break;
    default: break;
    }
    return m;
}
static unsigned classes_at(const uint8_t *p,size_t n,size_t y) {
    unsigned m=classify(h16(p+y));
    uint32_t v;
    if(!(y&3u) && n-y>=4u && (v=w32(p+y)&UINT32_C(0x1fffffff))>=UINT32_C(0x0c000000) &&
       v<UINT32_C(0x0d000000)) m|=KUI_SCAN_WORD;
    return m;
}
/* A counting walk, then one allocation and a filling walk. More than n/4
 * entries (an index above about half the image): no index. */
static void build(void) {
    const uint8_t *p=index_.base;const size_t n=MUTATION(LAST)?index_.bytes-2u:index_.bytes;
    uint32_t count[CLASSES]={0},total=0u;
    index_.state=REFUSED;
    for(size_t y=0;y+2u<=n;y+=2u)
        for(unsigned m=classes_at(p,n,y),c=0;m;m>>=1,c++) if(m&1u) {++count[c];++total;}
    const uint32_t pages=(uint32_t)((n+(UINT32_C(1)<<PAGE_SHIFT)-1u)>>PAGE_SHIFT),stride=pages+1u;
    if(total>n/4u || pages>255u) return;
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
    if(kui_native_scan_test_no_memory) return;
#endif
    uint32_t *dir=malloc((size_t)CLASSES*stride*sizeof(*dir)+(size_t)total*sizeof(uint16_t));
    if(!dir) return;
    uint16_t *post=(uint16_t *)(dir+CLASSES*stride);
    uint32_t fill[CLASSES];
    for(uint32_t c=0,at=0;c<CLASSES;c++) {fill[c]=at;at+=count[c];}
    for(uint32_t g=0;g<pages;g++) {
        for(unsigned c=0;c<CLASSES;c++) dir[c*stride+g]=fill[c];
        for(size_t y=(size_t)g<<PAGE_SHIFT;y+2u<=n && y>>PAGE_SHIFT==g;y+=2u)
            for(unsigned m=classes_at(p,n,y),c=0;m;m>>=1,c++) if(m&1u) post[fill[c]++]=(uint16_t)(y>>1);
    }
    for(unsigned c=0;c<CLASSES;c++) dir[c*stride+pages]=fill[c];
    index_.dir=dir;index_.post=post;index_.pages=pages;index_.entries=total;index_.state=BUILT;
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
    /* A write to the image after the index: one 0x2fe6 where none was. */
    if(MUTATION(STALE)) for(size_t y=n/2u&~(size_t)3u;y+2u<=n;y+=4u)
        if(!(classes_at(p,n,y)&KUI_SCAN_2FE6)) {((uint8_t *)(uintptr_t)p)[y]=0xe6u;((uint8_t *)(uintptr_t)p)[y+1u]=0x2fu;break;}
#endif
}
void kui_native_scan_index_attach(const void *image,size_t bytes) {
    kui_native_scan_index_detach();
    if(image && bytes>=2u) {index_.base=image;index_.bytes=bytes;index_.state=ATTACHED;}
}
uint32_t kui_native_scan_index_detach(void) {
    const uint32_t entries=index_.state==BUILT?index_.entries:0u;
    free(index_.dir);memset(&index_,0,sizeof(index_));return entries;
}
/* Cursor k's image position, or END past its class. */
static uint32_t position(struct kui_native_scan *s,unsigned k) {
    const uint32_t *d=index_.dir+s->cls[k]*(index_.pages+1u),i=s->index[k];
    if(i>=d[index_.pages]) return END;
    unsigned g=s->page[k];
    while(i>=d[g+1u]) ++g;
    s->page[k]=(uint8_t)g;
    return (uint32_t)g<<PAGE_SHIFT|(uint32_t)index_.post[i]<<1;
}
size_t kui_native_scan_next(struct kui_native_scan *s) {
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
    if(held!=KUI_SCAN_DONE) {const size_t at=held;held=KUI_SCAN_DONE;return s->at=at;}
#endif
    for(;;) {
        uint32_t y=END;
        for(unsigned k=0;k<s->classes;k++) if(s->pos[k]<y) y=s->pos[k];
        if(y==END) return s->at=KUI_SCAN_DONE;
        for(unsigned k=0;k<s->classes;k++) if(s->pos[k]==y) {++s->index[k];s->pos[k]=position(s,k);}
        const size_t at=y-s->delta;
        if(s->step==4u && ((at-s->init)&2u)!=(MUTATION(PARITY)?2u:0u)) continue;
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
        if(kui_native_scan_test_mutation && ++mutation_count%997u==500u) {
            if(MUTATION(DROP)) continue;
            /* An extra or odd position before this one, or this one after the next. */
            if((MUTATION(EXTRA) || MUTATION(ODD)) && at>s->init) {held=at;return s->at=at-(MUTATION(ODD)?1u:2u);}
            if(MUTATION(REVERSE)) {held=at;continue;}
        }
#endif
        return s->at=at;
    }
}
struct kui_native_scan *kui_native_scan_open(struct kui_native_scan *s,const void *p,size_t n,uint32_t mode) {
    const unsigned set=mode&0xffffu;
    s->set=(uint16_t)set;s->init=(uint16_t)(mode>>17);s->step=mode>>16&1u?4u:2u;
    s->at=s->init;s->on=false;s->classes=0;
    const uintptr_t a=(uintptr_t)p,b=(uintptr_t)index_.base;
    if(!set || !index_.state || a<b || a-b>index_.bytes || n>index_.bytes-(a-b)) return s;
    size_t delta=a-b;
    /* Halfword classes need an even start; WORD a caller 4-aligned like the image. */
    if((delta|s->init)&1u || ((set&KUI_SCAN_WORD) && ((delta&3u) || (s->step==4u && (s->init&3u))))) return s;
    unsigned count=0;
    for(unsigned m=set;m;m&=m-1u) ++count;
    if(count>KUI_SCAN_CURSORS) return s;
    if(index_.state==ATTACHED) build();
    if(index_.state!=BUILT) return s;
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
    if(MUTATION(OFFSET)) delta+=2u;
#endif
    const size_t target=delta+s->init+(MUTATION(FIRST)?s->step:0u);
    for(unsigned c=0;c<CLASSES;c++) if(set>>c&1u) {
        const unsigned k=s->classes++;
        const uint32_t *d=index_.dir+c*(index_.pages+1u);
        s->cls[k]=(uint8_t)c;
        const size_t g=target>>PAGE_SHIFT;
        if(g>=index_.pages) {s->index[k]=d[index_.pages];s->page[k]=0;s->pos[k]=END;continue;}
        uint32_t lo=d[g],hi=d[g+1u];const uint16_t key=(uint16_t)(target>>1);
        while(lo<hi) {uint32_t mid=lo+(hi-lo)/2u;if(index_.post[mid]<key) lo=mid+1u;else hi=mid;}
        s->index[k]=lo;s->page[k]=(uint8_t)g;s->pos[k]=position(s,k);
    }
    s->delta=delta;s->on=true;kui_native_scan_next(s);
    return s;
}
#if KUI_NATIVE_SCAN_INDEX_SHADOW
/* The classes once more, written apart from classify() so that a fault in
 * one is not repeated in the other. */
static bool member(const struct kui_native_scan *s,const uint8_t *p,size_t at) {
    const size_t y=at+s->delta;const unsigned set=s->set;bool m=false;
    if(y+2u<=index_.bytes) {
        const uint16_t op=(uint16_t)(p[at]|(uint16_t)p[at+1u]<<8);const unsigned top=op>>8;
        const struct {unsigned bit;uint16_t mask,value;} exact[]={
            {KUI_SCAN_2FE6,0xffffu,0x2fe6u},{KUI_SCAN_4F22,0xffffu,0x4f22u},{KUI_SCAN_420B,0xffffu,0x420bu},
            {KUI_SCAN_430B,0xffffu,0x430bu},{KUI_SCAN_432B,0xffffu,0x432bu},{KUI_SCAN_9028,0xffffu,0x9028u},
            {KUI_SCAN_741F,0xffffu,0x741fu},{KUI_SCAN_D206,0xffffu,0xd206u},{KUI_SCAN_JSR,0xf0ffu,0x400bu},
            {KUI_SCAN_D3XX,0xff00u,0xd300u},{KUI_SCAN_D1XX,0xff00u,0xd100u},{KUI_SCAN_MOVL,0xf000u,0xd000u},
            {KUI_SCAN_MOVW,0xf000u,0x9000u}};
        for(size_t i=0;i<sizeof(exact)/sizeof(exact[0]);i++)
            if((set&exact[i].bit) && (op&exact[i].mask)==exact[i].value) m=true;
        if((set&KUI_SCAN_P2) && (op==0x2fe6u || op==0x6242u || op==0x20e9u || op==0x2f86u ||
            op==0x6122u || op==0x251bu)) m=true;
        if((set&KUI_SCAN_TRANS) && ((op&0xe000u)==0xa000u || top==0x89u || top==0x8bu ||
            top==0x8du || top==0x8fu || top==0xc7u)) m=true;
    }
    if((set&KUI_SCAN_WORD) && y%4u==0u && y+4u<=index_.bytes) {
        const uint32_t v=(uint32_t)p[at]|(uint32_t)p[at+1u]<<8|(uint32_t)p[at+2u]<<16|(uint32_t)p[at+3u]<<24;
        if((v&0x1fffffffu)>=0x0c000000u && (v&0x1fffffffu)<0x0d000000u) m=true;
    }
    return m;
}
static unsigned long failures,calls,indexed;
static struct {const char *file;int line;unsigned long calls,indexed,yields;} sites[160];
static void report(void) {
    fprintf(stderr,"scan-shadow: calls %lu indexed %lu failures %lu\n",calls,indexed,failures);
    for(size_t i=0;i<sizeof(sites)/sizeof(sites[0]) && sites[i].file;i++)
        fprintf(stderr,"scan-shadow-site %s:%d calls %lu indexed %lu yields %lu\n",sites[i].file,
            sites[i].line,sites[i].calls,sites[i].indexed,sites[i].yields);
}
static void fail(const struct kui_native_scan_shadow *h,const char *what,size_t at) {
    if(failures++<20u) fprintf(stderr,"scan-shadow FAIL %s:%d %s at %zu\n",h->file,h->line,what,at);
}
static unsigned site(const char *file,int line) {
    for(unsigned i=0;i<sizeof(sites)/sizeof(sites[0]);i++) {
        if(!sites[i].file) {
            if(!calls && !i) atexit(report);
            sites[i].file=file;sites[i].line=line;return i;
        }
        if(sites[i].line==line && !strcmp(sites[i].file,file)) return i;
    }
    abort();
}
static unsigned current;
void kui_native_scan_shadow_begin(struct kui_native_scan_shadow *h,const struct kui_native_scan *s,
    const void *p,const char *file,int line) {
    current=site(file,line);++calls;++sites[current].calls;
    h->copy=*s;h->p=p;h->file=file;h->line=line;h->any=false;h->last=0;
    if(s->on) {++indexed;++sites[current].indexed;}
}
void kui_native_scan_shadow_visit(struct kui_native_scan_shadow *h,size_t at,bool test) {
    if(!h->copy.on) return;
    const bool in=member(&h->copy,h->p,at);
    if(test && !in) fail(h,"first test passes off its classes",at);
    if(h->copy.at!=KUI_SCAN_DONE && h->copy.at<at) fail(h,"index yields a position the loop does not test",h->copy.at);
    while(h->copy.at!=KUI_SCAN_DONE && h->copy.at<at) kui_native_scan_next(&h->copy);
    if(in!=(h->copy.at==at)) fail(h,in?"index misses a class position":"index yields a position off its classes",at);
    if(h->copy.at==at) {++sites[current].yields;kui_native_scan_next(&h->copy);}
    h->last=at;h->any=true;
}
void kui_native_scan_shadow_end(struct kui_native_scan_shadow *h) {
    if(!h->copy.on || h->copy.at==KUI_SCAN_DONE) return;
    if(h->copy.at<h->copy.init || (h->copy.at-h->copy.init)%h->copy.step || (h->any && h->copy.at<=h->last))
        fail(h,"index yields a position off the loop's steps",h->copy.at);
}
unsigned long kui_native_scan_shadow_failures(void) {return failures;}
#endif
#else
typedef int kui_native_scan_index_unused;
#endif
