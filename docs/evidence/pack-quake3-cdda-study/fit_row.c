/* SPDX-License-Identifier: GPL-3.0-only */
/* Quake III's row through the reader's own memory-fit header, on the owner's program read in place.
 * Build against fit_rows.py's copy of the header with -DKUI_NATIVE_QUAKE3=1.
 * usage: fit_row PRODUCT EDITED_CRC Q3_USA.BIN IP.BIN */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include <zlib.h>
static uint8_t *load(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n);assert(b && fread(b,1,*n,f)==*n);fclose(f);return b;
}
int main(int argc,char **argv) {
    assert(argc==5);
    size_t n,m;uint8_t *b=load(argv[3],&n),*ip=load(argv[4],&m),*o=malloc(n),*other=malloc(m);
    memcpy(o,b,n);
    const uint32_t bytes=(uint32_t)n,crc=(uint32_t)crc32(0,b,(uInt)n),edited=(uint32_t)strtoul(argv[2],NULL,16);
    const struct kui_game_vga_profile *p=kui_game_memory_fit_candidate(ip,bytes,crc);
    assert(p && !strcmp(p->product,argv[1]) && p->count==3u);
    /* another disc's header: the product, the version or the area letter different */
    memcpy(other,ip,m);other[0x40u+7u]^=1u;assert(!kui_game_memory_fit_candidate(other,bytes,crc));
    memcpy(other,ip,m);other[0x4au+5u]^=1u;assert(!kui_game_memory_fit_candidate(other,bytes,crc));
    memcpy(other,ip,m);other[0x31u]=' ';assert(!kui_game_memory_fit_candidate(other,bytes,crc));
    assert(!kui_game_memory_fit_candidate(ip,bytes,crc^1u));           /* another program */
    assert(!kui_game_memory_fit_candidate(ip,bytes-4u,crc));
    assert(kui_game_memory_fit_expected(p,b,bytes));
    for(size_t i=0;i<p->count;++i) {                                   /* any one halfword different: nothing written */
        const uint32_t at=p->edits[i].offset;
        b[at]^=1u;assert(!kui_game_memory_fit_expected(p,b,bytes));
        uint8_t *before=malloc(n);memcpy(before,b,n);
        assert(!kui_game_memory_fit_apply(p,b,bytes,crc) && !memcmp(before,b,n));free(before);
        b[at]^=1u;
    }
    assert(!kui_game_memory_fit_apply(p,b,bytes,crc^1u) && !memcmp(o,b,n));
    assert(kui_game_memory_fit_apply(p,b,bytes,crc));
    unsigned changed=0u;
    for(size_t i=0;i<n;++i) if(b[i]!=o[i]) {
        bool named=false;for(size_t j=0;j<p->count;++j) named|=i-p->edits[j].offset<2u;
        assert(named);++changed;
    }
    assert((uint32_t)crc32(0,b,(uInt)n)==edited);
    printf("%s %s: row found by product, version, area, size and CRC-32 %08X; three halfwords checked; "
        "%u bytes changed; edited program %08X; refused with another product, version or area, another CRC-32, "
        "another size or any one halfword different, and then nothing is written\n",
        p->product,p->version,(unsigned)crc,changed,(unsigned)edited);
    return 0;
}
