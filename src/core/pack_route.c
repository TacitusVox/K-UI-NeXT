/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/pack_route.h"
#include <stddef.h>
#include <string.h>

/* From docs/library-compat-world.md and the hand-over studies; which of them
 * a console has run is in docs/pack-auto-route-spec.md. */
static const char menus[][11]={
    /* DreamOn 1 to 22 and its bundles. */
    "8320001","8320002","832000671","8320011","8320012","8320015","8320017","8320019","8320021","8320023",
    "8320025","8320026","8320027","8320028","832003109","8320032","8320035","8320038","8320040","8320043",
    "8320047","8320051","8320054","8320056","8320060","8320062","8320064","8320066",
    "D0009",                                                                /* Fur Fighters and Dead or Alive 2 */
    "610711001","610711002","610711003","610711005","610711006","610711007","6107709",  /* Dreamcast Express */
    "610702700","610702702","610702703","610702705","610702706","610702707","610702708",    /* Dream Preview */
    /* Dreamcast Magazine GD Vol. 1 to 11. Not 610716403, Vol. 3: Vol. 2-2, one large program, has it too. */
    "6107140","610716402","610716406","610716408","610716409","610716412",
    "T38805M",                                                                  /* Sengoku Turb F.I.D. */
    "9707ND",                                               /* Rush 2049's demo, one game behind a launcher */
    /* Games behind a launcher that the everyday New reader knows, and is then
     * lost with (docs/stragglers-for-3.0-study.md, 4): Rogue Spear (US), NBA
     * 2Night, Striker Pro 2000, UEFA Striker, Quake III Arena (Europe; the
     * launcher knows the US disc by more than its number) and Resident Evil 3
     * (French and Spanish). */
    "T40402N","T9505N","T15111N","T15102D","MK51061","T7021D72",
    /* Panzer Front (Japan) is one program, and stays black on the readers that
     * keep memory of a game and answer its controller calls. These do neither
     * (docs/lag-study-2027-01-02.md). */
    "T2102M",
};
/* Generator's start-up program, or taken to be the same. */
static const char sounds[][11]={
    "51034","MK51057",                                                      /* Generator Vol. 1 (J, U) and 2 */
    "IGN1","IGN2","IGN3","IGN4","IGN5","IGN6","IGN7","IGN8","IGN9","IGN10","IGN11", /* Official Sega Magazine */
};
/* The product number without spaces and hyphens, in at most 10 characters. */
static size_t plain(const char product[11],char out[11]) {
    size_t n=0u;
    for(size_t i=0u;i<10u && product[i];i++)if(product[i]!=' ' && product[i]!='-')out[n++]=product[i];
    out[n]=0;
    return n;
}
static bool listed(const char product[11],const char *number) {
    const size_t n=strlen(number);
    return !strncmp(product,number,n) && (!product[n] || !strcmp(product+n,"50"));
}
enum kui_pack_route_kind kui_pack_route_disc(const struct kui_game_metadata *m) {
    char product[11];
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce || !plain(m->product,product))
        return KUI_PACK_ROUTE_UNLISTED;
    for(size_t i=0u;i<sizeof(menus)/sizeof(menus[0]);i++)if(listed(product,menus[i]))return KUI_PACK_ROUTE_MENU;
    for(size_t i=0u;i<sizeof(sounds)/sizeof(sounds[0]);i++)if(listed(product,sounds[i]))return KUI_PACK_ROUTE_SOUND;
    /* Demolition Racer's demo behind a launcher; the game has its number. */
    return listed(product,"T15112N") && m->boot_bytes==161952u?KUI_PACK_ROUTE_MENU:KUI_PACK_ROUTE_UNLISTED;
}
