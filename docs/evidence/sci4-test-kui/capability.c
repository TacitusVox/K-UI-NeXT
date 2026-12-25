#include "kui/native_standard_route.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){for(int i=1;i<argc;i++){FILE*f=fopen(argv[i],"rb");fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
 unsigned char*w=malloc(n);if(fread(w,1,n,f)!=(size_t)n)return 2;fclose(f);
 int fg=kui_native_foreground_descriptor_find(w+64,n-64,NULL),ph=kui_native_physical_descriptor_find(w+64,n-64,NULL);
 printf("%s foreground=%d physical=%d -> %s\n",argv[i],fg,ph,(const char*[]){"REFUSED","PHYSICAL","FOREGROUND"}[kui_native_standard_module_find(w+64,n-64)]);}return 0;}
