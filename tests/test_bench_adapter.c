/* SPDX-License-Identifier: GPL-3.0-only */
/* Run the Dreamcast adapter against a drive that can fail to finish an abort.
 * A missing disc alone must still allow the SD and hash benchmarks. */
#include "platform.h"
#include "kui/settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum fault {NONE, NO_DISC, STOP, RESET, RESET_ON_STOP, DMA_TIMEOUT, DMA_STOP};
static struct {
    enum fault fault;
    bool disc, stop, reset, ran, reset_logged;
    unsigned disconnects;
} fake;

bool kui_disc_prepare(struct kui_toc sessions[2]) {
    memset(sessions,0,2*sizeof(*sessions));
    return fake.disc;
}
bool kui_disc_reset_required(void) {return fake.reset;}
bool kui_cancelled(void) {return fake.stop;}
void kui_log(const char *format,...) {
    if(strstr(format,"reset required")) fake.reset_logged=true;
}
bool kui_disc_read_begin(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    (void)ctx;(void)fad;(void)sectors;(void)out;
    return true;
}
enum kui_read_result kui_disc_read_end(void *ctx) {
    (void)ctx;
    fake.reset=fake.fault==DMA_STOP || fake.fault==DMA_TIMEOUT;
    return fake.reset || fake.stop?KUI_READ_FATAL:KUI_READ_OK;
}
enum kui_bench_result kui_bench(const struct kui_bench_ops *ops,const struct kui_options *opt) {
    (void)opt;
    fake.ran=true;
    assert((ops->read_begin!=NULL)==fake.disc);
    if(fake.disc) {
        _Alignas(32) uint8_t out[2*KUI_RAW_BYTES];
        assert(ops->read_begin(ops->ctx,45150,2,out));
        fake.stop=fake.fault==DMA_STOP;
        (void)ops->read_end(ops->ctx);
    }
    /* A stopped bench and a pipeline that skipped its failed row must both
     * yield to the adapter's drive-reset latch. */
    return fake.stop?KUI_BENCH_STOPPED:KUI_BENCH_COMPLETE;
}

static void check(enum fault fault,enum kui_bench_result expected) {
    memset(&fake,0,sizeof(fake));
    fake.fault=fault;
    fake.disc=fault==NONE || fault==DMA_STOP || fault==DMA_TIMEOUT;
    fake.stop=fault==STOP || fault==RESET_ON_STOP;
    fake.reset=fault==RESET || fault==RESET_ON_STOP;
    bool should_run=!fake.stop && !fake.reset;
    assert(kui_bench_start()==expected);
    assert(fake.ran==should_run);
    assert(fake.reset_logged==fake.reset);
    assert(fake.disconnects==(fake.ran?2u:1u));
}

int main(void) {
    check(NONE,KUI_BENCH_COMPLETE);
    check(NO_DISC,KUI_BENCH_COMPLETE);
    check(STOP,KUI_BENCH_STOPPED);
    check(RESET_ON_STOP,KUI_BENCH_FAILED);
    check(RESET,KUI_BENCH_FAILED);
    check(DMA_TIMEOUT,KUI_BENCH_FAILED);
    check(DMA_STOP,KUI_BENCH_FAILED);
    puts("PASS bench adapter: reset required overrides Stop and skipped pipeline rows");
    return 0;
}

/* Unrelated platform services needed by the real adapter. */
void kui_options_default(struct kui_options *o) {
    memset(o,0,sizeof(*o));o->sections=KUI_SEC_PIPELINE;
}
bool kui_options_overlay(struct kui_options *o,const char *path,kui_log_fn log) {
    (void)o;(void)path;(void)log;return true;
}
void kui_options_log(const struct kui_options *o,kui_log_fn log) {(void)o;(void)log;}
bool kui_settings_load(struct kui_settings *s,kui_log_fn log) {
    (void)log;memset(s,0,sizeof(*s));return true;
}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *drive,BYTE now) {(void)fs;(void)drive;(void)now;return FR_OK;}
bool kui_sd_connect(void) {return true;}
void kui_sd_disconnect(void) {++fake.disconnects;}
void kui_sd_set_params(unsigned transport,bool crc) {(void)transport;(void)crc;}
unsigned kui_sd_active_sci(void) {return KUI_STORAGE_SCI;}
unsigned kui_storage_active(void) {return KUI_STORAGE_SCI;}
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
enum kui_capture_result kui_capture_bench(const struct kui_capture_ops *ops,uint32_t fad,
    unsigned sectors,bool audio,enum kui_capture_mode mode) {
    (void)ops;(void)fad;(void)sectors;(void)audio;(void)mode;return KUI_CAPTURE_FAILED;
}
