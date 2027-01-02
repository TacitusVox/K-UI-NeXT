#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The exit check's host tests in each build state of the exit rules
# (docs/cdda-group-b-exit-study.md, "Round 1's spec"):
#   off    neither condition: every other module's build
#   forms  KUI_NATIVE_EXIT_RULE_FORMS: the CD music reader's stage and worker
#   rules  the forms and KUI_NATIVE_EXIT_RULES: K-UI's launch check
#   layout the rules and KUI_NATIVE_LAYOUT_RULES: K-UI's layout rules
#          (docs/cdda-groups-c-d-study.md, Round D-1)
#   heap   the layout rules and KUI_NATIVE_HEAP_V201: K-UI's syMalloc2.01
#          rule (docs/cdda-e1-allocator-spec.md)
#   early  the heap rule and KUI_NATIVE_EARLY_SDK with its discovery: K-UI's
#          pd 1.09 controller (docs/cdda-early-sdk-spec.md); the launch
#          check's test sets the admission value itself
#   pd107  pd 1.09's state and KUI_NATIVE_PD107 with its discovery: K-UI's
#          pd 1.07 driver, syMalloc 1.01 and exit rule 21
#          (docs/cdda-early-sdk-pd107-spec.md); the launch check's test
#          sets the admission value itself
#   ramend pd 1.07's state and KUI_NATIVE_PD107_RAM_END: the CD music
#          reader's RAM-end tolerance (docs/cdda-early-sdk-pd107-round-3-spec.md
#          3.3); the launch check's test sets the withdraw value itself
#   zerotail the RAM-end state and KUI_NATIVE_ZERO_TAIL: the zero tail's check
#          (docs/cdda-f1-later-round-1-spec.md 3.3), the CD music reader's
#          stage and K-UI's rows; the launch check's test sets the withdraw
#          value itself
#   call   the zero tail's state and KUI_NATIVE_HEAP_RESTART_CALL: K-UI's
#          call rows and their launch check (docs/cdda-f1-later-round-2-spec.md
#          3.2 to 3.4); the launch check's test sets the withdraw value itself
#   form2  the call state and KUI_NATIVE_EARLY_P2_FORM2: the second start-up
#          form (docs/cdda-f1-later-round-1b-spec.md 3.2 to 3.4); its own
#          test runs in every state, and with KUI_TEST_V8_J, KUI_TEST_V8_PAL,
#          KUI_TEST_V8_US, KUI_TEST_MDK2_PAL and KUI_TEST_MDK2_US (paths to
#          the originals' 1ST_READ.BIN) on the originals as well
#   late   the form2 state and KUI_NATIVE_LATE_ROUTE: the late route bind
#          (docs/cdda-f1-later-round-3-spec.md 3.2 to 3.5); the late rule's
#          test runs in it, and with KUI_TEST_LATE_425, KUI_TEST_LATE_1284,
#          KUI_TEST_LATE_1285, KUI_TEST_LATE_206 and KUI_TEST_LATE_207 (paths
#          to the originals' 1ST_READ.BIN) on the originals as well
#   disccheck the late state and KUI_NATIVE_DISC_CHECK_PASS: the CD music
#          reader's exit predicate (docs/cdda-disc-check-a1-spec.md 3.2, 5);
#          every test the late state runs, it runs
#   marks  the late state and KUI_NATIVE_ZERO_TAIL_MARKS: K-UI's zero-tail
#          prefix SHA-256 from the whole-file pass's marks (S2,
#          docs/cdda-s2-prefix-sha-spec.md 6); every test the late state runs,
#          it runs, and the start-row test with KUI_TEST_LATE_206 and
#          KUI_TEST_LATE_207 passes the two Dave Mirra rows with marks
#   store  the marks state with S3 repeat records (GUI only)
#   direct the disccheck state and KUI_NATIVE_HEAP_RESTART_DIRECT: the
#          DIRECT32 heap restarts (docs/cdda-f1-later-round-2b-spec.md 3.2 to
#          3.6); every test the disccheck state runs, it runs
#   entry  the direct state and KUI_NATIVE_ENTRY_ROOT: K-UI's layout rule D9
#          and the Re-Volt rows (docs/cdda-group-e-round-1-spec.md 3.2 to
#          3.5); every test the direct state runs, it runs
#   hook   the entry state and KUI_NATIVE_HOOK_ENTRY_ROOT: K-UI's layout rule
#          D13 (docs/cdda-looney-tunes-round-a-spec.md 2.2); every test the
#          entry state runs, it runs
#   zerobss the hook state and KUI_NATIVE_CRT_ZERO_BSS: K-UI's exit widening
#          E2 (docs/cdda-looney-tunes-round-a-spec.md 2.3); every test the
#          hook state runs, it runs
#   pd202  the zerobss state and KUI_NATIVE_PD202 with its discovery: K-UI's
#          pd 2.02 driver, layout and row (docs/cdda-cleopatra-study.md 4.4)
#   hydro  the pd202 state and KUI_NATIVE_HYDRO_US: Hydro Thunder (US)'s row
#          and pd 1.09's second root form
#          (docs/cdda-sound-memory-games-study.md 8.5); every test the pd202
#          state runs, it runs
#   earlyrows the pd202 state and KUI_NATIVE_EARLY_ROWS: K-UI's layout rules
#          for single programs (docs/cdda-hidden-start-study.md 7.5); every
#          test the pd202 state runs, it runs. With KUI_MARIONETTE_STARTUP
#          and KUI_SEVENTH_CROSS_STARTUP (the paths to the originals'
#          1ST_READ.BIN) the layout-rule test reads them in this state, and
#          in the pd202 state, which refuses them
#   pool   the pd202 state and KUI_NATIVE_POOL_BUFFERS: K-UI's rows for
#          4 Wheel Thunder (docs/cdda-4-wheel-thunder-study.md, section 5);
#          every test the pd202 state runs, it runs
#   swap   the pool state and KUI_NATIVE_SWAP_ROOT: K-UI's layout rule D19
#          for Speed Devils Online (docs/cdda-speed-devils-online-study.md,
#          9.3); every test the pool state runs, it runs
#   kui    the swap state with hydro's and earlyrows' switches and round B2's
#          (KUI_NATIVE_B2_ARENA, docs/cdda-b2-build.md) and Mortal Kombat
#          Gold's (KUI_NATIVE_MK_GOLD, docs/cdda-mk-gold-study.md) and Sydney
#          2000's (KUI_NATIVE_EXIT_LEFTOVER) as well:
#          every row and layout rule at once, as K-UI's own build has them
# Usage: tests/run_native_exit_rules.sh [BUILD_DIR]
set -eu
cd "$(dirname "$0")/.."
build=${1:-build/native-exit-rules}
cc=${CC:-cc}
mkdir -p "$build"
base="-std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie"
passive="$base -ffunction-sections -fdata-sections -Iinclude -Isrc/loader"
cache="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c
 src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c
 src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c
 src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c"
