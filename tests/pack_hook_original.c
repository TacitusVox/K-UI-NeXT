/* SPDX-License-Identifier: GPL-3.0-only */
/* The C side of tests/test_pack_hook_original.py: K-UI's row, its check of
 * the transfer file, its prepared sector and its search for the four SDK SCI
 * addresses, on the owner's files. Prints the row; holds no byte of them.
 *
 *   pack_hook_original FOLDER SECTOR-FILE */
#include "kui/native_sdk_sci_family.h"
#include "kui/pack_hook.h"
#include "kui/hash.h"
#include "../src/apps/pack_hook_stub.inc"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *file_read(const char *folder,const char *name,uint32_t *bytes) {
    char path[1024];assert(snprintf(path,sizeof(path),"%s/%s",folder,name)<(int)sizeof(path));
    FILE *f=fopen(path,"rb");assert(f && !fseek(f,0,SEEK_END));
    const long size=ftell(f);assert(size>0 && size<4*1024*1024 && !fseek(f,0,SEEK_SET));
    uint8_t *data=calloc(1,(size_t)size+2048u); /* The last sector's rest. */
    assert(data && fread(data,1,(size_t)size,f)==(size_t)size && !fclose(f));
    *bytes=(uint32_t)size;return data;
}
static enum kui_game_metadata_io_result sector(void *context,uint32_t lba,uint8_t out[2048]) {
    memcpy(out,(const uint8_t *)context+lba*2048u,2048u);return KUI_GAME_METADATA_IO_OK;
}
int main(int argc,char **argv) {
    assert(argc==3);
    static const char *const programs[2]={"QUAKE3/INTRO.BIN","QUAKE3/Q3_USA.BIN"};
    uint32_t bytes,ip_bytes,at;
    uint8_t *launcher=file_read(argv[1],"1ST_READ.BIN",&bytes),*ip=file_read(argv[1],"IP.BIN",&ip_bytes);
    struct kui_game_metadata m={.ip_valid=true,.boot_valid=true,.native_gd=true,.boot_bytes=bytes};
    strcpy(m.product,"MK-51061");strcpy(m.version,"V0.800");strcpy(m.region,"U");strcpy(m.bootfile,"1ST_READ.BIN");
    const struct kui_pack_disc *d=kui_pack_disc_candidate(&m);
    uint8_t sha[32];struct kui_sha256 s;
    kui_sha256_init(&s);kui_sha256_update(&s,launcher,bytes);kui_sha256_digest(&s,sha);
    assert(d && ip_bytes==32768u && kui_pack_disc_launcher(d,kui_crc32(0,ip,ip_bytes),sha));
    /* As the stage does for the launcher, and the row says for the others. */
    struct kui_native_sdk_sci_family f;
    assert(kui_native_sdk_sci_family_find(launcher,bytes,0x8c010000u,&f)==1);
    printf("launcher %x %x %x %x\n",(unsigned)f.vector,(unsigned)f.normal,(unsigned)f.fpu,(unsigned)f.original);
    assert(d->program_count==2u);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_pack_program *p=&d->programs[i];
        uint8_t *program=file_read(argv[1],programs[i],&bytes);
        assert(kui_native_sdk_sci_family_find(program,bytes,0x8c010000u,&f)==1);
        assert(f.vector==p->vector && f.normal==p->normal && f.fpu==p->fpu && f.original==p->original);
        const uint32_t sectors=(bytes+2047u)/2048u;
        assert(p->sectors==sectors && p->staged==((0x8cfd0000u-sectors*2048u)&~0xffffu));
        const uint8_t *w=program+p->exit_word;
        assert(w[0]==0xfcu && w[1]==0x80u && !w[2] && w[3]==0x8cu);
        printf("program %x %u %x %x %x %x %x\n",(unsigned)p->staged,(unsigned)p->sectors,(unsigned)p->vector,
            (unsigned)p->normal,(unsigned)p->fpu,(unsigned)p->original,(unsigned)p->exit_word);
        free(program);
    }
    uint8_t *transfer=file_read(argv[1],"GINXFER.BIN",&bytes),code[2048],out[2048];
    const struct kui_pack_hook_ops ops={.context=transfer,.read_sector=sector};
    assert(kui_pack_hook_transfer(&ops,d,0u,bytes,code,&at)==KUI_PACK_HOOK_OK);
    assert(kui_pack_hook_sector(code,d,kui_pack_hook_stub,sizeof(kui_pack_hook_stub),out));
    FILE *file=fopen(argv[2],"wb");
    assert(file && fwrite(out,1,sizeof(out),file)==sizeof(out) && !fclose(file));
    free(transfer);free(launcher);free(ip);
    return 0;
}
