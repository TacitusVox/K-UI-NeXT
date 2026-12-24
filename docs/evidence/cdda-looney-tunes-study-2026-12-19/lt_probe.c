/* SPDX-License-Identifier: GPL-3.0-only */
/* Looney Tunes study: which check of K-UI's layout and exit discovery refuses a program. Links instrumented copies
 * of src/core/vmu_native_layout.c and vmu_native_exit.c (instrument.py: each `return false;` first counts its
 * source line). Runs the production calls ge_gates runs (layout with the D12 and unaligned rule bits; the bare exit
 * discovery) and prints, per call, each refusing line with its function and count. Addresses and counts only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_exit.h"
#define MAXL 4000
static unsigned hits[MAXL];static const char *names[MAXL];
void lt_hit(int line,const char *f) {if(line>0 && line<MAXL) {hits[line]++;names[line]=f;}}
static void dump(const char *what,int lo,int hi) {
    printf("== %s\n",what);
    for(int i=lo;i<hi;i++) if(hits[i]) printf("  line %d %s: %u\n",i,names[i],hits[i]);
    memset(hits,0,sizeof hits);
}
int main(int argc,char **argv) {
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *img=malloc(n);if(fread(img,1,n,f)!=(size_t)n) return 2;fclose(f);
    /* Optional second argument: examine only this many leading bytes (a cut extent). */
    if(argc>2) {long c=strtol(argv[2],NULL,0);if(c>0 && c<n) n=c;}
    printf("examined bytes %ld\n",n);
    const uint32_t load=0x8c010000u;
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    int dr=(int)kui_vmu_native_discover(img,n,load,&d);
    printf("driver %d family %u initializer %08x submit %08x completion_call %08x manager_cell %08x lock_cell %08x\n",
        dr,d.family,d.initializer,d.submit,d.completion_call,d.manager_cell,d.lock_cell);
    memset(hits,0,sizeof hits);
    struct kui_vmu_native_discovery rd;struct kui_vmu_native_layout rl;uint32_t rule=0;
    bool lay=kui_vmu_native_discover_layout_rules(img,n,load,&rd,&rl,NULL,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
    printf("layout %s rule %u",lay?"found":"refused",rule);
    if(lay) printf(" initializer_call %08x wrapper %08x rx %08x tx %08x gun %08x t1 %08x t2 %08x",rl.initializer_call,
        rl.initializer_wrapper,rl.rx_base,rl.tx_base,rl.gun_flag,rl.timer1_callback,rl.timer2_callback);
    printf("\n");
    dump("layout refusals (layout file lines)",1,MAXL);
    struct kui_vmu_native_exit e;
    bool ex=kui_vmu_native_exit_discover(img,n,load,&e);
    printf("exit_bare %s",ex?"found":"refused");
    if(ex) printf(" family %u entries %08x %08x %08x cleanup %08x",e.family,e.entries[0],e.entries[1],e.entries[2],e.cleanup);
    printf("\n");
    dump("exit refusals (exit file lines)",1,MAXL);
    /* The rules call K-UI makes after the bare one (families 12 and up; 0x37ff as ge_gates). */
    memset(&e,0,sizeof e);
    bool er=kui_vmu_native_exit_discover_rules(img,n,load,NULL,0,0x37ffu,&e);
    printf("exit_rules %s",er?"found":"refused");
    if(er) printf(" family %u count %u entries %08x %08x %08x %08x cleanup %08x",e.family,e.count,e.entries[0],e.entries[1],e.entries[2],e.entries[3],e.cleanup);
    printf("\n");
    dump("exit rules refusals (exit file lines)",1,MAXL);
    free(img);return 0;
}
