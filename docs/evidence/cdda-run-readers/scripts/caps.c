/* Prints what K-UI reads from a reader file: its published rule bits, capability records, descriptor and map slots. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_background_route.h"
#include "kui/native_exit_rule_capability.h"
int main(int c,char**v){for(int i=1;i<c;i++){FILE*f=fopen(v[i],"rb");static unsigned char b[1<<20];size_t n=fread(b,1,sizeof b,f);fclose(f);
 unsigned char*p=b+64;n-=64;size_t at=0;int t=kui_native_dual_title_descriptor_find(p,n,&at);int d=t==1?t:kui_native_dual_descriptor_find(p,n,&at);
 printf("rules %08x title %d desc %d session %d cart_match %d bg_match %d words",(unsigned)kui_native_exit_rules_published(p,n),t,d,kui_native_session_descriptor_find(p,n,NULL),kui_native_cart_module_matches(KUI_RETAIL_READER_ASYNC,p,n),kui_native_background_module_matches(KUI_RETAIL_READER_ASYNC,p,n));
 for(int k=0;k<16;k++)printf(" %x",(unsigned)kui_native_dual_u32(p+at+4*k));
 const char*m[]={"KUIHAP01","KUIEXR01"};for(int k=0;k<2;k++){int q=0;for(size_t j=0;j+8<=n;j++)q+=!memcmp(p+j,m[k],8);printf(" %s:%d",m[k],q);}
 puts("");}}
