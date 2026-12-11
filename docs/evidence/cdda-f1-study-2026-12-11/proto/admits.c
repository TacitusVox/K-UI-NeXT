/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 study (host only): K-UI's reader-admission check (kui_native_reader_admits_sdk_proof, compiled with K-UI's
 * games_retail.o switches) on a record, against a packaged reader module's payload as games_native_cache.inc
 * reads it (the runtime package's 64-byte envelope, then the payload; as docs/evidence/cdda-bd-round/xrl.c).
 * Prints flags only. usage: admits MODULE.kui WIRE... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_proof_capability.h"
int main(int argc,char **argv) {
    if(argc<3) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static unsigned char b[1u<<20];size_t n=fread(b,1,sizeof b,f);fclose(f);
    if(n<64u+KUI_NATIVE_SDK_PROOF_OFFSET+16u) return 2;
    size_t payload=(size_t)b[16]|(size_t)b[17]<<8|(size_t)b[18]<<16|(size_t)b[19]<<24;
    if(payload!=n-64u) return 2;
    int bad=0;
    for(int i=2;i<argc;i++) {
        static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];struct kui_vmu_native_resolution r;
        f=fopen(argv[i],"rb");if(!f||fread(wire,1,sizeof wire,f)!=sizeof wire)return 2;fclose(f);
        if(!kui_vmu_native_resolution_cache_inspect_config(wire,sizeof wire,&r)) {printf("%s: not a record\n",argv[i]);bad=1;continue;}
        bool dual=kui_native_reader_admits_sdk_proof(b+64,payload,true,&r);
        bool other=kui_native_reader_admits_sdk_proof(b+64,payload,false,&r);
        printf("%s: exit family %u, extended proof %d, admitted as the combined reader %d, as another module %d\n",
            argv[i],(unsigned)r.exits.family,(int)kui_vmu_native_extended_sdk_proof(&r),(int)dual,(int)other);
        if(!dual) bad=1;
    }
    return bad;
}
