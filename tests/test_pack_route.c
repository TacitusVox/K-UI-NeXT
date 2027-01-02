/* SPDX-License-Identifier: GPL-3.0-only */
/* The list of pack discs (docs/pack-auto-route-spec.md, 3). */
#include "../src/core/pack_route.c"
#include <assert.h>
#include <stdio.h>

static struct kui_game_metadata disc(const char *product,uint32_t bytes) {
    struct kui_game_metadata m={.ip_valid=true,.boot_valid=true,.native_gd=true,.boot_bytes=bytes};
    assert(strlen(product)<sizeof(m.product));strcpy(m.product,product);
    return m;
}
static enum kui_pack_route_kind kind(const char *product,uint32_t bytes) {
    const struct kui_game_metadata m=disc(product,bytes);
    return kui_pack_route_disc(&m);
}
static unsigned plainly(const char (*rows)[11],size_t count) {
    for(size_t i=0u;i<count;i++) {
        char out[11];
        assert(plain(rows[i],out)==strlen(rows[i]) && out[0]);
        for(size_t j=0u;j<i;j++)assert(strcmp(rows[i],rows[j]));
    }
    return (unsigned)count;
}
int main(void) {
    /* As the discs spell them (docs/library-compat-world.md, the corpus). */
    static const char *const menu[]={"8320002 50","8320011 50","8320040 50","8320066","8320015-50","8320006 71","8320031 09",
        "6107110 05","610711001","6107709","610702700","6107140","6107164 06","6107164 12","610716402","D-0009-50",
        "T38805M","9707ND","T40402N","T9505N","T15111N","T15102D 50","MK-5106150","MK-51061","T7021D  72",
        "T2102M"};
    static const char *const sound[]={"51034","MK-51057","IGN1","IGN11"};
    /* Dreamkeys, D2's first disc, single demos, an ordinary game, games
     * behind a launcher that take the stand-alone New reader by themselves or
     * that are not known to need this, Resident Evil 3's other languages (one
     * program), GD Vol. 2-2's number, Smash Pack (the launcher knows it by more
     * than a number), and near misses. */
    static const char *const no[]={"832004646","832006946","6107164 05","6107918","6108333","T1203N","T15125N",
        "T45002D-05","T15108D","T15123N","T1206N","T13301N","T7021D  05","T7021D  18","6107164 03","MK-51146","IGN",
        "IGN12","IGN1000","832001","83200115","510345","T38805","T40402M","T9505D","T2102N","MK-51062","","          "," - "};
    for(unsigned i=0u;i<sizeof(menu)/sizeof(menu[0]);i++)assert(kind(menu[i],900000u)==KUI_PACK_ROUTE_MENU);
    for(unsigned i=0u;i<sizeof(sound)/sizeof(sound[0]);i++)assert(kind(sound[i],900000u)==KUI_PACK_ROUTE_SOUND);
    for(unsigned i=0u;i<sizeof(no)/sizeof(no[0]);i++)assert(kind(no[i],900000u)==KUI_PACK_ROUTE_UNLISTED);
    /* The demo shares the game's number. */
    assert(kind("T15112N",161952u)==KUI_PACK_ROUTE_MENU && !kind("T15112N",1544900u) && !kind("T15112N",161951u));
    for(unsigned i=0u;i<4u;i++) {
        struct kui_game_metadata m=disc("51034",162784u);
        assert(kui_pack_route_disc(&m));
        if(i==0u)m.ip_valid=false;else if(i==1u)m.boot_valid=false;else if(i==2u)m.native_gd=false;else m.windows_ce=true;
        assert(!kui_pack_route_disc(&m));
    }
    assert(!kui_pack_route_disc(NULL));
    /* Each row is spelled plainly, once. */
    const unsigned count=plainly(menus,sizeof(menus)/sizeof(menus[0]))+plainly(sounds,sizeof(sounds)/sizeof(sounds[0]))+1u;
    printf("PASS pack disc list: %u discs\n",count);
    return 0;
}
