/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 2, step 0 (host only; docs/cdda-f1-later-round-2-spec.md 5): the call row's facts
 * (spec 3.5, item 3) on the start-up model's memory at the first initializer entry, and, for a later entry of the
 * initializer, the handler's step 2 facts (spec 3.5, item 6). Compiled with the heap restart test harness
 * (tests/native_heap_restart/harness.c, which compiles K-UI's src/core/vmu_native_heap.c and the reader's
 * src/loader/native_heap_restart_stage.inc from their sources) from the prototype tree, with
 * KUI_NATIVE_HEAP_RESTART_ROUTINE, _START and _CALL as the reader's recipe sets them:
 *   1. K-UI's reviewed proof on the file (harness_kui_calls): the record, and both calls with their pools;
 *   2. the row the stage's lookup takes (size and SHA-256 in kui_native_heap_call_rows);
 *   3. on the dump (16 MiB from 0C000000, before any patch): each fact native_call_ok() checks, printed, and
 *      native_call_ok() itself, the production proof, with the record as the stage holds it and the
 *      initializer's six instructions read from the same memory (readonly_init_window);
 *   4. with PR R4 R5 SP (hex) from a later initializer entry in the model: PR is the row's return, R4 and R5 the
 *      record's pool, and the stack in the owner window (kui_native_owner_stack_ok, which the handler's step 2
 *      asks).
 * Prints addresses, words the row names and flags only.
 * usage: call_at_entry STARTUP DUMP [PR R4 R5 SP] */
