/* SPDX-License-Identifier: GPL-3.0-only */
/* The loader of boot disc 5 (src/bootdisc/check.c, load.c) on a card image
 * in memory, formatted by tests/format_fatfs_fixture.c. The device given to
 * the loader has no write routine. docs/boot-disc-plan.md 2.5 and 2.12. */
#define _POSIX_C_SOURCE 200809L
#include "../src/bootdisc/load.h"
#include "kui/ext4_boot.h"
#include "kui/storage_policy.h"
#include "ff.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *disk;
static uint32_t disk_blocks;
static unsigned reads, fail_read_at, writes_seen, ext4_calls, cancel_after, progress_calls, fail_alloc;
static uint32_t last_done, last_total;
static char log_text[8192];

static uint64_t blocks(void *ctx) { (void)ctx; return disk_blocks; }
static int read_blocks(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    (void)ctx;
    if(++reads == fail_read_at) return -1;
    assert(block < disk_blocks && count <= disk_blocks - block);
    memcpy(data, disk + (size_t)block * 512u, count * 512u);
    return 0;
}
static int write_blocks(void *ctx, uint32_t block, size_t count, const uint8_t *data) {
    (void)ctx;
    writes_seen++;
    memcpy(disk + (size_t)block * 512u, data, count * 512u);
    return 0;
}
static int sync_blocks(void *ctx) { (void)ctx; return 0; }
static const struct kui_media_ops writer = {NULL, blocks, read_blocks, write_blocks, sync_blocks};
static const struct kui_media_ops reader = {NULL, blocks, read_blocks, NULL, NULL};

static void test_log(const char *format, ...) {
    size_t used = strlen(log_text);
    va_list args;
    va_start(args, format);
    vsnprintf(log_text + used, sizeof(log_text) - used, format, args);
    va_end(args);
    strncat(log_text, "\n", sizeof(log_text) - strlen(log_text) - 1);
}
static bool cancelled(void) { return cancel_after && progress_calls >= cancel_after; }
static void progress(unsigned transport, const char *path, uint32_t done, uint32_t total) {
    (void)transport;
    assert(path && done <= total && (done > last_done % total || done <= KUI_BOOT5_PIECE));   /* the second copy begins again */
    progress_calls++;
    last_done = done;
    last_total = total;
}
/* Each file that could not be started is told once, with its reason. */
static unsigned told;
static const char *told_path[4];
static enum kui_boot_fault told_fault[4];
static void file(unsigned transport, const char *path, enum kui_boot_fault fault) {
    assert(transport == KUI_STORAGE_SCI || transport == KUI_STORAGE_SCIF || transport == KUI_STORAGE_IDE);
    assert(told < 4 && fault > KUI_BOOT_FAULT_STOPPED);
    told_path[told] = path;
    told_fault[told++] = fault;
}
static const struct kui_boot_hooks hooks = {test_log, cancelled, progress, file};

/* The ext4 reader is version 4's and has its own tests: here it only says
 * that the volume is not ext4, and counts how often it was asked. */
enum kui_ext4_boot_result kui_ext4_boot_read_path(const struct kui_media_ops *raw, const char *path,
    struct kui_runtime_image *out, kui_log_fn log, kui_cancel_fn cancel) {
    (void)raw; (void)path; (void)out; (void)log; (void)cancel;
    ext4_calls++;
    return KUI_EXT4_BOOT_NOT_FOUND;
}
void kui_runtime_free(struct kui_runtime_image *image) { free(image->data); image->data = NULL; }
uint32_t kui_clock_fattime(void) { return ((2026u - 1980u) << 25) | (12u << 21) | (25u << 16); }
void *__real_aligned_alloc(size_t alignment, size_t size);
void *__wrap_aligned_alloc(size_t alignment, size_t size) {
    return fail_alloc ? NULL : __real_aligned_alloc(alignment, size);
}

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t state = 0x2545f491u;
static uint32_t next(void) { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state; }

/* A package of this many payload bytes with a port record at each offset. */
static uint8_t *package(uint32_t bytes, uint32_t memory, unsigned records, const uint32_t *at, uint32_t *file_bytes) {
    static const uint32_t record[5] = KUI_STORAGE_BOOT_INITIALIZER;
    uint8_t *file = calloc(1, 64u + bytes + 8u);
    assert(file);
    for(uint32_t i = 0; i < bytes; i += 4) {
        uint32_t v = next();
        if(v == KUI_STORAGE_BOOT_MAGIC1) v++;
        put32(file + 64 + i, v);
    }
    for(unsigned i = 0; i < records; i++) memcpy(file + 64 + at[i], record, sizeof(record));
    memcpy(file, "KUIRUN1\0", 8);
    put32(file + 8, 1); put32(file + 12, 64); put32(file + 16, bytes);
    put32(file + 20, 0x8c010000u); put32(file + 24, 0x8c010000u); put32(file + 28, memory);
    put32(file + 32, kui_crc32(0, file + 64, bytes));
    memcpy(file + 40, "0123456789ab", 12);
    put32(file + 60, kui_crc32(0, file, 60));
    *file_bytes = 64u + bytes;
    return file;
}

