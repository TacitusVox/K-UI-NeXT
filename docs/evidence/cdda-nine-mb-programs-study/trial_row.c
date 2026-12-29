/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's own reading of each disc's boot sector (src/core/game_metadata.c) and the reader file its trial table
 * (src/apps/games_cdda_trials.inc, with trial.patch) then gives the disc. Prints the names, no other disc data.
 * Built by rerun.sh in the trial tree. usage: trial_row [1ST_READ.BIN IP.BIN]... */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "kui/game_metadata.h"
#include "kui/runtime.h"
#include "apps/games_cdda_trials.inc"
int main(int c, char **v) {
    assert(c > 2 && c % 2);
    for (int i = 1; i < c; i += 2) {
        FILE *f = fopen(v[i], "rb"); assert(f); fseek(f, 0, SEEK_END); const long n = ftell(f); rewind(f);
        uint8_t *b = malloc((size_t)n), ip[256]; assert(b && fread(b, 1, (size_t)n, f) == (size_t)n); fclose(f);
        f = fopen(v[i + 1], "rb"); assert(f && fread(ip, 1, sizeof(ip), f) == sizeof(ip)); fclose(f);
        struct kui_game_metadata m; assert(kui_game_metadata_ip(ip, &m) && m.native_gd);
        const struct cdda_trial *t = cdda_trial_find(&m);
        assert(t && t->bytes == (uint32_t)n && t->crc == (uint32_t)crc32(0, b, (uInt)n));
        printf("\"%s\" %s %s: %s, by its size and CRC-32 too\n", m.product, m.version, m.region, t->reader->path);
        free(b);
    }
    return 0;
}
