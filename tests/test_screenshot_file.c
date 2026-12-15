/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/screenshot.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* A short full-width frame crosses two 32 KiB boundaries mid-scanline. */
enum { WIDTH=640, HEIGHT=35, BMP_BYTES=54+WIDTH*HEIGHT*3, BATCH=32768 };
struct entry {char name[40];uint8_t data[BMP_BYTES];size_t size;bool used;};
static struct entry entries[16];
static bool kui_folder,shots_folder,folder_is_file;
enum fault {NONE,DIR_OPEN,DIR_READ,DIR_CLOSE,MKDIR,CREATE,WRITE,SHORT_WRITE,SYNC,CLOSE,RENAME};
static enum fault fault;
static unsigned reads,opens,writes,syncs,closes,renames,unlinks;
static unsigned fail_at,write_sizes[3],allocation_attempts;
static bool low_memory;
static void *active_buffer;

void *__real_aligned_alloc(size_t alignment,size_t size);
void __real_free(void *p);
void *__wrap_aligned_alloc(size_t alignment,size_t size) {
    ++allocation_attempts;
    assert(!active_buffer && size==BATCH);
    if(low_memory)return NULL;
    active_buffer=__real_aligned_alloc(alignment,size);
    assert(active_buffer);
    return active_buffer;
}
void __wrap_free(void *p) {
    if(!p)return;
    assert(p==active_buffer);
    active_buffer=NULL;
    __real_free(p);
}

