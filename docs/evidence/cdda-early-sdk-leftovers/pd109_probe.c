/* SPDX-License-Identifier: GPL-3.0-only */
/* Host probe: which pd 1.09 discovery step fails. Prints step results and addresses only. */
#include "vmu_native_discovery_pd109.c" /* from TREE/src/core, via -I */
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
  FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
  uint8_t *p=malloc(L);if(fread(p,1,L,f)!=(size_t)L)return 2;fclose(f);
  uint32_t base=0x8c010000u;size_t n=L;
  for(size_t at=0;at+12<=n;at+=2){ if(!halfwords(p+at,pd109_window,6u,0u,0u)) continue;
    printf("window at %08x (mod4 %u)\n",base+(unsigned)at,(unsigned)(at&3));
    struct kui_vmu_native_discovery r={0};
    const size_t site=at;
    printf(" block_at %d\n",block_at(p,n,base,site,&r));
    if(site>=PD109_BEFORE){ const size_t s=site-PD109_BEFORE;
      printf(" block words %d; window literal 10ec %d; 0fd0 %d\n",halfwords(p+s,pd109_block,PD109_BLOCK/2u,PD109_HOLE_FIRST,PD109_HOLE_END),pc_word(p,n,site,0u,0x10ecu),pc_word(p,n,site+8u,0u,0x0fd0u));
      /* first differing halfword of the block outside the hole */
      for(size_t i=0;i<PD109_BLOCK/2u;i++){ if(i*2>=PD109_HOLE_FIRST && i*2<PD109_HOLE_END) continue;
        if(u16(p+s+2*i)!=pd109_block[i]){printf("  block differs at +%zx: %04x want %04x\n",2*i,u16(p+s+2*i),pd109_block[i]);}}
      uint32_t cell=0,lock=0; printf(" cell %d lock %d\n",pc_literal(p,n,base,site-0x88u,14u,&cell),pc_literal(p,n,base,site-0x62u,3u,&lock));
      printf(" cell %08x lock %08x\n",cell,lock);
      const size_t entry=site-PD109_ENTRY_AT; printf(" entry head %d\n",halfwords(p+entry,pd109_entry_head,16u,0u,0u));
      size_t a2; if(index_of(lock,base,n,4u,&a2)) printf(" lock word %08x (want lock+4 %08x) never stored %d\n",u32(p+a2),lock+4,lock_never_stored(p,n,base,lock));
    }
    printf(" server %d\n",server(p,n,base,site,&r));
  }
  { struct kui_vmu_native_discovery o; printf("whole %d\n",(int)kui_vmu_native_discover_pd109(p,n,base,&o,NULL)); }
  return 0;}
