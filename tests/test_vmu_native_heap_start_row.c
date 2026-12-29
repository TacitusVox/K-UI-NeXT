/* SPDX-License-Identifier: GPL-3.0-only */
/* The reviewed start-up pool rows' check (docs/cdda-f1-pool-table.md, 7.2
 * and 7.6 check 1): an authored program and row that pass, with the exact
 * call record; one refusal for each of the check's eight lines (for line 3
 * both a proved call and a two-answer call); and the listed-image test.
 * The table's own rows are checked against the owner's programs by the
 * build's evidence script. Run by tests/run_native_exit_rules.sh in its
 * rules, layout and heap states (KUI_NATIVE_EXIT_RULES). With the zero
 * tail (KUI_NATIVE_ZERO_TAIL, docs/cdda-f1-later-round-1-spec.md 3.4) a
 * row with `whole` takes family 5 at line 2, and the extent takes an
 * authored zero-tail file. With the late route bind (KUI_NATIVE_LATE_ROUTE,
 * docs/cdda-f1-later-round-3-spec.md 3.2) its four rows, each also in the
 * late table; given the originals (KUI_TEST_LATE_1284, KUI_TEST_LATE_1285,
 * KUI_TEST_LATE_206, KUI_TEST_LATE_207: paths to their 1ST_READ.BIN), each
 * passes lines 1 to 8 with its row's record. With S2
 * (KUI_NATIVE_ZERO_TAIL_MARKS, docs/cdda-s2-prefix-sha-spec.md 3.2 and 6) the
 * extent takes K-UI's marks, made from the file by kui_sha256_prefix_hash:
 * every answer is the same, with and without the marks' states; marks of
 * another buffer, no marks, or marks of fewer bytes than the prefix refuse;
 * and the prefix's digest is exact for any prefix length (zero-tail files
 * whose prefix is any 32-byte multiple, on either side of a 64-byte block and
 * of a 64 KiB mark, and the resumed digest itself for every length in
 * windows around those marks). With the entry root (KUI_NATIVE_ENTRY_ROOT,
 * docs/cdda-group-e-round-1-spec.md 3.3) Re-Volt's three zero-tail rows hold
 * the spec's values and each passes lines 1 to 8 and the extent on an
 * authored file of its shape. With the pool buffers (KUI_NATIVE_POOL_BUFFERS,
 * docs/cdda-4-wheel-thunder-study.md 2.3 and 5) 4 Wheel Thunder's two rows
 * hold the page's values, each passes on an authored file of its shape, and
 * each part of the wrapped heap start broken alone refuses. */
#include "../src/core/vmu_native_heap.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#if !KUI_VMU_NATIVE_HEAP_REVIEWED
#error "The start-up pool rows are compiled with the exit rules only"
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
#include "kui/hash.h"
#include "kui/native_sdk_sci_late.h"
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
enum {LATE_ROWS=4u,LATE_TAILS=2u};
#else
enum {LATE_ROWS=2u,LATE_TAILS=0u};
#endif
#else
enum {LATE_ROWS=0u,LATE_TAILS=0u};
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL && defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
enum {ENTRY_ROWS=3u};
#else
enum {ENTRY_ROWS=0u};
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
enum {VPOINT_ROWS=2u};
#else
enum {VPOINT_ROWS=0u};
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
enum {POOL_ROWS=2u};
#else
enum {POOL_ROWS=0u};
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
enum {PD202_ROWS=1u};
#else
enum {PD202_ROWS=0u};
#endif
#if defined(KUI_NATIVE_HYDRO_US) && KUI_NATIVE_HYDRO_US
enum {HYDRO_US_ROWS=1u};
#else
enum {HYDRO_US_ROWS=0u};
#endif
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"start-up pool row failed at line %u\n",__LINE__);exit(1);}} while(0)
enum {BYTES=0x3001};
static _Alignas(8) uint8_t image[BYTES];
static const uint32_t base=UINT32_C(0x8c010000);
static void put16(size_t at,uint16_t v) {image[at]=(uint8_t)v;image[at+1]=(uint8_t)(v>>8);}
static void put32(size_t at,uint32_t v) {put16(at,(uint16_t)v);put16(at+2u,(uint16_t)(v>>16));}
static void load_literal(size_t op,unsigned reg,size_t at,uint32_t value) {
    size_t pc=(op+4u)&~3u;CHECK(at>=pc && !(at&3u) && at-pc<=1020u);
    put16(op,(uint16_t)(0xd000u|(reg<<8)|((at-pc)/4u)));put32(at,value);
}
/* The dispatch-table allocator of tests/test_vmu_native_heap.c at 0x800,
 * its one pointer copy (the slot) at 0x700. */
static struct kui_vmu_native_heap program(void) {
    memset(image,0,sizeof(image));
    for(unsigned i=0;i<sizeof(heap_words)/sizeof(heap_words[0]);i++)
        put16(0x800u+heap_words[i].offset,heap_words[i].value);
    const size_t literal_at=(0x800u+0x220u)&~3u;
    const unsigned op[]={6,8,0xe,0x1a,0x1c,0x2e,0x46,0x4e,0xfa};
    const unsigned reg[]={2,3,1,4,2,2,5,2,14};
    const uint32_t value[]={0x0c70002c,0x0c700024,0x0c700028,0x0c700000,
        0x0c700020,0x0c700024,0x0c6ffffc,0x0c012100,0x0c700020};
    for(unsigned i=0;i<9u;i++)load_literal(0x800u+op[i],reg[i],literal_at+4u*i,0x80000000u|value[i]);
    put32(0x2100u,0x8c0108e2u);put32(0x2104u,0x8c0109b0u);
    put32(0x700u,0x8c010800u);
    struct kui_vmu_native_heap h;
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),base,&h)==KUI_VMU_NATIVE_HEAP_FOUND);
    CHECK(h.family==KUI_VMU_NATIVE_HEAP_TAIL32 && h.initializer_slot==0x8c010700u && h.initializer_target==0x8c010800u);
    /* The start-up call: the slot's load into R1 at 0x404, jsr @r1 at 0x406.
     * Nothing before it sets R4 or R5, so the ordinary proof finds no call. */
    load_literal(0x404u,1u,0x700u,h.initializer_target);put16(0x406u,0x410bu);put16(0x408u,0x0009u);
    return h;
}
static const struct start_row authored={BYTES,{0},UINT32_C(0x8c010404),UINT32_C(0x8c010406),
    UINT32_C(0x8c500020),UINT32_C(0x00afffe0)START_ROW_WHOLE(0u)};
