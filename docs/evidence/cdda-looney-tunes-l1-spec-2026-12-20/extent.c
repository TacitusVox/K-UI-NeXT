/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-looney-tunes-l1-spec.md: the executable extent the CD music
 * reader's stage takes for a program (kui_vmu_native_program_extent, which
 * sets exec_bytes before the memory-fit row is applied at the handoff).
 * Prints sizes only. Build from the repository root:
 *   cc -std=c11 -O1 -w -Iinclude extent.c src/core/vmu_native_program.c \
 *      src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
 *      src/core/native_scan_index.c src/core/hash.c src/core/data.c -o extent */
#include <stdio.h>
#include "kui/vmu_native_program.h"
int main(int argc, char **argv) {
    static unsigned char b[0xc00000];
    if (argc != 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 2;
    size_t n = fread(b, 1, sizeof b, f), out = 0;
    fclose(f);
    int ok = kui_vmu_native_program_extent(b, n, 0x8c010000u, &out);
    printf("file bytes %zu; extent %s; program bytes %zu\n", n, ok ? "found" : "refused", out);
    return 0;
}
