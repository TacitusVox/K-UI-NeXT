/* SPDX-License-Identifier: GPL-3.0-only */
/* The late route bind (docs/cdda-f1-later-round-3-spec.md 3.4, 3.5, section
 * 4): include/kui/native_sdk_sci_late.h on authored images of both SDK
 * families, on one model of the console's memory:
 *   - the late rule and the mark (the auxiliary's front page runs the rule);
 *   - the stage's waiting route, kui_native_sdk_sci_late_wait(), and its
 *     condition, kui_native_sdk_sci_late_waits();
 *   - with the owner's originals as arguments (ID=PATH, the five programs of
 *     the spec's section 2), the image-only finder's roles, the mark of each
 *     file's vector and the late table's rows. No byte of an original is
 *     kept here: only the addresses and 32-bit marks of the spec's 3.1.
 * usage: test_native_sdk_sci_late [425=PATH 1284=PATH 1285=PATH 206=PATH 207=PATH] */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/hash.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/native_sdk_sci_runtime.h"

#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"late route check failed at line %u\n",__LINE__);exit(1);}} while(0)
static unsigned checks;

/* The console's memory, physical 0C000000 to 0D000000, in any of its views. */
#define RAM_BYTES 0x1000000u
static uint8_t *ram;
static uint32_t at(uint32_t address) {
    const uint32_t p=address&UINT32_C(0x1fffffff);
    if(p<UINT32_C(0x0c000000) || p-UINT32_C(0x0c000000)>RAM_BYTES-4u) {
        fprintf(stderr,"read outside RAM: %08x\n",(unsigned)address);exit(1);
    }
    return p-UINT32_C(0x0c000000);
}
static uint32_t rd(uint32_t address) {
    const uint8_t *q=ram+at(address);
    return (uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;
}
static void wr(uint32_t address,uint32_t value) {
    uint8_t *q=ram+at(address);for(unsigned i=0u;i<4u;i++)q[i]=(uint8_t)(value>>(8u*i));
}
/* The waiting route's publications, in order; an uncached read-back that
 * shows another word (0: the word written). */
static uint32_t published[8];
static unsigned publications;
static uint32_t stuck_at,stuck_value;
static uint32_t late_word(uint32_t address) {
    if(stuck_at && address==stuck_at)return stuck_value;
    return rd(address);
}
static void late_publish(uint32_t address) {CHECK(publications<8u);published[publications++]=address;}
#define KUI_NATIVE_SDK_SCI_LATE_WORD(address) late_word(address)
#define KUI_NATIVE_SDK_SCI_LATE_PUBLISH(address) late_publish(address)
#include "kui/native_sdk_sci_late.h"

#define LOAD UINT32_C(0x8c010000)
#define MOST UINT32_C(0x00c00000)
#define VBR UINT32_C(0x8c00f400)
#define REGION UINT32_C(0x8c4bf020)
/* The region in the host's memory: its record is its first eight words, its
 * three saved words vector600's 12 to 14 (offsets 0x530 to 0x538). */
static uint32_t *region_words(void) {return (uint32_t *)(void *)(ram+at(REGION));}

/* An authored SDK vector of either family. full: 24 words, scratch 20,
 * common 22; early: 13 words, scratch 11, common 12, its plain handler 0x34
 * past the vector and the exception stub's common word just before it. */
struct family {bool early;uint32_t vector,normal,fpu,original;unsigned words,scratch,common;};
static struct family authored(bool early,bool nesting) {
    struct family f;
    f.early=early;f.words=early?13u:24u;f.scratch=early?11u:20u;f.common=early?12u:22u;
    f.vector=early?LOAD+UINT32_C(0xf0f90):LOAD+UINT32_C(0x1ca1d4);
    f.normal=early?f.vector+UINT32_C(0x34):f.vector+UINT32_C(0x8c);
    f.fpu=early?f.vector+UINT32_C(0x180):f.vector+UINT32_C(0x1f4);
    f.original=early?f.vector+UINT32_C(0x314):f.vector-UINT32_C(0x130);
    for(unsigned w=0u;w<f.words;w++)wr(f.vector+4u*w,UINT32_C(0x6000a000)+UINT32_C(0x01010101)*w);
    wr(f.vector+4u*f.scratch,UINT32_C(0x11111111));
    wr(f.vector+4u*f.common,nesting?f.fpu:f.normal);
    if(early)wr(f.vector-4u,nesting?f.fpu:f.normal);
    return f;
}
/* The SDK's install routine: the image's vector copied to VBR+0x600, with
 * the copy's own scratch word. */
static void install(const struct family *f,uint32_t scratch) {
    for(unsigned w=0u;w<f->words;w++)wr(VBR+0x600u+4u*w,rd(f->vector+4u*w));
    wr(VBR+0x600u+4u*f->scratch,scratch);
}
/* The record the stage leaves for that family, at the heap call. */
static void record_for(uint32_t record[8],const struct family *f) {
    memset(record,0,8u*sizeof(record[0]));
    record[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=f->vector;record[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=f->normal;
    record[KUI_NATIVE_SDK_SCI_LATE_FPU]=f->fpu;record[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL]=f->original;
    record[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    record[KUI_NATIVE_SDK_SCI_LATE_MARK]=kui_native_sdk_sci_late_mark(f->vector,f->early);
}
static uint32_t rule(const uint32_t record[8],uint32_t fallback) {
    return kui_native_sdk_sci_late_rule(record,VBR,fallback,LOAD,MOST);
}
/* The mark by its definition: from the magic, each fixed word rotated in. */
static uint32_t mark_by_hand(const struct family *f) {
    uint32_t m=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    for(unsigned w=0u;w<f->words;w++)
        if(w!=f->scratch && w!=f->common)m=((m<<5)|(m>>27))^rd(f->vector+4u*w);
    return m;
}

static void late_rule_cases(bool early) {
    for(unsigned nesting=0u;nesting<2u;nesting++) {
        memset(ram,0,RAM_BYTES);
        struct family f=authored(early,nesting!=0u);
        CHECK(kui_native_sdk_sci_late_early(f.vector,f.normal)==early);
        uint32_t record[8];record_for(record,&f);
        CHECK(record[KUI_NATIVE_SDK_SCI_LATE_MARK]==mark_by_hand(&f));
        /* It holds on a copy equal to the image, with any scratch word. */
        install(&f,0u);CHECK(rule(record,f.original)==0u);
        install(&f,UINT32_C(0xfedcba98));CHECK(rule(record,f.original)==0u);
        /* Before the set-up the copy is empty: a STUB refusal at word 0. */
        for(unsigned w=0u;w<f.words;w++)wr(VBR+0x600u+4u*w,0u);
        CHECK(rule(record,f.original)==(uint32_t)KUI_NATIVE_SDK_SCI_LATE_STUB);
        install(&f,7u);
        /* ROLES. */
        uint32_t r[8];
        memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]^=1u;
        CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_SPARE]=1u;
        CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        CHECK(rule(record,0u)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        CHECK(rule(record,f.original+4u)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]+=2u;r[KUI_NATIVE_SDK_SCI_LATE_NORMAL]+=2u;
        CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=LOAD+MOST-92u;
        r[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]+(early?0x34u:0x8cu);
        CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=LOAD-4u;
        CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
        if(early) {
            /* An early vector less than 0x34 past the load address. */
            memcpy(r,record,sizeof(r));r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=LOAD+0x30u;
            r[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=LOAD+0x64u;
            CHECK(rule(r,f.original)==KUI_NATIVE_SDK_SCI_LATE_ROLES);
            /* At 0x34 it is not ROLES (the copy then differs: STUB). */
            r[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=LOAD+0x34u;r[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=LOAD+0x68u;
            CHECK((rule(r,f.original)&0xffu)==KUI_NATIVE_SDK_SCI_LATE_STUB);
        }
        /* STUB for each fixed word alone, with its index in bits 8 up, and
         * in bits 16 to 20 once shifted into the state word. */
        for(unsigned w=0u;w<f.words;w++) {
            if(w==f.scratch || w==f.common)continue;
            const uint32_t a=VBR+0x600u+4u*w,was=rd(a);
            wr(a,was^UINT32_C(0x00010000));
            const uint32_t got=rule(record,f.original);
            CHECK(got==((uint32_t)KUI_NATIVE_SDK_SCI_LATE_STUB|w<<8));
            const uint32_t state=got<<KUI_NATIVE_SDK_SCI_LATE_REFUSAL_SHIFT;
            CHECK((state&~KUI_NATIVE_SDK_SCI_LATE_REFUSAL_MASK)==0u);
            CHECK((state>>8&7u)==KUI_NATIVE_SDK_SCI_LATE_STUB && (state>>16&31u)==w);
            wr(a,was);
        }
        CHECK(rule(record,f.original)==0u);
        /* COMMON. */
        const uint32_t live_common=VBR+0x600u+4u*f.common,image_common=f.vector+4u*f.common;
        const uint32_t chosen=nesting?f.fpu:f.normal,other=nesting?f.normal:f.fpu;
        wr(live_common,f.original);CHECK(rule(record,f.original)==KUI_NATIVE_SDK_SCI_LATE_COMMON);
        wr(live_common,chosen);
        wr(image_common,f.original);CHECK(rule(record,f.original)==KUI_NATIVE_SDK_SCI_LATE_COMMON);
        wr(image_common,chosen);
        if(early) {
            /* Live other than the image's (both proved handlers). */
            wr(live_common,other);CHECK(rule(record,f.original)==KUI_NATIVE_SDK_SCI_LATE_COMMON);
            wr(live_common,chosen);
            /* The stub's word before the vector other than the live one. */
            wr(f.vector-4u,other);CHECK(rule(record,f.original)==KUI_NATIVE_SDK_SCI_LATE_COMMON);
            wr(f.vector-4u,chosen);
        } else {
            /* The full family's live common word is either handler. */
            wr(live_common,other);CHECK(rule(record,f.original)==0u);
            wr(live_common,chosen);
        }
        CHECK(rule(record,f.original)==0u);
        /* MARK_LOST: the image and the copy changed alike in one fixed word
         * after the mark was taken. */
        wr(f.vector+4u,rd(f.vector+4u)^UINT32_C(0x80));wr(VBR+0x604u,rd(VBR+0x604u)^UINT32_C(0x80));
        CHECK(rule(record,f.original)==KUI_NATIVE_SDK_SCI_LATE_MARK_LOST);
    }
}

/* The stage's waiting route on the region, with the family the finder
 * proved: the record, then the default and the vector base, then the
 * cookie, each read back, and nothing else written. */
static void wait_cases(void) {
    static uint8_t before[RAM_BYTES];
    for(unsigned early=0u;early<2u;early++) {
        memset(ram,0,RAM_BYTES);
        struct family f=authored(early!=0u,false);
        const struct kui_native_sdk_sci_family proved={f.vector,f.normal,f.fpu,f.original};
        const uint32_t exec=f.vector-LOAD+0x400u;
        uint32_t *region=region_words(),*saved=region+0x500u/4u;
        memcpy(before,ram,RAM_BYTES);publications=0u;stuck_at=0u;
        CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,&proved,LOAD,exec)==0u);
        CHECK(publications==3u && published[0]==REGION && published[1]==REGION+KUI_NATIVE_SDK_SCI_DEFAULT_OFFSET &&
              published[2]==REGION+KUI_NATIVE_SDK_SCI_COOKIE_OFFSET);
        uint32_t want[8];record_for(want,&f);
        CHECK(!memcmp(region,want,sizeof(want)));
        CHECK(saved[KUI_NATIVE_SDK_SCI_COOKIE_INDEX]==KUI_NATIVE_SDK_SCI_COOKIE &&
              saved[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX]==f.original && saved[KUI_NATIVE_SDK_SCI_VBR_INDEX]==VBR);
        /* Nothing else: every other byte of memory as it was. */
        unsigned other=0u;
        for(uint32_t o=0u;o<RAM_BYTES;o++) {
            const uint32_t a=UINT32_C(0x8c000000)+o;
            if((a>=REGION && a<REGION+32u) || (a>=REGION+0x530u && a<REGION+0x53cu))continue;
            other+=ram[o]!=before[o];
        }
        CHECK(other==0u);
        /* In order: a read-back that fails stops the steps after it. */
        static const struct {uint32_t at;uint32_t detail;unsigned publications;} back[]={
            {REGION|UINT32_C(0x20000000),0x0fu,1u},
            {(REGION+KUI_NATIVE_SDK_SCI_VBR_OFFSET)|UINT32_C(0x20000000),8u,2u},
            {(REGION+KUI_NATIVE_SDK_SCI_COOKIE_OFFSET)|UINT32_C(0x20000000),9u,3u}};
        for(unsigned k=0u;k<3u;k++) {
            memset(region,0,32u);saved[12]=saved[13]=saved[14]=0u;publications=0u;
            stuck_at=back[k].at;stuck_value=UINT32_C(0x12345678);
            CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,&proved,LOAD,exec)==back[k].detail);
            CHECK(publications==back[k].publications);
            CHECK(!saved[KUI_NATIVE_SDK_SCI_COOKIE_INDEX]==(k<2u));
            CHECK(!saved[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX]==(k<1u));
        }
        stuck_at=0u;
        /* 0x0D: no family in the image, or its roles out of place; nothing
         * written. */
        struct kui_native_sdk_sci_family bad;
        for(unsigned k=0u;k<6u;k++) {
            memset(region,0,32u);saved[12]=saved[13]=saved[14]=0u;publications=0u;
            bad=proved;
            const struct kui_native_sdk_sci_family *p=&bad;
            switch(k) {
            case 0: p=NULL; break;
            case 1: bad.vector+=2u; break;
            case 2: bad.vector=LOAD-4u; break;
            case 3: bad.vector=LOAD+exec-92u; break;
            case 4: bad.original=0u; break;
            default: bad.original|=1u; break;
            }
            CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,p,LOAD,exec)==0x0du);
            CHECK(!publications && !region[0] && !region[4] && !saved[12] && !saved[13] && !saved[14]);
        }
        if(early) {
            bad=proved;bad.vector=LOAD+0x30u;bad.normal=LOAD+0x64u;publications=0u;
            CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,&bad,LOAD,exec)==0x0du);
            CHECK(!publications);
        }
        /* 0x0E: a nonzero word among the region's first eight. */
        for(unsigned i=0u;i<8u;i++) {
            memset(region,0,32u);saved[12]=saved[13]=saved[14]=0u;publications=0u;
            region[i]=1u;
            CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,&proved,LOAD,exec)==0x0eu);
            CHECK(!publications && !saved[12] && !saved[13] && !saved[14]);
            for(unsigned j=0u;j<8u;j++)CHECK(region[j]==(j==i?1u:0u));
        }
    }
}