static struct kui_vmu_native_heap_call out;
static bool row_check(const struct kui_vmu_native_heap *h,const struct start_row *row) {
    memset(&out,0xa5,sizeof(out));
    struct kui_vmu_native_heap_call before=out;
    const bool given=start_row_call(image,sizeof(image),h,row,&out);
    if(!given)CHECK(!memcmp(&out,&before,sizeof(out)));
    return given;
}
/* A row with one field moved. */
static struct start_row moved(uint32_t load,uint32_t call,uint32_t begin,uint32_t pool_bytes) {
    struct start_row row=authored;row.load=load;row.call=call;row.begin=begin;row.pool_bytes=pool_bytes;return row;
}
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
#include "kui/sha256_prefix.h"
#define TEST_MARKS(x) ,x
/* The extent as K-UI's launch check calls it: marks made from the file's n
 * bytes. The same row and file without the marks' states (the form a failed
 * allocation leaves) give the same answer. */
static bool row_extent(const struct start_row *row,const uint8_t *file,size_t n,uint32_t load) {
    struct kui_sha256_prefix m={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&m,file,n,whole);
    CHECK(m.marks!=NULL && m.count==n/KUI_SHA256_PREFIX_STRIDE+1u);
    const bool given=start_row_extent(row,file,n,load,&m);
    struct kui_sha256 *saved=m.marks;const size_t count=m.count;m.marks=NULL;m.count=0u;
    CHECK(start_row_extent(row,file,n,load,&m)==given);
    m.marks=saved;m.count=count;kui_sha256_prefix_free(&m);
    return given;
}
#else
#define TEST_MARKS(x)
#define row_extent start_row_extent
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The extent (spec 3.4) on an authored file: a 0x1800-byte prefix, then
 * 0x800 bytes of zeros ending in the marker 0xDEADDEAD, whose one word
 * MOV.L @(disp,PC),R15 loads; the row lists the prefix. */
enum {ZT_BYTES=0x2000u,ZT_PREFIX=0x1800u,ZT_WORD=0x100u,ZT_LOAD=0xc0u};
static _Alignas(8) uint8_t tail_file[ZT_BYTES+4u];
static void tail_put32(size_t at,uint32_t v) {for(unsigned i=0;i<4u;i++)tail_file[at+i]=(uint8_t)(v>>(8u*i));}
static void tail_image(void) {
    memset(tail_file,0,sizeof(tail_file));
    tail_put32(ZT_BYTES-4u,UINT32_C(0xdeaddead));
    tail_put32(ZT_WORD,base+ZT_BYTES-4u);
    const uint16_t op=(uint16_t)(0xdf00u|(ZT_WORD-((ZT_LOAD+4u)&~3u))/4u);
    tail_file[ZT_LOAD]=(uint8_t)op;tail_file[ZT_LOAD+1u]=(uint8_t)(op>>8);
    tail_file[0x10u]=0x5au;
}
static struct start_row tail_row(void) {
    struct start_row row={ZT_PREFIX,{0},0u,0u,base+ZT_PREFIX,0x00100000u START_ROW_WHOLE(ZT_BYTES)};
    struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,tail_file,ZT_PREFIX);kui_sha256_digest(&s,row.sha256);
    return row;
}
static void zero_tail_extent(void) {
    tail_image();
    const struct start_row row=tail_row();
    CHECK(kui_vmu_native_program_zero_tail(tail_file,ZT_BYTES,base,ZT_PREFIX));
    /* The row's file passes; its P2 alias names the same load. */
    CHECK(row_extent(&row,tail_file,ZT_BYTES,base));
    CHECK(row_extent(&row,tail_file,ZT_BYTES,base|UINT32_C(0x20000000)));
    /* A file one byte longer. */
    CHECK(!row_extent(&row,tail_file,ZT_BYTES+1u,base));
    /* A changed prefix byte. */
    tail_file[0x10u]^=1u;CHECK(!row_extent(&row,tail_file,ZT_BYTES,base));tail_file[0x10u]^=1u;
    /* A changed tail byte. */
    tail_file[ZT_PREFIX+0x40u]=1u;CHECK(!row_extent(&row,tail_file,ZT_BYTES,base));tail_file[ZT_PREFIX+0x40u]=0u;
    /* A row whose begin is not the prefix's end. */
    struct start_row moved_begin=row;moved_begin.begin+=32u;CHECK(!row_extent(&moved_begin,tail_file,ZT_BYTES,base));
    /* A row without whole. */
    struct start_row no_whole=row;no_whole.whole=0u;CHECK(!row_extent(&no_whole,tail_file,ZT_BYTES,base));
    CHECK(row_extent(&row,tail_file,ZT_BYTES,base));
    /* The public entry: no table row lists the authored file. */
    size_t cut=0u;
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,tail_file,ZT_BYTES,whole);
#endif
    CHECK(!kui_vmu_native_heap_start_row_extent(tail_file,ZT_BYTES,base TEST_MARKS(&marks),&cut) && !cut);
    CHECK(!kui_vmu_native_heap_start_row_extent(NULL,ZT_BYTES,base TEST_MARKS(&marks),&cut));
    CHECK(!kui_vmu_native_heap_start_row_extent(tail_file,ZT_BYTES,base TEST_MARKS(&marks),NULL));
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
    /* S2: the row passes with the file's own marks; marks of another buffer
     * with the same bytes, no marks, and marks of fewer bytes than the prefix
     * refuse it. */
    CHECK(start_row_extent(&row,tail_file,ZT_BYTES,base,&marks));
    {
        static _Alignas(8) uint8_t copy[sizeof(tail_file)];memcpy(copy,tail_file,sizeof(copy));
        struct kui_sha256_prefix other={0};
        kui_sha256_prefix_hash(&other,copy,ZT_BYTES,whole);
        CHECK(!start_row_extent(&row,tail_file,ZT_BYTES,base,&other));
        CHECK(start_row_extent(&row,copy,ZT_BYTES,base,&other));
        kui_sha256_prefix_free(&other);
        CHECK(!start_row_extent(&row,tail_file,ZT_BYTES,base,NULL));
        struct kui_sha256_prefix shorter={0};
        kui_sha256_prefix_hash(&shorter,tail_file,ZT_PREFIX-32u,whole);
        CHECK(!start_row_extent(&row,tail_file,ZT_BYTES,base,&shorter));
        kui_sha256_prefix_free(&shorter);
        kui_sha256_prefix_hash(&shorter,tail_file,ZT_PREFIX,whole);
        CHECK(start_row_extent(&row,tail_file,ZT_BYTES,base,&shorter));
        kui_sha256_prefix_free(&shorter);
    }
    kui_sha256_prefix_free(&marks);
