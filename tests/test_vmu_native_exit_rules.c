/* SPDX-License-Identifier: GPL-3.0-only */
/* The exit rules of K-UI's second pass (docs/cdda-group-b-exit-study.md,
 * "Round 1's spec"), on authored programs: each rule's shape passes under
 * its own bit and under no other; each condition the rule names, broken
 * alone, refuses; the first pass never takes a rule's program. The
 * instructions are assembled here from scalar operations; no owner program
 * supplies a byte. K-UI's build only: both conditions on. */
#if !KUI_NATIVE_EXIT_RULES
#error "the exit rules test is for the build with KUI_NATIVE_EXIT_RULES"
#endif
#include "kui/vmu_native_heap.h"
/* The terminal-dispatch proof asks the allocator discovery for its
 * initializer and table. This test answers for it. */
static enum kui_vmu_native_heap_result rules_heap_discover(const void *,size_t,uint32_t,
    struct kui_vmu_native_heap *);
#define kui_vmu_native_heap_discover rules_heap_discover
#include "../src/core/vmu_native_exit.c"
#undef kui_vmu_native_heap_discover
#define main existing_exit_main
#include "test_vmu_native_exit.c"
#undef main

#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* The rules of this build: bits 0 to 9, and rule 26's (bit 14). */
static const uint32_t all_rules=0x43ffu;
#else
static const uint32_t all_rules=(UINT32_C(1)<<(KUI_VMU_NATIVE_EXIT_RULE_LAST-KUI_VMU_NATIVE_EXIT_RULE_FIRST+1u))-1u;
#endif
static const uint32_t aliases[]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
static bool heap_known;static uint32_t heap_initializer,heap_table;
static enum kui_vmu_native_heap_result rules_heap_discover(const void *p,size_t n,uint32_t address,
    struct kui_vmu_native_heap *heap) {
    CHECK(p && n && address && heap);
    if(!heap_known) return KUI_VMU_NATIVE_HEAP_NONE;
    memset(heap,0,sizeof(*heap));heap->initializer=heap_initializer;heap->dispatch_table=heap_table;
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
static bool rules_pass(const unsigned char *data,size_t bytes,uint32_t address,
    const struct kui_vmu_native_patch_window *extra,size_t count,uint32_t rules,
    struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));
    bool result=kui_vmu_native_exit_discover_rules(data,bytes,address,extra,count,rules,out);
    if(!result) {struct kui_vmu_native_exit zero={0};CHECK(!memcmp(out,&zero,sizeof(*out)));}
    else CHECK(out->version==KUI_VMU_NATIVE_EXIT_VERSION && out->bytes==sizeof(*out) &&
        out->family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST && out->family<=KUI_VMU_NATIVE_EXIT_RULE_LAST &&
        (rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(out->family)) && kui_vmu_native_exit_shape_valid(out) &&
        out->load==address && out->image_bytes==bytes);
    return result;
}
/* The program is the rule's: today's check refuses it, and the second pass
 * returns it for every set of bits that holds the rule's and for no other,
 * with one and the same record. */
static void is_rule(const unsigned char *data,size_t bytes,uint32_t family,struct kui_vmu_native_exit *record) {
    struct kui_vmu_native_exit out,first;bool have=false;
    memset(&out,0xa5,sizeof(out));
    CHECK(!kui_vmu_native_exit_discover(data,bytes,load,&out));
    for(uint32_t rules=0u;rules<=all_rules;++rules) if(!(rules&~all_rules)) {
        bool expected=(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(family))!=0u;
        CHECK(rules_pass(data,bytes,load,NULL,0u,rules,&out)==expected);
        if(!expected) continue;
        CHECK(out.family==family);
        if(have) CHECK(!memcmp(&out,&first,sizeof(out)));
        first=out;have=true;
    }
    CHECK(have);*record=first;
}
/* No rule takes the program, whatever today's check says of it. */
static void no_rule(const unsigned char *data,size_t bytes) {
    struct kui_vmu_native_exit out;
    for(uint32_t rules=0u;rules<=all_rules;++rules) if(!(rules&~all_rules)) CHECK(!rules_pass(data,bytes,load,NULL,0u,rules,&out));
}
static bool today(const unsigned char *data,size_t bytes,struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));return kui_vmu_native_exit_discover(data,bytes,load,out);
}
/* The caller's hook windows are scanned with the rule's own: a pointer into
 * one refuses, and every load alias gives the record at that alias. */
static void windows_and_aliases(uint32_t family,unsigned first,unsigned second) {
    struct kui_vmu_native_exit out;
    const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(family);
    const struct kui_vmu_native_patch_window extra[]={{load+0x6a0u,12u},{load+0x6c0u,12u},{load+0x6e0u,12u}};
    unsigned char saved[4];memcpy(saved,image,4u);
    CHECK(rules_pass(image,sizeof(image),load,extra,3u,bit,&out) && out.family==family);
    word(image,load+0x6c2u);CHECK(!rules_pass(image,sizeof(image),load,extra,3u,bit,&out));
    CHECK(rules_pass(image,sizeof(image),load,NULL,0u,bit,&out));
    word(image,load+first+2u);CHECK(!rules_pass(image,sizeof(image),load,NULL,0u,bit,&out));
    word(image,load+second+2u);CHECK(!rules_pass(image,sizeof(image),load,NULL,0u,bit,&out));
    memcpy(image,saved,4u);
    for(unsigned a=0u;a<3u;a++) {
        uint32_t base=(load&UINT32_C(0x1fffffff))|aliases[a];
        CHECK(rules_pass(image,sizeof(image),base,NULL,0u,bit,&out));
        CHECK(out.family==family && out.entries[0]==base+first && out.entries[1]==base+second);
    }
}
/* The firmware check's body and the three loads of its flag words from
 * outside, as tests/test_vmu_native_firmware_exit.c authors them. */
static const unsigned fw=0x602u;
static void firmware_check(void) {
    static const uint16_t instructions[]={0xd30a,0x6430,0x654e,0x6053,
        0x8820,0x8901,0x2558,0x8b03,0xd208,0x6322,0x432b,0xe401,
        0xd006,0xd307,0xd206,0x2322,0x6102,0x412b,0xe403};
    static const uint32_t constants[]={0x8c0080f0u,0x8c0080fcu,0x8c0080fdu,
        0x8c0000e0u,0x8c008000u,0x8c000064u};
    halfword(image+fw-4u,0x000bu);halfword(image+fw-2u,0x0009u);
    for(unsigned i=0;i<19u;i++) halfword(image+fw+2u*i,instructions[i]);
    for(unsigned i=0;i<6u;i++) word(image+fw+38u+4u*i,constants[i]);
    long_load(0x510u,3u,fw+38u,0x8c0080f0u);
    long_load(0x514u,3u,fw+42u,0x8c0080fcu);
    long_load(0x518u,3u,fw+46u,0x8c0080fdu);
}
/* The PVR pair of pvr_fixture() with nothing beside it. */
static void pvr_pair_alone(void) {pvr_fixture(false);memset(image+exec,0,0xa8u);}
/* A complete terminal-dispatch block: the common fatal entry with its four
 * argument wrappers, the fatal routine that reaches the given SDK exit, the
 * two selector wrappers and the alternate table. */
static const unsigned terminal=0x482u,terminal_table=0x5e0u,terminal_fatal=0x5c0u;
static void terminal_block(uint32_t exit_entry) {
    static const struct {unsigned at;uint16_t op;} ops[]={
        {0,0x4f22},{4,0x3f0c},{8,0x2f56},{10,0x2f46},{14,0x2f36},{16,0x64f3},{18,0x420b},
        {20,0x740c},{24,0x430b},{26,0x0009},{30,0x3f1c},{32,0x4f26},{34,0x000b},{36,0x0009},
        {0x94,0x432b},{0x96,0x0009},{0x9c,0x432b},{0x9e,0x0009}};
    for(unsigned i=0;i<sizeof(ops)/sizeof(ops[0]);i++) halfword(image+terminal+ops[i].at,ops[i].op);
    for(unsigned i=0;i<8u;i++) {
        const struct kui_vmu_native_terminal_dispatch_word *w=&kui_vmu_native_terminal_dispatch_words[i];
        halfword(image+terminal+w->offset,(uint16_t)w->value);
        if(w->mask>>16) halfword(image+terminal+w->offset+2u,(uint16_t)(w->value>>16));
    }
    short_load(terminal+2u,0u,0x590u,0xff00u);short_load(terminal+28u,1u,0x592u,0x010cu);
    long_load(terminal+6u,3u,0x570u,load+0x7a0u);long_load(terminal+12u,2u,0x574u,load+0x7a4u);
    long_load(terminal+22u,3u,0x578u,load+terminal_fatal);
    heap_known=true;heap_initializer=load+0x700u;heap_table=load+0x7c0u;
    long_load(terminal+0x90u,3u,0x57cu,heap_initializer+0x46u);
    long_load(terminal+0x92u,4u,0x580u,load+terminal_table);
    long_load(terminal+0x98u,3u,0x584u,heap_initializer+0x46u);
    long_load(terminal+0x9au,4u,0x588u,heap_table);
    for(unsigned i=0;i<4u;i++)
        word(image+terminal_table+4u*i,load+terminal+kui_vmu_native_terminal_dispatch_entries[i]);
    halfword(image+terminal_fatal,0x4f22);long_load(terminal_fatal+2u,3u,terminal_fatal+0x10u,load+0x7a8u);
    halfword(image+terminal_fatal+4u,0x430b);halfword(image+terminal_fatal+6u,0x0009);
    long_load(terminal_fatal+8u,2u,terminal_fatal+0x14u,exit_entry);
    halfword(image+terminal_fatal+10u,0x422b);halfword(image+terminal_fatal+12u,0x4f26);
}
/* Rule a, family 12: a PVR pair with no loader, no loader prologue, no
 * firmware check and no terminal-dispatch block. */
static void rule_a_tests(void) {
    struct kui_vmu_native_exit out;
    pvr_pair_alone();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY,&out);
    CHECK(out.count==2u && out.entries[0]==load+pair && out.entries[1]==load+pair+54u &&
        !out.entries[2] && !out.entries[3] && !out.exec_thunk);
    CHECK(out.bios_vector_literal==load+pair+0x64u && out.cleanup==load+0x760u);
    CHECK(kui_vmu_native_exit_window(&out,0u)==12u && kui_vmu_native_exit_window(&out,1u)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY,pair,pair+54u);
    /* Every instruction and pool word of the pair is still held. */
    for(unsigned at=0u;at<0x48u;at+=2u) {pvr_pair_alone();image[pair+at]^=1u;no_rule(image,sizeof(image));}
    for(unsigned at=0x48u;at<0x68u;at+=4u) {pvr_pair_alone();image[pair+at]^=1u;no_rule(image,sizeof(image));}
    pvr_pair_alone();word(image+pair+0x68u,load+0x761u);no_rule(image,sizeof(image));
    /* A second pair of either kind. */
    pvr_pair_alone();memcpy(image+0x600u,image+pair,0x6cu);no_rule(image,sizeof(image));
    /* A loader prologue without a loader, and a complete loader of each
     * kind: the first is refused, the others are today's programs. */
    pvr_fixture(false);memset(image+exec+24u,0,0xa8u-24u);no_rule(image,sizeof(image));
    pvr_fixture(true);memset(image+exec+24u,0,0x78u-24u);no_rule(image,sizeof(image));
    pvr_fixture(false);CHECK(today(image,sizeof(image),&out));no_rule(image,sizeof(image));
    pvr_fixture(true);CHECK(today(image,sizeof(image),&out));no_rule(image,sizeof(image));
    /* A firmware check beside the pair is family 9's program, and a census
     * the firmware question answers negative for is refused. */
    pvr_pair_alone();firmware_check();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK);
    no_rule(image,sizeof(image));
    for(unsigned a=0u;a<3u;a++) for(unsigned target=0u;target<2u;target++) {
        pvr_pair_alone();
        long_load(0x80u,3u,0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        no_rule(image,sizeof(image));
    }
    /* The terminal-dispatch block is a real one: beside the ordinary pair it
     * is family 5's. Beside the PVR pair there is no such form, and the
     * rule refuses; without the block's table the pair alone passes again. */
    fixture();memset(image+exec,0,0x9cu);terminal_block(load+pair);
    CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH &&
        out.entries[2]==load+terminal && out.terminal_dispatch.table==load+terminal_table);
    no_rule(image,sizeof(image));
    for(unsigned second=0u;second<2u;second++) {
        pvr_pair_alone();terminal_block(load+pair+(second?54u:0u));
        CHECK(!today(image,sizeof(image),&out));no_rule(image,sizeof(image));
        memset(image+terminal_table,0,16u);
        is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY,&out);
        /* The block found and the allocator not: refused as today. */
        pvr_pair_alone();terminal_block(load+pair+(second?54u:0u));heap_known=false;
        no_rule(image,sizeof(image));
    }
    heap_known=false;
}
static unsigned char kept[0x100];
/* A restart routine at 0x600, as crt_fixture() authors it, added to the
 * program in hand. */
