/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music B2 study: where the exit proof refuses. The exit body is exit_trace.py's copy (included), with the submit
 * window alone guarded. Then every aligned literal load of the two platform addresses the census counts, and every place
 * with a pair's or a loader's shape. Prints addresses only. usage: exit_steps RULE_BITS(hex) < "ID<TAB>PATH" lines */
#include "exit_traced.c"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_discovery.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
        struct kui_vmu_native_discovery d;struct kui_vmu_native_exit e;
        if(kui_vmu_native_discover(image,n,load,&d)!=1) {printf("%s no driver\n",line);continue;}
        const struct kui_vmu_native_patch_window w={d.submit,12u};
        printf("%s\n",line);
        trace_exit_line=0;bool ok=kui_vmu_native_exit_discover_guarded(image,n,load,&w,1u,&e);
        printf("  today's pass: %s, refused at line %u\n",ok?"yes":"no",ok?0u:trace_exit_line);
        for(uint32_t b=1u;b && b<=bits;b<<=1) if(bits&b) {
            trace_exit_line=0;ok=kui_vmu_native_exit_discover_rules(image,n,load,&w,1u,b,&e);
            printf("  rule bit %X (family %u): %s, line %u\n",(unsigned)b,12u+(unsigned)__builtin_ctz(b),ok?"yes":"no",ok?0u:trace_exit_line);
        }
        trace_exit_line=0;ok=kui_vmu_native_exit_discover_proof(image,n,load,&w,1u,0u,&e);
        printf("  data-word pass: %s, line %u\n",ok?"yes":"no",ok?0u:trace_exit_line);
        for(size_t at=0;at+0x60u<=n;at+=4u) {
            uint32_t target;
            if(exit_pair(image,n,load,at,&target)) printf("  ordinary pair at %08X\n",(unsigned)(load+at));
            if(exit_pvr_pair(image,n,load,at,&target)) printf("  PVR pair at %08X\n",(unsigned)(load+at));
            if(exit_early_pair(image,n,load,at,&target)) printf("  early pair at %08X\n",(unsigned)(load+at));
            if(n-at>=0x78u && u16(image+at)==0x2fe6u && exec_prologue(image,n,at)) printf("  loader prologue at %08X\n",(unsigned)(load+at));
            if(crt_prologue(image,n,at)) printf("  restart routine prologue at %08X\n",(unsigned)(load+at));
        }
        for(size_t at=0;at+2u<=n;at+=2u) {
            uint32_t slot,value;uint16_t op=u16(image+at);
            if((op&0xf000u)!=0xd000u || !literal(image,n,load,at,(op>>8)&15u,&slot,&value) || !direct(value)) continue;
            if(physical(value)==0x0c0000e0u) printf("  %08X loads %08X from %08X\n",(unsigned)(load+at),(unsigned)value,(unsigned)slot);
            if(physical(value)==0x0c008300u) printf("  %08X loads %08X from %08X\n",(unsigned)(load+at),(unsigned)value,(unsigned)slot);
        }
    }
    return 0;
}
