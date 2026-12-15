/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/smash_launch_timing.h"
#include "kui/core.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static uint64_t now;
static unsigned connects,disconnects,mounts,unmounts,opens,writes,syncs,closes,logs;
static bool cancelled_now,cancel_after_write,fail_open,fail_sync,short_write,corrupt_read,connect_ok=true,active;
enum { FILE_CAP=256u*1024u };
static uint8_t file_bytes[FILE_CAP+16384u];static size_t file_size;
static unsigned seeks,creates,appends;
static char text[8192];
static const char *expected_path=KUI_SMASH_LAUNCH_TIMING_PATH;
static uint64_t clock_ms(void *context) {assert(context==&now);return now;}
uint16_t kui_smash_phase_clock_test_read16(uint32_t address) {(void)address;return 0u;}
uint32_t kui_smash_phase_clock_test_read32(uint32_t address) {(void)address;return 0u;}
uint32_t kui_smash_phase_clock_test_sr(void) {return 0u;}
static void log_line(const char *format,...) {(void)format;++logs;}
static bool cancel(void) {return cancelled_now || (cancel_after_write && writes);}
bool kui_sd_connect(void) {++connects;return connect_ok;}
void kui_sd_disconnect(void) {++disconnects;}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;assert(log);++mounts;return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {
    assert(!fs && !strcmp(path,"0:") && opt==0u);++unmounts;return FR_OK;
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    assert(!active && !strcmp(path,expected_path));++opens;
    if(fail_open)return FR_DISK_ERR;
    memset(file,0,sizeof(*file));
    if(mode==(FA_WRITE|FA_CREATE_ALWAYS)) {file_size=0u;++creates;}
    else if(mode==(FA_WRITE|FA_OPEN_APPEND)) {file->fptr=file_size;++appends;}
    else assert(mode==FA_READ);
    file->obj.objsize=file_size;active=true;return FR_OK;
}
FRESULT f_write(FIL *file,const void *data,UINT bytes,UINT *put) {
    assert(active && file->fptr==file_size && bytes<=sizeof(file_bytes)-file_size);++writes;
    *put=short_write?bytes-1u:bytes;memcpy(file_bytes+file->fptr,data,*put);file_size=file->fptr+*put;
    file->obj.objsize=file_size;file->fptr=*put;now+=500u;return FR_OK;
}
FRESULT f_read(FIL *file,void *data,UINT bytes,UINT *got) {
    assert(active && file->fptr<=file_size && bytes<=file_size-file->fptr);
    memcpy(data,file_bytes+file->fptr,bytes);*got=bytes;
    if(corrupt_read && bytes)((uint8_t *)data)[0]^=1u;
    file->fptr+=bytes;now+=10u;return FR_OK;
}
FRESULT f_lseek(FIL *file,FSIZE_t offset) {
    assert(active && offset<=file_size);++seeks;file->fptr=offset;return FR_OK;
}
FRESULT f_sync(FIL *file) {(void)file;assert(active);++syncs;return fail_sync?FR_DISK_ERR:FR_OK;}
FRESULT f_close(FIL *file) {(void)file;assert(active);active=false;++closes;return FR_OK;}
static void reset(void) {
    assert(!active);connects=disconnects=mounts=unmounts=opens=writes=syncs=closes=logs=0u;
    seeks=creates=appends=0u;file_size=0u;
    cancelled_now=cancel_after_write=fail_open=fail_sync=short_write=corrupt_read=false;connect_ok=true;now=1000u;
    kui_smash_launch_timing_clock(clock_ms,&now);kui_smash_launch_timing_request(false,0u);
    expected_path=KUI_SMASH_LAUNCH_TIMING_PATH;
}
static void measured(bool selected) {
    kui_smash_launch_timing_request(true,990u);
    now=1020u;kui_smash_launch_timing_phase(KUI_SMASH_UI_METADATA);
    now=1030u;KUI_SMASH_TIME_SPAN(history,KUI_SMASH_UI_HISTORY_TOTAL);
    now=1050u;kui_smash_launch_timing_phase(KUI_SMASH_UI_MENU_PROOF);
    now=1060u;KUI_SMASH_TIME_END(history);
    now=1070u;kui_smash_launch_timing_phase(KUI_SMASH_UI_TRACK_MAP);
    if(selected)kui_smash_launch_timing_activate("/Games/Smash/disc.gdi","2c53ceafadf5");
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CACHE_HIT,1u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_OUTER_MODULE_CRC32,0x12345678u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CHILD_MODULE_CRC32,0x9abcdef0u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_OUTER_CAPSULE_CRC32,0x10203040u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CHILD_CAPSULE_CRC32,0xaabbccddu);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_OUTER_PAYLOAD_BYTES,59400u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CHILD_PAYLOAD_BYTES,247976u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_OUTER_CAPSULE_BYTES,59904u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CHILD_CAPSULE_BYTES,248320u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_NATIVE_PROFILE_FLAGS,7u);
    now=1100u;
}
/* Checks every block of the file from `from` on, each ending in its own
 * crc32 line; leaves the last block in text and returns the block count. */
