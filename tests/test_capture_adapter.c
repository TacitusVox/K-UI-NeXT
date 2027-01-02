/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the real console capture adapter with no optical or filesystem I/O.
 * A rejected destination/preference load must never reach the drive or engine;
 * outcome details must come from this operation, not an earlier successful one. */
#include "platform.h"
#include "storage_session.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_trial.h"
#include "sci2_native.h"
#define NEW_ORDER "OTDPSACECLZR"
#elif KUI_SCI2_RIPPER
#include "sci2_gate.h"
#define NEW_ORDER "OTDPACECLZR"
#endif
#include "kui/capture_network.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

struct kui_options kui_options;
static struct {
    bool refresh_ok, prepare_ok, plan_ok, connect_ok, stop;
    bool cancel_in_prepare, quick_resume, reset_required, mounted, stop_trial, released;
    enum kui_capture_mode mode;
    enum kui_capture_result result;
    struct kui_capture_stats stats;
    unsigned engine_calls, simulated_writes;
    unsigned storage, dma_ends;
    bool long_wait, sci2_active, fail_sci2_open, fail_sci2_close, admitted, other_selected;
    bool exercise_dma, dma_pending, first_tx, verify_enabled;
    enum kui_read_result dma_result;
    bool load_format;
    bool cd, mount_ok,config_ok,remote_ok,remote_close_ok,cancel_in_config;
    unsigned unmounts,fail_unmount;
    enum kui_capture_format loaded_format;
    char order[32], log[512], destination[KUI_DEST_ROOT_CAP];
    char selected_job[KUI_DEST_JOB_CAP],folder_label[KUI_DEST_TITLE_CAP];
    char *mutate_destination,*mutate_job,*mutate_label;
    size_t order_size, log_size;
} fake;

static void note(char event) {
    assert(fake.order_size+1<sizeof(fake.order));
    fake.order[fake.order_size++]=event;
    fake.order[fake.order_size]=0;
}
static void reset(void) {
    memset(&fake,0,sizeof(fake));
    memset(&kui_options,0,sizeof(kui_options));
    fake.refresh_ok=fake.prepare_ok=fake.plan_ok=fake.connect_ok=true;
    fake.mount_ok=fake.config_ok=fake.remote_ok=fake.remote_close_ok=true;
    fake.mode=KUI_CAPTURE_NEW;fake.result=KUI_CAPTURE_COMPLETE;
    /* Deliberately nonzero options so a missing/incorrect mapping is visible. */
    kui_options.capture_crc_only[0]=true;
    kui_options.end_readback[0]=false;
    kui_options.resume_size[0]=true;
    kui_options.sample_readback[0]=17;
    kui_options.capture_dma[0]=true;
    kui_options.capture_retry_limit=20u;kui_options.capture_strict_sectors=true;
    fake.stats.bytes=12345678;fake.stats.sampled=9;
    fake.stats.verified=true;fake.stats.crc_only=true;
    strcpy(fake.destination,"/Games");
    strcpy(fake.stats.job_dir,"0:/Games/MDK2 (7)");
    strcpy(fake.stats.disc_title,"MDK2");strcpy(fake.stats.gdi_name,"MDK2.gdi");
    fake.stats.reference_checked=true;fake.stats.reference.result=KUI_KNOWN_FULL_MATCH;
    strcpy(fake.stats.reference.catalog,"TOSEC");
    strcpy(fake.stats.reference.name,"MDK2 (USA)");
    for(unsigned i=0;i<KUI_TIME_PHASES;++i) fake.stats.phase_us[i]=1000+i;
    for(unsigned i=0;i<KUI_TIME_BUCKETS;++i) fake.stats.capture_bucket_us[i]=2000+i;
}

