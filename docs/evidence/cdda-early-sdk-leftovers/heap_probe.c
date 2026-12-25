/* SPDX-License-Identifier: GPL-3.0-only */
/* Host probe: why the heap scan is ambiguous. Prints addresses and counts only. */
#include "vmu_native_heap.c" /* from TREE/src/core, via -I */
#include <stdio.h>
int main(int argc,char **argv){
  FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
  uint8_t *p=malloc(L);if(fread(p,1,L,f)!=(size_t)L)return 2;fclose(f);
  uint32_t base=0x8c010000u;size_t n=L;
  struct kui_vmu_native_heap out;int r=kui_vmu_native_heap_discover(p,n,base,&out);
  printf("discover %d\n",r);
  for(size_t at=0;at+0x1d0<=n;at+=2){
    uint16_t op=h16(p+at);bool dispatch=op==0x2fe6u&&h16(p+at+2)==0x6e53u;
    if(!dispatch&&op!=0x741fu)continue;
    struct kui_vmu_native_heap h={0};
    if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h))continue;
    printf("candidate at %08x family %u init %08x release %08x\n",base+(unsigned)at,h.family,h.initializer,h.release);
    for(size_t w=0;w+4<=n;w+=4){uint32_t v=h32(p+w);
      if(span(v,2u)&&phys(v)==phys(h.initializer)){
        struct kui_vmu_native_heap t=h;struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
        t.initializer_slot=base+(uint32_t)w;t.initializer_target=v;
        int cr=call_discover(p,n,&t,&c REVIEWED_SKIP(0u));
        printf("  slot %08x -> %08x call %d pool %08x+%08x at %08x\n",base+(unsigned)w,v,cr,c.entry_begin,c.entry_bytes,c.call);
      }}
  }
  return 0;}
