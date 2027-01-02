/* SPDX-License-Identifier: GPL-3.0-only */
#include "sci2_session.h"
#if KUI_SCI2_BOOT
#include "boot_storage.h"
#endif
#include "sci2_gate.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_fault.h"
#endif
#if KUI_SCI2_NATIVE_GUI
#include "sci_audit.h"
#include "sci2_native.h"
#if KUI_SCI2_SPECIAL_GUI
#include "kui/cd_audio.h"
#endif
#endif
#include "platform.h"
#include "kui/media.h"
#if KUI_SCI2_STORAGE_GUI
#include "kui/storage_error.h"
#endif
#include "kui/vmu_backing.h"
#include "sd_reader.h"
#include "reader.h"
#include "writer.h"
#include "sh4.h"
#if KUI_SCI2_FTP
#include "sci2_ftp_rx.h"
#endif
#include <inttypes.h>
#include <stdio.h>
#include <kos/timer.h>
#include <string.h>

enum { BURST = 15 };

struct totals {
    uint64_t blocks, us, wait_us;
    uint32_t calls, worst_us;
};

/* Never place DMA targets on a worker stack. No path can recycle the
 * buffers after a failed release, including a second attempt to open. */
static _Alignas(32) uint8_t slots[SCI2_SLOT_BYTES(BURST)];
static struct {
    struct sci2_sh4 port;
    struct sci2_card card;
    struct sci2_reader reader;
    struct sci2_writer writer;
    struct totals reads, writes;
    struct sci2_recovery recovery;
    uint32_t bursts, pio, tails, retries, syncs;
#if KUI_SCI2_STORAGE_GUI
    struct kui_storage_errors errors;
    uint64_t audio_wait_us;
    /* Independent sessions own their pin. The capture gate is separate. */
    struct kui_vmu_sd_identity discovered;
#endif
#if KUI_SCI2_NATIVE_GUI
    bool guard_vmu_writes;
#endif
#if KUI_SCI2_SPECIAL_GUI
    bool verify_reads, verify_attempted, verify_recovered;
#endif
    bool active, failed, writable, stream;
} session;
static bool quarantined;

void kui_sci2_schedule(void (*step)(void *, uint32_t), void *arg) {
    session.card.on_dma = step;
    session.card.arg = arg;
}

bool kui_sci2_active(void) { return session.active; }
bool kui_sci2_writable(void) { return session.writable; }
bool kui_sci2_quarantined(void) { return quarantined; }

/* Use the same bounded CMD10, CRC and CID checks as the original path.
 * The older byte callbacks lack an error return, so latch any bus fault
 * and stop clocking immediately. */
static void cid_select(void *ctx, bool select) {
    struct sci2_io *io = ctx;
    if (!session.failed && !io->select(io->ctx, select)) session.failed = true;
}
static uint8_t cid_byte(void *ctx, uint8_t tx, bool slow) {
    struct sci2_io *io = ctx;
    uint8_t rx = 0;
    if (!session.failed && (slow || !io->exchange(io->ctx, tx, &rx))) session.failed = true;
    return rx;
}
static uint32_t ticks(void *ctx) {
    (void)ctx;
    return (uint32_t)(timer_us_gettime64() * 25u / 2u);
}
static bool read_identity(struct kui_vmu_sd_identity *out,
                          const struct kui_vmu_sd_identity *expected) {
    struct kui_loader_sd sd = {
        .bus = {.ctx = &session.card.io, .select = cid_select, .transfer = cid_byte, .ticks = ticks},
        .blocks = session.card.blocks, .high_capacity = session.card.block_addressed,
        .ready = session.card.ready
    };
    if (!sd.ready || !sd.blocks || sd.blocks > UINT32_MAX) return false;
    if (expected && (sd.blocks != expected->sectors || sd.high_capacity != expected->high_capacity))
        return false;
    return kui_vmu_sd_identity_read(&sd, out) == KUI_VMU_BACKING_OK && !session.failed &&
           (!expected || !memcmp(out->cid, expected->cid, sizeof(out->cid)));
}

static bool usable(void) {
    return session.active && !session.failed && !quarantined;
}

/* Quarantine can prevent saving a log. Copy the controller's fault before
 * close attempts to park the port and can replace the register diagnosis. */