#endif
    /* The table: four zero-tail rows (and Re-Volt's three with the entry
     * root), each tail 131,044 bytes and its pool
     * 32-byte aligned; every other row whole 0. */
    unsigned tails=0u;
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++) {
        if(!start_rows[i].whole) continue;
        ++tails;
        CHECK(start_rows[i].whole-start_rows[i].bytes==131044u && !(start_rows[i].begin&31u));
    }
    CHECK(tails==4u+LATE_TAILS+ENTRY_ROWS);
    puts("Start-up pool row: the zero-tail extent takes the authored file and refuses each named change");
}
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
/* S2, any prefix length: an authored zero-tail file of Dave Mirra US's whole
 * size, whose prefix is filled with bytes 0x40 to 0x7f (no branch, PC load or
 * address word reaches the tail) apart from the stack word and its load. */
enum {SW_BYTES=3886244u};
static uint8_t *sweep_file;
static void sweep_image(size_t prefix) {
    uint32_t x=UINT32_C(0x2468ace1)^(uint32_t)prefix;
    memset(sweep_file,0,SW_BYTES);
    for(size_t at=0x200u;at<prefix;at++) {x=x*1664525u+1013904223u;sweep_file[at]=(uint8_t)(0x40u|(x>>26));}
    const uint32_t mark=UINT32_C(0xdeaddead),stack=base+SW_BYTES-4u;
    for(unsigned i=0;i<4u;i++) {sweep_file[SW_BYTES-4u+i]=(uint8_t)(mark>>(8u*i));sweep_file[ZT_WORD+i]=(uint8_t)(stack>>(8u*i));}
    const uint16_t op=(uint16_t)(0xdf00u|(ZT_WORD-((ZT_LOAD+4u)&~3u))/4u);
    sweep_file[ZT_LOAD]=(uint8_t)op;sweep_file[ZT_LOAD+1u]=(uint8_t)(op>>8);
}
static void prefix_sweep(void) {
    sweep_file=malloc(SW_BYTES);CHECK(sweep_file!=NULL);
    /* Every prefix a multiple of 32, the zero-tail check's own alignment:
     * 0 and 32 past a 64-byte block, below, at and past a 64 KiB mark, and
     * Vigilante 8 US's 3,399,328 (32 past a block) and Dave Mirra US's
     * 3,755,200. */
    static const size_t prefixes[]={0x300u,0x320u,65536u-64u,65536u-32u,65536u,65536u+32u,65536u+64u,
        2u*65536u+96u,5u*65536u+32u,3399328u-32u,3399328u,3399328u+32u,51u*65536u,SW_BYTES-131044u};
    unsigned passed=0u;
    for(size_t q=0;q<sizeof(prefixes)/sizeof(prefixes[0]);q++) {
        const size_t prefix=prefixes[q];
        CHECK(!(prefix&31u) && (base+prefix)%32u==0u && prefix+36u<=SW_BYTES);
        sweep_image(prefix);
        CHECK(kui_vmu_native_program_zero_tail(sweep_file,SW_BYTES,base,prefix));
        struct start_row row={(uint32_t)prefix,{0},0u,0u,base+(uint32_t)prefix,0x00100000u START_ROW_WHOLE(SW_BYTES)};
        struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,sweep_file,prefix);kui_sha256_digest(&s,row.sha256);
        CHECK(row_extent(&row,sweep_file,SW_BYTES,base));
        /* The resumed digest hashed only the part past the last mark. */
        struct kui_sha256_prefix m={0};uint8_t whole[32],digest[32];size_t rehashed=0u;
        kui_sha256_prefix_hash(&m,sweep_file,SW_BYTES,whole);
        CHECK(kui_sha256_prefix_digest(&m,sweep_file,prefix,digest,&rehashed) &&
            rehashed==prefix%KUI_SHA256_PREFIX_STRIDE && !memcmp(digest,row.sha256,32u));
        kui_sha256_prefix_free(&m);
        /* One changed digest byte refuses. */
        row.sha256[31]^=1u;CHECK(!row_extent(&row,sweep_file,SW_BYTES,base));
        ++passed;
    }
    /* The resumed digest for every prefix length in windows around 0, the
     * first, fifth and 51st 64 KiB marks, Vigilante 8 US's prefix and the
     * file's end, against one plain streaming pass over the same bytes. */
    struct kui_sha256_prefix m={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&m,sweep_file,SW_BYTES,whole);
    static const size_t windows[][2]={{0u,130u},{65536u-130u,65536u+130u},{5u*65536u-70u,5u*65536u+70u},
        {51u*65536u-70u,51u*65536u+70u},{3399328u-130u,3399328u+130u},{SW_BYTES-130u,SW_BYTES}};
    struct kui_sha256 run;kui_sha256_init(&run);size_t at=0u,lengths=0u;
    for(size_t w=0;w<sizeof(windows)/sizeof(windows[0]);w++) {
        kui_sha256_update(&run,sweep_file+at,windows[w][0]-at);at=windows[w][0];
        for(;;) {
            struct kui_sha256 copy=run;uint8_t expect[32],got[32];size_t rehashed=0u;
            kui_sha256_digest(&copy,expect);
            CHECK(kui_sha256_prefix_digest(&m,sweep_file,at,got,&rehashed) && !memcmp(got,expect,32u) &&
                rehashed==at%KUI_SHA256_PREFIX_STRIDE);
            ++lengths;
            if(at==windows[w][1]) break;
            kui_sha256_update(&run,sweep_file+at,1u);++at;
        }
    }
    CHECK(!memcmp(whole,m.whole,32u));
    kui_sha256_prefix_free(&m);free(sweep_file);sweep_file=NULL;
    printf("Start-up pool row: S2's marks give the exact prefix digest: %u zero-tail prefixes pass and refuse a "
        "changed digest; %zu prefix lengths equal one plain pass\n",passed,lengths);
}
#endif
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* The late rows (spec 3.2): the late table's Suzuki and Dave Mirra rows are
 * start rows with the spec's values; F1 Racing Championship's is not one. */
static const struct {uint32_t load,call,begin,pool_bytes,whole;const char *name;} late_values[5]={
    {0u,0u,0u,0u,0u,"425"},
    {UINT32_C(0x8c0aa8b8),UINT32_C(0x8c0aa8c0),UINT32_C(0x8c23f500),UINT32_C(0x00dc0b00),0u,"1284"},
    {UINT32_C(0x8c0aaa98),UINT32_C(0x8c0aaaa0),UINT32_C(0x8c23f3e0),UINT32_C(0x00dc0c20),0u,"1285"},
    {UINT32_C(0x8c1417cc),UINT32_C(0x8c1417d4),UINT32_C(0x8c39a5c0),UINT32_C(0x00c65a40),3843492u,"206"},
    {UINT32_C(0x8c14790c),UINT32_C(0x8c147914),UINT32_C(0x8c3a4cc0),UINT32_C(0x00c5b340),3886244u,"207"}};