/* Makes a package a boot program of this role and build: a blank origin
 * record at this payload offset, and the checksums set again. */
static void boot_program(uint8_t *file, uint32_t at, uint32_t role, const char *build) {
    const uint32_t record[KUI_BOOT_ORIGIN_WORDS] = KUI_BOOT_ORIGIN_INITIALIZER(role);
    uint32_t bytes;
    memcpy(&bytes, file + 16, 4);
    assert(!(at % 4u) && at + sizeof(record) <= bytes);
    memcpy(file + 64 + at, record, sizeof(record));
    if(build) memcpy(file + 40, build, 12);
    put32(file + 32, kui_crc32(0, file + 64, bytes));
    put32(file + 60, kui_crc32(0, file, 60));
}

static void store(const char *path, const uint8_t *data, uint32_t bytes) {
    FATFS fs;
    FIL file;
    UINT wrote = 0;
    kui_media_set(&writer);
    assert(f_mount(&fs, "0:", 1) == FR_OK);
    FRESULT made = f_mkdir("0:/KUI");
    assert(made == FR_OK || made == FR_EXIST);
    if(!data) {
        FRESULT gone = f_unlink(path);
        assert(gone == FR_OK || gone == FR_NO_FILE);
    } else {
        assert(f_open(&file, path, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK);
        assert(f_write(&file, data, bytes, &wrote) == FR_OK && wrote == bytes);
        assert(f_close(&file) == FR_OK);
    }
    assert(f_mount(NULL, "0:", 0) == FR_OK);
    kui_media_set(NULL);
}

static struct kui_boot_loaded image;
static enum kui_boot_fault load(unsigned transport, enum kui_boot_mode mode) {
    reads = writes_seen = progress_calls = last_done = told = 0;
    log_text[0] = 0;
    enum kui_boot_fault fault = kui_boot_load_volume(&reader, transport, mode, &image, &hooks);
    assert(!writes_seen);
    assert((fault == KUI_BOOT_FAULT_NONE) == (image.allocation != NULL));
    assert(image.path);
    return fault;
}
#define EXPECT(call, fault, file) do { \
    enum kui_boot_fault got = (call); \
    if(got != (fault) || strcmp(image.path, file)) { \
        fprintf(stderr, "%s:%d: %s about %s, expected %s about %s\n%s", __FILE__, __LINE__, \
            kui_boot_fault_name(got), image.path, kui_boot_fault_name(fault), file, log_text); \
        exit(1); } } while(0)

#define RUNTIME "0:/KUI/runtime.kui"
#define RECOVERY "0:/KUI/recovery.kui"
#define OVERRIDE "0:/KUI/boot.kui"

static void header_rules(void) {
    uint32_t size, at = 64;
    uint8_t *good = package(4096, 8192, 1, &at, &size), header[64];
    struct kui_boot_header mine;
    struct kui_runtime_info theirs;
    assert(kui_boot_header_check(good, size, &mine) == KUI_BOOT_FAULT_NONE);
    assert(mine.payload_bytes == 4096 && mine.memory_bytes == 8192 && !strcmp(mine.build, "0123456789ab"));
    /* Within version 4's limits the two sets of rules take the same files. */
    unsigned taken = 0;
    for(unsigned trial = 0; trial < 200000; trial++) {
        memcpy(header, good, 64);
        uint64_t file_bytes = size;
        unsigned kind = next() % 8u;
        if(kind == 0) header[next() % 64u] ^= (uint8_t)(1u << next() % 8u);
        else if(kind == 1) file_bytes += (next() % 9u) - 4u;
        else if(kind < 6) {
            static const unsigned fields[] = {8, 12, 16, 20, 24, 28, 36, 52, 56};
            static const uint32_t values[] = {0, 1, 2, 4, 64, 4096, 4092, 8192, 0x8c010000u, 0x8c010004u,
                4u << 20, (4u << 20) + 4u, 8u << 20, (8u << 20) + 4u, 0xffffffffu};
            put32(header + fields[next() % 9u], values[next() % 15u]);
            if(next() & 1u) file_bytes = 64u + (uint64_t)(header[16] | header[17] << 8 | header[18] << 16 | (uint32_t)header[19] << 24);
        }
        if(kind) put32(header + 60, kui_crc32(0, header, 60));
        uint32_t bytes, memory;
        memcpy(&bytes, header + 16, 4);
        memcpy(&memory, header + 28, 4);
        bool old = kui_runtime_header(header, file_bytes, &theirs) == KUI_RUNTIME_OK;
        enum kui_boot_fault fault = kui_boot_header_check(header, file_bytes, &mine);
        if(bytes <= 4u << 20 && memory <= 8u << 20) {
            assert(old == (fault == KUI_BOOT_FAULT_NONE));
            if(old) assert(mine.payload_bytes == theirs.payload_bytes && mine.memory_bytes == theirs.memory_bytes &&
                mine.crc32 == theirs.crc32 && !strcmp(mine.build, theirs.build));
        } else assert(!old);
        taken += fault == KUI_BOOT_FAULT_NONE;
    }
    assert(taken > 1000);
    /* The two limits of this disc. */
    put32(good + 16, 8u << 20); put32(good + 28, 14u << 20); put32(good + 60, kui_crc32(0, good, 60));
    assert(kui_boot_header_check(good, 64u + (8u << 20), &mine) == KUI_BOOT_FAULT_NONE);
    put32(good + 16, (8u << 20) + 4u); put32(good + 60, kui_crc32(0, good, 60));
    assert(kui_boot_header_check(good, 68u + (8u << 20), &mine) == KUI_BOOT_FAULT_TOO_BIG);
    put32(good + 16, 8u << 20); put32(good + 28, (14u << 20) + 4u); put32(good + 60, kui_crc32(0, good, 60));
    assert(kui_boot_header_check(good, 64u + (8u << 20), &mine) == KUI_BOOT_FAULT_TOO_BIG);
    good[61] ^= 1u;
    assert(kui_boot_header_check(good, 64u + (8u << 20), &mine) == KUI_BOOT_FAULT_CHECKSUM);
    free(good);
    puts("PASS header: version 4's rules up to its limits, 8 MiB and 14 MiB above them");
}

