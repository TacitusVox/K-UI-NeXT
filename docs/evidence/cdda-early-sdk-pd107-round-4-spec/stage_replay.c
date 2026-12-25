/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 round 4 spec, 3.9 (stage_replay.sh): the stage's record replay,
 * kui_vmu_native_resolution_cache_replay(), compiled with the CD music reader's own switches, on a record
 * K-UI's launch check wrote. Prints the proved extent, the replay's answer and the record's families and
 * call fields; never program bytes.
 * usage: stage_replay 1ST_READ.BIN RECORD (1024 bytes, then the 32-byte pin) */
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_program.h"
int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *p=fopen(argv[1],"rb");if(!p)return 2;
    fseek(p,0,SEEK_END);long length=ftell(p);fseek(p,0,SEEK_SET);
    unsigned char *boot=malloc((size_t)length);
    if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length)return 2;
    fclose(p);
    unsigned char rec[1056];p=fopen(argv[2],"rb");
    if(!p || fread(rec,1,sizeof(rec),p)!=sizeof(rec))return 2;
    fclose(p);
    size_t program_bytes=0;struct kui_vmu_native_resolution out;
    const uint32_t load=UINT32_C(0x8c010000);
    bool extent=kui_vmu_native_program_extent(boot,(size_t)length,load,&program_bytes);
    bool ok=extent && kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,rec,1024u,rec+1024,&out);
    printf("extent %s %zu, stage replay %s",extent?"ok":"refused",program_bytes,ok?"accepts":"refuses");
    if(ok)printf(": driver %u, heap %u/%u, exit %u, call load %08X call %08X return %08X, R4 %08X R5 %08X, tail form %s",
        (unsigned)out.driver.family,(unsigned)out.heap.family,(unsigned)out.heap.layout,(unsigned)out.exits.family,
        (unsigned)out.call.load,(unsigned)out.call.call,(unsigned)out.call.return_pr,(unsigned)out.call.entry_begin,
        (unsigned)out.call.entry_bytes,kui_vmu_native_heap_call_is_tail(&out.heap,&out.call)?"yes":"no");
    printf("\n");
    return ok?0:1;
}
