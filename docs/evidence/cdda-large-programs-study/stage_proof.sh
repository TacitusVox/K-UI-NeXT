#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# What the reader's stage does with K-UI's record of a program that is cut by six bytes, on the originals: round 1's
# stage_check.c (docs/evidence/cdda-f1-later-round-1-spec), the stage's own sources on the host, with three additions
# made on a scratch copy: the direct-tail selection and record check as src/loader/vmu_native_passive_stage.inc makes
# them, and the memory-fit row's hand-over with the cut size (today's code) and with the row's own size (proposed).
# usage: B2_CORPUS=... stage_proof.sh TREE RECDIR ID:SP...
#   TREE: the trial tree (make_trial_tree.py). RECDIR: NUMBER.rec files from "WIRE_OUT=RECDIR record.sh ...".
#   SP: the stack pointer at the heap start, from the start-up model (0: leave the stack rule out)
set -e
H=$(cd "$(dirname "$0")" && pwd); T=$(readlink -f "$1"); R=$(readlink -f "$2"); shift 2
E=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}/docs/evidence/cdda-f1-later-round-1-spec
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I - "$E/stage_check.c" "$W/stage_proof.c" <<'P'
import sys
s = open(sys.argv[1]).read()
def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
sub('#include "kui/native_top_stack.h"\n', '#include "kui/native_top_stack.h"\n#include "kui/native_direct_tail.h"\n#include "kui/game_memory_fit.h"\n#include "kui/hash.h"\n')
sub('    if(argc!=5)return 2;\n', '    if(argc!=6)return 2;\n')
sub('    bool tail=false;\n', '    bool tail=false;\n'
    '    const uint32_t cut=(uint32_t)rec[24]|(uint32_t)rec[25]<<8|(uint32_t)rec[26]<<16|(uint32_t)rec[27]<<24;\n'
    '    const struct kui_native_direct_tail *direct=extent && n==(size_t)length?kui_native_direct_tail_size(n):NULL;\n'
    '    if(!kui_native_direct_tail_suffix(direct,boot,cut)) direct=NULL;\n    if(direct) n=cut;\n')
sub('if(extent && n==(size_t)length && named<n', 'if(!direct && extent && n==(size_t)length && named<n')
sub('rec,1024u,rec+1024,&out);\n', 'rec,1024u,rec+1024,&out);\n    if(ok && direct && !kui_native_direct_tail_record(direct,&out)) ok=false;\n')
sub('printf("{\\"source\\":%ld,\\"extent\\":%zu,\\"zero_tail\\":%s,\\"replay\\":%s",length,n,tf(tail),tf(ok));',
    'printf("{\\"source\\":%ld,\\"extent\\":%zu,\\"direct_tail\\":%s,\\"zero_tail\\":%s,\\"replay\\":%s",length,n,tf(direct!=NULL),tf(tail),tf(ok));')
sub('    printf("}\\n");\n', '''    {   /* the memory-fit row, from the game's own IP.BIN: matched on the whole program, applied after the cut */
        static uint8_t ip[0x8000];p=fopen(argv[5],"rb");if(!p || fread(ip,1,sizeof ip,p)<0x100u)return 2;fclose(p);
        const uint32_t whole=(uint32_t)length,crc=kui_crc32(0u,boot,whole);
        const struct kui_game_vga_profile *row=kui_game_memory_fit_candidate(ip,whole,crc);
        printf(",\\"fit_row\\":%s",tf(row!=NULL));
        if(row) {
            unsigned char *copy=malloc(whole);memcpy(copy,boot,whole);
            printf(",\\"expected\\":%s",tf(kui_game_memory_fit_expected(row,copy,whole)));
            const bool cut_size=kui_game_memory_fit_apply(row,copy,(uint32_t)n,crc);
            const bool untouched=!memcmp(copy,boot,whole);
            const bool own_size=kui_game_memory_fit_apply(row,copy,row->bytes,crc);
            unsigned halves=0u;for(uint32_t i=0;i+1u<whole;i+=2u)halves+=copy[i]!=boot[i] || copy[i+1u]!=boot[i+1u];
            printf(",\\"applied_with_cut_size\\":%s,\\"untouched\\":%s,\\"applied_with_its_own_size\\":%s,\\"halfwords_changed\\":%u",
                tf(cut_size),tf(untouched),tf(own_size),halves);
        }
    }
    printf("}\\n");
''')
open(sys.argv[2], 'w').write(s)
P
D="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM3=1 -DKUI_NATIVE_DIRECT_TAIL=1
 -DKUI_NATIVE_LARGE_FIT=1 -DKUI_NATIVE_EXIT_J=1 -DKUI_NATIVE_R3_ROWS=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1
 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_RAM_END=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_LATE_ROUTE=1
 -DKUI_NATIVE_HEAP_RESTART=1 -DKUI_NATIVE_HEAP_RESTART_ROUTINE=1 -DKUI_NATIVE_HEAP_RESTART_START=1
 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_DRIVER_RESTART=1"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c
 src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c
 src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c
 src/core/vmu_native_discovery_pd107.c src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c"
[ ! -f "$T/src/core/vmu_native_discovery_pd202.c" ] || SRC="$SRC src/core/vmu_native_discovery_pd202.c"   # newer lines have it
( cd "$T"; cc -std=c11 -O1 -w -fno-pie -no-pie $D -I include -I . "$W/stage_proof.c" $SRC -o "$W/stage_proof" )
for a in "$@"; do id=${a%%:*}; sp=${a##*:}; d=$(ls -d "$B2_CORPUS"/games/$id-*)
  boot=$(python3 -I -c 'import sys;print(open(sys.argv[1],"rb").read()[0x60:0x70].decode("latin1").strip())' "$d/IP.BIN")
  for end in 8CED7E48 8CEF0000; do printf '%s stage end %s ' "$id" $end; "$W/stage_proof" "$d/$boot" "$R/$id.rec" "$sp" $end "$d/IP.BIN" || true; done
done
