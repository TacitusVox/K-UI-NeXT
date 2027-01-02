/* SPDX-License-Identifier: GPL-3.0-only */
/* A Windows CE disc's way through the generic loader's launch, as far as a PC
 * can follow it (docs/wince-boot-audit.md):
 *   1. K-UI's production preparation reads the disc on a model card, through
 *      its own metadata parser, and fills a real ce-boot.kui;
 *   2. the stage's own admission code, cut from its source, reads IP.BIN and
 *      the boot file through that map to their console addresses;
 *   3. the disc's own bootstrap 2 runs in an interpreter up to the game entry;
 *   4. the relay's conditions are checked on what it left.
 * No disc data belongs in this tree: the discs come from a list of private
 * files; without one a generated disc runs, with faults that must be refused.
 *   test_wince_boot_audit --discs LIST MODULE...    one JSON line for each
 *   test_wince_boot_audit --self-test */
#define _GNU_SOURCE
#define main synthetic_prepare_fixture_main
#include "test_armada_ce_excerpt_prepare.c"
#undef main
#include <stdarg.h>
#include <sys/mman.h>
#include "wince_boot_audit.h"
#include "wince_boot2_sh4.h"

enum kui_game_metadata_status audit_metadata_read(const struct kui_game_metadata_ops *, uint32_t,
    struct kui_game_metadata *);
#define RAM_BYTES 0x1000000u
#define STAGE_BYTES(module) ((module)->bytes - KUI_RETAIL_STAGE_BLOB_OFFSET)

struct module { const char *path; uint8_t *data; size_t bytes; char build[13]; };
struct disc {
    char label[96], boot[17];
    uint8_t ip[KUI_RETAIL_IP_BYTES], *kernel;
    uint32_t session, boot_lba, kernel_bytes;
};
static struct disc disc;
static const struct module *module_now;
static char last_log[200];
static uint8_t *ram;                 /* the console's RAM at 0x8c000000 */
static uint8_t *written;

static void audit_log(const char *format, ...) {
    va_list list; va_start(list, format); vsnprintf(last_log, sizeof(last_log), format, list); va_end(list);
}
/* The disc's user data: IP.BIN, a volume with the boot file, zeros elsewhere. */
static void both(uint8_t *p, unsigned n, uint32_t v) {
    for(unsigned i = 0; i < n; ++i) { p[i] = (uint8_t)(v >> (8u * i)); p[2u * n - 1u - i] = p[i]; }
}
static unsigned record(uint8_t *p, uint32_t lba, uint32_t bytes, unsigned flags, const char *name, unsigned n) {
    unsigned length = 33u + n + (n & 1u ? 0u : 1u);
    p[0] = (uint8_t)length; both(p + 2, 4, lba); both(p + 10, 4, bytes); p[25] = (uint8_t)flags;
    both(p + 28, 2, 1); p[32] = (uint8_t)n; memcpy(p + 33, name, n); return length;
}
static void disc_sector(uint32_t lba, uint8_t out[2048]) {
    memset(out, 0, 2048u);
    const uint32_t at = lba - disc.session, root = disc.session + 18u;
    if(lba >= disc.boot_lba && lba - disc.boot_lba < (disc.kernel_bytes + 2047u) / 2048u) {
        uint32_t from = (lba - disc.boot_lba) * 2048u, n = disc.kernel_bytes - from;
        memcpy(out, disc.kernel + from, n < 2048u ? n : 2048u); return;
    }
    if(at < 16u) { memcpy(out, disc.ip + at * 2048u, 2048u); return; }
    if(at == 16u || at == 17u) { memcpy(out + 1, "CD001", 5); out[6] = 1; out[0] = at == 16u ? 1u : 255u; }
    if(at == 16u) {
        both(out + 80, 4, 504150u); both(out + 120, 2, 1); both(out + 124, 2, 1); both(out + 128, 2, 2048);
        record(out + 156, root, 2048u, 2u, "\0", 1u); out[881] = 1;
    }
    if(lba == root) {
        unsigned n = record(out, root, 2048u, 2u, "\0", 1u);
        n += record(out + n, root, 2048u, 2u, "\1", 1u);
        char name[20]; unsigned length = (unsigned)snprintf(name, sizeof(name), "%s;1", disc.boot);
        record(out + n, disc.boot_lba, disc.kernel_bytes, 0u, name, length);
    }
}
static uint8_t bcd(uint32_t v) { return (uint8_t)(v / 10u << 4 | v % 10u); }
static void track_sector(const struct kui_game_image_track *t, uint32_t lba, uint8_t *out) {
    if(!t->control) { memset(out, 0, t->sector_bytes); return; }
    if(t->sector_bytes == 2048u) { disc_sector(lba, out); return; }
    memset(out, 0, 2352u); memset(out + 1, 255, 10);
    uint32_t frame = lba + 150u;
    out[12] = bcd(frame / 4500u); out[13] = bcd(frame / 75u % 60u); out[14] = bcd(frame % 75u); out[15] = 1;
    disc_sector(lba, out + 16);
}
static void audit_sectors(const char *name, uint64_t offset, void *out, size_t bytes) {
    unsigned n = 0; if(sscanf(name, "track%u.raw", &n) != 1) return;
    const struct kui_game_image_track *t = &image.tracks[n - 1u];
    for(size_t done = 0; done < bytes; done += t->sector_bytes)
        track_sector(t, t->start_lba + (uint32_t)((offset + done) / t->sector_bytes), (uint8_t *)out + done);
}
/* A block of the model card, found from where the model put each file (not
 * from the launch map, which is what this checks). */