static void add_restart_routine(void) {
    static unsigned char program[sizeof(image)],routine[0x4cu];
    memcpy(program,image,sizeof(image));crt_fixture();memcpy(routine,image+0x600u,sizeof(routine));
    memcpy(image,program,sizeof(image));memcpy(image+0x600u,routine,sizeof(routine));
}
/* Rule b's shape: the PVR pair beside the ordinary loader of fixture(). */
static void pvr_pair_ordinary_loader(void) {
    pvr_fixture(false);memcpy(kept,image+pair,0x6cu);
    fixture();memset(image+pair,0,0x6cu);memcpy(image+pair,kept,0x6cu);
}
/* Rule b, family 13: a PVR pair and exactly one loader, the ordinary one
 * with its unused halfword 0. */
static void rule_b_tests(void) {
    struct kui_vmu_native_exit out;
    pvr_pair_ordinary_loader();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER,&out);
    CHECK(out.count==3u && out.entries[0]==load+pair && out.entries[1]==load+pair+54u &&
        out.entries[2]==load+exec && !out.entries[3] && out.exec_thunk==load+exec+106u);
    CHECK(out.bios_vector_literal==load+pair+0x64u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<3u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER,pair,pair+54u);
    pvr_pair_ordinary_loader();word(image,load+exec+2u);no_rule(image,sizeof(image));
    /* Every instruction of the loader and of the pair, and the loader's
     * unused halfword in either fill value but 0. */
    for(unsigned at=0u;at<sizeof(exec_words);at+=2u) {
        pvr_pair_ordinary_loader();image[exec+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at<0x48u;at+=2u) {
        pvr_pair_ordinary_loader();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    pvr_pair_ordinary_loader();halfword(image+exec+114u,0xffffu);no_rule(image,sizeof(image));
    /* Its pool: the context, each call target, the pair's first routine as
     * the seventh, the boot entry and the thunk's context. */
    pvr_pair_ordinary_loader();word(image+exec+0x74u,load+0x741u);no_rule(image,sizeof(image));
    for(unsigned i=0u;i<6u;i++) {
        pvr_pair_ordinary_loader();word(image+exec+0x78u+i*4u,UINT32_C(0xff000000));no_rule(image,sizeof(image));
    }
    pvr_pair_ordinary_loader();word(image+exec+0x90u,load+pair+54u);no_rule(image,sizeof(image));
    pvr_pair_ordinary_loader();word(image+exec+0x94u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    pvr_pair_ordinary_loader();word(image+exec+0x98u,load+0x748u);no_rule(image,sizeof(image));
    /* A second loader of either kind, and an unknown consumer. */
    pvr_pair_ordinary_loader();memcpy(image+0x600u,image+exec,0x9cu);no_rule(image,sizeof(image));
    pvr_fixture(false);memcpy(kept,image+exec,0xa8u);pvr_pair_ordinary_loader();
    memcpy(image+0x600u,kept,0xa8u);no_rule(image,sizeof(image));
    for(unsigned target=0u;target<2u;target++) {
        pvr_pair_ordinary_loader();
        long_load(0x80u,3u,0x100u,target?UINT32_C(0x8c008300):UINT32_C(0x8c0000e0));no_rule(image,sizeof(image));
    }
    /* A restart routine is family 6's, beside the PVR loader only: there it
     * is today's program, here it refuses. A firmware check refuses too. */
    crt_fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP);
    no_rule(image,sizeof(image));
    pvr_pair_ordinary_loader();add_restart_routine();no_rule(image,sizeof(image));
    pvr_pair_ordinary_loader();firmware_check();no_rule(image,sizeof(image));
    /* The ordinary pair beside the same loader is family 1's, today's. */
    fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_FAMILY);
    no_rule(image,sizeof(image));
}
/* Rule c's shape: the early pair of early_fixture() and the ordinary loader
 * of fixture(), whose seventh call reaches the pair's first routine. */
static void early_pair_ordinary_loader(uint16_t fill) {
    fixture();memcpy(kept,image+exec,0x9cu);
    early_fixture(fill);memcpy(image+exec,kept,0x9cu);word(image+exec+0x90u,load+early);
}
/* Rule c, family 14: the early pair and exactly one loader, the ordinary one
 * with its unused halfword 0. */
static void rule_c_tests(void) {
    struct kui_vmu_native_exit out;
    for(unsigned f=0u;f<2u;f++) {
        /* The pair's own fill halfword is either value, as for family 7. */
        early_pair_ordinary_loader(f?UINT16_C(0xffff):0u);
        is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_EARLY_LOADER,&out);
        CHECK(out.count==3u && out.entries[0]==load+early && out.entries[1]==load+early+8u &&
            out.entries[2]==load+exec && !out.entries[3] && out.exec_thunk==load+exec+106u);
        CHECK(out.bios_vector_literal==load+early+0x1cu && out.cleanup==load+0x760u);
        CHECK(kui_vmu_native_exit_window(&out,0u)==8u && kui_vmu_native_exit_window(&out,1u)==12u &&
            kui_vmu_native_exit_window(&out,2u)==12u);
    }
    early_pair_ordinary_loader(0u);windows_and_aliases(KUI_VMU_NATIVE_EXIT_EARLY_LOADER,early,early+8u);
    /* The loader's entry window is scanned; its body past the window is
     * held as family 1 holds it, by the census and not by a closure. */
    early_pair_ordinary_loader(0u);word(image,load+exec+2u);no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);word(image,load+exec+40u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_EARLY_LOADER,&out);
    /* Every instruction of the loader and of the pair, and the loader's
     * unused halfword as 0xffff. */
    for(unsigned at=0u;at<sizeof(exec_words);at+=2u) {
        early_pair_ordinary_loader(0u);image[exec+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at<0x1au;at+=2u) {
        early_pair_ordinary_loader(0u);image[early+at]^=1u;no_rule(image,sizeof(image));
    }
    early_pair_ordinary_loader(0u);halfword(image+exec+114u,0xffffu);no_rule(image,sizeof(image));
    /* The seventh call must reach the pair's first routine; the boot entry
     * and the thunk's context are the loader's own. */
    early_pair_ordinary_loader(0u);word(image+exec+0x90u,load+early+8u);no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);word(image+exec+0x90u,load+0x720u);no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);word(image+exec+0x94u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);word(image+exec+0x98u,load+0x748u);no_rule(image,sizeof(image));
    /* At most one loader of any kind: a second ordinary one, a compact one
     * as well, and a loader prologue without its loader. */
    early_pair_ordinary_loader(0u);memcpy(image+0x600u,image+exec,0x9cu);no_rule(image,sizeof(image));
    pvr_fixture(true);memcpy(kept,image+exec,0x78u);early_pair_ordinary_loader(0u);
    memcpy(image+0x600u,kept,0x78u);no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);memcpy(image+0x600u,image+exec,24u);no_rule(image,sizeof(image));
    /* The PVR loader beside the early pair is not a rule of this round. */
    pvr_fixture(false);memcpy(kept,image+exec,0xa8u);early_fixture(0u);
    memcpy(image+exec,kept,0xa8u);word(image+exec+0x98u,load+early);no_rule(image,sizeof(image));
    /* An unknown consumer, a load of the boot entry anywhere but the
     * loader's, and a firmware check beside the loader. */
    for(unsigned target=0u;target<2u;target++) {
        early_pair_ordinary_loader(0u);
        long_load(0x80u,3u,0x100u,target?UINT32_C(0x8c008300):UINT32_C(0x8c0000e0));no_rule(image,sizeof(image));
    }
    early_pair_ordinary_loader(0u);firmware_check();no_rule(image,sizeof(image));
    /* The early pair alone is family 7's, today's. */
    early_fixture(0u);CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR);
    no_rule(image,sizeof(image));
}
/* Rule d's shape: the PVR pair, the compact loader and the firmware check. */
static void pvr_compact_firmware(void) {pvr_fixture(true);firmware_check();}
/* Rule d, family 15: a PVR pair, exactly one loader and it is the compact
 * one, and the firmware check as the fourth entry. */
