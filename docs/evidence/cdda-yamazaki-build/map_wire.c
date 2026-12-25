/* SPDX-License-Identifier: GPL-3.0-only */
/* Check 7 (docs/cdda-yamazaki-study.md 7.4): a 99-track disc shaped as Yamazaki's, in 99 + EXTRA pieces on the card, through
 * the production wire code of src/core/retail_image.c. ../cdda-track-map/step0_wire.c's layout (synthetic LBAs, no
 * disc data), for the 224-slot map the tree has, and with every slot and every piece read back.
 * ENCODE (K-UI's switches): encode at 160 and at the capacity K-UI reads from the packaged reader file (argv[3]).
 * DECODE (reader Y's stage switches): decode, compare every slot with the layout, and read the first and last sector
 * of every track and both sides of every join between two pieces, from a card whose blocks name themselves.
 * usage: encode EXTRA WIRE READER.kui ; decode EXTRA WIRE */
#include "kui/retail_image.h"
#include "kui/native_map_capacity.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const char *kui_game_result_name(enum kui_game_result r) { return r == KUI_GAME_OK ? "OK" : "refused"; }
struct span { uint32_t start, end, control, first, count; };
struct piece { uint32_t file_block, card_lba, blocks; };
static struct span spans[99];
static struct piece pieces[256];     /* by slot number */
static unsigned layout(unsigned extra) {
    unsigned n[99], used = 99; uint32_t card = 100000;
    for(unsigned i = 0; i < 99; ++i) {
        uint32_t s = i == 0 ? 0 : i == 1 ? 450 : i == 2 ? 45000 : i == 98 ? 345300 : 60150 + (i - 3) * 3000;
        uint32_t e = i == 0 ? 300 : i == 1 ? 1000 : i == 2 ? 60000 : i == 98 ? 549150 : s + 2850;
        spans[i] = (struct span){s, e, i == 0 || i == 2 || i == 98 ? 4 : 0, 0, 0}; n[i] = 1;
    }
    for(unsigned k = 0; k < extra; ++k) n[3 + k % 95]++;
    for(unsigned i = 0; i < 99; ++i) {
        uint32_t blocks = ((spans[i].end - spans[i].start) * 2352u + 511u) / 512u, done = 0;
        spans[i].first = used; spans[i].count = n[i];
        for(unsigned p = 0; p < n[i]; ++p) {
            uint32_t take = p + 1 == n[i] ? blocks - done : blocks / n[i];
            assert(used < 256); pieces[used++] = (struct piece){done, card, take}; card += take + 64u; done += take;
        }
    }
    return used;
}
#ifdef MAP_ENCODE
int main(int argc, char **argv) {
    assert(argc == 4);
    static uint8_t file[1 << 20], wire[KUI_RETAIL_IMAGE_WIRE_BYTES];
    FILE *f = fopen(argv[3], "rb"); assert(f); size_t n = fread(file, 1, sizeof(file), f); fclose(f); assert(n > 64);
    const unsigned slots = kui_native_map_capacity(file + 64, n - 64), used = layout((unsigned)atoi(argv[1]));
    static struct kui_retail_manifest m;
    m.card_sectors = UINT64_C(62521344); m.partition_start = 8192; m.partition_end = m.card_sectors;
    m.track_count = 99; m.extent_count = used - 99; m.session_lba = 45000; m.boot_lba = 45016; m.boot_bytes = 911140;
    m.storage_transport = KUI_STORAGE_SCI; m.reader = KUI_RETAIL_READER_ASYNC; m.flags = KUI_RETAIL_IMAGE_BOOT_CRC;
    strcpy(m.title, "99 TRACKS"); strcpy(m.bootfile, "1ST_READ.BIN");
    for(unsigned i = 0; i < 99; ++i) m.slots[i].track = (struct kui_retail_track){.start_lba = spans[i].start,
        .end_lba = spans[i].end, .first_extent = (uint16_t)spans[i].first, .extent_count = (uint8_t)spans[i].count,
        .control = (uint8_t)spans[i].control};
    for(unsigned i = 99; i < used; ++i) m.slots[i].extent =
        (struct kui_retail_extent){pieces[i].file_block, pieces[i].card_lba, pieces[i].blocks};
    enum kui_game_result a = kui_retail_manifest_encode_capacity(&m, wire, 160u);
    enum kui_game_result b = kui_retail_manifest_encode_capacity(&m, wire, slots);
    printf("K-UI: the file's map has %u slots; 99 tracks + %u pieces = %u; encode at 160: %s; at %u: %s\n", slots, used - 99,
        used, kui_game_result_name(a), slots, kui_game_result_name(b));
    if(b != KUI_GAME_OK) return 3;
    f = fopen(argv[2], "wb"); assert(f && fwrite(wire, 1, sizeof(wire), f) == sizeof(wire) && !fclose(f));
    return 0;
}
#else
static int card(void *context, uint32_t lba, uint8_t out[512]) {
    ++*(unsigned *)context;
    for(unsigned i = 0; i < 128; ++i) { uint32_t v = lba * 128u + i; memcpy(out + 4 * i, &v, 4); }
    return 0;
}
/* Byte B of track I's file, by the layout alone. */
static uint8_t expected(unsigned i, uint32_t b) {
    for(unsigned p = spans[i].first; p < spans[i].first + spans[i].count; ++p)
        if(b / 512u >= pieces[p].file_block && b / 512u - pieces[p].file_block < pieces[p].blocks) {
            uint32_t v = (pieces[p].card_lba + b / 512u - pieces[p].file_block) * 128u + b % 512u / 4u;
            return (uint8_t)(v >> 8 * (b % 4u));
        }
    assert(0); return 0;
}
int main(int argc, char **argv) {
    assert(argc == 3);
    static uint8_t wire[KUI_RETAIL_IMAGE_WIRE_BYTES], raw[2352];
    FILE *f = fopen(argv[2], "rb"); assert(f && fread(wire, 1, sizeof(wire), f) == sizeof(wire)); fclose(f);
    const unsigned used = layout((unsigned)atoi(argv[1]));
    static struct kui_retail_manifest m; static struct kui_retail_image image;
    enum kui_game_result d = kui_retail_manifest_decode(wire, &m);
    printf("reader (map of %u slots): decode %s", (unsigned)KUI_RETAIL_MANIFEST_SLOTS, kui_game_result_name(d));
    if(d != KUI_GAME_OK) { puts(""); return 0; }
    assert(m.track_count == 99 && m.extent_count == used - 99);
    for(unsigned i = 0; i < 99; ++i) {
        const struct kui_retail_track *t = &m.slots[i].track;
        assert(t->start_lba == spans[i].start && t->end_lba == spans[i].end && t->extent_count == spans[i].count &&
            kui_retail_track_first_extent(t) == spans[i].first && kui_retail_track_control(t) == spans[i].control);
    }
    for(unsigned i = 99; i < used; ++i) assert(!memcmp(&m.slots[i].extent, &pieces[i], 12));
    unsigned blocks = 0, sectors = 0, high = 0;
    assert(kui_retail_image_init(&image, &m, card, &blocks) == KUI_GAME_OK);
    for(unsigned i = 0; i < 99; ++i) for(unsigned p = 0; p <= spans[i].count; ++p) {
        /* p 0: the first sector; the last p: the last sector; between: the sector over the join of pieces p-1 and p. */
        uint32_t rel = p == spans[i].count ? spans[i].end - spans[i].start - 1u :
            pieces[spans[i].first + p].file_block * 512u / 2352u;
        for(unsigned k = 0; k < (p && p < spans[i].count ? 2u : 1u); ++k, ++rel) {
            assert(kui_retail_image_read(&image, spans[i].start + rel, 1u, KUI_GAME_SECTOR_RAW, raw, sizeof(raw)) == KUI_GAME_OK);
            for(unsigned b = 0; b < 2352u; ++b) assert(raw[b] == expected(i, rel * 2352u + b));
            ++sectors;
        }
    }
    for(unsigned i = 160; i < used; ++i) ++high;
    printf("; %u slots equal the layout, %u of them past slot 159; %u sectors read right\n", used, high, sectors);
    return 0;
}
#endif
