/* SPDX-License-Identifier: GPL-3.0-only */
/* Getting over a failed read (src/bootdisc/session.c, docs/boot-disc-plan.md
 * 2.5): the real loader and file system over card images in memory, with a
 * double for the card ports that fails where a case tells it to. */
#define main load_test_main
#include "test_boot5_load.c"
#undef main
#include "../src/dreamcast/boot_storage.h"
#include <kos/thread.h>
#include <kos/timer.h>

enum { PORTS = 3, SCRIPT = 16 };
static uint8_t *port_disk[PORTS];           /* NULL: nothing answers on this port */
static enum kui_boot_fault open_script[SCRIPT];     /* for the opens of the card port, in order; NONE: as the port is */
static unsigned fail_read_in[SCRIPT];       /* per session: which of its reads fails (0: none) */
static bool end_fails[SCRIPT], halt_at_close;
static unsigned opens[PORTS], sessions, card_opens;
static bool open_now, halted, session_failed;
static enum kui_boot_fault last_open;
static uint64_t clock_us, slept_ms;
static unsigned stop_after_sleeps, sleeps, first_piece_reads, files_told;
static struct { const char *path; enum kui_boot_fault fault; } told_file[16];

uint64_t timer_us_gettime64(void) { return clock_us += 7; }
uint64_t timer_ms_gettime64(void) { return clock_us / 1000u; }
void thd_sleep(unsigned ms) { clock_us += (uint64_t)ms * 1000u; slept_ms += ms; sleeps++; }
const char *kui_storage_name(unsigned transport) {
    static const char *const names[] = {"SCIF SD", "SCI2 SD", "IDE/CF", "automatic storage"};
    return names[transport < 3 ? transport : 3];
}
bool kui_boot_storage_halted(void) { return halted; }
void kui_sd_set_params(unsigned transport, bool crc) { (void)transport; (void)crc; }

static int session_read(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    assert(open_now);
    if(session_failed) return -1;       /* a session is not used after its first failed read */
    if(read_blocks(ctx, block, count, data)) { session_failed = true; return -1; }
    return 0;
}
bool kui_boot_read_open(unsigned transport, struct kui_media_ops *raw) {
    assert(!open_now && !halted && transport < PORTS && raw);
    opens[transport]++;
    last_open = KUI_BOOT_FAULT_NO_DEVICE;
    if(transport == KUI_STORAGE_SCI && card_opens < SCRIPT && open_script[card_opens++] != KUI_BOOT_FAULT_NONE) {
        last_open = open_script[card_opens - 1u];
        halted = last_open == KUI_BOOT_FAULT_HALTED;
        return false;
    }
    if(!port_disk[transport]) return false;
    disk = port_disk[transport];
    assert(sessions < SCRIPT);
    reads = 0;
    fail_read_at = fail_read_in[sessions];
    session_failed = false;
    open_now = true;
    *raw = (struct kui_media_ops){NULL, blocks, session_read, NULL, NULL};
    return true;
}
enum kui_boot_fault kui_boot_read_open_fault(void) { return last_open; }
enum kui_boot_fault kui_boot_read_close(void) {
    assert(open_now);
    open_now = false;
    bool failed = session_failed || end_fails[sessions];
    sessions++;
    if(halt_at_close) halted = true;
    return halted ? KUI_BOOT_FAULT_HALTED : failed ? KUI_BOOT_FAULT_READ : KUI_BOOT_FAULT_NONE;
}

static bool stopped(void) { return stop_after_sleeps && sleeps >= stop_after_sleeps; }
static void piece(unsigned transport, const char *path, uint32_t done, uint32_t total) {
    (void)transport; (void)total;
    if(!first_piece_reads && !strcmp(path, RUNTIME) && done == KUI_BOOT5_PIECE) first_piece_reads = reads;
}
static void tell(unsigned transport, const char *path, enum kui_boot_fault fault) {
    (void)transport;
    assert(files_told < 16);
    told_file[files_told].path = path;
    told_file[files_told++].fault = fault;
}
static const struct kui_boot_hooks session_hooks = {test_log, stopped, piece, tell};

