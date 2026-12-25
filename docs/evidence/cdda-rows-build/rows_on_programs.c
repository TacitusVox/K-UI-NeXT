/* SPDX-License-Identifier: GPL-3.0-only */
/* Every list of the reader "rows", through the reader's own headers with its switches (rows_on_programs.sh), on every
 * program given: which lists a program gets, by its whole identity; that the old halfwords are there; what the program is
 * after the lists, in the order of the reader's hand-over; and that no list of one program takes another one.
 * usage: rows_on_programs ID PROGRAM IP ID PROGRAM IP ...   Prints addresses, checksums and counts only. */
#include "kui/game_low_keep.h"
#include "kui/game_memory_fit.h"
#include "kui/game_port_split.h"
#include "kui/game_tv60.h"
#include "kui/native_direct_tail.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned char *load(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");if(!f)exit(2);
    fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    unsigned char *d=malloc(*n+4u);if(!d || fread(d,1,*n,f)!=*n)exit(2);
    fclose(f);return d;
}
static const struct {const char *name;const struct kui_game_vga_profile *rows;size_t count;} tables[]={
    {"memory fit",kui_game_memory_fit_profiles,sizeof(kui_game_memory_fit_profiles)/sizeof(kui_game_memory_fit_profiles[0])},
    {"low area",kui_game_low_keep_profiles,sizeof(kui_game_low_keep_profiles)/sizeof(kui_game_low_keep_profiles[0])},
    {"sound ports",kui_game_port_split_profiles,sizeof(kui_game_port_split_profiles)/sizeof(kui_game_port_split_profiles[0])},
    {"60 Hz",kui_game_tv60_profiles,sizeof(kui_game_tv60_profiles)/sizeof(kui_game_tv60_profiles[0])}};
/* Every old halfword of the row, in this program (any size). */
static bool fits(const struct kui_game_vga_profile *p,const unsigned char *d,size_t n) {
    for(size_t e=0;e<p->count;e++)
        if(p->edits[e].offset+2u>n || (d[p->edits[e].offset]|d[p->edits[e].offset+1u]<<8)!=p->edits[e].expected)return false;
    return true;
}
int main(int argc,char **argv) {
    unsigned programs=0,got=0,near=0,wrong=0;
    for(int a=1;a+2<argc;a+=3,programs++) {
        size_t n,ipn;unsigned char *d=load(argv[a+1],&n),*ip=load(argv[a+2],&ipn),*was=malloc(n);
        const uint32_t crc=kui_crc32(0,d,n);memcpy(was,d,n);
        const struct kui_game_vga_profile *row[4]={kui_game_memory_fit_candidate(ip,(uint32_t)n,crc),
            kui_game_low_keep_candidate(ip,(uint32_t)n,crc),kui_game_port_split_candidate(ip,(uint32_t)n,crc),
            kui_game_tv60_candidate(ip,(uint32_t)n,crc)};
        const struct kui_native_direct_tail *tail=kui_native_direct_tail_size(n);
        for(unsigned t=0;t<4u;t++)for(size_t i=0;i<tables[t].count;i++) {
            const struct kui_game_vga_profile *p=&tables[t].rows[i];
            if(p==row[t]) {if(!fits(p,d,n)) {printf("%s: %s: an old halfword is not there\n",argv[a],tables[t].name);wrong++;}}
            else {
                /* another program's list: the reader's apply must write nothing, whatever the halfwords are */
                if(fits(p,d,n))near++;
                if(kui_game_memory_fit_apply(p,d,(uint32_t)n,crc) || memcmp(d,was,n)) {printf("%s: takes a list of %s\n",argv[a],p->product);wrong++;}
            }
        }
        if(row[0] || row[1] || row[2] || row[3] || tail) {
            got++;printf("%-5s %8zu %08X",argv[a],n,(unsigned)crc);
            for(unsigned t=0;t<3u;t++)if(row[t]) {
                if(!kui_game_memory_fit_apply(row[t],d,(uint32_t)n,crc)) {printf(" NOT APPLIED");wrong++;}
                printf(" | %s %s, %zu halfwords",tables[t].name,row[t]->product,row[t]->count);
            }
            if(memcmp(d,was,n))printf(" | then %08X",(unsigned)kui_crc32(0,d,n));
            if(row[3]) {
                if(!kui_game_memory_fit_apply(row[3],d,(uint32_t)n,crc)) {printf(" NOT APPLIED");wrong++;}
                printf(" | on a TV cable, console not European: %s %s, %zu halfwords, then %08X",tables[3].name,row[3]->product,row[3]->count,(unsigned)kui_crc32(0,d,n));
            }
            if(tail)printf(" | six-byte row %s",kui_native_direct_tail_suffix(tail,was,n-6u)?"taken":"not taken");
            printf("\n");
        }
        free(d);free(ip);free(was);
    }
    printf("%u programs; %u with a list or a six-byte row; %u lists of another program whose old halfwords happen to be there; %u wrong\n",
        programs,got,near,wrong);
    return wrong!=0;
}
