/* SPDX-License-Identifier: GPL-3.0-only */
/* The track map over 80 tracks (docs/cdda-track-map-spec.md), step 0 part 2: a disc shaped as
 * Yamazaki's (99 tracks: low-density data and audio, high-density data at 45000, 95 audio tracks,
 * a last data track; synthetic LBAs, no game data) is mapped with one card extent per track file
 * plus EXTRA pieces, then passed through the production wire code of src/core/retail_image.c.
 * Built twice by step0_wire.sh:
 *   ENCODE (K-UI's flags): kui_retail_manifest_encode_capacity at 160 and at the wide capacity;
 *     writes the wide wire to argv[2].
 *   DECODE (the reader stage's flags, with or without the wide switch): decode, validate, and a
 *     raw read check of the last audio track's last sector.
 * usage: step0_wire-encode EXTRA WIRE ; step0_wire-decode WIRE */
#include "kui/retail_image.h"
#include "kui/native_map_capacity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The names of src/core/game_image.c, here so that file (and its image readers) need not be linked. */
const char *kui_game_result_name(enum kui_game_result r) {
    static const char *const names[] = {"OK", "Invalid image request", "Malformed image descriptor",
        "Unsupported image layout", "Track file missing", "Image read failed", "Cancelled",
        "Invalid track length", "Overlapping or aliased tracks", "Outside image bounds",
        "Unmapped disc gap", "Audio is not sector data", "Invalid or unsupported data sector"};
    return (unsigned)r < sizeof(names) / sizeof(names[0]) ? names[r] : "Unknown image error";
}

#ifdef STEP0_ENCODE
static void track(struct kui_retail_manifest *m, unsigned i, uint32_t start, uint32_t end, unsigned control) {
    m->slots[i].track = (struct kui_retail_track){start, end, 0, 0, (uint8_t)control};
}
int main(int argc, char **argv) {
    if(argc != 3) return 2;
    const unsigned extra = (unsigned)atoi(argv[1]);
    static struct kui_retail_manifest m;
    memset(&m, 0, sizeof(m));
    m.card_sectors = UINT64_C(62521344); m.partition_start = 8192; m.partition_end = m.card_sectors;
    m.track_count = 99; m.session_lba = 45000; m.boot_lba = 45016; m.boot_bytes = 911140;
    m.storage_transport = KUI_STORAGE_SCI; m.reader = KUI_RETAIL_READER_ASYNC;
    m.flags = KUI_RETAIL_IMAGE_BOOT_CRC;
    strcpy(m.title, "STEP0 99 TRACKS"); strcpy(m.bootfile, "1ST_READ.BIN");
    track(&m, 0, 0, 300, 4); track(&m, 1, 450, 1000, 0); track(&m, 2, 45000, 60000, 4);
    for(unsigned i = 3; i < 98; ++i) track(&m, i, 60150 + (i - 3) * 3000, 60150 + (i - 3) * 3000 + 2850, 0);
    track(&m, 98, 345300, 549150, 4);
    /* Extents: one per file, then EXTRA more pieces taken from the audio files in turn. */
    unsigned pieces[99];
    for(unsigned i = 0; i < 99; ++i) pieces[i] = 1;
    for(unsigned k = 0; k < extra; ++k) pieces[3 + k % 95]++;
    uint32_t card = 100000, used = 99;
    for(unsigned i = 0; i < 99; ++i) {
        struct kui_retail_track *t = &m.slots[i].track;
        uint32_t blocks = ((t->end_lba - t->start_lba) * 2352u + 511u) / 512u, done = 0;
        if(used >= 256u) { printf("encode: more than 256 slots; the slot index cannot name them\n"); return 0; }
        t->first_extent = (uint16_t)used; t->extent_count = (uint8_t)pieces[i];
        for(unsigned p = 0; p < pieces[i]; ++p) {
            uint32_t n = p + 1 == pieces[i] ? blocks - done : blocks / pieces[i];
            if(used >= KUI_RETAIL_MANIFEST_SLOTS) { printf("encode: more than %u slots\n", KUI_RETAIL_MANIFEST_SLOTS); return 0; }
            m.slots[used++].extent = (struct kui_retail_extent){done, card, n};
            card += n + 64u; done += n;   /* a gap: each piece is its own extent */
        }
    }
    m.extent_count = used - 99;
    static uint8_t wire[KUI_RETAIL_IMAGE_WIRE_BYTES];
    enum kui_game_result r160 = kui_retail_manifest_encode_capacity(&m, wire, 160u);
    enum kui_game_result rwide = kui_retail_manifest_encode_capacity(&m, wire, KUI_NATIVE_MAP_WIDE_SLOTS);
    printf("encode: 99 tracks, %u extents, %u slots; capacity 160: %s; capacity %u: %s\n",
        (unsigned)m.extent_count, (unsigned)used, kui_game_result_name(r160),
        (unsigned)KUI_NATIVE_MAP_WIDE_SLOTS, kui_game_result_name(rwide));
    FILE *f = fopen(argv[2], "wb");
    if(!f || fwrite(wire, 1, sizeof(wire), f) != sizeof(wire) || fclose(f)) return 1;
    return rwide == KUI_GAME_OK ? 0 : 3;
}
#else
int main(int argc, char **argv) {
    if(argc != 2) return 2;
    static uint8_t wire[KUI_RETAIL_IMAGE_WIRE_BYTES];
    FILE *f = fopen(argv[1], "rb");
    if(!f || fread(wire, 1, sizeof(wire), f) != sizeof(wire)) return 1;
    fclose(f);
    static struct kui_retail_manifest m;
    enum kui_game_result d = kui_retail_manifest_decode(wire, &m);
    printf("decode (reader map %u slots, record size %u bytes): %s", (unsigned)KUI_RETAIL_MANIFEST_SLOTS,
        (unsigned)sizeof(m), kui_game_result_name(d));
    if(d == KUI_GAME_OK) {
        enum kui_game_result v = kui_retail_manifest_validate(&m);
        enum kui_game_result c = kui_retail_image_check(&m, m.slots[96].track.end_lba - 1u, 1u, KUI_GAME_SECTOR_RAW);
        printf("; validate: %s; last audio track's last sector: %s; %u tracks, %u extents",
            kui_game_result_name(v), kui_game_result_name(c), (unsigned)m.track_count, (unsigned)m.extent_count);
    }
    printf("\n");
    return 0;
}
#endif
