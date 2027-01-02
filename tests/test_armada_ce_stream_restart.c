/* SPDX-License-Identifier: GPL-3.0-only */
/* The game's sound restart under the CD music player, on an authored model of
 * DSOUND's device and SNDCORE's sound memory: the layout only, no library
 * instruction. docs/wince-sound-restart.md has the run on the real ones. */
#define KUI_ARMADA_CE_STREAM 1
#define KUI_RETAIL_CE 1
#define KUI_WINCE_CDDA_WORMS 1
#define KUI_ARMADA_CE_STREAM_RESTART 1
#define KUI_ARMADA_CE_STREAM_RESTART_TEST 1
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/loader/armada_ce_stream_restart.c"

#define SLOT UINT32_C(0x0a000000)
#define DSOUND (SLOT|UINT32_C(0x01d40000))
#define CORE (SLOT|UINT32_C(0x01d50000))
#define CORE_BASE UINT32_C(0x03d50000)
#define DEVICE (SLOT|UINT32_C(0x001c24e0))
#define MEMORY (SLOT|UINT32_C(0x001c28a0))
#define BUFFER (SLOT|UINT32_C(0x001c5400))
#define OTHER (SLOT|UINT32_C(0x001c6400))
#define ENTER UINT32_C(0x0be38a78)
#define LEAVE UINT32_C(0x0be38adc)
/* Each build's places, spelled out apart from kui/wince_cdda_worms_dlls.h. */
#if KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_SEGA_RALLY_2_JPN
#define TABLE (DSOUND+0x1198u)
#define FREE (CORE+0x34e8u)
#define USERS (CORE+0x50d0u)
#define HOLDER (CORE+0x50acu)
#else
#define TABLE (DSOUND+0x1154u)
#define FREE (CORE+0x3510u)
#define USERS (CORE+0x50c8u)
#define HOLDER (CORE+0x50a4u)
#endif
#define MEMORY_TABLE (CORE+0x10ecu)
#define ADDREF (DSOUND+0x18dcu)
#define RELEASE (DSOUND+0x18e4u)
#define LOW(x) ((x)&0x01ffffffu)
#define SOUND_MEMORY 1867680u
#define VOICE_BYTES 6144u

