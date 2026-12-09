/* SPDX-License-Identifier: GPL-3.0-only */
/* B/D after E1 study: is each given file offset held as data by the literal island proof?
 * usage: island_at FILE OFFSET...   prints offset, island (0xffff refused), island (0xffff as alignment) */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
bool kui_proto_island_word(const void *,size_t,uint32_t,uint32_t,int);
unsigned kui_proto_data_words;
int main(int argc,char **argv) {
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    static uint8_t p[16u<<20];size_t n=fread(p,1,sizeof p,f);fclose(f);
    for(int i=2;i<argc;i++) {
        uint32_t at=(uint32_t)strtoul(argv[i],NULL,0);
        printf("%u island %d island_ffff %d\n",at,kui_proto_island_word(p,n,0x8c010000u,at,0),
               kui_proto_island_word(p,n,0x8c010000u,at,1));
    }
    return 0;
}