static void note_bus_fault(const char *operation, enum sci2_result result) {
    static const char *const names[] = {
        "failed", "busy", "I/O", "timeout", "short transfer", "CRC",
        "token", "argument", "range", "card", "protocol", "bus halted"
    };
    const char *cause = session.port.fault;
    if (!cause) cause = (unsigned)result < sizeof(names)/sizeof(names[0]) ? names[result] : "unknown";
    char message[51];
    if (!strcmp(operation, "read") && !strcmp(cause, "DMA short"))
        snprintf(message, sizeof(message), "%s DMA short after %" PRIu64 " blocks",
                 session.stream ? "Stream" : "Bounded", session.reads.blocks);
    else if (!strcmp(operation, "write") && session.port.arm_issue.site) {
        const struct sci2_arm_issue *issue = &session.port.arm_issue;
        snprintf(message, sizeof(message), "TX %s=%08" PRIx32 " w=%" PRIu32,
                 issue->site, issue->value, session.writes.calls);
    } else if (!strcmp(operation, "write"))
        snprintf(message, sizeof(message), "SCI2 write %s w=%" PRIu32, cause, session.writes.calls);
    else
        snprintf(message, sizeof(message), "SCI2 %s / %s", operation, cause);
    kui_sci2_note_failure(message);
}

#if KUI_SCI2_STORAGE_GUI
void kui_sci2_storage_errors(struct kui_storage_errors *out) {
    *out=session.errors;
}
#endif

static int fail(const char *operation, enum sci2_result result, uint32_t lba, size_t count) {
#if KUI_SCI2_STORAGE_GUI
    /* Like the card itself, stop at the first failed request. A later
     * cleanup attempt cannot replace this evidence with a secondary error. */
    if(!session.failed) {
        struct kui_storage_errors *e=&session.errors;
        e->total=1;
        e->last_transport=KUI_STORAGE_SCI;
        e->last_lba=lba;
        e->last_count=(uint32_t)count;
        if(!strcmp(operation,"read")) { e->read_errors=1; e->last_operation=KUI_STORAGE_ERROR_READ; }
        else if(!strcmp(operation,"write")) { e->write_errors=1; e->last_operation=KUI_STORAGE_ERROR_WRITE; }
        else if(!strcmp(operation,"sync")) { e->sync_errors=1; e->last_operation=KUI_STORAGE_ERROR_SYNC; }
        else { e->init_errors=1; e->last_operation=KUI_STORAGE_ERROR_INIT; }
#if KUI_SCI2_SPECIAL_GUI
        if(e->read_errors || e->write_errors)
            kui_sci2_note_request(e->write_errors!=0,lba,(uint32_t)count);
#endif
        if(result==SCI2_TIMEOUT) { e->timeout_errors=1; e->last_result=KUI_STORAGE_ERROR_TIMEOUT; }
        else if(result==SCI2_CRC) { e->crc_errors=1; e->last_result=KUI_STORAGE_ERROR_CRC; }
        else if(result==SCI2_TOKEN) { e->rejected_errors=1; e->last_result=KUI_STORAGE_ERROR_REJECTED; }
        else { e->io_errors=1; e->last_result=KUI_STORAGE_ERROR_IO; }
#if KUI_SCI2_NATIVE_GUI
        if(!kui_sci2_expected_card()) kui_sci_native_error(e);
#endif
    }
#endif
    note_bus_fault(operation, result);
    session.failed = true;
    if (result == SCI2_POISONED || session.port.poisoned || session.card.poisoned)
        quarantined = true;
    kui_log("SCI2 %s failed rc=%u LBA=%" PRIu32 " blocks=%lu", operation,
            (unsigned)result, lba, (unsigned long)count);
    if (result == SCI2_CRC) kui_log("SCI2 CRC error");
    return -1;
}

static uint64_t capacity(void *ctx) {
    (void)ctx;
    return usable() ? session.card.blocks : 0;
}

/* Keep rendering delays separate from the time spent in the driver. */
static uint64_t enter_transfer(struct totals *t) {
    uint64_t waiting = timer_us_gettime64();
    kui_sci2_transfer_begin();
    uint64_t start = timer_us_gettime64();
    t->wait_us += start - waiting;
    return start;
}

static void record(struct totals *t, size_t count, uint32_t us) {
    ++t->calls;
    t->blocks += count;
    t->us += us;
    if (us > t->worst_us) t->worst_us = us;
}