static unsigned verify_blocks(size_t from) {
    unsigned blocks=0u;
    assert(from<file_size);
    while(from<file_size) {
        const char *start=(const char *)file_bytes+from;size_t left=file_size-from;
        const char *footer=NULL;
        for(size_t i=0u;i+8u<=left;i++)if(!memcmp(start+i,"crc32: ",7u) && (!i || start[i-1u]=='\n')) {footer=start+i;break;}
        assert(footer && (size_t)(footer-start)+16u<=left && footer[15]=='\n');
        size_t length=(size_t)(footer-start)+16u;assert(length<sizeof(text));
        memcpy(text,start,length);text[length]=0;unsigned stored;
        assert(sscanf(text+(footer-start),"crc32: %8x\n",&stored)==1);
        assert(kui_crc32(0u,text,(size_t)(footer-start))==stored);
        assert(!memcmp(text,"KUI ",4u));
        from+=length;++blocks;
    }
    return blocks;
}
static void verify_crc(void) {assert(verify_blocks(0u)==1u);}
int main(void) {
    reset();kui_smash_launch_timing_phase(KUI_SMASH_UI_METADATA);
    kui_smash_launch_timing_activate("/Games/x.gdi","aaaaaaaaaaaa");
    kui_smash_launch_timing_freeze(true,log_line);assert(!kui_smash_launch_timing_format(text,sizeof(text)));
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !opens && !logs);
    reset();measured(false);kui_smash_launch_timing_finish(true,log_line,cancel);
    assert(!kui_smash_launch_timing_format(text,sizeof(text)) && !connects && !opens && !logs);
    reset();measured(true);
    kui_smash_launch_timing_component(KUI_SMASH_UI_COMPONENT_MENU,"ab1b145b33b4",59400u,0x12345678u,0u);
    kui_smash_launch_timing_component(KUI_SMASH_UI_COMPONENT_VC2,"10ef97cc87b7",200000u,0x87654321u,0xabcdef01u);
    kui_smash_launch_timing_component(KUI_SMASH_UI_COMPONENT_SWIRL,"invalid",1u,1u,1u);
    kui_smash_launch_timing_freeze(true,log_line);
    size_t size=kui_smash_launch_timing_format(text,sizeof(text));assert(size && size<sizeof(text));
    assert(strstr(text,"total.action_to_ready: calls=1 ms=110 "));
    assert(strstr(text,"component.retail-smash-menu.kui: build=ab1b145b33b4 payload_bytes=59400 crc32=12345678 helper_crc32=00000000"));
    assert(strstr(text,"component.retail-smash-vc2.kui: build=10ef97cc87b7 payload_bytes=200000 crc32=87654321 helper_crc32=ABCDEF01"));
    assert(!strstr(text,"component.retail-smash-swirl.kui:"));
    assert(strstr(text,"phase.request_setup: calls=1 ms=30 ") && strstr(text,"phase.metadata: calls=1 ms=30 "));
    assert(strstr(text,"phase.menu_proof: calls=1 ms=20 ") && strstr(text,"phase.track_map: calls=1 ms=30 "));
    assert(strstr(text,"detail.history_total: calls=1 ms=30 "));
    assert(strstr(text,"nested intervals; do not add to flat phases") && strstr(text,"cycles=unavailable"));
    assert(strstr(text,"metric.sdk_cache_hit: 1") && strstr(text,"report_io: excluded"));
    assert(strstr(text,"metric.outer_module_crc32: 0x12345678") &&
        strstr(text,"metric.child_module_crc32: 0x9ABCDEF0") &&
        strstr(text,"metric.outer_capsule_crc32: 0x10203040") &&
        strstr(text,"metric.child_capsule_crc32: 0xAABBCCDD") &&
        strstr(text,"metric.outer_payload_bytes: 59400") && strstr(text,"metric.child_payload_bytes: 247976") &&
        strstr(text,"metric.outer_capsule_bytes: 59904") && strstr(text,"metric.child_capsule_bytes: 248320") &&
        strstr(text,"metric.native_profile_flags: 7"));
    assert(!kui_smash_launch_timing_format(text,10u));
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel));verify_crc();
    assert(!connects && !disconnects && !mounts && !unmounts && writes==1u && syncs==1u && closes==2u);
    assert(strstr(text,"total.action_to_ready: calls=1 ms=110 ")); /* 500ms file writes excluded */
    reset();measured(true);kui_smash_launch_timing_finish(true,log_line,cancel);verify_crc();
    assert(connects==1u && disconnects==1u && mounts==1u && unmounts==1u && writes==1u);
    assert(strstr(text,"ms=110 "));
    reset();measured(true);kui_smash_launch_timing_finish(false,log_line,cancel);
    assert(!connects && !opens && kui_smash_launch_timing_format(text,sizeof(text)) && strstr(text,"preparation failed"));
    reset();measured(true);kui_smash_launch_timing_report_allowed(false);
    kui_smash_launch_timing_finish(true,log_line,cancel);assert(!connects && !opens);
    reset();measured(true);cancelled_now=true;kui_smash_launch_timing_finish(true,log_line,cancel);
    assert(!connects && !opens);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);fail_open=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && !writes);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);fail_sync=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && closes==1u);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);short_write=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && closes==1u);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);corrupt_read=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && closes==2u);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);cancel_after_write=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && writes==1u && closes==1u && !active);
    reset();measured(true);connect_ok=false;kui_smash_launch_timing_finish(true,log_line,cancel);
    assert(connects==1u && !mounts && !writes);
    reset();kui_smash_launch_timing_request(true,1000u);now=900u;
    kui_smash_launch_timing_phase(KUI_SMASH_UI_METADATA);now=1100u;
    kui_smash_launch_timing_activate("/Games/Smash/disc.gdi","2c53ceafadf5");
    kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_format(text,sizeof(text)) && strstr(text,"phase.request_setup: calls=1 ms=unavailable"));
    const char *const modes[]={"Standard","Background New (X)","Background Legacy (Y)"};
    for(unsigned mode=0;mode<3u;mode++)for(unsigned vmu=0;vmu<2u;vmu++) {
        reset();measured(false);expected_path=KUI_NATIVE_LAUNCH_TIMING_PATH;
        kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000",
            modes[mode],vmu!=0u,0x76543210u,263676u);
        kui_smash_launch_timing_add(KUI_SMASH_UI_SOURCE_READ_CALLBACKS,2u);
        kui_smash_launch_timing_add(KUI_SMASH_UI_SOURCE_READ_CALLBACKS,3u);
        kui_smash_launch_timing_add(KUI_SMASH_UI_HISTORY_READ_BYTES,UINT64_MAX);
        kui_smash_launch_timing_add(KUI_SMASH_UI_HISTORY_READ_BYTES,1u);
        now=1110u;kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_LOAD);
        now=1120u;kui_smash_launch_timing_freeze(true,log_line);
        assert(kui_smash_launch_timing_save_mounted(log_line,cancel));verify_crc();
        assert(strstr(text,"KUI native UI launch timing v1") && strstr(text,"product: MK-51000"));
        assert(strstr(text,modes[mode]) && strstr(text,vmu?"virtual_vmu: On":"virtual_vmu: Off"));
        assert(strstr(text,"metric.module_crc32: 0x76543210") && strstr(text,"metric.module_bytes: 263676"));
        assert(strstr(text,"metric.source_read_callbacks: 5") && strstr(text,"phase.module_load: calls=1 ms=10 "));
        assert(strstr(text,"metric.history_read_bytes: 18446744073709551615"));
        assert(strstr(text,"total.action_to_ready: calls=1 ms=130 "));
        assert(writes==1u && syncs==1u && closes==2u && !connects);
    }
    reset();measured(false);expected_path=KUI_NATIVE_LAUNCH_TIMING_PATH;
    kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000",
        "Background New (X)",true,0x12345678u,286208u);
    kui_smash_launch_timing_source_module("0:/KUI/apps/games/retail-native-standalone.kui",
        "72db614495a3",0x87654321u,48412u);
    kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_format(text,sizeof(text)));
    assert(strstr(text,"source_module_path: 0:/KUI/apps/games/retail-native-standalone.kui\n"));
    assert(strstr(text,"source_module_build: 72db614495a3\n"));
    assert(strstr(text,"metric.module_crc32: 0x87654321") && strstr(text,"metric.module_bytes: 48412"));
    assert(!strstr(text,"metric.module_crc32: 0x12345678") && !strstr(text,"metric.module_bytes: 286208"));
    static const char *const invalid_builds[]={"","a","0123456789a","0123456789abc","ABCDEF123456"};
    for(unsigned i=0u;i<sizeof(invalid_builds)/sizeof(invalid_builds[0]);i++) {
        reset();measured(false);
        kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000","Standard",true,1u,4u);
        kui_smash_launch_timing_source_module("0:/KUI/apps/games/retail-boot.kui",invalid_builds[i],2u,8u);
        kui_smash_launch_timing_freeze(true,log_line);
        assert(kui_smash_launch_timing_format(text,sizeof(text)) && !strstr(text,"source_module_build:"));
        assert(strstr(text,"metric.module_crc32: 0x00000001"));
    }
    static const char *const invalid_paths[]={"","a","0:/KUI/../bad.kui","0:/KUI/apps/games/bad\n.kui","0:/KUI/apps/games/bad.bin"};
    for(unsigned i=0u;i<sizeof(invalid_paths)/sizeof(invalid_paths[0]);i++) {
        reset();measured(false);
        kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000","Standard",true,1u,4u);
        kui_smash_launch_timing_source_module(invalid_paths[i],"0123456789ab",2u,8u);
        kui_smash_launch_timing_freeze(true,log_line);
        assert(kui_smash_launch_timing_format(text,sizeof(text)) && !strstr(text,"source_module_path:"));
    }
    reset();measured(false);expected_path=KUI_NATIVE_LAUNCH_TIMING_PATH;
    kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000",
        "Background New (X)",true,0u,0u);
    kui_smash_launch_timing_finish(false,log_line,cancel);verify_crc();
    assert(writes==1u && syncs==1u && strstr(text,"preparation failed"));
    reset();measured(false);expected_path=KUI_NATIVE_LAUNCH_TIMING_PATH;
    kui_smash_launch_timing_native("/Games/Sonic/disc.gdi","0123456789ab","MK-51000",
        "Background New (X)",true,0u,0u);
    kui_smash_launch_timing_report_allowed(false);kui_smash_launch_timing_finish(false,log_line,cancel);
    assert(!connects && !opens);
    /* Appending: an old single block stays, the new block follows it and
     * only the new bytes are read back. */
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel) && file_size);
    size_t first=file_size;
    reset();static uint8_t older[8192];assert(first<=sizeof(older));
    file_size=first;memcpy(older,file_bytes,first);
    measured(true);now=1200u;kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel));
    assert(appends==1u && !creates && seeks==1u && writes==1u && syncs==1u && closes==2u);
    assert(file_size>first && !memcmp(file_bytes,older,first) && verify_blocks(0u)==2u);
    assert(strstr(text,"total.action_to_ready: calls=1 ms=210 "));
    assert(verify_blocks(first)==1u);
    /* A third block after two. */
    size_t second=file_size;memcpy(older,file_bytes,first);
    measured(true);now=1300u;kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel) && verify_blocks(0u)==3u);
    assert(!memcmp(file_bytes,older,first) && verify_blocks(second)==1u && strstr(text,"ms=310 "));
    /* An old file that ends mid-line keeps its bytes; the new block is
     * still complete and checks. */
    reset();memset(file_bytes,'x',100u);file_size=100u;
    measured(true);kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel) && verify_blocks(100u)==1u);
    /* The cap: a block that would pass 256 KiB starts the file fresh. */
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    size_t size_now=kui_smash_launch_timing_format(text,sizeof(text));assert(size_now);
    memset(file_bytes,'y',FILE_CAP);file_size=FILE_CAP-size_now+1u;
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel));
    assert(appends==1u && creates==1u && closes==3u && file_size==size_now && verify_blocks(0u)==1u);
    /* Exactly at the cap still appends. */
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    memset(file_bytes,'y',FILE_CAP);file_size=FILE_CAP-size_now;
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel));
    assert(appends==1u && !creates && file_size==FILE_CAP && verify_blocks(FILE_CAP-size_now)==1u);
    /* A file already past the cap starts fresh too. */
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    memset(file_bytes,'y',FILE_CAP+8u);file_size=FILE_CAP+8u;
    assert(kui_smash_launch_timing_save_mounted(log_line,cancel) && creates==1u && verify_blocks(0u)==1u);
    /* A short append and a readback mismatch both fail. */
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    memset(file_bytes,'z',64u);file_size=64u;short_write=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && closes==1u);
    reset();measured(true);kui_smash_launch_timing_freeze(true,log_line);
    memset(file_bytes,'z',64u);file_size=64u;corrupt_read=true;
    assert(!kui_smash_launch_timing_save_mounted(log_line,cancel) && !active && closes==2u && seeks==1u);
    /* The two new metrics print by name once set. */
    reset();measured(true);kui_smash_launch_timing_metric(KUI_SMASH_UI_SCAN_INDEX_ENTRIES,132111u);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_GMCACHE_SKIPPED,9u);kui_smash_launch_timing_freeze(true,log_line);
    assert(kui_smash_launch_timing_format(text,sizeof(text)));
    assert(strstr(text,"metric.scan_index_entries: 132111\n") && strstr(text,"metric.gmcache_skipped: 9\n"));
    puts("UI timing accounting/sidecar: OK");return 0;
}