static void late_rows(void) {
    CHECK(!start_row_for(kui_native_sdk_sci_late_rows[0].sha256,kui_native_sdk_sci_late_rows[0].bytes));
    unsigned originals=0u;
    for(unsigned i=1u;i<1u+LATE_ROWS;i++) {
        const struct start_row *row=start_row_for(kui_native_sdk_sci_late_rows[i].sha256,kui_native_sdk_sci_late_rows[i].bytes);
        CHECK(row && row->load==late_values[i].load && row->call==late_values[i].call &&
            row->begin==late_values[i].begin && row->pool_bytes==late_values[i].pool_bytes);
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
        CHECK(row->whole==late_values[i].whole);
#endif
        char name[32];snprintf(name,sizeof(name),"KUI_TEST_LATE_%s",late_values[i].name);
        const char *path=getenv(name);
        if(!path || !*path)continue;
        FILE *file=fopen(path,"rb");CHECK(file!=NULL);
        CHECK(!fseek(file,0,SEEK_END));const long size=ftell(file);CHECK(size>0 && !fseek(file,0,SEEK_SET));
        uint8_t *file_bytes=malloc((size_t)size);CHECK(file_bytes && fread(file_bytes,1u,(size_t)size,file)==(size_t)size);
        fclose(file);
        size_t n=(size_t)size;
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
        /* A zero-tail row's file: the row names its prefix. */
        if(late_values[i].whole) {
            size_t cut=0u;
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
            /* S2: with marks of the whole file, as K-UI's launch check. */
            struct kui_sha256_prefix marks={0};uint8_t whole_digest[32];
            kui_sha256_prefix_hash(&marks,file_bytes,n,whole_digest);
#endif
            CHECK(n==late_values[i].whole && kui_vmu_native_heap_start_row_extent(file_bytes,n,base TEST_MARKS(&marks),&cut) &&
                cut==row->bytes);
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
            kui_sha256_prefix_free(&marks);
            printf("Start-up pool row: %s's zero-tail row passed with the whole file's marks (prefix %zu)\n",
                late_values[i].name,cut);
#endif
            n=cut;
        }
#endif
        uint8_t digest[32];
        struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,file_bytes,n);kui_sha256_digest(&s,digest);
        CHECK(n==row->bytes && !memcmp(digest,row->sha256,32u));
        CHECK(kui_native_sdk_sci_late_row(digest,(uint32_t)n));
        struct kui_vmu_native_heap h;
        CHECK(kui_vmu_native_heap_discover(file_bytes,n,base,&h)==KUI_VMU_NATIVE_HEAP_FOUND);
        struct kui_vmu_native_heap_call call;
        CHECK(kui_vmu_native_heap_start_row(file_bytes,n,digest,&h,&call));
        CHECK(call.load==row->load && call.call==row->call && call.return_pr==row->call+4u &&
            call.entry_begin==row->begin && call.entry_bytes==row->pool_bytes);
        printf("Start-up pool row: %s passed lines 1 to 8 on its original (%zu bytes, heap family %u): load %08x, "
            "call %08x, pool %08x + %08x\n",late_values[i].name,n,(unsigned)h.family,(unsigned)call.load,
            (unsigned)call.call,(unsigned)call.entry_begin,(unsigned)call.entry_bytes);
        free(file_bytes);++originals;
    }
    printf("Start-up pool row: the late table's %u start rows hold the spec's values; F1 Racing Championship has "
        "none; %u originals\n",LATE_ROWS,originals);
}
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL && defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
/* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.3): Re-Volt's three
 * zero-tail rows hold the spec's values, and each passes the eight lines and
 * the extent on an authored file of its shape: the row's whole size, loaded
 * at 0x8c010000; the authored allocator at 0x800 (the program above, its own
 * start-up call and slot word removed); the slot's word in the literal pool
 * after the row's call; at the row's load MOV.L @(disp,PC),R1 of the slot, at
 * its call (8 bytes on) JSR @R1; the prefix ending where the row's pool
 * begins; and a tail of the row's zeros ending in the stack's marker, which
 * MOV.L @(disp,PC),R15 loads. Only the prefix digest is the authored file's. */
static const struct {uint32_t bytes,load,call,begin,pool_bytes,whole;const char *sha256,*name;} entry_values[3]={
    {2809024u,UINT32_C(0x8c078678),UINT32_C(0x8c078680),UINT32_C(0x8c2bdcc0),UINT32_C(0x00d42340),2940068u,
     "353d70be96a54bac7d27de0e8cf4a3249604f8b9608754999ede5be89584e679","962"},
    {2809440u,UINT32_C(0x8c078678),UINT32_C(0x8c078680),UINT32_C(0x8c2bde60),UINT32_C(0x00d421a0),2940484u,
     "f64ae148d8ed2d507d5ced9fced7b4017f40da924d2d57c309d8af4fc7fc9e94","963"},
    {2806112u,UINT32_C(0x8c0785d8),UINT32_C(0x8c0785e0),UINT32_C(0x8c2bd160),UINT32_C(0x00d42ea0),2937156u,
     "cd3cee4b22383c218dffad0afdabdb03a8f46403ff4f62ce01a453964b0d6a21","964"}};