/* A normal prefetch owns its own buffer and may overlap SD access.
 * After an unconfirmed abort the engine can still try a checkpoint.
 * Reject that and all later I/O until power off. */
static bool drive_usable(void) {
#if KUI_SCI2_BOOT
    if(!kui_boot_storage_halted()) return true;
#else
    if (!kui_disc_reset_required()) return true;
#endif
    kui_sci2_note_failure(kui_disc_read_pending(NULL) ? "GD read still pending" : "GD reset required");
    session.failed = true;
    quarantined = true;
    return false;
}

#if KUI_SCI2_SPECIAL_GUI
bool kui_sci2_native_verify_reads(bool enable) {
    if(enable && (!usable() || !session.discovered.sectors || !session.stream ||
       session.writable || session.reader.burst_blocks!=BURST || kui_sci2_storage_faulted()))
        return false;
    session.verify_reads=enable;
    return true;
}

bool kui_sci2_native_verify_recovered(void) {return session.verify_recovered;}

static bool verify_idle(void) {
    const struct sci2_sh4 *p=&session.port;
    return usable() && !session.writable && session.card.ready && !session.card.active &&
        !session.card.poisoned && !p->active && !p->selected && !p->poisoned && !p->fault &&
        !p->transmitting && !p->poll_due &&
        !kui_sci2_storage_faulted() && !kui_disc_reset_required() &&
        !kui_disc_read_pending(NULL) && !kui_cd_audio_owns_drive();
}

/* A multi-block timeout is recoverable only if CMD12 and deselection
 * succeeded. A single-block timeout clears card.ready. The transfer and
 * RX permits are already held, so never recursively enter a session or
 * call the locking identity wrapper. The original destination is invalid
 * until a fresh bounded read has replaced every byte and passed CRC16. */
static enum sci2_result retry_verify(uint32_t lba,size_t count,uint8_t *dst) {
    if(count<2 || count>256 || session.verify_attempted || !verify_idle() || kui_cancelled())
        return SCI2_TIMEOUT;
    session.verify_attempted=true;
    struct kui_vmu_sd_identity id;
    if(!read_identity(&id,&session.discovered) || !verify_idle()) return SCI2_CARD;
    if(kui_cancelled()) return SCI2_TIMEOUT;

    /* The streaming attempt may already have hashed part of the preceding
     * buffer. Leave its cursor intact. check_files finishes the exact suffix. */
    void (*step)(void *,uint32_t)=session.card.on_dma;
    void *arg=session.card.arg;
    kui_sci2_schedule(NULL,NULL);
    enum sci2_result rc=sci2_read(&session.reader,&session.card,lba,(uint32_t)count,dst);
    kui_sci2_schedule(step,arg);
    if(rc!=SCI2_OK) return rc;
    if(!verify_idle() || !read_identity(&id,&session.discovered) || !verify_idle()) return SCI2_CARD;
    session.verify_recovered=true;
    return SCI2_OK;
}
#endif