#define TAKEOVER "0:/KUI/bootdisc.kui"
static struct kui_boot_loaded got;
static unsigned got_port;
static bool with_takeover;
static enum kui_boot_fault run(unsigned filter, enum kui_boot_mode mode) {
    memset(opens, 0, sizeof(opens));
    sessions = card_opens = sleeps = files_told = 0;
    slept_ms = 0;
    log_text[0] = 0;
    kui_boot_loaded_free(&got);
    struct kui_boot_files files;
    assert(kui_boot_files_for(mode, &files));
    if(with_takeover) assert(kui_boot_files_takeover(&files, TAKEOVER));
    enum kui_boot_fault fault = kui_boot_load(filter, &files, &session_hooks, &got, &got_port);
    assert(!open_now && !writes_seen);
    assert((fault == KUI_BOOT_FAULT_NONE) == (got.allocation != NULL));
    return fault;
}
static void script_clear(void) {
    memset(open_script, 0, sizeof(open_script));
    memset(fail_read_in, 0, sizeof(fail_read_in));
    memset(end_fails, 0, sizeof(end_fails));
    halt_at_close = halted = false;
    stop_after_sleeps = 0;
}
static unsigned told_count(const char *path, enum kui_boot_fault fault) {
    unsigned count = 0;
    for(unsigned i = 0; i < files_told; i++) count += !strcmp(told_file[i].path, path) && told_file[i].fault == fault;
    return count;
}
/* The loaded copy is the file's payload with the port written into its record. */
static bool whole(const uint8_t *file, uint32_t bytes, uint32_t record_at) {
    return !memcmp(got.payload, file + 64, record_at) &&
        !memcmp(got.payload + record_at + 20u, file + 64 + record_at + 20u, bytes - record_at - 20u) &&
        got.header.payload_bytes == bytes;
}
#define RESULT(call, fault, file, port) do { \
    enum kui_boot_fault result_ = (call); \
    if(result_ != (fault) || strcmp(got.path, file) || got_port != (port)) { \
        fprintf(stderr, "%s:%d: %s about %s on %u\n%s", __FILE__, __LINE__, kui_boot_fault_name(result_), got.path, got_port, log_text); \
        abort(); \
    } } while(0)

