/* Rule E1's check of the CD music reader's record (docs/cdda-e1-allocator-spec.md section 5, check 7), from
 * round 2's xrl.c: K-UI's own functions (native_exit_rule_capability.h, compiled with K-UI's recipe values of
 * KUI_NATIVE_DATA_WORD_PROOF, KUI_NATIVE_HEAP_V201 and KUI_NATIVE_HEAP_V201_ALLOWED) read the packaged module's
 * payload as games_native_cache.inc does (package->data, payload_bytes, dual).
 * usage: xrl MODULE.kui            the new reader: publishes 0x8000003F; allowed 0x3F as the combined reader
 *                                  and 0 as another module; the 2.01 rule for the combined reader only
 *        xrl --control MODULE.kui  H2-A's reader: publishes 0x3F; allowed 0x3F and 0; no 2.01 rule */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_exit_rule_capability.h"
#if !KUI_NATIVE_HEAP_V201 || !KUI_NATIVE_HEAP_V201_ALLOWED
#error "K-UI's games_retail.o values: KUI_NATIVE_HEAP_V201=1 and KUI_NATIVE_HEAP_V201_ALLOWED=1"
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
    printf("published 0x%08x, allowed as the combined reader 0x%02x, as another module 0x%02x; "
        "2.01 rule as the combined reader %d, as another module %d; K-UI's proof switch %d\n",
        (unsigned)published,(unsigned)dual,(unsigned)plain,v201_dual,v201_plain,KUI_NATIVE_DATA_WORD_PROOF);
    uint32_t want=control?UINT32_C(0x3f):UINT32_C(0x8000003f);
    return !(published==want && dual==0x3fu && plain==0u && v201_dual==!control && !v201_plain);
}
