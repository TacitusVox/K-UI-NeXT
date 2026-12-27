/* SPDX-License-Identifier: GPL-3.0-only */
/* Boot disc 5's way to its K-UI folder over the data track of a built disc
 * (tests/test_rebuild_boot_v3.py): the names in the root folder, both lists,
 * every file of both copies.   test_boot5_disc TRACK START */
#include "../src/bootdisc/pack.h"
#include "../src/bootmeasure/boot_measure.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static FILE *track;
static uint32_t start, places[2];
static bool sectors(void *ctx, uint32_t fad, unsigned count, void *out) {
    (void)ctx;
    assert(count <= KUI_PACK_RUN);
    return fad >= start + 150u && !fseek(track, (long)(fad - 150u - start) * 2048L, SEEK_SET) && fread(out, 2048u, count, track) == count;
}
static bool folder(void *ctx, unsigned copy, uint32_t sector, unsigned count, void *out) {
    return sectors(ctx, places[copy] + sector, count, out);
}
int main(int argc, char **argv) {
    static uint8_t work[2u * KUI_MEASURE_STAGE_BYTES], piece[KUI_PACK_RUN * KUI_PACK_SECTOR];
    static struct kui_boot_copies table;
    static struct kui_pack pack;
    uint32_t bytes[2];
    assert(argc == 3 && (track = fopen(argv[1], "rb")));
    start = (uint32_t)atoi(argv[2]);
    const char *problem = kui_measure_find_table(sectors, NULL, start + 150u, work, &table);
    for(unsigned i = 0; i < 2 && !problem; i++)
        problem = kui_measure_find_file(sectors, NULL, start + 150u, work, i ? "KUIPAD2.BIN" : "KUIPAD1.BIN", &places[i], &bytes[i]);
    if(!problem) assert(bytes[0] == 64u << 20 && bytes[1] == bytes[0]);
    if(!problem) problem = kui_pack_open(&pack, folder, NULL, NULL, 2u, bytes[0]);
    if(problem) { puts(problem); return 1; }
    for(unsigned copy = 0; copy < 2; copy++)
        for(uint32_t i = 0; i < pack.info.files; i++)
            assert(kui_pack_file(&pack, &pack.entries[i], copy, NULL, NULL, piece, sizeof(piece)) == KUI_PACK_OK);
    printf("%s %u\n", pack.info.build, (unsigned)pack.info.files);
    kui_pack_close(&pack);
    fclose(track);
    return 0;
}