/* The stage's condition: a listed image with the discovery at -1 waits;
 * an unlisted image, a known owner's refusal, a bad vector base and an SR
 * without MD or the mask at 15 each keep today's detail. */
static void condition_cases(void) {
    const struct kui_native_sdk_sci_late_row *row=&kui_native_sdk_sci_late_rows[1];
    const uint32_t sr=UINT32_C(0x600000f0);
    CHECK(kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,row->sha256,true,sr));
    for(unsigned i=0u;i<5u;i++)
        CHECK(kui_native_sdk_sci_late_waits(true,-1,kui_native_sdk_sci_late_rows[i].bytes,
            kui_native_sdk_sci_late_rows[i].bytes,kui_native_sdk_sci_late_rows[i].sha256,true,UINT32_C(0x400000f1)));
    uint8_t other[32];memcpy(other,row->sha256,32u);other[31]^=1u;
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,other,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes+4u,row->bytes+4u,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes+4u,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,NULL,true,sr));
    /* A known owner's refusal (the exact owners knew it: not unknown), or
     * the discovery's other answers. */
    CHECK(!kui_native_sdk_sci_late_waits(false,-1,row->bytes,row->bytes,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,0,row->bytes,row->bytes,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,1,row->bytes,row->bytes,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-2,row->bytes,row->bytes,row->sha256,true,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,row->sha256,false,sr));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,row->sha256,true,UINT32_C(0x600000e0)));
    CHECK(!kui_native_sdk_sci_late_waits(true,-1,row->bytes,row->bytes,row->sha256,true,UINT32_C(0x200000f0)));
    /* The vector bases the stage asks about. */
    CHECK(kui_native_sdk_sci_vbr_address(VBR));
    CHECK(!kui_native_sdk_sci_vbr_address(VBR+4u));
}

