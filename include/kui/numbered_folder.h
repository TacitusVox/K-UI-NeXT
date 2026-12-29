/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NUMBERED_FOLDER_H
#define KUI_NUMBERED_FOLDER_H
#include "ff.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* New backups take the lowest free number, "<prefix>0001" to "<prefix>9999".
 * Trying each name with f_mkdir reads the folder again for every number in
 * use, so note them all in one pass first. The result is only advice for
 * where to start: f_mkdir still decides, and a folder that cannot be read
 * leaves numbers unmarked for it to answer. */
#define KUI_NUMBERED_FOLDER_MAX 9999u
#define KUI_NUMBERED_FOLDER_BYTES (KUI_NUMBERED_FOLDER_MAX/8u+1u)
static inline bool kui_numbered_folder_used(const uint8_t used[KUI_NUMBERED_FOLDER_BYTES],unsigned number) {
    return (used[number/8u]&(1u<<(number%8u)))!=0u;
}
static inline void kui_numbered_folder_mark(const char *folder,const char *prefix,
    uint8_t used[KUI_NUMBERED_FOLDER_BYTES],bool (*cancel)(void)) {
    memset(used,0,KUI_NUMBERED_FOLDER_BYTES);
    DIR directory;FILINFO info;size_t length=strlen(prefix);
    if(f_opendir(&directory,folder)!=FR_OK) return;
    while(f_readdir(&directory,&info)==FR_OK && info.fname[0]) {
        if(cancel && cancel()) break;
        /* Names compare without case here, as they do in f_mkdir. */
        if(strlen(info.fname)!=length+4u) continue;
        size_t at=0;
        while(at<length && (info.fname[at]==prefix[at] ||
              (prefix[at]>='A' && prefix[at]<='Z' && info.fname[at]==prefix[at]+32) ||
              (prefix[at]>='a' && prefix[at]<='z' && info.fname[at]==prefix[at]-32))) ++at;
        unsigned number=0;
        while(at>=length && at<length+4u && info.fname[at]>='0' && info.fname[at]<='9')
            number=number*10u+(unsigned)(info.fname[at++]-'0');
        if(at==length+4u) used[number/8u]|=(uint8_t)(1u<<(number%8u));
    }
    (void)f_closedir(&directory);
}
#endif
