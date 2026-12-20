#include "kui/native_vmu_standard.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv){
  for(int i=1;i<argc;i++){FILE*f=fopen(argv[i],"rb");fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t*w=malloc(n);if(fread(w,1,n,f)!=(size_t)n)return 2;fclose(f);
    struct kui_runtime_image im={.data=w+64};if(kui_runtime_header(w,n,&im.info)!=KUI_RUNTIME_OK)return 3;
    size_t slot=SIZE_MAX;bool r=kui_native_vmu_standard_recognize(&im,&slot);
    printf("%s %s slot=%ld\n",argv[i],r?"ADMITTED":"refused",(long)(r?(long)slot:-1L));free(w);}
  return 0;}