static unsigned checks,cases;
#define CHECK(x) do { ++checks; if(!(x)) { \
    fprintf(stderr,"restart line %d: %s\n",__LINE__,#x);abort(); } } while(0)

/* Guest words at their low addresses; a piece is five words. */
static uint32_t ram[0x02000000u/4u];
static uint32_t *at(uint32_t address) {
    CHECK(!(address&3u) && (address<0x02000000u || (address&0xfe000000u)==SLOT));
    CHECK(LOW(address)>=0x10000u);
    return &ram[LOW(address)/4u];
}
static unsigned locks,frees,add_refs,releases,reads;
static uint32_t next_piece;
static void (*on_enter)(void);
static char order[256];static unsigned order_at;
static void note(char what) { if(order_at<sizeof(order)-1u) {order[order_at++]=what;order[order_at]=0;} }

uint32_t kui_armada_ce_stream_restart_test_word(uint32_t address) {
    ++reads;CHECK(reads<4000000u);return *at(address);
}
void kui_armada_ce_stream_restart_test_store(uint32_t address,uint32_t value) {
    CHECK(address==DEVICE);*at(address)=value;
}
static uint32_t piece_new(uint32_t used,uint32_t bytes,uint32_t where,uint32_t before,uint32_t after) {
    uint32_t p=next_piece;next_piece+=32u;
    *at(p)=used?0u:1u;*at(p+4u)=bytes;*at(p+8u)=where;*at(p+12u)=before;*at(p+16u)=after;return p;
}
/* First free piece that is large enough, split as SNDCORE does. */
static uint32_t allocate(uint32_t bytes) {
    for(uint32_t p=*at(MEMORY+28u);p;p=*at(p+16u)) if(*at(p) && *at(p+4u)>=bytes) {
        if(*at(p+4u)>bytes) {
            uint32_t rest=piece_new(0u,*at(p+4u)-bytes,*at(p+8u)+bytes,p,*at(p+16u));
            if(*at(p+16u)) *at(*at(p+16u)+12u)=rest;
            *at(p+16u)=rest;*at(p+4u)=bytes;
        }
        *at(p)=0u;*at(MEMORY+4u)-=bytes;return p;
    }
    return 0;
}
static void memory_free(uint32_t memory,uint32_t p) {
    CHECK(LOW(memory)==LOW(MEMORY) && locks==1u && !*at(p));
    CHECK(*at(USERS)==1u); /* Never while another user is open. */
    p=LOW(p);*at(MEMORY+4u)+=*at(p+4u);*at(p)=1u;
    uint32_t before=*at(p+12u),after=*at(p+16u);
    if(before && *at(before)) {
        *at(before+4u)+=*at(p+4u);*at(before+16u)=after;if(after) *at(after+12u)=before;
        *at(p)=0xdeadbeecu;p=before;
    }
    after=*at(p+16u);
    if(after && *at(after)) {
        *at(p+4u)+=*at(after+4u);*at(p+16u)=*at(after+16u);
        if(*at(after+16u)) *at(*at(after+16u)+12u)=p;
        *at(after)=0xdeadbeecu;
    }
    ++frees;note('f');
}
uint32_t kui_armada_ce_excerpt_ce_call(uint32_t target,const uint32_t args[8]) {
    if(target==ENTER) {
        CHECK(LOW(args[0])==LOW(MEMORY)+8u && !locks);++locks;note('(');
        if(on_enter) {void (*now)(void)=on_enter;on_enter=NULL;now();}
        return 0;
    }
    if(target==LEAVE) {CHECK(LOW(args[0])==LOW(MEMORY)+8u && locks==1u);--locks;note(')');return 0;}
    if(target==FREE) {memory_free(args[0],args[1]);return 1u;}
    CHECK(LOW(args[0])==LOW(DEVICE) && !locks);
    if(target==ADDREF) {++add_refs;note('a');return ++*at(DEVICE+8u);}
    CHECK(target==RELEASE);++releases;note('r');return --*at(DEVICE+8u);
}
/* The worker's page (tests/test_worms_ce_stream_native_table.c has the real
 * one). The game's threads run in user mode: every word they load and every
 * address they jump to is one of the game's own process. */
#define PAGE (SLOT|UINT32_C(0x00200000))
#define COPY (PAGE+320u)
#define BRIDGE(i) (PAGE+128u+96u*(i))
static struct kui_armada_ce_stream_native native_state;
static uint32_t (*bridge[2])(uint32_t);
static bool refuse_table;
static unsigned tables;
bool kui_armada_ce_stream_native_table(struct kui_armada_ce_stream_native *state,
    const struct kui_armada_ce_stream_native_ops *ops,const uint32_t *methods,uint32_t count,
    uint32_t *out) {
    CHECK(state==&native_state && !ops && methods && count==11u && out && !locks);
    /* Nothing of the device has changed yet. */
    CHECK(*at(DEVICE)==LOW(TABLE) && !kui_armada_ce_stream_restart_table());
    ++tables;if(refuse_table) return false;
    for(unsigned i=0;i<count;i++) {
        *at(COPY+4u*i)=i==1u || i==2u?BRIDGE(i-1u):methods[i];
        if(i==1u || i==2u) {
            CHECK(methods[i]!=*at(TABLE+4u*i));
            bridge[i-1u]=(uint32_t (*)(uint32_t))(uintptr_t)methods[i];
        } else CHECK(methods[i]==*at(TABLE+4u*i) && methods[i]<0x80000000u);
    }
    *out=COPY;return true;
}
static struct kui_armada_ce_excerpt_binding binding;
/* The game's device with its 16 voice buffers and `users` other users. */
static void world(uint32_t users) {
    memset(ram,0,sizeof(ram));memset(&restart,0,sizeof(restart));
    locks=frees=add_refs=releases=reads=order_at=tables=0;order[0]=0;on_enter=NULL;next_piece=0x001d0000u;
    bridge[0]=bridge[1]=NULL;refuse_table=false;
    for(unsigned i=0;i<11u;i++) *at(TABLE+4u*i)=LOW(DSOUND)+0x1800u+0x40u*i;
    *at(TABLE+4u)=LOW(ADDREF);*at(TABLE+8u)=LOW(RELEASE);
    for(unsigned i=0;i<8u;i++) *at(MEMORY_TABLE+4u*i)=LOW(CORE)+0x3000u+0x20u*i;
    *at(MEMORY_TABLE+16u)=LOW(FREE);
    *at(MEMORY)=LOW(MEMORY_TABLE);*at(MEMORY+4u)=SOUND_MEMORY;
    *at(MEMORY+28u)=piece_new(0u,SOUND_MEMORY,0x18000u,0u,0u);
    *at(HOLDER)=LOW(MEMORY);*at(USERS)=1u+users;
    *at(DEVICE)=LOW(TABLE);*at(DEVICE+8u)=1u;*at(DEVICE+212u)=LOW(MEMORY);*at(DEVICE+116u)=16u;
    for(unsigned i=0;i<16u;i++) {
        uint32_t holder=0x001e0000u+64u*i;
        *at(holder)=allocate(VOICE_BYTES);CHECK(*at(holder));*at(DEVICE+120u+4u*i)=holder;
    }
    binding=(struct kui_armada_ce_excerpt_binding){.owner_process=0x8c14e6e0u,.owner_slot=SLOT,
        .device=DEVICE,.device_vtable=TABLE,.add_ref=ADDREF,.device_release=RELEASE,
        .enter_cs=ENTER,.leave_cs=LEAVE};
}
static uint32_t game(unsigned slot,uint32_t device) {
    uint32_t table=*at(device),method;
    CHECK(table<0x80000000u && table==COPY && slot && slot<3u);
    method=*at(table+4u*slot);
    CHECK(method<0x80000000u && method==BRIDGE(slot-1u) && bridge[slot-1u]);
    return bridge[slot-1u](device);
}
/* The player takes the device, then makes its buffer. */
static void player_takes(void) {
    ++*at(DEVICE+8u);
    CHECK(kui_armada_ce_stream_restart_install(&binding,CORE_BASE,&native_state) && tables==1u);
    CHECK(kui_armada_ce_stream_restart_table()==COPY && *at(DEVICE)==COPY);
    CHECK(kui_armada_ce_stream_restart_original()==LOW(TABLE));
    *at(BUFFER+8u)=*at(DEVICE+20u);*at(DEVICE+20u)=LOW(BUFFER);++*at(DEVICE+8u);
    kui_armada_ce_stream_restart_visit();CHECK(!frees);
    kui_armada_ce_stream_restart_buffer(LOW(BUFFER));
}
static uint32_t used_pieces(void) {
    uint32_t n=0;for(uint32_t p=*at(MEMORY+28u);p;p=*at(p+16u)) if(!*at(p)) ++n;return n;
}
static uint32_t largest(void) {
    uint32_t n=0;for(uint32_t p=*at(MEMORY+28u);p;p=*at(p+16u)) if(*at(p) && *at(p+4u)>n) n=*at(p+4u);return n;
}
static void banks(void) {
    static const uint32_t bytes[4]={73088u,452800u,460096u,580800u};
    for(unsigned i=0;i<4u;i++) CHECK(allocate(bytes[i]));
}
static void check_empty(unsigned restarts,unsigned pieces) {
    struct kui_armada_ce_stream_restart_counts counts;
    kui_armada_ce_stream_restart_counts(&counts);
    CHECK(used_pieces()==16u && largest()==SOUND_MEMORY-16u*VOICE_BYTES && *at(MEMORY+4u)==largest());
    CHECK(counts.restarts==restarts && counts.pieces==pieces && !counts.refused && !locks);
    for(unsigned i=0;i<16u;i++) CHECK(!*at(*at(*at(DEVICE+120u+4u*i))));
}
static void second_user(void) { *at(USERS)=2u; }
static void second_reference(void) { ++*at(DEVICE+8u); }
static void broken_list(void) { *at(MEMORY+28u)=0x0c000002u; }
int main(void) {
    /* Installation: only the AddRef and Release entries differ. */
    world(20u);
    CHECK(!kui_armada_ce_stream_restart_table() && !kui_armada_ce_stream_restart_original());
    kui_armada_ce_stream_restart_visit();kui_armada_ce_stream_restart_buffer(BUFFER);
    CHECK(!reads && !restart.buffer);
    player_takes();
    for(unsigned i=0;i<11u;i++) CHECK((*at(COPY+4u*i)==*at(TABLE+4u*i))==(i!=1u && i!=2u));
    CHECK(!kui_armada_ce_stream_restart_install(&binding,CORE_BASE,&native_state) && tables==1u);++cases;
    /* Anything unknown leaves the device as it is. */
    for(unsigned bad=0;bad<15u;bad++) {
        world(20u);uint32_t base=CORE_BASE;
        switch(bad) {
        case 0: *at(MEMORY)+=4u;break;
        case 1: *at(MEMORY_TABLE+16u)+=2u;break;
        case 2: *at(HOLDER)+=32u;break;
        case 3: *at(USERS)=0u;break;
        case 4: *at(USERS)=0x10000u;break;
        case 5: *at(DEVICE+212u)=0u;break;
        case 6: *at(DEVICE+120u+4u*15u)=0u;break;
        case 7: *at(*at(*at(DEVICE+120u+4u*3u)))=1u;break;
        case 8: *at(*at(DEVICE+120u))+=32u*40u;break;
        case 9: *at(*at(MEMORY+28u)+16u)=*at(MEMORY+28u);break; /* A list without an end. */
        case 10: *at(TABLE+4u)+=4u;break;
        case 11: *at(TABLE+8u)+=4u;break;
        case 12: *at(DEVICE)+=4u;break;
        case 13: base=0u;break;
        case 14: refuse_table=true;break; /* No page for the copy. */
        }
        uint32_t first=*at(DEVICE);
        CHECK(!kui_armada_ce_stream_restart_install(&binding,base,&native_state) && *at(DEVICE)==first);
        CHECK(tables==(bad==14u?1u:0u));
        CHECK(!kui_armada_ce_stream_restart_table() && !restart.installed);
        reads=0;kui_armada_ce_stream_restart_visit();CHECK(!reads && !frees);++cases;
    }
    CHECK(!kui_armada_ce_stream_restart_install(NULL,CORE_BASE,&native_state));
    CHECK(!kui_armada_ce_stream_restart_install(&binding,CORE_BASE,NULL));
    /* The order of the game that showed the fault: MIDI closes first, the
     * device last. The device's last Release frees the old set, forty sets on. */
    world(20u);player_takes();
    for(unsigned set=1;set<=40u;set++) {
        banks();CHECK(used_pieces()==20u);
        kui_armada_ce_stream_restart_visit();CHECK(used_pieces()==20u);
        *at(USERS)=1u;
        CHECK(*at(DEVICE+8u)==3u);order_at=0;
        CHECK(game(2u,LOW(DEVICE))==2u && !strcmp(order,"r(ffff)"));
        check_empty(set,4u*set);
        order_at=0;CHECK(game(1u,LOW(DEVICE))==3u && !strcmp(order,"()a"));
        *at(USERS)=21u;
    }
    ++cases;
    /* DirectSound closes first, MIDI after it: the next DirectSoundCreate
     * frees the old set before it hands the device out. */
    world(20u);player_takes();banks();
    CHECK(game(2u,DEVICE)==2u && !frees && used_pieces()==20u);
    *at(USERS)=1u;order_at=0;
    CHECK(game(1u,LOW(DEVICE))==3u && !strcmp(order,"(ffff)a"));check_empty(1u,4u);++cases;
    /* Or the player's next visit, when that comes first. */
    world(20u);player_takes();banks();
    CHECK(game(2u,DEVICE)==2u);*at(USERS)=1u;
    kui_armada_ce_stream_restart_visit();check_empty(1u,4u);
    kui_armada_ce_stream_restart_visit();check_empty(1u,4u);++cases;
    /* The game kept its device, or another user: nothing is abandoned. */
    world(0u);player_takes();banks();
    kui_armada_ce_stream_restart_visit();CHECK(!frees);
    CHECK(game(1u,DEVICE)==4u && game(2u,DEVICE)==3u && !frees && used_pieces()==20u);
    CHECK(game(2u,DEVICE)==2u);check_empty(1u,4u);++cases;
    /* A buffer of the game gives the device up before it frees its own sound
     * memory: its pieces are its own until it has left the device's list. */
    world(0u);player_takes();banks();
    *at(OTHER+8u)=*at(DEVICE+20u);*at(DEVICE+20u)=LOW(OTHER);*at(BUFFER+12u)=LOW(OTHER);
    CHECK(game(2u,DEVICE)==2u && !frees);
    kui_armada_ce_stream_restart_visit();CHECK(!frees && game(1u,DEVICE)==3u && !frees && game(2u,DEVICE)==2u && !frees);
    *at(DEVICE+20u)=LOW(BUFFER);kui_armada_ce_stream_restart_visit();check_empty(1u,4u);
    world(0u);player_takes();banks();
    *at(BUFFER+8u)=LOW(OTHER);*at(OTHER+12u)=LOW(BUFFER); /* Older than the player's. */
    CHECK(game(2u,DEVICE)==2u && !frees);
    *at(BUFFER+8u)=0u;kui_armada_ce_stream_restart_visit();check_empty(1u,4u);++cases;
    /* A user that opens between the look and the lock keeps everything. */
    for(unsigned i=0;i<2u;i++) {
        world(0u);player_takes();banks();on_enter=i?second_reference:second_user;
        CHECK(game(2u,DEVICE)==2u && !on_enter && !frees && !locks && used_pieces()==20u);++cases;
    }
    /* A list that cannot be followed is left alone and counted. */
    world(0u);player_takes();banks();on_enter=broken_list;
    CHECK(game(2u,DEVICE)==2u && !frees && !locks);
    struct kui_armada_ce_stream_restart_counts counts;
    kui_armada_ce_stream_restart_counts(&counts);
    CHECK(!counts.restarts && !counts.pieces && counts.refused==1u);
    kui_armada_ce_stream_restart_counts(NULL);++cases;
    /* The player holds the device and has no buffer yet. */
    world(0u);++*at(DEVICE+8u);CHECK(kui_armada_ce_stream_restart_install(&binding,CORE_BASE,&native_state));banks();
    CHECK(game(2u,DEVICE)==1u);check_empty(1u,4u);++cases;
    printf("PASS CD music with the game's sound restart: %u cases, %u checks; private game, kernel and library bytes=0\n",
        cases,checks);
    return 0;
}
