/* SPDX-License-Identifier: GPL-3.0-only */
/* The layout rules on one real program: which rule finds its controller
 * layout under each of the launch check's rule bits, and whether one changed
 * bit in the program is still taken. Prints addresses only.
 * usage: rule_gate PROGRAM [SIZE]     SIZE: the bytes handed over */
#include "kui/vmu_native_layout.h"
#include <stdio.h>
#include <stdlib.h>
static void show(const char *name,const void *f,size_t n,uint32_t rules) {
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;uint32_t rule=0u;
    if(!kui_vmu_native_discover_layout_rules(f,n,0x8c010000u,&d,&l,NULL,rules,&rule)) {
        printf("  %-34s no layout\n",name);return;
    }
    printf("  %-34s rule %u, call %08X, cells %08X %08X, receive %08X, send %08X\n",name,(unsigned)rule,
        (unsigned)l.initializer_call,(unsigned)l.input_array,(unsigned)l.index_array,
        (unsigned)l.input_values[0],(unsigned)l.indices[0]);
}
int main(int argc,char **argv) {
    FILE *p=argc>1?fopen(argv[1],"rb"):NULL;if(!p)return 2;
    fseek(p,0,SEEK_END);size_t n=(size_t)ftell(p);rewind(p);
    if(argc>2 && strtoul(argv[2],NULL,0)<n)n=strtoul(argv[2],NULL,0);
    unsigned char *f=malloc(n);if(!f || fread(f,1,n,p)!=n)return 2;
    printf("%zu bytes\n",n);
    show("no rule bit",f,n,0u);
    show("the bit of D3 and D4 alone",f,n,KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED);
    show("the bit of D1 and D2",f,n,KUI_VMU_NATIVE_LAYOUT_RULES_D12);
    show("both bits",f,n,KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED);
    f[n-1u]^=1u;show("both bits, last byte changed",f,n,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED);
    return 0;
}
