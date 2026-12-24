/* SPDX-License-Identifier: GPL-3.0-only */
/* Nested lookup scopes of the Games storage session, on the production media
 * layer and FatFs over a formatted card image. The device callbacks count
 * the read commands that actually reach the card. */
#define _POSIX_C_SOURCE 200809L
#include "kui/games_storage.h"
#include "kui/media.h"
#include "kui/storage.h"
#include "platform.h"
#include "ff.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FILES 160u
static FILE *image;
static uint64_t image_blocks;
static unsigned reads,failures;
static bool connected;

static void log_line(const char *format,...) {
    va_list args;va_start(args,format);vprintf(format,args);va_end(args);putchar('\n');
}
static void require(bool ok,const char *what) {
    if(!ok) {printf("FIXTURE FAILED: %s\n",what);exit(2);}
}
static void check(bool ok,const char *what) {
    if(!ok) {++failures;printf("FAIL %s\n",what);}
}
static uint64_t blocks(void *ctx) {(void)ctx;return image_blocks;}
static int read_image(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;++reads;
    return fseeko(image,(off_t)block*512,SEEK_SET) || fread(data,512,count,image)!=count?-1:0;
}
static int write_image(void *ctx,uint32_t block,size_t count,const uint8_t *data) {
    (void)ctx;
    return fseeko(image,(off_t)block*512,SEEK_SET) || fwrite(data,512,count,image)!=count?-1:0;
}
static int sync_image(void *ctx) {(void)ctx;return fflush(image)?-1:0;}
static const struct kui_media_ops media={NULL,blocks,read_image,write_image,sync_image};
unsigned kui_storage_active(void) {return KUI_STORAGE_SCIF;}
bool kui_sd_connect(void) {require(!connected,"one connection");connected=true;kui_media_set(&media);return true;}
void kui_sd_disconnect(void) {require(connected,"connected");connected=false;kui_media_set(NULL);}

static void title(char path[96],unsigned index) {
    snprintf(path,96,"0:/Games/Lookup scope fixture title %03u.bin",index);
}
static void put_file(const char *path,const char *text) {
    FIL file;UINT put=0;
    require(f_open(&file,path,FA_WRITE|FA_CREATE_NEW)==FR_OK,"create");
    require(f_write(&file,text,(UINT)strlen(text),&put)==FR_OK && put==strlen(text),"write");
    require(f_close(&file)==FR_OK,"close");
}
/* One flat folder long enough that a path lookup reads many of its sectors. */
static void seed(void) {
    static FATFS fs;char path[96];
    kui_media_set(&media);
    require(kui_mount(&fs,log_line),"mount for seeding");
    require(f_mkdir("0:/Games")==FR_OK,"mkdir");
    for(unsigned i=0;i<FILES;i++) {title(path,i);put_file(path,"payload");}
    require(f_mount(NULL,"0:",0)==FR_OK,"unmount after seeding");
    kui_media_set(NULL);
}
/* Card read commands one path lookup costs; the answer must never change. */
static unsigned lookup(const char *path,FSIZE_t bytes) {
    unsigned before=reads;FILINFO info;
    FRESULT result=f_stat(path,&info);
    check(result==FR_OK && info.fsize==bytes,"lookup answer");
    return reads-before;
}
static bool memo(void) {return kui_media_read_cache_active();}

