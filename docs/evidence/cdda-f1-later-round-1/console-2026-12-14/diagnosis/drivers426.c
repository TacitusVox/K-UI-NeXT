/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): K-UI's controller-driver
 * discovery for each program given, from the delivered tree's production source (e3690f64): the executable
 * extent (or the whole file where it is not proved), kui_vmu_native_discover_layout() over it, and the driver's
 * family, lock cell and lock pointer the worker would expect (kui_vmu_native_lock_pointer), the manager cell, the
 * Maple initializer and its wrapper. Prints addresses and results only, one JSON line per program.
 * usage: drivers426 1ST_READ.BIN... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_discovery.h"
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
int main(int argc,char **argv) {
    for(int a=1;a<argc;a++) {
        size_t length=0,n=0;uint8_t *image=slurp(argv[a],&length);
        if(!image) {printf("{\"path\":\"%s\",\"unreadable\":true}\n",argv[a]);continue;}
        const uint32_t load=UINT32_C(0x8c010000);
        bool extent=kui_vmu_native_program_extent(image,length,load,&n);
        if(!extent) n=length;
        struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;memset(&d,0,sizeof d);memset(&l,0,sizeof l);
        bool found=kui_vmu_native_discover_layout(image,n,load,&d,&l);
        struct kui_vmu_native_discovery dd;memset(&dd,0,sizeof dd);
        int dr=found?KUI_VMU_NATIVE_RESOLVED:(int)kui_vmu_native_discover(image,n,load,&dd);
        if(!found && dr==KUI_VMU_NATIVE_RESOLVED) d=dd;
        printf("{\"path\":\"%s\",\"bytes\":%zu,\"extent\":%s,\"scanned\":%zu,\"layout\":%s,\"discovery\":%d",
            argv[a],length,extent?"true":"false",n,found?"true":"false",dr);
        if(found || dr==KUI_VMU_NATIVE_RESOLVED)
            printf(",\"family\":%u,\"lock_cell\":\"%08x\",\"lock_expected\":\"%08x\",\"manager_cell\":\"%08x\","
                   "\"driver_initializer\":\"%08x\",\"wrapper\":\"%08x\",\"maple_call\":\"%08x\"",
                d.family,d.lock_cell,kui_vmu_native_lock_pointer(&d),d.manager_cell,d.initializer,
                found?l.initializer_wrapper:0u,found?l.initializer_call:0u);
        printf("}\n");free(image);
    }
    return 0;
}