/* The five originals (spec 2, 3.1): the late table's row, the finder's
 * roles and the mark of the file's vector (the file is the image at the
 * heap call: late-points.jsonl, template_words_changed_mask 0). */
static const struct {const char *id;uint32_t bytes,vector,normal,fpu,original,mark;bool early;} originals[]={
    {"425",2064580u,0x8c1da1d4u,0x8c1da260u,0x8c1da3c8u,0x8c1da0a4u,0x1c2170d1u,false},
    {"1284",1033152u,0x8c100fa0u,0x8c100fd4u,0x8c101120u,0x8c1012b4u,0x02bec91eu,true},
    {"1285",1032768u,0x8c100e68u,0x8c100e9cu,0x8c100fe8u,0x8c10117cu,0x02becac6u,true},
    {"206",3712448u,0x8c045b68u,0x8c045b9cu,0x8c045ce8u,0x8c045e7cu,0x02aa85c6u,true},
    {"207",3755200u,0x8c045b68u,0x8c045b9cu,0x8c045ce8u,0x8c045e7cu,0x02aa85c6u,true},
};
static unsigned original_case(const char *arg) {
    const char *eq=strchr(arg,'=');
    CHECK(eq!=NULL);
    unsigned k=0u;
    for(;k<sizeof(originals)/sizeof(originals[0]);k++)
        if(strlen(originals[k].id)==(size_t)(eq-arg) && !strncmp(arg,originals[k].id,(size_t)(eq-arg)))break;
    CHECK(k<sizeof(originals)/sizeof(originals[0]));
    FILE *file=fopen(eq+1,"rb");CHECK(file!=NULL);
    memset(ram,0,RAM_BYTES);
    const size_t n=fread(ram+at(LOAD),1u,RAM_BYTES-at(LOAD),file);fclose(file);
    CHECK(n>=originals[k].bytes);
    /* The image is the file, or a zero-tail row's prefix. */
    const uint32_t bytes=originals[k].bytes;
    memset(ram+at(LOAD)+bytes,0,n-bytes);
    struct kui_sha256 s;uint8_t digest[32];
    kui_sha256_init(&s);kui_sha256_update(&s,ram+at(LOAD),bytes);kui_sha256_digest(&s,digest);
    CHECK(kui_native_sdk_sci_late_row(digest,bytes));
    struct kui_native_sdk_sci_family f;
    CHECK(kui_native_sdk_sci_family_find(ram+at(LOAD),bytes,LOAD,&f)==1);
    CHECK(f.vector==originals[k].vector && f.normal==originals[k].normal && f.fpu==originals[k].fpu &&
          f.original==originals[k].original);
    CHECK(kui_native_sdk_sci_late_early(f.vector,f.normal)==originals[k].early);
    const uint32_t mark=kui_native_sdk_sci_late_mark(f.vector,originals[k].early);
    CHECK(mark==originals[k].mark);
    /* The waiting route on that image leaves that record. */
    uint32_t *region=region_words(),*saved=region+0x500u/4u;publications=0u;
    CHECK(kui_native_sdk_sci_late_wait(region,saved,REGION,VBR,&f,LOAD,bytes)==0u);
    CHECK(region[KUI_NATIVE_SDK_SCI_LATE_MARK]==mark && region[KUI_NATIVE_SDK_SCI_LATE_VECTOR]==f.vector);
    printf("  %s: %u bytes, listed; vector %08x, plain %08x, nesting %08x, default %08x, %s family; mark %08x\n",
        originals[k].id,(unsigned)bytes,(unsigned)f.vector,(unsigned)f.normal,(unsigned)f.fpu,(unsigned)f.original,
        originals[k].early?"early":"full",(unsigned)mark);
    return k;
}

int main(int argc,char **argv) {
    ram=calloc(1u,RAM_BYTES);CHECK(ram!=NULL);
    CHECK(sizeof(kui_native_sdk_sci_late_rows)/sizeof(kui_native_sdk_sci_late_rows[0])==5u);
    late_rule_cases(false);
    late_rule_cases(true);
    wait_cases();
    condition_cases();
    unsigned seen=0u;
    for(int i=1;i<argc;i++)seen|=1u<<original_case(argv[i]);
    printf("late route: %u checks; the rule and the mark on both families (ROLES, STUB per word, COMMON, MARK_LOST); "
           "the waiting route's order and its details 0x0D, 0x0E, 0x0F, 8, 9; its condition; originals %u of 5\n",
           checks,(unsigned)__builtin_popcount(seen));
    free(ram);
    return 0;
}
