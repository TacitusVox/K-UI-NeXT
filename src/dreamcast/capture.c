/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.h"
#include "capture_dma.h"
#include "storage_session.h"
#if KUI_SCI2_RIPPER
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_trial.h"
#include "sci2_native.h"
#else
#include "sci2_gate.h"
#endif
#include "sci2_session.h"
#include <stdlib.h>
#endif
#include "kui/capture_network.h"
#include "kui/network_bba.h"
#include "kui/network_w5500.h"
#include "kui/network_wifi.h"
#include <kos/thread.h>
#include <kos/timer.h>
#include <string.h>

static struct kui_capture_stats last_stats;
const struct kui_capture_stats *kui_capture_last_stats(void) { return &last_stats; }
static bool cancelled(void *ctx) { (void)ctx;return kui_cancelled(); }
static uint64_t now(void *ctx) { (void)ctx;return timer_ms_gettime64(); }
static uint64_t now_us(void *ctx) { (void)ctx;return timer_us_gettime64(); }
static enum kui_capture_result refused(const char *reason) {
    kui_log("Capture refused: %s; no dump writes",reason);
    return kui_cancelled()?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
}

static void clear_network_config(struct kui_network_rip_config *config) {
    volatile uint8_t *p=(volatile uint8_t *)config;
    for(size_t i=0;i<sizeof(*config);i++)p[i]=0;
}
static struct kui_capture_network *open_pc_volume(void) {
    /* The receiver configuration lives on the local card. Release that
     * volume before mounting the receiver under the same FatFs drive ID. */
    struct kui_network_rip_config config={0};
    char problem[128]={0};
    FATFS fs;
    struct kui_storage_session card={0};
    const char *fault=kui_storage_session_open(&card,false);
    if(fault) {
        kui_log("PC destination refused: %s",fault);
        return NULL;
    }
    bool ok=kui_mount(&fs,kui_log) && kui_capture_network_config_load(&config,problem);
    fault=kui_storage_session_close(&card);
    struct kui_capture_network *remote=NULL;
    if(ok && !fault && !kui_cancelled()) {
        const struct kui_net_ports ports={.w5500=kui_w5500_console_port(),
            .wifi=kui_wifi_console_port(),.bba=kui_bba_console_port()};
        remote=kui_capture_network_start(&ports,&config,kui_log,kui_cancelled,NULL,problem);
    }
    clear_network_config(&config);
    if(fault) kui_log("PC destination refused: %s",fault);
    else if(!remote && !kui_cancelled())
        kui_log("PC destination refused: %s",problem[0]?problem:"local configuration unavailable");
    return remote;
}

/* Sleeps, so the screen and controller keep running. B ends it at once. */
static bool retry_wait(void *ctx,unsigned ms) {
    (void)ctx;
    for(uint64_t start=timer_ms_gettime64();timer_ms_gettime64()-start<ms;thd_sleep(10))
        if(kui_cancelled()) return false;
    return !kui_cancelled();
}

#if KUI_SCI2_RIPPER
struct capture_target {
    struct capture_dma dma; /* First member for capture_read_begin/end. */
    struct kui_capture_options *options;
#if KUI_SCI2_SPECIAL_GUI
    struct kui_storage_session *card;
    bool standalone_verify;
#else
    bool consumed,active;
#endif
};

#if KUI_SCI2_SPECIAL_GUI
/* Resume at an exact checkpoint can leave the first actual card write
 * until the first appended chunk. That write checks the live CID, which
 * requires an idle drive. Decline speculative DMA until it has passed.
 * The engine keeps reading synchronously and retries prefetch next chunk. */
static bool native_read_begin(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    return !kui_sci2_native_first_write_pending() && capture_read_begin(ctx,fad,sectors,out);
}
#endif