bool kui_options_refresh(void) {
    note('O');
    if(fake.mutate_destination)strcpy(fake.mutate_destination,"/Changed during refresh");
    if(fake.mutate_job)strcpy(fake.mutate_job,"/Changed during refresh/Job");
    if(fake.mutate_label)strcpy(fake.mutate_label,"Changed during refresh");
    if(fake.refresh_ok && fake.load_format) kui_options.capture_format=fake.loaded_format;
    return fake.refresh_ok;
}
bool kui_cancelled(void) {return fake.stop;}
bool kui_disc_reset_required(void) {return fake.reset_required;}
uint64_t timer_ms_gettime64(void) {return 1234;}
void thd_sleep(unsigned ms) {(void)ms;assert(!"unexpected wait");}
bool kui_disc_recover(void *ctx,const struct kui_capture_plan *plan) {(void)ctx;(void)plan;assert(!"unexpected restart");return false;}
uint64_t timer_us_gettime64(void) {return 1234567;}
void kui_log(const char *format,...) {
    va_list args;va_start(args,format);
    int n=vsnprintf(fake.log+fake.log_size,sizeof(fake.log)-fake.log_size,format,args);
    va_end(args);
    assert(n>=0 && (size_t)n<sizeof(fake.log)-fake.log_size);
    fake.log_size+=(size_t)n;
}
void kui_disc_timing_reset(void) {note('T');}
void kui_disc_timing_phase(void *ctx,bool capturing) {(void)ctx;(void)capturing;}
void kui_disc_timing_report(void) {note('R');}
bool kui_disc_prepare(struct kui_toc sessions[2]) {
    note('D');memset(sessions,0,2*sizeof(*sessions));
    sessions[0].count=2;sessions[1].count=1;
    if(fake.cancel_in_prepare) fake.stop=true;
    return fake.prepare_ok && !fake.cd;
}
bool kui_disc_prepare_capture(struct kui_toc sessions[2],bool *cd) {
    *cd=fake.cd;bool prepared=kui_disc_prepare(sessions);return fake.cd?fake.prepare_ok:prepared;
}
bool kui_plan_cd_tracks(const struct kui_toc *toc,struct kui_capture_plan *out) {
    (void)toc;note('P');memset(out,0,sizeof(*out));out->profile=KUI_CAPTURE_PROFILE_CD_TOC;
    out->count=3;out->bytes=987654321;return fake.plan_ok;
}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;note('M');fake.mounted=true;return fake.mount_ok;}
FRESULT f_mount(FATFS *fs,const TCHAR *drive,BYTE now) {
    assert(!fs && !strcmp(drive,"0:") && !now);note('u');
    return ++fake.unmounts==fake.fail_unmount?FR_DISK_ERR:FR_OK;
}
const struct kui_bba_port *kui_bba_console_port(void) {return NULL;}
const struct kui_w5500_port *kui_w5500_console_port(void) {return NULL;}
const struct kui_wifi_port *kui_wifi_console_port(void) {return NULL;}
bool kui_capture_network_config_load(struct kui_network_rip_config *out,char problem[128]) {
    if(fake.cancel_in_config)fake.stop=true;
    memset(out,0,sizeof(*out));if(!fake.config_ok)snprintf(problem,128,"invalid local configuration");
    return fake.config_ok;
}
struct kui_capture_network *kui_capture_network_start(const struct kui_net_ports *ports,
    const struct kui_network_rip_config *config,kui_log_fn log,kui_cancel_fn cancel,
    void (*stage)(const char *),char problem[128]) {
    (void)ports;(void)config;(void)log;(void)cancel;(void)stage;note('N');
    if(!fake.remote_ok)snprintf(problem,128,"receiver unavailable");
    return fake.remote_ok?(struct kui_capture_network *)&fake:NULL;
}
bool kui_capture_network_end(struct kui_capture_network *p) {assert(p==(struct kui_capture_network *)&fake);note('E');return fake.remote_close_ok;}
const char *kui_capture_network_problem(const struct kui_capture_network *p) {(void)p;return "";}
bool kui_plan_tracks(const struct kui_toc sessions[2],struct kui_capture_plan *out) {
    note('P');assert(sessions[0].count==2 && sessions[1].count==1);
    memset(out,0,sizeof(*out));out->count=3;out->bytes=987654321;
    return fake.plan_ok;
}
#if !KUI_SCI2_SPECIAL_GUI
bool kui_sd_connect(void) {note('S');return fake.connect_ok;}
unsigned kui_storage_active(void) {return fake.storage;}
void kui_sd_disconnect(void) {note('U');}
#else
unsigned kui_storage_active(void) {return fake.storage;}
#endif
#if KUI_SCI2_STORAGE_GUI
const char *kui_storage_session_open(struct kui_storage_session *card,bool writable) {
    assert(!card->connected && !writable);
#if KUI_SCI2_SPECIAL_GUI
    note('S');
    card->connected=fake.connect_ok;
    card->sci2=card->connected && fake.storage==KUI_STORAGE_SCI && !fake.other_selected;
#else
    card->connected=kui_sd_connect();
#endif
    return card->connected?NULL:"SD card unavailable";
}
const char *kui_storage_session_close(struct kui_storage_session *card) {
    assert(card->connected);
#if KUI_SCI2_SPECIAL_GUI
    assert(!fake.verify_enabled);
    bool ok=!fake.mounted || f_mount(NULL,"0:",0)==FR_OK;
    note(fake.sci2_active?'Z':'U');
    fake.sci2_active=false;
    fake.released=true;
    fake.mounted=false;
#else
    bool ok=f_mount(NULL,"0:",0)==FR_OK;
    kui_sd_disconnect();
#endif
    card->connected=false;
    return ok && !fake.fail_sci2_close?NULL:"local card release failed";
}
#endif
#if KUI_SCI2_RIPPER
bool kui_disc_read_pending(void *ctx) {(void)ctx;return fake.dma_pending;}
void kui_sci2_schedule(void (*step)(void *,uint32_t),void *arg) {
    (void)step;(void)arg;assert(!"unexpected transfer");
}
bool kui_sci2_capture_wait(void) {
    assert(fake.sci2_active && fake.mode!=KUI_CAPTURE_VERIFY && !fake.long_wait);
    return fake.long_wait=true;
}
#if KUI_SCI2_SPECIAL_GUI
bool kui_sci2_storage_faulted(void) {return false;}
bool kui_sci2_native_verify_reads(bool enable) {
    assert(fake.mode==KUI_CAPTURE_VERIFY);
    if(enable) assert(fake.admitted && fake.sci2_active && !fake.verify_enabled);
    fake.verify_enabled=enable;
    return true;
}
bool kui_sci2_native_first_write_pending(void) {assert(fake.sci2_active);return fake.first_tx;}
bool kui_sci2_native_trial(struct kui_storage_session *card,bool writable) {
    assert(card->connected && card->sci2 && !fake.sci2_active);
    assert(fake.mode==KUI_CAPTURE_NEW || fake.admitted);
    assert(writable==(fake.mode!=KUI_CAPTURE_VERIFY));
    note(fake.mode==KUI_CAPTURE_NEW?'A':writable?'W':'V');
    if(fake.stop_trial) fake.stop=true;
    fake.sci2_active=!fake.fail_sci2_open && !fake.stop;
    return fake.sci2_active;
}
#else
bool kui_sci2_capture_open(void) {
    assert(!fake.sci2_active);
    note('A');
    fake.sci2_active=!fake.fail_sci2_open;
    return fake.sci2_active;
}
unsigned kui_storage_selected(void) {return fake.other_selected?KUI_STORAGE_SCIF:fake.storage;}
bool kui_sci2_saved_open(bool writable) {
    assert(fake.admitted && !fake.sci2_active && fake.mode!=KUI_CAPTURE_NEW);
    assert(writable==(fake.mode==KUI_CAPTURE_RESUME));
    note(writable?'W':'V');
    fake.sci2_active=!fake.fail_sci2_open;
    return fake.sci2_active;
}
bool kui_sci2_capture_close(void) {
    assert(fake.sci2_active && !fake.dma_pending);
    note('Z');
    fake.sci2_active=false;
    return !fake.fail_sci2_close;
}
#endif
#endif
enum kui_read_result kui_disc_read_capture(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    (void)ctx;(void)fad;(void)sectors;(void)out;assert(!"unexpected disc read");return KUI_READ_FATAL;
}
bool kui_disc_read_begin(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    (void)ctx;(void)fad;(void)sectors;(void)out;
    assert(fake.exercise_dma && !fake.dma_pending);fake.dma_pending=true;return true;
}
enum kui_read_result kui_disc_read_end(void *ctx) {
    (void)ctx;assert(fake.exercise_dma && fake.dma_pending);
    fake.dma_pending=false;++fake.dma_ends;return fake.dma_result;
}
void kui_capture_status(void *ctx,const struct kui_capture_progress *progress) {
    (void)ctx;(void)progress;
}
void kui_cpu_census_mark(struct kui_cpu_census *out) {note('C');memset(out,0,sizeof(*out));}
void kui_cpu_census_log(kui_log_fn log,const char *what,const char *detail,
    const struct kui_cpu_census *from,const struct kui_cpu_census *to) {
    note('L');assert(log==kui_log && from && to);
    assert(!strcmp(what,"operation") && !strcmp(detail,"(setup+capture+verify)"));
}
enum kui_capture_result kui_capture(const struct kui_capture_plan *plan,
    const struct kui_capture_ops *ops,enum kui_capture_mode mode) {
    note('E');++fake.engine_calls;
    assert(mode==fake.mode && plan->count==3 && plan->bytes==987654321);
    assert(ops->read==kui_disc_read_capture);
    assert(ops->progress==kui_capture_status && ops->log==kui_log);
    assert(!strcmp(ops->build,"123456abcdef"));
    assert(!ops->cancelled(ops->ctx));
    assert(ops->now_ms(ops->ctx)==1234 && ops->now_us(ops->ctx)==1234567);
    assert(ops->read_phase==kui_disc_timing_phase && ops->read_begin && ops->read_end);
    assert(ops->options && ops->stats);
    assert(ops->recover==kui_disc_recover && ops->pause && !ops->pause(ops->ctx,0)==fake.stop);
    assert(fake.long_wait==(fake.sci2_active && mode!=KUI_CAPTURE_VERIFY));
    bool wide=fake.sci2_active && !fake.cd && kui_options.capture_format==KUI_CAPTURE_FORMAT_GDI &&
        kui_options.capture_dma[0] && kui_options.capture_crc_only[0]
        && !kui_options.sample_readback[0] && !kui_options.capture_strict_sectors;
    assert(!!ops->options->windows==wide);
    if(wide) assert(!((uintptr_t)ops->options->windows & 31u));
#if KUI_SCI2_RIPPER
    if(wide) assert(ops->options->windows->schedule==kui_sci2_schedule);
#endif
    assert(ops->options->crc_only==kui_options.capture_crc_only[0]);
    assert(ops->options->skip_end_readback==!kui_options.end_readback[0]);
    assert(ops->options->resume_size_only==(fake.quick_resume||kui_options.resume_size[0]));
    assert(ops->options->sample_every==kui_options.sample_readback[0]);
    assert(ops->options->read_dma==kui_options.capture_dma[0]);
    assert(ops->options->output && ops->options->output->game_names);
    assert(ops->options->output->format==(fake.cd?KUI_CAPTURE_FORMAT_BIN_CUE:kui_options.capture_format));
    assert(ops->options->retry_limit==kui_options.capture_retry_limit);
    assert(ops->options->strict_sectors==kui_options.capture_strict_sectors);
    assert(!strcmp(ops->options->output->parent,fake.destination));
    assert(ops->options->output->parent!=fake.mutate_destination);
    assert(fake.selected_job[0]?(ops->options->job_directory && !strcmp(ops->options->job_directory,fake.selected_job)):
        !ops->options->job_directory);
    assert(fake.folder_label[0]?(ops->options->output->folder_label && !strcmp(ops->options->output->folder_label,fake.folder_label)):
        !ops->options->output->folder_label);
    if(fake.mutate_job)assert(ops->options->job_directory!=fake.mutate_job);
    if(fake.mutate_label)assert(ops->options->output->folder_label!=fake.mutate_label);
    assert(!ops->options->bench);
#if KUI_SCI2_RIPPER
    if(fake.admitted) {
        assert(ops->options->reopen_saved && !ops->options->windows);
        ops->stats->format=fake.stats.format;
        if(!ops->options->reopen_saved(ops->ctx,mode==KUI_CAPTURE_RESUME)) {
            assert(!ops->options->windows && !fake.sci2_active);
            return KUI_CAPTURE_FAILED;
        }
        assert(fake.long_wait==(mode==KUI_CAPTURE_RESUME));
#if KUI_SCI2_SPECIAL_GUI
        assert(fake.verify_enabled==(mode==KUI_CAPTURE_VERIFY));
#endif
        if(fake.stats.format==KUI_CAPTURE_FORMAT_GDI) {
            assert(ops->options->windows && ops->options->windows->schedule==kui_sci2_schedule);
            assert(!((uintptr_t)ops->options->windows & 31u));
        } else assert(!ops->options->windows);
        assert(ops->options->skip_end_readback==!kui_options.end_readback[0]);
    } else if(mode==KUI_CAPTURE_NEW || fake.storage!=KUI_STORAGE_SCI || fake.other_selected) {
        assert(!ops->options->reopen_saved);
    }
#else
    assert(!ops->options->reopen_saved);
#endif
    if(fake.exercise_dma) {
        _Alignas(32) uint8_t buffer[2*KUI_RAW_BYTES];
#if KUI_SCI2_SPECIAL_GUI
        if(fake.first_tx) {
            assert(!ops->read_begin(ops->ctx,45150,2,buffer));
            assert(!fake.dma_pending && !fake.dma_ends);
            fake.first_tx=false;
        }
#endif
        assert(ops->read_begin(ops->ctx,45150,2,buffer));
        /* This is where the engine can write the previous chunk. IDE must
         * have finished optical DMA already; serial SD retains overlap. */
        assert(fake.dma_pending==(fake.storage!=KUI_STORAGE_IDE));
        assert(ops->read_end(ops->ctx)==fake.dma_result);
        assert(!fake.dma_pending && fake.dma_ends==1);
    }
    *ops->stats=fake.stats;
    if(mode!=KUI_CAPTURE_VERIFY) ++fake.simulated_writes;
    return fake.result;
}
enum kui_capture_result kui_capture_bench(const struct kui_capture_ops *ops,
    uint32_t fad,unsigned sectors,bool audio,enum kui_capture_mode mode) {
    (void)ops;(void)fad;(void)sectors;(void)audio;(void)mode;
    assert(!"unexpected benchmark");return KUI_CAPTURE_FAILED;
}