static void file_put16(uint8_t *f,size_t at,uint16_t v) {f[at]=(uint8_t)v;f[at+1]=(uint8_t)(v>>8);}
static void file_put32(uint8_t *f,size_t at,uint32_t v) {file_put16(f,at,(uint16_t)v);file_put16(f,at+2u,(uint16_t)(v>>16));}
static unsigned hex_nibble(char c) {return c<='9'?(unsigned)(c-'0'):(unsigned)(c-'a'+10);}
static void entry_rows(void) {
    unsigned passed=0u;
    for(unsigned i=0;i<3u;i++) {
        uint8_t sha[32];
        for(unsigned b=0;b<32u;b++)sha[b]=(uint8_t)(hex_nibble(entry_values[i].sha256[2u*b])<<4|hex_nibble(entry_values[i].sha256[2u*b+1u]));
        const struct start_row *row=start_row_for(sha,entry_values[i].bytes);
        CHECK(row && row->load==entry_values[i].load && row->call==entry_values[i].call &&
            row->begin==entry_values[i].begin && row->pool_bytes==entry_values[i].pool_bytes &&
            row->whole==entry_values[i].whole);
        /* The shape: the plain form 8 bytes apart, the prefix ending at the
         * 32-aligned pool, the pool ending at main RAM's end, the tail 131,044. */
        CHECK(row->call-row->load==8u && base+row->bytes==row->begin && !(row->begin&31u) &&
            row->begin+row->pool_bytes==UINT32_C(0x8d000000) && row->whole-row->bytes==131044u);
        const size_t whole=row->whole,prefix=row->bytes,at=row->load-base,call=row->call-base;
        uint8_t *file=calloc(whole,1u);CHECK(file!=NULL);
        (void)program();memcpy(file,image,sizeof(image));
        memset(file+0x404u,0,6u);memset(file+0x700u,0,4u);
        const size_t slot=(call+4u+3u)&~(size_t)3u;
        file_put16(file,at,(uint16_t)(0xd100u|(slot-((at+4u)&~(size_t)3u))/4u));
        for(size_t k=at+2u;k<call;k+=2u)file_put16(file,k,0x0009u);
        file_put16(file,call,0x410bu);file_put16(file,call+2u,0x0009u);
        file_put32(file,slot,0x8c010800u);
        file_put32(file,whole-4u,UINT32_C(0xdeaddead));
        file_put32(file,ZT_WORD,base+(uint32_t)whole-4u);
        file_put16(file,ZT_LOAD,(uint16_t)(0xdf00u|(ZT_WORD-((ZT_LOAD+4u)&~3u))/4u));
        struct start_row authored_row=*row;
        {struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,file,prefix);kui_sha256_digest(&s,authored_row.sha256);}
        /* The extent: the authored row passes; the table's row (another
         * digest), a changed prefix byte and a tail byte refuse. */
        CHECK(row_extent(&authored_row,file,whole,base));
        CHECK(!row_extent(row,file,whole,base));
        file[0x10u]^=1u;CHECK(!row_extent(&authored_row,file,whole,base));file[0x10u]^=1u;
        file[prefix+0x40u]=1u;CHECK(!row_extent(&authored_row,file,whole,base));file[prefix+0x40u]=0u;
        /* The eight lines on the prefix: the row's record exactly. */
        struct kui_vmu_native_heap h;
        CHECK(kui_vmu_native_heap_discover(file,prefix,base,&h)==KUI_VMU_NATIVE_HEAP_FOUND);
        CHECK(h.initializer_slot==base+(uint32_t)slot && h.initializer_target==0x8c010800u);
        struct kui_vmu_native_heap_call ordinary,given;
        CHECK(call_discover(file,prefix,&h,&ordinary REVIEWED_SKIP(0u))==0);
        CHECK(start_row_call(file,prefix,&h,&authored_row,&given));
        CHECK(given.load==row->load && given.call==row->call && given.return_pr==row->call+4u &&
            given.entry_begin==row->begin && given.entry_bytes==row->pool_bytes);
        /* The public entry takes only a listed digest. */
        CHECK(!kui_vmu_native_heap_start_row(file,prefix,authored_row.sha256,&h,&given));
        /* Line 6: JSR through another register refuses. */
        file_put16(file,call,0x420bu);CHECK(!start_row_call(file,prefix,&h,&authored_row,&given));
        file_put16(file,call,0x410bu);CHECK(start_row_call(file,prefix,&h,&authored_row,&given));
        free(file);++passed;
    }
    printf("Start-up pool row: Re-Volt's %u zero-tail rows hold the spec's values; each passed lines 1 to 8 and the "
        "extent on an authored file of its shape\n",passed);
}
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* 4 Wheel Thunder's two rows (docs/cdda-4-wheel-thunder-study.md 2.3), on an
 * authored file of the row's size: the authored allocator at 0x800, its
 * pointer in the row's inner slot; at the row's load MOV.L @(disp,PC),R1 of
 * the first jump's address and at its call JSR @R1; the first jump: MOV.L
 * @(disp,PC),R1 of the second routine, NOP, JMP @R1; the second routine:
 * MOV.L @(disp,PC),R3 of the slot, 8 bytes on JMP @R3. */
enum {POOL_FILE_LITERALS=0x100u};
static const struct {uint32_t bytes,load,call,begin,pool_bytes,relay,relay_load,routine,slot_load,slot;const char *name;}
pool_values[2]={
    {3629280u,0x8c015d80u,0x8c015d82u,0x8c3a6100u,0x00c41860u,0x8c015eb8u,0x8c015ebeu,0x8c01a9e0u,0x8c01a9eeu,0x8c01aa58u,"Europe"},
    {3629088u,0x8c015d80u,0x8c015d82u,0x8c3a6040u,0x00c41920u,0x8c015eb8u,0x8c015ebeu,0x8c01a9c8u,0x8c01a9d6u,0x8c01aa40u,"US"}};
