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
static bool listed(const char *product,uint32_t bytes) {
    const struct kui_game_metadata m=disc(product,bytes);
    return kui_pack_route_disc(&m);
}
int main(void) {
    /* As the discs spell them (docs/library-compat-world.md, the corpus). */
    static const char *const yes[]={"8320002 50","8320011 50","8320066","8320015-50","51034","MK-51057","IGN1","IGN11",
        "6107110 05","610711001","6107709","610702700","6107140","6107164 03","6107164 12","610716402","D-0009-50",
        "T38805M","MK-51061","MK-5106150","T15111N","T9505N","9707ND"};
    /* Dreamkeys, D2's first disc, single demos, an ordinary game, launcher
     * discs that play today, Smash Pack, and near misses. */
    static const char *const no[]={"832004646","832006946","6107164 05","6107918","6108333","T1203N","T15125N",
        "T45002D-05","T15108D","T15123N","MK-51146","MK-5106","MK-510615","IGN","IGN12","IGN1000","832001","83200115",
        "510345","T38805","","          "," - "};
    for(unsigned i=0u;i<sizeof(yes)/sizeof(yes[0]);i++)assert(listed(yes[i],900000u));
    for(unsigned i=0u;i<sizeof(no)/sizeof(no[0]);i++)assert(!listed(no[i],900000u));
    /* The demo shares the game's number. */
    assert(listed("T15112N",161952u) && !listed("T15112N",1544900u) && !listed("T15112N",161951u));
    for(unsigned i=0u;i<4u;i++) {
        struct kui_game_metadata m=disc("51034",162784u);
        assert(kui_pack_route_disc(&m));
        if(i==0u)m.ip_valid=false;else if(i==1u)m.boot_valid=false;else if(i==2u)m.native_gd=false;else m.windows_ce=true;
        assert(!kui_pack_route_disc(&m));
    }
    assert(!kui_pack_route_disc(NULL));
    /* Each row is spelled plainly, once. */
    for(size_t i=0u;i<sizeof(discs)/sizeof(discs[0]);i++) {
        char out[11];
        assert(plain(discs[i].product,out)==strlen(discs[i].product) && out[0]);
        for(size_t j=0u;j<i;j++)assert(strcmp(discs[i].product,discs[j].product));
    }
    printf("PASS pack disc list: %u discs\n",(unsigned)(sizeof(discs)/sizeof(discs[0])));
    return 0;
}