static int read_blocks(void *ctx, uint32_t lba, size_t count, uint8_t *dst) {
    (void)ctx;
    if (!usable() || !drive_usable()) return -1;
    if (count > UINT32_MAX / 512u) return fail("read", SCI2_RANGE, lba, count);
    uint64_t start = enter_transfer(&session.reads);
#if KUI_SCI2_STORAGE_GUI && !KUI_SCI2_BOOT
    /* Preserve the 15-sector clocking and overlapped CRC work. Short
     * guarded reads have their own bounded G2 protection. */
    bool wide=session.reader.burst_blocks==BURST;
    if(wide && !kui_music_rx_begin()) {
        kui_sci2_transfer_end();
        return fail("read",SCI2_IO,lba,count);
    }
    if(wide) {
        uint64_t ready=timer_us_gettime64();
        session.audio_wait_us+=ready-start;
        start=ready;
    }
#endif
    enum sci2_result rc = session.stream ?
        sci2_read_stream(&session.reader, &session.card, lba, (uint32_t)count, dst) :
        sci2_read(&session.reader, &session.card, lba, (uint32_t)count, dst);
#if KUI_SCI2_SPECIAL_GUI
    bool timeout=rc==SCI2_TIMEOUT && session.verify_reads;
    bool retried=session.verify_attempted;
    if(timeout) rc=retry_verify(lba,count,dst);
#endif
    uint32_t us = (uint32_t)(timer_us_gettime64() - start);
#if KUI_SCI2_STORAGE_GUI && !KUI_SCI2_BOOT
    if(wide) kui_music_rx_end();
#endif
    kui_sci2_transfer_end();
#if KUI_SCI2_SPECIAL_GUI
    if(timeout) {
        if(rc==SCI2_OK) {
            kui_log("SCI2 Verify: read timeout recovered LBA=%" PRIu32 " blocks=%lu",lba,(unsigned long)count);
        } else if(!session.port.fault) {
            /* Quarantine can prevent writing a log. Fit the failing range
             * and recovery outcome in the 38-character on-screen reason. */
            char message[51];
            const char *why=rc==SCI2_CARD?"ID/idle":rc==SCI2_CRC?"retry CRC":
                rc!=SCI2_TIMEOUT?"retry failed":retried?"timeout 2":
                session.verify_attempted?"retry timeout":"timeout";
            snprintf(message,sizeof(message),"SCI2 %s L%" PRIu32 " n%lu",why,lba,(unsigned long)count);
            kui_sci2_note_request(false,lba,(uint32_t)count);
            kui_sci2_note_failure(message);
        }
    }
#endif
    if (rc != SCI2_OK) return fail("read", rc, lba, count);
    record(&session.reads, count, us);
    session.bursts += session.reader.bursts;
    session.pio += session.reader.pio_blocks;
    session.tails += session.reader.tail_blocks;
    session.retries += session.reader.dma_retries;
    return 0;
}

#if !KUI_BOOT_READONLY
static int write_blocks(void *ctx, uint32_t lba, size_t count, const uint8_t *src) {
    (void)ctx;
    if (!usable() || !session.writable || !drive_usable()) return -1;
    if (count > UINT32_MAX / 512u) return fail("write", SCI2_RANGE, lba, count);
#if KUI_SCI2_NATIVE_GUI
    /* A settings or backup file may have spent time being prepared after
     * qualification. Check the live card again at the first actual write. */
    if(session.discovered.sectors && (session.guard_vmu_writes || !session.writes.calls)) {
        struct kui_vmu_sd_identity id;
        if(!kui_sci2_card_identity(&id)) return -1;
    }
#endif
    uint64_t start = enter_transfer(&session.writes);
    enum sci2_result rc = sci2_write(&session.writer, &session.card, lba, (uint32_t)count, src);
    uint32_t us = (uint32_t)(timer_us_gettime64() - start);
    kui_sci2_transfer_end();
    if (rc != SCI2_OK) {
#if KUI_SCI2_FTP
        /* A poisoned port cannot publish a log. Preserve the duration of
         * the entire failed request on the results screen. */
        if (session.writer.preview_wait && session.port.fault &&
            !strcmp(session.port.fault, "TX poll timeout")) {
            char message[51];
            snprintf(message, sizeof(message), "TX poll timeout w=%" PRIu32 " %" PRIu32 "ms",
                     session.writes.calls, us / 1000u);
#if KUI_SCI2_SPECIAL_GUI
            kui_sci2_note_request(true,lba,(uint32_t)count);
#endif
            kui_sci2_note_failure(message);
        }
#endif
        return fail("write", rc, lba, count);
    }
    record(&session.writes, count, us);
    return 0;
}

static int sync_card(void *ctx) {
    (void)ctx;
    if (!usable() || !session.writable || !drive_usable()) return -1;
    kui_sci2_transfer_begin();
    enum sci2_result rc = sci2_sync(&session.card);
    kui_sci2_transfer_end();
    if (rc != SCI2_OK) return fail("sync", rc, 0, 0);
    ++session.syncs;
    return 0;
}

#endif

static void report(const char *operation, const struct totals *t) {
    if (!t->calls) return;
    kui_log("SCI2 %s calls=%" PRIu32 " blocks=%" PRIu64 " us=%" PRIu64,
            operation, t->calls, t->blocks, t->us);
    kui_log("SCI2 %s KiB/s=%" PRIu64 " max_us=%" PRIu32, operation,
            t->us ? t->blocks * 500000u / t->us : 0, t->worst_us);
}