/* The search in pieces finds what kui_storage_patch_boot() finds in one walk. */
static void search_rules(void) {
    static const uint32_t record[5] = KUI_STORAGE_BOOT_INITIALIZER;
    enum { BYTES = 4096 };
    static uint32_t aligned[BYTES / 4 + 8], copy[BYTES / 4 + 8];
    unsigned one = 0, none = 0, many = 0;
    for(unsigned trial = 0; trial < 60000; trial++) {
        uint32_t bytes = 20u + next() % (BYTES - 20u) / 4u * 4u;
        uint8_t *p = (uint8_t *)aligned;
        for(uint32_t i = 0; i < bytes / 4u; i++) aligned[i] = next() % 5u ? next() : record[next() % 5u];
        unsigned planted = next() % 4u;
        for(unsigned i = 0; i < planted; i++) {
            uint32_t at = next() % (bytes - 19u);
            if(next() % 8u) at &= ~3u;      /* now and then at no multiple of four: not a record */
            memcpy(p + at, record, next() % 6u ? 20u : 16u);    /* or cut short */
        }
        if(next() % 4u == 0) memcpy(p + bytes - 20u, record, 20);
        memcpy(copy, aligned, bytes);
        struct kui_boot_scan scan;
        kui_boot_scan_begin(&scan);
        for(uint32_t done = 0; done < bytes;) {
            done += 1u + next() % 700u;
            if(done > bytes) done = bytes;
            kui_boot_scan_add(&scan, p, done, bytes);
        }
        unsigned transport = next() % 3u;
        bool old = kui_storage_patch_boot(copy, bytes, transport);
        struct kui_boot_header header = {bytes, bytes, kui_crc32(0, p, bytes), ""};
        assert(scan.summed == bytes && scan.crc == header.crc32);
        enum kui_boot_fault fault = kui_boot_scan_end(&scan, &header, false);
        assert(old == (fault == KUI_BOOT_FAULT_NONE) && old == (scan.transport_records == 1u));
        assert((kui_boot_scan_end(&scan, &header, true) == KUI_BOOT_FAULT_NONE) == (scan.transport_records <= 1u));
        kui_boot_scan_patch(&scan, p, transport);
        assert(!memcmp(copy, aligned, bytes));
        one += scan.transport_records == 1u; none += !scan.transport_records; many += scan.transport_records > 1u;
        header.crc32 ^= 1u;
        assert(kui_boot_scan_end(&scan, &header, true) == KUI_BOOT_FAULT_CHECKSUM);
    }
    assert(one > 5000 && none > 5000 && many > 2000);
    printf("PASS record search in pieces against one walk: %u with one record, %u with none, %u with more\n", one, none, many);
}

