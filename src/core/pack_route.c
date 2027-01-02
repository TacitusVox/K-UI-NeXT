/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/pack_route.h"
#include <stddef.h>
#include <string.h>

/* From docs/library-compat-world.md and the hand-over studies; which of them
 * a console has run is in docs/pack-auto-route-spec.md. `bytes`: the boot
 * file's size where a full game has the same number, or 0. */
static const struct {char product[11];uint32_t bytes;} discs[]={
    /* Menus of demos: DreamOn 1 to 22 and its bundles. */
    {"8320001",0u},{"8320002",0u},{"8320006",0u},{"8320011",0u},{"8320012",0u},{"8320015",0u},
    {"8320017",0u},{"8320019",0u},{"8320021",0u},{"8320023",0u},{"8320025",0u},{"8320026",0u},
    {"8320027",0u},{"8320028",0u},{"8320031",0u},{"8320032",0u},{"8320035",0u},{"8320038",0u},
    {"8320040",0u},{"8320043",0u},{"8320047",0u},{"8320051",0u},{"8320054",0u},{"8320056",0u},
    {"8320060",0u},{"8320062",0u},{"8320064",0u},{"8320066",0u},
    {"D0009",0u},                                       /* Fur Fighters and Dead or Alive 2 */
    {"51034",0u},{"MK51057",0u},                        /* Generator Vol. 1 (J, U) and 2 */
    {"IGN1",0u},{"IGN2",0u},{"IGN3",0u},{"IGN4",0u},{"IGN5",0u},{"IGN6",0u},  /* Official Sega */
    {"IGN7",0u},{"IGN8",0u},{"IGN9",0u},{"IGN10",0u},{"IGN11",0u},            /* Dreamcast Magazine */
    {"610711001",0u},{"610711002",0u},{"610711003",0u},{"610711005",0u},      /* Dreamcast Express */
    {"610711006",0u},{"610711007",0u},{"6107709",0u},
    {"610702700",0u},{"610702702",0u},{"610702703",0u},{"610702705",0u},      /* Dream Preview */
    {"610702706",0u},{"610702707",0u},{"610702708",0u},
    {"6107140",0u},{"610716402",0u},{"610716403",0u},{"610716406",0u},        /* Dreamcast Magazine */
    {"610716408",0u},{"610716409",0u},{"610716412",0u},                       /* GD Vol. 1 to 11 */
    {"T38805M",0u},                                     /* Sengoku Turb F.I.D. */
    /* One game behind a launcher, for which K-UI would choose a reader that
     * lies in the game's memory. */
    {"MK51061",0u},                                     /* Quake III Arena (U, E) */
    {"T15111N",0u},{"T9505N",0u},{"9707ND",0u},         /* Striker Pro 2000, NBA 2Night, Rush 2049 demo */
    {"T15112N",161952u},                                /* Demolition Racer's demo */
};
/* The product number without spaces and hyphens, in at most 10 characters. */
static size_t plain(const char product[11],char out[11]) {
    size_t n=0u;
    for(size_t i=0u;i<10u && product[i];i++)if(product[i]!=' ' && product[i]!='-')out[n++]=product[i];
    out[n]=0;
    return n;
}
bool kui_pack_route_disc(const struct kui_game_metadata *m) {
    char product[11];
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce || !plain(m->product,product))
        return false;
    for(size_t i=0u;i<sizeof(discs)/sizeof(discs[0]);i++) {
        const size_t n=strlen(discs[i].product);
        if(!strncmp(product,discs[i].product,n) && (!product[n] || !strcmp(product+n,"50")) &&
           (!discs[i].bytes || discs[i].bytes==m->boot_bytes))return true;
    }
    return false;
}
