#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The room this study's changes leave in the reader's resident worker: the worker part alone (no reader file) of the everyday
# CD music reader's recipe, compiled and linked as it is and with the trial copies of six_inputs.py and sound_trial.py.
# usage: worker_room.sh TREE PROGRAM OUT        (Guilty Gear X's 1ST_READ.BIN; OUT an empty scratch folder, about 5 MB)
# It prints the bytes free between the worker's memory and its stack, and each changed object's code and constants. The trial
# copies hang the six-input form on Lake Masters' lines, so its switch is on in them; here its own program test answers no at
# compile time, which leaves this study's form alone, as the real build will have it.
set -e
T=$(readlink -f "$1");P=$(readlink -f "$2");O=$(mkdir -p "$3" && readlink -f "$3");H=$(cd "$(dirname "$0")" && pwd);cd "$T"
source .deps/kos/environ.sh >/dev/null 2>&1 || true
export PATH=$T/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
make -n -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) \
  BUILD_ID=000000000000 BUILD="$O/b" KUI_SCI3=1 KUI_CDDA_RUN=1 "$O/b/native-worker.elf" > "$O/b.sh"
python3 -I -B "$H/six_inputs.py" "$T" "$P" "$O/trial" >/dev/null
python3 -I -B "$H/sound_trial.py" copies "$T" "$O/trial"
printf '%s\n' '#ifndef KUI_NATIVE_LAKE13_H' '#define KUI_NATIVE_LAKE13_H' '#include "kui/vmu_native_discovery.h"' '#include <string.h>' \
  'static inline bool kui_native_lake13_image(const struct kui_vmu_native_discovery *d) {(void)d;return false;}' '#endif' > "$O/trial/include/kui/native_lake13.h"
sed -i 's/((inputs)==13u?0x3400u:(inputs)==6u?/((inputs)==6u?/' "$O/trial/include/kui/vmu_native_runtime.h"
sed -e "s#$O/b/#$O/t/#g; s#$O/b #$O/t #g" -e "s# -Iinclude # -I$O/trial/include -DKUI_NATIVE_LAKE13=1 -DKUI_TOY_CDDA_AICADRV=1 -DKUI_TOY_PLAY2_FAD24=1 -Iinclude #" \
  -e "s#-c src/core/vmu_native_layout.c#-Isrc/core -c $O/trial/layout.c#; s#-c src/core/vmu_native_runtime.c#-Isrc/core -c $O/trial/runtime.c#" \
  -e "s#-c src/loader/toy_cdda_output.c#-c $O/trial/toy_cdda_output.c#; s#-c src/loader/toy_cdda_player.c#-c $O/trial/toy_cdda_player.c#" "$O/b.sh" > "$O/t.sh"
free() { sh-elf-nm "$1" | awk '/__vmu_native_worker_bss_end$/{e=$1} /__vmu_native_worker_stack_bottom$/{s=$1} END{print e, s}' |
  (read e s;echo $((16#$s-16#$e))); }
for w in b t;do ( set -e;. "$O/$w.sh" ) > "$O/$w.log" 2>&1 || { tail -5 "$O/$w.log";exit 1; };done
echo "worker of the everyday reader's recipe: $(free "$O/b/native-worker.elf") bytes free; with this study's changes: $(free "$O/t/native-worker.elf")"
for o in loader/toy_cdda_output loader/toy_cdda_player loader/vmu_native_passive core/vmu_native_layout core/vmu_native_runtime core/vmu_native_live;do
  echo "  $o.c: $(sh-elf-size "$O/b/native/src/$o.o" | awk 'NR==2{print $1}') -> $(sh-elf-size "$O/t/native/src/$o.o" | awk 'NR==2{print $1}') bytes of code and constants before linking"
done
