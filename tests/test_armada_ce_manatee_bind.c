/* SPDX-License-Identifier: GPL-3.0-only */
/* The process the CD music plays for, and coredll's functions in it, in a game
 * without DirectSound (include/kui/armada_ce_manatee_bind.h). Authored kernel
 * lists and code words that only have the right CRCs; no private image bytes. */
#define main kui_armada_ce_live_sound_fixture_main
#include "test_armada_ce_live_sound.c"
#undef main
#include "kui/armada_ce_manatee_bind.h"
#define GAME_NODE UINT32_C(0x8c300500)
#define OTHER_NODE UINT32_C(0x8c300600)
#define GAME_HANDLE UINT32_C(0x12345678)
/* coredll.dll of each group, spelled out apart from the headers. */
#if defined(KUI_WINCE_CDDA_WORMS) && KUI_WINCE_CDDA_WORMS == 1
static const uint32_t api_rva[11]={0x8900u,0x83f4u,0x82e4u,0x8414u,0x8358u,
    0x8110u,0x848cu,0x8494u,0x8824u,0x88b8u,0x84ecu};
static const uint32_t core_rva[4]={0x1000u,0x1c000u,0x1d000u,0x1e000u},core_size[4]={0x1a0efu,0xecu,0xfe0u,0x218u};
#define CORE_SPAN 0x21000u
_Static_assert(KUI_ARMADA_CE_LIVE_ENTER_RVA==0x8a78u && KUI_ARMADA_CE_LIVE_LEAVE_RVA==0x8adcu,
    "Worms Armageddon's coredll.dll places");
#else
static const uint32_t api_rva[11]={0x8d20u,0x8814u,0x8708u,0x8834u,0x877cu,0x852cu,
    0x88acu,0x88b4u,0x8c44u,0x8cd8u,0x890cu};
static const uint32_t core_rva[4]={0x1000u,0x2e000u,0x2f000u,0x31000u},core_size[4]={0x2ccc4u,0x164u,0x1848u,0x218u};
#define CORE_SPAN 0x34000u
#endif
static const uint32_t api_size[11]={8u,8u,32u,8u,32u,8u,8u,8u,20u,8u,8u};
static const uint32_t api_crc[11]={0xc1eabb03u,0xd3f7581fu,0xa6a3bf77u,0xe1c13a9du,
    0xddf88da0u,0x4dcea5a7u,0x3a94fd2au,0x08a29fa8u,0x7ae32575u,0x914c763fu,0xdce3a077u};
static struct test_memory m;
static struct kui_armada_ce_live_workspace work;
static unsigned cases;
static void process(unsigned index) {
    put(&m,owner_process(index),0xabcd0000u|index);
    put(&m,owner_process(index)+8u,GAME_HANDLE+4u*index);
    put(&m,owner_process(index)+12u,owner_slot(index));
}
static void attach(uint32_t node,unsigned index) {
    put(&m,node+12u,get(&m,node+12u)|UINT32_C(1)<<index);
    put(&m,node+16u+4u*(index/2u),get(&m,node+16u+4u*(index/2u))|UINT32_C(1)<<(16u*(index&1u)));
}
static void coredll(unsigned owner) {
    static const uint32_t flags[4]={0x60000020u,0xc0300040u,0x40002040u,0x40000040u};
    const uint32_t table=TEST_CORE_BASE+core_rva[1]+core_size[1]+12u;
    core_module(&m,owner);
    put(&m,TEST_CORE_NODE+124u,CORE_SPAN);put(&m,TEST_CORE_NODE+176u,table);
    for(unsigned i=0;i<4u;i++) {
        virtual_put(&m,table+28u*i,i==1u?loaded_data_bytes(core_size[i],"coredll.dll",4u):core_size[i]);
        virtual_put(&m,table+28u*i+4u,core_rva[i]);
        virtual_put(&m,table+28u*i+8u,TEST_CORE_BASE+core_rva[i]);
        virtual_put(&m,table+28u*i+16u,flags[i]);
    }
}
static void node(uint32_t at,uint32_t next,uint32_t toc,uint32_t kind) {
    put(&m,at,at);put(&m,at+4u,next);put(&m,at+12u,0);
    for(unsigned i=0;i<16u;i++) put(&m,at+16u+4u*i,0);
    put(&m,at+96u,toc);put(&m,at+100u,kind);
    put(&m,at+112u,3u);put(&m,at+124u,0x11000u);
}
/* The game (process `owner`) has mapledev.dll and coredll.dll; two system
 * processes have coredll.dll alone; a DLL of the game's from the disc has a
 * file handle where a ROM module has its TOC entry. */
