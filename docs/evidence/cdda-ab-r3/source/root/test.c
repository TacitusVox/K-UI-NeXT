// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "kui/boot_image.h"
#include "kui/storage_policy.h"
#include "kui/update.h"
#include "kui/update_boot.h"
#include "kui/update_handoff.h"
#include "kui/ext4_boot.h"
#include "kui/media.h"
#include "kui/runtime_module_bundle.h"
#define GAME (argv[9])
#define BOOT "0:/KUI/boot.kui"
#define REPORT "0:/KUI/SURVEY/STREAM.TXT"
static uint8_t *disk;
static size_t length;
static bool locked;
static uint64_t blocks(void *u){(void)u;return length/512u;}
static int readblk(void *u,uint32_t n,size_t cnt,uint8_t *p){
    assert((uint64_t)n+cnt<=blocks(u));memcpy(p,disk+512ul*n,512ul*cnt);return 0;
}
static int writeblk(void *u,uint32_t n,size_t cnt,const uint8_t *p){
    assert(!locked && (uint64_t)n+cnt<=blocks(u));memcpy(disk+512ul*n,p,512ul*cnt);return 0;
}
static int syncblk(void *u){(void)u;return 0;}
static struct kui_media_ops media={NULL,blocks,readblk,writeblk,syncblk};
uint32_t kui_clock_fattime(void) {return ((2026u-1980u)<<25)|(12u<<21)|(17u<<16);}
static void logger(const char *format,...){(void)format;}
static bool cancel(void){return false;}
enum kui_ext4_boot_result kui_ext4_boot_read_path(const struct kui_media_ops *m,
    const char *p,struct kui_runtime_image *o,kui_log_fn log,kui_cancel_fn fn){
    (void)m;(void)p;(void)o;(void)log;(void)fn;abort();
}
static void put(const char *dst,const void *p,size_t bytes){
    FIL f;UINT n;
    assert(f_open(&f,dst,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK && f_write(&f,p,bytes,&n)==FR_OK && n==bytes && f_close(&f)==FR_OK);
}
static uint8_t *slurp(const char *path,size_t *bytes){
    FILE *s=fopen(path,"rb");assert(s && !fseek(s,0,SEEK_END));
    long n=ftell(s);assert(n>0 && !fseek(s,0,SEEK_SET));*bytes=n;
    uint8_t *p=malloc(*bytes);assert(p && fread(p,1,*bytes,s)==*bytes && !fclose(s));return p;
}
static void copy(const char *dst){
    size_t n;uint8_t *p=slurp(dst+3,&n);put(dst,p,n);free(p);
}
int main(int argc,char **argv){
    assert(argc>=10);disk=slurp(argv[1],&length);
    FATFS fs; kui_media_set(&media);assert(kui_mount(&fs,logger));
    assert(f_mkdir("0:/KUI")==FR_OK && f_mkdir("0:/KUI/apps")==FR_OK && f_mkdir("0:/KUI/apps/games")==FR_OK);
    assert(f_mkdir("0:/KUI/SURVEY")==FR_OK && f_mkdir(KUI_UPDATE_SYSTEM)==FR_OK);
    struct kui_update_activation act={.sequence=75,.selected="60a6b7883f40",.manifest_sha256={1}};
    uint8_t encoded[128];assert(kui_update_activation_encode(&act,encoded));
    put(KUI_UPDATE_ACTIVE0,encoded,sizeof(encoded));put(REPORT,"survey sentinel",15);
    copy(BOOT);copy(KUI_RUNTIME_PATH);copy(GAME);for(int i=10;i<argc;i++)copy(argv[i]);
    assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);locked=true;
    enum kui_boot_mode mode=argv[2][0]=='a'?kui_boot_autostart_mode(false):KUI_BOOT_MODE_NORMAL;
    assert(!strcmp(kui_boot_image_mode_path(mode,0),argv[2][0]=='a'?BOOT:KUI_RUNTIME_PATH));
    struct kui_runtime_image image={0};
    assert(kui_boot_image_read_mode(&media,KUI_STORAGE_SCI,mode,&image,logger,cancel)==KUI_RUNTIME_OK);
    assert(image.data && !strcmp(image.info.build,argv[3]) && image.info.crc32==strtoul(argv[4],0,16));
    const uint8_t *p=image.data;
    int matches=0;
    for(uint32_t i=0;i+sizeof(struct kui_storage_boot_marker)<=image.info.payload_bytes;i+=4) {
        struct kui_storage_boot_marker m;
        memcpy(&m,p+i,sizeof m);
        if(kui_storage_boot_transport(&m)==KUI_STORAGE_SCI)++matches;
    }
    assert(matches==1 && kui_update_handoff_empty(image.data,image.info.payload_bytes,NULL));
    size_t off=strtoull(argv[7],NULL,10), len=strtoull(argv[8],NULL,10);
    assert(off<image.info.payload_bytes && len<=image.info.payload_bytes-off);
    const uint8_t *bundle=p+off;
    assert(!kui_runtime_module_bundle_claims_view(bundle,len,GAME));
    uint32_t members;memcpy(&members,bundle+16,sizeof members);
    for(uint32_t i=0;i<members;++i){
        char path[112];
        int n=snprintf(path,sizeof path,"0:/KUI/%s",bundle+96+128*i);
        assert(n>0 && n<(int)sizeof path && !strstr(path,"cdda"));
        struct kui_runtime_image embedded={0};bool handled=false;
        assert(kui_runtime_module_bundle_read_view(bundle,len,path,&embedded,cancel,&handled)==KUI_RUNTIME_OK && handled);
        kui_runtime_free(&embedded);
    }
    kui_update_boot_require_engine(KUI_UPDATE_ENGINE_CURRENT);kui_update_boot_reset();
    kui_runtime_free(&image);kui_media_set(&media);assert(kui_mount(&fs,logger));
    char actual[128],bank[13];uint8_t digest[32];
    assert(kui_update_effective_snapshot(bank,digest)==1 && !bank[0]);
    assert(kui_update_runtime_resolve(GAME,actual,sizeof actual,NULL) && !strcmp(actual,GAME));
    assert(kui_runtime_read(GAME,&image,logger,cancel)==KUI_RUNTIME_OK);
    assert(image.data && !strcmp(image.info.build,argv[5]) && image.info.crc32==strtoul(argv[6],0,16));
    printf("%s GUI=%s/%s ROOT=%s %s/%08X writes=0 PASS\n",argv[2],argv[3],argv[4],actual,image.info.build,image.info.crc32);
    kui_runtime_free(&image);assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);free(disk);return 0;
}