static void rule_d_tests(void) {
    struct kui_vmu_native_exit out;
    pvr_compact_firmware();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE,&out);
    CHECK(out.count==4u && out.entries[0]==load+pair && out.entries[1]==load+pair+54u &&
        out.entries[2]==load+exec && out.entries[3]==load+fw && out.exec_thunk==load+exec+76u);
    CHECK(out.bios_vector_literal==load+pair+0x64u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<4u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE,pair,pair+54u);
    pvr_compact_firmware();word(image,load+exec+2u);no_rule(image,sizeof(image));
    pvr_compact_firmware();word(image,load+fw+2u);no_rule(image,sizeof(image));
    /* No firmware check: the plain arrangement is family 3's, today's. */
    pvr_fixture(true);CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT);
    no_rule(image,sizeof(image));
    /* Every instruction and constant of the check, of the loader and of
     * the pair. */
    for(unsigned at=0u;at<62u;at+=2u) {
        pvr_compact_firmware();image[fw+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at<0x54u;at+=2u) {
        pvr_compact_firmware();image[exec+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at<0x48u;at+=2u) {
        pvr_compact_firmware();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    /* The loader's load of the boot entry is the one the question is told
     * of: a changed boot word, and a load of the boot entry or of the
     * vector anywhere else, make the answer negative. */
    pvr_compact_firmware();word(image+exec+0x70u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    pvr_compact_firmware();word(image+exec+0x74u,load+0x748u);no_rule(image,sizeof(image));
    for(unsigned a=0u;a<3u;a++) for(unsigned target=0u;target<2u;target++) {
        pvr_compact_firmware();
        long_load(0x80u,3u,0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        no_rule(image,sizeof(image));
    }
    /* The check's body reads four of its six words itself. The other two
     * (the first and the third) must be loaded by code before its entry:
     * without either load the question finds no check. */
    for(unsigned i=0u;i<3u;i+=2u) {
        pvr_compact_firmware();halfword(image+0x510u+4u*i,0x0009u);no_rule(image,sizeof(image));
    }
    /* A restart routine's first instructions anywhere in the program. */
    pvr_compact_firmware();
    {static const uint16_t start[]={0x006a,0xc906,0x406a,0xc70e,0x6f02};
     for(unsigned i=0u;i<5u;i++) halfword(image+0x680u+2u*i,start[i]);}
    no_rule(image,sizeof(image));
    /* A second loader, and a second check. */
    pvr_compact_firmware();memcpy(image+0x680u,image+exec,0x78u);no_rule(image,sizeof(image));
    pvr_compact_firmware();memcpy(image+0x700u,image+fw-4u,66u);no_rule(image,sizeof(image));
    /* The question is asked beside the compact loader only. Beside the PVR
     * loader the check's own loads of the vector are unknown consumers of
     * today's census, and the ordinary pair with a compact loader is no
     * rule of this round. */
    pvr_fixture(false);firmware_check();no_rule(image,sizeof(image));
    pvr_fixture(true);memcpy(kept,image+exec,0x78u);fixture();memset(image+exec,0,0x9cu);
    memcpy(image+exec,kept,0x78u);firmware_check();no_rule(image,sizeof(image));
}
/* Rule e's shape: fixture() with the loader's unused halfword as 0xffff. */
static void filled_loader(void) {fixture();halfword(image+exec+114u,0xffffu);}
/* Rule e, family 16: the ordinary pair and the ordinary loader whose unused
 * halfword at + 114 is 0xffff. */
static void rule_e_tests(void) {
    struct kui_vmu_native_exit out;
    for(unsigned f=0u;f<2u;f++) {
        /* The pair's own fill halfword is either value, as for family 1. */
        filled_loader();halfword(image+pair+66u,f?UINT16_C(0xffff):0u);
        is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_FAMILY_FILL,&out);
        CHECK(out.count==3u && out.entries[0]==load+pair && out.entries[1]==load+pair+48u &&
            out.entries[2]==load+exec && !out.entries[3] && out.exec_thunk==load+exec+106u);
        CHECK(out.bios_vector_literal==load+pair+0x58u && out.cleanup==load+0x760u);
        for(unsigned i=0u;i<3u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    }
    filled_loader();windows_and_aliases(KUI_VMU_NATIVE_EXIT_FAMILY_FILL,pair,pair+48u);
    filled_loader();word(image,load+exec+2u);no_rule(image,sizeof(image));
    /* The halfword is 0 (today's program) or 0xffff (the rule's), and no
     * other value. */
    fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_FAMILY);
    no_rule(image,sizeof(image));
    for(unsigned bit=0u;bit<16u;bit++) {
        fixture();halfword(image+exec+114u,(uint16_t)(1u<<bit));no_rule(image,sizeof(image));
        fixture();halfword(image+exec+114u,(uint16_t)(0xffffu^(1u<<bit)));no_rule(image,sizeof(image));
    }
    /* Every other word of the loader and of the pair, and its pool. */
    for(unsigned at=0u;at+2u<sizeof(exec_words);at+=2u) {
        filled_loader();image[exec+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at+2u<sizeof(pair_words);at+=2u) {
        filled_loader();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    filled_loader();word(image+exec+0x74u,load+0x741u);no_rule(image,sizeof(image));
    filled_loader();word(image+exec+0x90u,load+pair+48u);no_rule(image,sizeof(image));
    filled_loader();word(image+exec+0x94u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    filled_loader();word(image+exec+0x98u,load+0x748u);no_rule(image,sizeof(image));
    /* A second loader with either halfword, and an unknown consumer. */
    filled_loader();memcpy(image+0x600u,image+exec,0x9cu);no_rule(image,sizeof(image));
    filled_loader();memcpy(image+0x600u,image+exec,0x9cu);halfword(image+0x600u+114u,0u);
    no_rule(image,sizeof(image));
    for(unsigned target=0u;target<2u;target++) {
        filled_loader();
        long_load(0x80u,3u,0x100u,target?UINT32_C(0x8c008300):UINT32_C(0x8c0000e0));no_rule(image,sizeof(image));
    }
    /* The same halfword beside a PVR pair or the early pair needs two
     * rules, and the PVR loader's own unused halfword stays 0. */
    pvr_pair_ordinary_loader();halfword(image+exec+114u,0xffffu);no_rule(image,sizeof(image));
    early_pair_ordinary_loader(0u);halfword(image+exec+114u,0xffffu);no_rule(image,sizeof(image));
    pvr_fixture(false);halfword(image+exec+122u,0xffffu);no_rule(image,sizeof(image));
}
/* Rule f needs a pointer whose low halfword reads as a load instruction
 * (0xdnnn), so its program is longer than `image`: the same authored
 * functions, in 56 KiB. */
static unsigned char big[0xe000];
static void enlarge(void) {memset(big,0,sizeof(big));memcpy(big,image,sizeof(image));}
/* A data word in the loader's table at `at` (a call target the loader
 * holds): read as an instruction it is a load whose literal is `value`. */
static void data_word(unsigned at,unsigned slot,uint32_t value) {
    unsigned pc=(at+4u)&~3u;
    CHECK(!(at&3u) && slot>=pc && !((slot-pc)&7u) && slot-pc<=1016u);
    word(big+at,load+0xd100u+(slot-pc)/4u);word(big+slot,value);
}
/* Rule f's shape: the PVR pair, the PVR loader, and one word of the
 * loader's table that reads as a load of the boot entry. */
static void pool_word_program(void) {
    pvr_fixture(false);enlarge();data_word(exec+0x80u,0x504u,UINT32_C(0x8c008300));
}
/* The rule's bit alone, no bit, and every bit. */
static void no_rule_big(void) {
    struct kui_vmu_native_exit out;
    const uint32_t sets[]={0u,KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL),all_rules};
    for(unsigned i=0u;i<3u;i++) CHECK(!rules_pass(big,sizeof(big),load,NULL,0u,sets[i],&out));
}
static bool rule_f_big(struct kui_vmu_native_exit *out) {
    return rules_pass(big,sizeof(big),load,NULL,0u,
        KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL),out) &&
        out->family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL;
}
/* Rule f, family 17: a PVR pair, exactly one loader and it is the PVR one,
 * its whole body closed, and exactly one data word in its table. */
static void rule_f_tests(void) {
    struct kui_vmu_native_exit out;
    pool_word_program();is_rule(big,sizeof(big),KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL,&out);
    CHECK(out.count==3u && out.entries[0]==load+pair && out.entries[1]==load+pair+54u &&
        out.entries[2]==load+exec && !out.entries[3] && out.exec_thunk==load+exec+112u);
    CHECK(out.bios_vector_literal==load+pair+0x64u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<3u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    for(unsigned a=0u;a<3u;a++) {
        uint32_t base=(load&UINT32_C(0x1fffffff))|aliases[a];
        CHECK(rules_pass(big,sizeof(big),base,NULL,0u,all_rules,&out) && out.entries[1]==base+pair+54u);
    }
    /* The word reads as a load of the vector as well, and stands at any
     * word of the table that the loader's shape leaves free. */
    pvr_fixture(false);enlarge();data_word(exec+0x80u,0x504u,UINT32_C(0xac0000e0));CHECK(rule_f_big(&out));
    for(unsigned i=0u;i<6u;i++) {
        pvr_fixture(false);enlarge();data_word(exec+0x80u+4u*i,0x504u+12u*i,UINT32_C(0x8c008300));
        CHECK(rule_f_big(&out));
    }
    /* None is the plain arrangement, family 2's and today's. Two refuse. */
    pvr_fixture(false);enlarge();CHECK(today(big,sizeof(big),&out) && out.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR);
    no_rule(big,sizeof(big));
    pool_word_program();data_word(exec+0x84u,0x510u,UINT32_C(0x8c0000e0));no_rule(big,sizeof(big));
    pool_word_program();data_word(exec+0x84u,0x510u,UINT32_C(0x8c008300));no_rule_big();
    /* A hit anywhere outside the table is today's unknown consumer. */
    for(unsigned target=0u;target<2u;target++) {
        pool_word_program();memcpy(image,big,sizeof(image));
        long_load(0x80u,3u,0x100u,target?UINT32_C(0x8c008300):UINT32_C(0x8c0000e0));
        memcpy(big,image,sizeof(image));no_rule_big();
    }
    /* The caller's hook windows and the rule's own entry windows. */
    {const struct kui_vmu_native_patch_window extra[]={{load+0x6a0u,12u},{load+0x6c0u,12u},{load+0x6e0u,12u}};
     const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL);
     pool_word_program();CHECK(rules_pass(big,sizeof(big),load,extra,3u,bit,&out));
     word(big,load+0x6c2u);CHECK(!rules_pass(big,sizeof(big),load,extra,3u,bit,&out));
     CHECK(rule_f_big(&out));}
    pool_word_program();word(big,load+pair+2u);no_rule_big();
    pool_word_program();word(big,load+pair+56u);no_rule_big();
    /* The closure of the loader's whole body. Each of these is accepted
     * beside the plain arrangement today, where the body is not closed;
     * with the data word each refuses. The start and the thunk stay ways in. */
    for(unsigned kind=0u;kind<8u;kind++) for(unsigned with=0u;with<2u;with++) {
        pvr_fixture(false);enlarge();if(with) data_word(exec+0x80u,0x504u,UINT32_C(0x8c008300));
        bool open=kind>=6u;
        if(kind==0u) halfword(big+0x300u,(uint16_t)(0xa000u|((exec+40u-0x304u)/2u)));      /* BRA into the body */
        else if(kind==1u) halfword(big+0x3f0u,(uint16_t)(0x8900u|((exec+40u-0x3f4u)/2u))); /* BT into the body */
        else if(kind==2u) word(big+0x10u,load+exec+40u);                                   /* a pointer to its inside */
        else if(kind==3u) halfword(big+0x3f0u,(uint16_t)(0xd000u|((exec+0x84u-0x3f4u)/4u)));/* a load from its table */
        else if(kind==4u) halfword(big+0x3f0u,(uint16_t)(0x9000u|((exec+0x78u-0x3f4u)/2u)));/* a halfword load from it */
        else if(kind==5u) halfword(big+0x3f0u,(uint16_t)(0xc700u|((exec+0x7cu-0x3f4u)/4u)));/* an address taken of it */
        else if(kind==6u) halfword(big+0x300u,(uint16_t)(0xa000u|((exec+112u-0x304u)/2u)));/* BRA to the thunk */
        else word(big+0x10u,load+exec+112u);                                               /* a pointer to the thunk */
        if(!with) {CHECK(today(big,sizeof(big),&out) && out.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR);continue;}
        if(open) CHECK(rule_f_big(&out));
        else no_rule_big();
    }
    /* Every instruction of the loader and of the pair. */
    for(unsigned at=0u;at<0x78u;at+=2u) {pool_word_program();big[exec+at]^=1u;no_rule_big();}
    for(unsigned at=0u;at<0x48u;at+=2u) {pool_word_program();big[pair+at]^=1u;no_rule_big();}
    /* A second loader, and a restart routine: beside the plain arrangement
     * the routine is family 6's, today's; with the data word it refuses. */
    pool_word_program();memcpy(big+0x700u,big+exec,0xa8u);no_rule_big();
    for(unsigned with=0u;with<2u;with++) {
        crt_fixture();enlarge();word(big+0x600u+0x44u,load+sizeof(big));
        if(with) data_word(exec+0x80u,0x504u,UINT32_C(0x8c008300));
        if(with) no_rule(big,sizeof(big));
        else CHECK(today(big,sizeof(big),&out) && out.family==KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP);
    }
    /* A data word in another loader's table is no rule: the compact loader
     * beside the PVR pair, and the ordinary loader beside either pair. */
    pvr_fixture(true);enlarge();data_word(exec+0x58u,0x504u,UINT32_C(0x8c008300));no_rule(big,sizeof(big));
    fixture();enlarge();data_word(exec+0x78u,0x504u,UINT32_C(0x8c008300));no_rule(big,sizeof(big));
    pvr_pair_ordinary_loader();enlarge();data_word(exec+0x78u,0x504u,UINT32_C(0x8c008300));no_rule(big,sizeof(big));
}
/* Rule g's shape: the ordinary pair of fixture() and the compact loader of
 * pvr_fixture(true) in the loader's place. */
static void pair_compact(void) {
    pvr_fixture(true);memcpy(kept,image+exec,0x78u);
    fixture();memset(image+exec,0,0x9cu);memcpy(image+exec,kept,0x78u);
}
/* Rule g, family 18 (docs/cdda-groups-b-d-after-e1-study.md, "The spec"):
 * the ordinary pair and exactly one loader, the compact one, with no
 * firmware check. */
static void rule_g_tests(void) {
    struct kui_vmu_native_exit out;
    pair_compact();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_COMPACT,&out);
    CHECK(out.count==3u && out.entries[0]==load+pair && out.entries[1]==load+pair+48u &&
        out.entries[2]==load+exec && !out.entries[3] && out.exec_thunk==load+exec+76u);
    CHECK(out.bios_vector_literal==load+pair+0x58u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<3u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT,pair,pair+48u);
    pair_compact();word(image,load+exec+2u);no_rule(image,sizeof(image));
    /* Its entry window is scanned; the rest of its body is held by the
     * witness and the census, not closed (the owner's decision). */
    pair_compact();word(image,load+exec+40u);is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_COMPACT,&out);
    /* Every instruction of the loader and of the pair, and its pool: the
     * context, each call, the boot entry at + 78 and the thunk's context. */
    for(unsigned at=0u;at<0x54u;at+=2u) {pair_compact();image[exec+at]^=1u;no_rule(image,sizeof(image));}
    for(unsigned at=0u;at+2u<sizeof(pair_words);at+=2u) {
        pair_compact();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    pair_compact();word(image+exec+0x54u,load+0x741u);no_rule(image,sizeof(image));
    for(unsigned i=0u;i<6u;i++) {
        pair_compact();word(image+exec+0x58u+4u*i,UINT32_C(0xff000000));no_rule(image,sizeof(image));
    }
    pair_compact();word(image+exec+0x70u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    pair_compact();word(image+exec+0x74u,load+0x748u);no_rule(image,sizeof(image));
    /* Beside a PVR pair the compact loader stays family 3's, today's. */
    pvr_fixture(true);CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT);
    no_rule(image,sizeof(image));
    /* Two loaders refuse: a second compact one, or the ordinary one too. */
    pair_compact();memcpy(image+0x600u,image+exec,0x78u);no_rule(image,sizeof(image));
    fixture();memcpy(kept,image+exec,0x9cu);pair_compact();memcpy(image+0x600u,kept,0x9cu);
    no_rule(image,sizeof(image));
    /* A firmware check beside it refuses: its loads are unowned. So do an
     * unknown consumer and a restart routine. */
    pair_compact();firmware_check();no_rule(image,sizeof(image));
    for(unsigned a=0u;a<3u;a++) for(unsigned target=0u;target<2u;target++) {
        pair_compact();
        long_load(0x80u,3u,0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        no_rule(image,sizeof(image));
    }
    pair_compact();add_restart_routine();no_rule(image,sizeof(image));
    /* The ordinary pair with the ordinary loader is family 1's, today's. */
    fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_FAMILY);
    no_rule(image,sizeof(image));
}
/* Rule h's shape: the ordinary pair of fixture() alone, and the restart
 * routine of crt_fixture() at 0x600: its range starts at the program's end
 * and its stack is 32 bytes below the range's end, 32-aligned. */
static const unsigned restart=0x600u;
static void pair_restart(void) {
    fixture();memset(image+exec,0,0x9cu);add_restart_routine();
}
/* Rule h, family 19: the ordinary pair, no loader and no loader prologue,
 * one restart routine and no firmware check. */
static void rule_h_tests(void) {
    struct kui_vmu_native_exit out;
    pair_restart();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    CHECK(out.count==3u && out.entries[0]==load+pair && out.entries[1]==load+pair+48u &&
        out.entries[2]==load+restart && !out.entries[3] && !out.exec_thunk);
    CHECK(out.bios_vector_literal==load+pair+0x58u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<3u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PAIR_RESTART,pair,pair+48u);
    /* The two conditions dropped: a stack 4-aligned only, and a stack
     * anywhere but 32 bytes below the range's end. */
    pair_restart();word(image+restart+0x40u,load+0x10004u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    pair_restart();word(image+restart+0x40u,load+0x20000u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    /* The conditions kept: the stack direct and 4-aligned; the range direct,
     * in one area, starting at the program's end and longer than 32 bytes. */
    pair_restart();word(image+restart+0x40u,load+0x10002u);no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x40u,UINT32_C(0x00010000));no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x44u,load+sizeof(image)+4u);no_rule(image,sizeof(image));
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
    /* With E2 a begin inside the image over zeros is the rule's
     * (zero_bss_tests); a nonzero byte after it still refuses. */
    pair_restart();word(image+restart+0x44u,load+sizeof(image)-4u);image[sizeof(image)-1u]=1u;
    no_rule(image,sizeof(image));
#else
    pair_restart();word(image+restart+0x44u,load+sizeof(image)-4u);no_rule(image,sizeof(image));
#endif
    pair_restart();word(image+restart+0x44u,(load|UINT32_C(0x20000000))+sizeof(image));no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x48u,load+sizeof(image)+32u);no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x48u,load+sizeof(image)+33u);word(image+restart+0x40u,load+sizeof(image)+4u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    pair_restart();word(image+restart+0x48u,UINT32_C(0x00011000));no_rule(image,sizeof(image));
    /* Initialize and cleanup outside the body; the boot load at + 36. */
    pair_restart();word(image+restart+0x3cu,load+restart+0x20u);no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x38u,load+restart+0x30u);no_rule(image,sizeof(image));
    pair_restart();word(image+restart+0x34u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    pair_restart();halfword(image+restart+36u,0x0009u);no_rule(image,sizeof(image));
    /* Every instruction of the routine and of the pair. */
    for(unsigned at=0u;at<0x34u;at+=2u) {pair_restart();image[restart+at]^=1u;no_rule(image,sizeof(image));}
    for(unsigned at=0u;at+2u<sizeof(pair_words);at+=2u) {
        pair_restart();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    /* A reference into the routine's body: a branch, a pointer, and the
     * halt at + 48 (the one way in that stays). */
    pair_restart();halfword(image+0x100u,(uint16_t)(0xa000u|((restart+20u-0x104u)/2u)));no_rule(image,sizeof(image));
    pair_restart();word(image+0x10u,load+restart+20u);no_rule(image,sizeof(image));
    pair_restart();word(image+0x10u,load+restart+48u);is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    pair_restart();word(image,load+restart+2u);no_rule(image,sizeof(image));
    /* Two restart routines, or one prologue without its body. */
    pair_restart();memcpy(image+0x680u,image+restart,0x4cu);no_rule(image,sizeof(image));
    pair_restart();memcpy(image+0x680u,image+restart,10u);no_rule(image,sizeof(image));
    /* A loader, a loader prologue, a firmware check or an unknown consumer
     * beside it refuses. */
    pair_restart();{fixture();memcpy(kept,image+exec,0x9cu);}pair_restart();memcpy(image+exec,kept,0x9cu);
    no_rule(image,sizeof(image));
    pair_restart();memcpy(image+exec,kept,24u);no_rule(image,sizeof(image));
    pair_restart();firmware_check();no_rule(image,sizeof(image));
    for(unsigned a=0u;a<3u;a++) for(unsigned target=0u;target<2u;target++) {
        pair_restart();
        long_load(0x80u,3u,0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        no_rule(image,sizeof(image));
    }
    /* Beside a PVR pair alone the routine is no rule's, and beside the PVR
     * loader it is family 6's, today's. */
    pvr_pair_alone();add_restart_routine();no_rule(image,sizeof(image));
    crt_fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP);
    /* Family 6's witness keeps both stack conditions. */
    crt_fixture();word(image+restart+0x40u,load+0x10004u);CHECK(!today(image,sizeof(image),&out));
    /* The ordinary pair alone is family 4's, today's. */
    fixture();memset(image+exec,0,0x9cu);CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_PAIR_ONLY);
    no_rule(image,sizeof(image));
}
/* Rule i's shape: the ordinary pair alone, the firmware check of
 * firmware_check() at 0x602 and the restart routine of crt_fixture() moved
 * to 0x780, clear of the check, of the pair's cleanup target (0x760) and of
 * the routine's own initialize and cleanup targets (0x700, 0x720). */
static const unsigned late_restart=0x780u;
static void pair_firmware_restart(void) {
    static unsigned char routine[0x4cu];
    crt_fixture();memcpy(routine,image+restart,sizeof(routine));
    fixture();memset(image+exec,0,0x9cu);firmware_check();
    memcpy(image+late_restart,routine,sizeof(routine));
}
/* Rule i, family 20: rule h's arrangement with the firmware check. */
static void rule_i_tests(void) {
    struct kui_vmu_native_exit out;
    pair_firmware_restart();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART,&out);
    CHECK(out.count==4u && out.entries[0]==load+pair && out.entries[1]==load+pair+48u &&
        out.entries[2]==load+fw && out.entries[3]==load+late_restart && !out.exec_thunk);
    CHECK(out.bios_vector_literal==load+pair+0x58u && out.cleanup==load+0x760u);
    for(unsigned i=0u;i<4u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    windows_and_aliases(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART,pair,pair+48u);
    pair_firmware_restart();word(image,load+fw+2u);no_rule(image,sizeof(image));
    pair_firmware_restart();word(image,load+late_restart+2u);no_rule(image,sizeof(image));
    pair_firmware_restart();word(image+0x10u,load+late_restart+20u);no_rule(image,sizeof(image));
    /* Without the check it is rule h's program; without the routine, the
     * pair and the check are family 9's, today's. */
    pair_firmware_restart();memset(image+fw-4u,0,66u);memset(image+0x510u,0,12u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    CHECK(out.entries[2]==load+late_restart && !out.entries[3]);
    pair_firmware_restart();memset(image+late_restart,0,0x4cu);
    CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK);
    no_rule(image,sizeof(image));
    /* A firmware load elsewhere, or a boot load elsewhere, refuses. */
    for(unsigned a=0u;a<3u;a++) for(unsigned target=0u;target<2u;target++) {
        pair_firmware_restart();
        long_load(0x80u,3u,0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        no_rule(image,sizeof(image));
    }
    /* Every instruction and constant of the check, every instruction of
     * the routine and of the pair. */
    for(unsigned at=0u;at<62u;at+=2u) {pair_firmware_restart();image[fw+at]^=1u;no_rule(image,sizeof(image));}
    for(unsigned at=0u;at<0x34u;at+=2u) {
        pair_firmware_restart();image[late_restart+at]^=1u;no_rule(image,sizeof(image));
    }
    for(unsigned at=0u;at+2u<sizeof(pair_words);at+=2u) {
        pair_firmware_restart();image[pair+at]^=1u;no_rule(image,sizeof(image));
    }
    /* The check's first and third words loaded before its entry. */
    for(unsigned i=0u;i<3u;i+=2u) {
        pair_firmware_restart();halfword(image+0x510u+4u*i,0x0009u);no_rule(image,sizeof(image));
    }
    /* The routine's conditions are rule h's. */
    pair_firmware_restart();word(image+late_restart+0x34u,UINT32_C(0x8c008304));no_rule(image,sizeof(image));
    pair_firmware_restart();word(image+late_restart+0x44u,load+sizeof(image)+4u);no_rule(image,sizeof(image));
    pair_firmware_restart();word(image+late_restart+0x40u,load+0x10004u);
    is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART,&out);
    /* Two routines, two checks, a loader or a PVR pair. */
    pair_firmware_restart();memcpy(image+0x680u,image+late_restart,0x4cu);no_rule(image,sizeof(image));
    pair_firmware_restart();memcpy(image+0x6c0u,image+fw-4u,66u);no_rule(image,sizeof(image));
    fixture();memcpy(kept,image+exec,0x9cu);pair_firmware_restart();memcpy(image+exec,kept,0x9cu);
    no_rule(image,sizeof(image));
    pvr_pair_alone();firmware_check();
    {static unsigned char routine[0x4cu];unsigned char program[sizeof(image)];
     memcpy(program,image,sizeof(image));crt_fixture();memcpy(routine,image+restart,sizeof(routine));
     memcpy(image,program,sizeof(image));memcpy(image+late_restart,routine,sizeof(routine));}
    no_rule(image,sizeof(image));
}
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
/* Exit widening E2 (docs/cdda-looney-tunes-round-a-spec.md 2.3): rule h's
 * and rule i's restart routine may begin its clear inside the image when
 * every byte from there to the image's end is zero. The routine's begin
 * literal is at + 0x44. */
static unsigned zero_from(void) {
    unsigned z=sizeof(image);
    while(z && !image[z-1u]) --z;
    return (z+3u)&~3u;
}
static void zero_bss_case(void (*build)(void),unsigned routine,uint32_t family) {
    struct kui_vmu_native_exit out;
    build();const unsigned z=zero_from();
    CHECK(z>=routine+0x4cu && z+8u<sizeof(image));
    /* Begin at the image's end: found, as today; the helper is false. */
    is_rule(image,sizeof(image),family,&out);
    CHECK(!kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),&out));
    /* Begin inside, zeros to the end: the rules call finds it with the
     * same entries, the bare check refuses; the helper is true. */
    for(unsigned at=z;at<sizeof(image);at+=4u) {
        build();word(image+routine+0x44u,load+at);
        is_rule(image,sizeof(image),family,&out);
        CHECK(out.entries[family==KUI_VMU_NATIVE_EXIT_PAIR_RESTART?2u:3u]==load+routine);
        CHECK(kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),&out));
        /* In every alias of the load address (the literals as authored). */
        for(unsigned a=0u;a<3u;a++) {
            const uint32_t base=(load&UINT32_C(0x1fffffff))|aliases[a];
            build();word(image+routine+0x44u,load+at);
            CHECK(rules_pass(image,sizeof(image),base,NULL,0u,KUI_VMU_NATIVE_EXIT_RULE_BIT(family),&out));
            CHECK(out.family==family && kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),&out));
        }
    }
    /* One nonzero byte anywhere after begin: refused. */
    for(unsigned at=z;at<sizeof(image);at++) {
        build();word(image+routine+0x44u,load+z);image[at]=1u;no_rule(image,sizeof(image));
    }
    /* Begin where a nonzero byte follows (inside the routine or before the
     * zeros), at the load address or before it, or past the end: refused. */
    build();word(image+routine+0x44u,load+z-4u);no_rule(image,sizeof(image));
    build();word(image+routine+0x44u,load+routine);no_rule(image,sizeof(image));
    build();word(image+routine+0x44u,load);no_rule(image,sizeof(image));
    build();word(image+routine+0x44u,load-4u);no_rule(image,sizeof(image));
    build();word(image+routine+0x44u,load+sizeof(image)+4u);no_rule(image,sizeof(image));
    /* Begin and end in different areas, or end within 32 bytes of begin:
     * refused, as at the image's end. */
    build();word(image+routine+0x44u,(load|UINT32_C(0x20000000))+z);no_rule(image,sizeof(image));
    build();word(image+routine+0x44u,load+z);word(image+routine+0x48u,load+z+32u);no_rule(image,sizeof(image));
}
static void zero_bss_tests(void) {
    zero_bss_case(pair_restart,restart,KUI_VMU_NATIVE_EXIT_PAIR_RESTART);
    zero_bss_case(pair_firmware_restart,late_restart,KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART);
    /* The helper: false for no record, for another family (family 6's
     * routine, today's; the pair alone), and for a short image. */
    struct kui_vmu_native_exit out;
    CHECK(!kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),NULL));
    pair_restart();is_rule(image,sizeof(image),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,&out);
    CHECK(!kui_vmu_native_exit_crt_zero_bss(NULL,sizeof(image),&out));
    CHECK(!kui_vmu_native_exit_crt_zero_bss(image,restart+0x40u,&out));
    crt_fixture();CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP);
    word(image+restart+0x44u,load+zero_from());
    CHECK(!kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),&out));
    /* Family 6's routine is the bare check's: begin inside the image
     * refuses there, whatever follows. */
    crt_fixture();word(image+restart+0x44u,load+zero_from());CHECK(!today(image,sizeof(image),&out));
    fixture();memset(image+exec,0,0x9cu);CHECK(today(image,sizeof(image),&out) && out.family==KUI_VMU_NATIVE_EXIT_PAIR_ONLY);
    CHECK(!kui_vmu_native_exit_crt_zero_bss(image,sizeof(image),&out));
    puts("Exit rules: E2, rules h and i take a clear that begins inside the image over zeros only, in every alias; "
        "the bare check refuses it; one nonzero byte, begin at or before the load, past the end or in another area "
        "refuses; the helper is true only for such a record");
}
#endif
/* The data-word proof pass (docs/cdda-data-word-proof.md): the same check
 * with the literal island proof in every interior scan. An island at 0x5a0
 * whose 2-byte constant reads as a BRA into the pair's first window: today's
 * check and the second pass refuse it, the proof pass gives the program's
 * own record, and without the constant's load it refuses as well. */