static void expect_empty_stats(void) {
    const unsigned char *bytes=(const unsigned char *)kui_capture_last_stats();
    for(size_t i=0;i<sizeof(struct kui_capture_stats);++i) assert(bytes[i]==0);
}
static void expect_stats(void) {
    const struct kui_capture_stats *got=kui_capture_last_stats();
    assert(got->bytes==fake.stats.bytes && got->sampled==fake.stats.sampled);
    assert(got->verified==fake.stats.verified && got->crc_only==fake.stats.crc_only);
    assert(!strcmp(got->job_dir,fake.stats.job_dir));
    assert(!strcmp(got->disc_title,fake.stats.disc_title));
    assert(!strcmp(got->gdi_name,fake.stats.gdi_name));
    assert(got->reference_checked==fake.stats.reference_checked);
    assert(got->reference.result==fake.stats.reference.result);
    assert(!strcmp(got->reference.catalog,fake.stats.reference.catalog));
    assert(!strcmp(got->reference.name,fake.stats.reference.name));
    for(unsigned i=0;i<KUI_TIME_PHASES;++i) assert(got->phase_us[i]==fake.stats.phase_us[i]);
    for(unsigned i=0;i<KUI_TIME_BUCKETS;++i)
        assert(got->capture_bucket_us[i]==fake.stats.capture_bucket_us[i]);
}
static void run_destination(const char *destination,const char *order) {
    assert(kui_capture_start(fake.mode,"123456abcdef",destination)==fake.result);
    assert(!strcmp(fake.order,order));
    assert(fake.engine_calls==1);
    assert(fake.simulated_writes==(fake.mode!=KUI_CAPTURE_VERIFY?1u:0u));
    expect_stats();
}
static void run_success(void) {run_destination("/Games","OTDPSCECLUR");}
#if KUI_SCI2_RIPPER
static void sci2_requests(void) {
    /* Exercise the production windowed path and the same preference
     * without overlap. Explicit Verify ignores this hint in the engine. */
    for(unsigned crc=0;crc<2;++crc) for(unsigned full=0;full<2;++full) {
        reset();fake.storage=KUI_STORAGE_SCI;
        kui_options.capture_crc_only[0]=crc!=0;
        kui_options.end_readback[0]=full!=0;
        kui_options.sample_readback[0]=0;
        kui_options.capture_strict_sectors=false;
        struct kui_options before=kui_options;
        run_destination("/Games",NEW_ORDER);
        assert(!memcmp(&before,&kui_options,sizeof(before)));
        assert(strstr(fake.log,crc && !full ? "stream CRC32, end readback off" : "full end readback"));
    }
    reset();fake.storage=KUI_STORAGE_SCI;fake.refresh_ok=false;
    assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"O") && !fake.engine_calls);expect_empty_stats();
    /* A failed gate may not fall back to the legacy writer. */
    reset();fake.storage=KUI_STORAGE_SCI;fake.fail_sci2_open=true;
    assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==KUI_CAPTURE_FAILED);
