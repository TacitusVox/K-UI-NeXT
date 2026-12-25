/* SPDX-License-Identifier: GPL-3.0-only */
/* Optional fixture from KUI_MONACO_ONLINE_PDF. The file stays outside Git.
 * Build test_media_download.c with -DKUI_MONACO_TEST=1 and pass its path. */
#include "kui/cover_jpeg.h"
#include "kui/hash.h"

static void monaco_fixture(const char *path,size_t chunk) {
    reset();
    FILE *f=fopen(path,"rb");
    assert(f);
    test.pdf_size=fread(test.clip,1,sizeof(test.clip),f);
    assert(test.pdf_size==3169673 && feof(f) && !ferror(f));
    assert(!fclose(f));
    test.block_size=chunk;
}
static void test_monaco_manual(const char *path) {
    /* Ordinary pages retain the standard RGB output and image bounds. */
    uint8_t *rgb=NULL;
    unsigned width,height,channels;
    assert(kui_manual_jpeg_decode(cover_jpeg,sizeof(cover_jpeg),&rgb,&width,&height,&channels)
        ==KUI_COVER_IMAGE_OK);
    assert(rgb && width && height && channels==3);
    kui_cover_image_free(rgb);
    assert(kui_manual_jpeg_decode(cover_jpeg,sizeof(cover_jpeg)-1,&rgb,&width,&height,&channels)
        ==KUI_COVER_IMAGE_CORRUPT && !rgb);
    /* First JPEG starts at 5272. Force an exact boundary and a split SOI.
     * Also pass the entire file in a single callback without page RAM. */
    const size_t blocks[]={5272,5273,4093,3169673};
    for(unsigned i=0;i<sizeof(blocks)/sizeof(blocks[0]);i++) {
        monaco_fixture(path,blocks[i]);
        test.no_buffer=i==3;
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_INSTALLED);
        assert(test.saved && test.saved_length==3158099 && test.pdf_messages==1 && strstr(test.dest,".kdm"));
        struct kui_sha256 hash;
        uint8_t digest[32];
        char hex[65];
        kui_sha256_init(&hash);
        kui_sha256_update(&hash,test.saved_file,test.saved_length);
        kui_sha256_digest(&hash,digest);
        kui_hex(digest,32,hex);
        assert(!strcmp(hex,"c538b2c8899927174fd48c38be62a644818c2ae2e10f071debaeedf2786564a8"));
        assert(fetch(KUI_MEDIA_MANUAL)==KUI_MEDIA_EXISTING && test.gets==1 && test.connects==1);
    }
    FIL file;
    struct kui_media_index view;
    assert(f_open(&file,test.dest,FA_READ)==FR_OK);
    assert(kui_manual_check_pages(&file,NULL));
    assert(kui_media_container_index(&file,true,&view) && view.count==14 && f_close(&file)==FR_OK);
    unsigned peak=0;
    for(unsigned i=0;i<view.count;i++) {
        uint8_t *pixels=NULL;
        unsigned w,h,c;
        unsigned bytes=view.offsets[i+1]-view.offsets[i];
        assert(kui_manual_jpeg_decode(test.saved_file+view.offsets[i],bytes,&pixels,&w,&h,&c)==KUI_COVER_IMAGE_OK);
        assert(c==2 && w==(i==0?1341u:i==1?1321u:1326u) && h==(i==0?707u:i==1?675u:697u));
        assert(kui_manual_dimensions(w,h));
        unsigned required=w*h*c+bytes+16384u;
        if(required>peak) peak=required;
        unsigned black=0,white=0;
        for(unsigned n=0;n<w*h;n++) {
            uint16_t p=((uint16_t *)pixels)[n];
            black+=p<0x5000; white+=p>=0xb000;
        }
        assert(black>100 && white>100);
        kui_cover_image_free(pixels);
    }
    printf("PASS Monaco online PDF -> 14 JPEG spreads, KDM digest, offline reuse, RGB565 peak %u bytes\n",peak);
    for(unsigned i=0;i<10;i++) {
        monaco_fixture(path,4093);
        enum kui_media_result expected=KUI_MEDIA_MISSING;
        switch(i) {
            case 0: test.clip[35]^=1;break; /* skipped PDF data is hashed too */
            case 1: test.clip[300000]^=1;break;
            case 2: --test.pdf_size;break;
            case 3: ++test.pdf_size;break;
            case 4: test.response=KUI_HTTP_STOPPED;expected=KUI_MEDIA_STOPPED;break;
            case 5: test.response=KUI_HTTP_IDLE_TIMEOUT;expected=KUI_MEDIA_CONNECT_FAILED;break;
            case 6: test.short_write=true;expected=KUI_MEDIA_ERROR;break;
            case 7: test.validation_io_error=true;expected=KUI_MEDIA_ERROR;break;
            case 8: test.dirty=true;expected=KUI_MEDIA_ERROR;break;
            case 9: test.close_error=true;expected=KUI_MEDIA_ERROR;break;
        }
        assert(fetch(KUI_MEDIA_MANUAL)==expected);
        if(i<3) assert(test.last_reason==KUI_MEDIA_REASON_INVALID_ASSET);
        assert(!test.saved && !test.checkpoint_size && !test.book.item && test.gets<=1);
    }
    puts("PASS Monaco PDF mutation, truncation, oversize, cancellation, timeout and SD failures");
    reset();
}