static void pool_load(uint8_t *f,size_t op,unsigned reg,size_t at) {
    const size_t pc=(op+4u)&~(size_t)3u;CHECK(at>=pc && !(at&3u) && at-pc<=1020u);
    file_put16(f,op,(uint16_t)(0xd000u|(reg<<8)|((at-pc)/4u)));
}
static void pool_rows(void) {
    unsigned refusals=0u;
    for(unsigned i=0;i<2u;i++) {
        const uint32_t n=pool_values[i].bytes;const struct start_row *row=NULL;
        for(size_t k=0;k<sizeof(start_rows)/sizeof(start_rows[0]);k++)if(start_rows[k].bytes==n)row=&start_rows[k];
        CHECK(row && row->load==pool_values[i].load && row->call==pool_values[i].call &&
            row->begin==pool_values[i].begin && row->pool_bytes==pool_values[i].pool_bytes &&
            row->begin+row->pool_bytes==UINT32_C(0x8cfe7960));
        const struct kui_native_pool_buffers *inner=kui_native_pool_buffers_image(n,row->sha256);
        CHECK(inner && inner->relay==pool_values[i].relay && inner->relay_load==pool_values[i].relay_load &&
            inner->routine==pool_values[i].routine && inner->slot_load==pool_values[i].slot_load &&
            inner->slot==pool_values[i].slot);
        CHECK(!kui_native_pool_buffers_image(n+1u,row->sha256) && !kui_native_pool_buffers_image(n,NULL));
        uint8_t *f=calloc(n,1u);CHECK(f!=NULL);
        (void)program();memcpy(f,image,sizeof(image));memset(f+0x404u,0,6u);memset(f+0x700u,0,4u);
        const size_t at=row->load-base,call=row->call-base,outer=(call+POOL_FILE_LITERALS)&~(size_t)3u,
            relay_load=inner->relay_load-base,second=(relay_load+POOL_FILE_LITERALS)&~(size_t)3u,
            slot_load=inner->slot_load-base,slot=inner->slot-base,spare=0x6000u;
        pool_load(f,at,1u,outer);file_put32(f,outer,inner->relay);
        file_put16(f,call,0x410bu);file_put16(f,call+2u,0x0009u);
        pool_load(f,relay_load,1u,second);file_put32(f,second,inner->routine);
        file_put16(f,relay_load+2u,0x0009u);file_put16(f,relay_load+4u,0x412bu);
        pool_load(f,slot_load,3u,slot);file_put32(f,slot,0x8c010800u);file_put16(f,slot_load+8u,0x432bu);
        struct kui_vmu_native_heap h;struct kui_vmu_native_heap_call given,ordinary;
        CHECK(kui_vmu_native_heap_discover(f,n,base,&h)==KUI_VMU_NATIVE_HEAP_FOUND && h.initializer_slot==inner->slot &&
            h.family==KUI_VMU_NATIVE_HEAP_TAIL32);
        CHECK(call_discover(f,n,&h,&ordinary REVIEWED_SKIP(0u))==0);
        /* The public entry with the row's digest: exactly the row's record. */
        CHECK(kui_vmu_native_heap_start_row(f,n,row->sha256,&h,&given));
        CHECK(given.load==row->load && given.call==row->call && given.return_pr==row->call+4u &&
            given.entry_begin==row->begin && given.entry_bytes==row->pool_bytes);
        /* Another program of this size with the same call gets no wrapped form. */
        struct start_row other=*row;other.sha256[31]^=1u;CHECK(!start_row_call(f,n,&h,&other,&given));
        /* One halfword or word changed at a time; each alone refuses. */
        const struct {size_t at;uint16_t value;} words[]={
            {at,(uint16_t)(h16(f+at)^0x0100u)},                 /* the caller's load: another register */
            {at,(uint16_t)(h16(f+at)+1u)},                      /* another literal */
            {at,0x0009u},{call,0x420bu},{call,0x0009u},         /* no load; JSR @R2; no call */
            {relay_load,(uint16_t)(h16(f+relay_load)^0x0100u)}, /* the first jump's load */
            {relay_load,(uint16_t)(h16(f+relay_load)+1u)},{relay_load,0x0009u},
            {relay_load+4u,0x422bu},{relay_load+4u,0x410bu},    /* JMP @R2; a call that changes PR */
            {slot_load,(uint16_t)(h16(f+slot_load)^0x0100u)},   /* the slot's load */
            {slot_load,(uint16_t)(h16(f+slot_load)+1u)},{slot_load,0x0009u},
            {slot_load+8u,0x422bu},{slot_load+8u,0x430bu},      /* JMP @R2; a call that changes PR */
            {slot-0x20u,0xd307u},                               /* a second PC-relative load of the slot */
            {outer-0x20u,0xd107u}};                             /* and of the outer literal */
        for(size_t k=0;k<sizeof(words)/sizeof(words[0]);k++) {
            const uint16_t saved=h16(f+words[k].at);CHECK(saved!=words[k].value);
            file_put16(f,words[k].at,words[k].value);
            CHECK(!start_row_call(f,n,&h,row,&given));++refusals;
            file_put16(f,words[k].at,saved);
        }
        const struct {size_t at;uint32_t value;} longs[]={
            {outer,inner->relay+2u},{second,inner->routine+2u},{slot,0x8c010802u}, /* each literal */
            {spare,inner->slot},{spare,inner->slot^UINT32_C(0x20000000)},          /* a word that names the slot */
            {spare,base+(uint32_t)outer}};                                         /* and the outer literal */
        for(size_t k=0;k<sizeof(longs)/sizeof(longs[0]);k++) {
            const uint32_t saved=h32(f+longs[k].at);file_put32(f,longs[k].at,longs[k].value);
            CHECK(!start_row_call(f,n,&h,row,&given));++refusals;
            file_put32(f,longs[k].at,saved);
        }
        /* A load that names a copy of the initializer's address beside the slot. */
        file_put32(f,slot+4u,0x8c010800u);file_put16(f,slot_load,(uint16_t)(h16(f+slot_load)+1u));
        CHECK(!start_row_call(f,n,&h,row,&given));++refusals;
        file_put32(f,slot+4u,0u);file_put16(f,slot_load,(uint16_t)(h16(f+slot_load)-1u));
        /* A heap with another slot, target or family. */
        struct kui_vmu_native_heap bad=h;bad.initializer_slot+=4u;CHECK(!start_row_call(f,n,&bad,row,&given));
        bad=h;bad.initializer_target=0u;CHECK(!start_row_call(f,n,&bad,row,&given));
        bad=h;bad.family=KUI_VMU_NATIVE_HEAP_DIRECT32;CHECK(!start_row_call(f,n,&bad,row,&given));refusals+=3u;
        CHECK(start_row_call(f,n,&h,row,&given));
        free(f);
    }
    printf("Start-up pool row: 4 Wheel Thunder's 2 rows hold the page's values and pass on authored files of their "
        "shape; %u changes, each alone, refused\n",refusals);
}
#endif
int main(void) {
    struct kui_vmu_native_heap h=program();
    struct kui_vmu_native_heap_call ordinary;
    CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0);
    /* The authored row passes, with exactly its record. */
    CHECK(row_check(&h,&authored));
    CHECK(out.load==0x8c010404u && out.call==0x8c010406u && out.return_pr==0x8c01040au &&
        out.entry_begin==0x8c500020u && out.entry_bytes==0x00afffe0u);
    CHECK(!kui_vmu_native_heap_call_is_tail(&h,&out));
    /* Line 1: the arguments. */
    CHECK(!start_row_call(NULL,sizeof(image),&h,&authored,&out));
    CHECK(!start_row_call(image,sizeof(image),&h,NULL,&out));
    CHECK(!start_row_call(image,sizeof(image),&h,&authored,NULL));
    CHECK(!start_row_call(image,sizeof(image),NULL,&authored,&out));
    {
        struct kui_vmu_native_heap bad=h;bad.version=0u;CHECK(!row_check(&bad,&authored));
        bad=h;bad.initializer_slot=bad.initializer_target=0u;CHECK(metadata(&bad) && !row_check(&bad,&authored));
    }
    CHECK(!start_row_call(image,sizeof(image)-1u,&h,&authored,&out));
    CHECK(!start_row_call(image,sizeof(image),&h,&authored,(struct kui_vmu_native_heap_call *)(void *)(image+0x2800u)));
    /* The public entry: no hash, and an unlisted image. */
    uint8_t digest[32]={0};
    CHECK(!kui_vmu_native_heap_start_row(image,sizeof(image),NULL,&h,&out));
    CHECK(!kui_vmu_native_heap_start_row(image,sizeof(image),digest,&h,&out));
    /* Line 2: the heap family. Only the syMalloc 2.01 build has another
     * family that passes the heap's metadata check. */
