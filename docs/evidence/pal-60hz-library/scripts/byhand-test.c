/* apply FILE ADDR VALUE [ADDR VALUE] : writes FILE with K-UI's own RAM patches applied to standard output.
 * The pairs go through the record that K-UI hands to the reader and are read back from it, as on the console. */
#include "kui/game_ram_patches.h"
#include <stdio.h>
#include <stdlib.h>
static _Alignas(4) unsigned char b[13<<20];
int main(int c,char **v) {
    FILE *f=c>3?fopen(v[1],"rb"):NULL;if(!f) return 2;
    size_t n=fread(b,1,sizeof(b),f);fclose(f);
    struct kui_game_ram_patches p={0},q={0};
    for(int i=0;i<2 && 3+2*i<c;i++) p.entries[i]=(struct kui_game_ram_patch){strtoul(v[2+2*i],0,16),strtoul(v[3+2*i],0,16),true};
    struct kui_game_ram_patch_seed seed={KUI_GAME_RAM_PATCH_SEED_BLANK_WORDS};
    if(!kui_game_ram_patches_valid(&p) || !kui_game_ram_patch_seed_encode(&seed,sizeof(seed),&p,(uint32_t)n)) return 3;
    if(!kui_game_ram_patch_seed_decode(&q,&seed,sizeof(seed),(uint32_t)n) || !kui_game_ram_patches_apply(b,(uint32_t)n,&q)) return 4;
    return fwrite(b,1,n,stdout)==n?0:5;
}