#if KUI_SCI2_SPECIAL_GUI
    assert(!strcmp(fake.order,"OTDPSAU") && fake.released && !fake.engine_calls);expect_empty_stats();
    for(unsigned fail=0;fail<2;++fail) {
        reset();fake.storage=KUI_STORAGE_SCI;fake.stop_trial=true;fake.fail_sci2_close=fail!=0;
        assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==
            (fail?KUI_CAPTURE_FAILED:KUI_CAPTURE_STOPPED));
        assert(!strcmp(fake.order,"OTDPSAU") && fake.released && !fake.engine_calls);
    }
#else
    assert(!strcmp(fake.order,"OTDPA") && !fake.engine_calls);expect_empty_stats();
#endif
    for(unsigned result=KUI_CAPTURE_FAILED;result<=KUI_CAPTURE_COMPLETE;++result) {
        for(unsigned fail_close=0;fail_close<2;++fail_close) {
            reset();fake.storage=KUI_STORAGE_SCI;
            fake.result=(enum kui_capture_result)result;
            fake.fail_sci2_close=fail_close!=0;
            struct kui_options before=kui_options;
            assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==
                (fail_close?KUI_CAPTURE_FAILED:fake.result));
            assert(!strcmp(fake.order,NEW_ORDER) && fake.engine_calls==1);
            assert(!fake.sci2_active && !memcmp(&before,&kui_options,sizeof(before)));
            expect_stats();
        }
    }
    /* Always keep conversion buffers separate from wide raw GDI windows.
     * For saved jobs, the checkpoint wins over the current preference. */
    for(unsigned format=0;format<KUI_CAPTURE_FORMAT_COUNT;++format) {
        if(format==KUI_CAPTURE_FORMAT_GDI)continue;
        reset();fake.storage=KUI_STORAGE_SCI;
        fake.load_format=true;fake.loaded_format=(enum kui_capture_format)format;
#if KUI_SCI2_STORAGE_GUI
        kui_options.sample_readback[0]=0;kui_options.capture_strict_sectors=false;
        run_destination("/Games",NEW_ORDER);
        for(unsigned mode=KUI_CAPTURE_RESUME;mode<=KUI_CAPTURE_VERIFY;++mode) {
            reset();fake.storage=KUI_STORAGE_SCI;fake.mode=(enum kui_capture_mode)mode;
            fake.admitted=true;fake.stats.format=(enum kui_capture_format)format;
            run_destination("/Games",mode==KUI_CAPTURE_VERIFY?"OTDPSCEVCLZR":"OTDPSCEWCLZR");
        }
#else
        run_success();
#endif
    }
    for(unsigned mode=KUI_CAPTURE_RESUME;mode<=KUI_CAPTURE_VERIFY;++mode) {
        reset();fake.storage=KUI_STORAGE_SCI;fake.mode=(enum kui_capture_mode)mode;
        run_success(); /* Engine did not admit a saved job. */
        reset();fake.storage=KUI_STORAGE_SCI;fake.mode=(enum kui_capture_mode)mode;
        fake.other_selected=true;run_success();
        for(unsigned fail=0;fail<3;fail++) {
            reset();fake.storage=KUI_STORAGE_SCI;fake.mode=(enum kui_capture_mode)mode;
            fake.admitted=true;fake.fail_sci2_open=fail==1;fake.fail_sci2_close=fail==2;
            fake.load_format=true;fake.loaded_format=KUI_CAPTURE_FORMAT_BIN_CUE;
            kui_options.capture_crc_only[0]=false;kui_options.capture_dma[0]=false;
            assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==
                (fail?KUI_CAPTURE_FAILED:KUI_CAPTURE_COMPLETE));
            const char *order=mode==KUI_CAPTURE_VERIFY?
                (fail==1?"OTDPSCEVCLR":"OTDPSCEVCLZR"):(fail==1?"OTDPSCEWCLR":"OTDPSCEWCLZR");
#if KUI_SCI2_SPECIAL_GUI
            if(fail==1) order=mode==KUI_CAPTURE_VERIFY?"OTDPSCEVCLUR":"OTDPSCEWCLUR";
            assert(fake.released);
#endif
            assert(!strcmp(fake.order,order) && !fake.sci2_active);
            assert(fake.simulated_writes==(fail!=1 && mode==KUI_CAPTURE_RESUME));
        }
    }
