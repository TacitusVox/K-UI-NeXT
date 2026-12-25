# SPDX-License-Identifier: GPL-3.0-only
"""Does the reader's stage need the two places of hydro-us-what-if.patch?

usage: B2_CORPUS=... python3 -I replay.py TREE MAKELOG SCRATCH

MAKELOG is K-UI's make log (or make -n output) of TREE. K-UI writes a record
of what it proved about a program; the reader's stage replays the record
against the program before it takes over. Here K-UI's side is compiled with
K-UI's switches and the patch, the stage's side with the switches of kit I's
recipe and WITHOUT the patch. If the stage still accepts the record, the two
places can stay in K-UI alone and no reader byte moves for them.
"""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CORE = ("vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit "
        "vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 "
        "vmu_native_discovery_pd202 hash data native_scan_index").split()
GAMES = ("573-T-9702N-HYDRO-THUNDER", "571-T-9702D-50-HYDRO-THUNDER")
COMMON = ("TOY_WIRE_SHUT TOY_EXIT_RULE_FORMS TOY_EXIT_STACK TOY_LEFTOVER_CLEAR TOY_HOOK_PUTBACK TOY_TV60 TOY_TOP_STACK TOY_HEAP_RESTART "
          "TOY_DRIVER_RESTART TOY_MEMORY_FIT TOY_HEAP_ROUTINE TOY_HEAP_START TOY_HEAP_V201 TOY_LOW_KEEP TOY_ROUTE_REBIND TOY_CDDA_WAIT_ALL "
          "TOY_GAME_STACK TOY_TMU2_RESET").split()
READ = """#include "vmu_native_resolution_cache.c"
#include <stdio.h>
static uint8_t image[16u<<20],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
static size_t load(const char *n,void *p,size_t max){FILE *f=fopen(n,"rb");size_t got=f?fread(p,1,max,f):0;if(f)fclose(f);return got;}
"""
RECORD = READ + """int main(int c,char **v){(void)c;size_t n=load(v[1],image,sizeof image);struct kui_vmu_native_resolution r;memset(&r,0,sizeof r);
 bool proof=false;uint32_t rule=0;const struct kui_sha256_prefix *none=NULL;
 bool ok=build(image,n,0x8c010000u,wire,sizeof wire,&r,none,0x37ffu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
  KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107,&proof,&rule,true);
 if(!ok){puts("no record");return 0;}
 printf("record made: driver family %u, heap family %u, start %08X/%08X, pool %08X+%X, layout version %u, exits family %u count %u\\n",r.driver.family,
  r.heap.family,r.call.load,r.call.call,r.call.entry_begin,r.call.entry_bytes,r.layout.version,r.exits.family,r.exits.count);
 FILE *f=fopen(v[2],"wb");fwrite(wire,1,sizeof wire,f);fclose(f);return 0;}
"""
REPLAY = READ + """int main(int c,char **v){(void)c;size_t n=load(v[1],image,sizeof image);if(load(v[2],wire,sizeof wire)!=sizeof wire)return 1;
 uint8_t want[32];memcpy(want,wire+CACHE_DIGEST_OFFSET,32);struct kui_vmu_native_resolution r;
 puts(kui_vmu_native_resolution_cache_replay(image,n,0x8c010000u,wire,sizeof wire,want,&r)?"accepted":"REFUSED");return 0;}
"""


def switches(lines, name, part):
    for line in lines:
        if f"src/core/{name}.c" in line and part in line and " -c" in line:
            return [t for t in line.split() if t.startswith("-DKUI_") and not re.search(r"BUILD_ID|ON_CONSOLE|[\"']", t)]
    return None  # a file this side does not compile


def program(tag, patched, lines, part, body, tree, scratch):
    objects = []
    for name in CORE + ["main"]:
        flags = switches(lines, "vmu_native_resolution_cache" if name == "main" else name, part)
        if flags is None:
            continue
        source = f"{patched}/src/core/{name}.c"
        if not os.path.exists(source):
            source = f"{tree}/src/core/{name}.c"
        if name == "main":
            source = f"{scratch}/{tag}.c"
            with open(source, "w") as f:
                f.write(body)
        out = f"{scratch}/{tag}-{name}.o"
        subprocess.run(["cc", "-std=c11", "-O1", "-w", *flags,
                        f"-I{tree}/src/core", f"-I{tree}/include", "-c", source, "-o", out], check=True)
        objects.append(out)
    subprocess.run(["cc", "-no-pie", "-o", f"{scratch}/{tag}", *objects], check=True)


def main():
    tree, log, scratch = map(os.path.abspath, sys.argv[1:4])
    os.makedirs(scratch, exist_ok=True)
    patched = f"{scratch}/patched"
    shutil.rmtree(patched, ignore_errors=True)
    os.makedirs(f"{patched}/src/core")
    for name in ("vmu_native_heap", "vmu_native_layout"):
        shutil.copy(f"{tree}/src/core/{name}.c", f"{patched}/src/core")
    subprocess.run(["patch", "-s", "-p1", "-i", f"{HERE}/hydro-us-what-if.patch"], cwd=patched, check=True)
    words = open(f"{tree}/docs/evidence/cdda-edc-study-2026-12-05/switches.txt").read().split()
    words += [w + "=1" for w in COMMON] + open(f"{tree}/docs/evidence/cdda-run-fix/recipes/i").read().split()
    dry = subprocess.run(["make", "-n", "-B", "-f", "Makefile.vmu-native-toy-suite-sci3-test", *words, "BUILD_ID=000000000000", f"BUILD={scratch}/dry",
                          "KUI_SCI3=1", "KUI_CDDA_RUN=1", f"{scratch}/dry/retail-toy-test-105.kui"], cwd=tree, capture_output=True, text=True, check=True)
    join = lambda s: s.replace("\\\n", " ").splitlines()
    program("record", patched, join(open(log).read()), "", RECORD, tree, scratch)
    program("replay", tree, join(dry.stdout), "/stage/", REPLAY, tree, scratch)
    for game in GAMES:
        path = f"{os.environ['B2_CORPUS']}/games/{game}/1ST_READ.BIN"
        run = lambda tag: subprocess.run([f"{scratch}/{tag}", path, f"{scratch}/{game}.rec"], capture_output=True, text=True, check=True).stdout.strip()
        print(game)
        print("  K-UI with the patch: " + run("record"))
        print("  the reader's stage without it: " + run("replay"))


if __name__ == "__main__":
    main()
