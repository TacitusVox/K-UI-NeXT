/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 round 2, checks 2 and 2b (docs/cdda-early-sdk-pd107-spec.md 5): the stage's early_family() on one of
 * the owner's programs, read in place. src/core/native_sdk_sci_route.c is included whole and unchanged from the
 * tree named by ROUTE_C; build with the stage's switches (KUI_NATIVE_SCI_EARLY_LOOP, KUI_NATIVE_SCI_EARLY_UNROLLED).
 * usage: sci_table PROGRAM                      early_family() on the file
 *        sci_table PROGRAM NESTING STACK_TOP    2b: first the nesting arm's stores applied to a private copy, as
 *            nest107.txt names them: both template words <- NESTING, event+4 <- 0, event-4 <- STACK_TOP (hex)
 * Prints one JSON line: the answer, the plain handler, the nesting handler proved, the one selected. */
#include <stdio.h>
#include <stdlib.h>
#include ROUTE_C
static void w32(uint8_t *p,uint32_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
int main(int argc,char **argv) {
    if(argc!=2 && argc!=4) return 2;
    const uint32_t load=0x8c010000u;
    uint8_t *file=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    size_t bytes=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    const size_t extent=bytes; /* the whole file, as the CART round's nesting_roles.c reads it */
    struct early_family e;memset(&e,0,sizeof e);
    int r=early_family(file,extent,load,&e);
    if(argc==4) {
        if(r!=1) {printf("{\"applied\":false,\"early_family_file\":%d}\n",r);return 0;}
        const uint32_t nesting=(uint32_t)strtoul(argv[2],NULL,16),top=(uint32_t)strtoul(argv[3],NULL,16);
        const size_t event=(e.event&0x1fffffffu)-(load&0x1fffffffu);
        w32(file+e.stub_at-EARLY_STUB_BYTES+0x30u,nesting);w32(file+e.stub_at+0x30u,nesting);
        w32(file+event+4u,0u);w32(file+event-4u,top);
        printf("{\"applied\":true,\"event\":\"%08x\",\"intevt_template\":\"%08x\",\"expevt_template\":\"%08x\",",e.event,
            load+(uint32_t)e.stub_at,load+(uint32_t)(e.stub_at-EARLY_STUB_BYTES));
        memset(&e,0,sizeof e);r=early_family(file,extent,load,&e);
    } else printf("{");
    printf("\"early_family\":%d",r);
    if(r==1) printf(",\"plain\":\"%08x\",\"nesting\":\"%08x\",\"selected\":\"%08x\",\"selected_is\":\"%s\"",e.common,e.nesting,
        e.selected,e.selected==e.common?"plain":e.nesting && e.selected==e.nesting?"nesting":"other");
    printf("}\n");
    free(file);return 0;
}
