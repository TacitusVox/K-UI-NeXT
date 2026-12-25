#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Does K-UI's stand-alone reader take these programs? It asks for one thing: the SDK's serial-card interrupt family
# (src/apps/games_native_cache.inc, native_cache_standalone()). This runs that search on the owner's programs in place.
#   serial_family.sh TREE SCRATCH PROGRAM...
set -euo pipefail
tree=$1 out=$2; shift 2
mkdir -p "$out"
cat > "$out/serial_family.c" <<'C'
#include "kui/native_sdk_sci_family.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "rb");
        uint8_t *b = malloc(1u << 24);
        struct kui_native_sdk_sci_family family;
        if (!f || !b) return 1;
        size_t n = fread(b, 1, 1u << 24, f);
        fclose(f);
        printf("%zu bytes: families found %d\n", n, kui_native_sdk_sci_family_find(b, n, 0x8c010000u, &family));
        free(b);
    }
    return 0;
}
C
hash=$(grep -l "^void kui_sha256_init" "$tree"/src/*/*.c | head -1)
cc -std=c11 -O1 -ffunction-sections -Wl,--gc-sections -I"$tree/include" -o "$out/serial_family" \
    "$out/serial_family.c" "$tree/src/core/native_sdk_sci_family.c" "$hash"
"$out/serial_family" "$@"