static void list(unsigned owner,bool code) {
    memset(&m,0,sizeof(m));
    put(&m,KUI_ARMADA_CE_LIVE_HEAP_LOW,0x8c200000u);put(&m,KUI_ARMADA_CE_LIVE_HEAP_HIGH,0x8cf40000u);
    put(&m,KUI_ARMADA_CE_LIVE_MODULE_HEAD,OTHER_NODE);
    coredll(owner);
    put(&m,TEST_CORE_NODE+96u,KUI_ARMADA_CE_LIVE_COREDLL_TOC);
    put(&m,TEST_CORE_NODE+4u,0);put(&m,TEST_CORE_NODE+12u,0);
    for(unsigned i=0;i<16u;i++) put(&m,TEST_CORE_NODE+16u+4u*i,0);
    node(OTHER_NODE,GAME_NODE,KUI_ARMADA_CE_LIVE_MAPLEDEV_TOC,2u);
    node(GAME_NODE,TEST_CORE_NODE,KUI_ARMADA_CE_LIVE_MAPLEDEV_TOC,3u);
    for(unsigned i=0;i<2u;i++) if(i!=owner) {process(i);attach(TEST_CORE_NODE,i);}
    process(owner);attach(TEST_CORE_NODE,owner);attach(GAME_NODE,owner);attach(OTHER_NODE,owner);
    put(&m,KUI_ARMADA_CE_LIVE_CURRENT_PROCESS,owner_process(owner));
    if(!code) return;
    crc_guard(&m,core_alias(owner,KUI_ARMADA_CE_LIVE_ENTER_RVA),32u,KUI_ARMADA_CE_LIVE_ENTER_CRC);
    crc_guard(&m,core_alias(owner,KUI_ARMADA_CE_LIVE_LEAVE_RVA),32u,KUI_ARMADA_CE_LIVE_LEAVE_CRC);
    for(unsigned i=0;i<11u;i++) crc_guard(&m,core_alias(owner,api_rva[i]),api_size[i],api_crc[i]);
}
static bool zero(const void *p,unsigned n) {
    const uint8_t *b=p;
    for(unsigned i=0;i<n;i++) if(b[i]) return false;
    return true;
}
static enum kui_armada_ce_live_status discover(struct kui_armada_ce_stream_initial_owner *out) {
    memset(out,0xa5,sizeof(*out));
    enum kui_armada_ce_live_status status=
        kui_armada_ce_manatee_discover_owner(TEST_TTB,TEST_CCR,read_word,&m,&work,out);
    assert(status==KUI_ARMADA_CE_LIVE_OK || zero(out,sizeof(*out)));
    ++cases;return status;
}
static enum kui_armada_ce_live_status whole(struct kui_armada_ce_live_sound *sound,
        struct kui_armada_ce_live_stream_api *api) {
    memset(sound,0xa5,sizeof(*sound));memset(api,0xa5,sizeof(*api));
    enum kui_armada_ce_live_status status=
        kui_armada_ce_manatee_bind(TEST_TTB,TEST_CCR,read_word,&m,NULL,false,&work,sound);
    ++cases;
    if(status!=KUI_ARMADA_CE_LIVE_OK) {assert(zero(sound,sizeof(*sound)));return status;}
    status=kui_armada_ce_manatee_api_bind(&work,sound,api);
    assert(status==KUI_ARMADA_CE_LIVE_OK || zero(api,sizeof(*api)));
    return status;
}
int main(void) {
    struct kui_armada_ce_stream_initial_owner out;
    struct kui_armada_ce_live_sound sound;struct kui_armada_ce_live_stream_api api;
    /* The game in every process slot, and another process running. */
    unsigned metadata=0,all=0;
    for(unsigned owner=0;owner<32u;owner++) {
        list(owner,false);
        put(&m,KUI_ARMADA_CE_LIVE_CURRENT_PROCESS,owner_process(owner==31u?30u:owner+1u));
        assert(discover(&out)==KUI_ARMADA_CE_LIVE_OK && out.process==owner_process(owner) &&
            out.slot==owner_slot(owner) && out.index==owner && out.handle==GAME_HANDLE+4u*owner);
        /* Nothing but kernel lists was read: no page table and no DLL word. */
        for(unsigned i=0;i<m.reads;i++)
            assert(m.addresses[i]<TEST_TTB || (m.addresses[i]>=0x8c300000u && m.addresses[i]<0x8c301000u) ||
                (m.addresses[i]>=KUI_ARMADA_CE_LIVE_PROCESS_BASE &&
                 m.addresses[i]<KUI_ARMADA_CE_LIVE_PROCESS_BASE+32u*KUI_ARMADA_CE_LIVE_PROCESS_STRIDE) ||
                m.addresses[i]==KUI_ARMADA_CE_LIVE_CURRENT_PROCESS || m.addresses[i]==KUI_ARMADA_CE_LIVE_HEAP_LOW ||
                m.addresses[i]==KUI_ARMADA_CE_LIVE_HEAP_HIGH || m.addresses[i]==KUI_ARMADA_CE_LIVE_MODULE_HEAD);
        metadata=m.reads;
    }
    /* The disc's own copy of mapledev.dll in the ROM's place; another DLL from
     * the disc is not one, and the two together are refused. */
    list(5u,false);put(&m,GAME_NODE+100u,2u);put(&m,GAME_NODE+96u,0x8c345678u);put(&m,GAME_NODE+112u,4u);
    assert(discover(&out)==KUI_ARMADA_CE_LIVE_OK && out.process==owner_process(5u));
    put(&m,GAME_NODE+124u,0x12000u);m.reads=0;assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);put(&m,OTHER_NODE+112u,4u);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    /* No game yet, or no coredll. */
    list(5u,false);put(&m,OTHER_NODE+4u,TEST_CORE_NODE);
    assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);put(&m,GAME_NODE+4u,0);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    /* Nobody has both, two have both, or the one that has has no reference. */
    list(5u,false);put(&m,GAME_NODE+12u,1u<<6);assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    list(5u,false);process(6u);attach(GAME_NODE,6u);attach(TEST_CORE_NODE,6u);
    assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    list(5u,false);put(&m,GAME_NODE+24u,0);assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    list(5u,false);put(&m,TEST_CORE_NODE+24u,0);assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    list(5u,false);put(&m,owner_process(5u)+12u,owner_slot(4u));assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    list(5u,false);put(&m,owner_process(5u)+8u,0);assert(discover(&out)==KUI_ARMADA_CE_LIVE_OWNER);
    /* A list that is not one: a circle, two of a kind, too long, a node outside
     * the kernel's heap, a node that does not name itself. */
    list(5u,false);put(&m,TEST_CORE_NODE+4u,OTHER_NODE);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);put(&m,OTHER_NODE+100u,3u);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);put(&m,GAME_NODE+4u,0x8cf40000u);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);put(&m,GAME_NODE,GAME_NODE+4u);assert(discover(&out)==KUI_ARMADA_CE_LIVE_MODULE);
    list(5u,false);
    for(unsigned i=0;i<KUI_ARMADA_CE_LIVE_MODULE_LIMIT;i++) node(0x8c310000u+0x100u*i,
        0x8c310100u+0x100u*i,0u,3u);
    put(&m,TEST_CORE_NODE+4u,0x8c310000u);assert(discover(&out)==KUI_ARMADA_CE_LIVE_BUDGET);
    list(5u,false);assert(kui_armada_ce_manatee_discover_owner(TEST_TTB,0x80u,read_word,&m,&work,&out)==
        KUI_ARMADA_CE_LIVE_CACHE && zero(&out,sizeof(out)));++cases;
    /* Every read that fails, and every word that changes between the two readings. */
    list(5u,false);assert(discover(&out)==KUI_ARMADA_CE_LIVE_OK);
    metadata=m.reads;
    static uint32_t read_at[TEST_READS];
    memcpy(read_at,m.addresses,sizeof(read_at));
    for(unsigned i=1u;i<=metadata;i++) {
        list(5u,false);m.fail_at=i;assert(discover(&out)==KUI_ARMADA_CE_LIVE_READ);
    }
    unsigned changed=0;
    for(unsigned i=0;i<metadata/2u;i++) {
        unsigned hits=0;
        for(unsigned j=0;j<metadata/2u;j++) hits+=read_at[j]==read_at[i];
        list(5u,false);m.change_address=read_at[i];m.change_on=hits+1u;m.change_mask=4u;
        enum kui_armada_ce_live_status status=discover(&out);
        /* What does not choose the owner may change: another DLL's own words,
         * and the high part of a process index word. */
        if(status==KUI_ARMADA_CE_LIVE_OK) assert(read_at[i]==OTHER_NODE+96u || read_at[i]==OTHER_NODE+100u ||
            read_at[i]==OTHER_NODE+112u || read_at[i]==OTHER_NODE+124u);
        else ++changed;
    }
    assert(changed+4u>=metadata/2u);
    /* The whole binding, in the game's own context: the same addresses the
     * DirectSound binding would give, no sound object. */
    list(5u,true);assert(whole(&sound,&api)==KUI_ARMADA_CE_LIVE_OK);
    all=m.reads;
    assert(all<=KUI_ARMADA_CE_LIVE_READ_LIMIT && work.reads==all);
    assert(sound.owner_process==owner_process(5u) && sound.current_process==sound.owner_process &&
        sound.owner_slot==owner_slot(5u) && sound.coredll_module==TEST_CORE_NODE &&
        sound.enter_cs==core_alias(5u,KUI_ARMADA_CE_LIVE_ENTER_RVA) &&
        sound.leave_cs==core_alias(5u,KUI_ARMADA_CE_LIVE_LEAVE_RVA) &&
        !sound.device && !sound.dsound_module && !sound.sndcore_base);
    const uint32_t got[11]={api.create_thread,api.resume_thread,api.sleep,api.set_thread_priority,
        api.wait_single,api.close_handle,api.virtual_alloc,api.virtual_free,api.set_kmode,
        api.flush_instruction_cache,api.get_tick_count};
    for(unsigned i=0;i<11u;i++) assert(got[i]==core_alias(5u,api_rva[i]));
    assert(api.owner_process==owner_process(5u) && api.owner_slot==owner_slot(5u) &&
        api.owner_handle==GAME_HANDLE+20u && api.coredll_module==TEST_CORE_NODE &&
        api.buffer_set_position==api.get_tick_count);
    /* One wrong word in any function, and nothing is published. */
    for(unsigned i=0;i<13u;i++) {
        list(5u,true);
        uint32_t va=core_alias(5u,i<11u?api_rva[i]:i==11u?KUI_ARMADA_CE_LIVE_ENTER_RVA:KUI_ARMADA_CE_LIVE_LEAVE_RVA);
        virtual_put(&m,va,virtual_get(&m,va)^4u);
        assert(whole(&sound,&api)==KUI_ARMADA_CE_LIVE_IDENTITY);
    }
    /* Another coredll.dll. */
    list(5u,true);put(&m,TEST_CORE_NODE+124u,0x35000u);assert(whole(&sound,&api)==KUI_ARMADA_CE_LIVE_MODULE);
    for(unsigned i=1u;i<=all;i+=7u) {
        list(5u,true);m.fail_at=i;assert(whole(&sound,&api)!=KUI_ARMADA_CE_LIVE_OK);
    }
    printf("PASS CD music owner without DirectSound: %u cases, %u list reads, %u reads for the binding\n",
        cases,metadata,all);
    return 0;
}