bool kui_sci2_close(void) {
    if (!session.active) return false;
    kui_media_set(NULL);
#if KUI_SCI2_NATIVE_GUI
    /* No more card commands after a mismatch or failed unmount, even if
     * promotion provisionally attached TX before the final extent check. */
    if(session.discovered.sectors && (kui_sci2_storage_faulted() || kui_disc_read_pending(NULL)))
        session.failed=true;
#endif
#if !KUI_BOOT_READONLY
    if (usable() && session.writable) {
        if(sync_card(NULL)) session.failed=true;
#if KUI_SCI2_NATIVE_GUI
        /* Confirmation follows the final sync. Never report a saved backup
         * if the card vanished or changed while finishing the write. */
        if(usable() && session.discovered.sectors) {
            struct kui_vmu_sd_identity id;
            if(!kui_sci2_card_identity(&id)) session.failed=true;
        }
#endif
    }
#endif
    if (!sci2_sh4_close(&session.port) || session.port.poisoned || session.card.poisoned)
        quarantined = true;
    session.active = false;
    report("read", &session.reads);
#if KUI_SCI2_STORAGE_GUI
    if(session.audio_wait_us)
        kui_log("SCI2 RX audio wait us=%" PRIu64,session.audio_wait_us);
#endif
#if KUI_SCI2_FTP
    if (session.card.io.start == ftp_rx_bounded)
        kui_log("SCI2 guarded RX: shared FIFO PIO slots=%" PRIu32, ftp_rx.polled);
#endif
    report("write", &session.writes);
    if (session.writes.calls)
        kui_log("SCI2 render wait us read=%" PRIu64 " write=%" PRIu64 " busy bytes=%" PRIu32,
                session.reads.wait_us, session.writes.wait_us, session.writer.busy_bytes);
    if (session.writer.late_blocks)
        kui_log("SCI2 card pauses past the normal limit=%" PRIu32, session.writer.late_blocks);
    kui_log("SCI2 bursts=%" PRIu32 " PIO=%" PRIu32 " tails=%" PRIu32 " DMA_retry=%" PRIu32,
            session.bursts, session.pio, session.tails, session.retries);
    kui_log("SCI2 arms=%" PRIu32 " restarts=%" PRIu32 " syncs=%" PRIu32,
            session.card.stream_arms, session.card.stream_restarts, session.syncs);
    const struct sci2_recovery *a = session.card.recovery;
    if (a && session.card.stream_arms) {
        kui_log("SCI2 stream blocks=%" PRIu64 " bounded=%" PRIu64,
                a->stream_blocks, a->read_blocks - a->stream_blocks);
        if (session.card.stream_restarts)
            kui_log("SCI2 first gap after=%" PRIu64 " blocks probes=%" PRIu32 " recovered=%" PRIu32,
                    a->first_gap_after, a->attempts, a->recoveries);
    }
    if (quarantined) {
        note_bus_fault("close", SCI2_POISONED);
        kui_log("SCI2 quarantined: %s. Reset required.", sci2_sh4_fault(&session.port));
    }
    return !quarantined && !session.failed;
}

#if !KUI_BOOT_READONLY
static void install_writer(struct kui_media_ops media) {
    /* Prepare the next frame during TX, release DMA before polling. */
    session.writable = true;
    session.writer.tables = &session.reader;
    session.writer.frame = sci2_sh4_tx_frame;
    session.writer.prepare = sci2_sh4_tx_prepare;
    session.writer.finish = sci2_sh4_tx_finish;
    session.writer.pipeline = true;
    session.writer.poll = sci2_sh4_tx_poll;
    media.write = write_blocks;
    media.sync = sync_card;
    kui_media_set(&media);
}

#endif

