/* SPDX-License-Identifier: GPL-3.0-only */
/* Commit 1's host check (docs/cdda-groups-b-d-after-e1-study.md, "Host
 * checks"): the shape check takes every record the study made for families
 * 18 to 20 and refuses their mutations; K-UI's bits 0x3f admit none of them
 * from a module that publishes 0x800001ff. Built against a header set
 * without commit 1 (-DBASELINE) it shows that K-UI refusing them all.
 * Input: records.txt from records.py. */
#include <stdio.h>
#include <stdlib.h>
#include "kui/native_exit_rule_capability.h"
static unsigned checks,failures;
#define CHECK(c) do{++checks;if(!(c)){++failures;fprintf(stderr,"%s:%d: %s (program %s)\n",__FILE__,__LINE__,#c,id);}}while(0)
static struct kui_vmu_native_exit make(uint32_t family,const uint32_t e[4],uint32_t thunk) {
    struct kui_vmu_native_exit x={0};
    x.version=KUI_VMU_NATIVE_EXIT_VERSION;x.bytes=sizeof(x);x.family=family;x.count=e[3]?4u:3u;
    for(unsigned i=0;i<4u;i++)x.entries[i]=e[i];
    x.exec_thunk=thunk;return x;
}
int main(int argc,char **argv) {
    FILE *f=fopen(argc>1?argv[1]:"records.txt","r");if(!f)return 2;
    uint8_t module[0x160]={0};
    const uint8_t head[16]={'K','U','I','X','R','L','0','1',1,0,0,0,0xff,0x01,0,0x80};
    memcpy(module+KUI_NATIVE_EXIT_RULE_OFFSET,head,16u);
    char id[16];unsigned family,n=0,per[21]={0};uint32_t e[4],thunk;
    while(fscanf(f,"%15s %u %x %x %x %x %x",id,&family,&e[0],&e[1],&e[2],&e[3],&thunk)==7) {
        ++n;++per[family];
        struct kui_vmu_native_exit x=make(family,e,thunk);
        /* K-UI admits the record exactly where its own bits hold the
         * family's: none in commit 1 (0x3f). */
        CHECK(kui_native_exit_rule_admitted(module,sizeof(module),true,family)==
#ifdef BASELINE
            false);
#else
            ((KUI_NATIVE_EXIT_RULE_KUI_BITS&KUI_VMU_NATIVE_EXIT_RULE_BIT(family))!=0u));
#endif
#ifdef BASELINE
        CHECK(!kui_vmu_native_exit_shape_valid(&x));
        CHECK(KUI_VMU_NATIVE_EXIT_RULE_LAST==17u);
#else
        struct kui_vmu_native_exit m;
        CHECK(kui_vmu_native_exit_shape_valid(&x));
        CHECK(kui_native_exit_rules_published(module,sizeof(module))==0x800001ffu);
        CHECK(family==20u?x.count==4u&&!thunk:family==19u?x.count==3u&&!thunk:x.count==3u&&thunk==e[2]+76u);
        for(unsigned i=0;i<x.count;i++)CHECK(kui_vmu_native_exit_window(&x,i)==12u);
        /* A wrong count. */
        m=x;m.count--;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        m=x;m.count++;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        /* A pair distance other than 48. */
        static const uint32_t gaps[]={0u,2u,8u,46u,50u,54u,96u};
        for(unsigned i=0;i<sizeof(gaps)/sizeof(gaps[0]);i++) {
            m=x;m.entries[1]=m.entries[0]+gaps[i];CHECK(!kui_vmu_native_exit_shape_valid(&m));
        }
        m=x;m.entries[0]=0u;m.entries[1]=48u;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        /* A thunk where none belongs, or none where one does; a compact
         * thunk other than + 76. */
        if(family==18u) {
            m=x;m.exec_thunk=0u;CHECK(!kui_vmu_native_exit_shape_valid(&m));
            static const uint32_t off[]={74u,78u,106u,112u,0u};
            for(unsigned i=0;i<sizeof(off)/sizeof(off[0]);i++) {
                m=x;m.exec_thunk=m.entries[2]+off[i];CHECK(!kui_vmu_native_exit_shape_valid(&m));
            }
        } else {
            m=x;m.exec_thunk=m.entries[2]+76u;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        }
        /* A fourth entry where none belongs, or none where one does. */
        m=x;m.entries[3]=family==20u?0u:e[2]+0x100u;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        m=x;m.entries[2]=0u;CHECK(!kui_vmu_native_exit_shape_valid(&m));
        /* The same record under every other rule family's number refuses
         * (the rows before 12 fix no pair distance, by design). */
        for(uint32_t other=KUI_VMU_NATIVE_EXIT_RULE_FIRST;other<=22u;other++)
            if(other!=family) {m=x;m.family=other;CHECK(!kui_vmu_native_exit_shape_valid(&m));}
#endif
    }
    fclose(f);
    if(n!=16u || per[18]!=8u || per[19]!=7u || per[20]!=1u){fprintf(stderr,"records: %u\n",n);return 1;}
    printf("%s (K-UI bits 0x%x): %u records (18: %u, 19: %u, 20: %u), %u checks, %u failures\n",
#ifdef BASELINE
        "without commit 1",
#else
        "commit 1",
#endif
        (unsigned)KUI_NATIVE_EXIT_RULE_KUI_BITS,n,per[18],per[19],per[20],checks,failures);
    return failures!=0u;
}