#if KUI_SCI2_SPECIAL_GUI
    /* An exact Resume checkpoint needs no truncate. Prefetch must wait
     * for the first TX identity check, then overlap normally. */
    reset();fake.storage=KUI_STORAGE_SCI;fake.mode=KUI_CAPTURE_RESUME;
    fake.admitted=fake.exercise_dma=fake.first_tx=true;
    kui_options.capture_strict_sectors=false;kui_options.sample_readback[0]=0;
    run_destination("/Games","OTDPSCEWCLZR");
    assert(fake.dma_ends==1 && fake.released);
#endif
    for(unsigned cd=0;cd<2;++cd) {
        reset();fake.storage=KUI_STORAGE_SCI;fake.cd=cd!=0;
        assert(kui_capture_start_target(fake.mode,"123456abcdef","/Games",NULL,NULL,
            false,false,true)==KUI_CAPTURE_COMPLETE);
#if KUI_SCI2_STORAGE_GUI
        assert(!strcmp(fake.order,NEW_ORDER));
        if(cd) for(unsigned mode=KUI_CAPTURE_RESUME;mode<=KUI_CAPTURE_VERIFY;++mode) {
            reset();fake.storage=KUI_STORAGE_SCI;fake.cd=true;fake.mode=(enum kui_capture_mode)mode;
            fake.admitted=true;fake.stats.format=KUI_CAPTURE_FORMAT_BIN_CUE;
            assert(kui_capture_start_target(fake.mode,"123456abcdef","/Games",NULL,NULL,
                false,false,true)==KUI_CAPTURE_COMPLETE);
            assert(!strcmp(fake.order,mode==KUI_CAPTURE_VERIFY?"OTDPSCEVCLZR":"OTDPSCEWCLZR"));
        }
#else
        assert(!strcmp(fake.order,"OTDPSCECLUR"));
#endif
    }
    reset();fake.storage=KUI_STORAGE_SCI;
    assert(kui_capture_start_target(fake.mode,"123456abcdef","/Games",NULL,NULL,
        false,true,false)==KUI_CAPTURE_COMPLETE);
    assert(!strcmp(fake.order,"OTDPSMuUNCECLuER"));
    puts("PASS SCI2 capture routing: format and destination policy, saved Verify and Resume, no fallback, cleanup");
}
#endif
static void remote_requests(void) {
    /* The saved-job browser is local. An identical path on the receiver
     * can refer to a different capture, even for the same physical disc. */
    for(unsigned mode=KUI_CAPTURE_RESUME;mode<=KUI_CAPTURE_VERIFY;++mode) {
        reset();run_success();reset();fake.mode=(enum kui_capture_mode)mode;
        assert(kui_capture_start_target(fake.mode,"123456abcdef","/Games","/Games/MDK2",
            NULL,false,true,false)==KUI_CAPTURE_FAILED);
        assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);
        assert(strstr(fake.log,"Automatic"));expect_empty_stats();
        reset();fake.mode=(enum kui_capture_mode)mode;
        assert(kui_capture_start_target(fake.mode,"123456abcdef","/Games","",
            NULL,false,true,false)==KUI_CAPTURE_COMPLETE);
        assert(!strcmp(fake.order,"OTDPSMuUNCECLuER") && fake.engine_calls==1);
    }
    reset();fake.cancel_in_config=true;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,
        false,true,false)==KUI_CAPTURE_STOPPED);
    assert(!strcmp(fake.order,"OTDPSMuU") && !fake.engine_calls);
    reset();fake.fail_unmount=1;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,
        false,true,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSMuU") && !fake.engine_calls);
