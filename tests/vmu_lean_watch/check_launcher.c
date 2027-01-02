/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's own scans of a Standard module for Virtual VMU Off: the path it
 * loads, and its answer for the delivered and the test reader.
 * Usage: check_launcher DELIVERED.kui TEST.kui */
#include "kui/native_standard_route.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *module(const char *path,uint32_t *bytes) {
    FILE *f=fopen(path,"rb");uint8_t head[64];
    if(!f || fread(head,1,64,f)!=64) exit(2);
    fseek(f,0,SEEK_END);*bytes=(uint32_t)ftell(f)-64u;fseek(f,64,SEEK_SET);
    void *p=malloc(*bytes);if(fread(p,1,*bytes,f)!=*bytes) exit(2);
    fclose(f);return p;
}
int main(int n,char **a) {
    if(n!=3) return 2;
    int found[2];
    for(int i=0;i<2;i++) {
        uint32_t bytes;void *data=module(a[1+i],&bytes);
        found[i]=(int)kui_native_standard_module_find(data,bytes);
        if(kui_native_dual_descriptor_find(data,bytes,NULL) || kui_native_foreground_descriptor_find(data,bytes,NULL)) return 1;
    }
    printf("Virtual VMU Off loads %s: delivered %d, test %d (1 is the plain Standard reader, 0 is refused)\n",
        kui_native_standard_package(false),found[0],found[1]);
    return !(found[0]==KUI_NATIVE_STANDARD_PHYSICAL && found[1]==KUI_NATIVE_STANDARD_PHYSICAL);
}