static int card_read(void *context, uint32_t lba, uint8_t out[512]) {
    (void)context;
    static uint8_t raw[2352]; uint32_t first = 1000u;
    uint32_t cluster = lba - launch_volume.start - 50u + 2u; /* database 50, one block a cluster */
    for(unsigned i = 0; i < image.count; ++i) {
        const struct kui_game_image_track *t = &image.tracks[i];
        uint32_t blocks = (uint32_t)((t->file_bytes + 511u) / 512u);
        if(cluster >= first && cluster - first < blocks) {
            uint64_t at = (uint64_t)(cluster - first) * 512u;
            for(unsigned done = 0; done < 512u;) {
                uint32_t in = (uint32_t)(at % t->sector_bytes), n = t->sector_bytes - in;
                if(n > 512u - done) n = 512u - done;
                track_sector(t, t->start_lba + (uint32_t)(at / t->sector_bytes), raw);
                memcpy(out + done, raw + in, n); done += n; at += n;
            }
            return 0;
        }
        first += blocks + 2u;
    }
    return -1;
}
static enum kui_runtime_result audit_runtime(const char *path, struct kui_runtime_image *out) {
    if(strcmp(path, KUI_GAMES_RETAIL_CE_PACKAGE)) return KUI_RUNTIME_IO;
    out->data = malloc(module_now->bytes); CHECK(out->data); memcpy(out->data, module_now->data, module_now->bytes);
    out->info = (struct kui_runtime_info){.payload_bytes = (uint32_t)module_now->bytes, .memory_bytes = (uint32_t)module_now->bytes,
        .crc32 = kui_crc32(0, module_now->data, module_now->bytes)};
    return KUI_RUNTIME_OK;
}
/* The fixture's metadata hook answers from here: the real parser's result. */
static enum kui_game_metadata_io_result parse_sector(void *context, uint32_t lba, uint8_t out[2048]) {
    (void)context; disc_sector(lba, out); return KUI_GAME_METADATA_IO_OK;
}
static bool parse_range(void *context, uint32_t lba, uint32_t count) {
    (void)context;
    for(unsigned i = 0; i < image.count; ++i) {
        const struct kui_game_image_track *t = &image.tracks[i];
        if(t->control && lba >= t->start_lba && lba + count <= t->end_lba) return true;
    }
    return false;
}
struct result {
    char why[200];
    uint32_t slots, map_slots;
    struct audit_stage stage;
    struct boot2 *cpu;
    char wrote[400];
};
static bool range_written(uint32_t begin, uint32_t end) {
    return memchr(written + (begin - 0x8c000000u), 1, end - begin) != NULL;
}
/* true: the disc reaches Windows CE's entry with the relay's conditions met. */
static bool audit(const struct module *module, struct result *out) {
    static struct boot2 cpu;
    memset(out, 0, sizeof(*out)); out->cpu = &cpu; memset(&cpu, 0, sizeof(cpu));
    module_now = module; last_log[0] = 0;
#define REFUSE(...) do { snprintf(out->why, sizeof(out->why), __VA_ARGS__); return false; } while(0)
    const struct kui_game_metadata_ops ops = {&disc, parse_sector, parse_range};
    enum kui_game_metadata_status status = audit_metadata_read(&ops, disc.session, &metadata);
    if(status != KUI_GAME_METADATA_OK) REFUSE("metadata: %s", kui_game_metadata_status_text(status));
    if(metadata.boot_lba != disc.boot_lba || metadata.boot_bytes != disc.kernel_bytes) REFUSE("metadata: another boot file");
    struct kui_runtime_image prepared;
    if(!kui_games_retail_prepare_reader("/Games/ARMADA/ARMADA.gdi", KUI_GAMES_RETAIL_CE_PROBE | KUI_RETAIL_READER_ASYNC,
            &prepared, audit_log, launch_cancel)) REFUSE("preparation: %.180s", last_log);
    CHECK(!launch.connected && !launch.mounted && launch.opens == launch.closes);
    uint8_t *payload = prepared.data; CHECK(prepared.info.payload_bytes == module->bytes);
    for(size_t i = 0; i < module->bytes; ++i)
        CHECK((i >= KUI_RETAIL_MAP_OFFSET && i < KUI_RETAIL_MAP_OFFSET + KUI_RETAIL_MAP_BYTES) || payload[i] == module->data[i]);
    out->map_slots = ce_background_map_slots(&prepared);
    memset(ram, 0xa5, RAM_BYTES); memset(written, 0, RAM_BYTES);
    out->stage.read = card_read;
    int admitted = audit_stage_run(payload + KUI_RETAIL_MAP_OFFSET, &out->stage);
    kui_runtime_free(&prepared); CHECK(out->stage.map_bytes == sizeof(struct kui_retail_manifest));
    if(!admitted) REFUSE("stage: %s", out->stage.stop);
    out->slots = out->stage.tracks + out->stage.extents;
    if(out->stage.tracks != image.count || out->slots > out->map_slots) REFUSE("map: %u slots of %u", out->slots, out->map_slots);
    if(out->stage.standard_reader || !out->stage.kernel[3]) REFUSE("stage: NO CE HANDLER TABLE - STANDARD READER");
    /* What the stage put into RAM is the disc's, byte for byte. */
    uint8_t *body = ram + 0x10000u; const uint32_t body_bytes = disc.kernel_bytes - 2048u;
    CHECK(out->stage.exec_bytes == body_bytes && !memcmp(body, disc.kernel + 2048u, body_bytes));
    CHECK(!memcmp(ram + (KUI_CE_LOAD_PREFIX_ADDRESS - 0x8c000000u), disc.kernel, 2048u));
    disc.ip[0xfcu] &= (uint8_t)~0x20u;
    bool same = !memcmp(ram + 0x8000u, disc.ip, KUI_RETAIL_IP_BYTES);
    if(!same) REFUSE("stage: IP.BIN in RAM is not the disc's");
    /* The disc's bootstrap 2, on that RAM, with a blank and a used flash. */
    static uint8_t before[RAM_BYTES]; memcpy(before, ram, RAM_BYTES);
    for(unsigned used = 0; used < 2u; ++used) {
        memcpy(ram, before, RAM_BYTES); memset(&cpu, 0, sizeof(cpu)); memset(cpu.flash, 0xff, sizeof(cpu.flash));
        if(used) for(unsigned part = 2; part < 5u; ++part) {
            uint8_t *head = cpu.flash + b2_part[part][0]; memcpy(head, "KATANA_FLASH____", 16); head[16] = (uint8_t)part; head[17] = 0;
        }
        cpu.ram = ram; cpu.written = written;
        if(!b2_run(&cpu, 0x8ce10000u, 400000000u)) REFUSE("bootstrap 2: %s", cpu.error);
        /* The relay: the stack, the CPU state, the boot file, the reader and
         * the stage it returns to (its code, data and zeroed memory). */
        uint32_t frame = ((cpu.r[15] - 21u * 4u) & 0x1fffffffu) | 0x80000000u;
        if((frame & 3u) || frame < KUI_RETAIL_BOOT2_ADDRESS || frame > KUI_RETAIL_EXEC_ADDRESS - 21u * 4u) REFUSE("relay: UNSUPPORTED BOOT STACK (%08x)", frame);
        if((cpu.vbr != KUI_RETAIL_BOOT_VBR && cpu.vbr != 0x8ce10000u) || !(cpu.sr & 0x40000000u)) REFUSE("relay: UNSUPPORTED BOOT CPU STATE (%08x)", cpu.vbr);
        if(memcmp(body, disc.kernel + 2048u, body_bytes)) REFUSE("relay: BOOTSTRAP ALTERED EXECUTABLE");
        if(range_written(0x8c008300u, KUI_RETAIL_BOOT2_ADDRESS)) REFUSE("relay: BOOTSTRAP ALTERED RESIDENT");
        if(range_written(KUI_RETAIL_CE_STAGE_ADDRESS, KUI_RETAIL_CE_STAGE_ADDRESS + (uint32_t)STAGE_BYTES(module) + 0xc000u)) REFUSE("relay: bootstrap 2 writes into the stage");
        if(cpu.gd_calls) REFUSE("bootstrap 2 calls the disc service %u times", cpu.gd_calls);
    }
    size_t used = 0;
    for(uint32_t a = 0; a < RAM_BYTES;) {
        if(!written[a]) { ++a; continue; }
        uint32_t begin = a, end = a;
        while(a < RAM_BYTES && a - end <= 64u) { if(written[a]) end = a; ++a; }
        used += (size_t)snprintf(out->wrote + used, sizeof(out->wrote) - used, "%s%08x-%08x", used ? " " : "", 0x8c000000u + begin, 0x8c000001u + end);
        if(used >= sizeof(out->wrote)) break;
    }
    return true;
}
static void set_tracks(void) {
    size_t at = (size_t)snprintf(launch.descriptor, sizeof(launch.descriptor), "%u\n", image.count);
    for(unsigned i = 0; i < image.count; ++i) {
        struct kui_game_image_track *t = &image.tracks[i];
        snprintf(t->name, sizeof(t->name), "track%02u.raw", i + 1u);
        t->number = i + 1u; t->sector_mode = t->control ? 1u : 0u; t->data_offset = t->control && t->sector_bytes == 2352u ? 16u : 0u;
        at += (size_t)snprintf(launch.descriptor + at, sizeof(launch.descriptor) - at, "%u %u %u %u %s 0\n",
            t->number, t->start_lba, t->control, t->sector_bytes, t->name);
        CHECK(at < sizeof(launch.descriptor));
    }
}
static void new_launch(void) {
    launch_setup(); launch.variant = true; launch.admit_kernel = false;
    memset(image.tracks, 0, sizeof(image.tracks));
}
static uint8_t *whole(const char *path, size_t *bytes) {
    FILE *file = fopen(path, "rb"); if(!file) { fprintf(stderr, "cannot read %s\n", path); exit(2); }
    CHECK(!fseek(file, 0, SEEK_END)); long size = ftell(file); CHECK(size > 0); CHECK(!fseek(file, 0, SEEK_SET));
    uint8_t *data = malloc((size_t)size); CHECK(data && fread(data, 1, (size_t)size, file) == (size_t)size && !fclose(file));
    *bytes = (size_t)size; return data;
}
static uint32_t file32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static struct module load(const char *path) {
    struct module m = {.path = path}; size_t bytes; uint8_t *file = whole(path, &bytes);
    CHECK(bytes > 64u && !memcmp(file, "KUIRUN1\0", 8) && kui_crc32(0, file, 60) == file32(file + 60));
    m.bytes = file32(file + 16); CHECK(m.bytes == bytes - 64u && kui_crc32(0, file + 64, m.bytes) == file32(file + 32));
    m.data = file + 64; memcpy(m.build, file + 40, 12); return m;
}
static void load_disc(const char *path) {
    new_launch(); free(disc.kernel); memset(&disc, 0, sizeof(disc));
    FILE *file = fopen(path, "r"); char ip[512], kernel[512];
    if(!file || fscanf(file, "%u %u %u %u %16s %511s %511s %95s", &image.count, &disc.session, &disc.boot_lba, &disc.kernel_bytes,
            disc.boot, ip, kernel, disc.label) != 8 || image.count > KUI_GAME_TRACK_MAX) { fprintf(stderr, "bad disc %s\n", path); exit(2); }
    for(unsigned i = 0; i < image.count; ++i) {
        struct kui_game_image_track *t = &image.tracks[i]; unsigned long long bytes; unsigned control, stride;
        CHECK(fscanf(file, "%u %u %u %u %llu", &t->start_lba, &t->end_lba, &control, &stride, &bytes) == 5);
        t->control = (uint8_t)control; t->sector_bytes = stride; t->file_bytes = bytes;
    }
    fclose(file); set_tracks();
    size_t bytes; uint8_t *data = whole(ip, &bytes); CHECK(bytes >= sizeof(disc.ip)); memcpy(disc.ip, data, sizeof(disc.ip)); free(data);
    disc.kernel = whole(kernel, &bytes); CHECK(bytes == disc.kernel_bytes);
}
static void print_result(const struct module *module, bool ok, const struct result *r) {
    printf("{\"disc\":\"%s\",\"module\":\"%s\",\"ok\":%s,\"why\":\"%s\",\"tracks\":%u,\"slots\":%u,\"map\":%u,\"ip_crc32\":\"%08x\","
        "\"kernel\":[\"%08x\",\"%08x\",\"%08x\",\"%08x\"],\"steps\":%llu,\"flash_calls\":%u,\"writes\":\"%s\"}\n", disc.label, module->build,
        ok ? "true" : "false", r->why, image.count, r->slots, r->map_slots, kui_crc32(0, disc.ip, sizeof(disc.ip)), r->stage.kernel[0], r->stage.kernel[1],
        r->stage.kernel[2], r->stage.kernel[3], (unsigned long long)r->cpu->steps, r->cpu->flash_calls, r->wrote);
}
/* A generated disc and module: only the shapes the checks look for. */
static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
enum fault { FAULT_NONE, FAULT_ENTRY, FAULT_PREFIX, FAULT_NATIVE_IP, FAULT_TWO_KERNELS, FAULT_NO_TABLE, FAULT_MAP_FULL, FAULT_BOOT_ALTERS_BODY, FAULT_BOOT_RETURNS, FAULT_BOOT_STACK, FAULT_BOOT_STAGE, FAULT_NO_RECORD, FAULTS };
static void generated(enum fault fault, struct module *module) {
    static const uint16_t dispatch[36] = {0x567a, 0xd000, 0x6163, 0x4109, 0x4101, 0x011e, 0x072a, 0x410b, 0x0009, 0x472a, 0xd700, 0x8800,
        0x8900, 0x8802, 0x8900, 0x70f8, 0x4011, 0x8f00, 0xe301, 0xd100, 0x6212, 0x430d, 0x2238, 0x8f00, 0x223b, 0x2122, 0xd100,
        0x6312, 0x313c, 0x8014, 0x3138, 0x6033, 0x7001, 0xc91f, 0x2102, 0xd100};
    new_launch(); free(disc.kernel); memset(&disc, 0, sizeof(disc));
    strcpy(disc.label, "generated"); strcpy(disc.boot, "0WINCEOS.BIN"); disc.session = 45000u; disc.boot_lba = 45100u; disc.kernel_bytes = 2048u + 5000u;
    disc.kernel = calloc(1, disc.kernel_bytes); CHECK(disc.kernel);
    put32(disc.kernel + 0x10, 1); put32(disc.kernel + 0x14, 0x0c010000u); put32(disc.kernel + 0x18, fault == FAULT_PREFIX ? 4096u : 2048u);
    put32(disc.kernel + 0x1c, 5000u); put32(disc.kernel + 0x20, fault == FAULT_ENTRY ? 0x0c010010u : 0x0c010000u);
    for(unsigned copy = 0; copy < (fault == FAULT_TWO_KERNELS ? 2u : 1u); ++copy) {
        uint8_t *code = disc.kernel + 2048u + 0x400u + copy * 0x400u; const uint32_t value[4] = {0x8c100404u, 0x8c100500u, 0x8c100600u, 0x8c1004c8u};
        for(unsigned i = 0; i < 36u; ++i) put16(code + 2u * i, dispatch[i]);
        /* The literals: instructions 1 (table), 19, 26 and 35, all at 4-byte marks from the code. */
        const unsigned at[4] = {19, 26, 35, 1}; const uint32_t base = 0x8c010400u + copy * 0x400u;
        for(unsigned i = 0; i < 4u; ++i) {
            uint32_t pc = base + 2u * at[i], pool = base + 0x100u + 4u * i;
            put16(code + 2u * at[i], dispatch[at[i]] | ((pool - ((pc & ~3u) + 4u)) / 4u));
            put32(code + 0x100u + 4u * i, value[i] + (fault == FAULT_NO_TABLE && i == 3u ? 4u : 0u));
        }
    }
    memset(disc.ip, ' ', 256); memcpy(disc.ip, "SEGA SEGAKATANA SEGA ENTERPRISES", 32); memcpy(disc.ip + 32, "0000 GD-ROM1/1  ", 16);
    memcpy(disc.ip + 48, "JUE     ", 8); memcpy(disc.ip + 56, fault == FAULT_NATIVE_IP ? "0799A10 " : "0799A11 ", 8); memcpy(disc.ip + 64, "T00000   V1.000", 15); memcpy(disc.ip + 96, "0WINCEOS.BIN", 12);
    /* Bootstrap 2: a word stored somewhere, the entry and the stack, a jump. */
    uint8_t *boot = disc.ip + 0x6000u; const uint16_t code[7] = {0xd103, 0x2112, 0xd203, 0xdf04, 0x0009, 0x422b, 0x0009};
    for(unsigned i = 0; i < 7u; ++i) put16(boot + 2u * i, code[i]);
    put32(boot + 0x10u, fault == FAULT_BOOT_ALTERS_BODY ? 0x8c010100u : fault == FAULT_BOOT_STAGE ? KUI_RETAIL_CE_STAGE_ADDRESS + 0x100u : 0x8c00ff00u);
    put32(boot + 0x14u, fault == FAULT_BOOT_RETURNS ? 0x8ffffff0u : 0xac010000u);
    put32(boot + 0x18u, fault == FAULT_BOOT_STACK ? 0x8c100000u : 0x8c00f400u);
    image.count = fault == FAULT_MAP_FULL ? 95u : 5u; /* an audio track takes one slot, a data track two */
    const uint32_t spare = 549150u - 95u * 700u;
    for(unsigned i = 0; i < image.count; ++i) {
        struct kui_game_image_track *t = &image.tracks[i];
        t->control = i == 1u || i > 2u ? 0u : 4u; t->sector_bytes = 2352u;
        t->start_lba = i == 0 ? 0u : i == 1u ? 756u : i == 2u ? 45000u : spare + 700u * i; t->end_lba = i == 0 ? 600u : i == 1u ? 1200u : t->start_lba + 600u;
        t->file_bytes = (uint64_t)(t->end_lba - t->start_lba) * 2352u;
    }
    set_tracks();
    static uint8_t data[KUI_RETAIL_STAGE_BLOB_OFFSET + 4096u]; memset(data, 0, sizeof(data));
    uint8_t *h = data + KUI_RETAIL_HEADER_OFFSET; memcpy(h, KUI_RETAIL_CE_PACKAGE_MAGIC, 8);
    const uint32_t words[] = {KUI_RETAIL_PACKAGE_VERSION, KUI_RETAIL_HEADER_BYTES, KUI_RETAIL_MAP_OFFSET, KUI_RETAIL_IMAGE_WIRE_BYTES,
        KUI_RETAIL_CE_STAGE_ADDRESS, 4096u, KUI_RETAIL_CE_STAGE_ADDRESS, KUI_RETAIL_EXEC_ADDRESS, KUI_RETAIL_EXEC_MAX_BYTES, KUI_RETAIL_STAGE_STACK,
        KUI_RETAIL_STAGE_BLOB_OFFSET, KUI_RETAIL_LEGACY_RESIDENT_ADDRESS, KUI_RETAIL_LEGACY_STANDARD_LIMIT, 0u};
    for(unsigned i = 0; i < sizeof(words) / sizeof(*words); ++i) put32(h + 8u + 4u * i, words[i]);
    if(fault != FAULT_NO_RECORD) { memcpy(data + KUI_CE_MAP_RECORD_OFFSET, "KUICEM01", 8); put32(data + KUI_CE_MAP_RECORD_OFFSET + 8u, 1u); put32(data + KUI_CE_MAP_RECORD_OFFSET + 12u, KUI_RETAIL_CE_MAP_SLOTS); }
    *module = (struct module){.path = "generated", .data = data, .bytes = sizeof(data), .build = "generated"};
}
int main(int argc, char **argv) {
    ram = mmap((void *)(uintptr_t)0x8c000000u, RAM_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    CHECK(ram == (void *)(uintptr_t)0x8c000000u);
    written = calloc(1, RAM_BYTES); CHECK(written);
    fixture_runtime_source = audit_runtime; fixture_sector_source = audit_sectors;
    static struct result result;
    if(argc == 2 && !strcmp(argv[1], "--self-test")) {
        static const char *const expect[FAULTS] = {"", "stage: CE ENTRY IS NOT THE BODY START", "stage: CE LOAD PLAN REJECTED", "preparation: ",
            "stage: NO CE HANDLER TABLE", "stage: NO CE HANDLER TABLE", "preparation: ", "relay: BOOTSTRAP ALTERED EXECUTABLE", "bootstrap 2: bootstrap 2 returned",
            "relay: UNSUPPORTED BOOT STACK", "relay: bootstrap 2 writes into the stage", ""};
        for(unsigned fault = 0; fault < FAULTS; ++fault) {
            struct module module; generated((enum fault)fault, &module);
            bool ok = audit(&module, &result);
            CHECK(result.map_slots == (fault == FAULT_NO_RECORD ? 64u : ok ? 96u : result.map_slots));
            if(ok != !expect[fault][0] || strncmp(result.why, expect[fault], strlen(expect[fault]))) {
                fprintf(stderr, "fault %u: %s\n", fault, ok ? "admitted" : result.why); return 1;
            }
        }
        printf("PASS a generated Windows CE disc reaches its entry; %u faults are refused where the console refuses them\n", FAULTS - 2u);
        return 0;
    }
    if(argc < 4 || strcmp(argv[1], "--discs")) { fprintf(stderr, "usage: %s --self-test | --discs LIST MODULE...\n", argv[0]); return 2; }
    int bad = 0; char line[512];
    for(int i = 3; i < argc; ++i) {
        struct module module = load(argv[i]);
        FILE *list = fopen(argv[2], "r"); CHECK(list);
        while(fscanf(list, "%511s", line) == 1) {
            load_disc(line); bool ok = audit(&module, &result); print_result(&module, ok, &result); fflush(stdout); bad += !ok;
        }
        fclose(list);
    }
    fprintf(stderr, "%u checks, %d refused\n", checks, bad);
    return 0;
}
