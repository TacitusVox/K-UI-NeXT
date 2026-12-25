#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host only. The gate and session see simulated cards, never a live volume.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-gate.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Iinclude -I.deps/fatfs/source -Itests/stubs -Isrc/dreamcast \
    -Ifirmware/kui-wifi/components/kwlink/include -Isrc/loader -Isrc/experimental/sci2 \
    -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_WINDOW_TEST=1 \
    tests/test_sci2_network_gate.c src/dreamcast/sci2_gate.c src/dreamcast/sci2_session.c \
    src/dreamcast/storage_session.c src/core/data.c src/core/diskio.c -o "$build/gate"
"$build/gate"

# Count real original SCI adapter entries, independently of driver selection.
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Itests/storage_stubs -Itests/stubs -Itests/apps_stubs -Iinclude -I.deps/fatfs/source \
    -Ifirmware/kui-wifi/components/kwlink/include \
    -DKUI_VMU_GAME_CARDS=1 -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 \
    src/dreamcast/sd_gui.c src/core/storage_error.c src/core/storage_policy.c \
    tests/test_sci_audit.c -o "$build/audit"
"$build/audit"

# Exercise the music-side exclusion and capture counters with bundled ADPCM and custom Ogg.
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Iinclude -I.deps/fatfs/source -Itests/music_stubs -Itests/stubs -Isrc/dreamcast \
    -Ifirmware/kui-wifi/components/kwlink/include \
    -DKUI_MUSIC_ALLOC_TEST=1 -DKUI_ON_CONSOLE=1 -DKUI_SCI2_STORAGE_GUI=1 \
    src/apps/music.c src/core/data.c src/apps/wav.c src/apps/music_ogg.c tests/test_music.c \
    -Wl,--wrap=malloc,--wrap=free -lm -o "$build/music"
"$build/music"
