/* SPDX-License-Identifier: GPL-3.0-only */
/* Real K-UI diskio, volume selection and CMD10 parser. The SCI2 API is
 * simulated at the hardware and transfer boundaries. */
#include "sci2_gate.h"
#include "sci2_session.h"
#include "reader.h"
#include "sh4.h"
#include "writer.h"
#include "kui/vmu_backing.h"
#include "kui/media.h"
#include "ff.h"
#include "diskio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { BLOCKS = 8192, START = 32 };
enum fault {
    NONE, BUSY, BAD_INIT, SIZE, TYPE, BAD_CRC, BAD_VOLUME, READ, WRITE, SYNC,
    POISON_READ, POISON_WRITE, POISON_ARM, POISON_OPEN, UNSAFE_CLOSE
};
static struct {
    enum fault fault;
    struct sci2_sh4 *owner;
    unsigned attempts, opens, closes, index, bounded, stream, writes, syncs, prepares;
    bool missing, pending, reset;
} fake;
static struct kui_vmu_sd_identity id = {
    .cid = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    .sectors = BLOCKS, .high_capacity = true
};
const struct kui_vmu_sd_identity *kui_sci2_expected_card(void) {
    return fake.missing ? NULL : &id;
}
bool kui_disc_reset_required(void) { return fake.reset; }
bool kui_disc_read_pending(void *ctx) { assert(!ctx); return fake.pending; }
static bool transferring;
static char failure[51];
void kui_sci2_note_failure(const char *reason) {
    if (!*failure) snprintf(failure,sizeof(failure),"%s",reason);
}
void kui_sci2_transfer_begin(void) {assert(!transferring);transferring=true;}
void kui_sci2_transfer_end(void) {assert(transferring);transferring=false;}
void kui_log(const char *fmt, ...) { assert(!transferring); (void)fmt; }
uint64_t timer_us_gettime64(void) { static uint64_t now; return now += 20; }
static bool select_card(void *p, bool on) {
    assert(fake.owner == p && fake.owner->selected != on);
    fake.owner->selected = on;
    if (on) fake.index = 0;
    return true;
}
static bool exchange(void *p, uint8_t tx, uint8_t *rx) {
    assert(p == fake.owner);
    if (!fake.owner->selected) { *rx = 0xff; return true; }
    unsigned i = fake.index++;
    /* One ready byte, CMD10, R1, token, the 16 CID bytes, CRC16. */
    static const uint8_t cmd[] = {0xff,0x4a,0,0,0,0,0x1b};
    if (i < sizeof(cmd)) { assert(cmd[i] == tx); *rx = 0xff; }
    else if (i == 7) *rx = 0;
    else if (i == 8) *rx = 0xfe;
    else if (i < 25) *rx = (uint8_t)(i - 9);
    else if (i == 25) *rx = 0x51;
    else { assert(i == 26); *rx = fake.fault == BAD_CRC ? 0 : 0x3d; }
    return true;
}
bool sci2_sh4_open(struct sci2_sh4 *p, struct sci2_io *io) {
    ++fake.attempts;
    assert(!fake.owner);
    if (fake.fault == BUSY) return false;
    if (fake.fault == POISON_OPEN) { p->poisoned = true; return false; }
    fake.owner = p;
    ++fake.opens;
    *io = (struct sci2_io){.ctx=p, .select=select_card, .exchange=exchange};
    return true;
}
bool sci2_sh4_close(struct sci2_sh4 *p) {
    assert(fake.owner == p && !p->selected);
    fake.owner = NULL;
    ++fake.closes;
    return fake.fault != UNSAFE_CLOSE;
}
const char *sci2_sh4_fault(const struct sci2_sh4 *p) { (void)p; return "simulated"; }
enum sci2_result sci2_card_init(struct sci2_card *c, const struct sci2_io *io) {
    if (fake.fault == BAD_INIT) return SCI2_TIMEOUT;
    c->io = *io;
    c->ready = true;
    c->blocks = BLOCKS + (fake.fault == SIZE);
    c->block_addressed = fake.fault != TYPE;
    return SCI2_OK;
}
bool sci2_prepare(struct sci2_reader *r, uint8_t *slots, size_t bytes, uint32_t blocks) {
    assert(blocks == 15 && bytes == 15616 && !((uintptr_t)slots & 31u));
    ++fake.prepares;
    r->slots = slots;
    return true;
}
static enum sci2_result read_blocks(struct sci2_reader *r, struct sci2_card *c,
                                   uint32_t lba, uint32_t n, void *out) {
    assert(transferring && c->ready && r->slots && fake.owner && n);
    if (fake.fault == READ) return SCI2_CRC;
    if (fake.fault == POISON_READ) {fake.owner->fault="DMA short";return SCI2_POISONED;}
    memset(out, 0, 512u * n);
    if (!lba && fake.fault != BAD_VOLUME) {
        uint8_t *sector = out;
        sector[510]=0x55; sector[511]=0xaa; sector[446+4]=0x07;
        sector[446+8]=START; sector[446+13]=0x10;
    } else if (lba) assert(lba == START + 1);
    return SCI2_OK;
}
enum sci2_result sci2_read(struct sci2_reader *r, struct sci2_card *c,
                           uint32_t lba, uint32_t n, void *out) {
    ++fake.bounded;
    return read_blocks(r, c, lba, n, out);
}
enum sci2_result sci2_read_stream(struct sci2_reader *r, struct sci2_card *c,
                                  uint32_t lba, uint32_t n, void *out) {
    ++fake.stream;
    return read_blocks(r, c, lba, n, out);
}
bool sci2_sh4_tx_frame(void *p, const uint8_t *wire) { (void)p; (void)wire; return true; }
bool sci2_sh4_tx_prepare(void *p, const uint8_t *wire) { (void)p; (void)wire; return true; }
enum sci2_result sci2_sh4_tx_finish(void *p) { (void)p; return SCI2_OK; }
enum sci2_result sci2_sh4_tx_poll(void *p, uint32_t n, uint32_t *busy) {
    (void)p; (void)n; (void)busy; return SCI2_OK;
}
enum sci2_result sci2_write(struct sci2_writer *w, struct sci2_card *c,
                            uint32_t lba, uint32_t n, const void *src) {
    assert(transferring && c->ready && src && lba == START + 1 && n == 147);
    assert(fake.owner->isolated_tx && !fake.owner->reuse_tx && !fake.owner->stage_tx);
    assert(w->tables && w->tables->slots && !w->preerase && w->pipeline);
    assert(w->frame == sci2_sh4_tx_frame && w->prepare == sci2_sh4_tx_prepare);
    assert(w->finish == sci2_sh4_tx_finish && w->poll == sci2_sh4_tx_poll);
    ++fake.writes;
    if (fake.fault == POISON_ARM) {
        fake.owner->arm_issue = (struct sci2_arm_issue){.path='H',.site="CH1.set",.value=0x1811};
        fake.owner->fault = "TX DMA arm";
        fake.owner->poisoned = true;
        return SCI2_POISONED;
    }
    if (fake.fault == POISON_WRITE) {
        fake.owner->fault = "DMAOR changed";
        fake.owner->poisoned = true;
        return SCI2_POISONED;
    }
    return fake.fault == WRITE ? SCI2_CARD : SCI2_OK;
}
enum sci2_result sci2_sync(struct sci2_card *c) {
    assert(transferring && c->ready && fake.owner);
    ++fake.syncs;
    return fake.fault == SYNC ? SCI2_CARD : SCI2_OK;
}

