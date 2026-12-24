/* SPDX-License-Identifier: GPL-3.0-only */
/* One manual page through the reader's decoder on a heap of a given size.
 * usage: read-page page.jpg heap-bytes|0 status channels [pixels.rgb565] */
#include "kui/cover_jpeg.h"
#include "kui/media_container.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *__real_malloc(size_t);
void __real_free(void *);
static struct { void *ptr; size_t bytes; } blocks[64];
static size_t heap, live, peak;
void *__wrap_malloc(size_t bytes) {
    if(heap && (bytes>heap || live>heap-bytes)) return NULL;
    void *ptr=__real_malloc(bytes);
    unsigned i=0;
    while(i<64 && blocks[i].ptr) ++i;
    assert(ptr && i<64);
    blocks[i].ptr=ptr;blocks[i].bytes=bytes;
    live+=bytes;
    if(live>peak) peak=live;
    return ptr;
}
void __wrap_free(void *ptr) {
    if(!ptr) return;
    unsigned i=0;
    while(i<64 && blocks[i].ptr!=ptr) ++i;
    assert(i<64);
    live-=blocks[i].bytes;blocks[i].ptr=NULL;
    __real_free(ptr);
}
/* The JPEG decoder never grows a block. */
void *__wrap_realloc(void *ptr,size_t bytes) {(void)ptr;(void)bytes;abort();}
FRESULT f_read(FIL *file,void *out,UINT bytes,UINT *got) {(void)file;(void)out;(void)bytes;(void)got;abort();}
FRESULT f_lseek(FIL *file,FSIZE_t at) {(void)file;(void)at;abort();}

int main(int argc,char **argv) {
    assert(argc==5 || argc==6);
    static uint8_t page[KUI_MANUAL_PAGE_BYTES_MAX];
    static uint16_t out[1344u*1024u];
    FILE *f=fopen(argv[1],"rb");
    assert(f);
    size_t size=fread(page,1,sizeof(page),f);
    assert(size && feof(f) && !fclose(f));
    heap=(size_t)strtoul(argv[2],NULL,10);
    uint8_t *pixels=NULL;
    unsigned w=1,h=1,channels=1;
    enum kui_cover_image_status status=kui_manual_jpeg_decode(page,size,&pixels,&w,&h,&channels);
    heap=0;
    if(status!=(enum kui_cover_image_status)atoi(argv[3]) || channels!=(unsigned)atoi(argv[4])) {
        fprintf(stderr,"%s with a heap of %s: %s, %u channels\n",argv[1],argv[2],
                kui_cover_image_status_text(status),channels);
        return 1;
    }
    if(status!=KUI_COVER_IMAGE_OK) assert(!pixels && !w && !h && !live);
    else {
        assert(pixels && kui_manual_dimensions(w,h));
        for(size_t i=0;i<(size_t)w*h;++i) {
            const uint8_t *p=pixels+i*channels;
            out[i]=channels==2?((const uint16_t *)pixels)[i]:
                (uint16_t)((p[0]&0xf8u)<<8 | (p[1]&0xfcu)<<3 | p[2]>>3);
        }
        kui_cover_image_free(pixels);
        assert(!live);
        if(argc==6) {
            f=fopen(argv[5],"wb");
            assert(f && fwrite(out,2,(size_t)w*h,f)==(size_t)w*h && !fclose(f));
        }
    }
    printf("%zu\n",peak);
    return 0;
}