int main(int argc, char **argv) {
    assert(argc == 2);
    FILE *in = fopen(argv[1], "rb");
    assert(in && !fseek(in, 0, SEEK_END));
    long size = ftell(in);
    assert(size > 0 && size % 512 == 0 && !fseek(in, 0, SEEK_SET));
    uint8_t *empty = malloc((size_t)size), *card = malloc((size_t)size);
    assert(empty && card && fread(empty, 1, (size_t)size, in) == (size_t)size);
    fclose(in);
    disk_blocks = (uint32_t)(size / 512);
    /* One card with K-UI and a spare, one that is formatted and empty. */
    memcpy(card, empty, (size_t)size);
    disk = card;
    uint32_t at = 4096, kui_bytes, spare_bytes;
    uint8_t *kui = package(600000u, 1u << 20, 1, &at, &kui_bytes);
    uint8_t *spare = package(70000u, 90000u, 1, &at, &spare_bytes);
    store(RUNTIME, kui, kui_bytes);
    store(RECOVERY, spare, spare_bytes);
    writes_seen = 0;
    port_disk[KUI_STORAGE_SCI] = card;

    /* A sound card: one session, no wait. */
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 1 && opens[KUI_STORAGE_SCI] == 1 && !opens[KUI_STORAGE_SCIF] && !slept_ms && first_piece_reads);
    assert(whole(kui, 600000u, 4096) && told_count(OVERRIDE, KUI_BOOT_FAULT_FILE_MISSING) == 1);
    unsigned inside = first_piece_reads + 2u;       /* a read in the second piece of runtime.kui */
    puts("PASS a sound card: one session, no wait");

    /* One read fails once: the card is started again and the whole file read again. */
    script_clear();
    fail_read_in[0] = inside;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 2 && opens[KUI_STORAGE_SCI] == 2 && !slept_ms);
    assert(whole(kui, 600000u, 4096) && told_count(RUNTIME, KUI_BOOT_FAULT_READ) == 1);
    assert(told_count(OVERRIDE, KUI_BOOT_FAULT_FILE_MISSING) == 1);     /* not asked for again */
    puts("PASS one read fails once: second session, the file whole, nothing patched");

    /* The same read fails twice: the next file. */
    fail_read_in[1] = inside - first_piece_reads + 4u;      /* the second session begins at runtime.kui */
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 3 && told_count(RUNTIME, KUI_BOOT_FAULT_READ) == 2 && whole(spare, 70000u, 4096));
    puts("PASS a file that fails twice: the spare is started");

    /* Every session fails at its first read: each file twice, then the page,
     * and no other port is asked. */
    script_clear();
    for(unsigned i = 0; i < SCRIPT; i++) fail_read_in[i] = 1;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_READ, OVERRIDE, KUI_STORAGE_SCI);
    assert(sessions == 6 && opens[KUI_STORAGE_SCI] == 6 && !opens[KUI_STORAGE_SCIF] && !opens[KUI_STORAGE_IDE]);
    assert(told_count(OVERRIDE, KUI_BOOT_FAULT_READ) == 2 && told_count(RUNTIME, KUI_BOOT_FAULT_READ) == 2 &&
        told_count(RECOVERY, KUI_BOOT_FAULT_READ) == 2 && files_told == 6);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_RECOVERY), KUI_BOOT_FAULT_READ, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 2);
    puts("PASS a card on which every read fails: six sessions at most, then the page, no other port");

    /* The card does not start again: five start sequences, 0, 50, 150, 300 and 500 ms before them. */
    script_clear();
    fail_read_in[0] = inside;
    for(unsigned i = 1; i <= 5; i++) open_script[i] = KUI_BOOT_FAULT_CARD_START;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_CARD_START, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 1 && opens[KUI_STORAGE_SCI] == 6 && slept_ms == 1000 && !opens[KUI_STORAGE_SCIF]);
    /* It starts at the third sequence. */
    open_script[3] = KUI_BOOT_FAULT_NONE;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 2 && opens[KUI_STORAGE_SCI] == 4 && slept_ms == 200);
    /* A silent port after a card answered is the same card not starting. */
    for(unsigned i = 1; i <= 5; i++) open_script[i] = KUI_BOOT_FAULT_NO_DEVICE;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_CARD_START, RUNTIME, KUI_STORAGE_SCI);
    assert(opens[KUI_STORAGE_SCI] == 6 && !opens[KUI_STORAGE_SCIF]);
    /* Another card in the slot: said at once, and not started. B during a wait stops. */
    open_script[1] = KUI_BOOT_FAULT_OTHER_CARD;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_OTHER_CARD, RUNTIME, KUI_STORAGE_SCI);
    assert(opens[KUI_STORAGE_SCI] == 2 && sessions == 1);
    for(unsigned i = 1; i <= 5; i++) open_script[i] = KUI_BOOT_FAULT_CARD_START;
    stop_after_sleeps = 8;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_STOPPED, RUNTIME, KUI_STORAGE_SCI);
    assert(opens[KUI_STORAGE_SCI] < 6);
    puts("PASS starting the card again: five sequences and their waits, another card, B during a wait");

    /* A session that read everything and did not end cleanly is not started from. */
    script_clear();
    end_fails[0] = true;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 2 && told_count(RUNTIME, KUI_BOOT_FAULT_READ) == 1);
    /* A port that does not come back to rest stops everything. */
    script_clear();
    halt_at_close = true;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_HALTED, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 1 && opens[KUI_STORAGE_SCI] == 1 && !opens[KUI_STORAGE_SCIF]);
    script_clear();
    open_script[0] = KUI_BOOT_FAULT_HALTED;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_HALTED, RUNTIME, KUI_STORAGE_SCI);
    assert(!sessions && !opens[KUI_STORAGE_SCIF]);
    puts("PASS a session that did not end cleanly is read again; a lost port stops everything");

    /* A wrong byte, read without a fault: the next file in the same session. */
    script_clear();
    kui[64 + 300000] ^= 0x10u;
    disk = card;
    store(RUNTIME, kui, kui_bytes);
    writes_seen = 0;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 1 && told_count(RUNTIME, KUI_BOOT_FAULT_CHECKSUM) == 1);
    /* With a spare that cannot be read either, the checksum is what is said. */
    fail_read_in[0] = reads - 1u;
    fail_read_in[1] = 3;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_READ, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 2 && told_count(RUNTIME, KUI_BOOT_FAULT_CHECKSUM) == 1 && told_count(RECOVERY, KUI_BOOT_FAULT_READ) == 2);
    kui[64 + 300000] ^= 0x10u;
    disk = card;
    store(RUNTIME, kui, kui_bytes);
    writes_seen = 0;
    puts("PASS a wrong checksum goes to the next file at once");

    /* Nothing on any port: the ports are asked once more after 150 ms. */
    script_clear();
    port_disk[KUI_STORAGE_SCI] = NULL;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NO_DEVICE, RUNTIME, KUI_STORAGE_AUTO);
    assert(opens[KUI_STORAGE_SCI] == 2 && opens[KUI_STORAGE_SCIF] == 2 && opens[KUI_STORAGE_IDE] == 2 && slept_ms == 150);
    RESULT(run(KUI_STORAGE_SCIF, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NO_DEVICE, RUNTIME, KUI_STORAGE_AUTO);
    assert(!opens[KUI_STORAGE_SCI] && opens[KUI_STORAGE_SCIF] == 2 && !opens[KUI_STORAGE_IDE]);
    /* A card without K-UI on the card port does not hide K-UI on the serial adapter. */
    port_disk[KUI_STORAGE_SCI] = empty;
    port_disk[KUI_STORAGE_SCIF] = card;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCIF);
    assert(sessions == 2 && opens[KUI_STORAGE_SCI] == 1 && opens[KUI_STORAGE_SCIF] == 1 && !opens[KUI_STORAGE_IDE]);
    /* And what the card that answered first said is kept when no port has K-UI. */
    port_disk[KUI_STORAGE_SCIF] = NULL;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_FILE_MISSING, RUNTIME, KUI_STORAGE_SCI);
    assert(opens[KUI_STORAGE_SCI] == 1 && opens[KUI_STORAGE_SCIF] == 1 && opens[KUI_STORAGE_IDE] == 1 && !slept_ms);
    puts("PASS no card anywhere: a second round; a card without K-UI does not hide another port");

    /* The takeover file is read like any other file: once more after a
     * failed read, and after two it is left, with nothing on the page. */
    script_clear();
    port_disk[KUI_STORAGE_SCI] = card;
    disk = card;
    uint8_t *newer = package(200000u, 1u << 20, 1, &at, &kui_bytes);
    boot_program(newer, 8192, KUI_BOOT_ROLE_DISC, "cccccccccccc");
    store(TAKEOVER, newer, kui_bytes);
    writes_seen = 0;
    with_takeover = true;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, TAKEOVER, KUI_STORAGE_SCI);
    assert(sessions == 1 && got.role == KUI_BOOT_ROLE_DISC && got.origin && !files_told);
    unsigned in_takeover = reads - 1u;
    fail_read_in[0] = in_takeover;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, TAKEOVER, KUI_STORAGE_SCI);
    assert(sessions == 2 && got.role == KUI_BOOT_ROLE_DISC && !files_told);
    fail_read_in[1] = in_takeover;
    RESULT(run(KUI_STORAGE_AUTO, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 3 && got.role == KUI_BOOT_ROLE_KUI && !got.origin && !told_count(TAKEOVER, KUI_BOOT_FAULT_READ) &&
        strstr(log_text, "bootdisc.kui could not be read (try 2)"));
    with_takeover = false;
    disk = card;
    store(TAKEOVER, NULL, 0);
    writes_seen = 0;
    free(newer);
    puts("PASS takeover file: read again after a failed read, left after two, K-UI starts");

    /* The fault drill's planted faults: in what the port hands the loader,
     * 300 KiB into a session; the card itself is sound. */
    script_clear();
    kui_boot_plant(KUI_BOOT_PLANT_READ_ONCE);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 2 && kui_boot_restarts() == 1 && whole(kui, 600000u, 4096));
    kui_boot_plant(KUI_BOOT_PLANT_READ_TWICE);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 3 && kui_boot_restarts() == 2 && told_count(RUNTIME, KUI_BOOT_FAULT_READ) == 2);
    kui_boot_plant(KUI_BOOT_PLANT_WRONG_BIT);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RECOVERY, KUI_STORAGE_SCI);
    assert(sessions == 1 && !kui_boot_restarts() && told_count(RUNTIME, KUI_BOOT_FAULT_CHECKSUM) == 1);
    /* Without a spare, the file that could not be read is what is said. */
    disk = card;
    store(RECOVERY, NULL, 0);
    writes_seen = 0;
    kui_boot_plant(KUI_BOOT_PLANT_READ_TWICE);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_READ, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 3 && kui_boot_restarts() == 2);
    kui_boot_plant(KUI_BOOT_PLANT_WRONG_BIT);
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_CHECKSUM, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 1 && !kui_boot_restarts());
    /* Nothing stays planted: the next start is clean. */
    RESULT(run(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RUNTIME, KUI_STORAGE_SCI);
    assert(sessions == 1 && !kui_boot_restarts() && whole(kui, 600000u, 4096));
    puts("PASS fault drill: a planted failed read once and twice, a planted wrong bit, and nothing left planted");

    /* Check the card: every file with all checks, nothing kept. */
    script_clear();
    port_disk[KUI_STORAGE_SCI] = card;
    sessions = 0;
    log_text[0] = 0;
    assert(kui_boot_check_card(KUI_STORAGE_SCI, &session_hooks) && sessions == 1 && !open_now);
    assert(strstr(log_text, "KUI/runtime.kui: whole, build 0123456789ab, 600000 bytes") &&
        strstr(log_text, "KUI/recovery.kui: file missing") && strstr(log_text, "KUI/boot.kui: file missing") &&
        strstr(log_text, "KUI/tools.kui: file missing"));
    sessions = 0;
    fail_read_in[0] = inside;
    log_text[0] = 0;
    assert(kui_boot_check_card(KUI_STORAGE_SCI, &session_hooks) && sessions == 1 && strstr(log_text, "stopped answering"));
    sessions = 0;
    halt_at_close = true;
    assert(!kui_boot_check_card(KUI_STORAGE_SCI, &session_hooks));
    puts("PASS Check the card: each file with its build, size and time; nothing started");
    kui_boot_loaded_free(&got);
    free(kui); free(spare); free(empty); free(card);
    return 0;
}