static void island_into_pair(void) {
    halfword(image+0x5a0u,0x000bu);halfword(image+0x5a2u,9u);
    halfword(image+0x5a4u,(uint16_t)(0xa000u|((0x202u-0x5a8u)/2u&4095u)));
    short_load(0x560u,2u,0x5a4u,(uint16_t)(0xa000u|((0x202u-0x5a8u)/2u&4095u)));
}
static bool proof_pass(const unsigned char *data,size_t bytes,uint32_t rules,struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));
    bool result=kui_vmu_native_exit_discover_proof(data,bytes,load,NULL,0u,rules,out);
    if(!result) {struct kui_vmu_native_exit zero={0};CHECK(!memcmp(out,&zero,sizeof(*out)));}
    return result;
}
static void proof_tests(void) {
    struct kui_vmu_native_exit plain,proved;
    /* Today's program: the proof pass with no rule is today's answer, with
     * the rules it is no rule's (no rule took it). */
    fixture();CHECK(today(image,sizeof(image),&plain));
    CHECK(proof_pass(image,sizeof(image),0u,&proved) && !memcmp(&plain,&proved,sizeof(plain)));
    CHECK(!proof_pass(image,sizeof(image),all_rules,&proved));
    /* With the island: refused by today's check and every rule; the proof
     * pass with no rule gives the same ordinary record. */
    fixture();island_into_pair();
    CHECK(!today(image,sizeof(image),&proved));no_rule(image,sizeof(image));
    CHECK(proof_pass(image,sizeof(image),0u,&proved) && !memcmp(&plain,&proved,sizeof(plain)));
    CHECK(proved.family<KUI_VMU_NATIVE_EXIT_RULE_FIRST);
    CHECK(!proof_pass(image,sizeof(image),all_rules,&proved));
    /* The constant unread, or the island opened by BSR: refused. */
    fixture();island_into_pair();halfword(image+0x560u,9u);
    CHECK(!proof_pass(image,sizeof(image),0u,&proved));
    fixture();island_into_pair();halfword(image+0x5a0u,0xb000u|((0x700u-0x5a4u)/2u));
    CHECK(!proof_pass(image,sizeof(image),0u,&proved));
    /* A rule's program with the island: the second pass refuses it, the
     * proof pass gives the rule's own record under its bit alone. */
    struct kui_vmu_native_exit rule;
    pvr_pair_alone();CHECK(rules_pass(image,sizeof(image),load,NULL,0u,
        KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY),&rule));
    island_into_pair();no_rule(image,sizeof(image));
    CHECK(!proof_pass(image,sizeof(image),0u,&proved));
    for(uint32_t rules=1u;rules<=all_rules;++rules) if(!(rules&~all_rules)) {
        bool expected=(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY))!=0u;
        CHECK(proof_pass(image,sizeof(image),rules,&proved)==expected);
        if(expected) CHECK(!memcmp(&rule,&proved,sizeof(rule)));
    }
    /* Out overlapping the image refuses without a write, as the others. */
    fixture();island_into_pair();
    CHECK(!kui_vmu_native_exit_discover_proof(image,sizeof(image),load,NULL,0u,0u,
        (struct kui_vmu_native_exit *)(void *)(image+0x700u)));
}
/* Census data words (docs/cdda-groups-b-d-after-e1-study.md, "The spec"):
 * an island at 0x5a2 (RTS, NOP, the alignment halfword `fill`, then one
 * 4-byte word read whole by a MOV.L from 0x540) whose low halfword, at
 * 0x5a8, reads as a MOV.L of `value` from 0x5c0. The word is reached only
 * past the alignment halfword, so `fill` decides the island. */