export ASAN_OPTIONS=detect_leaks=0
for state in off forms rules layout heap early pd107 ramend zerotail call form2 late disccheck marks store direct entry hook zerobss pd202 hydro earlyrows pool swap kui; do
    case $state in
    off) flags= ;;
    forms) flags=-DKUI_NATIVE_EXIT_RULE_FORMS=1 ;;
    rules) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1" ;;
    layout) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1" ;;
    heap) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1" ;;
    early) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1" ;;
    pd107) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1" ;;
    ramend) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1" ;;
    zerotail) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1" ;;
    call) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1" ;;
    form2) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1" ;;
    late) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1" ;;
    disccheck) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1" ;;
    marks|store) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1" ;;
    direct) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1" ;;
    entry) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1
 -DKUI_NATIVE_ENTRY_ROOT=1" ;;
    hook) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1
 -DKUI_NATIVE_ENTRY_ROOT=1 -DKUI_NATIVE_HOOK_ENTRY_ROOT=1" ;;
    zerobss) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1
 -DKUI_NATIVE_ENTRY_ROOT=1 -DKUI_NATIVE_HOOK_ENTRY_ROOT=1 -DKUI_NATIVE_CRT_ZERO_BSS=1" ;;
    pd202|hydro|earlyrows|pool|swap|kui) flags="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1
 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EARLY_P2_FORM2=1
 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_DISC_CHECK_PASS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1
 -DKUI_NATIVE_ENTRY_ROOT=1 -DKUI_NATIVE_HOOK_ENTRY_ROOT=1 -DKUI_NATIVE_CRT_ZERO_BSS=1
 -DKUI_NATIVE_PD202=1 -DKUI_NATIVE_PD202_DISCOVERY=1" ;;
    esac
    case $state in hydro|kui) flags="$flags -DKUI_NATIVE_HYDRO_US=1" ;; esac
    case $state in earlyrows|kui) flags="$flags -DKUI_NATIVE_EARLY_ROWS=1" ;; esac
    if [ "$state" = store ]; then flags="$flags -DKUI_NATIVE_ZERO_TAIL_STORE=1"; fi
    case $state in pool|swap|kui) flags="$flags -DKUI_NATIVE_POOL_BUFFERS=1" ;; esac
    case $state in swap|kui) flags="$flags -DKUI_NATIVE_SWAP_ROOT=1" ;; esac
    if [ "$state" = kui ]; then flags="$flags -DKUI_NATIVE_B2_ARENA=1 -DKUI_NATIVE_MK_GOLD=1 -DKUI_NATIVE_MK_EUROPE=1 -DKUI_NATIVE_HOOPZ=1 -DKUI_NATIVE_RALLY_EUROPE=1 -DKUI_NATIVE_FISHEYES=1 -DKUI_NATIVE_EXIT_LEFTOVER=1"; fi
    # The call state is the zero tail's with the call rows, the form2 state
    # the call state's with the second start-up form, and the late state the
    # form2 state's with the late route bind: every test the zero tail's
    # state runs, they run.
    tail=0
    case $state in zerotail|call|form2|late|disccheck|marks|store|direct|entry|hook|zerobss|pd202|hydro|earlyrows|pool|swap|kui) tail=1 ;; esac
    # With the zero tail, K-UI's rows (vmu_native_heap.c) take the zero
    # tail's check and the SHA-256: each program built with them links both.
    tail_hash=;tail_check=
    if [ $tail = 1 ]; then
        tail_hash=src/core/hash.c
        tail_check="src/core/vmu_native_program.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c"
    fi
    out=$build/$state
    mkdir -p "$out"
    echo "== exit rules: $state =="
    $cc $passive $flags tests/test_vmu_native_exit_shape.c -o "$out/test-exit-shape"
    "$out/test-exit-shape"
    $cc $passive $flags tests/test_vmu_native_exit.c src/core/vmu_native_program.c src/core/vmu_native_heap.c \
        src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/data.c $tail_hash -o "$out/test-exit"
    "$out/test-exit"
    # The stage's pre-arm (docs/cdda-groups-b-d-after-e1-study.md, commit 2):
    # family 6, and with the forms families 19 and 20.
    $cc $passive $flags tests/test_vmu_native_crt_prearm.c src/core/vmu_native_patch.c \
        -Wl,--gc-sections -o "$out/test-crt-prearm"
    "$out/test-crt-prearm"
    # The binding's raw buffers (docs/cdda-groups-b-d-after-e1-study.md,
    # commit 7): any alignment with the forms, 4-aligned without.
    $cc $passive $flags tests/test_vmu_native_layout.c src/core/vmu_native_layout.c src/core/vmu_native_discovery.c \
        src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c \
        src/core/vmu_native_patch.c src/core/hash.c src/core/data.c -o "$out/test-layout"
    "$out/test-layout"
    $cc $passive $flags tests/test_vmu_native_early_compact.c src/core/vmu_native_exit.c \
        src/core/vmu_native_patch.c src/core/vmu_native_heap.c ${tail_hash:+src/core/vmu_native_program.c $tail_hash src/core/data.c} \
        -o "$out/test-early-compact"
    "$out/test-early-compact"
    CC="$cc $flags" python3 tests/test_vmu_native_firmware_exit.py --report "$out/firmware-exit-host.json"
    $cc $passive $flags tests/test_vmu_native_resolution_cache.c $cache src/core/hash.c src/core/data.c \
        -o "$out/test-cache"
    "$out/test-cache"
    $cc $base $flags -Wl,--wrap=kui_sha256_update -Iinclude tests/test_games_native_cache.c $cache \
        src/core/hash.c src/core/data.c -o "$out/test-games-native-cache"
    "$out/test-games-native-cache"
    $cc $base $flags -Iinclude -I.deps/fatfs/source -Ifirmware/kui-wifi/components/kwlink/include \
        tests/test_games_native_cache_hint.c $cache src/core/hash.c src/core/data.c \
        src/core/game_launch_settings.c src/core/game_ram_patches.c -o "$out/test-games-native-cache-hint"
    "$out/test-games-native-cache-hint"
    # The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.2, 3.3):
    # with the switch its cases, without it today's answers.
    $cc $passive $flags tests/test_native_early_p2_form2.c src/core/vmu_native_program.c src/core/vmu_native_layout.c \
        src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
        src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c \
        src/core/hash.c src/core/data.c -o "$out/test-early-p2-form2"
    "$out/test-early-p2-form2"
    if [ $state = late ] || [ $state = disccheck ] || [ $state = marks ] || [ $state = store ] || [ $state = direct ] ||
       [ $state = entry ] || [ $state = hook ] || [ $state = zerobss ] || [ $state = pd202 ] || [ $state = hydro ] ||
       [ $state = earlyrows ] || [ $state = pool ] ||
       [ $state = swap ] || [ $state = kui ]; then
        # The late rule, the mark and the stage's waiting route
        # (docs/cdda-f1-later-round-3-spec.md section 4) on authored images
        # of both families, and on the originals given.
        $cc $passive $flags tests/test_native_sdk_sci_late.c src/core/native_sdk_sci_family.c src/core/hash.c \
            src/core/data.c -o "$out/test-sdk-sci-late"
        set --
        for id in 425 1284 1285 206 207; do
            eval "path=\${KUI_TEST_LATE_$id:-}"
            if [ -n "$path" ]; then set -- "$@" "$id=$path"; fi
        done
        "$out/test-sdk-sci-late" "$@"
    fi
    if [ $tail = 1 ]; then
        # The zero tail's check (docs/cdda-f1-later-round-1-spec.md 3.3) on
        # its authored image: each condition broken alone refuses.
        $cc $passive $flags tests/test_vmu_native_program.c src/core/vmu_native_program.c \
            src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/data.c \
            src/core/hash.c -o "$out/test-program-zero-tail"
        "$out/test-program-zero-tail"
    fi
    if [ $state = early ] || [ $state = pd107 ] || [ $state = ramend ] || [ $tail = 1 ]; then
        # pd 1.09's discovery (docs/cdda-early-sdk-spec.md 3.3): one authored
        # driver, and each named condition broken alone refuses.
        $cc $passive $flags tests/test_vmu_native_discovery_pd109.c src/core/vmu_native_discovery.c \
            src/core/hash.c src/core/data.c -o "$out/test-discovery-pd109"
        "$out/test-discovery-pd109"
    fi
    if [ $state = pd107 ] || [ $state = ramend ] || [ $tail = 1 ]; then
        # pd 1.07's discovery (docs/cdda-early-sdk-pd107-spec.md 3.3): one
        # authored driver, and each named condition broken alone refuses.
        $cc $passive $flags tests/test_vmu_native_discovery_pd107.c src/core/vmu_native_discovery.c \
            src/core/vmu_native_discovery_pd109.c src/core/hash.c src/core/data.c -o "$out/test-discovery-pd107"
        "$out/test-discovery-pd107"
        # K-UI's syMalloc 1.01 scan and its NEG start-up (spec 3.4) on the
        # authored module, beside the record's row and tables.
        $cc $base $flags -Iinclude tests/test_vmu_native_heap_bottom_code.c $tail_check ${tail_check:+src/core/data.c} -o "$out/test-heap-v101-scan"
        "$out/test-heap-v101-scan"
    fi
    if [ $state = pd202 ] || [ $state = hydro ] || [ $state = earlyrows ] || [ $state = pool ] ||
       [ $state = swap ] || [ $state = kui ]; then
        # pd 2.02's driver and layout (docs/cdda-cleopatra-study.md 4.4), each
        # on an authored image: every word and literal changed alone refuses.
        $cc $passive $flags tests/test_vmu_native_discovery_pd202.c src/core/vmu_native_discovery.c \
            src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c \
            -o "$out/test-discovery-pd202"
        "$out/test-discovery-pd202"
        $cc $passive $flags tests/test_vmu_native_layout_pd202.c src/core/vmu_native_discovery.c \
            src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c \
            src/core/vmu_native_runtime.c src/core/vmu_native_patch.c src/core/hash.c src/core/data.c \
            -o "$out/test-layout-pd202"
        "$out/test-layout-pd202"
    fi
    if [ $state = layout ] || [ $state = heap ] || [ $state = early ] || [ $state = pd107 ] || [ $state = ramend ] ||
       [ $tail = 1 ]; then
        # K-UI's own layout file has UEFA Dream Soccer's and Sega Worldwide
        # Soccer 2000's register roots beside the rest.
        roots=;if [ $state = kui ]; then roots="-DKUI_NATIVE_EXIT_J=1 -DKUI_NATIVE_SOCCER=1"; fi
        $cc $passive $flags $roots tests/test_vmu_native_layout_rules.c src/core/vmu_native_discovery.c \
            src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/vmu_native_discovery_pd202.c \
            src/core/vmu_native_runtime.c src/core/hash.c src/core/data.c src/core/vmu_native_patch.c \
            -o "$out/test-layout-rules"
        set --
        if [ $state = pd202 ] || [ $state = earlyrows ] || [ $state = kui ]; then
            if [ -n "${KUI_MARIONETTE_STARTUP:-}" ] && [ -n "${KUI_SEVENTH_CROSS_STARTUP:-}" ]; then
                set -- "$KUI_MARIONETTE_STARTUP" "$KUI_SEVENTH_CROSS_STARTUP"
            fi
        fi
        "$out/test-layout-rules" "$@"
    fi
    if [ $state = rules ] || [ $state = layout ] || [ $state = heap ] || [ $state = early ] || [ $state = pd107 ] ||
       [ $state = ramend ] || [ $tail = 1 ]; then
        $cc $passive $flags tests/test_vmu_native_exit_rule_builder.c src/core/hash.c src/core/data.c \
            -o "$out/test-exit-rule-builder"
        "$out/test-exit-rule-builder"
        # The same, with round B1's arenas (docs/cdda-b1-build-spec.md 4): K-UI's build.
        $cc $passive $flags -DKUI_NATIVE_B1_ARENA=1 tests/test_vmu_native_exit_rule_builder.c src/core/hash.c \
            src/core/data.c -o "$out/test-exit-rule-builder-b1"
        "$out/test-exit-rule-builder-b1"
        # The reviewed start-up pool rows' check (docs/cdda-f1-pool-table.md, 7.6 check 1);
        # with the zero tail, its extent's check and hash as well.
        $cc $passive $flags tests/test_vmu_native_heap_start_row.c $tail_check src/core/data.c -o "$out/test-heap-start-row"
        "$out/test-heap-start-row"
        $cc $passive $flags tests/test_vmu_native_exit_rules.c src/core/vmu_native_program.c \
            src/core/vmu_native_heap.c src/core/vmu_native_patch.c src/core/data.c $tail_hash -o "$out/test-exit-rules"
        "$out/test-exit-rules"
        # The data-word proof (docs/cdda-data-word-proof.md): its fixtures,
        # and every existing scanner test through the unchanged calls.
        $cc $passive $flags tests/test_vmu_native_patch_islands.c src/core/vmu_native_patch.c \
            -o "$out/test-patch-islands"
        "$out/test-patch-islands"
        for test in patch patch_literal_pool patch_pool_dag; do
            $cc $passive $flags tests/test_vmu_native_$test.c src/core/vmu_native_patch.c -o "$out/test-$test"
            "$out/test-$test"
        done
        $cc $passive $flags tests/test_vmu_native_patch_mixed_pool.c \
            src/core/vmu_native_runtime.c $cache src/core/hash.c src/core/data.c -o "$out/test-patch_mixed_pool"
        "$out/test-patch_mixed_pool"
    fi
done
echo "Exit rules: the host tests passed in each build state"