static void allocate_windows(struct kui_capture_options *options) {
    _Static_assert(KUI_CAPTURE_DMA_SECTORS<=KUI_OPT_SWEEP_CHUNK_MAX,"GD DMA limit");
    options->windows=aligned_alloc(32,sizeof(*options->windows));
    if(options->windows) options->windows->schedule=kui_sci2_schedule;
    else kui_log("SCI2 working memory busy, using 32-sector buffers");
}

/* SCI2 only. The other drivers keep their own limits. */
static void allow_card_pauses(void) {
    if(!kui_sci2_capture_wait()) kui_log("SCI2 capture: normal card wait limit");
}

static bool reopen_saved(void *ctx,bool writable) {
    struct capture_target *target=ctx;
#if KUI_SCI2_SPECIAL_GUI
    if(!kui_sci2_native_trial(target->card,writable)) return false;
    /* Resume can also elect a protected repaired job. Only the separate
     * Verify command opts in, after every comparison pass has finished. */
    if(target->standalone_verify && (writable || !kui_sci2_native_verify_reads(true))) return false;
#else
    target->consumed=true;
    target->active=kui_sci2_saved_open(writable);
    if(!target->active) return false;
#endif
    if(writable) allow_card_pauses();
    /* Prefix reads benefit from the large windows even with optical DMA
     * disabled. The engine separately checks eligibility for wide writes. */
    if(last_stats.format==KUI_CAPTURE_FORMAT_GDI)
        allocate_windows(target->options);
    return true;
}
#endif