static void word_island(uint16_t low,uint16_t fill) {
    halfword(image+0x5a2u,0x000bu);halfword(image+0x5a4u,9u);halfword(image+0x5a6u,fill);
    long_load(0x540u,1u,0x5a8u,low);
}
static void census_island(uint32_t value,uint16_t fill) {
    word_island((uint16_t)(0xd300u|((0x5c0u-0x5acu)/4u)),fill);word(image+0x5c0u,value);
}
static void census_tests(void) {
    struct kui_vmu_native_exit plain,proved;
    static const uint16_t fills[]={0u,0x0009u,0xffffu};
    static const uint32_t values[]={UINT32_C(0x8c008300),UINT32_C(0x8c0000e0),UINT32_C(0xac008300),UINT32_C(0x0c0000e0)};
    /* Today's programs of five census kinds: the ordinary loader (consumers
     * with a loader), the pair alone (consumers, pair only), the restart
     * routine beside the PVR loader (consumers with a routine), the early
     * pair (early_consumers) and the firmware check (firmware_exit_extra). */
    for(unsigned kind=0u;kind<5u;kind++) for(unsigned v=0u;v<4u;v++) for(unsigned f=0u;f<3u;f++) {
        if(kind==0u) fixture();
        else if(kind==1u) {fixture();memset(image+exec,0,0x9cu);}
        else if(kind==2u) crt_fixture();
        else if(kind==3u) early_fixture(0u);
        else {fixture();memset(image+exec,0,0x9cu);firmware_check();}
        CHECK(today(image,sizeof(image),&plain));
        census_island(values[v],fills[f]);
        /* Today's check and the second pass: an unknown consumer. */
        CHECK(!today(image,sizeof(image),&proved));no_rule(image,sizeof(image));
        /* The proof pass: the load is a data word, and the record is
         * today's; with the rules it is no rule's. */
        CHECK(proof_pass(image,sizeof(image),0u,&proved) && !memcmp(&plain,&proved,sizeof(plain)));
        CHECK(!proof_pass(image,sizeof(image),all_rules,&proved));
        /* The word unread, the island entered by a branch, or a pointer to
         * the word: a load again, refused. */
        halfword(image+0x540u,9u);CHECK(!proof_pass(image,sizeof(image),0u,&proved));
        census_island(values[v],fills[f]);halfword(image+0x100u,(uint16_t)(0xa000u|((0x5a8u-0x104u)/2u)));
        CHECK(!proof_pass(image,sizeof(image),0u,&proved));
        halfword(image+0x100u,0u);word(image+0x10u,load+0x5a8u);
        CHECK(!proof_pass(image,sizeof(image),0u,&proved));
        word(image+0x10u,0u);CHECK(proof_pass(image,sizeof(image),0u,&proved));
    }
    for(unsigned v=0u;v<4u;v++) {
        /* A census load outside an island stays refused. */
        fixture();long_load(0x80u,3u,0x100u,values[v]);CHECK(!proof_pass(image,sizeof(image),0u,&plain));
        /* The opener's delay slot a branch: no island. */
        fixture();census_island(values[v],0u);halfword(image+0x5a4u,0xa000u);
        CHECK(!proof_pass(image,sizeof(image),0u,&plain));
        /* A 0xffff halfword that is not the alignment halfword: at a word
         * boundary, where none belongs, it ends the island there. */
        fixture();census_island(values[v],0u);
        halfword(image+0x5a2u,9u);halfword(image+0x5a0u,0x000bu);halfword(image+0x5a4u,0xffffu);
        CHECK(!proof_pass(image,sizeof(image),0u,&plain));
    }
    /* Any other alignment value refuses. */
    for(unsigned bit=0u;bit<16u;bit++) {
        fixture();census_island(values[0],(uint16_t)(1u<<bit));CHECK(!proof_pass(image,sizeof(image),0u,&plain));
        fixture();census_island(values[0],(uint16_t)(0xffffu^(1u<<bit)));
        CHECK(!proof_pass(image,sizeof(image),0u,&plain));
    }
    /* The hook windows' island proof does not take 0xffff: the same island
     * whose word reads as a BRA into the pair's first window passes with 0
     * or 0009 as its alignment halfword and refuses with 0xffff. */
    for(unsigned f=0u;f<3u;f++) {
        fixture();CHECK(today(image,sizeof(image),&plain));
        word_island((uint16_t)(0xa000u|((0x202u-0x5acu)/2u&4095u)),fills[f]);
        CHECK(!today(image,sizeof(image),&proved));
        CHECK(proof_pass(image,sizeof(image),0u,&proved)==(fills[f]!=0xffffu));
        if(fills[f]!=0xffffu) CHECK(!memcmp(&plain,&proved,sizeof(plain)));
    }
    /* A rule's program: rule e's loader with a census data word gives rule
     * e's record in the proof pass under its bit alone; the second pass
     * refuses it. */
    struct kui_vmu_native_exit rule;
    filled_loader();CHECK(rules_pass(image,sizeof(image),load,NULL,0u,
        KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_FAMILY_FILL),&rule));
    census_island(values[0],0xffffu);no_rule(image,sizeof(image));
    for(uint32_t rules=0u;rules<=all_rules;++rules) if(!(rules&~all_rules)) {
        bool expected=(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_FAMILY_FILL))!=0u;
        CHECK(proof_pass(image,sizeof(image),rules,&proved)==expected);
        if(expected) CHECK(!memcmp(&rule,&proved,sizeof(rule)));
    }
}
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
/* Rule 21, family 21 (docs/cdda-early-sdk-pd107-spec.md 3.5): syBt 1.01's
 * exit pair alone, at 0x200 (0 mod 4), its pool at pair+0x30: the vector
 * word 8C0000E0 at 0x230 for both vector loads, the cleanup's address at
 * 0x234; the cleanup routine at 0x300. */
