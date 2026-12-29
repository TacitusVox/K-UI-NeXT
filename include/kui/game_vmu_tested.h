/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAME_VMU_TESTED_H
#define KUI_GAME_VMU_TESTED_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

/* The games the owner has run with the virtual VMU on a console, by the disc's
 * product number (docs/evidence/library-console-results.json and
 * docs/accepted-progress.md; docs/game-defaults.md). The owner, 27 December
 * 2026: every other game uses the real VMU until the virtual one is finished.
 * Add a game here only with a recorded console pass. */
static inline bool kui_game_vmu_tested(const char *product) {
    static const char games[][11]={
        "T1204N",    /* Resident Evil Code: Veronica */
        "MK-51136",  /* Crazy Taxi 2 */
        "MK-51058",  /* Jet Grind Radio */
        "MK-51100",  /* Phantasy Star Online */
        "MK-51002",  /* The House of the Dead 2 */
        "MK-51011",  /* Time Stalkers */
        "T41601N",   /* Elemental Gimmick Gear */
        "MK-51000",  /* Sonic Adventure */
        "T15108N",   /* Silver */
        "T3601N",    /* Dead or Alive 2 */
        "T1211N",    /* Power Stone 2 */
        "T-36805N",  /* Sword of the Berserk */
        "MK-51146",  /* Sega Smash Pack */
        "MK-57020",  /* Toy Commander */
        "T17706N",   /* Evolution */
        "T1711N",    /* Evolution 2 */
        "17707N",    /* Rayman 2 */
        "T40218N",   /* Record of Lodoss War */
        "MK-51117",  /* Sonic Adventure 2 */
        "MK-51052",  /* Skies of Arcadia */
        "T17716N",   /* Grandia II */
    };
    if(!product || !memchr(product,0,11u)) return false;
    while(*product==' ') ++product;
    size_t length=strlen(product);
    while(length && product[length-1u]==' ') --length;
    for(size_t i=0;i<sizeof(games)/sizeof(games[0]);i++) {
        size_t at=0;
        while(at<length) { /* as a game card's key: letter case does not count */
            char c=product[at];
            if(c>='a' && c<='z') c=(char)(c-'a'+'A');
            if(c!=games[i][at]) break; /* also at the shorter name's end */
            ++at;
        }
        if(length && at==length && !games[i][at]) return true;
    }
    return false;
}
#endif