enum kui_capture_result kui_capture_start_target(enum kui_capture_mode mode,const char *build,
    const char *destination,const char *job_directory,const char *folder_label,
    bool quick_resume,bool network,bool cd_toc) {
    memset(&last_stats,0,sizeof(last_stats));
    if(quick_resume && mode!=KUI_CAPTURE_RESUME)
        return refused("Quick Resume requires Resume mode");
    char parent[KUI_DEST_ROOT_CAP];
    if(!kui_destination_normalize(parent,destination))
        return refused("invalid or too-long destination");
    char selected[KUI_DEST_JOB_CAP]={0},label[KUI_DEST_TITLE_CAP]={0};
    if(job_directory && *job_directory) {
        if(network)
            return refused("saved job selection is local. Use Automatic for PC Resume or Verify");
        if(mode==KUI_CAPTURE_NEW || !kui_destination_job_normalize(selected,job_directory))
            return refused("invalid exact saved job");
    }
    if(mode==KUI_CAPTURE_NEW && folder_label && *folder_label) {
        if(!memchr(folder_label,0,KUI_DEST_TITLE_CAP)) return refused("folder label too long");
        kui_destination_title(label,folder_label);
    }
    /* These local values live through the synchronous capture call; the engine
     * never borrows the UI's mutable destination buffer. */
    struct kui_toc sessions[2];struct kui_capture_plan plan;
    /* Missing configuration is valid; unreadable/rejected configuration must
     * not silently weaken a user's requested verification policy. */
    if(!kui_options_refresh()) return refused("preferences or bench.cfg could not be loaded");
    struct kui_capture_output output={.parent=parent,.game_names=true,
        .format=kui_options.capture_format,.folder_label=label[0]?label:NULL};
    kui_disc_timing_reset();
    bool is_cd=false;
    bool prepared=cd_toc?kui_disc_prepare_capture(sessions,&is_cd):kui_disc_prepare(sessions);
    if(!prepared || kui_cancelled())
        return kui_cancelled() && !kui_disc_reset_required()?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
    if(!(is_cd?kui_plan_cd_tracks(&sessions[0],&plan):kui_plan_tracks(sessions,&plan))) {
        kui_log("Unsupported TOC for this capture profile; no dump files written");return KUI_CAPTURE_FAILED;
    }
    if(is_cd) {
        output.format=KUI_CAPTURE_FORMAT_BIN_CUE;
        kui_log("CD capture: full TOC INDEX01 intervals, BIN/CUE output; no subchannel/index reconstruction");
        kui_log("Single-session scope declared by user; session count is not queried from firmware");
    }
    struct kui_capture_network *remote=NULL;
    if(network) {
        remote=open_pc_volume();
        if(!remote) return kui_cancelled()?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
    }
#if KUI_SCI2_RIPPER
    /* For saved jobs, only the checkpoint can tell us the actual format.
     * Resolve and admit it before requesting access to append data. */
    const bool raw=!cd_toc && output.format==KUI_CAPTURE_FORMAT_GDI;
#if KUI_SCI2_STORAGE_GUI
    const bool supported=(unsigned)output.format<KUI_CAPTURE_FORMAT_COUNT;
#else
    const bool supported=raw;
#endif
#endif
#if KUI_SCI2_SPECIAL_GUI
    /* Select the job on a protected SCI2 volume. The engine elects the
     * saved checkpoint before requesting the pinned trial via reopen_saved.
     * SCIF and IDE keep their ordinary local connection throughout. */
    struct kui_storage_session card={0};
    const char *fault=network?NULL:kui_storage_session_open(&card,false);
    if(fault) return kui_storage_session_stopped(fault)?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
    const bool trial=mode==KUI_CAPTURE_NEW && card.sci2;
    if(trial && (!supported || !kui_sci2_native_trial(&card,true))) {
        kui_log("SCI2 checks incomplete. No new dump started.");
        if(kui_storage_session_close(&card) || kui_sci2_storage_faulted()) return KUI_CAPTURE_FAILED;
        return kui_cancelled()?KUI_CAPTURE_STOPPED:KUI_CAPTURE_FAILED;
    }
#else
#if KUI_SCI2_RIPPER
    const bool trial=mode==KUI_CAPTURE_NEW && !network && supported &&
        kui_storage_active()==KUI_STORAGE_SCI;
    if(trial) {
        if(!kui_sci2_capture_open()) {
            kui_log("SCI2 checks incomplete. No new dump started.");
            return KUI_CAPTURE_FAILED;
        }
    } else
#endif
    if(!network && !kui_sd_connect()) return KUI_CAPTURE_FAILED;
#endif
    /* Use the first value of each benchmark list. Resume keeps the recorded hash mode. */
    struct kui_capture_options options={
        .crc_only=kui_options.capture_crc_only[0],.skip_end_readback=!kui_options.end_readback[0],
        .resume_size_only=quick_resume || kui_options.resume_size[0],
        .sample_every=kui_options.sample_readback[0],
        .read_dma=kui_options.capture_dma[0],.output=&output,
        .retry_limit=kui_options.capture_retry_limit,.strict_sectors=kui_options.capture_strict_sectors,
        .job_directory=selected[0]?selected:NULL};
#if KUI_SCI2_RIPPER
#if KUI_SCI2_SPECIAL_GUI
    struct capture_target target={.options=&options,.card=&card,
        .standalone_verify=mode==KUI_CAPTURE_VERIFY};
#else
    struct capture_target target={.options=&options,.active=trial};
#endif
    if(trial) allow_card_pauses();
    if(trial && !raw) {
        /* Conversions and CD jobs retain their own sector checks, ordinary
         * buffers and mandatory readbacks. Only the card driver changes. */
        kui_log("SCI2 %s: standard capture buffers",kui_capture_format_name(output.format));
    } else if(trial) {
        /* Keep the selected CRC32 policy. The engine enforces full reads
         * for SHA-256 and for explicit Verify, independently of this flag. */
        kui_log("SCI2 GDI: %s",options.crc_only && options.skip_end_readback ?
            "stream CRC32, end readback off" : "full end readback");
        if(options.read_dma && options.crc_only && !options.sample_every && !options.strict_sectors)
            allocate_windows(&options);
    }
#else
    struct capture_dma target={0};
#endif
    struct kui_capture_ops ops={
        .ctx=&target,.read=kui_disc_read_capture,.cancelled=cancelled,.now_ms=now,
        .progress=kui_capture_status,.log=kui_log,.build=build,.now_us=now_us,
        .read_phase=kui_disc_timing_phase,.read_begin=capture_read_begin,.read_end=capture_read_end,
        .options=&options,.stats=&last_stats,.recover=kui_disc_recover,.pause=retry_wait
    };
#if KUI_SCI2_RIPPER
#if KUI_SCI2_SPECIAL_GUI
    if(card.sci2) ops.read_begin=native_read_begin;
    if((mode==KUI_CAPTURE_VERIFY || mode==KUI_CAPTURE_RESUME) && card.sci2)
#else
    if((mode==KUI_CAPTURE_VERIFY || mode==KUI_CAPTURE_RESUME) && !network &&
#if !KUI_SCI2_STORAGE_GUI
       !cd_toc &&
#endif
       kui_storage_selected()==KUI_STORAGE_SCI && kui_storage_active()==KUI_STORAGE_SCI)
#endif
        options.reopen_saved=reopen_saved;
#endif
    /* Whole-operation CPU split: how much of this capture the UI thread took. */
    struct kui_cpu_census cpu_before,cpu_after;
    kui_cpu_census_mark(&cpu_before);
    enum kui_capture_result result=kui_capture(&plan,&ops,mode);
    kui_cpu_census_mark(&cpu_after);
    kui_cpu_census_log(kui_log,"operation","(setup+capture+verify)",&cpu_before,&cpu_after);
    if(remote) {
        /* The engine unmounts on every exit. Refuse to leave a stale remote
         * mount registered even after a failed operation. Reports reconnect
         * the local card only after this session has ended. */
        if(f_mount(NULL,"0:",0)!=FR_OK) {
            kui_log("PC destination: final unmount failed");
            result=KUI_CAPTURE_FAILED;
        }
        if(!kui_capture_network_end(remote)) result=KUI_CAPTURE_FAILED;
    }
#if KUI_SCI2_RIPPER
#if KUI_SCI2_SPECIAL_GUI
    else {
        if(target.standalone_verify && card.sci2) (void)kui_sci2_native_verify_reads(false);
        /* Close even after a refused checkpoint or interrupted trial. */
        if(kui_storage_session_close(&card) || kui_sci2_storage_faulted()) result=KUI_CAPTURE_FAILED;
#else
    else if(target.active) {
        if(!kui_sci2_capture_close()) result=KUI_CAPTURE_FAILED;
#endif
        /* A failed abort can leave firmware writing to the target. The
         * gate blocks another session until reset. Never recycle it. */
        if(options.windows && !kui_disc_read_pending(NULL)) free(options.windows);
    }
#if !KUI_SCI2_SPECIAL_GUI
    else if(!target.consumed) kui_sd_disconnect();
#endif
#else
    else kui_sd_disconnect();
#endif
    kui_disc_timing_report();
    /* A Stop that triggered an unconfirmed abort needs a reset, even if
     * the already captured prefix was safely checkpointed. */
    return kui_disc_reset_required()?KUI_CAPTURE_FAILED:result;
}
enum kui_capture_result kui_capture_start(enum kui_capture_mode mode,const char *build,
    const char *destination) {
    return kui_capture_start_target(mode,build,destination,NULL,NULL,false,false,false);
}
enum kui_capture_result kui_capture_start_selected(enum kui_capture_mode mode,const char *build,
    const char *destination,const char *job_directory,const char *folder_label,bool quick_resume) {
    return kui_capture_start_target(mode,build,destination,job_directory,folder_label,quick_resume,false,false);
}
enum kui_capture_result kui_capture_resume_quick(const char *build,const char *destination) {
    /* This opt-in changes only this call's local options. Checkpoint identity,
     * size checks and SHA-256 job compatibility stay with the existing engine;
     * no preferences or bench.cfg values are rewritten. */
    return kui_capture_start_target(KUI_CAPTURE_RESUME,build,destination,NULL,NULL,true,false,false);
}
