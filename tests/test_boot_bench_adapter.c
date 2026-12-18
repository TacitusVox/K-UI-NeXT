/* SPDX-License-Identifier: GPL-3.0-only */
/* Standalone CD benchmark worker against a simulated SD/GD adapter.
 * Exercise the original core's SCIF request for the capture section, too. */
#include "platform.h"
#include "boot_storage.h"
#include "kui/settings.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum fault {
    GOOD, CONFIG_OPEN, MOUNT, OVERLAY, UNMOUNT, CONFIG_CLOSE, CANCEL,
    WRITE_OPEN, OTHER_DEVICE, WRITE_CLOSE, GD_RESET
};
static struct {
    enum fault fault;
    unsigned target, requested, reads, writes, unmounts;
    bool config, connected, halted, pending, reset, ran, ide_options, ide_result;
} state;

void kui_boot_config_read(bool on) {state.config=on;}
void kui_boot_storage_halt(void) {state.halted=true;}
bool kui_boot_storage_halted(void) {return state.halted || state.pending || state.reset;}
bool kui_cancelled(void) {return state.fault==CANCEL;}
void kui_sd_set_params(unsigned target,bool crc) {
    assert(!state.connected && target==state.target && crc);
    state.requested=target;
}
bool kui_sd_connect(void) {
    assert(!state.connected && state.requested==state.target && !kui_boot_storage_halted());
    if(state.config) {
        ++state.reads;
        if(state.fault==CONFIG_OPEN) return false;
    } else {
        ++state.writes;
        if(state.fault==WRITE_OPEN) return false;
    }
    state.connected=true;
    return true;
}
unsigned kui_storage_active(void) {
    assert(state.connected);
    if(state.fault==OTHER_DEVICE && state.writes) return (state.target+1)%KUI_STORAGE_AUTO;
    return state.target;
}
unsigned kui_sd_active_sci(void) {return kui_storage_active();}
const char *kui_storage_name(unsigned target) {
    assert(target==state.target);
    return target==KUI_STORAGE_IDE?"IDE/CF":target==KUI_STORAGE_SCI?"SCI2 SD":"SCIF SD";
}
void kui_sd_disconnect(void) {
    if(state.connected && (state.writes?state.fault==WRITE_CLOSE:state.fault==CONFIG_CLOSE))
        kui_boot_storage_halt();
    state.connected=false;
}
bool kui_mount(FATFS *fs,kui_log_fn log) {
    (void)fs;(void)log;
    assert(state.connected && !state.writes);
    return state.fault!=MOUNT;
}
FRESULT f_mount(FATFS *fs,const TCHAR *drive,BYTE now) {
    assert(!fs && !strcmp(drive,"0:") && !now && state.connected);
    ++state.unmounts;
    return state.fault==UNMOUNT?FR_DISK_ERR:FR_OK;
}
bool kui_settings_load(struct kui_settings *s,kui_log_fn log) {
    (void)log;memset(s,0,sizeof(*s));return true;
}
void kui_options_default(struct kui_options *o) {
    memset(o,0,sizeof(*o));o->sections=KUI_SEC_SD|KUI_SEC_CAPTURE;
}
bool kui_options_overlay(struct kui_options *o,const char *path,kui_log_fn log) {
    (void)log;assert(!strcmp(path,"0:/KUI/bench.cfg"));
    o->sd_if_count=2;o->sd_if[0]=KUI_STORAGE_SCIF;o->sd_if[1]=KUI_STORAGE_SCI;
    o->sd_crc_count=2;o->sd_crc[0]=false;o->sd_crc[1]=true;
    return state.fault!=OVERLAY;
}
void kui_options_log(const struct kui_options *o,kui_log_fn log) {
    log("OPTIONS sd_if=%s sd_crc=%s",o->sd_if[0]?"sci":"scif",o->sd_crc[0]?"on":"off");
}
void kui_log(const char *fmt,...) {
    char row[256];va_list args;va_start(args,fmt);
    vsnprintf(row,sizeof(row),fmt,args);va_end(args);
    if(!strcmp(row,"OPTIONS sd_if=ide sd_crc=na")) state.ide_options=true;
    if(!strcmp(row,"BENCH sd transport if=ide crc=na")) state.ide_result=true;
}

