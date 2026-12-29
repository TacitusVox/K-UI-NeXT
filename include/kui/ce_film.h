/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_CE_FILM_H
#define KUI_CE_FILM_H
/* The RAM movie test (KUI_CE_FILM=1, docs/wince-ram-movie-test.md): one disc,
 * Maximum Pool (US), whose four opening movies lie one after another. The
 * game's first read of a movie waits until the whole movie is in RAM; every
 * read of it then comes from there and the card rests. Not a feature: the
 * table is this disc's, and the stage gives the RAM to no other. */
#define KUI_CE_FILM_DISC "T11010N   V1.004" /* IP.BIN +0x40 */
/* Each movie's first sector, and the sector after the last movie. */
#ifdef KUI_RETAIL_ASYNC_TEST /* the host suite's disc (tests/test_retail_async_ce.c) */
#define KUI_CE_FILM_AT {45000u,45040u,45130u,45131u,45200u}
#else
#define KUI_CE_FILM_AT {533848u,536037u,538164u,539599u,541034u}
#endif
#define KUI_CE_FILM_MOVIES 4u
/* The longest, 2,189 sectors of 2,048 bytes, in whole 64 KiB; directly below
 * the measuring record, so its address is the record's less this. */
#define KUI_CE_FILM_BYTES 0x450000u
#define KUI_CE_FILM_SEED_FLAG 16u /* the session's flags: that RAM is reserved */
#endif