static unsigned char pd107_image[2048];
static const unsigned pd107_pair=0x200u;
static void pd107_fixture(void) {
    static const uint16_t code[21]={
        0x4f22,0xd20b,0x6322,0xe401,0x430b,0x0009,0x4f26,0x000b,0x0009,
        0x4f22,0xd307,0x430b,0x0009,0xd305,0x6032,0xe402,0x400b,0x0009,0x4f26,0x000b,0x0009};
    memset(pd107_image,0,sizeof(pd107_image));
    for(unsigned i=0;i<21u;i++)halfword(pd107_image+pd107_pair+2u*i,code[i]);
    word(pd107_image+pd107_pair+0x30u,UINT32_C(0x8c0000e0));word(pd107_image+pd107_pair+0x34u,load+0x300u);
    halfword(pd107_image+0x300u,0x000bu);halfword(pd107_image+0x302u,0x0009u);
}
static void rule_pd107_tests(void) {
    struct kui_vmu_native_exit out;
    const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD107_PAIR);
    CHECK(bit==0x200u && (all_rules&0x3fffu)==0x3ffu);
    pd107_fixture();is_rule(pd107_image,sizeof(pd107_image),KUI_VMU_NATIVE_EXIT_PD107_PAIR,&out);
    CHECK(out.count==2u && out.entries[0]==load+pd107_pair && out.entries[1]==load+pd107_pair+18u &&
        !out.entries[2] && !out.entries[3] && !out.exec_thunk);
    CHECK(out.bios_vector_literal==load+pd107_pair+0x30u && out.cleanup==load+0x300u);
    for(unsigned i=0u;i<2u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    /* Every load alias gives the record at that alias; the caller's window
     * is scanned with the pair's. */
    for(unsigned a=0u;a<3u;a++) {
        uint32_t base=(load&UINT32_C(0x1fffffff))|aliases[a];
        CHECK(rules_pass(pd107_image,sizeof(pd107_image),base,NULL,0u,bit,&out));
        CHECK(out.entries[0]==base+pd107_pair && out.entries[1]==base+pd107_pair+18u);
    }
    {
        const struct kui_vmu_native_patch_window extra[]={{load+0x6a0u,12u}};
        CHECK(rules_pass(pd107_image,sizeof(pd107_image),load,extra,1u,bit,&out));
        word(pd107_image+0x10u,load+0x6a2u);
        CHECK(!rules_pass(pd107_image,sizeof(pd107_image),load,extra,1u,bit,&out));
        pd107_fixture();word(pd107_image+0x10u,load+pd107_pair+20u);no_rule(pd107_image,sizeof(pd107_image));
    }
    /* Each named condition broken alone refuses. The vector word. */
    pd107_fixture();word(pd107_image+pd107_pair+0x30u,UINT32_C(0x8c0000e4));no_rule(pd107_image,sizeof(pd107_image));
    /* The two vector loads naming two words, each 8C0000E0. */
    pd107_fixture();word(pd107_image+pd107_pair+0x38u,UINT32_C(0x8c0000e0));
    halfword(pd107_image+pd107_pair+26u,0xd307u);no_rule(pd107_image,sizeof(pd107_image));
    /* R4 = 1 and R4 = 2. */
    pd107_fixture();halfword(pd107_image+pd107_pair+6u,0xe403u);no_rule(pd107_image,sizeof(pd107_image));
    pd107_fixture();halfword(pd107_image+pd107_pair+30u,0xe403u);no_rule(pd107_image,sizeof(pd107_image));
    /* The pair at 2 mod 4. */
    pd107_fixture();memmove(pd107_image+pd107_pair+2u,pd107_image+pd107_pair,0x40u);
    halfword(pd107_image+pd107_pair,0u);no_rule(pd107_image,sizeof(pd107_image));
    /* The cleanup odd, or outside the image. */
    pd107_fixture();word(pd107_image+pd107_pair+0x34u,load+0x301u);no_rule(pd107_image,sizeof(pd107_image));
    pd107_fixture();word(pd107_image+pd107_pair+0x34u,load+0x10000u);no_rule(pd107_image,sizeof(pd107_image));
    /* A third load of the vector, or a load of the boot entry 8C008300. */
    pd107_fixture();halfword(pd107_image+0x100u,0xd14bu);no_rule(pd107_image,sizeof(pd107_image));
    pd107_fixture();word(pd107_image+0x140u,UINT32_C(0x8c008300));
    halfword(pd107_image+0x100u,0xd10fu);no_rule(pd107_image,sizeof(pd107_image));
    /* A second pair. */
    pd107_fixture();memcpy(pd107_image+0x400u,pd107_image+pd107_pair,0x38u);
    no_rule(pd107_image,sizeof(pd107_image));
    /* A branch into the first window. */
    pd107_fixture();halfword(pd107_image+0x100u,0xa080u);no_rule(pd107_image,sizeof(pd107_image));
    /* Today's check, and every other rule, never take it. */
    pd107_fixture();CHECK(!today(pd107_image,sizeof(pd107_image),&out));
    CHECK(!rules_pass(pd107_image,sizeof(pd107_image),load,NULL,0u,all_rules&~bit,&out));
}
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* Rule 26 (docs/cdda-cleopatra-study.md 1.4), the pd 2.02 pair, assembled
 * from its own words: the two routines, 58 bytes apart, and their 14 pool
 * words at + 0x4e; the cleanup routine at 0x300, the global's cell in RAM. */
static unsigned char pd202_image[2048];
static const unsigned pd202_pair=0x200u;
static void pd202_fixture(void) {
    static const uint16_t code[40]={
        0xd313,0x6332,0xd114,0x9222,0xd312,0x2322,0x6010,0x600c,0x8801,0x8b0e,0xd211,0x6020,0x600c,0x8801,0x8b02,
        0xd310,0x432b,0x0009,0xd010,0xd30f,0x2032,0xd310,0x6132,0x412b,0xe403,0xd20e,0x6022,0x402b,0xe401,
        0x4f22,0xd20c,0xd304,0x420b,0x6332,0xd309,0xe402,0x6032,0x402b,0x4f26,0x00ff};
    static const uint32_t pool[9]={UINT32_C(0x8c0c1234),UINT32_C(0xa05f811c),UINT32_C(0x8c0080fc),UINT32_C(0x8c0080fe),
        UINT32_C(0x8c008300),UINT32_C(0x8c008000),UINT32_C(0x8c000064),UINT32_C(0x8c0000e0),UINT32_C(0x8c010300)};
    memset(pd202_image,0,sizeof(pd202_image));
    for(unsigned i=0;i<40u;i++)halfword(pd202_image+pd202_pair+2u*i,code[i]);
    for(unsigned i=0;i<9u;i++)word(pd202_image+pd202_pair+0x50u+4u*i,pool[i]);
    halfword(pd202_image+0x300u,0x000bu);halfword(pd202_image+0x302u,0x0009u);
}
static void rule_pd202_tests(void) {
    struct kui_vmu_native_exit out;
    const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD202_PAIR);
    CHECK(bit==0x4000u && load==UINT32_C(0x8c010000));
    pd202_fixture();is_rule(pd202_image,sizeof(pd202_image),KUI_VMU_NATIVE_EXIT_PD202_PAIR,&out);
    CHECK(out.count==2u && out.entries[0]==load+pd202_pair && out.entries[1]==load+pd202_pair+58u &&
        !out.entries[2] && !out.entries[3] && !out.exec_thunk);
    CHECK(out.bios_vector_literal==load+pd202_pair+0x6cu && out.cleanup==load+0x300u);
    for(unsigned i=0u;i<2u;i++) CHECK(kui_vmu_native_exit_window(&out,i)==12u);
    for(unsigned a=0u;a<3u;a++) {
        uint32_t base=(load&UINT32_C(0x1fffffff))|aliases[a];
        CHECK(rules_pass(pd202_image,sizeof(pd202_image),base,NULL,0u,bit,&out));
        CHECK(out.entries[0]==base+pd202_pair && out.entries[1]==base+pd202_pair+58u);
    }
    /* Every bit of the two routines, and of each pool word but the global's
     * cell, changed alone refuses; the cell may be any aligned RAM word. */
    for(unsigned i=0;i<0x74u*8u;i++) {
        const unsigned at=i/8u;
        if(at>=0x50u && at<0x54u) continue;
        if(at>=0x70u) continue;                    /* the cleanup, below */
        pd202_fixture();pd202_image[pd202_pair+at]^=(unsigned char)(1u<<(i%8u));
        CHECK(!rules_pass(pd202_image,sizeof(pd202_image),load,NULL,0u,bit,&out));
    }
    pd202_fixture();word(pd202_image+pd202_pair+0x50u,UINT32_C(0x8c0d0000));
    CHECK(rules_pass(pd202_image,sizeof(pd202_image),load,NULL,0u,bit,&out));
    pd202_fixture();word(pd202_image+pd202_pair+0x50u,UINT32_C(0x8c0d0002));no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();word(pd202_image+pd202_pair+0x50u,UINT32_C(0xa05f8000));no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();word(pd202_image+pd202_pair+0x70u,load+0x301u);no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();word(pd202_image+pd202_pair+0x70u,load+0x10000u);no_rule(pd202_image,sizeof(pd202_image));
    /* The pair at 2 mod 4, twice, or cut off by the image's end. */
    pd202_fixture();memmove(pd202_image+pd202_pair+2u,pd202_image+pd202_pair,0x74u);
    halfword(pd202_image+pd202_pair,0u);no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();memcpy(pd202_image+0x400u,pd202_image+pd202_pair,0x74u);no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();memcpy(pd202_image+0x100u,pd202_image+0x300u,4u);word(pd202_image+pd202_pair+0x70u,load+0x100u);
    CHECK(rules_pass(pd202_image,pd202_pair+0x74u,load,NULL,0u,bit,&out));
    CHECK(!rules_pass(pd202_image,pd202_pair+0x70u,load,NULL,0u,bit,&out));
    /* A fourth load of the vector, a second one of the boot entry. */
    pd202_fixture();word(pd202_image+0x140u,UINT32_C(0x8c0000e0));halfword(pd202_image+0x100u,0xd10fu);
    no_rule(pd202_image,sizeof(pd202_image));
    pd202_fixture();word(pd202_image+0x140u,UINT32_C(0x8c008300));halfword(pd202_image+0x100u,0xd10fu);
    no_rule(pd202_image,sizeof(pd202_image));
    /* A firmware check's first four words, a loader's prologue or a restart
     * routine's, each beside the pair. */
    for(unsigned at=0x100u;at<0x104u;at+=2u) {
        static const uint16_t check[4]={0xd30a,0x6430,0x654e,0x6053};
        pd202_fixture();for(unsigned i=0;i<4u;i++)halfword(pd202_image+at+2u*i,check[i]);
        no_rule(pd202_image,sizeof(pd202_image));
    }
    {
        static const uint16_t loader[12]={0x2fe6,0x4f22,0x7ff4,0x1f42,0xd300,0xd400,0x430b,0x1f51,0xd300,0xe500,0x430b,0x0009},
            restart[5]={0x006a,0xc906,0x406a,0xc700,0x6f02};
        pd202_fixture();for(unsigned i=0;i<12u;i++)halfword(pd202_image+0x400u+2u*i,loader[i]);
        no_rule(pd202_image,sizeof(pd202_image));
        pd202_fixture();for(unsigned i=0;i<5u;i++)halfword(pd202_image+0x400u+2u*i,restart[i]);
        no_rule(pd202_image,sizeof(pd202_image));
    }
    /* The caller's window is scanned with the pair's; a data word that reads
     * as a branch into a window refuses here and may pass the proof pass. */
    {
        const struct kui_vmu_native_patch_window extra[]={{load+0x6a0u,12u}};
        pd202_fixture();CHECK(rules_pass(pd202_image,sizeof(pd202_image),load,extra,1u,bit,&out));
        word(pd202_image+0x10u,load+0x6a2u);
        CHECK(!rules_pass(pd202_image,sizeof(pd202_image),load,extra,1u,bit,&out));
        pd202_fixture();word(pd202_image+0x10u,load+pd202_pair+60u);no_rule(pd202_image,sizeof(pd202_image));
        CHECK(!proof_pass(pd202_image,sizeof(pd202_image),bit,&out));
        pd202_fixture();CHECK(proof_pass(pd202_image,sizeof(pd202_image),bit,&out) && out.family==KUI_VMU_NATIVE_EXIT_PD202_PAIR);
        CHECK(!proof_pass(pd202_image,sizeof(pd202_image),0u,&out));
    }
}
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
/* Round B2 (docs/cdda-b2-build.md): South Park Rally (US)'s start-up routine
 * and its early exit pair at their own places, in an authored image of the
 * program's size. Every other byte is zero. */
