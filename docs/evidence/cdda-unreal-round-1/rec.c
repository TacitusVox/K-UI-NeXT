/* UT round 1 (docs/cdda-unreal-round-1.md): K-UI's record path (build_proof with round 1's rules and the data-word bit) on one program,
 * printing the record's addresses only. usage: rec STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,(size_t)length,load,&selected)?selected:(size_t)length;
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=true;
    bool ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    printf("bytes %ld extent %zu ok %d proof %d\n",length,n,ok,proof);
    if(!ok) return 1;
    const struct kui_vmu_native_discovery *d=&r->driver;
    printf("driver family %u submit %08x resume %08x init %08x completion_slot %08x completion_call %08x consumer %08x\n"
           "       manager_cell %08x lock_cell %08x gate %08x ready %08x gate_reg %08x req %08x\n",
        d->family,d->submit,d->resume,d->initializer,d->completion_slot,d->completion_call,d->consumer,
        d->manager_cell,d->lock_cell,d->gate,d->ready,d->gate_register,d->requirements);
    const struct kui_vmu_native_heap *h=&r->heap;
    printf("heap family %u layout %u init %08x slot %08x target %08x alloc %08x release %08x\n"
           "     dispatch %08x/%08x sentinel %08x cursor %08x begin_cell %08x bytes_cell %08x begin_copy %08x\n",
        h->family,h->layout,h->initializer,h->initializer_slot,h->initializer_target,h->allocate,h->release,
        h->dispatch_cell,h->dispatch_table,h->sentinel,h->cursor_cell,h->begin_cell,h->bytes_cell,h->begin_copy_cell);
    printf("call load %08x call %08x pr %08x begin %08x bytes %08x\n",r->call.load,r->call.call,r->call.return_pr,
        r->call.entry_begin,r->call.entry_bytes);
    const struct kui_vmu_native_layout *l=&r->layout;
    printf("layout init %08x wrapper %08x call %08x tx %08x rx %08x timer1 %08x timer2 %08x\n",l->initializer,
        l->initializer_wrapper,l->initializer_call,l->tx_base,l->rx_base,l->timer1_callback,l->timer2_callback);
    printf("exits family %u count %u:",r->exits.family,r->exits.count);
    for(unsigned i=0;i<r->exits.count;i++) printf(" %08x",r->exits.entries[i]);
    printf(" bios_literal %08x thunk %08x cleanup %08x\n",r->exits.bios_vector_literal,r->exits.exec_thunk,r->exits.cleanup);
    uint8_t digest[32];struct kui_vmu_native_resolution back;
    bool dig=kui_vmu_native_resolution_cache_record_digest(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,digest);
    bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,
        digest,&back) && !memcmp(&back,r,sizeof(back));
    printf("kind %u replay %d digest ",(unsigned)(wire[20]|wire[21]<<8|wire[22]<<16|(unsigned)wire[23]<<24),replay);
    for(unsigned i=0;i<32;i++) printf("%02x",digest[i]);
    printf("\n");
    return 0;
}
