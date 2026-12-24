/* SPDX-License-Identifier: GPL-3.0-only */
/* B1 lease-home study: the condition under which K-UI's launch check sends a
 * refused program to the standalone New reader with CD music Off and New (X)
 * (src/apps/games_native_cache.inc, native_cache_standalone): the image-only
 * SDK SCI family is found. Prints the id, the answer and the family's vector.
 * usage: sci_family < "ID<TAB>PATH" lines. Never program bytes. */
#include "kui/native_sdk_sci_family.h"
#include "kui/retail_loader_layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    static unsigned char b[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab)continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f){printf("%s\topen failed\n",line);continue;}
        size_t n=fread(b,1,sizeof(b),f);fclose(f);
        struct kui_native_sdk_sci_family fam;
        int r=kui_native_sdk_sci_family_find(b,n,KUI_RETAIL_EXEC_ADDRESS,&fam);
        printf("%s\t%s\tvector %08X\n",line,r==1?"family found: standalone candidate":r==0?"no family":"ambiguous or invalid",
            (unsigned)fam.vector);
    }
    return 0;
}
