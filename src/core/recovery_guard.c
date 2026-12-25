/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/recovery_guard.h"
#include "kui/destination.h"
#include "kui/hash.h"
#include "kui/media.h"
#include "diskio.h"
#include <stdio.h>
#include <string.h>

#define GUARD_BYTES 512u
static const char guard_name[]=".kui-readback-unstable";
static const char part_name[]=".kui-readback-unstable.part";
/* A failed publication/unlink/sync can leave directory state uncertain even if the marker
 * is no longer visible through FatFs. Never interpret that absence as repair
 * authority later in this boot. Re-marking below is best effort only. */
static bool guard_uncertain;
static uint32_t get32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t *p,uint32_t n) {for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(n>>(8*i));}
static bool paths(const char *directory,char folder[KUI_DEST_JOB_CAP],char final[KUI_DEST_PATH_CAP],char part[KUI_DEST_PATH_CAP]) {
    if(!kui_destination_job_normalize(folder,directory))return false;
    int a=snprintf(final,KUI_DEST_PATH_CAP,"%s/%s",folder,guard_name);
    int b=snprintf(part,KUI_DEST_PATH_CAP,"%s/%s",folder,part_name);
    return a>0 && b>0 && a<(int)KUI_DEST_PATH_CAP && b<(int)KUI_DEST_PATH_CAP;
}
static bool present(const char *path,bool *exists) {
    FILINFO info;FRESULT r=f_stat(path,&info);*exists=r==FR_OK;
    return r==FR_OK || r==FR_NO_FILE;
}
bool kui_recovery_guard_binding(const char *folder,uint8_t result[64]) {
    struct kui_sha256 hash;kui_sha256_init(&hash);
    /* ASCII case aliases identify the same FAT folder. The actual canonical
     * spelling is retained for all filesystem operations. */
    for(const unsigned char *p=(const unsigned char *)folder;*p;++p) {
        uint8_t c=*p;if(c>='A' && c<='Z')c=(uint8_t)(c-'A'+'a');
        kui_sha256_update(&hash,&c,1);
    }
    kui_sha256_digest(&hash,result);
    uint8_t boot[512],extent[8];const struct kui_volume *volume=kui_media_volume();
    if(!volume || !volume->count || disk_read(0,boot,0,1)!=RES_OK || boot[510]!=0x55 || boot[511]!=0xaa)return false;
    put32(extent,volume->start);put32(extent+4,volume->count);kui_sha256_init(&hash);
    kui_sha256_update(&hash,extent,sizeof(extent));
    if(!memcmp(boot+3,"EXFAT   ",8)) {
        kui_sha256_update(&hash,boot+3,8);kui_sha256_update(&hash,boot+64,42);
        kui_sha256_update(&hash,boot+108,4); /* exclude dirty/usage fields */
    } else {
        kui_sha256_update(&hash,"FAT32",5);kui_sha256_update(&hash,boot+11,53);
        kui_sha256_update(&hash,boot+67,4);
    }
    kui_sha256_digest(&hash,result+32);return true;
}
enum marker_result { MARKER_IO_ERROR, MARKER_TORN, MARKER_READ };
static enum marker_result read_marker(const char *path,uint8_t data[GUARD_BYTES]) {
    FIL file;
    if(f_open(&file,path,FA_READ)!=FR_OK)return MARKER_IO_ERROR;
    enum marker_result result=MARKER_TORN;
    if(f_size(&file)==GUARD_BYTES) {
        UINT got=0;
        result=f_read(&file,data,GUARD_BYTES,&got)==FR_OK && got==GUARD_BYTES?
            MARKER_READ:MARKER_IO_ERROR;
    }
    return f_close(&file)==FR_OK?result:MARKER_IO_ERROR;
}
static bool valid_marker(const uint8_t data[GUARD_BYTES],const uint8_t identity[64]) {
    if(memcmp(data,"KUIGRD1",8) || get32(data+8)!=1 || get32(data+12)!=GUARD_BYTES ||
       (identity && memcmp(data+16,identity,64)) || get32(data+508)!=kui_crc32(0,data,508))return false;
    for(unsigned i=80;i<508;++i)if(data[i])return false;
    return true;
}
/* An interrupted write may leave a short or torn marker. A read error
 * cannot tell us whether a complete marker belongs to another job. */
