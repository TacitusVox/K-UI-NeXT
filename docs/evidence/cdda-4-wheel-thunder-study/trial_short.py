#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder), commit 1 of the page's build spec as a trial: the short start. Writes changed
copies of the launcher and of its route test into OUT, a scratch tree (a symlink copy of TREE's src, include and tests).
TREE is only read. The rows hold the two programs' sizes and hashes; no game byte.
usage: trial_short.py TREE OUT"""
import sys
from pathlib import Path
TREE, OUT = Path(sys.argv[1]), Path(sys.argv[2])
def put(name, text):
    p = OUT / name
    if p.is_symlink(): p.unlink()
    p.parent.mkdir(parents=True, exist_ok=True); p.write_text(text)
def sub(s, old, new):
    assert s.count(old) == 1, old
    return s.replace(old, new)
def hexes(h): return ','.join('0x' + h[i:i + 2] for i in range(0, 64, 2))
put('include/kui/native_short_start.h', '''/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_SHORT_START_H
#define KUI_NATIVE_SHORT_START_H
#include "kui/game_metadata.h"
#include <stdbool.h>
#include <stdint.h>
#ifndef KUI_NATIVE_SHORT_START
#define KUI_NATIVE_SHORT_START 0
#endif
/* Short start: with the CD music reader, K-UI starts a reviewed boot file without the unused bytes at its end. */
struct kui_native_short_start {
    const char *product,*version,*region,*bootfile;
    uint32_t ip_crc32,file_bytes,program_bytes;
    uint8_t program_sha256[32];
};
const struct kui_native_short_start *kui_native_short_start_candidate(const struct kui_game_metadata *metadata,uint32_t ip_crc32);
bool kui_native_short_start_program(const struct kui_native_short_start *row,uint32_t bytes,const uint8_t sha256[32]);
#endif
''')
put('src/core/native_short_start.c', '''/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/native_short_start.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#include <string.h>
#define ROW(p,r,ip,file,program,...) {p,"V1.002",r,"4WT.BIN",UINT32_C(ip),file,program,{__VA_ARGS__}}
static const struct kui_native_short_start rows[]={
    ROW("T-9706D-50","E",0x409c7928,3662048u,3629280u,%s),
    ROW("T-9708N","U",0x2674e3cf,3661856u,3629088u,%s),
};
_Static_assert(3629088u>=KUI_RETAIL_TRAMPOLINE_BYTES && 3662048u<=KUI_RETAIL_EXEC_MAX_BYTES &&
    3662048u<=KUI_RETAIL_IMAGE_BOOT_MAX,"short start within K-UI's boot program limits");
const struct kui_native_short_start *kui_native_short_start_candidate(const struct kui_game_metadata *m,uint32_t ip_crc32) {
    if(!m || !m->ip_valid || !m->boot_valid || !m->native_gd || m->windows_ce) return NULL;
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(!strcmp(m->product,rows[i].product) && !strcmp(m->version,rows[i].version) && !strcmp(m->region,rows[i].region) &&
           !strcmp(m->bootfile,rows[i].bootfile) && m->boot_bytes==rows[i].file_bytes && ip_crc32==rows[i].ip_crc32)
            return &rows[i];
    return NULL;
}
bool kui_native_short_start_program(const struct kui_native_short_start *row,uint32_t bytes,const uint8_t sha256[32]) {
    return row && sha256 && bytes==row->program_bytes && !memcmp(sha256,row->program_sha256,32u);
}
''' % (hexes('fdde6198901e5ad7a01969d4705bb09d42e2f86bfe2bb051bd8ad4ec9e90509d'),
       hexes('0f5136a1634def8045b2e28b6f6273d7d05e351ed1273aaf1371bddfa6bfb25f')))
g = (TREE / 'src/apps/games_retail.c').read_text()
g = sub(g, '#include "kui/native_direct_start.h"\n', '#include "kui/native_direct_start.h"\n#include "kui/native_short_start.h"\n')
g = sub(g, '''    r=kui_game_image_check(image,map->boot_lba,(map->boot_bytes+2047u)/2048u,KUI_GAME_SECTOR_MODE1);
''', '''#if KUI_NATIVE_SHORT_START
    /* Short start: this disc's boot file ends with bytes the game never uses. From here on the boot CRC, the record,
     * the launch check and the launch map all see the program without them, from the same sector. */
    const struct kui_native_short_start *shorter=NULL;
    static const char short_refused[]="This disc's game program is not the reviewed one, so CD music cannot start it. Set CD music Off";
    if(cdda_reader && !smash_native && !patched
#if KUI_NATIVE_DIRECT_START
        && !direct
#endif
      ) {
        shorter=kui_native_short_start_candidate(&metadata,map->ip_crc32);
        if(shorter) {
            metadata.boot_bytes=map->boot_bytes=shorter->program_bytes;
            log("CD music: this disc's program starts without its unused last %u bytes",shorter->file_bytes-shorter->program_bytes);
        }
    }
#endif
    r=kui_game_image_check(image,map->boot_lba,(map->boot_bytes+2047u)/2048u,KUI_GAME_SECTOR_MODE1);
''')
g = sub(g, '''    /* A C-L trial reader runs only its listed pressing, checked whole. */
''', '''#if KUI_NATIVE_SHORT_START
    if(shorter && source_proof.complete && !kui_native_short_start_program(shorter,map->boot_bytes,source_proof.sha256)) {
        log("CD music: the shortened program is not the reviewed one");
        problem=short_refused;goto done;
    }
#endif
    /* A C-L trial reader runs only its listed pressing, checked whole. */
''')
g = sub(g, '''#if KUI_NATIVE_DIRECT_START
        /* A direct start never goes on without the game's hash. */
''', '''#if KUI_NATIVE_SHORT_START
        if(shorter && !source_proof.complete) {
            log("CD music: the shortened program was not hashed in full");
            problem=short_refused;goto done;
        }
#endif
#if KUI_NATIVE_DIRECT_START
        /* A direct start never goes on without the game's hash. */
''')
put('src/apps/games_retail.c', g)
t = (TREE / 'tests/test_games_native_cdda_route.c').read_text()
t = sub(t, '#include "kui/native_direct_start.h"\n', '#include "kui/native_direct_start.h"\n#include "kui/native_short_start.h"\n')
t = sub(t, 'static unsigned direct_candidates;\n', '''static unsigned direct_candidates;
#if KUI_NATIVE_SHORT_START
static struct kui_native_short_start short_row;static bool short_loaded;static char short_text[4][20];
const struct kui_native_short_start *__real_kui_native_short_start_candidate(const struct kui_game_metadata *,uint32_t);
const struct kui_native_short_start *__wrap_kui_native_short_start_candidate(const struct kui_game_metadata *m,uint32_t ip) {
    assert(!__real_kui_native_short_start_candidate(m,ip));
    return short_loaded && !strcmp(m->product,short_row.product) && !strcmp(m->version,short_row.version) &&
        !strcmp(m->region,short_row.region) && !strcmp(m->bootfile,short_row.bootfile) &&
        m->boot_bytes==short_row.file_bytes && ip==short_row.ip_crc32?&short_row:NULL;
}
static void short_load(const char *directory) {
    char path[1024],sha[80];assert(snprintf(path,sizeof(path),"%s/short.row",directory)<(int)sizeof(path));
    FILE *file=fopen(path,"r");if(!file)return;
    unsigned ip,file_bytes,program;
    assert(fscanf(file,"%15s %15s %15s %15s %x %u %u %79s",short_text[0],short_text[1],short_text[2],short_text[3],&ip,&file_bytes,
        &program,sha)==8 && !fclose(file));
    short_row=(struct kui_native_short_start){short_text[0],short_text[1],short_text[2],short_text[3],ip,file_bytes,program,{0}};
    for(unsigned i=0;i<32u;i++) {unsigned v;assert(sscanf(sha+2u*i,"%2x",&v)==1);short_row.program_sha256[i]=(uint8_t)v;}
    short_loaded=true;
}
#endif
''')
t = sub(t, '        direct_load(argv[2]);\n#endif\n', '''        direct_load(argv[2]);
#endif
#if KUI_NATIVE_SHORT_START
        short_load(argv[2]);
#endif
''')
put('tests/test_games_native_cdda_route.c', t)
