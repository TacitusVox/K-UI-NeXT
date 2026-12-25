/* SPDX-License-Identifier: GPL-3.0-only
 * refused_read.c (second reader): the reader's own disc service (src/core/retail_gd.c) with the switches of the accepted
 * reader's recipe, on the host. It gets the two kinds of read request that Speed Devils Online sends for a big file: once
 * into a block of the game's memory pool, once to the address the game has when the pool gave it nothing. A request that
 * returns 0 and leaves no command is the one the reader stops the game on (src/loader/retail_resident.c). No disc data. */
#include "kui/retail_gd.h"
#include "kui/retail_image.h"
#include <stdio.h>
#include <string.h>
#define BEGIN 0x8c010000u
#define END 0x8d000000u
#define PARAM (BEGIN+0x100u)
static uint8_t ram[END-BEGIN];
static uint8_t *map(void *u,uint32_t a,uint32_t n,int w) {(void)u;(void)w;return a>=BEGIN && a<END && n<=END-a?ram+(a-BEGIN):NULL;}
static int check(void *u,uint32_t lba,uint32_t n,uint32_t bytes) {(void)u;(void)lba;(void)n;(void)bytes;return 0;}
static int sectors(void *u,uint32_t lba,uint32_t n,uint32_t bytes,void *out) {(void)u;(void)lba;(void)n;(void)bytes;(void)out;return -1;}
static const struct kui_gd_ops ops={NULL,map,check,sectors};
static const union kui_retail_slot tracks[]={
    {.track={.start_lba=0,.end_lba=8,.control=4}},{.track={.start_lba=16,.end_lba=24,.control=0}},
    {.track={.start_lba=45000,.end_lba=549000,.control=4}}};
static struct kui_retail_gd service;
int main(void) {
    const struct {const char *what;uint32_t command,destination;} reads[]={
        {"command 17, into the pool   ",17u,0x0c3641c0u},{"command 16, into the pool   ",16u,0xac3641c0u},
        {"command 17, no block        ",17u,0x00000020u},{"command 16, no block        ",16u,0xa0000020u}};
    for(unsigned i=0;i<sizeof(reads)/sizeof(reads[0]);i++) {
        if(kui_retail_gd_init(&service,tracks,3,&ops,BEGIN,END)) return 1;
        const uint32_t p[4]={548007u+150u,64u,reads[i].destination,0u};
        for(unsigned k=0;k<16u;k++) ram[PARAM-BEGIN+k]=(uint8_t)(p[k/4u]>>(k%4u*8u));
        const int32_t r=kui_retail_gd_dispatch(&service,reads[i].command,PARAM,0,KUI_GD_REQUEST);
        printf("%s 64 sectors to %08X: %s\n",reads[i].what,(unsigned)reads[i].destination,
            r>0 && service.command?"accepted":r==0 && !service.command?"refused, the reader stops the game":"something else");
    }
    return 0;
}