bool kui_disc_prepare(struct kui_toc sessions[2]) {(void)sessions;return true;}
bool kui_disc_reset_required(void) {return state.reset;}
bool kui_disc_read_begin(void *ctx,uint32_t fad,unsigned n,uint8_t *out) {
    (void)ctx;(void)fad;(void)n;(void)out;
    assert(!state.pending);state.pending=true;return true;
}
enum kui_read_result kui_disc_read_end(void *ctx) {
    (void)ctx;assert(state.pending);state.pending=false;
    if(state.fault==GD_RESET) {state.reset=true;return KUI_READ_FATAL;}
    return KUI_READ_OK;
}
enum kui_capture_result kui_capture_bench(const struct kui_capture_ops *ops,uint32_t fad,
    unsigned sectors,bool audio,enum kui_capture_mode mode) {
    (void)audio;(void)mode;
    _Alignas(32) uint8_t out[2*KUI_RAW_BYTES];
    assert(ops->read_begin(ops->ctx,fad,sectors,out));
    /* The core may write the previous buffer before its read_end call. */
    assert(!state.pending);
    assert(!ops->read_begin(ops->ctx,fad,sectors,out));
    assert(ops->read_end(ops->ctx)==(state.reset?KUI_READ_FATAL:KUI_READ_OK));
    return state.reset?KUI_CAPTURE_FAILED:KUI_CAPTURE_COMPLETE;
}
enum kui_bench_result kui_bench(const struct kui_bench_ops *ops,const struct kui_options *o) {
    assert(!state.connected && !state.config && state.unmounts==1 && !state.halted);
    assert(o->sd_if_count==1 && o->sd_if[0]==state.target);
    assert(o->sd_crc_count==1 && o->sd_crc[0]);
    state.ran=true;
    int got=ops->reconnect(ops->ctx,o->sd_if[0],true);
    if(state.fault==OTHER_DEVICE || state.fault==WRITE_OPEN) {
        assert(got<0);return KUI_BENCH_FAILED;
    }
    assert(got==(int)state.target && state.connected);
    ops->log("BENCH sd transport if=%s crc=on",got?"sci":"scif");
    got=ops->reconnect(ops->ctx,KUI_STORAGE_SCIF,true);
    if(state.fault==WRITE_CLOSE) {
        assert(got<0 && state.halted);return KUI_BENCH_FAILED;
    }
    assert(got==(int)state.target && state.connected);
    struct kui_capture_options options={.read_dma=true};
    struct kui_capture_stats stats={0};
    enum kui_capture_result result=ops->capture_run(ops->ctx,45150,2,false,KUI_CAPTURE_NEW,&options,&stats);
    assert(result==(state.reset?KUI_CAPTURE_FAILED:KUI_CAPTURE_COMPLETE));
    /* A successful outer result cannot override a latched drive failure. */
    return KUI_BENCH_COMPLETE;
}

void kui_ui_set_hz(unsigned hz) {(void)hz;}
void kui_disc_set_yield_us(unsigned us) {(void)us;}
void kui_disc_timing_reset(void) {}
void kui_disc_timing_report(void) {}
void kui_disc_timing_phase(void *ctx,bool capture) {(void)ctx;(void)capture;}
void kui_cpu_census_mark(struct kui_cpu_census *out) {(void)out;}
uint64_t timer_ms_gettime64(void) {return 0;}
uint64_t timer_us_gettime64(void) {return 0;}
uint16_t net_crc16ccitt(const uint8_t *p,int size,uint16_t start) {(void)p;(void)size;return start;}
const char *kui_bench_fad_note(const struct kui_toc sessions[2],uint32_t fad,bool audio) {
    (void)sessions;(void)fad;(void)audio;return NULL;
}
enum kui_read_result kui_disc_read_raw(void *ctx,uint32_t fad,unsigned n,uint8_t *out) {
    (void)ctx;(void)fad;(void)n;(void)out;return KUI_READ_FATAL;
}
enum kui_read_result kui_disc_read_probe(void *ctx,uint32_t fad,unsigned n,unsigned us,
    const uint8_t **data,struct kui_probe_stats *stats) {
    (void)ctx;(void)fad;(void)n;(void)us;(void)data;(void)stats;return KUI_READ_FATAL;
}

int main(void) {
    for(unsigned target=KUI_STORAGE_SCIF;target<KUI_STORAGE_AUTO;target++) {
        for(enum fault fault=GOOD;fault<=GD_RESET;fault++) {
            memset(&state,0,sizeof(state));
            state.target=state.requested=target;state.fault=fault;
            enum kui_bench_result expected=fault==GOOD?KUI_BENCH_COMPLETE:
                fault==CANCEL?KUI_BENCH_STOPPED:KUI_BENCH_FAILED;
            assert(kui_bench_start()==expected);
            assert(!state.config && !state.connected && !state.pending && state.requested==target);
            assert(state.reads==1 && state.unmounts==(fault==CONFIG_OPEN?0u:1u));
            if(fault==GOOD || fault==GD_RESET) {
                assert(state.ran && state.writes==2);
                if(target==KUI_STORAGE_IDE) assert(state.ide_options && state.ide_result);
            } else if(fault<=CANCEL) assert(!state.ran && !state.writes);
            else assert(state.ran && state.writes==1);
            if(fault==UNMOUNT || fault==CONFIG_CLOSE || fault==OTHER_DEVICE || fault==WRITE_CLOSE)
                assert(state.halted);
        }
    }
    puts("PASS CD bench: transport pin, protected config, release faults, IDE labels and GD prefetch");
    return 0;
}