#if KUI_NATIVE_HEAP_V201
    {
        struct kui_vmu_native_heap v201=h;
        v201.family=KUI_VMU_NATIVE_HEAP_V201;v201.layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V201;
        v201.allocate=v201.initializer+0xe4u;
        CHECK(metadata(&v201) && !row_check(&v201,&authored));
        puts("Start-up pool row: line 2 refused a syMalloc 2.01 heap");
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
        /* A zero-tail row (whole set) takes family 5: lines 1 to 8 pass
         * with the authored row's record; the same row without whole is
         * refused at line 2 above. A family-1 heap takes it as before. */
        struct start_row whole=authored;whole.whole=0x4000u;
        CHECK(call_discover(image,sizeof(image),&v201,&ordinary REVIEWED_SKIP(0u))==0);
        CHECK(row_check(&v201,&whole));
        CHECK(out.load==0x8c010404u && out.call==0x8c010406u && out.return_pr==0x8c01040au &&
            out.entry_begin==0x8c500020u && out.entry_bytes==0x00afffe0u);
        CHECK(row_check(&h,&whole));
        /* Line 8 still holds for it: a pool past main RAM's end. */
        whole.begin=0x8cf00000u;whole.pool_bytes=0x00200000u;CHECK(!row_check(&v201,&whole));
        puts("Start-up pool row: a zero-tail row passed lines 1 to 8 on a syMalloc 2.01 heap");
#endif
    }
#endif
    /* Line 2 and syMalloc 1.01 (docs/cdda-early-sdk-pd107-round-4-spec.md
     * 3.6): with its scan (KUI_NATIVE_PD107_DISCOVERY) a family-7 heap
     * passes lines 1 to 8 with the authored row's record; without it the
     * row is refused at line 2. Without the family-7 form
     * (KUI_NATIVE_PD107) there is no such heap. */
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    {
        struct kui_vmu_native_heap v101=h;
        v101.family=KUI_VMU_NATIVE_HEAP_V101;v101.layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V101;
        v101.allocate=v101.initializer+(uint32_t)heap_shapes[v101.layout-1u].allocate;
        v101.release=v101.initializer+(uint32_t)heap_shapes[v101.layout-1u].release;
        v101.dispatch_cell=v101.dispatch_table=0u;
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
        CHECK(metadata(&v101));
        CHECK(call_discover(image,sizeof(image),&v101,&ordinary REVIEWED_SKIP(0u))==0);
        CHECK(row_check(&v101,&authored));
        CHECK(out.load==0x8c010404u && out.call==0x8c010406u && out.return_pr==0x8c01040au &&
            out.entry_begin==0x8c500020u && out.entry_bytes==0x00afffe0u);
        CHECK(!kui_vmu_native_heap_call_is_tail(&v101,&out) && !kui_vmu_native_heap_call_is_wrapper(&v101,&out));
        /* Line 8 still holds for it: a pool past main RAM's end. */
        CHECK(!row_check(&v101,&(struct start_row){0,{0},authored.load,authored.call,0x8cf00000u,0x00200000u START_ROW_WHOLE(0u)}));
        puts("Start-up pool row: a syMalloc 1.01 heap passed lines 1 to 8 with the authored row's record");
#else
        CHECK(metadata(&v101) && !row_check(&v101,&authored));
        puts("Start-up pool row: line 2 refused a syMalloc 1.01 heap without its scan");
#endif
    }
