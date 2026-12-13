/* SPDX-License-Identifier: GPL-3.0-only */
/* Early SDK round 1, check 1: does a decoder built without KUI_NATIVE_EARLY_SDK (the installed K-UI's
 * and every other reader's) take a family-4 record? Includes the production codec whole and walks
 * decode()'s steps one by one, so that the step that refuses is named.
 * usage: old_decode WIRE   prints one JSON line; never prints program bytes. */
#include "../../../src/core/vmu_native_resolution_cache.c"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    static uint8_t p[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    FILE *f=fopen(argv[1],"rb");if(!f || fread(p,1,sizeof p,f)!=sizeof p)return 2;fclose(f);
    struct kui_vmu_native_resolution r;uint8_t digest[32];
    bool header=!memcmp(p,magic,sizeof(magic)) && get32(p+8u)==KUI_VMU_NATIVE_RESOLUTION_CACHE_VERSION &&
        get32(p+12u)==KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES && get32(p+16u)==KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH;
    hash(p,CACHE_DIGEST_OFFSET,digest);
    bool sealed=!memcmp(digest,p+CACHE_DIGEST_OFFSET,32u);
    memset(&r,0,sizeof(r));struct cursor c={.in=p,.at=CACHE_HEADER_BYTES};
    bool codec_ok=codec(&c,&r)==CACHE_PAYLOAD_END;
    bool schema_ok=codec_ok && schema(&r);
    bool family_ok=kui_vmu_native_family_valid(r.driver.family);
    bool decoded=decode(p,sizeof p,&r,digest);
    printf("{\"header\":%s,\"sealed\":%s,\"codec\":%s,\"family\":%u,\"family_valid\":%s,\"schema\":%s,\"decode\":%s}\n",
        header?"true":"false",sealed?"true":"false",codec_ok?"true":"false",r.driver.family,
        family_ok?"true":"false",schema_ok?"true":"false",decoded?"true":"false");
    return 0;
}