/* ---- a program out of a K-UI folder (2.9): a file on the card, or the disc ---- */
#define PACK "0:/KUI/disc-pack.bin"
static uint8_t *disc_copy[2];
static uint32_t disc_bytes, disc_bad[2];    /* a sector that cannot be read; 0: none */
static bool read_disc(void *ctx, unsigned copy, uint32_t sector, unsigned sectors, void *out) {
    assert(!ctx && copy < 2 && (sector + sectors) * KUI_PACK_SECTOR <= disc_bytes && sectors <= KUI_PACK_RUN);
    if(disc_bad[copy] && disc_bad[copy] >= sector && disc_bad[copy] < sector + sectors) return false;
    memcpy(out, disc_copy[copy] + sector * KUI_PACK_SECTOR, sectors * KUI_PACK_SECTOR);
    return true;
}
/* tools.kui and runtime.kui, each from a sector border, as tools/pack_boot_disc.py lays them. */
static uint8_t *pack_of(const uint8_t *tools, uint32_t tools_bytes, const uint8_t *kui, uint32_t kui_bytes, uint32_t *bytes) {
    const uint32_t first = KUI_PACK_SECTOR, second = first + (tools_bytes + 2047u) / 2048u * 2048u;
    *bytes = second + (kui_bytes + 2047u) / 2048u * 2048u;
    uint8_t *pack = calloc(1, *bytes);
    assert(pack);
    memcpy(pack, "KUIPACK1", 8);
    put32(pack + 8, 1); put32(pack + 12, 128 + 2 * 92); put32(pack + 16, *bytes); put32(pack + 20, 2);
    memcpy(pack + 28, "0123456789ab", 12);
    memcpy(pack + 40, "27 Dec 2026 01:02 CST", 21);
    strcpy((char *)pack + 128, "tools.kui");
    put32(pack + 208, first); put32(pack + 212, tools_bytes); put32(pack + 216, kui_crc32(0, tools, tools_bytes));
    strcpy((char *)pack + 220, "runtime.kui");
    put32(pack + 300, second); put32(pack + 304, kui_bytes); put32(pack + 308, kui_crc32(0, kui, kui_bytes));
    memcpy(pack + first, tools, tools_bytes);
    memcpy(pack + second, kui, kui_bytes);
    put32(pack + 24, kui_crc32(0, pack + 128, 184));
    put32(pack + 124, kui_crc32(0, pack, 124));
    return pack;
}
/* The payload is the file's, but for the port record and, in a boot program, nothing else. */
static void out_of_pack(const struct kui_boot_loaded *image, const uint8_t *file, uint32_t record, unsigned port) {
    static const uint32_t blank[5] = KUI_STORAGE_BOOT_INITIALIZER;
    const uint32_t bytes = image->header.payload_bytes;
    assert(!((uintptr_t)image->payload & 31u) && !memcmp(image->payload, file + 64, record) &&
        !memcmp(image->payload + record + 20, file + 64 + record + 20, bytes - record - 20));
    assert(!memcmp(image->payload + record, blank, 20) == (port == KUI_STORAGE_AUTO));
    assert(!strcmp(image->pack.build, "0123456789ab") && image->pack.files == 2 && !strcmp(image->pack.made, "27 Dec 2026 01:02 CST"));
}
static void folder_programs(void) {
    static const uint32_t record = 70000;
    static const struct kui_boot_hooks quiet = {test_log, cancelled, progress, NULL};
    struct kui_boot_loaded image;
    uint32_t kui_bytes, tools_bytes, bytes;
    uint8_t *kui = package(300000, 400000, 1, &record, &kui_bytes), *tools = package(140000, 200000, 1, &record, &tools_bytes);
    boot_program(tools, 1024, KUI_BOOT_ROLE_TOOLS, NULL);
    uint8_t *pack = pack_of(tools, tools_bytes, kui, kui_bytes, &bytes);
    store(PACK, pack, bytes);
    store(RUNTIME, NULL, 0);
    store("0:/KUI/tools.kui", NULL, 0);
    writes_seen = 0;

    /* The test file on the card. */
    struct kui_boot_files files = {.path = {PACK}, .inside = {"runtime.kui"}};
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_NONE);
    out_of_pack(&image, kui, record, KUI_STORAGE_SCI);
    assert(image.role == KUI_BOOT_ROLE_KUI && !image.origin);
    kui_boot_loaded_free(&image);
    /* Card tools: the card's own first, then the one in the folder. */
    files = (struct kui_boot_files){.path = {"0:/KUI/tools.kui", PACK}, .inside = {NULL, "tools.kui"},
        .role = {KUI_BOOT_ROLE_TOOLS, KUI_BOOT_ROLE_TOOLS}};
    told = 0;
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &hooks) == KUI_BOOT_FAULT_NONE && !strcmp(image.path, PACK));
    out_of_pack(&image, tools, record, KUI_STORAGE_SCI);
    assert(image.role == KUI_BOOT_ROLE_TOOLS && image.origin && told == 1);
    kui_boot_origin_fill(image.origin, KUI_BOOT_ORIGIN_MENU, KUI_BOOT_REQUEST_INSTALL, 0);
    kui_boot_origin_pack(image.origin, KUI_BOOT_PACK_FILE, KUI_BOOT_TARGET_TEST);
    assert(kui_boot_origin_valid((const uint32_t *)image.origin) && image.origin->pack == KUI_BOOT_PACK_FILE &&
        image.origin->target == KUI_BOOT_TARGET_TEST && image.origin->request == KUI_BOOT_REQUEST_INSTALL);
    kui_boot_loaded_free(&image);
    /* Only the build: nothing is kept, and only the file's beginning is read. */
    files = (struct kui_boot_files){.path = {PACK}, .inside = {"runtime.kui"}, .header_only = true};
    reads = progress_calls = 0;
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_NONE);
    assert(!image.allocation && !image.payload && !strcmp(image.header.build, "0123456789ab") && image.pack.files == 2 && !progress_calls);
    /* A folder without the file, a damaged list, a damaged file, no folder at all. */
    files = (struct kui_boot_files){.path = {PACK}, .inside = {"other.kui"}};
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_FILE_MISSING && !image.allocation);
    files.inside[0] = "runtime.kui";
    pack[130] ^= 1u;
    store(PACK, pack, bytes);
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_NOT_KUI);
    pack[130] ^= 1u;
    pack[bytes - 3000u] ^= 1u;
    store(PACK, pack, bytes);
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_CHECKSUM && !image.allocation);
    pack[bytes - 3000u] ^= 1u;
    store(PACK, kui, kui_bytes);
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_NOT_KUI);
    store(PACK, NULL, 0);
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &files, &image, &quiet) == KUI_BOOT_FAULT_FILE_MISSING);
    puts("PASS folder on the card: K-UI and Card tools out of it, only the build, a damaged list or file refused");

    /* The disc: two copies; either may be bad anywhere, not both. */
    struct kui_pack disc;
    disc_bytes = bytes;
    disc_copy[0] = pack;
    disc_copy[1] = malloc(bytes);
    assert(disc_copy[1]);
    memcpy(disc_copy[1], pack, bytes);
    assert(!kui_pack_open(&disc, read_disc, NULL, NULL, 2, bytes));
    const uint32_t bad = bytes / KUI_PACK_SECTOR - 9u;
    for(unsigned c = 0; c < 8; c++) {
        /* bit 0: copy 1 unreadable there; bit 1: copy 1 one bit wrong; bit 2: copy 2 unreadable */
        disc_bad[0] = c & 1u ? bad : 0;
        disc_bad[1] = c & 4u ? bad : 0;
        if(c & 2u) disc_copy[0][(bad - 20u) * KUI_PACK_SECTOR + 77u] ^= 1u;
        unsigned port = c & 1u ? KUI_STORAGE_AUTO : KUI_STORAGE_SCIF;
        last_done = 0;
        enum kui_boot_fault fault = kui_boot_load_pack(&disc, "runtime.kui", KUI_BOOT_ROLE_KUI, port, &image, &quiet);
        if((c & 4u) && (c & 3u)) assert(fault == KUI_BOOT_FAULT_READ && !image.allocation && !image.payload);
        else {
            assert(fault == KUI_BOOT_FAULT_NONE);
            out_of_pack(&image, kui, record, port);
            kui_boot_loaded_free(&image);
        }
        if(c & 2u) disc_copy[0][(bad - 20u) * KUI_PACK_SECTOR + 77u] ^= 1u;
    }
    disc_bad[0] = disc_bad[1] = 0;
    assert(kui_boot_load_pack(&disc, "tools.kui", KUI_BOOT_ROLE_TOOLS, KUI_STORAGE_SCI, &image, &quiet) == KUI_BOOT_FAULT_NONE && image.origin);
    kui_boot_loaded_free(&image);
    assert(kui_boot_load_pack(&disc, "runtime.kui", KUI_BOOT_ROLE_TOOLS, KUI_STORAGE_SCI, &image, &quiet) == KUI_BOOT_FAULT_WRONG_ROLE && !image.allocation);
    assert(kui_boot_load_pack(&disc, "tools.kui", KUI_BOOT_ROLE_KUI, KUI_STORAGE_SCI, &image, &quiet) == KUI_BOOT_FAULT_BOOT_PROGRAM);
    progress_calls = 0;
    cancel_after = 1;
    assert(kui_boot_load_pack(&disc, "runtime.kui", KUI_BOOT_ROLE_KUI, KUI_STORAGE_SCI, &image, &quiet) == KUI_BOOT_FAULT_STOPPED && !image.allocation);
    cancel_after = 0;
    fail_alloc = 1;
    assert(kui_boot_load_pack(&disc, "runtime.kui", KUI_BOOT_ROLE_KUI, KUI_STORAGE_SCI, &image, &quiet) == KUI_BOOT_FAULT_MEMORY);
    fail_alloc = 0;
    kui_pack_close(&disc);
    free(disc_copy[1]); free(pack); free(tools); free(kui);
    puts("PASS folder on the disc: either copy makes good for the other, both bad is refused, stop, no memory");
}