int main(int argc,char **argv) {
    require(argc==2 && !setvbuf(stdout,NULL,_IONBF,0),"usage: test <image>");
    image=fopen(argv[1],"r+b");require(image!=NULL,"image");
    struct stat info;
    require(!fstat(fileno(image),&info) && info.st_size>0 && !(info.st_size%512),"image size");
    image_blocks=(uint64_t)info.st_size/512u;
    seed();
    char last[96],added[96];title(last,FILES-1u);title(added,FILES);

    kui_games_storage_hold(true);
    require(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK,"open");
    unsigned cold=lookup(last,7);
    check(cold>8u && lookup(last,7)>8u,"without a scope every lookup reads the folder from the card");

    /* An inner scope must leave the outer scope's sectors in use. */
    kui_games_storage_lookup_begin();
    check(memo(),"outer scope starts the memo");
    unsigned first=lookup(last,7);
    check(first>8u && !lookup(last,7),"a scope answers a repeated lookup from memory");
    kui_games_storage_lookup_begin();
    check(!lookup(last,7),"inner scope shares the outer scope's sectors");
    kui_games_storage_lookup_end();
    check(memo(),"inner end leaves the outer scope running");
    unsigned after_inner=lookup(last,7);
    check(!after_inner,"lookups after an inner scope still come from memory");
    kui_games_storage_lookup_end();
    check(!memo(),"outer end stops the memo");
    /* The outer end kept the sectors for the next scope. */
    kui_games_storage_lookup_begin();
    unsigned resumed=lookup(last,7);
    check(!resumed,"the next scope resumes the sectors the outer end saved");
    kui_games_storage_lookup_end();
    check(!memo(),"scope closed");
    printf("EVIDENCE lookup of the last of %u names: %u card reads without a scope, %u first in a scope, "
        "%u after a nested scope ended, %u in the next scope\n",FILES,cold,first,after_inner,resumed);

    /* A card write ends the memo. A begin at any depth restarts it empty,
     * and the outermost end still decides when it stops. */
    kui_games_storage_lookup_begin();kui_games_storage_lookup_begin();
    check(!lookup(last,7),"two levels deep, resumed");
    put_file(added,"fresh");
    check(!memo(),"a write ends the memo inside nested scopes");
    check(lookup(added,5)>8u,"after the write the new name is read from the card");
    kui_games_storage_lookup_begin();
    check(memo(),"a third level restarts the memo after the write");
    check(lookup(added,5)>8u && !lookup(added,5) && !lookup(last,7),"restarted memo holds the changed folder");
    kui_games_storage_lookup_end();check(memo(),"third level closed, two remain");
    kui_games_storage_lookup_end();check(memo(),"second level closed, one remains");
    kui_games_storage_lookup_end();check(!memo(),"first level closed");

    /* A discard closes every open scope at once. */
    kui_games_storage_lookup_begin();kui_games_storage_lookup_begin();
    kui_games_storage_lookup_discard();
    check(!memo(),"discard stops the memo");
    kui_games_storage_lookup_begin();
    check(memo() && lookup(last,7)>8u,"a scope after a discard starts empty");
    kui_games_storage_lookup_end();check(!memo(),"one end closes the scope opened after a discard");
    kui_games_storage_lookup_end();kui_games_storage_lookup_end();
    check(!memo(),"the discarded scopes' own ends stop nothing");
    kui_games_storage_lookup_begin();
    check(memo() && !lookup(last,7),"and they keep the sectors the newer scope saved");
    kui_games_storage_lookup_end();check(!memo(),"scope closed");

    /* Releasing the session does the same, and a scope opened before the
     * card is mounted is completed by the first begin that follows the mount. */
    kui_games_storage_lookup_begin();kui_games_storage_lookup_begin();
    require(kui_games_storage_release(),"release");
    check(!memo(),"release stops the memo");
    kui_games_storage_lookup_end();kui_games_storage_lookup_end();
    kui_games_storage_lookup_begin();
    check(!memo(),"no memo without a mounted card");
    require(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK,"reopen");
    kui_games_storage_lookup_begin();
    check(memo() && lookup(last,7)>8u && !lookup(last,7),"inner begin after the mount starts the memo");
    kui_games_storage_lookup_end();
    check(memo() && !lookup(last,7),"the scope opened before the mount keeps it running");
    kui_games_storage_lookup_end();check(!memo(),"scope closed");

    /* Another owner's memo (the VMU pages keep their own) is left alone. */
    static _Alignas(32) uint8_t foreign[16u*(512u+sizeof(uint32_t))];
    require(kui_media_read_cache_begin(foreign,sizeof(foreign)),"foreign memo");
    kui_games_storage_lookup_begin();kui_games_storage_lookup_begin();
    kui_games_storage_lookup_end();kui_games_storage_lookup_end();
    check(memo(),"nested scopes do not end another owner's memo");
    kui_media_read_cache_end();
    kui_games_storage_lookup_begin();check(memo(),"own memo after the foreign one ended");
    kui_games_storage_lookup_end();check(!memo(),"scope closed");

    require(kui_games_storage_release() && !connected,"final release");
    kui_games_storage_hold(false);
    require(!fclose(image),"close image");
    if(failures) {printf("FAILED %u checks\n",failures);return 1;}
    puts("PASS nested Games lookup scopes");
    return 0;
}
