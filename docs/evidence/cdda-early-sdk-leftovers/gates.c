/* SPDX-License-Identifier: GPL-3.0-only */
/* Host probe: each production gate of K-UI's record builder, for one program read in place. Prints results only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/hash.h"
int main(int argc,char **argv){
  FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
  unsigned char *p=malloc(L);if(fread(p,1,L,f)!=(size_t)L)return 2;fclose(f);
  uint32_t load=0x8c010000u;size_t n=L;
  struct kui_vmu_native_discovery d;struct kui_vmu_native_layout lay;memset(&d,0,sizeof d);memset(&lay,0,sizeof lay);
  bool lp=kui_vmu_native_discover_layout_pd109(p,n,load,&d,&lay,NULL);
  printf("layout_pd109 %d family %u submit %08x call %08x rx %08x tx %08x\n",lp,d.family,d.submit,lay.initializer_call,lay.input_values[0],lay.indices[0]);
  if(!lp){struct kui_vmu_native_discovery d2;memset(&d2,0,sizeof d2);
    printf("discover_pd109 %d submit %08x\n",(int)kui_vmu_native_discover_pd109(p,n,load,&d2,NULL),d2.submit);}
  struct kui_vmu_native_heap h;memset(&h,0,sizeof h);
  int hr=kui_vmu_native_heap_discover(p,n,load,&h);
  printf("heap %d family %u init %08x slot %08x release %08x\n",hr,h.family,h.initializer,h.initializer_slot,h.release);
  if(hr!=1)return 0;
  struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
  bool cd=kui_vmu_native_heap_call_discover(p,n,&h,&c);
  printf("call %d at %08x pool %08x+%08x\n",cd,c.call,c.entry_begin,c.entry_bytes);
  uint32_t submit=lp?d.submit:0;
  const struct kui_vmu_native_patch_window w[]={{submit,12u},{h.initializer,12u},{h.release,20u}};
  struct kui_vmu_native_exit e;memset(&e,0,sizeof e);
  bool g=kui_vmu_native_exit_discover_guarded(p,n,load,w,3u,&e);printf("exit guarded %d family %u\n",g,e.family);
  if(!g){memset(&e,0,sizeof e);bool r=kui_vmu_native_exit_discover_rules(p,n,load,w,3u,strtoul(argv[2],0,16),&e);printf("exit rules %d family %u\n",r,e.family);
   if(!r){memset(&e,0,sizeof e);bool q=kui_vmu_native_exit_discover_proof(p,n,load,w,3u,0,&e)||kui_vmu_native_exit_discover_proof(p,n,load,w,3u,strtoul(argv[2],0,16),&e);printf("exit proof %d family %u\n",q,e.family);}}
  struct kui_vmu_native_exit bare;memset(&bare,0,sizeof bare);printf("exit bare %d family %u\n",kui_vmu_native_exit_discover(p,n,load,&bare),bare.family);
  return 0;}