int main(int argc, char **argv) {
    assert(argc == 2);
    FILE *in = fopen(argv[1], "rb");
    assert(in && !fseek(in, 0, SEEK_END));
    long size = ftell(in);
    assert(size > 0 && size % 512 == 0 && !fseek(in, 0, SEEK_SET));
    disk = malloc((size_t)size);
    assert(disk && fread(disk, 1, (size_t)size, in) == (size_t)size);
    fclose(in);
    disk_blocks = (uint32_t)(size / 512);
    header_rules();
    search_rules();
    /* Auto asks the card port, the serial adapter, then IDE; a chosen port alone. */
    assert(kui_boot_port_at(KUI_STORAGE_AUTO, 0) == KUI_STORAGE_SCI &&
        kui_boot_port_at(KUI_STORAGE_AUTO, 1) == KUI_STORAGE_SCIF &&
        kui_boot_port_at(KUI_STORAGE_AUTO, 2) == KUI_STORAGE_IDE &&
        kui_boot_port_at(KUI_STORAGE_AUTO, 3) == KUI_STORAGE_AUTO);
    for(unsigned port = 0; port < KUI_STORAGE_AUTO; port++)
        assert(kui_boot_port_at(port, 0) == port && kui_boot_port_at(port, 1) == KUI_STORAGE_AUTO);
    assert(kui_boot_port_at(KUI_STORAGE_AUTO + 1u, 0) == KUI_STORAGE_AUTO);

    uint32_t bytes;
    /* K-UI's size, the port record across the first piece's end. */
    uint32_t straddle = KUI_BOOT5_PIECE - 64u - 8u;
    uint8_t *kui = package(4011260u, 6u << 20, 1, &straddle, &bytes);

    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_FILE_MISSING, RUNTIME);
    assert(ext4_calls == 1);   /* a whole-disk card: asked once, said "not ext4" */
    assert(told == 3 && !strcmp(told_path[0], "0:/KUI/boot.kui") && !strcmp(told_path[2], RECOVERY));
    for(unsigned i = 0; i < 3; i++) assert(told_fault[i] == KUI_BOOT_FAULT_FILE_MISSING);
    store(RUNTIME, kui, bytes);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, RUNTIME);
    assert(image.header.payload_bytes == 4011260u && ((uintptr_t)image.payload & 31u) == 0);
    assert(progress_calls == (bytes + KUI_BOOT5_PIECE - 1u) / KUI_BOOT5_PIECE && last_done == bytes && last_total == bytes);
    /* Its bytes, but for the port now written into the record. */
    uint32_t words[5];
    memcpy(words, image.payload + straddle, 20);
    assert(words[3] == KUI_STORAGE_SCI && words[4] == ~(uint32_t)KUI_STORAGE_SCI);
    memcpy(image.payload + straddle, kui + 64 + straddle, 20);
    assert(!memcmp(image.payload, kui + 64, 4011260u));
    unsigned whole_reads = reads;
    kui_boot_loaded_free(&image);
    printf("PASS a file of K-UI's size: %u pieces, %u device reads, record across a piece's end\n", progress_calls, whole_reads);

    /* Stopped by the person after the third piece. */
    cancel_after = 3;
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_STOPPED, RUNTIME);
    assert(progress_calls == 3);
    cancel_after = 0;
    /* No memory: nothing else is tried. */
    fail_alloc = 1;
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_MEMORY, RUNTIME);
    fail_alloc = 0;
    /* A device read fails at each place in turn: READ about that file, or the next file's turn. */
    unsigned read_faults = 0;
    for(unsigned at = 1; at <= whole_reads; at += at < 40 ? 1 : 97) {
        fail_read_at = at;
        enum kui_boot_fault fault = load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL);
        assert(fault == KUI_BOOT_FAULT_READ || fault == KUI_BOOT_FAULT_NO_FILESYSTEM ||
            fault == KUI_BOOT_FAULT_LAYOUT_INVALID || fault == KUI_BOOT_FAULT_FILE_MISSING);
        read_faults += fault == KUI_BOOT_FAULT_READ;
    }
    fail_read_at = 0;
    assert(read_faults > 20);
    puts("PASS stopped, out of memory, and a device read failing at each place");

    /* One wrong byte in the middle: the checksum, and the spare file starts instead. */
    kui[64 + 2000000] ^= 0x10u;
    store(RUNTIME, kui, bytes);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_CHECKSUM, RUNTIME);
    assert(told == 2 && !strcmp(told_path[0], RUNTIME) && told_fault[0] == KUI_BOOT_FAULT_CHECKSUM &&
        !strcmp(told_path[1], RECOVERY) && told_fault[1] == KUI_BOOT_FAULT_FILE_MISSING);
    /* One file alone, as Check the card asks for it. */
    const struct kui_boot_files one = {.path = {RECOVERY}};
    told = 0;
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &one, &image, &hooks) == KUI_BOOT_FAULT_FILE_MISSING &&
        told == 1 && image.path == one.path[0] && !image.allocation);
    kui[64 + 2000000] ^= 0x10u;
    uint32_t small_at = 256, small_bytes;
    uint8_t *spare = package(70000, 90000, 1, &small_at, &small_bytes);
    store(RECOVERY, spare, small_bytes);
    EXPECT(load(KUI_STORAGE_IDE, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RECOVERY);
    assert(strstr(log_text, "KUI/runtime.kui: checksum wrong"));
    kui_boot_loaded_free(&image);
    /* The automatic override first, when it is there. */
    store(OVERRIDE, spare, small_bytes);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_AUTOBOOT), KUI_BOOT_FAULT_NONE, OVERRIDE);
    kui_boot_loaded_free(&image);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NONE, RECOVERY);
    kui_boot_loaded_free(&image);
    store(OVERRIDE, NULL, 0);
    store(RECOVERY, NULL, 0);
    puts("PASS a wrong byte is the checksum's fault; the next file in the order starts");

    /* Faults of the file itself. */
    struct { const char *what; uint32_t bytes, memory; unsigned records; uint32_t at[2]; uint32_t cut;
             unsigned transport; enum kui_boot_fault fault; } cases[] = {
        {"more than 4 MiB", 4400000u, 6u << 20, 1, {4399980u, 0}, 0, KUI_STORAGE_SCI, KUI_BOOT_FAULT_NONE},
        {"no port record", 70000, 90000, 0, {0, 0}, 0, KUI_STORAGE_SCI, KUI_BOOT_FAULT_NO_RECORD},
        {"no port record, serial adapter", 70000, 90000, 0, {0, 0}, 0, KUI_STORAGE_SCIF, KUI_BOOT_FAULT_NONE},
        {"two port records", 70000, 90000, 2, {0, 69980}, 0, KUI_STORAGE_SCI, KUI_BOOT_FAULT_NO_RECORD},
        {"two port records, serial adapter", 70000, 90000, 2, {0, 69980}, 0, KUI_STORAGE_SCIF, KUI_BOOT_FAULT_NO_RECORD},
        {"cut short", 70000, 90000, 1, {0, 0}, 4, KUI_STORAGE_SCI, KUI_BOOT_FAULT_NOT_KUI},
        {"only 60 bytes", 70000, 90000, 1, {0, 0}, 70004, KUI_STORAGE_SCI, KUI_BOOT_FAULT_NOT_KUI},
        {"needs more than 14 MiB", 70000, (14u << 20) + 4u, 1, {0, 0}, 0, KUI_STORAGE_SCI, KUI_BOOT_FAULT_TOO_BIG},
    };
    for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        uint32_t file_bytes;
        uint8_t *file = package(cases[i].bytes, cases[i].memory, cases[i].records, cases[i].at, &file_bytes);
        store(RUNTIME, file, file_bytes - cases[i].cut);
        enum kui_boot_fault fault = load(cases[i].transport, KUI_BOOT_MODE_NORMAL);
        if(fault != cases[i].fault) {
            fprintf(stderr, "%s: %s, expected %s\n%s", cases[i].what, kui_boot_fault_name(fault),
                kui_boot_fault_name(cases[i].fault), log_text);
            return 1;
        }
        if(fault == KUI_BOOT_FAULT_NONE) {
            assert(image.header.payload_bytes == cases[i].bytes);
            kui_boot_loaded_free(&image);
        }
        free(file);
    }
    uint8_t *huge = calloc(1, 64u + (8u << 20) + 512u);
    assert(huge);
    store(RUNTIME, huge, 64u + (8u << 20) + 512u);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_TOO_BIG, RUNTIME);
    store(RUNTIME, (const uint8_t *)"not a program at all, but long enough to be looked at: 68 bytes here.", 68);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NOT_KUI, RUNTIME);
    puts("PASS file faults: 4.4 MiB starts; no or two port records, cut short, too large, not a program");

    /* Which program a file is (2.3). K-UI carries no origin record; a boot
     * program in K-UI's place is refused, and so is K-UI or the other boot
     * program in a boot program's place. */
    uint32_t record_at = 256, program_bytes;
    uint8_t *plain = package(200000, 400000, 1, &record_at, &program_bytes);
    uint8_t *disc_program = package(200000, 400000, 1, &record_at, &program_bytes);
    uint8_t *tools_program = package(200000, 400000, 1, &record_at, &program_bytes);
    boot_program(disc_program, 131072u - 64u - 20u, KUI_BOOT_ROLE_DISC, "aaaaaaaaaaaa");    /* across the first piece's end */
    boot_program(tools_program, 200000u - 52u, KUI_BOOT_ROLE_TOOLS, "bbbbbbbbbbbb");         /* the payload's last words */
    store(RUNTIME, disc_program, program_bytes);
    store(RECOVERY, tools_program, program_bytes);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_BOOT_PROGRAM, RUNTIME);
    assert(told == 2 && told_fault[0] == KUI_BOOT_FAULT_BOOT_PROGRAM && told_fault[1] == KUI_BOOT_FAULT_BOOT_PROGRAM);
    store(RECOVERY, NULL, 0);
    const struct { const uint8_t *file; enum kui_boot_fault fault; } tools_cases[] = {
        {plain, KUI_BOOT_FAULT_WRONG_ROLE}, {disc_program, KUI_BOOT_FAULT_WRONG_ROLE},
        {tools_program, KUI_BOOT_FAULT_NONE}};
    for(unsigned i = 0; i < 3; i++) {
        store("0:/KUI/tools.kui", tools_cases[i].file, program_bytes);
        EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_TOOLS), tools_cases[i].fault, "0:/KUI/tools.kui");
    }
    /* The loaded copy's record is found, blank, and filled in memory only. */
    assert(image.role == KUI_BOOT_ROLE_TOOLS && image.origin &&
        (uint8_t *)image.origin == image.payload + 200000u - 52u && kui_boot_origin_blank((uint32_t *)image.origin));
    kui_boot_origin_fill(image.origin, KUI_BOOT_ORIGIN_MENU, KUI_BOOT_REQUEST_SAVE_LOG, KUI_BOOT_ORIGIN_B);
    assert(kui_boot_origin_valid((uint32_t *)image.origin) && !kui_boot_origin_blank((uint32_t *)image.origin) &&
        image.origin->origin == KUI_BOOT_ORIGIN_MENU && image.origin->request == KUI_BOOT_REQUEST_SAVE_LOG &&
        image.origin->buttons == KUI_BOOT_ORIGIN_B && image.origin->role == KUI_BOOT_ROLE_TOOLS);
    kui_boot_loaded_free(&image);
    /* Two records, or one that is already filled in, are no boot program. */
    uint8_t *twice = package(200000, 400000, 1, &record_at, &program_bytes);
    boot_program(twice, 1024, KUI_BOOT_ROLE_TOOLS, NULL);
    boot_program(twice, 2048, KUI_BOOT_ROLE_TOOLS, NULL);
    store("0:/KUI/tools.kui", twice, program_bytes);
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_TOOLS), KUI_BOOT_FAULT_WRONG_ROLE, "0:/KUI/tools.kui");
    store("0:/KUI/tools.kui", NULL, 0);
    puts("PASS roles: a boot program is not K-UI, K-UI and the other program are not Card tools, the record is filled in memory");

    /* The takeover file (2.8), tried in passing before the others. */
    struct kui_boot_files with_takeover;
    assert(kui_boot_files_for(KUI_BOOT_MODE_AUTOBOOT, &with_takeover) &&
        kui_boot_files_takeover(&with_takeover, "0:/KUI/bootdisc.kui") && with_takeover.main == 2 &&
        with_takeover.optional == 1 && !kui_boot_files_takeover(&with_takeover, "0:/KUI/bootdisc.kui"));
    store(RUNTIME, plain, program_bytes);
    const struct { const uint8_t *file; const char *loaded, *said; } takeover_cases[] = {
        {NULL, RUNTIME, NULL},                                              /* absent: nothing said */
        {disc_program, "0:/KUI/bootdisc.kui", NULL},     /* a boot program: it is the one */
        {plain, RUNTIME, "KUI/bootdisc.kui: wrong kind of program; not used"},
        {tools_program, RUNTIME, "KUI/bootdisc.kui: wrong kind of program; not used"},
        {twice, RUNTIME, "KUI/bootdisc.kui: wrong kind of program; not used"},
    };
    for(unsigned i = 0; i < 5; i++) {
        store("0:/KUI/bootdisc.kui", takeover_cases[i].file, program_bytes);
        reads = told = writes_seen = 0;
        log_text[0] = 0;
        assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &with_takeover, &image, &hooks) == KUI_BOOT_FAULT_NONE);
        assert(!strcmp(image.path, takeover_cases[i].loaded) && !writes_seen);
        assert(image.role == (i == 1 ? KUI_BOOT_ROLE_DISC : KUI_BOOT_ROLE_KUI) && !image.origin == (i != 1));
        /* Nothing about it reaches the page; boot.kui is missing as always. */
        for(unsigned t = 0; t < told; t++) assert(strcmp(told_path[t], "0:/KUI/bootdisc.kui"));
        assert(told == (i == 1 ? 0u : 1u));
        assert(takeover_cases[i].said ? strstr(log_text, takeover_cases[i].said) != NULL : !strstr(log_text, "bootdisc"));
        kui_boot_loaded_free(&image);
    }
    /* Damaged: passed by too, with its own line. */
    disc_program[64 + 5000] ^= 1u;
    store("0:/KUI/bootdisc.kui", disc_program, program_bytes);
    log_text[0] = 0;
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &with_takeover, &image, &hooks) == KUI_BOOT_FAULT_NONE &&
        !strcmp(image.path, RUNTIME) && strstr(log_text, "KUI/bootdisc.kui: checksum wrong; not used"));
    kui_boot_loaded_free(&image);
    /* And with no K-UI on the card it is K-UI that is said to be missing. */
    store(RUNTIME, NULL, 0);
    told = 0;
    assert(kui_boot_load_files(&reader, KUI_STORAGE_SCI, &with_takeover, &image, &hooks) == KUI_BOOT_FAULT_FILE_MISSING &&
        !strcmp(image.path, RUNTIME) && told == 3);
    store("0:/KUI/bootdisc.kui", NULL, 0);
    free(plain); free(disc_program); free(tools_program); free(twice);
    puts("PASS takeover file: absent costs nothing, a boot program is taken, anything else is passed by with one line");

    folder_programs();

    /* A card without a file system this disc reads. */
    memset(disk, 0, 1u << 20);
    ext4_calls = 0;
    EXPECT(load(KUI_STORAGE_SCI, KUI_BOOT_MODE_NORMAL), KUI_BOOT_FAULT_NO_FILESYSTEM, RUNTIME);
    assert(ext4_calls == 1);
    puts("PASS a blank card: no file system");
    free(huge); free(spare); free(kui); free(disk);
    return 0;
}