#if KUI_SCI2_BOOT
static bool open_boot_device(bool writable, bool stream, unsigned burst,
                             const struct kui_vmu_sd_identity *id,struct kui_media_ops *raw) {
#else
static bool open_device(bool writable, bool stream, unsigned burst,
                        const struct kui_vmu_sd_identity *id) {
#endif
#if KUI_BOOT_READONLY
    if(writable) return false;
#endif
    if (session.active || quarantined || (writable && !id)) return false;
    memset(&session, 0, sizeof(session));
    if (!sci2_prepare(&session.reader, slots, sizeof(slots), burst)) {
        kui_sci2_note_failure("SCI2 DMA buffers");
        return false;
    }
    struct sci2_io io;
    if (!sci2_sh4_open(&session.port, &io)) {
        quarantined = session.port.poisoned;
        note_bus_fault("open", SCI2_IO);
        kui_log("SCI2 open failed: %s", sci2_sh4_fault(&session.port));
        return false;
    }
    session.active = true;
    session.stream = stream;
    enum sci2_result rc = sci2_card_init(&session.card, &io);
    if (rc != SCI2_OK) {
        fail("init", rc, 0, 0);
        goto reject;
    }
#if KUI_SCI2_NATIVE_GUI
    if(!id) kui_sci_native_detected();
#endif
    struct kui_vmu_sd_identity actual;
    if (!read_identity(&actual, id)) {
        kui_sci2_note_failure("SCI2 card ID check");
        kui_log("SCI2 card identity check failed");
        goto reject;
    }
#if KUI_SCI2_FTP
    /* Install before a protected view reads its partition table, too. */
    if(burst==FTP_RX_BLOCKS) ftp_rx_install(&session.card.io);
#endif
    struct kui_media_ops media = {.blocks = capacity, .read = read_blocks};
    if (stream) session.card.recovery = &session.recovery;
#if KUI_SCI2_BOOT
    /* boot_image owns raw MBR/GPT and ext4 discovery. No FatFs view,
     * sync or write callback may leak into this path, even in RW builds. */
    if(raw) {
        session.discovered=actual;
        *raw=media;
        return true;
    }
#endif
#if !KUI_BOOT_READONLY
    if (writable) {
        install_writer(media);
    } else
#endif
    {
        /* The protected FatFs view takes an explicit partition. Apply the
         * same volume discovery as a normal writable disk_initialize. */
        uint8_t sector[512];
        struct kui_volume volume;
        if (read_blocks(NULL, 0, 1, sector) ||
            !kui_select_volume(sector, actual.sectors, &volume) ||
            !kui_media_boot_view(&media, &volume)) {
            kui_sci2_note_failure("SCI2 volume check");
            kui_log("SCI2 read-only volume refused");
            goto reject;
        }
    }
#if KUI_SCI2_STORAGE_GUI
    if (!id) {
        session.discovered = actual;
        kui_log("SCI2 independent CID, guarded read-only volume");
        return true;
    }
#endif
    kui_log("SCI2 CID matched, %s reads, %s", stream ? "stream" : "bounded",
            writable ? "isolated TX" : "read-only");
    return true;
reject:
    session.failed = true;
    (void)kui_sci2_close();
    return false;
}

#if KUI_SCI2_BOOT
bool kui_sci2_boot_raw(struct kui_media_ops *raw) {
    return raw && !kui_sci2_storage_blocked() && !kui_boot_storage_halted() &&
        open_boot_device(false,true,BURST,NULL,raw);
}
static bool open_device(bool writable, bool stream, unsigned burst,
                        const struct kui_vmu_sd_identity *id) {
    return open_boot_device(writable,stream,burst,id,NULL);
}
#if KUI_BOOT5
/* Boot disc 5, sessions that only read. True when the port is back at
 * rest: the card may be in any state and is started again from nothing.
 * False when the port itself is lost, which nothing here puts right. */
bool kui_sci2_boot_retire(void) {
    if(session.writable || session.writes.calls) return false;
    if(session.active) (void)kui_sci2_close();
    if(session.active || session.port.poisoned) return false;
    quarantined=false;
    return true;
}
#endif
#endif

static bool open_session(bool writable, bool stream, uint64_t expected_blocks, unsigned burst) {
    const struct kui_vmu_sd_identity *id = kui_sci2_expected_card();
    if (!id || !expected_blocks || expected_blocks > UINT32_MAX || expected_blocks != id->sectors)
        return false;
    return open_device(writable, stream, burst, id);
}

bool kui_sci2_open(bool writable, bool stream, uint64_t expected_blocks) {
    return open_session(writable, stream, expected_blocks, BURST);
}

#if KUI_SCI2_RIPPER
bool kui_sci2_capture_wait(void) {
    /* A rip writes for many minutes and must outlast one long card pause.
     * The next open clears this again. The network scope has its own switch. */
    if (!usable() || !session.writable) return false;
#if KUI_SCI2_FTP
    if (session.card.io.start == ftp_rx_bounded) return false;
#endif
    session.writer.preview_wait = true;
    return true;
}
#endif

#if KUI_SCI2_FTP
bool kui_sci2_preview_wait(bool enable) {
    /* Only the media worker opts in, after a verified volume handoff.
     * Closing the scope is bookkeeping only, even on a poisoned card. */
    if (!session.active || !session.writable || session.card.io.start != ftp_rx_bounded)
        return false;
    bool extended = session.writer.preview_wait && session.writer.late_ready;
    session.writer.preview_wait = enable && usable();
    session.writer.late_ready = false;
    return !enable && extended;
}

bool kui_sci2_ftp_session(uint64_t expected_blocks) {
    /* Writable open uses programmed I/O for initialization and CID. Install
     * the guard before the first volume read, including the comparison. */
    return open_session(true, true, expected_blocks, FTP_RX_BLOCKS);
}
#endif

#if KUI_SCI2_STORAGE_GUI
bool kui_sci2_discover(struct kui_vmu_sd_identity *out) {
    if (!out || kui_sci2_storage_blocked() || kui_disc_reset_required() || kui_disc_read_pending(NULL))
        return false;
    /* Read CSD, OCR and CMD10 from this device. Bounded reads use the
     * two-sector G2 guard from LBA 0 and the protected view has no TX ops. */
    if (!open_device(false, false, FTP_RX_BLOCKS, NULL)) return false;
    *out = session.discovered;
    return true;
}

#if KUI_SCI2_NATIVE_GUI
/* Both passes start with a protected disk, fresh controller state and CID.
 * The second pass uses the same stream implementation as the real job. */
bool kui_sci2_native_stream(const struct kui_vmu_sd_identity *id,bool media) {
    if(!id || !id->sectors || kui_sci2_storage_blocked() || kui_sci2_expected_card() ||
       kui_disc_reset_required() || kui_disc_read_pending(NULL)) return false;
    if(!open_device(false,true,media?FTP_RX_BLOCKS:BURST,id)) return false;
    session.discovered=*id;
    return true;
}

#if KUI_SCI2_SPECIAL_GUI
bool kui_sci2_native_first_write_pending(void) {
    return session.discovered.sectors && session.writable && !session.writes.calls;
}

/* The normal close result includes the already failed I/O. In this one
 * case distinguish its failure from an unsafe controller release. Never
 * send a sync, CID or any other card request through the failed session. */
bool kui_sci2_retire_read(void) {
    bool retry=session.active && session.failed && session.writable && session.stream &&
        session.reader.burst_blocks==FTP_RX_BLOCKS && session.discovered.sectors &&
        session.errors.total==1 && session.errors.read_errors==1 && session.errors.timeout_errors==1 &&
        !session.port.poisoned && !session.card.poisoned && !kui_sci2_storage_faulted() &&
        !kui_disc_read_pending(NULL) && !kui_disc_reset_required();
    (void)kui_sci2_close();
    return retry && !session.active && !kui_sci2_storage_faulted();
}
#endif

void kui_sci2_guard_vmu_writes(void) {
    if(session.active && session.writable && session.discovered.sectors)
        session.guard_vmu_writes=true;
}

#if !KUI_BOOT_READONLY
bool kui_sci2_native_enable_write(void) {
    if(!usable() || !session.stream || session.writable || !session.discovered.sectors ||
       kui_sci2_storage_faulted() || kui_disc_reset_required() || kui_disc_read_pending(NULL))
        return false;
    install_writer((struct kui_media_ops){.blocks=capacity,.read=read_blocks});
    return true;
}
#endif

#endif

bool kui_sci2_media_session(bool writable,uint64_t expected_blocks) {
    return open_session(writable,true,expected_blocks,FTP_RX_BLOCKS);
}

/* VMU and recovery callers require a *live* CMD10 at their existing
 * checkpoints. A cached copy of the initial CID cannot detect removal. */
bool kui_sci2_card_identity(struct kui_vmu_sd_identity *out) {
    if(!out || !usable() || !drive_usable() || kui_disc_read_pending(NULL)) return false;
    const struct kui_vmu_sd_identity *pinned=session.discovered.sectors?
        &session.discovered:kui_sci2_expected_card();
    if(!pinned) return false;
    struct kui_vmu_sd_identity actual;
    kui_sci2_transfer_begin();
    bool matched=read_identity(&actual,pinned);
    kui_sci2_transfer_end();
    if(!matched) {
        (void)fail("card identity",SCI2_CARD,0,0);
        return false;
    }
    *out=actual;
    return true;
}
#endif
