/* stage.c : host only. K-UI's own hand-over code (src/loader/native_game_vga_stage.inc, included as it is) with the study's rows,
 * over the real programs: identify on the whole file, then the size that K-UI's readers go on with, then the hand-over.
 * Input lines: name<TAB>IP.BIN<TAB>program. The cable and the console's country are set as on a US console with a TV cable. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "kui/retail_loader_layout.h"
#include "kui/vmu_native_program.h"
static uint32_t exec_bytes, boot_crc;
static char shown[1024];
static void retail_display_line(const char *s) { strcat(shown," ["); strcat(shown,s); strcat(shown,"]"); }
#include "native_game_vga_stage.inc"
static uint8_t *rd(const char *p,size_t *n){FILE *f=fopen(p,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);uint8_t *b=malloc(*n+4);if(fread(b,1,*n,f)!=*n){}fclose(f);return b;}
static uint32_t crc(const uint8_t *b,size_t n){static uint32_t t[256];if(!t[1])for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?c>>1^0xedb88320u:c>>1;t[i]=c;}uint32_t c=~0u;for(size_t i=0;i<n;i++)c=t[(c^b[i])&255]^c>>8;return ~c;}
static void *fix(uintptr_t at,size_t n){void *p=mmap((void *)at,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);if(p!=(void *)at){perror("map");exit(2);}return p;}
int main(int argc,char **argv){
    const char *region=argc>1?argv[1]:"00110";unsigned cable=argc>2?(unsigned)atoi(argv[2]):3u;
    uint8_t *x=fix(KUI_RETAIL_EXEC_ADDRESS,0xf00000);
    uint8_t *port=fix(0xff800000u,4096);uint8_t *flash=fix(0xa0210000u,0x10000);
    *(uint32_t *)(void *)(port+0x2c)=0;*(uint16_t *)(void *)(port+0x30)=(uint16_t)(cable<<8);
    memcpy(flash+0xa000,region,5);
    char l[2048];
    while(fgets(l,sizeof l,stdin)){
        char *a=strtok(l,"\t\n"),*b=strtok(NULL,"\t\n"),*c=strtok(NULL,"\t\n");size_t ni,n;
        uint8_t *ip=rd(b,&ni),*f=rd(c,&n);if(!ip||!f||n>0xf00000){printf("%s missing\n",a);continue;}
        memcpy(x,f,n);exec_bytes=(uint32_t)n;boot_crc=crc(x,n);shown[0]=0;
        native_vga_identify(ip,x);native_tv60_identify(ip);
#if KUI_GAME_MEMORY_FIT
        native_memory_fit_identify(ip,x);
#endif
#if KUI_GAME_LOW_KEEP
        native_low_keep_identify(ip,x);
#endif
#if KUI_GAME_PORT_SPLIT
        native_port_split_identify(ip,x);
#endif
        size_t part=n;
#if !WHOLE
        if(!kui_vmu_native_program_extent(x,n,KUI_RETAIL_EXEC_ADDRESS,&part)) part=n;
#endif
        exec_bytes=(uint32_t)part;
        uint32_t before=crc(x,n);
        kui_native_vga_handoff();
        const char *vg=native_vga_profile?(crc(x,n)!=before?"vga-applied":"vga-NOT-APPLIED"):"-";
        unsigned others=0;
#if KUI_GAME_MEMORY_FIT
        others|=native_memory_fit_profile?1u:0u;
#endif
#if KUI_GAME_LOW_KEEP
        others|=native_low_keep_profile?2u:0u;
#endif
#if KUI_GAME_PORT_SPLIT
        others|=native_port_split_profile?4u:0u;
#endif
        /* every halfword of every matched list must be in place now */
        const struct kui_game_vga_profile *q[4]={native_tv60_profile,0,0,0};
#if KUI_GAME_MEMORY_FIT
        q[1]=native_memory_fit_profile;
#endif
#if KUI_GAME_LOW_KEEP
        q[2]=native_low_keep_profile;
#endif
#if KUI_GAME_PORT_SPLIT
        q[3]=native_port_split_profile;
#endif
        char st[5]="----";
        for(int k=0;k<4;k++) if(q[k]) {
            size_t ok=0;for(size_t i=0;i<q[k]->count;i++){const uint8_t *at=x+q[k]->edits[i].offset;if((uint16_t)(at[0]|at[1]<<8)==q[k]->edits[i].replacement)ok++;}
            st[k]=ok==q[k]->count?'Y':ok?'p':'n';
        }
        printf("%s\t%08x\t%zu\t%s\t%u\t%s\t%s\n",a,crc(x,n),n-part,st,others,shown,vg);
        free(ip);free(f);
    }
    return 0;
}