enum {RALLY_PAIR=0x3530u};
static const struct {uint32_t bytes,routine;uint8_t sha[32];} rally_programs[]={
    {1182628u,0xa5260u,{
        0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
        0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77}},
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* Europe (docs/cdda-south-park-lock.md). */
    {1184772u,0xa59e0u,{
        0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
        0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e}},
#endif
};
enum {RALLY_PROGRAMS=sizeof(rally_programs)/sizeof(rally_programs[0])};
static unsigned rally_at;
#define RALLY_BYTES ((size_t)rally_programs[rally_at].bytes)
#define RALLY_ROUTINE ((size_t)rally_programs[rally_at].routine)
#define rally_sha (rally_programs[rally_at].sha)
static uint8_t rally[1184772u+4u];
static void rally_fixture(void) {
    static const uint16_t routine[12]={0xd105,0x4f22,0x7ffc,0x3f16,0x8b02,0xd104,0x410b,0x0009,0x7f04,0x4f26,0x000b,0x0009};
    memset(rally,0,sizeof(rally));early_fixture(0u);
    memcpy(rally+RALLY_PAIR,image+early,0x24u);word(rally+RALLY_PAIR+0x20u,load+0x760u);
    for(unsigned i=0;i<12u;i++) halfword(rally+RALLY_ROUTINE+2u*i,routine[i]);
    word(rally+RALLY_ROUTINE+0x18u,UINT32_C(0x8c010000));word(rally+RALLY_ROUTINE+0x1cu,UINT32_C(0x8c008300));
}
static bool rally_pass(size_t bytes,uint32_t address,const uint8_t *sha,const struct kui_vmu_native_patch_window *extra,
    size_t count,struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));return kui_vmu_native_exit_discover_rally(rally,bytes,address,extra,count,sha,out);
}
static void rally_program(unsigned *total) {
    struct kui_vmu_native_exit out,none;unsigned refused=0u;
    const struct kui_vmu_native_patch_window submit[]={{load+0x688u,12u}};
    rally_fixture();
    /* Today's check refuses the program and so does every rule; the row gives
     * the ordinary early pair, both its entries. */
    CHECK(!today(rally,RALLY_BYTES,&out) && !rules_pass(rally,RALLY_BYTES,load,NULL,0u,all_rules,&out));
    CHECK(rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
    CHECK(out.family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR && out.count==2u && kui_vmu_native_exit_shape_valid(&out) &&
        out.entries[0]==load+RALLY_PAIR && out.entries[1]==load+RALLY_PAIR+8u && !out.entries[2] && !out.exec_thunk &&
        out.bios_vector_literal==load+RALLY_PAIR+0x1cu && out.cleanup==load+0x760u && out.image_bytes==RALLY_BYTES);
    if(RALLY_PROGRAMS>1u) { /* the other program's size or digest */
        const unsigned other=1u-rally_at;
        CHECK(!rally_pass(rally_programs[other].bytes,load,rally_sha,submit,1u,&out) &&
            !rally_pass(RALLY_BYTES,load,rally_programs[other].sha,submit,1u,&out) &&
            !rally_pass(rally_programs[other].bytes,load,rally_programs[other].sha,submit,1u,&out));
        CHECK(rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
    }
    /* Without the routine's call today's check gives the same record. */
    halfword(rally+RALLY_ROUTINE+10u,0x0009u);CHECK(today(rally,RALLY_BYTES,&none) && !memcmp(&none,&out,sizeof(out)));
    rally_fixture();
    /* Its own program alone: the size, the load address, each digest byte. */
    CHECK(!rally_pass(RALLY_BYTES-4u,load,rally_sha,submit,1u,&out) && !rally_pass(RALLY_BYTES+4u,load,rally_sha,submit,1u,&out) &&
        !rally_pass(RALLY_BYTES,load+4u,rally_sha,submit,1u,&out) && !rally_pass(RALLY_BYTES,load&0x1fffffffu,rally_sha,submit,1u,&out) &&
        !rally_pass(RALLY_BYTES,load,NULL,submit,1u,&out));
    for(unsigned i=0;i<32u;i++) {
        uint8_t other[32];memcpy(other,rally_sha,32u);other[i]^=1u;
        CHECK(!rally_pass(RALLY_BYTES,load,other,submit,1u,&out));++refused;
    }
    /* Each bit of the routine and of its two literals. */
    for(unsigned at=0;at<0x20u;at++) for(unsigned bit=0;bit<8u;bit++) {
        rally[RALLY_ROUTINE+at]^=(uint8_t)(1u<<bit);CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
        rally[RALLY_ROUTINE+at]^=(uint8_t)(1u<<bit);++refused;
    }
    /* That one load alone: another load of the boot entry or of the exits'
     * vector, in any alias, refuses as today. */
    for(unsigned a=0;a<3u;a++) for(unsigned target=0;target<2u;target++) {
        rally_fixture();word(rally+0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        halfword(rally+0x80u,0xd31fu);CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));++refused;
    }
    /* Each halfword of the exit pair, a pointer into either exit's window or
     * the caller's, and a second pair. */
    for(unsigned at=0;at<0x1cu;at+=2u) {
        rally_fixture();rally[RALLY_PAIR+at]^=1u;CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));++refused;
    }
    for(unsigned offset=2u;offset<20u;offset+=2u) if(offset!=8u) {
        rally_fixture();word(rally+0x40u,load+RALLY_PAIR+offset);
        CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));++refused;
    }
    rally_fixture();word(rally+0x40u,load+0x68au);
    CHECK(rally_pass(RALLY_BYTES,load,rally_sha,NULL,0u,&out) && !rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
    rally_fixture();memcpy(rally+0x600u,rally+RALLY_PAIR,0x24u);CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
    /* A loader or a firmware check beside the pair keeps its own rules. */
    {
        static const uint16_t check[4]={0xd30a,0x6430,0x654e,0x6053};
        rally_fixture();for(unsigned i=0;i<4u;i++) halfword(rally+0x400u+2u*i,check[i]);
        CHECK(!rally_pass(RALLY_BYTES,load,rally_sha,submit,1u,&out));
    }
    *total+=refused+3u;
}
static void rally_tests(void) {
    struct kui_vmu_native_exit out;unsigned refused=0u;
    const struct kui_vmu_native_patch_window submit[]={{load+0x688u,12u}};
    for(rally_at=0u;rally_at<RALLY_PROGRAMS;rally_at++) rally_program(&refused);
    rally_at=0u;
    /* Virtual-On (US)'s check asks for its own program, load address and rule
     * bit; the pools themselves are test_vmu_native_patch_islands.c's. */
    {
        static uint8_t other[1633612u+4u];
        static const uint8_t us[32]={
            0x9c,0xff,0xbc,0x89,0xb8,0xfb,0x1f,0xe2,0x31,0xec,0xaa,0x51,0xd5,0x4f,0x81,0x6f,
            0xc9,0x3d,0x93,0x74,0xab,0xc0,0x39,0x57,0xa2,0x29,0x86,0xc5,0xbc,0x8a,0xa6,0x8f};
        const size_t n=1633612u;uint8_t sha[32];const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT);
        pair_compact();memcpy(other,image,sizeof(image));
        CHECK(kui_vmu_native_exit_discover_half(other,n,load,submit,1u,bit,us,&out) && out.family==KUI_VMU_NATIVE_EXIT_PAIR_COMPACT);
        CHECK(kui_vmu_native_exit_discover_half(other,n,load,submit,1u,all_rules,us,&out));
        CHECK(!kui_vmu_native_exit_discover_half(other,n,load,submit,1u,all_rules&~bit,us,&out) &&
            !kui_vmu_native_exit_discover_half(other,n+4u,load,submit,1u,bit,us,&out) &&
            !kui_vmu_native_exit_discover_half(other,n-4u,load,submit,1u,bit,us,&out) &&
            !kui_vmu_native_exit_discover_half(other,n,load+4u,submit,1u,bit,us,&out) &&
            !kui_vmu_native_exit_discover_half(other,n,load,submit,1u,bit,NULL,&out));
        for(unsigned i=0;i<32u;i++) {
            memcpy(sha,us,32u);sha[i]^=1u;CHECK(!kui_vmu_native_exit_discover_half(other,n,load,submit,1u,bit,sha,&out));
        }
        /* A pointer into an exit's window refuses here as in every pass. */
        word(other+0x40u,load+pair);
        CHECK(kui_vmu_native_exit_discover_half(other,n,load,submit,1u,bit,us,&out));
        word(other+0x40u,load+pair+4u);CHECK(!kui_vmu_native_exit_discover_half(other,n,load,submit,1u,bit,us,&out));
    }
    printf("Exit rules: South Park Rally's start-up load of the boot entry, for its %u program(s) alone; the ordinary early "
        "pair's record; %u changes, each alone, refused\n",(unsigned)RALLY_PROGRAMS,refused);
}
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* Mortal Kombat Gold (US) (docs/cdda-mk-gold-study.md): each version's
 * start-up test and flag at their own places, and an early exit pair, in an
 * authored image of the version's size. Every other byte is zero. */
