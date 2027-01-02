/* t.c : runs K-UI's own 60 Hz list code (include/kui/game_tv60.h) with the study's rows over IP.BIN and program of each disc given on standard input (name<TAB>IP<TAB>program). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_tv60.h"
static uint8_t *rd(const char *p,size_t *n){FILE *f=fopen(p,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);uint8_t *b=malloc(*n+4);if(fread(b,1,*n,f)!=*n){}fclose(f);return b;}
static uint32_t crc(const uint8_t *b,size_t n){uint32_t c=~0u;for(size_t i=0;i<n;i++){c^=b[i];for(int k=0;k<8;k++)c=c&1?c>>1^0xedb88320u:c>>1;}return ~c;}
int main(void){
    char l[2048];
    printf("rows %u\n",(unsigned)KUI_GAME_TV60_COUNT);
    while(fgets(l,sizeof l,stdin)){
        char *a=strtok(l,"\t\n"),*b=strtok(NULL,"\t\n"),*c=strtok(NULL,"\t\n");size_t ni,n;
        uint8_t *ip=rd(b,&ni),*x=rd(c,&n);if(!ip||!x){printf("%s missing\n",a);continue;}
        uint32_t k=crc(x,n);
        const struct kui_game_vga_profile *p=kui_game_tv60_candidate(ip,(uint32_t)n,k);
        if(!p)printf("%s none %08x\n",a,k);
        else {bool ok=kui_game_tv60_apply(p,x,(uint32_t)n,k);printf("%s row %d %s %08x\n",a,(int)(p-kui_game_tv60_profiles),ok?"applied":"REFUSED",crc(x,n));}
        free(ip);free(x);
    }
    return 0;
}