#include "native_heap_restart/harness.c"
#include <stdio.h>
#include <stdlib.h>
#include "kui/hash.h"
#include "kui/native_top_stack.h"
#if !KUI_NATIVE_HEAP_RESTART_CALL || !KUI_NATIVE_HEAP_RESTART_START || !KUI_NATIVE_HEAP_RESTART_ROUTINE
#error "build with KUI_NATIVE_HEAP_RESTART_ROUTINE, _START and _CALL, as the reader's recipe sets them"
#endif
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
static const char *tf(bool b) {return b?"true":"false";}
int main(int argc,char **argv) {
    if(argc!=3 && argc!=7) {fprintf(stderr,"usage: call_at_entry STARTUP DUMP [PR R4 R5 SP]\n");return 2;}
    size_t n,dn;uint8_t *image=slurp(argv[1],&n),*dump=slurp(argv[2],&dn),sha[32];
    if(!image || !dump || dn!=sizeof(ram)) return 2;
    struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,image,n);kui_sha256_digest(&s,sha);
    struct kui_vmu_native_heap record;struct kui_vmu_native_heap_call first,second;
    int k=harness_kui_calls(image,n,UINT32_C(0x8c010000),sha,&record,&first,&second);
    printf("{\"bytes\":%zu,\"kui_reviewed_proof\":%d",n,k);
    if(k) {printf("}\n");return 1;}
    printf(",\"initializer\":\"%08x\",\"startup_slot\":\"%08x\",\"begin_cell\":\"%08x\",\"begin_copy_cell\":\"%08x\","
           "\"first_call\":[\"%08x\",\"%08x\",\"%08x\"],\"first_pool\":[\"%08x\",\"%08x\"],"
           "\"second_call\":[\"%08x\",\"%08x\",\"%08x\"],\"second_pool\":[\"%08x\",\"%08x\"],\"same_pool\":%s",
        record.initializer,record.initializer_slot,record.begin_cell,record.begin_copy_cell,
        first.load,first.call,first.return_pr,first.entry_begin,first.entry_bytes,
        second.load,second.call,second.return_pr,second.entry_begin,second.entry_bytes,
        tf(first.entry_begin==second.entry_begin && first.entry_bytes==second.entry_bytes));
    const struct kui_native_heap_call_row *c=NULL;
    for(unsigned i=0;i<3u;i++)
        if(n==kui_native_heap_call_rows[i].bytes && !memcmp(sha,kui_native_heap_call_rows[i].sha256,32u))
            c=&kui_native_heap_call_rows[i];
    printf(",\"row\":%s",tf(c!=NULL));
    if(!c) {printf("}\n");return 1;}
    printf(",\"row_slots\":[\"%08x\",\"%08x\"],\"row_load\":\"%08x\",\"row_return\":\"%08x\",\"row_reg\":%u,"
           "\"kui_second_call_is_the_row\":%s",c->startup_slot,c->slot,c->load,c->pr,c->reg,
        tf(second.load==c->load && second.return_pr==c->pr && second.call==c->pr-4u));
    /* The model's memory, as the stage sees it before any patch. */
    memcpy(ram,dump,sizeof(ram));
    native_driver.image_bytes=(uint32_t)n;memcpy(native_driver.image_sha256,sha,32u);
    native_heap=record;native_arena=0u;
    for(unsigned i=0;i<6u;i++) readonly_init_window[i]=native_restart_half(record.initializer+2u*i);
    const uint16_t *w=readonly_init_window;
    const uint32_t reg=c->reg,between=reg==3u?4u:0u;
    const uint16_t op=native_restart_half(c->load);
    bool r3=true;for(unsigned i=0;i<between;i++) r3&=native_restart_half(c->load+2u+2u*i)==kui_native_heap_call_r3[i];
    printf(",\"memory\":{\"startup_slot_is_the_row's\":%s,\"second_slot_word\":\"%08x\",\"second_slot_holds_the_initializer\":%s,"
           "\"initializer_window\":[\"%04x\",\"%04x\",\"%04x\",\"%04x\",\"%04x\",\"%04x\"],"
           "\"window_is_the_handler's\":%s,\"window_cells\":[\"%08x\",\"%08x\"],\"window_cells_are_the_record's\":%s,"
           "\"load_op\":\"%04x\",\"load_literal\":\"%08x\",\"load_is_a_long_load_of_the_second_slot\":%s,"
           "\"between\":%u,\"r3_words\":%s,\"jsr\":\"%04x\",\"jsr_at_return_minus_4\":%s,\"delay\":\"%04x\",\"delay_is_the_row's\":%s}",
        tf(record.initializer_slot==c->startup_slot),native_word(c->slot),
        tf((native_word(c->slot)&UINT32_C(0x1fffffff))==(record.initializer&UINT32_C(0x1fffffff))),
        w[0],w[1],w[2],w[3],w[4],w[5],
        tf(w[0]==0x2fe6u && w[1]==0x6e53u && w[2]==0x741fu && (w[3]&0xff00u)==0xd200u && (w[4]&0xff00u)==0xd300u &&
           w[5]==0xe5e0u),
        native_word(native_restart_literal(record.initializer+6u,w[3])),native_word(native_restart_literal(record.initializer+8u,w[4])),
        tf(native_word(native_restart_literal(record.initializer+6u,w[3]))==record.begin_copy_cell &&
           native_word(native_restart_literal(record.initializer+8u,w[4]))==record.begin_cell),
        op,native_restart_literal(c->load,op),
        tf((op&0xff00u)==(0xd000u|reg<<8) && native_restart_literal(c->load,op)==c->slot),
        between,tf(r3),native_restart_half(c->pr-4u),
        tf(c->load+2u+2u*between==c->pr-4u && native_restart_half(c->pr-4u)==(0x400bu|reg<<8)),
        native_restart_half(c->pr-2u),tf(native_restart_half(c->pr-2u)==c->delay));
    printf(",\"native_call_ok\":%s",tf(native_call_ok(c)));
    if(argc==7) {
        const uint32_t pr=(uint32_t)strtoul(argv[3],NULL,16),r4=(uint32_t)strtoul(argv[4],NULL,16),
            r5=(uint32_t)strtoul(argv[5],NULL,16),sp=(uint32_t)strtoul(argv[6],NULL,16);
        printf(",\"later_entry\":{\"pr\":\"%08x\",\"r4\":\"%08x\",\"r5\":\"%08x\",\"sp\":\"%08x\",\"pr_is_the_row's_return\":%s,"
               "\"r4_r5_are_the_record's_pool\":%s,\"sp_in_the_owner_window\":%s,\"owner_stack_ok\":%s}",
            pr,r4,r5,sp,tf((pr&UINT32_C(0x1fffffff))==(c->pr&UINT32_C(0x1fffffff))),
            tf(r4==first.entry_begin && r5==first.entry_bytes),
            tf(kui_native_stack_in(sp,KUI_VMU_NATIVE_OWNER_STACK_LOW,KUI_VMU_NATIVE_OWNER_STACK_HIGH)),
            tf(kui_native_owner_stack_ok(sp,first.entry_begin,first.entry_bytes)));
    }
    printf("}\n");return 0;
}
