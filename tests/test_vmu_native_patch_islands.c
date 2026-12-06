/* SPDX-License-Identifier: GPL-3.0-only */
/* The literal island proof (docs/cdda-data-word-proof.md, "The rule, exactly"
 * and round 2's host checks). Authored fixtures through the public guard
 * only: each positive island holds a real apparent BRA into a hook window's
 * interior, so the plain guard refuses it and only the island proof can pass
 * it; each mutation breaks one condition alone. Build with
 * -DKUI_NATIVE_EXIT_RULES=1 (the proof exists only there). */
#include "kui/vmu_native_patch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !KUI_VMU_NATIVE_PATCH_ISLANDS
#error "Build with -DKUI_NATIVE_EXIT_RULES=1"
#endif
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"island proof check failed at %u\n",__LINE__);exit(1);}} while(0)
enum { BYTES=8192u, HOOK=5000u, READERS=1000u, T=1600u };
static void half(unsigned char *p,uint16_t v) {p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static void word(unsigned char *p,uint32_t v) {half(p,(uint16_t)v);half(p+2u,(uint16_t)(v>>16));}
static uint16_t branch(uint16_t shape,uint32_t from,uint32_t to) {
    int32_t displacement=((int32_t)to-(int32_t)from-4)/2;
    return (uint16_t)(shape|((uint32_t)displacement&((shape&0xe000u)==0xa000u?4095u:255u)));
}
/* PC-relative loads by file offset; the load address is 4-byte aligned. */
static uint16_t mov_long(uint32_t from,uint32_t to) {
    uint32_t base=(from+4u)&~3u;
    CHECK(!(to&3u) && to>=base && to-base<=1020u);
    return (uint16_t)(0xd100u|((to-base)/4u));
}
static uint16_t mova(uint32_t from,uint32_t to) {
    uint32_t base=(from+4u)&~3u;
    CHECK(!(to&3u) && to>=base && to-base<=1020u);
    return (uint16_t)(0xc700u|((to-base)/4u));
}
static uint16_t mov_word(uint32_t from,uint32_t to) {
    CHECK(!(to&1u) && to>=from+4u && to-from-4u<=510u);
    return (uint16_t)(0x9200u|((to-from-4u)/2u));
}
/* One island at T: opener, delay slot, `halves` 2-byte constants, the
 * alignment halfword where needed, `words` 4-byte words. Every constant is
 * read by its own load before T (MOVA for words when `by_mova`). The
 * apparent branch into the hook sits in constant `source` (halves first,
 * then the low half of each word). Returns the island's end. */
struct island {uint32_t at[64];unsigned halves,words,count;uint32_t pad,end;};
static uint32_t fixture(unsigned char *d,uint16_t opener,uint16_t delay,unsigned halves,unsigned words,
    unsigned source,bool by_mova,struct island *s) {
    for(unsigned i=0;i<BYTES;i+=2u) half(d+i,9u);
    half(d+T,opener);half(d+T+2u,delay);
    uint32_t pos=T+4u,reader=READERS;s->count=0u;s->halves=halves;s->words=words;s->pad=0u;
    for(unsigned i=0;i<halves;i++,pos+=2u) {
        half(d+pos,(uint16_t)(0x1230u+i));s->at[s->count++]=pos;
        uint32_t from=pos-400u;
        half(d+from,mov_word(from,pos));
    }
    if(pos&3u) {s->pad=pos;half(d+pos,9u);pos+=2u;}
    for(unsigned i=0;i<words;i++,pos+=4u) {
        word(d+pos,UINT32_C(0x56781240)+i);s->at[s->count++]=pos;
        uint32_t from=reader;reader+=2u;
        half(d+from,by_mova?mova(from,pos):mov_long(from,pos));
    }
    CHECK(source<s->count);
    half(d+s->at[source],branch(0xa000u,s->at[source],HOOK+2u));
    s->end=pos;return pos;
}
static bool plain(const unsigned char *d,uint32_t load) {
    const struct kui_vmu_native_patch_window w[]={{load+HOOK,12u}};
    return kui_vmu_native_patch_no_interiors(d,BYTES,load,w,1u);
}
static bool proved(const unsigned char *d,uint32_t load) {
    const struct kui_vmu_native_patch_window w[]={{load+HOOK,12u}};
    bool batch=kui_vmu_native_patch_no_interiors_islands(d,BYTES,load,w,1u);
    CHECK(batch==kui_vmu_native_patch_no_interior_islands(d,BYTES,load,load+HOOK,12u));
    return batch;
}
static const uint32_t loads[]={UINT32_C(0x8c010000),UINT32_C(0xac010000),UINT32_C(0x0c010000)};
static void positive(void) {
    unsigned char d[BYTES];struct island s;
    const uint16_t openers[]={0x000bu,branch(0xa000u,T,3000u),0x412bu};
    for(unsigned l=0;l<3u;l++) for(unsigned o=0;o<3u;o++) for(unsigned shape=0;shape<4u;shape++) {
        unsigned halves=shape==0u?0u:shape==1u?2u:3u,words=shape==3u?0u:3u;
        for(unsigned source=0;source<halves+words;source++) for(unsigned m=0;m<2u;m++) {
            fixture(d,openers[o],9u,halves,words,source,m!=0u,&s);
            CHECK(!plain(d,loads[l]));
            CHECK(proved(d,loads[l]));
        }
    }
    /* A POP in the delay slot, as compilers emit. */
    fixture(d,0x000bu,0x6ef6u,3u,2u,1u,false,&s);CHECK(!plain(d,loads[0]) && proved(d,loads[0]));
    /* The island's own halfwords: a constant that reads as a branch into
     * the island, and one that reads as a load of the island, pass. */
    fixture(d,0x000bu,9u,3u,3u,0u,false,&s);
    half(d+s.at[1],branch(0x8900u,s.at[1],s.at[4]));
    CHECK(proved(d,loads[0]));
    fixture(d,0x000bu,9u,3u,3u,0u,false,&s);
    half(d+s.at[3]+2u,mov_long(s.at[3]+2u,s.at[5]));     /* upper half of a word: unread, dead */
    CHECK(proved(d,loads[0]));
    /* A second source inside a passed island needs no new proof. */
    fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
    half(d+s.at[3],branch(0xa000u,s.at[3],HOOK+4u));
    CHECK(!plain(d,loads[0]) && proved(d,loads[0]));
}
static void mutations(void) {
    unsigned char d[BYTES];struct island s;const uint32_t load=loads[0];
    /* A constant only a dead load reads. */
    fixture(d,0x000bu,9u,3u,2u,4u,false,&s);
    half(d+s.at[0],mov_word(s.at[0],s.at[2]));half(d+s.at[2]-400u,9u);
    CHECK(!proved(d,load));
    /* A word only a dead load reads. */
    fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
    half(d+s.at[2],mov_long(s.at[2],s.at[4]));
    for(uint32_t r=READERS;r<READERS+6u;r+=2u)
        if(d[r+1u]==0xd1u && ((r+4u)&~3u)+4u*d[r]==s.at[4]) half(d+r,9u);
    CHECK(!proved(d,load));
    /* A word whose upper half a live MOV.W reads ends the island before
     * it: the source before it still passes, the word is no constant. */
    fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
    half(d+s.at[4]+2u-400u,mov_word(s.at[4]+2u-400u,s.at[4]+2u));
    CHECK(proved(d,load));
    fixture(d,0x000bu,9u,2u,3u,4u,false,&s);
    half(d+s.at[4]+2u-400u,mov_word(s.at[4]+2u-400u,s.at[4]+2u));
    CHECK(!proved(d,load));
    /* A MOV.W reading half a word. */
    fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
    half(d+s.at[3]-400u,mov_word(s.at[3]-400u,s.at[3]));
    CHECK(!proved(d,load));
    /* A MOV.L reading the delay slot (an aligned delay slot). */
    {
        unsigned char e[BYTES];
        for(unsigned i=0;i<BYTES;i+=2u) half(e+i,9u);
        const uint32_t t=T+2u;
        half(e+t,0x000bu);half(e+t+2u,9u);
        half(e+t+4u,branch(0xa000u,t+4u,HOOK+2u));half(e+t-400u,mov_word(t-400u,t+4u));
        half(e+t+6u,0x1234u);half(e+t-398u,mov_word(t-398u,t+6u));
        CHECK(proved(e,load));
        half(e+READERS,mov_long(READERS,t+2u));
        CHECK(!proved(e,load));
    }
    /* The alignment halfword: 0009 or 0000 that nothing reads. Another
     * value refuses; a MOV.W reading it makes it a 2-byte constant (no
     * word load can name a halfword-aligned place). */
    fixture(d,0x000bu,9u,1u,2u,1u,false,&s);
    CHECK(s.pad && proved(d,load));
    half(d+s.pad,0u);CHECK(proved(d,load));
    half(d+s.pad,0x1234u);CHECK(!proved(d,load));
    half(d+s.pad-400u,mov_word(s.pad-400u,s.pad));CHECK(proved(d,load));
    /* A MOV.W reading the delay slot. */
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    half(d+T-300u,mov_word(T-300u,T+2u));
    CHECK(!proved(d,load));
    /* A branch into the island from outside; from its delay slot; into the
     * delay slot; a BSR into it. */
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    half(d+3000u,branch(0xa000u,3000u,s.at[1]));
    CHECK(!proved(d,load));
    fixture(d,0x000bu,branch(0x8900u,T+2u,s.at[1]),2u,2u,0u,false,&s);
    CHECK(!proved(d,load));
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    half(d+3000u,branch(0xa000u,3000u,T+2u));
    CHECK(!proved(d,load));
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    half(d+3000u,branch(0xb000u,3000u,s.at[2]));
    CHECK(!proved(d,load));
    /* An opener that is BRA into its own island. */
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    half(d+T,branch(0xa000u,T,s.at[1]));
    CHECK(!proved(d,load));
    /* An aligned RAM word anywhere naming the island, the delay slot, or
     * the island's own word naming itself; any alias. */
    const uint32_t aliases[]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    for(unsigned a=0;a<3u;a++) {
        fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
        word(d+3200u,((load&UINT32_C(0x1fffffff))+s.at[2])|aliases[a]);
        CHECK(!proved(d,load));
        fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
        word(d+3200u,((load&UINT32_C(0x1fffffff))+T+2u)|aliases[a]);
        CHECK(!proved(d,load));
        fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
        word(d+s.at[4],((load&UINT32_C(0x1fffffff))+s.at[3])|aliases[a]);
        CHECK(!proved(d,load));
    }
    /* A RAM word naming the opener itself is outside the guarded range. */
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    word(d+3200u,load+T);
    CHECK(proved(d,load));
    /* Openers that never open an island: BSR, JSR, BRAF, BSRF, RTE. */
    const uint16_t refused[]={branch(0xb000u,T,3000u),0x410bu,0x0123u,0x0103u,0x002bu};
    for(unsigned i=0;i<5u;i++) {
        fixture(d,refused[i],9u,2u,2u,0u,false,&s);
        CHECK(!proved(d,load));
    }
    /* A delay slot that is itself a transfer. */
    const uint16_t slots[]={0x000bu,0x002bu,0x412bu,0x410bu,0x0123u,0x0103u,branch(0xa000u,T+2u,3000u),
        branch(0xb000u,T+2u,3000u),branch(0x8900u,T+2u,T+100u),branch(0x8b00u,T+2u,T+100u),
        branch(0x8d00u,T+2u,T+100u),branch(0x8f00u,T+2u,T+100u)};
    for(unsigned i=0;i<sizeof(slots)/sizeof(slots[0]);i++) {
        fixture(d,0x000bu,slots[i],2u,2u,0u,false,&s);
        CHECK(!proved(d,load));
    }
    /* A window overlapping the guarded range. */
    fixture(d,0x000bu,9u,2u,3u,0u,false,&s);
    {
        const struct kui_vmu_native_patch_window w[]={{load+HOOK,12u},{load+s.at[3],4u}};
        CHECK(!kui_vmu_native_patch_no_interiors_islands(d,BYTES,load,w,2u));
        const struct kui_vmu_native_patch_window delay[]={{load+HOOK,12u},{load+T+2u,2u}};
        CHECK(!kui_vmu_native_patch_no_interiors_islands(d,BYTES,load,delay,2u));
        const struct kui_vmu_native_patch_window apart[]={{load+HOOK,12u},{load+T,2u}};
        CHECK(kui_vmu_native_patch_no_interiors_islands(d,BYTES,load,apart,2u));
    }
    /* A source vouched for only by a second island: a constant of another
     * island reads as a branch into the first. */
    fixture(d,0x000bu,9u,2u,2u,0u,false,&s);
    {
        const uint32_t t2=3600u;
        half(d+t2,0x000bu);half(d+t2+2u,9u);
        half(d+t2+4u,branch(0xa000u,t2+4u,s.at[1]));half(d+t2-400u,mov_word(t2-400u,t2+4u));
        CHECK(!proved(d,load));
    }
    /* An island more than 1,024 bytes from its opener: a chain of words,
     * each word's low half a MOV.L of the next, holds the source past the
     * limit. Only the first word has a live reader. */
    {
        for(unsigned i=0;i<BYTES;i+=2u) half(d+i,9u);
        half(d+T,0x000bu);half(d+T+2u,9u);
        uint32_t pos=T+4u;
        half(d+READERS,mov_long(READERS,pos));
        for(;pos<T+1100u;pos+=4u) {half(d+pos,mov_long(pos,pos+4u));half(d+pos+2u,0x5678u);}
        half(d+T+1060u,branch(0xa000u,T+1060u,HOOK+2u));
        CHECK(!proved(d,load));
    }
    /* No opener within 1,024 bytes behind the source. */
    {
        for(unsigned i=0;i<BYTES;i+=2u) half(d+i,9u);
        half(d+T,0x000bu);
        for(uint32_t pos=T+4u;pos<T+1040u;pos+=2u) half(d+pos,0x1234u);
        half(d+T+1036u,branch(0xa000u,T+1036u,HOOK+2u));
        CHECK(!proved(d,load));
    }
    /* MOVA counts as a word's read; half a word read by MOVA is impossible
     * (aligned), so a MOVA of the delay slot stands for its refusal. */
    fixture(d,0x000bu,9u,0u,3u,1u,true,&s);CHECK(proved(d,load));
}
/* Today's refusals stay refusals where no island holds the source, and the
 * two calls agree on programs with no apparent branch into the window. */
static void unchanged(void) {
    unsigned char d[BYTES];
    for(unsigned i=0;i<BYTES;i+=2u) half(d+i,9u);
    CHECK(plain(d,loads[0]) && proved(d,loads[0]));
    half(d+2000u,branch(0xa000u,2000u,HOOK+2u));
    CHECK(!plain(d,loads[0]) && !proved(d,loads[0]));
    half(d+1990u,0x000bu);
    CHECK(!plain(d,loads[0]) && !proved(d,loads[0]));      /* opened but unread */
    for(unsigned i=0;i<BYTES;i+=2u) half(d+i,9u);
    word(d+2400u,loads[0]+HOOK+4u);
    CHECK(!plain(d,loads[0]) && !proved(d,loads[0]));      /* a RAM word into the window */
}
/* Mutation notes: the proof's own window test is also made by the guard's
 * check after every pool (a window over the range refuses either way), and
 * its 1,024-byte search limit is implied by the island's own limit; both
 * stay as stated in the rule. */
int main(void) {
    positive();mutations();unchanged();
    printf("Island proof: %u checks passed\n",checks);
    return 0;
}