#if KUI_SCI2_STORAGE_GUI
    reset();fake.storage=KUI_STORAGE_SCI;fake.fail_sci2_close=true;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,
        false,true,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSMuU") && !fake.engine_calls);
    assert(strstr(fake.log,"local card release failed"));
#endif
    /* A stop is safe to report only after the PC has confirmed cleanup. */
    for(unsigned failure=0;failure<2;++failure) {
        reset();fake.result=KUI_CAPTURE_STOPPED;
        if(failure)fake.fail_unmount=2;
        else fake.remote_close_ok=false;
        assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,
            false,true,false)==KUI_CAPTURE_FAILED);
        assert(!strcmp(fake.order,"OTDPSMuUNCECLuER"));expect_stats();
    }
}
static void selected_requests(void) {
    /* Copy all request strings before a refresh callback can change UI-owned
     * buffers. Sanitizing the folder label must not change optical metadata. */
    reset();char parent[128]="//Games/./My Discs//",label[96]="  New/Folder:* Label. ";
    strcpy(fake.destination,"/Games/My Discs");strcpy(fake.folder_label,"New_Folder__ Label");
    fake.mutate_destination=parent;fake.mutate_label=label;
    assert(kui_capture_start_selected(KUI_CAPTURE_NEW,"123456abcdef",parent,NULL,label,false)==KUI_CAPTURE_COMPLETE);
    assert(!strcmp(fake.order,"OTDPSCECLUR") && fake.engine_calls==1 && fake.simulated_writes==1);
    assert(!strcmp(parent,"/Changed during refresh") && !strcmp(label,"Changed during refresh"));expect_stats();
    for(unsigned mode=KUI_CAPTURE_RESUME;mode<=KUI_CAPTURE_VERIFY;mode++) {
        reset();fake.mode=(enum kui_capture_mode)mode;
        char exact[256]="0://Games/./Older Job (2)//",ignored[96];memset(ignored,'Q',sizeof(ignored));
        strcpy(fake.selected_job,"/Games/Older Job (2)");fake.mutate_job=exact;
        assert(kui_capture_start_selected(fake.mode,"123456abcdef","/Games",exact,ignored,false)==KUI_CAPTURE_COMPLETE);
        assert(!strcmp(fake.order,"OTDPSCECLUR") && fake.engine_calls==1);
        assert(fake.simulated_writes==(mode==KUI_CAPTURE_RESUME?1u:0u));
        assert(!strcmp(exact,"/Changed during refresh/Job"));expect_stats();
    }
    /* The exact selector has a larger bound than the destination parent. */
    reset();fake.mode=KUI_CAPTURE_RESUME;
    char exact[256];exact[0]='/';memset(exact+1,'A',127);exact[128]='/';memset(exact+129,'B',124);exact[253]=0;
    strcpy(fake.selected_job,exact);
    assert(kui_capture_start_selected(fake.mode,"123456abcdef","/Games",exact,NULL,false)==KUI_CAPTURE_COMPLETE);
    assert(fake.engine_calls==1);expect_stats();
    for(unsigned mode=KUI_CAPTURE_NEW;mode<=KUI_CAPTURE_VERIFY;mode++) {
        reset();fake.mode=(enum kui_capture_mode)mode;
        assert(kui_capture_start_selected(fake.mode,"123456abcdef","/Games","","",false)==KUI_CAPTURE_COMPLETE);
        assert(fake.engine_calls==1);expect_stats();
    }
    reset();fake.mode=KUI_CAPTURE_RESUME;fake.quick_resume=true;
    kui_options.resume_size[0]=false;strcpy(fake.selected_job,"/Games/Older");
    assert(kui_capture_start_selected(fake.mode,"123456abcdef","/Games","/Games/Older",NULL,true)==KUI_CAPTURE_COMPLETE);
    assert(!kui_options.resume_size[0]);expect_stats();

    const char *bad[]={"/","0:/","/Games/../Older","1:/Games/Older","/Games/NUL","/Games/trailing."};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++)for(unsigned stopped=0;stopped<2;stopped++) {
        reset();run_success();reset();fake.stop=stopped!=0;
        assert(kui_capture_start_selected(KUI_CAPTURE_RESUME,"123456abcdef","/Games",bad[i],NULL,false)==
            (stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED));
        assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
    }
    for(unsigned stopped=0;stopped<2;stopped++) {
        reset();run_success();reset();fake.stop=stopped!=0;
        assert(kui_capture_start_selected(KUI_CAPTURE_NEW,"123456abcdef","/Games","/Games/Older",NULL,false)==
            (stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED));
        assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
        reset();run_success();reset();fake.stop=stopped!=0;
        char too_long_label[96];memset(too_long_label,'X',sizeof(too_long_label));
        assert(kui_capture_start_selected(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,too_long_label,false)==
            (stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED));
        assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
        for(unsigned mode=KUI_CAPTURE_NEW;mode<=KUI_CAPTURE_VERIFY;mode+=2u) {
            reset();run_success();reset();fake.stop=stopped!=0;
            assert(kui_capture_start_selected((enum kui_capture_mode)mode,"123456abcdef","/Games",NULL,NULL,true)==
                (stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED));
            assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
        }
    }
    reset();run_success();reset();fake.refresh_ok=false;
    assert(kui_capture_start_selected(KUI_CAPTURE_VERIFY,"123456abcdef","/Games","/Games/Older",NULL,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"O") && !fake.engine_calls);expect_empty_stats();
}
int main(void) {
    expect_empty_stats();
#if KUI_SCI2_RIPPER
    sci2_requests();
#endif
    remote_requests();
    reset();fake.cancel_in_prepare=true;fake.reset_required=true;
    assert(kui_capture_start(KUI_CAPTURE_NEW,"123456abcdef","/Games")==KUI_CAPTURE_FAILED);
    assert(!fake.engine_calls);expect_empty_stats();
    reset();fake.result=KUI_CAPTURE_STOPPED;fake.reset_required=true;
    assert(kui_capture_start(KUI_CAPTURE_NEW,"123456abcdef","/Games")==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSCECLUR"));expect_stats();
    reset();fake.cd=true;
    assert(kui_capture_start(KUI_CAPTURE_NEW,"123456abcdef","/Games")==KUI_CAPTURE_FAILED);
    assert(!fake.engine_calls);
    reset();fake.cd=true;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,false,false,true)==KUI_CAPTURE_COMPLETE);
    assert(fake.engine_calls==1);
    reset();
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,false,true,false)==KUI_CAPTURE_COMPLETE);
    assert(!strcmp(fake.order,"OTDPSMuUNCECLuER"));
    reset();fake.remote_close_ok=false;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,false,true,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSMuUNCECLuER"));
    reset();fake.config_ok=false;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,false,true,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSMuU") && !fake.engine_calls);
    reset();fake.remote_ok=false;
    assert(kui_capture_start_target(KUI_CAPTURE_NEW,"123456abcdef","/Games",NULL,NULL,false,true,false)==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"OTDPSMuUN") && !fake.engine_calls);
    for(unsigned storage=KUI_STORAGE_SCIF;storage<=KUI_STORAGE_IDE;storage++) {
        for(unsigned result=KUI_READ_OK;result<=KUI_READ_FATAL;++result) {
            reset();fake.storage=storage;fake.exercise_dma=true;
            fake.dma_result=(enum kui_read_result)result;
#if KUI_SCI2_RIPPER
            if(storage==KUI_STORAGE_SCI) {
                run_destination("/Games",NEW_ORDER);
                continue;
            }
#endif
            run_success();
        }
    }
    /* Completion is not necessarily read-back verification. Preserve exactly
     * what the engine reports for every action and returned outcome. */
    for(unsigned mode=KUI_CAPTURE_NEW;mode<=KUI_CAPTURE_VERIFY;++mode) {
        for(unsigned verified=0;verified<2;++verified) {
            reset();fake.mode=(enum kui_capture_mode)mode;
            fake.stats.verified=verified!=0;fake.stats.crc_only=verified==0;
            kui_options.capture_crc_only[0]=verified==0;
            kui_options.end_readback[0]=verified!=0;
            run_success();
        }
        for(unsigned stopped=0;stopped<2;++stopped) {
            /* Seed an earlier complete outcome, then reject before any I/O. */
            reset();run_success();reset();fake.mode=(enum kui_capture_mode)mode;
            fake.refresh_ok=false;fake.stop=stopped!=0;
            enum kui_capture_result want=stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
            assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==want);
            assert(!strcmp(fake.order,"O"));
            assert(fake.engine_calls==0 && fake.simulated_writes==0);
            assert(strstr(fake.log,"Capture refused") && strstr(fake.log,"no dump writes"));
            expect_empty_stats();
        }
    }
    /* Output selection comes from the preferences loaded for this operation,
     * rather than a stale global value from before refresh. */
    for(unsigned format=0;format<KUI_CAPTURE_FORMAT_COUNT;++format) {
        reset();fake.load_format=true;fake.loaded_format=(enum kui_capture_format)format;
        run_success();assert(kui_options.capture_format==fake.loaded_format);
    }
    /* Quick resume overrides only the local options passed to a Resume call.
     * It does not overwrite configured full resume, hash/readback choices, or
     * bench lists. Job hash compatibility is checked by the engine, not guessed
     * from today's preferences (covered by test_capture_options.py). */
    for(unsigned crc_only=0;crc_only<2;++crc_only) {
        reset();fake.mode=KUI_CAPTURE_RESUME;fake.quick_resume=true;
        kui_options.capture_crc_only[0]=crc_only!=0;
        kui_options.resume_size[0]=false;
        kui_options.resume_size[1]=true;kui_options.resume_check_count=2;
        struct kui_options before=kui_options;
        assert(kui_capture_resume_quick("123456abcdef","/Games")==KUI_CAPTURE_COMPLETE);
        assert(!strcmp(fake.order,"OTDPSCECLUR") && fake.engine_calls==1 && fake.simulated_writes==1);
        assert(!memcmp(&before,&kui_options,sizeof(before)));expect_stats();
        for(unsigned mode=KUI_CAPTURE_NEW;mode<=KUI_CAPTURE_VERIFY;++mode) {
            fake.order_size=0;fake.order[0]=0;fake.engine_calls=fake.simulated_writes=0;
            fake.mode=(enum kui_capture_mode)mode;fake.quick_resume=false;
            run_success();
            assert(!memcmp(&before,&kui_options,sizeof(before)));
        }
    }
    /* Opting in cannot bypass either fail-closed destination or configuration
     * validation. A failed quick attempt must not leak its mode to another run. */
    reset();fake.mode=KUI_CAPTURE_RESUME;fake.quick_resume=true;
    kui_options.resume_size[0]=false;
    assert(kui_capture_resume_quick("123456abcdef","/../Games")==KUI_CAPTURE_FAILED);
    assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
    fake.refresh_ok=false;
    assert(kui_capture_resume_quick("123456abcdef","/Games")==KUI_CAPTURE_FAILED);
    assert(!strcmp(fake.order,"O") && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
    fake.refresh_ok=true;fake.quick_resume=false;fake.order_size=0;fake.order[0]=0;
    run_success();assert(!kui_options.resume_size[0]);
    /* Normalize once before options/media access, and retain that stable path
     * throughout the synchronous engine call. */
    reset();strcpy(fake.destination,"/Games/My Discs");
    run_destination("//Games/./My Discs//","OTDPSCECLUR");
    const char *invalid[]={NULL,"","Games","0:/Games","/../Games","/Games/..",
        "/Games/Bad\"Name","/Games/Bad?Name","/Games/NUL","/Games/trailing."};
    for(unsigned i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i) {
        for(unsigned stopped=0;stopped<2;++stopped) {
            reset();run_success();reset();fake.stop=stopped!=0;
            enum kui_capture_result want=stopped?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
            assert(kui_capture_start(fake.mode,"123456abcdef",invalid[i])==want);
            assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);
            assert(strstr(fake.log,"invalid or too-long destination") && strstr(fake.log,"no dump writes"));
            expect_empty_stats();
        }
    }
    reset();run_success();reset();
    char too_long[KUI_DEST_ROOT_CAP+1];memset(too_long,'x',sizeof(too_long)-1);
    too_long[0]='/';too_long[sizeof(too_long)-1]=0;
    assert(kui_capture_start(fake.mode,"123456abcdef",too_long)==KUI_CAPTURE_FAILED);
    assert(!fake.order[0] && !fake.engine_calls && !fake.simulated_writes);expect_empty_stats();
    /* A catalog result is an observation, not an adapter-generated success.
     * Missing, inconclusive and unchecked outcomes preserve their own grade. */
    for(int grade=KUI_KNOWN_ERROR;grade<=KUI_KNOWN_FULL_MATCH;++grade) {
        reset();fake.stats.reference.result=(enum kui_known_result)grade;
        fake.stats.reference_checked=grade!=KUI_KNOWN_CANCELLED;run_success();
    }
    for(unsigned failure=0;failure<4;++failure) {
        reset();run_success();reset();
        if(failure<3)fake.storage=KUI_STORAGE_SCI;
        if(failure==0) fake.prepare_ok=false;
        if(failure==1) fake.cancel_in_prepare=true;
        if(failure==2) fake.plan_ok=false;
        if(failure==3) fake.connect_ok=false;
        assert(kui_capture_start(fake.mode,"123456abcdef","/Games")==
            (failure==1?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED));
        assert(!strcmp(fake.order,failure<2?"OTD":failure==2?"OTDP":"OTDPS"));
        assert(fake.engine_calls==0 && fake.simulated_writes==0);expect_empty_stats();
    }
    /* Interrupted engine runs retain their partial bytes and job location. */
    for(unsigned result=KUI_CAPTURE_FAILED;result<=KUI_CAPTURE_STOPPED;++result) {
        reset();fake.result=(enum kui_capture_result)result;fake.stats.verified=false;
        fake.stats.bytes=321;strcpy(fake.stats.job_dir,"/KUI/dumps/partial");run_success();
    }
    selected_requests();
    puts("PASS capture adapter: fail-closed inputs, per-action quick resume without persistent changes, named output/reference outcomes, fresh stats");
    return 0;
}
