/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music group E round 1, check 3 on the originals (docs/cdda-group-e-round-1-spec.md 4 item 1): K-UI's layout
 * proof, kui_vmu_native_discover_layout_rules(), on each program given, over the bytes the launch check proves (the
 * executable extent, cut to a zero-tail row's prefix where a row lists it), with the rule bits 0, UNALIGNED, D12 and
 * D12|UNALIGNED. Prints, per program and bits: whether a layout is found, the rule that found it, the root's call,
 * and whether both raw buffers are 4-aligned. Built in a K-UI tree with the layout rules, with and without
 * KUI_NATIVE_ENTRY_ROOT. Never program bytes.
 * usage: d9_probe "ID<TAB>PATH" lines on stdin */
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_heap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    char line[1400];
    while(fgets(line,sizeof(line),stdin)) {
        line[strcspn(line,"\n")]=0;char *tab=strchr(line,'\t');if(!tab) return 2;*tab=0;
        FILE *f=fopen(tab+1,"rb");if(!f) return 2;
        fseek(f,0,SEEK_END);long z=ftell(f);rewind(f);
        uint8_t *p=malloc((size_t)z);if(!p || fread(p,1,(size_t)z,f)!=(size_t)z) return 2;fclose(f);
        size_t n=0,cut=0;bool extent=kui_vmu_native_program_extent(p,(size_t)z,UINT32_C(0x8c010000),&n);
        if(extent && n==(size_t)z && kui_vmu_native_heap_start_row_extent(p,n,UINT32_C(0x8c010000),&cut)) n=cut;
        printf("{\"id\":\"%s\",\"file\":%ld,\"extent\":%s,\"bytes\":%zu",line,z,extent?"true":"false",n);
        const uint32_t bits[]={0u,KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,KUI_VMU_NATIVE_LAYOUT_RULES_D12,
            KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED};
        for(unsigned b=0;extent && b<4u;b++) {
            struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;uint32_t rule=0;
            bool found=kui_vmu_native_discover_layout_rules(p,n,UINT32_C(0x8c010000),&d,&l,NULL,bits[b],&rule);
            printf(",\"rules_%u\":{\"found\":%s",(unsigned)bits[b],found?"true":"false");
            if(found) printf(",\"rule\":%u,\"call\":\"%08X\",\"aligned\":%s",(unsigned)rule,(unsigned)l.initializer_call,
                (l.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 && !(l.input_values[0]&3u) && !(l.indices[0]&3u))?"true":"false");
            printf("}");
        }
        printf("}\n");free(p);
    }
    return 0;
}
