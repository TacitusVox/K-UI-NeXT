/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/report.h"
#include <stdio.h>
#include <string.h>

/* Take the lowest free number, as kui_new_probe_dir does, but learn which are
 * taken from one listing. Trying each number in turn searches the folder once
 * per report already saved. Any entry with a number's name holds that number. */
#define REPORT_DIRS 9999u
static bool new_report_dir(char path[64],kui_log_fn log) {
    static const char *const parents[]={"0:/KUI","0:/KUI/probes"};
    for(unsigned i=0;i<2;i++) {
        FRESULT made=f_mkdir(parents[i]);
        if(made!=FR_OK && made!=FR_EXIST) {log("Create directory failed: FatFs=%u",(unsigned)made);return false;}
    }
    uint8_t taken[REPORT_DIRS/8u+1u];memset(taken,0,sizeof(taken));
    DIR directory;FILINFO info;
    FRESULT r=f_opendir(&directory,parents[1]);
    if(r==FR_OK) {
        while((r=f_readdir(&directory,&info))==FR_OK && info.fname[0]) {
            const char *name=info.fname;unsigned number=0,digits=0;
            if(name[0]!='p' && name[0]!='P') continue;
            while(digits<4u && name[digits+1u]>='0' && name[digits+1u]<='9')
                number=number*10u+(unsigned)(name[++digits]-'0');
            if(digits==4u && !name[5]) taken[number/8u]|=(uint8_t)(1u<<(number%8u));
        }
        FRESULT closed=f_closedir(&directory);
        if(r==FR_OK) r=closed;
    }
    if(r!=FR_OK) {log("Cannot list saved reports: FatFs=%u",(unsigned)r);return false;}
    for(unsigned i=1;i<=REPORT_DIRS;i++) {
        if(taken[i/8u]>>(i%8u)&1u) continue;
        snprintf(path,64,"%s/p%04u",parents[1],i);
        r=f_mkdir(path);
        if(r==FR_OK) return true;
        if(r!=FR_EXIST) {log("Create probe directory failed: FatFs=%u",(unsigned)r);return false;}
    }
    log("All 9999 probe directories already exist");
    return false;
}
enum kui_report_result kui_report_save(const void *data,size_t bytes,char path[96],
    kui_log_fn log,kui_cancel_fn cancelled) {
    if(!path) return KUI_REPORT_FAILED;
    path[0]=0;
    if(!data || !bytes || bytes>UINT32_MAX || !log || !cancelled) return KUI_REPORT_FAILED;
    if(cancelled()) return KUI_REPORT_STOPPED;
    FATFS fs;FIL file;bool opened=false;
    enum kui_report_result result=KUI_REPORT_FAILED;
    if(!kui_mount(&fs,log)) goto out;
    if(cancelled()) {result=KUI_REPORT_STOPPED;goto out;}
    char dir[64],temp[96];
    if(!new_report_dir(dir,log)) goto out;
    snprintf(path,96,"%s/diagnostics.txt",dir);
    snprintf(temp,sizeof(temp),"%s/diagnostics.tmp",dir);
    if(cancelled()) {result=KUI_REPORT_STOPPED;goto out;}
    FRESULT r=f_open(&file,temp,FA_CREATE_NEW|FA_WRITE);
    if(r!=FR_OK) {log("Report create failed: FatFs=%u",(unsigned)r);goto out;}
    opened=true;size_t written=0;
    while(written<bytes) {
        if(cancelled()) {result=KUI_REPORT_STOPPED;goto out;}
        /* Each piece is at least one card command with its own busy wait. */
        UINT count=bytes-written>32768u?32768u:(UINT)(bytes-written),done=0;
        r=f_write(&file,(const uint8_t *)data+written,count,&done);
        if(r!=FR_OK || done!=count) {
            log("Report write failed/full: FatFs=%u bytes=%u/%u",(unsigned)r,done,count);goto out;
        }
        written+=done;
    }
    r=f_sync(&file);
    FRESULT close=f_close(&file);opened=false;
    if(r!=FR_OK || close!=FR_OK) {
        log("Report flush failed: sync=%u close=%u",(unsigned)r,(unsigned)close);goto out;
    }
    if(cancelled()) {result=KUI_REPORT_STOPPED;goto out;}
    r=f_rename(temp,path);
    if(r!=FR_OK) {log("Report publish failed: FatFs=%u",(unsigned)r);goto out;}
    result=KUI_REPORT_SAVED;
out:
    if(opened && f_close(&file)!=FR_OK) {
        log("Report close after failure did not complete");result=KUI_REPORT_FAILED;
    }
    if(f_mount(NULL,"0:",0)!=FR_OK) result=KUI_REPORT_FAILED;
    return result;
}
