/* SPDX-License-Identifier: GPL-3.0-only */
/* B1 lease-home study: the exits an arena lease would get. K-UI's arena path
 * (src/core/vmu_native_resolution_cache.c, heap NONE) runs only the first exit
 * pass, guarded by the submit window alone; the allocator path adds the
 * initializer and release windows, then the rule pass and the proof passes.
 * Here, per program: the driver and layout as ../cdda-group-e-study/ge_gates.c
 * finds them, then each exit pass with the submit window alone. Built like
 * ge_gates (../cdda-group-e-round-3/build_gates.sh's sources and switches).
 * Prints flags and families only, never program bytes.
 * usage: b1_exits RULE_BITS(hex) < "ID<TAB>PATH" lines */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
static const char *tf(bool b) {return b?"true":"false";}
static void pass(const char *name,bool ok,const struct kui_vmu_native_exit *e) {
    printf(",\"%s\":%s",name,tf(ok));
    if(ok) printf(",\"%s_family\":%u",name,e->family);
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    uint32_t rule_bits=(uint32_t)strtoul(argv[1],NULL,16);
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);
        const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
        bool extent=kui_vmu_native_program_extent(image,length,load,&selected);
        size_t n=extent?selected:length;
        struct kui_vmu_native_discovery d,rd;struct kui_vmu_native_layout rl;uint32_t rule=0u;
        memset(&d,0,sizeof d);memset(&rd,0,sizeof rd);
        int dr=(int)kui_vmu_native_discover(image,n,load,&d);
        bool lay=kui_vmu_native_discover_layout_rules(image,n,load,&rd,&rl,NULL,
            KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
        if(lay) d=rd;
        printf("{\"id\":\"%s\",\"extent_ok\":%s,\"driver\":%d,\"layout\":%s,\"layout_rule\":%u",
            line,tf(extent),dr,tf(lay),lay?rule:0u);
        if(lay || dr==1) {
            const struct kui_vmu_native_patch_window w={d.submit,12u};
            struct kui_vmu_native_exit e;
            pass("arena_first",kui_vmu_native_exit_discover_guarded(image,n,load,&w,1u,&e),&e);
            pass("arena_rules",kui_vmu_native_exit_discover_rules(image,n,load,&w,1u,rule_bits,&e),&e);
            pass("arena_proof",kui_vmu_native_exit_discover_proof(image,n,load,&w,1u,0u,&e),&e);
            pass("arena_proof_rules",kui_vmu_native_exit_discover_proof(image,n,load,&w,1u,rule_bits,&e),&e);
        }
        printf("}\n");
    }
    return 0;
}