#endif
    /* Line 3: a proved call (R4 and R5 loaded before the slot's load) ... */
    load_literal(0x400u,4u,0x600u,0x8c500020u);load_literal(0x402u,5u,0x604u,0x00afffe0u);
    CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==1 && !row_check(&h,&authored));
    /* ... and two answers: a second proved call through another load. */
    load_literal(0x500u,4u,0x608u,0x8c500020u);load_literal(0x502u,5u,0x60cu,0x00afffe0u);
    load_literal(0x504u,1u,0x700u,h.initializer_target);put16(0x506u,0x410bu);put16(0x508u,0x0009u);
    CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==-1 && !row_check(&h,&authored));
    h=program();
    CHECK(row_check(&h,&authored));
    /* Line 4: the load and the call in the image, the plain form. */
    {
        const struct start_row rows[]={
            moved(0x8c010405u,0x8c010406u,authored.begin,authored.pool_bytes),     /* the load at an odd offset */
            moved(0x8c00fffcu,0x8c010000u,authored.begin,authored.pool_bytes),     /* the load before the image */
            moved(base+BYTES-5u,base+BYTES-3u,authored.begin,authored.pool_bytes), /* fewer than 6 bytes after the load */
            moved(0x8c010404u,0x8c010404u,authored.begin,authored.pool_bytes),     /* the call at the load */
            moved(0x8c010404u,0x8c010402u,authored.begin,authored.pool_bytes),     /* the call before the load */
            moved(0x8c010404u,0x8c010416u,authored.begin,authored.pool_bytes),     /* 18 bytes after it */
            moved(0x8c010404u,0x8c010407u,authored.begin,authored.pool_bytes),     /* an odd distance */
            moved(base+BYTES-9u,base+BYTES-3u,authored.begin,authored.pool_bytes), /* fewer than 4 bytes after the call */
        };
        for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)CHECK(!row_check(&h,&rows[i]));
        CHECK(row_check(&h,&authored));
    }
    /* Line 5: the load. Not a PC-relative load; a register above R3 (with
     * its own jsr); a literal that is not the slot; a slot that does not
     * hold the initializer. */
    {
        const struct start_row at_nop=moved(0x8c010402u,0x8c010406u,authored.begin,authored.pool_bytes);
        CHECK(!row_check(&h,&at_nop));
        h=program();load_literal(0x404u,4u,0x700u,h.initializer_target);put16(0x406u,0x440bu);
        CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0 && !row_check(&h,&authored));
        h=program();load_literal(0x404u,1u,0x704u,h.initializer_target);
        CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0 && !row_check(&h,&authored));
        h=program();put32(0x700u,0x8c010900u);
        CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0 && !row_check(&h,&authored));
    }
    /* Line 6: the call is not jsr through the same register. */
    h=program();put16(0x406u,0x420bu);CHECK(!row_check(&h,&authored));
    h=program();put16(0x406u,0x0009u);CHECK(!row_check(&h,&authored));
    /* Line 7: a word that names the slot; a second PC-relative load of it. */
    h=program();put32(0x2000u,0x8c010700u);
    CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0 && !row_check(&h,&authored));
    h=program();put32(0x2000u,0xac010700u);CHECK(!row_check(&h,&authored));
    h=program();load_literal(0x500u,2u,0x700u,h.initializer_target);
    CHECK(call_discover(image,sizeof(image),&h,&ordinary REVIEWED_SKIP(0u))==0 && !row_check(&h,&authored));
    /* Line 8: the pool. */
    h=program();
    {
        const struct start_row rows[]={
            moved(authored.load,authored.call,0x8c500010u,0x00afffe0u),  /* the start not a multiple of 32 */
            moved(authored.load,authored.call,0x8c500020u,0x00afffd0u),  /* the size not a multiple of 32 */
            moved(authored.load,authored.call,0x8c500020u,0x00000020u),  /* fewer than 64 bytes */
            moved(authored.load,authored.call,0x8d000000u,0x00001000u),  /* outside main RAM */
            moved(authored.load,authored.call,0x0be00000u,0x00400000u),  /* below it */
            moved(authored.load,authored.call,0x8cf00000u,0x00200000u),  /* past its end */
        };
        for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)CHECK(!row_check(&h,&rows[i]));
        CHECK(row_check(&h,&(struct start_row){0,{0},authored.load,authored.call,0x8cf00000u,0x00100000u START_ROW_WHOLE(0u)}));
    }
    /* The listed-image test: a listed size and hash; another size; one
     * changed hash byte. */
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++) {
        uint8_t sha[32];memcpy(sha,start_rows[i].sha256,32u);
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
        const size_t whole=start_rows[i].whole,bytes=start_rows[i].bytes;
        CHECK(kui_vmu_native_heap_start_row_whole(whole)==(whole!=0u));
        CHECK(kui_vmu_native_heap_start_row_prefix(whole,sha,bytes)==(whole!=0u));
        CHECK(!kui_vmu_native_heap_start_row_prefix(whole+1u,sha,bytes));
        CHECK(!kui_vmu_native_heap_start_row_prefix(whole,sha,bytes+1u));
        sha[0]^=1u;CHECK(!kui_vmu_native_heap_start_row_prefix(whole,sha,bytes));sha[0]^=1u;
#endif
        CHECK(kui_vmu_native_heap_start_row_image(sha,start_rows[i].bytes));
        CHECK(!kui_vmu_native_heap_start_row_image(sha,start_rows[i].bytes+1u));
        CHECK(!kui_vmu_native_heap_start_row_image(sha,start_rows[i].bytes-1u));
        for(unsigned byte=0;byte<32u;byte+=31u) {
            sha[byte]^=1u;CHECK(!kui_vmu_native_heap_start_row_image(sha,start_rows[i].bytes));sha[byte]^=1u;
        }
    }
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
    /* Monaco Grand Prix Racing Simulation 2 (J) beside the six; with the
     * zero tail, its four rows after them. */
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    CHECK(sizeof(start_rows)/sizeof(start_rows[0])==11u+VPOINT_ROWS+POOL_ROWS+LATE_ROWS+ENTRY_ROWS+PD202_ROWS+HYDRO_US_ROWS);
#else
    CHECK(sizeof(start_rows)/sizeof(start_rows[0])==7u+VPOINT_ROWS+POOL_ROWS+LATE_ROWS+PD202_ROWS+HYDRO_US_ROWS);
#endif
    {
        static const uint8_t monaco_j[32]={
            0xb1,0xd4,0x5e,0x4b,0x00,0xd2,0x5b,0xc8,0xd0,0x37,0xfe,0x8f,0x0a,0x71,0x2a,0xa9,
            0x4c,0x23,0x26,0x1c,0xbc,0x79,0x3a,0xf0,0xa8,0x7c,0x81,0xfa,0xcc,0x64,0x78,0x15};
        const struct start_row *row=start_row_for(monaco_j,1678946u);
        CHECK(row && row->load==0x8c0f4814u && row->call==0x8c0f481cu && row->begin==0x8c4a2860u &&
            row->pool_bytes==0x00b5d7a0u && row->begin+row->pool_bytes==0x8d000000u);
    }
#else
    CHECK(sizeof(start_rows)/sizeof(start_rows[0])==6u+VPOINT_ROWS+POOL_ROWS+HYDRO_US_ROWS);
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
    /* Cleopatra Fortune (Japan): the pool ends at the end of RAM. */
    {
        static const uint8_t cleopatra[32]={
            0x84,0x8f,0xee,0xfa,0xa1,0x77,0xdf,0x2f,0xdf,0xb0,0x82,0xc2,0xd9,0xbe,0xcb,0x53,
            0xf4,0xcf,0xd2,0xc2,0x77,0x91,0xba,0x5d,0xf1,0x10,0xf6,0xcc,0xdf,0x16,0x65,0x8d};
        const struct start_row *row=start_row_for(cleopatra,558756u);
        CHECK(row && row->load==0x8c03b4ceu && row->call==0x8c03b4dau && row->begin==0x8c18c940u &&
            row->pool_bytes==0x00e736c0u && row->begin+row->pool_bytes==0x8d000000u);
    }
#endif
#if defined(KUI_NATIVE_HYDRO_US) && KUI_NATIVE_HYDRO_US
    /* Hydro Thunder (US): the pool ends at the end of RAM, like the European
     * disc's. */
    {
        static const uint8_t hydro_us[32]={
            0x57,0x49,0x21,0x1d,0xaa,0x4b,0xb3,0x71,0xe4,0xd9,0xda,0x4f,0x60,0x0b,0xcd,0xa3,
            0x8f,0xb5,0xb4,0xc1,0xb1,0x45,0x07,0x62,0xf7,0x2a,0x58,0xef,0x33,0x7f,0xb1,0xdc};
        const struct start_row *row=start_row_for(hydro_us,1922582u);
        CHECK(row && row->load==0x8c0a8970u && row->call==0x8c0a897cu && row->begin==0x8c3f1d00u &&
            row->pool_bytes==0x00c0e300u && row->begin+row->pool_bytes==0x8d000000u);
    }
#endif
    CHECK(!kui_vmu_native_heap_start_row_image(NULL,start_rows[0].bytes));
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    zero_tail_extent();
#endif
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
    prefix_sweep();
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    late_rows();
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL && defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    entry_rows();
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    pool_rows();
#endif
    printf("Start-up pool row: %u checks passed; the authored row gives its record, each of the eight lines refuses, "
        "the listed-image test takes exactly the listed size and hash\n",checks);
    return 0;
}
