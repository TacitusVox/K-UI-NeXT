/* SPDX-License-Identifier: GPL-3.0-only */
/* The stage's own code for a memory-fit row (src/loader/native_game_vga_stage.inc, included as it is), run on the
 * host on one program at its real address: the row is identified on the whole file, then the size is cut by the
 * direct tail's six bytes as native_zero_tail_select() does, then the hand-over runs. Prints the stage's line, the
 * places changed and the values; no program bytes beyond the halfwords of the row.
 * Built twice by handoff.sh: with today's include and with the proposed one. usage: handoff PROGRAM IP.BIN CUT */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "kui/retail_loader_layout.h"
static uint32_t exec_bytes,boot_crc;
static void retail_display_line(const char *s) {printf("  the stage's line: %s\n",s);}
#include STAGE_INC
int main(int argc,char **argv) {
    if(argc!=4) return 2;
    static uint8_t ip[0x8000];FILE *f=fopen(argv[2],"rb");if(!f || fread(ip,1,sizeof ip,f)<0x100u) return 2;fclose(f);
    f=fopen(argv[1],"rb");if(!f) return 2;fseek(f,0,SEEK_END);const size_t n=(size_t)ftell(f);rewind(f);
    uint8_t *boot=mmap((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,n+4096u,PROT_READ|PROT_WRITE,
        MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    if(boot==MAP_FAILED || fread(boot,1,n,f)!=n) return 3;
    fclose(f);uint8_t *before=malloc(n);memcpy(before,boot,n);
    exec_bytes=(uint32_t)n;boot_crc=kui_crc32(0u,boot,n);
    native_memory_fit_identify(ip,boot);
    exec_bytes-=(uint32_t)strtoul(argv[3],NULL,0);
    printf("  size at the hand-over: %u of %zu\n",(unsigned)exec_bytes,n);
    kui_native_vga_handoff();
    unsigned k=0u;
    for(size_t i=0;i+1u<n;i+=2u) if(boot[i]!=before[i] || boot[i+1u]!=before[i+1u]) {
        ++k;printf("  %08X: %02X%02X -> %02X%02X\n",(unsigned)(KUI_RETAIL_EXEC_ADDRESS+i),before[i+1u],before[i],boot[i+1u],boot[i]);
    }
    printf("  halfwords changed: %u\n",k);
    return 0;
}
