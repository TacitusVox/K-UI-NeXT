/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 2b spec (host only): K-UI's exit discovery on one program read from standard input (fed by
 * round 2's catfile.py): the plain discovery, the rules pass with every rule bit K-UI knows, and the data-word proof
 * pass with none and with every bit, each with no additional window. Prints each answer and the family found.
 * usage: catfile.py PROGRAM | exitcheck
 * build: cc -std=c11 -O1 -I SRC/include -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_PD107=1
 *        exitcheck.c SRC/src/core/vmu_native_exit.c SRC/src/core/vmu_native_patch.c SRC/src/core/hash.c
 *        -Wl,--unresolved-symbols=ignore-in-object-files -o exitcheck */
#include <stdio.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/native_exit_rule_capability.h"
static unsigned char image[0xc00000];
int main(void) {
    size_t n=fread(image,1,sizeof(image),stdin);const uint32_t load=0x8c010000u;
    struct kui_vmu_native_exit e;
    memset(&e,0,sizeof(e));bool a=kui_vmu_native_exit_discover(image,n,load,&e);
    printf("bytes %zu plain %d family %u count %u\n",n,a,a?e.family:0u,a?e.count:0u);
    memset(&e,0,sizeof(e));bool b=kui_vmu_native_exit_discover_rules(image,n,load,NULL,0,KUI_NATIVE_EXIT_RULE_KUI_BITS,&e);
    printf("rules (bits %03x) %d family %u\n",(unsigned)KUI_NATIVE_EXIT_RULE_KUI_BITS,b,b?e.family:0u);
    memset(&e,0,sizeof(e));bool c=kui_vmu_native_exit_discover_proof(image,n,load,NULL,0,0u,&e);
    printf("proof (no bit) %d family %u\n",c,c?e.family:0u);
    memset(&e,0,sizeof(e));bool d=kui_vmu_native_exit_discover_proof(image,n,load,NULL,0,KUI_NATIVE_EXIT_RULE_KUI_BITS,&e);
    printf("proof (bits %03x) %d family %u\n",(unsigned)KUI_NATIVE_EXIT_RULE_KUI_BITS,d,d?e.family:0u);
    return 0;
}
