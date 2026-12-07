/* C/D study tool: for one startup program, each condition of the program extent's short-tail trim
 * (reclaimed() in src/core/vmu_native_program.c) on the tail past the last 32-byte boundary: heap and
 * pool call found with and without the tail and equal, and the plain exit check on both. Prints flags,
 * numbers and addresses only. usage: why_tail STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *p=malloc((size_t)n);if(fread(p,1,(size_t)n,f)!=(size_t)n) return 2;fclose(f);
    const uint32_t load=0x8c010000u;
    size_t tail=((load&0x1fffffffu)+(uint32_t)n)&31u,prefix=(size_t)n-tail;
    struct kui_vmu_native_heap raw,prog;struct kui_vmu_native_heap_call before,after;
    memset(&raw,0,sizeof raw);memset(&prog,0,sizeof prog);memset(&before,0,sizeof before);memset(&after,0,sizeof after);
    int h1=kui_vmu_native_heap_discover(p,(size_t)n,load,&raw);
    int c1=h1==1 && kui_vmu_native_heap_call_discover(p,(size_t)n,&raw,&before);
    int h2=kui_vmu_native_heap_discover(p,prefix,load,&prog);
    int c2=h2==1 && kui_vmu_native_heap_call_discover(p,prefix,&prog,&after);
    raw.image_bytes=(uint32_t)prefix;
    struct kui_vmu_native_exit e1,e2;
    int x_full=kui_vmu_native_exit_discover(p,(size_t)n,load,&e1);
    int x_prefix=kui_vmu_native_exit_discover(p,prefix,load,&e2);
    printf("{\"tail\":%zu,\"heap_full\":%d,\"call_full\":%d,\"heap_prefix\":%d,\"call_prefix\":%d,\"same_heap\":%d,\"same_call\":%d,"
        "\"begin\":%u,\"bytes\":%u,\"exits_full\":%d,\"exits_prefix\":%d}\n",
        tail,h1,c1,h2,c2,!memcmp(&raw,&prog,sizeof raw),!memcmp(&before,&after,sizeof before),
        before.entry_begin,before.entry_bytes,x_full,x_prefix);
    return 0;
}
