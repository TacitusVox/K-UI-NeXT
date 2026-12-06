/* Round 2's check of the installed CD music reader: K-UI's own functions (native_exit_rule_capability.h, compiled
 * with K-UI's recipe value of KUI_NATIVE_DATA_WORD_PROOF) read the packaged module's payload as games_native_cache.inc
 * does (package->data, payload_bytes, dual). usage: xrl MODULE.kui */
#include <stdio.h>
#include <stdlib.h>
#include "kui/native_exit_rule_capability.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static unsigned char b[1u<<20];size_t n=fread(b,1,sizeof b,f);fclose(f);
    if(n<64u+KUI_NATIVE_EXIT_RULE_OFFSET+16u) return 2;
    size_t payload=(size_t)b[16]|(size_t)b[17]<<8|(size_t)b[18]<<16|(size_t)b[19]<<24;   /* runtime_package.py envelope */
    if(payload!=n-64u) {printf("envelope payload %zu != %zu\n",payload,n-64u);return 1;}
    uint32_t published=kui_native_exit_rules_published(b+64,payload);
    uint32_t dual=kui_native_exit_rules_allowed(b+64,payload,true),plain=kui_native_exit_rules_allowed(b+64,payload,false);
    printf("published 0x%02x, allowed as the combined reader 0x%02x, as another module 0x%02x, K-UI's proof switch %d\n",
        (unsigned)published,(unsigned)dual,(unsigned)plain,KUI_NATIVE_DATA_WORD_PROOF);
    return !(published==0x3fu && dual==0x3fu && plain==0u);
}
