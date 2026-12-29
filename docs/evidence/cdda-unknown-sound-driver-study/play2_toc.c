/* SPDX-License-Identifier: GPL-3.0-only */
/* Guilty Gear X's fight music and ending music as the disc calls they are: the table of contents is read with command 19,
 * and two of its words go to command 21 as they stand, with the track's type in the top byte (8c074634 and 8c07aa40).
 * The real disc service and the real player answer, through the repository's own test of them (tests/test_toy_cdda_drive.c).
 * usage: play2_toc TRACKS      (TRACKS: one line per track, "start_lba end_lba control", from play2_toc.sh) */
#define main kui_drive_test_main
#include "test_toy_cdda_drive.c"
#undef main

#define TOC (BEGIN + 0x4000u)
static union kui_retail_slot disc[99];

int main(int argc, char **argv) {
    FILE *f = argc == 2 ? fopen(argv[1], "r") : NULL;
    if(!f) return 2;
    unsigned n = 0, a, b, c;
    while(n < 99u && fscanf(f, "%u %u %u", &a, &b, &c) == 3) {
        disc[n].track.start_lba = a; disc[n].track.end_lba = b; disc[n].track.control = (uint8_t)c; ++n;
    }
    fclose(f);
    fresh();
    twin_on = false;
    const struct kui_gd_ops ops = {bank[0], map, range, reader};
    CHECK(kui_retail_gd_init(&R.shared.service, disc, n, &ops, UINT32_C(0x8c008000), UINT32_C(0x8d000000)) == 0);
    finish(request(KUI_GD_GETTOC2, 1u, TOC, 0u, 0u));
    printf("tracks %u, first and last word of the table: %08x %08x\n", n, get(0, TOC + 3u * 4u), get(0, TOC + (n - 1u) * 4u));
    unsigned accepted[2] = {0, 0}, asked = 0, exact = 0;
    for(unsigned way = 0; way < 2u; ++way) {
        asked = 0;
        for(unsigned t = 4u; t <= 23u; ++t) {
            uint32_t from = get(0, TOC + (t - 1u) * 4u), to = get(0, TOC + t * 4u);
            if(way) { from &= 0xffffffu; to &= 0xffffffu; }
            finish(request(KUI_RETAIL_GD_PLAY2, from, to, t == 23u ? 0u : 15u, 0u));
            ++asked;
            const bool on = kui_toy_cdda_drive.state == KUI_TOY_CDDA_PLAYING;
            accepted[way] += on;
            /* The track as the disc has it: from its first sector to its last, as command 20 would play it. */
            if(on && kui_toy_cdda_drive.first == disc[t - 1u].track.start_lba &&
               kui_toy_cdda_drive.end >= disc[t - 1u].track.end_lba) ++exact;
        }
    }
    printf("as the game asks (the type byte left on): %u of %u plays accepted\n", accepted[0], asked);
    printf("with the low 24 bits alone:               %u of %u plays accepted, %u at the track's own bounds\n",
           accepted[1], asked, exact);
    return 0;
}