static const struct {uint32_t bytes,routine,pool,flag;uint8_t sha[32];} mk_programs[]={
    {6326337u,0x4e440u,0xd4u,0x20f03cu,{
        0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
        0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a}},
    {6290273u,0x4d8a0u,0x94u,0x20cbd4u,{
        0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
        0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c}},
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    {6327873u,0x4e440u,0xd4u,0x20f61cu,{
        0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
        0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e}},
#endif
};
enum {MK_PROGRAMS=sizeof(mk_programs)/sizeof(mk_programs[0])};
static uint8_t gold[6327873u+8u];
static unsigned gold_at;
static void gold_fixture(void) {
    const uint16_t pool=(uint16_t)mk_programs[gold_at].pool;
    /* The 22 halfwords both versions have, but for the two loads' distance. */
    const uint16_t routine[22]={0x2f86,0xd133,0x2f96,0x2fa6,0x2fb6,0x2fc6,0x2fd6,0x2fe6,0x4f22,0x410b,0x6ef3,
        (uint16_t)(0xd300u|(pool-0x18u)/4u),0x6132,0x2118,0x8f03,0xe101,(uint16_t)(0xd200u|(pool+4u-0x24u)/4u),
        0x420b,0x2312,0xd12d,0x410b,0x0009};
    memset(gold,0,sizeof(gold));early_fixture(0u);
    memcpy(gold+RALLY_PAIR,image+early,0x24u);word(gold+RALLY_PAIR+0x20u,load+0x760u);
    uint8_t *r=gold+mk_programs[gold_at].routine;
    for(unsigned i=0;i<22u;i++) halfword(r+2u*i,routine[i]);
    word(r+pool,load+mk_programs[gold_at].flag);word(r+pool+4u,UINT32_C(0x8c008300));
    word(gold+mk_programs[gold_at].flag,1u);
}
static bool gold_pass(size_t bytes,uint32_t address,const uint8_t *sha,const struct kui_vmu_native_patch_window *extra,
    size_t count,struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));return kui_vmu_native_exit_discover_mk_gold(gold,bytes,address,extra,count,sha,out);
}
static void mk_gold_tests(void) {
    struct kui_vmu_native_exit out,none;unsigned refused=0u;
    const struct kui_vmu_native_patch_window submit[]={{load+0x688u,12u}};
    for(gold_at=0;gold_at<MK_PROGRAMS;gold_at++) {
        const unsigned next=(gold_at+1u)%MK_PROGRAMS;
        const uint32_t n=mk_programs[gold_at].bytes,at=mk_programs[gold_at].routine,pool=at+mk_programs[gold_at].pool,
            flag=mk_programs[gold_at].flag;
        const uint8_t *sha=mk_programs[gold_at].sha;
#define GOLD() gold_pass(n,load,sha,submit,1u,&out)
        gold_fixture();
        /* Today's check refuses the program and so does every rule; the row
         * gives the ordinary early pair, both its entries. */
        CHECK(!today(gold,n,&out) && !rules_pass(gold,n,load,NULL,0u,all_rules,&out) && GOLD());
        CHECK(out.family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR && out.count==2u && kui_vmu_native_exit_shape_valid(&out) &&
            out.entries[0]==load+RALLY_PAIR && out.entries[1]==load+RALLY_PAIR+8u && !out.entries[2] && !out.exec_thunk &&
            out.cleanup==load+0x760u && out.image_bytes==n);
        /* Without the load today's check gives the same record. */
        halfword(gold+at+0x20u,0x0009u);CHECK(today(gold,n,&none) && !memcmp(&none,&out,sizeof(out)));
        gold_fixture();
        CHECK(!gold_pass(n-1u,load,sha,submit,1u,&out) && !gold_pass(n+1u,load,sha,submit,1u,&out) &&
            !gold_pass(n,load+4u,sha,submit,1u,&out) && !gold_pass(n,load&0x1fffffffu,sha,submit,1u,&out) &&
            !gold_pass(n,load,NULL,submit,1u,&out) && !gold_pass(n,load,mk_programs[next].sha,submit,1u,&out) &&
            !gold_pass(mk_programs[next].bytes,load,sha,submit,1u,&out));
        for(unsigned i=0;i<32u;i++) {
            uint8_t other[32];memcpy(other,sha,32u);other[i]^=1u;
            CHECK(!gold_pass(n,load,other,submit,1u,&out));++refused;
        }
        /* Each bit from the call before the test to its end, of its two
         * literals and of the flag's word. */
        const uint32_t spans[4][2]={{at+0x10u,0x16u},{at+0x28u,4u},{pool,8u},{flag,4u}};
        for(unsigned k=0;k<4u;k++) for(uint32_t b=0;b<spans[k][1]*8u;b++) {
            gold[spans[k][0]+b/8u]^=(uint8_t)(1u<<(b&7u));CHECK(!GOLD());
            gold[spans[k][0]+b/8u]^=(uint8_t)(1u<<(b&7u));++refused;
        }
        /* That one load alone. */
        for(unsigned a=0;a<3u;a++) for(unsigned target=0;target<2u;target++) {
            gold_fixture();word(gold+0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
            halfword(gold+0x80u,0xd31fu);CHECK(!GOLD());++refused;
        }
        for(unsigned b=0;b<0x1cu;b+=2u) {gold_fixture();gold[RALLY_PAIR+b]^=1u;CHECK(!GOLD());++refused;}
        for(unsigned offset=2u;offset<20u;offset+=2u) if(offset!=8u) {
            gold_fixture();word(gold+0x40u,load+RALLY_PAIR+offset);CHECK(!GOLD());++refused;
        }
        gold_fixture();word(gold+0x40u,load+0x68au);CHECK(!GOLD() && gold_pass(n,load,sha,NULL,0u,&out));
        gold_fixture();memcpy(gold+0x600u,gold+RALLY_PAIR,0x24u);CHECK(!GOLD());
#undef GOLD
    }
    printf("Exit rules: Mortal Kombat Gold's start-up test of its own flag, for its %u programs alone; the ordinary "
        "early pair's record; %u changes, each alone, refused\n",(unsigned)MK_PROGRAMS,refused);
}
#endif
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
/* Sydney 2000 (docs/stragglers-for-3.0-study.md, 3): the early exit pair and
 * a whole second start-up routine behind a function's return, in an authored
 * image. Every other byte is zero. */
enum {SPARE_BYTES=0x2000u,SPARE=0x1400u,SPARE_PAIR=0x600u};
static uint8_t spare[SPARE_BYTES+4u];
static void spare_routine(uint8_t *at) {
    static const uint16_t routine[26]={0x006a,0xc906,0x406a,0xc70d,0x6f02,0xd50f,0xd40d,0xe000,0x6303,0xa002,0x3548,
        0x0434,0x7001,0x3507,0x89fb,0xd007,0x400b,0x0009,0xd003,0x400b,0x0009,0xd003,0x400b,0x0009,0xaffe,0x0009};
    for(unsigned i=0;i<26u;i++) halfword(at+2u*i,routine[i]);
    word(at+0x34u,UINT32_C(0x8c008300));word(at+0x38u,load+0x720u);word(at+0x3cu,load+0x700u);
    word(at+0x40u,UINT32_C(0x8cffffe0));word(at+0x44u,load+SPARE_BYTES);word(at+0x48u,UINT32_C(0x8d000000));
}
static void spare_fixture(void) {
    memset(spare,0,sizeof(spare));early_fixture(0u);
    memcpy(spare+SPARE_PAIR,image+early,0x24u);word(spare+SPARE_PAIR+0x20u,load+0x760u);
    halfword(spare+SPARE-4u,0x000bu);halfword(spare+SPARE-2u,0x0018u);spare_routine(spare+SPARE);
}
static const struct kui_vmu_native_patch_window spare_submit[]={{UINT32_C(0x8c010688),12u}};
static bool spare_pass(struct kui_vmu_native_exit *out) {
    memset(out,0xa5,sizeof(*out));return kui_vmu_native_exit_discover_leftover(spare,SPARE_BYTES,load,spare_submit,1u,out);
}
static void leftover_tests(void) {
    struct kui_vmu_native_exit out,none;unsigned refused=0u;
#define REFUSED() do {CHECK(!spare_pass(&out));++refused;} while(0)
    /* Today's check and every rule refuse the program; this one gives the
     * ordinary early pair, as today's does without the routine's load. */
    spare_fixture();
    CHECK(!today(spare,SPARE_BYTES,&out) && !rules_pass(spare,SPARE_BYTES,load,NULL,0u,all_rules,&out) && spare_pass(&out));
    CHECK(out.family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR && out.count==2u && kui_vmu_native_exit_shape_valid(&out) &&
        out.entries[0]==load+SPARE_PAIR && out.entries[1]==load+SPARE_PAIR+8u && !out.entries[2] && !out.exec_thunk &&
        out.cleanup==load+0x760u && out.image_bytes==SPARE_BYTES);
    halfword(spare+SPARE+36u,0x0009u);CHECK(today(spare,SPARE_BYTES,&none) && !memcmp(&none,&out,sizeof(out)));
    /* No such routine, two of them, a part of one: not this rule's. */
    REFUSED();
    spare_fixture();memset(spare+SPARE,0,0x4cu);CHECK(today(spare,SPARE_BYTES,&none));REFUSED();
    spare_fixture();spare_routine(spare+0x1800u);REFUSED();
    spare_fixture();memcpy(spare+0x1800u,spare+SPARE,10u);REFUSED();
    /* Each instruction of the routine, and its load of the boot entry. */
    for(unsigned at=0;at<0x34u;at+=2u) if(at!=6u && at!=10u && at!=12u && at!=30u && at!=42u) {
        spare_fixture();spare[SPARE+at]^=1u;REFUSED();
    }
    spare_fixture();word(spare+SPARE+0x34u,UINT32_C(0x8c008304));REFUSED();
    /* A way in: a branch of each kind to each of its halfwords, a pointer in
     * each alias, an address computation; its halt loop alone may be named. */
    static const uint16_t branches[6]={0xa000u,0xb000u,0x8900u,0x8b00u,0x8d00u,0x8f00u};
    for(unsigned target=0;target<0x4cu;target+=2u) {
        for(unsigned b=0;b<6u;b++) {
            const unsigned at=SPARE-0x40u,d=(SPARE+target-at-4u)/2u;
            spare_fixture();halfword(spare+at,(uint16_t)(branches[b]|d));
            if(target==48u) CHECK(spare_pass(&out)); else REFUSED();
        }
        spare_fixture();halfword(spare+SPARE+0x60u,(uint16_t)(0xa000u|(((target-0x64u)/2u)&0xfffu)));
        if(target==48u) CHECK(spare_pass(&out)); else REFUSED();
        for(unsigned a=0;a<3u;a++) {
            spare_fixture();word(spare+0x40u,aliases[a]|((load+SPARE+target)&UINT32_C(0x1fffffff)));
            if(target==48u) CHECK(spare_pass(&out)); else REFUSED();
        }
        if(target&3u) continue;
        spare_fixture();halfword(spare+SPARE-0x20u,(uint16_t)(0xc700u|((target+0x1cu)/4u)));
        if(target==48u) CHECK(spare_pass(&out)); else REFUSED();
    }
    /* The same halfword in a constant that a load before it reads is no way
     * in: Sydney 2000's BED0 of BED00000. Without the load it is. */
    spare_fixture();word(spare+SPARE-0x40u,UINT32_C(0xa0220000));REFUSED();
    halfword(spare+SPARE-0x80u,0xd10fu);CHECK(spare_pass(&out));
    halfword(spare+SPARE-0x80u,0xd110u);REFUSED();
    /* What stands before it must not run on into it. */
    static const uint16_t ends[8]={0x000bu,0x002bu,0xa100u,0x432bu,0x0323u,0x0009u,0x400bu,0x0000u};
    for(unsigned i=0;i<8u;i++) {
        spare_fixture();halfword(spare+SPARE-4u,ends[i]);
        if(i<5u) CHECK(spare_pass(&out)); else REFUSED();
    }
    spare_fixture();word(spare+SPARE-4u,UINT32_C(0x8c010010));REFUSED();
    halfword(spare+SPARE-0x10u,0xd002u);CHECK(spare_pass(&out));
    /* That one load alone, the pair's own shape, and the hooks' places. */
    for(unsigned a=0;a<3u;a++) for(unsigned target=0;target<2u;target++) {
        spare_fixture();word(spare+0x100u,aliases[a]|(target?UINT32_C(0x0c008300):UINT32_C(0x0c0000e0)));
        halfword(spare+0x80u,0xd31fu);REFUSED();
    }
    for(unsigned at=0;at<0x1cu;at+=2u) {spare_fixture();spare[SPARE_PAIR+at]^=1u;REFUSED();}
    spare_fixture();word(spare+0x40u,load+SPARE_PAIR+2u);REFUSED();
    spare_fixture();word(spare+0x40u,load+0x68au);REFUSED();
    /* Another load address. */
    spare_fixture();
    CHECK(!kui_vmu_native_exit_discover_leftover(spare,SPARE_BYTES,load&0x1fffffffu,spare_submit,1u,&out) &&
        !kui_vmu_native_exit_discover_leftover(spare,SPARE_BYTES,load+4u,spare_submit,1u,&out) &&
        !kui_vmu_native_exit_discover_leftover(NULL,SPARE_BYTES,load,spare_submit,1u,&out));
#undef REFUSED
    printf("Exit rules: a second start-up routine that nothing leads to; the ordinary early pair's record; %u changes, "
        "each alone, refused\n",refused);
}
#endif
int main(void) {
    checks=0u;
    proof_tests();
    census_tests();
    rule_a_tests();
    rule_b_tests();
    rule_c_tests();
    rule_d_tests();
    rule_e_tests();
    rule_f_tests();
    rule_g_tests();
    rule_h_tests();
    rule_i_tests();
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
    zero_bss_tests();
#endif
#if defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    rule_pd107_tests();
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    rule_pd202_tests();
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    rally_tests();
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    mk_gold_tests();
#endif
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
    leftover_tests();
#endif
    printf("Exit rules: %u checks passed; each rule's program under its own bit only, each named condition broken alone refuses\n",checks);
    return 0;
}