static uint8_t bytes[147*512];

static void admission(void) {
    assert(!kui_sci2_open(true, true, 0));
    assert(!kui_sci2_open(true, true, BLOCKS-1));
    fake.missing = true;
    assert(!kui_sci2_open(true, true, BLOCKS));
    fake.missing = false;
    assert(!fake.attempts);
    id.cid[15] ^= 1;
    assert(!kui_sci2_open(true, true, BLOCKS));
    id.cid[15] ^= 1;
    for (fake.fault = BUSY; fake.fault <= BAD_VOLUME; ++fake.fault) {
        assert(!kui_sci2_open(fake.fault != BAD_VOLUME, true, BLOCKS));
        assert(!kui_sci2_active() && !kui_sci2_quarantined());
        assert(disk_initialize(0) & STA_NOINIT);
    }
    assert(fake.opens == fake.closes && !fake.writes && !fake.syncs);
    fake.fault = NONE;
}
static void successful(void) {
    unsigned bounded = fake.bounded, stream = fake.stream;
    assert(kui_sci2_open(false, false, BLOCKS));
    assert(!kui_sci2_open(true, true, BLOCKS) && kui_sci2_active());
    assert(disk_initialize(0) == STA_PROTECT && kui_media_volume()->start == START);
    assert(disk_write(0, bytes, 1, 147) == RES_WRPRT);
    assert(disk_read(0, bytes, 1, 16) == RES_OK);
    assert(disk_ioctl(0, CTRL_SYNC, NULL) == RES_OK);
    assert(kui_sci2_close() && !kui_sci2_active() && !kui_sci2_quarantined());
    assert(fake.bounded == bounded + 2 && fake.stream == stream && !fake.writes && !fake.syncs);
    assert(kui_sci2_open(true, true, BLOCKS) && !disk_initialize(0));
    assert(disk_read(0, bytes, 1, 16) == RES_OK);
    fake.pending = true; /* Normal optical prefetch is allowed. */
    assert(disk_write(0, bytes, 1, 147) == RES_OK);
    fake.pending = false;
    assert(disk_ioctl(0, CTRL_SYNC, NULL) == RES_OK && fake.syncs == 1);
    assert(kui_sci2_close() && fake.syncs == 2 && fake.writes == 1);
    assert(fake.stream == stream + 2 && fake.bounded == bounded + 2);
    assert(disk_initialize(0) & STA_NOINIT);
}
static void errors(void) {
    for (enum fault f=READ; f<=SYNC; ++f) {
        assert(kui_sci2_open(true, true, BLOCKS) && !disk_initialize(0));
        fake.fault=f;
        if (f==READ) assert(disk_read(0,bytes,1,16)==RES_ERROR);
        if (f==WRITE) assert(disk_write(0,bytes,1,147)==RES_ERROR);
        if (f==SYNC) assert(disk_ioctl(0,CTRL_SYNC,NULL)==RES_ERROR);
        unsigned calls=fake.syncs+fake.stream+fake.writes;
        assert(disk_initialize(0)&STA_NOINIT);
        assert(disk_write(0,bytes,1,147)!=RES_OK);
        assert(!kui_sci2_close() && !kui_sci2_quarantined());
        assert(calls==fake.syncs+fake.stream+fake.writes);
        fake.fault=NONE;
    }
    assert(kui_sci2_open(true,true,BLOCKS) && !disk_initialize(0));
    fake.fault=SYNC;
    assert(!kui_sci2_close() && !kui_sci2_quarantined());
    fake.fault=NONE;
}
int main(int argc, char **argv) {
    admission();
    successful();
    errors();
    *failure=0;
    bool bounded=argc>1 && !strcmp(argv[1],"bounded");
    if (argc>1 && !strcmp(argv[1],"open")) {
        fake.fault=POISON_OPEN;
        assert(!kui_sci2_open(true,true,BLOCKS));
    } else {
        assert(kui_sci2_open(!bounded,!bounded,BLOCKS));
        assert(disk_initialize(0)==(bounded?STA_PROTECT:0));
        if (bounded || (argc>1 && !strcmp(argv[1],"read"))) {
            /* VA1 stopped on a 128-sector request after 528 good sectors. */
            assert(disk_read(0,bytes,1,15)==RES_OK);
            for (unsigned i=0;i<4;++i) assert(disk_read(0,bytes,1,128)==RES_OK);
            fake.fault=POISON_READ;
            assert(disk_read(0,bytes,1,128)==RES_ERROR);
        } else if (argc>1 && !strcmp(argv[1],"arm")) {
            for (unsigned i=0;i<1859;++i) assert(disk_write(0,bytes,1,147)==RES_OK);
            fake.fault=POISON_ARM;
            assert(disk_write(0,bytes,1,147)==RES_ERROR);
            assert(disk_write(0,bytes,1,147)!=RES_OK);
        } else if (argc>1 && !strcmp(argv[1],"write")) {
            assert(disk_write(0,bytes,1,147)==RES_OK);
            fake.fault=POISON_WRITE;
            assert(disk_write(0,bytes,1,147)==RES_ERROR);
        } else if (argc>1 && !strncmp(argv[1],"pending-",8)) {
            unsigned calls=fake.stream+fake.writes+fake.syncs;
            fake.reset=true;
            fake.pending=true;
            if (!strcmp(argv[1],"pending-write")) assert(disk_write(0,bytes,1,147)==RES_ERROR);
            else if (!strcmp(argv[1],"pending-read")) assert(disk_read(0,bytes,1,16)==RES_ERROR);
            else assert(disk_ioctl(0,CTRL_SYNC,NULL)==RES_ERROR);
            assert(fake.stream+fake.writes+fake.syncs==calls);
            assert(!strcmp(failure,"GD read still pending"));
        } else fake.fault=UNSAFE_CLOSE;
        assert(!kui_sci2_close());
    }
    assert(!transferring && *failure);
    if (fake.fault==POISON_ARM) assert(!strcmp(failure,"TX H CH1.set=00001811 w=1859"));
    if (fake.fault==POISON_WRITE) assert(!strcmp(failure,"SCI2 write DMAOR changed w=1"));
    if (fake.fault==POISON_READ) assert(!strcmp(failure,bounded?
        "Bounded DMA short after 528 blocks":"Stream DMA short after 528 blocks"));
    unsigned before=fake.prepares;
    assert(!kui_sci2_active() && kui_sci2_quarantined() && fake.opens==fake.closes);
    assert(!kui_sci2_open(true,true,BLOCKS) && fake.prepares==before);
    puts("PASS SCI2 session: CID, bounds, mode, read-only view, isolated writes, failures and quarantine");
}
