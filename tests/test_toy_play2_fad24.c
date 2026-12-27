/* SPDX-License-Identifier: GPL-3.0-only */
/* A play by addresses whose two words come from the table of contents as they stand, with the track's type above the low
 * 24 bits (docs/cdda-unknown-sound-driver-study.md 2.4, 4.3): Guilty Gear X's fight and ending music. The real disc service
 * and the real player answer, through tests/test_toy_cdda_drive.c. With KUI_TOY_PLAY2_FAD24=1 each plays its own track,
 * without it none does; the same words without the type play either way, and a word past the disc never does.
 * usage: test [TRACKS] (TRACKS: a real disc's, one line per track, "start_lba end_lba control"; else a made-up disc's) */
#define main kui_drive_test_main
#include "test_toy_cdda_drive.c"
#undef main

#define TOC (BEGIN + 0x4000u)
#ifndef KUI_TOY_PLAY2_FAD24
#define KUI_TOY_PLAY2_FAD24 0
#endif
static union kui_retail_slot disc[99];
static void begin(unsigned n) {
    const struct kui_gd_ops ops = {bank[0], map, range, reader};
    fresh();
    twin_on = false;
    CHECK(kui_retail_gd_init(&R.shared.service, disc, n, &ops, UINT32_C(0x8c008000), UINT32_C(0x8d000000)) == 0);
}
static bool plays(uint32_t from, uint32_t to, unsigned t) {
    finish(request(KUI_RETAIL_GD_PLAY2, from, to, t & 1u ? 0u : 15u, 0u));
    if(kui_toy_cdda_drive.state != KUI_TOY_CDDA_PLAYING)return false;
    CHECK(kui_toy_cdda_drive.first == disc[t - 1u].track.start_lba && kui_toy_cdda_drive.end >= disc[t - 1u].track.end_lba);
    return true;
}
int main(int argc, char **argv) {
    unsigned n = 0, a, b, c;
    FILE *f = argc == 2 ? fopen(argv[1], "r") : NULL;
    while(f && n < 99u && fscanf(f, "%u %u %u", &a, &b, &c) == 3) {
        disc[n].track.start_lba = a; disc[n].track.end_lba = b; disc[n].track.control = (uint8_t)c; ++n;
    }
    if(f)fclose(f);
    else for(uint32_t at = 45000u; n < 12u; ++n, at += 9000u) {
        disc[n].track.start_lba = n == 0u ? 0u : n == 1u ? 600u : at;
        disc[n].track.end_lba = n == 0u ? 450u : n == 1u ? 1500u : at + 8850u;
        disc[n].track.control = n == 1u || (n > 2u && n < 11u) ? 0u : 4u;
    }
    CHECK(n > 5u);
    begin(n);
    finish(request(KUI_GD_GETTOC2, 1u, TOC, 0u, 0u));
    uint32_t toc[99];
    for(unsigned t = 0; t < n; ++t)toc[t] = get(0, TOC + t * 4u);
    unsigned asked = 0, typed = 0, bare = 0;
    for(unsigned t = 4u; t < n; ++t) {
        if(disc[t - 1u].track.control & 4u)continue;
        const uint32_t from = toc[t - 1u], to = toc[t];
        CHECK(from >> 24);
        ++asked;
        begin(n);
        typed += plays(from, to, t);
        begin(n);
        bare += plays(from & 0xffffffu, to & 0xffffffu, t);
    }
    begin(n);
    CHECK(!plays(UINT32_C(0x01fff000), UINT32_C(0x01fff800), 4u));
    CHECK(asked && bare == asked && typed == (KUI_TOY_PLAY2_FAD24 ? asked : 0u));
    printf("play by addresses, low 24 bits %s: %u of %u plays with the type byte, %u without it\n",
           KUI_TOY_PLAY2_FAD24 ? "alone" : "not picked out", typed, asked, bare);
    return 0;
}
