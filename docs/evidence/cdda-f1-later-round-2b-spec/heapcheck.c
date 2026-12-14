/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 2b spec (host only): K-UI's own heap proofs, built from the tree's
 * src/core/vmu_native_heap.c with K-UI's defines for that object, on one program read from standard
 * input (fed by round 2's catfile.py, so this tool never opens the corpus). It prints:
 *  - the plain discovery (found, family, layout, the initializer and its cells, the slot);
 *  - every aligned word naming the initializer (the slots) and every PC-relative load of each;
 *  - for each slot, the ordinary call proof (call_discover) with nothing excused, and with the
 *    named load excused (the REVIEWED_SKIP parameter, as UT's data word is excused);
 *  - for each slot, the reviewed call proof's own pieces as kui_vmu_native_heap_reviewed_reinit runs
 *    them, the TAIL32 requirement aside (the allocator found as it finds it).
 * usage: catfile.py PROGRAM | heapcheck [SKIP_HEX]
 * build: cc -std=c11 -O1 -iquote SRC/src/core -I SRC/include DEFINES heapcheck.c SRC/src/core/hash.c
 *        SRC/src/core/vmu_native_program.c -Wl,--unresolved-symbols=ignore-in-object-files -o heapcheck
 * (two helpers of those files, the sector EDC and the exit scan, are not linked; neither is called here) */
#include <stdio.h>
#include <stdlib.h>
#include "vmu_native_heap.c"
static unsigned char image[0xc00000];
static void show_call(const char *what,int r,const struct kui_vmu_native_heap_call *c) {
    printf("  %-34s %2d",what,r);
    if(r==1) printf("  load %08x call %08x return %08x pool %08x + %08x",
        c->load,c->call,c->return_pr,c->entry_begin,c->entry_bytes);
    printf("\n");
}
int main(int argc,char **argv) {
    size_t n=fread(image,1,sizeof(image),stdin);
    const uint32_t base=0x8c010000u,skip=argc>1?(uint32_t)strtoul(argv[1],NULL,16):0u;
    struct kui_vmu_native_heap h;
    int r=kui_vmu_native_heap_discover(image,n,base,&h);
    printf("bytes %zu discover %d\n",n,r);
    /* The allocator(s), as kui_vmu_native_heap_reviewed_reinit finds them. */
    struct kui_vmu_native_heap found={0};unsigned count=0;
    for(size_t at=0;at<n && n-at>=0x1d0u;at+=2u) {
        uint16_t op=h16(image+at);
        bool dispatch=op==0x2fe6u && h16(image+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap t={0};
        if(dispatch?!candidate(image,n,base,at,&t):!direct_candidate(image,n,base,at,&t)) continue;
        count++;found=t;
        printf("allocator %u: family %u layout %u initializer %08x allocate %08x release %08x\n"
               "  begin_cell %08x begin_copy_cell %08x bytes_cell %08x sentinel %08x cursor_cell %08x\n",
            count,t.family,t.layout,t.initializer,t.allocate,t.release,
            t.begin_cell,t.begin_copy_cell,t.bytes_cell,t.sentinel,t.cursor_cell);
    }
    if(count!=1u) {printf("allocators %u: stop\n",count);return 0;}
    for(size_t at=0;at+4u<=n;at+=4u) {
        uint32_t v=h32(image+at),slot=base+(uint32_t)at;
        if(!span(v,2u) || phys(v)!=phys(found.initializer)) continue;
        printf("slot %08x holds %08x\n",slot,v);
        unsigned words=0;
        for(size_t i=0;i+4u<=n;i+=4u) if(span(h32(image+i),4u) && phys(h32(image+i))==phys(slot)) words++;
        printf("  aligned words naming the slot: %u\n",words);
        for(size_t i=0;i+2u<=n;i+=2u) {
            uint16_t o=h16(image+i);uint32_t pc=base+(uint32_t)i;
            if((o&0xf000u)==0xd000u && phys(((pc+4u)&~3u)+4u*(o&255u))==phys(slot))
                printf("  PC-relative load at %08x into r%u\n",pc,(o>>8)&15u);
        }
        struct kui_vmu_native_heap t=found;struct kui_vmu_native_heap_call c={0};
        t.initializer_slot=slot;t.initializer_target=v;
        show_call("call_discover, nothing excused",call_discover(image,n,&t,&c,0u),&c);
        if(skip) {memset(&c,0,sizeof(c));
            show_call("call_discover, the named load excused",call_discover(image,n,&t,&c,skip),&c);}
    }
    return 0;
}
