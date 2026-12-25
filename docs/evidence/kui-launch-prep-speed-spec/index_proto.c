/* SPDX-License-Identifier: GPL-3.0-only */
/* A scratchpad prototype of the scan index's building step only (not the queries), kept as the record of the
 * spec's count: a class table, a counting walk and a filling walk (4-byte positions). It prints class sizes and
 * bytes. Not repository code: its 64K-entry table (128 KiB) misses the SH-4's operand cache; the build uses a
 * table of at most 1 KiB (spec 3.4). usage: index_proto EXECUTABLE [ID] */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {C_2FE6,C_4F22,C_420B,C_430B,C_432B,C_9028,C_P2,C_741F,C_D206,C_JSR,C_D3,C_D1,C_TRANS,C_MOVL,C_MOVW,C_WORD,CLASSES};
static const char *names[CLASSES]={"2fe6","4f22","420b","430b","432b","9028","p2","741f","d206","jsr","d3xx","d1xx","trans","movl","movw","word"};
static uint16_t table[65536];
static void exact(unsigned c,uint16_t v){table[v]|=1u<<c;}
static void masked(unsigned c,uint16_t mask,uint16_t v){for(uint32_t x=0;x<65536;x++) if((x&mask)==v) table[x]|=1u<<c;}
__attribute__((noinline)) static uint32_t *build(const uint8_t *p,size_t n,uint32_t count[CLASSES],uint32_t **list) {
    memset(table,0,sizeof(table));
    exact(C_2FE6,0x2fe6);exact(C_4F22,0x4f22);exact(C_420B,0x420b);exact(C_430B,0x430b);exact(C_432B,0x432b);
    exact(C_9028,0x9028);exact(C_741F,0x741f);exact(C_D206,0xd206);
    static const uint16_t p2[]={0x2fe6,0x6242,0x20e9,0x2f86,0x6122,0x251b};for(unsigned i=0;i<6;i++) exact(C_P2,p2[i]);
    masked(C_JSR,0xf0ff,0x400b);masked(C_D3,0xff00,0xd300);masked(C_D1,0xff00,0xd100);
    masked(C_TRANS,0xe000,0xa000);masked(C_TRANS,0xff00,0x8900);masked(C_TRANS,0xff00,0x8b00);masked(C_TRANS,0xff00,0x8d00);
    masked(C_TRANS,0xff00,0x8f00);masked(C_TRANS,0xff00,0xc700);masked(C_MOVL,0xf000,0xd000);masked(C_MOVW,0xf000,0x9000);
    memset(count,0,CLASSES*sizeof(uint32_t));
    const uint16_t *h=(const uint16_t *)p;size_t H=n/2;
    for(size_t i=0;i<H;i++){uint16_t c=table[h[i]];while(c){count[__builtin_ctz(c)]++;c&=c-1u;}}
    const uint32_t *w=(const uint32_t *)p;
    for(size_t i=0;i<n/4;i++){uint32_t v=w[i]&0x1fffffffu;if(v>=0x0c000000u && v<0x0d000000u) count[C_WORD]++;}
    size_t total=0;for(unsigned c=0;c<CLASSES;c++) total+=count[c];
    uint32_t *all=malloc(total*4u+4u),*at[CLASSES];size_t o=0;
    for(unsigned c=0;c<CLASSES;c++){list[c]=at[c]=all+o;o+=count[c];}
    for(size_t i=0;i<H;i++){uint16_t c=table[h[i]];while(c){unsigned k=__builtin_ctz(c);*at[k]++=(uint32_t)(2u*i);c&=c-1u;}}
    for(size_t i=0;i<n/4;i++){uint32_t v=w[i]&0x1fffffffu;if(v>=0x0c000000u && v<0x0d000000u) *at[C_WORD]++=(uint32_t)(4u*i);}
    return all;
}
int main(int argc,char **argv){
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
    uint8_t *p=aligned_alloc(32,(size_t)(n+32));if(fread(p,1,(size_t)n,f)!=(size_t)n)return 2;fclose(f);
    uint32_t count[CLASSES],*list[CLASSES];uint32_t *all=build(p,(size_t)n,count,list);
    size_t total=0;for(unsigned c=0;c<CLASSES;c++) total+=count[c];
    printf("{\"id\":\"%s\",\"bytes\":%ld,\"halfwords\":%ld,\"entries\":%zu,\"index_bytes\":%zu",argc>2?argv[2]:"",n,n/2,total,total*4u+sizeof(table));
    for(unsigned c=0;c<CLASSES;c++) printf(",\"%s\":%u",names[c],count[c]);
    printf("}\n");free(all);free(p);return 0;
}
