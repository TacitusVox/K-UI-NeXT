/* SPDX-License-Identifier: GPL-3.0-only */
/* Round 3's check of the CD music reader's record (docs/cdda-groups-b-d-after-e1-study.md), from E1's xrl.c:
 * K-UI's own functions (native_exit_rule_capability.h, compiled with K-UI's games_retail.o values of
 * KUI_NATIVE_DATA_WORD_PROOF, KUI_NATIVE_HEAP_V201, KUI_NATIVE_HEAP_V201_ALLOWED and
 * KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED) read the packaged module's payload as games_native_cache.inc does.
 * usage: xrl MODULE.kui            the new reader: publishes 0xC00001FF; allowed 0x1FF as the combined reader
 *                                  and 0 as another module; 2.01 and D3/D4 for the combined reader only
 *        xrl --control MODULE.kui  the low-keep reader 116aa23527c4: publishes 0x8000003F; allowed 0x3F and 0;
 *                                  2.01 for the combined reader only; no D3/D4 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_exit_rule_capability.h"
#if !KUI_NATIVE_HEAP_V201 || !KUI_NATIVE_HEAP_V201_ALLOWED || !KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED
#error "K-UI's games_retail.o values"
#endif
int main(int argc,char **argv) {
    bool control=argc==3 && !strcmp(argv[1],"--control");
    if(argc!=2 && !control) return 2;
    FILE *f=fopen(argv[argc-1],"rb");if(!f)return 2;
    static unsigned char b[1u<<20];size_t n=fread(b,1,sizeof b,f);fclose(f);
    if(n<64u+KUI_NATIVE_EXIT_RULE_OFFSET+16u) return 2;
    size_t payload=(size_t)b[16]|(size_t)b[17]<<8|(size_t)b[18]<<16|(size_t)b[19]<<24;   /* runtime_package.py envelope */
    if(payload!=n-64u) {printf("envelope payload %zu != %zu\n",payload,n-64u);return 1;}
    uint32_t published=kui_native_exit_rules_published(b+64,payload);
    uint32_t dual=kui_native_exit_rules_allowed(b+64,payload,true),plain=kui_native_exit_rules_allowed(b+64,payload,false);
    bool v201_dual=kui_native_heap_v201_allowed(b+64,payload,true),v201_plain=kui_native_heap_v201_allowed(b+64,payload,false);
    bool d3_dual=kui_native_layout_unaligned_allowed(b+64,payload,true),d3_plain=kui_native_layout_unaligned_allowed(b+64,payload,false);
    printf("published 0x%08x, allowed as the combined reader 0x%03x, as another module 0x%03x; "
        "2.01 rule as the combined reader %d, as another module %d; D3/D4 as the combined reader %d, as another "
        "module %d; K-UI's proof switch %d\n",(unsigned)published,(unsigned)dual,(unsigned)plain,v201_dual,v201_plain,
        d3_dual,d3_plain,KUI_NATIVE_DATA_WORD_PROOF);
    uint32_t want=control?UINT32_C(0x8000003f):UINT32_C(0xc00001ff),allowed=control?0x3fu:0x1ffu;
    return !(published==want && dual==allowed && plain==0u && v201_dual && !v201_plain && d3_dual==!control && !d3_plain);
}