static const uint16_t frame[]={0xf800,0x07e0,0x001f,0xffff};
static const char *leaf(const char *path) {
    static const char prefix[]=KUI_SCREENSHOT_FOLDER "/";
    assert(!strncmp(path,prefix,sizeof(prefix)-1));return path+sizeof(prefix)-1;
}
static int find(const char *name) {
    for(unsigned i=0;i<16u;i++)if(entries[i].used && !strcmp(entries[i].name,name))return (int)i;
    return -1;
}
static unsigned add(const char *name) {
    assert(find(name)<0);
    for(unsigned i=0;i<16u;i++)if(!entries[i].used) {
        memset(&entries[i],0,sizeof(entries[i]));entries[i].used=true;
        snprintf(entries[i].name,sizeof(entries[i].name),"%s",name);return i;
    }
    assert(false);return 0;
}
FRESULT f_stat(const TCHAR *path,FILINFO *info) {
    memset(info,0,sizeof(*info));
    if(!strcmp(path,"0:/KUI")) {if(!kui_folder)return FR_NO_FILE;info->fattrib=AM_DIR;return FR_OK;}
    if(!strcmp(path,KUI_SCREENSHOT_FOLDER)) {
        if(!shots_folder)return FR_NO_FILE;
        info->fattrib=folder_is_file?0:AM_DIR;return FR_OK;
    }
    return find(leaf(path))<0?FR_NO_FILE:FR_OK;
}
FRESULT f_mkdir(const TCHAR *path) {
    if(fault==MKDIR)return FR_DISK_ERR;
    if(!strcmp(path,"0:/KUI"))kui_folder=true;
    else {assert(!strcmp(path,KUI_SCREENSHOT_FOLDER));assert(kui_folder);shots_folder=true;}
    return FR_OK;
}
FRESULT f_opendir(DIR *directory,const TCHAR *path) {
    assert(!strcmp(path,KUI_SCREENSHOT_FOLDER));memset(directory,0,sizeof(*directory));
    return fault==DIR_OPEN?FR_DISK_ERR:FR_OK;
}
FRESULT f_readdir(DIR *directory,FILINFO *info) {
    ++reads;memset(info,0,sizeof(*info));if(fault==DIR_READ)return FR_DISK_ERR;
    while(directory->dptr<16u) {
        unsigned index=(unsigned)directory->dptr++;
        if(entries[index].used) {snprintf(info->fname,sizeof(info->fname),"%s",entries[index].name);break;}
    }
    return FR_OK;
}
FRESULT f_closedir(DIR *directory) {(void)directory;return fault==DIR_CLOSE?FR_DISK_ERR:FR_OK;}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    assert(mode==(FA_WRITE|FA_CREATE_NEW));++opens;
    if(fault==CREATE)return FR_DISK_ERR;
    const char *name=leaf(path);if(find(name)>=0)return FR_EXIST;
    unsigned index=add(name);memset(file,0,sizeof(*file));file->obj.id=(WORD)(index+1u);return FR_OK;
}
FRESULT f_write(FIL *file,const void *data,UINT size,UINT *written) {
    ++writes;unsigned index=file->obj.id-1u;assert(index<16u);
    assert(size);
    if(writes<=3)write_sizes[writes-1]=size;
    UINT count=fault==SHORT_WRITE && writes==fail_at?size-1u:size;
    assert(entries[index].size+count<=sizeof(entries[index].data));
    memcpy(entries[index].data+entries[index].size,data,count);entries[index].size+=count;
    file->obj.objsize=entries[index].size;*written=count;
    return fault==WRITE && writes==fail_at?FR_DISK_ERR:FR_OK;
}
FRESULT f_sync(FIL *file) {(void)file;++syncs;return fault==SYNC?FR_DISK_ERR:FR_OK;}
FRESULT f_close(FIL *file) {(void)file;++closes;return fault==CLOSE?FR_DISK_ERR:FR_OK;}
FRESULT f_rename(const TCHAR *from,const TCHAR *to) {
    ++renames;int index=find(leaf(from));assert(index>=0);
    if(fault==RENAME)return FR_DISK_ERR;
    if(find(leaf(to))>=0)return FR_EXIST;
    snprintf(entries[index].name,sizeof(entries[index].name),"%s",leaf(to));return FR_OK;
}
FRESULT f_unlink(const TCHAR *path) {
    ++unlinks;int index=find(leaf(path));if(index<0)return FR_NO_FILE;
    assert(strstr(entries[index].name,".part"));entries[index].used=false;return FR_OK;
}
static void reset(void) {
    memset(entries,0,sizeof(entries));kui_folder=shots_folder=folder_is_file=false;fault=NONE;
    reads=opens=writes=syncs=closes=renames=unlinks=0;
    assert(!active_buffer);
    low_memory=false;allocation_attempts=0;fail_at=1;
}
static bool save(char path[KUI_SCREENSHOT_PATH_CAP]) {
    memset(path,'x',KUI_SCREENSHOT_PATH_CAP);
    return kui_screenshot_save_rgb565(frame,4,2,2,2,path,NULL);
}
static void successful(void) {
    reset();char path[KUI_SCREENSHOT_PATH_CAP];assert(save(path));
    assert(!strcmp(path,KUI_SCREENSHOT_FOLDER "/KUI-000001.bmp"));
    assert(kui_folder && shots_folder && opens==1 && writes==3 && syncs==1 && closes==1 && renames==1);
    int first=find("KUI-000001.bmp");assert(first>=0 && entries[first].size==70);
    static struct entry original;original=entries[first];
    assert(save(path) && !strcmp(path,KUI_SCREENSHOT_FOLDER "/KUI-000002.bmp"));
    assert(!memcmp(&entries[first],&original,sizeof(original)));
    add("kui-000009.bmp");add("KUI-000010.part");add("KUI-abc123.bmp");add("KUI-.bmp");
    assert(save(path) && !strcmp(path,KUI_SCREENSHOT_FOLDER "/KUI-000011.bmp"));
    assert(find("KUI-000010.part")>=0);
    reset();add("KUI-999999.bmp");add("KUI-000001.bmp");add("KUI-000002.part");
    assert(save(path) && !strcmp(path,KUI_SCREENSHOT_FOLDER "/KUI-000003.bmp"));
    assert(find("KUI-000002.part")>=0);
    puts("PASS screenshot files: numbered new captures, existing bytes retained, abandoned parts, numbering wrap");
}
static void failures(void) {
    char path[KUI_SCREENSHOT_PATH_CAP];
    for(enum fault failed=DIR_OPEN;failed<=RENAME;failed++) {
        reset();unsigned old=add("KUI-000001.bmp");entries[old].data[0]=91;entries[old].size=1;
        static struct entry original;original=entries[old];fault=failed;
        assert(!save(path) && !path[0]);assert(!memcmp(&entries[old],&original,sizeof(original)));
        assert(find("KUI-000002.bmp")<0);
        if(failed>=WRITE) {
            assert(closes==1);
            assert(failed==CLOSE?find("KUI-000002.part")>=0:find("KUI-000002.part")<0);
        } else assert(opens==0 || failed==CREATE);
    }
    reset();kui_folder=shots_folder=folder_is_file=true;
    assert(!save(path) && !path[0] && !opens);
    reset();path[0]='x';assert(!kui_screenshot_save_rgb565(frame,3,2,2,2,path,NULL));
    assert(!path[0] && !reads && !opens && !kui_folder);
    puts("PASS screenshot files: directory, open, short-write, write, sync, close and rename failures never report success");
}
static void batching(void) {
    static uint16_t pixels[WIDTH*HEIGHT];
    for(unsigned i=0;i<WIDTH*HEIGHT;i++)pixels[i]=(uint16_t)(i*137u);
    char path[KUI_SCREENSHOT_PATH_CAP];
    reset();
    assert(kui_screenshot_save_rgb565(pixels,WIDTH*HEIGHT,WIDTH,HEIGHT,WIDTH,path,NULL));
    assert(allocation_attempts==1 && !active_buffer);
    assert(writes==3 && write_sizes[0]==BATCH && write_sizes[1]==BATCH &&
           write_sizes[2]==BMP_BYTES-2*BATCH);
    int first=find("KUI-000001.bmp");
    assert(first>=0 && entries[first].size==BMP_BYTES && syncs==1 && closes==1 && renames==1);

    low_memory=true;writes=0;
    assert(kui_screenshot_save_rgb565(pixels,WIDTH*HEIGHT,WIDTH,HEIGHT,WIDTH,path,NULL));
    assert(allocation_attempts==2 && !active_buffer && writes==HEIGHT+1);
    int second=find("KUI-000002.bmp");
    assert(second>=0 && entries[second].size==BMP_BYTES);
    assert(!memcmp(entries[first].data,entries[second].data,BMP_BYTES));

    /* Hard errors and short writes must stop at the first failed batch,
     * including the final partial batch. Never retry the tail on error. */
    for(enum fault failed=WRITE;failed<=SHORT_WRITE;failed++) {
        for(unsigned at=1;at<=3;at++) {
            reset();fault=failed;fail_at=at;
            path[0]='x';
            assert(!kui_screenshot_save_rgb565(pixels,WIDTH*HEIGHT,WIDTH,HEIGHT,WIDTH,path,NULL));
            assert(!path[0] && allocation_attempts==1 && !active_buffer && writes==at);
            assert(!syncs && closes==1 && !renames && unlinks==1);
            assert(find("KUI-000001.bmp")<0 && find("KUI-000001.part")<0);
        }
    }
    puts("PASS screenshot files: two 32 KiB writes, final tail, write errors, low-memory byte parity");
}
int main(void) {successful();failures();batching();return 0;}
