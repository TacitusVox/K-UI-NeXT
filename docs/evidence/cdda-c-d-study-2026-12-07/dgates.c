/* C/D study tool: for a group-D program, the launch gates other than the
 * driver layout, as far as the host can run them without a layout: heap,
 * call, release window, exits (guarded with no patch windows, then rules 0x3f,
 * then the data-word proof; an approximation of the record's exit pass, whose
 * windows need the layout), and the pool rules against the program extent. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_background.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    fseek(f,0,SEEK_END);long len=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *p=malloc((size_t)len);if(fread(p,1,(size_t)len,f)!=(size_t)len) return 2;fclose(f);
    const uint32_t load=0x8c010000u;size_t n=(size_t)len,ext;
    if(kui_vmu_native_program_extent(p,n,load,&ext)) n=ext;
    struct kui_vmu_native_heap h;memset(&h,0,sizeof h);
    int hr=kui_vmu_native_heap_discover(p,n,load,&h);
    struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
    int call=hr==1 && h.initializer_slot && kui_vmu_native_heap_call_discover(p,n,&h,&c);
    struct kui_vmu_native_exit e;int x=0,family=0;
    if(kui_vmu_native_exit_discover_guarded(p,n,load,NULL,0u,&e)) {x=1;family=(int)e.family;}
    else if(kui_vmu_native_exit_discover_rules(p,n,load,NULL,0u,0x3fu,&e)) {x=2;family=(int)e.family;}
    else if(kui_vmu_native_exit_discover_proof(p,n,load,NULL,0u,0u,&e) ||
            kui_vmu_native_exit_discover_proof(p,n,load,NULL,0u,0x3fu,&e)) {x=3;family=(int)e.family;}
    uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
    uint32_t pb=c.entry_begin&0x1fffffffu,end=(load&0x1fffffffu)+(uint32_t)n;
    int overlap=call && pb<end && (load&0x1fffffffu)<pb+c.entry_bytes;
    int small=call && c.entry_bytes/4u<lease+32u;
    int stage=call && pb<0x0cf00000u && pb+lease+64u>0x0ce00000u;
    printf("{\"heap\":%d,\"family\":%u,\"slot\":%d,\"call\":%d,\"pool\":%u,\"pool_bytes\":%u,\"exits\":%d,\"exit_family\":%d,\"overlap\":%d,\"small\":%d,\"meets_stage\":%d}\n",
        hr,hr==1?h.family:0u,hr==1 && h.initializer_slot!=0,call,c.entry_begin,c.entry_bytes,x,family,overlap,small,stage);
    return 0;
}