static bool part_matches(const char *part,const uint8_t identity[64],uint8_t data[GUARD_BYTES]) {
    enum marker_result result=read_marker(part,data);
    if(result==MARKER_IO_ERROR)return false;
    return result==MARKER_TORN || !valid_marker(data,NULL) || !memcmp(data+16,identity,64);
}
static bool salvage_folder(const char *folder) {
    /* The ordinary scanner cannot admit unfinished salvage metadata or check
     * its journal/candidates, so it must not be offered as an unblock action. */
    static const char prefix[]="/kui/salvage/";
    for(unsigned i=0;prefix[i];++i) {
        unsigned char c=(unsigned char)folder[i];
        if(c>='A' && c<='Z')c=(unsigned char)(c-'A'+'a');
        if(c!=(unsigned char)prefix[i])return false;
    }
    return true;
}
bool kui_recovery_guard_check(const char *directory,kui_log_fn log) {
    if(guard_uncertain) {
        if(log)log("Recovery guard state uncertain; repair blocked until restart");
        return false;
    }
    char folder[KUI_DEST_JOB_CAP],final[KUI_DEST_PATH_CAP],part[KUI_DEST_PATH_CAP];bool a=false,b=false;
    if(!paths(directory,folder,final,part) || !present(final,&a) || !present(part,&b)) {
        if(log)log("Recovery guard: cannot inspect saved-read quarantine");
        return false;
    }
    if(a || b) {
        if(log) {
            if(salvage_folder(folder))
                log("Saved reads previously disagreed in %s; salvage blocked; preserve this job and see Diagnostics",folder);
            else log("Saved reads previously disagreed in %s; complete Advanced CRC repeat-read scan before continuing",folder);
        }
        return false;
    }
    return true;
}
bool kui_recovery_guard_mark(const char *directory,kui_log_fn log) {
    char folder[KUI_DEST_JOB_CAP],final[KUI_DEST_PATH_CAP],part[KUI_DEST_PATH_CAP];uint8_t data[GUARD_BYTES],identity[64],saved[GUARD_BYTES];bool exists=false;
    if(!paths(directory,folder,final,part) || !kui_recovery_guard_binding(folder,identity) || !present(final,&exists))goto failed;
    if(exists) {
        if(read_marker(final,saved)==MARKER_READ && valid_marker(saved,identity))return true;
        goto failed;
    }
    if(!present(part,&exists) || (exists && !part_matches(part,identity,saved)))goto failed;
    memset(data,0,sizeof(data));memcpy(data,"KUIGRD1",8);put32(data+8,1);put32(data+12,GUARD_BYTES);
    memcpy(data+16,identity,64);put32(data+508,kui_crc32(0,data,508));
    FIL file;if(f_open(&file,part,FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)goto failed;
    UINT put=0;bool ok=f_write(&file,data,GUARD_BYTES,&put)==FR_OK && put==GUARD_BYTES && f_sync(&file)==FR_OK;
    if(f_close(&file)!=FR_OK)ok=false;
    if(!ok || read_marker(part,saved)!=MARKER_READ || memcmp(data,saved,GUARD_BYTES) || f_rename(part,final)!=FR_OK ||
       read_marker(final,saved)!=MARKER_READ || !valid_marker(saved,identity))goto failed;
    if(log)log("Saved-read instability quarantined: %s",folder);
    return true;
failed:
    guard_uncertain=true;
    if(log)log("Cannot publish saved-read quarantine; recovery blocked until restart");
    return false;
}
bool kui_recovery_guard_validate(const char *directory,kui_log_fn log) {
    if(guard_uncertain) {
        if(log)log("Recovery guard state uncertain; restart before revalidation");
        return false;
    }
    char folder[KUI_DEST_JOB_CAP],final[KUI_DEST_PATH_CAP],part[KUI_DEST_PATH_CAP];bool a=false,b=false;uint8_t data[GUARD_BYTES],identity[64];
    if(!paths(directory,folder,final,part) || !present(final,&a) || !present(part,&b))return false;
    if(!a && !b)return true;
    if(!kui_recovery_guard_binding(folder,identity))return false;
    if(a && (read_marker(final,data)!=MARKER_READ || !valid_marker(data,identity))) {
        if(log)log("Saved-read quarantine identity/CRC differs; refusing to clear it");
        return false;
    }
    if(b && !part_matches(part,identity,data)) {
        if(log)log("Cannot confirm interrupted quarantine belongs to this job/volume; refusing to clear it");
        return false;
    }
    return true;
}
bool kui_recovery_guard_clear(const char *directory,kui_log_fn log) {
    char folder[KUI_DEST_JOB_CAP],final[KUI_DEST_PATH_CAP],part[KUI_DEST_PATH_CAP];bool a=false,b=false;
    if(!kui_recovery_guard_validate(directory,log) || !paths(directory,folder,final,part) ||
       !present(final,&a) || !present(part,&b))return false;
    if(!a && !b)return true;
    /* A torn .part is not authoritative. Only a caller's full, consistent
     * repeat-read permits removing that interrupted publication. */
    if(b && f_unlink(part)!=FR_OK)goto uncertain;
    if(a && f_unlink(final)!=FR_OK)goto uncertain;
    if(disk_ioctl(0,CTRL_SYNC,NULL)!=RES_OK)goto uncertain;
    if(log)log("Full consistent saved-data scan cleared quarantine: %s",folder);
    return true;
uncertain:
    kui_recovery_guard_reblock(directory,log);
    return false;
}
void kui_recovery_guard_reblock(const char *directory,kui_log_fn log) {
    guard_uncertain=true;
    (void)kui_recovery_guard_mark(directory,log);
    if(log)log("Recovery guard unconfirmed; repair blocked until restart; preserve this job");
}
