/* SPDX-License-Identifier: GPL-3.0-only */
/* The K-UI folder on the disc (docs/boot-disc-plan.md 2.9): packs made by
 * tools/pack_boot_disc.py through the console's reader (src/bootdisc/pack.c),
 * and the compare and install code (folder.c) on a real FAT32 or exFAT
 * image in memory, cut off after every single sector it writes.
 * Usage: test_boot5_folder IMAGE PACK-A PACK-B   (two versions of one tree) */
#define _POSIX_C_SOURCE 200809L
#include "../src/bootdisc/folder.h"
#include "kui/media.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *disk;
static uint32_t disk_blocks;
static uint64_t written, cut_at;        /* sectors; 0: never */
static struct undo { uint32_t block; uint8_t data[512]; } *undo;
static size_t undone, undo_room;
static bool recording;

static uint64_t blocks(void *ctx) { (void)ctx; return disk_blocks; }
static int read_blocks(void *ctx, uint32_t block, size_t count, uint8_t *data) {
    (void)ctx;
    assert(block < disk_blocks && count <= disk_blocks - block);
    if(cut_at && written >= cut_at) return -1;
    memcpy(data, disk + (size_t)block * 512u, count * 512u);
    return 0;
}
static int write_blocks(void *ctx, uint32_t block, size_t count, const uint8_t *data) {
    (void)ctx;
    assert(block < disk_blocks && count <= disk_blocks - block);
    for(size_t i = 0; i < count; i++) {
        if(cut_at && written >= cut_at) return -1;
        if(recording) {
            if(undone == undo_room) assert((undo = realloc(undo, (undo_room = undo_room * 2u + 1024u) * sizeof(*undo))));
            undo[undone].block = block + (uint32_t)i;
            memcpy(undo[undone++].data, disk + ((size_t)block + i) * 512u, 512u);
        }
        memcpy(disk + ((size_t)block + i) * 512u, data + i * 512u, 512u);
        written++;
    }
    return 0;
}
static int sync_blocks(void *ctx) { (void)ctx; return 0; }
static const struct kui_media_ops writer = {NULL, blocks, read_blocks, write_blocks, sync_blocks};
static void rewind_disk(void) {
    while(undone) { undone--; memcpy(disk + (size_t)undo[undone].block * 512u, undo[undone].data, 512u); }
}
uint32_t kui_clock_fattime(void) { return ((2026u - 1980u) << 25) | (12u << 21) | (27u << 16); }

static char log_text[65536];
static void test_log(const char *format, ...) {
    size_t used = strlen(log_text);
    va_list args;
    va_start(args, format);
    vsnprintf(log_text + used, sizeof(log_text) - used, format, args);
    va_end(args);
    strncat(log_text, "\n", sizeof(log_text) - strlen(log_text) - 1);
}
static unsigned stop_after, steps;
static bool stopped(void) { return stop_after && steps >= stop_after; }
static enum kui_folder_step last_step;
static void progress(enum kui_folder_step what, unsigned index, unsigned count, const char *path) {
    assert(index <= count && path);
    last_step = what;
    steps++;
}

/* A disc in memory: two copies, each with a list of bad sectors. */
struct image { uint8_t *data; uint32_t bytes; };
static struct image image_a, image_b;
static uint32_t bad_sector[2], wrong_sector[2];     /* 0: none */
static unsigned longest, commands;
static bool disc_read(void *ctx, unsigned copy, uint32_t sector, unsigned sectors, void *out) {
    const struct image *from = ctx;
    assert(copy < 2 && sectors && sectors <= KUI_PACK_RUN && !((uintptr_t)out % 32u));
    assert((uint64_t)(sector + sectors) * KUI_PACK_SECTOR <= from->bytes);
    commands++;
    if(bad_sector[copy] && bad_sector[copy] >= sector && bad_sector[copy] < sector + sectors) return false;
    memcpy(out, from->data + (size_t)sector * KUI_PACK_SECTOR, sectors * KUI_PACK_SECTOR);
    if(wrong_sector[copy] >= sector && wrong_sector[copy] < sector + sectors && wrong_sector[copy])
        ((uint8_t *)out)[(wrong_sector[copy] - sector) * KUI_PACK_SECTOR + 1u] ^= 1u;
    if(sectors > longest) longest = sectors;
    return true;
}
static struct image load(const char *path) {
    FILE *in = fopen(path, "rb");
    assert(in && !fseek(in, 0, SEEK_END));
    struct image out = {.bytes = (uint32_t)ftell(in)};
    assert(!fseek(in, 0, SEEK_SET) && (out.data = malloc(out.bytes)) && fread(out.data, 1, out.bytes, in) == out.bytes);
    fclose(in);
    return out;
}

static struct kui_pack a, b;
static struct kui_folder folder;
static FATFS fs;
static unsigned fs_type;
static uint8_t work[65536] __attribute__((aligned(32)));
static void mount(void) {
    memset(&fs, 0, sizeof(fs));
    kui_media_set(&writer);
    assert(f_mount(&fs, "0:", 1) == FR_OK);
    fs_type = fs.fs_type;
}
static void unmount(void) { (void)f_mount(NULL, "0:", 0); kui_media_set(NULL); }
static const char *run(struct kui_pack *pack, const char *target, bool install) {
    folder = (struct kui_folder){.pack = pack, .target = target, .log = test_log, .cancelled = stopped,
        .progress = progress, .buffer = work, .buffer_bytes = sizeof(work)};
    log_text[0] = 0;
    steps = 0;
    pack->window_have = 0;
    mount();
    const char *problem = kui_folder_compare(&folder);
    if(!problem && install) problem = kui_folder_install(&folder);
    unmount();
    return problem;
}
#define GOOD(call) do { const char *p_ = (call); if(p_) { fprintf(stderr, "%s:%d: %s\n%s", __FILE__, __LINE__, p_, log_text); abort(); } } while(0)
static bool says(const char *problem, const char *words) { return problem && !strcmp(problem, words); }

/* A card file against a pack's copy of it. */
static bool same_file(const char *path, const struct image *from, const struct kui_pack *pack, const char *name) {
    const struct kui_pack_entry *e = kui_pack_find(pack, name);
    static uint8_t block[4096];
    FIL file;
    if(!e || f_open(&file, path, FA_READ) != FR_OK) return false;
    bool same = f_size(&file) == e->bytes;
    for(uint32_t at = 0; same && at < e->bytes;) {
        UINT got = 0;
        same = f_read(&file, block, sizeof(block), &got) == FR_OK && got && !memcmp(block, from->data + e->offset + at, got);
        at += got;
    }
    (void)f_close(&file);
    return same;
}
static bool all_there(const char *target, const struct image *from, const struct kui_pack *pack) {
    char path[160];
    for(unsigned i = 0; i < pack->info.files; i++) {
        snprintf(path, sizeof(path), "0:/%s/%s", target, pack->entries[i].path);
        if(!same_file(path, from, pack, pack->entries[i].path)) return false;
    }
    return true;
}
static void put_file(const char *path, const void *data, UINT bytes) {
    FIL file;
    UINT done;
    assert(f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE) == FR_OK && f_write(&file, data, bytes, &done) == FR_OK &&
        done == bytes && f_close(&file) == FR_OK);
}
static bool absent(const char *path) { FILINFO info; FRESULT r = f_stat(path, &info); return r == FR_NO_FILE || r == FR_NO_PATH; }
static const char *const mine[] = {"0:/KUI/apps/games/settings.bin", "0:/KUI/recovery.kui", "0:/KUI/bootdisc.kui", "0:/KUI/banks.bin"};
static bool mine_whole(void) {
    for(unsigned i = 0; i < 4; i++) {
        FIL file;
        char text[64] = "";
        UINT got = 0;
        if(f_open(&file, mine[i], FA_READ) != FR_OK || f_read(&file, text, sizeof(text), &got) != FR_OK) return false;
        (void)f_close(&file);
        if(got != strlen(mine[i]) || memcmp(text, mine[i], got)) return false;
    }
    return true;
}

static void reader_tests(void) {
    assert(!kui_pack_open(&a, disc_read, NULL, &image_a, 2, image_a.bytes));
    assert(!kui_pack_open(&b, disc_read, NULL, &image_b, 2, 0));
    assert(!strcmp(a.info.build, "aaaaaaaaaaaa") && !strcmp(b.info.build, "bbbbbbbbbbbb") && a.info.files == b.info.files);
    assert(!strcmp(a.info.made, "27 Dec 2026 01:02 CST"));
    assert(!strcmp(a.entries[0].path, "tools.kui") && !strcmp(a.entries[1].path, "runtime.kui"));
    assert(kui_pack_find(&a, "boot.kui")->offset == kui_pack_find(&a, "runtime.kui")->offset && !kui_pack_find(&a, "boot"));
    /* The list: each damaged first copy is made good by the second; both
     * damaged, a later kind and a pack cut short are refused. */
    struct kui_pack probe;
    struct image cut = image_a;
    bad_sector[0] = 0; wrong_sector[0] = 1;             /* the table's second sector */
    assert(!kui_pack_open(&probe, disc_read, NULL, &image_a, 2, 0)); kui_pack_close(&probe);
    wrong_sector[1] = 1;
    assert(says(kui_pack_open(&probe, disc_read, NULL, &image_a, 2, 0), "its list is damaged"));
    wrong_sector[0] = wrong_sector[1] = 0;
    assert(says(kui_pack_open(&probe, disc_read, NULL, &cut, 1, image_a.bytes - 2048u), "its list is damaged"));
    /* Every byte of the head, and of the first sector of the table. */
    for(unsigned at = 0; at < 2048u; at++) {
        image_a.data[at] ^= 0x01u;
        assert(kui_pack_open(&probe, disc_read, NULL, &image_a, 2, 0));
        image_a.data[at] ^= 0x01u;
    }
    struct image zero = {calloc(1, 65536), 65536};
    assert(says(kui_pack_open(&probe, disc_read, NULL, &zero, 2, 0), "no K-UI folder"));
    free(zero.data);
    /* Every file, from both copies, without and with the long runs. */
    for(unsigned pass = 0; pass < 2; pass++) {
        uint64_t bytes = 0;
        folder = (struct kui_folder){.pack = &a, .log = test_log, .cancelled = stopped, .progress = progress,
            .buffer = work, .buffer_bytes = sizeof(work)};
        commands = longest = 0;
        uint64_t expected = 0;
        for(unsigned i = 0; i < a.info.files; i++) if(strcmp(a.entries[i].path, "boot.kui")) expected += 2u * a.entries[i].bytes;
        assert(!kui_folder_check_pack(&folder, &bytes) && bytes == expected);
        assert(pass ? longest == KUI_PACK_RUN : longest == 5u);
        if(!pass) assert(kui_pack_window(&a, 131072) && kui_pack_window(&b, 131072));
    }
    const struct kui_pack_entry *e = &a.entries[a.info.files - 1];
    uint64_t bytes;
    wrong_sector[1] = e->offset / 2048u;
    bad_sector[0] = a.entries[0].offset / 2048u + 1u;
    a.window_have = 0;
    assert(kui_folder_check_pack(&folder, &bytes) == 2u);
    wrong_sector[1] = bad_sector[0] = 0;
    a.window_have = 0;
    puts("PASS pack: the PC's list read back, any damaged byte of the head or list refused, the second copy makes good");
}

static size_t boot_sector(void) { return (size_t)fs.volbase; }
static void install_tests(void) {
    /* The owner's own files, which nothing may touch. */
    mount();
    assert(f_mkdir("0:/KUI") == FR_OK && f_mkdir("0:/KUI/apps") == FR_OK && f_mkdir("0:/KUI/apps/games") == FR_OK);
    for(unsigned i = 0; i < 4; i++) put_file(mine[i], mine[i], (UINT)strlen(mine[i]));
    unmount();
    /* An empty card. */
    uint64_t before = written;
    GOOD(run(&a, "KUI", false));
    assert(written == before);          /* Compare writes nothing */
    assert(folder.count[KUI_FOLDER_MISSING] == a.info.files && folder.offer == KUI_FOLDER_PUT && !folder.card_build[0]);
    /* Stopped at each place of the first two passes: K-UI still absent. */
    recording = true;
    for(unsigned n = a.info.files + 2u; n < 3u * a.info.files + 1u; n++) {
        stop_after = n;
        assert(says(run(&a, "KUI", true), "Stopped"));
        stop_after = 0;
        mount(); assert(absent("0:/KUI/runtime.kui") && absent("0:/KUI/boot.kui") && absent("0:/KUI/tools.kui") && absent("0:/KUI/from-disc")); unmount();
        rewind_disk();
    }
    recording = false;
    GOOD(run(&a, "KUI", true));
    assert(folder.count[KUI_FOLDER_SAME] == a.info.files && !folder.replaced && !strcmp(folder.card_build, "aaaaaaaaaaaa"));
    mount(); assert(all_there("KUI", &image_a, &a) && mine_whole() && absent("0:/KUI/from-disc") && absent("0:/KUI/replaced-01")); unmount();
    GOOD(run(&a, "KUI", false));
    assert(folder.count[KUI_FOLDER_SAME] == a.info.files && folder.offer == KUI_FOLDER_NONE);
    puts("PASS empty card: compared without a write, stopped anywhere without a trace, then every file in place");

    /* The same version: one file missing, one damaged, one cut to nothing,
     * and one plain file that only differs and is left alone. */
    recording = true;
    mount();
    assert(f_unlink("0:/KUI/apps/music/song.ogg") == FR_OK);
    put_file("0:/KUI/apps/games/one.kui", "damaged", 7);
    put_file("0:/KUI/apps/games/two.kui", "", 0);
    put_file("0:/KUI/assets/theme.bin", "my own", 6);
    unmount();
    GOOD(run(&a, "KUI", true));
    assert(folder.count[KUI_FOLDER_SAME] == a.info.files - 1u && folder.count[KUI_FOLDER_OTHER] == 1u && folder.replaced == 1u);
    mount();
    assert(same_file("0:/KUI/apps/games/one.kui", &image_a, &a, "apps/games/one.kui") && !absent("0:/KUI/replaced-01/apps/games/one.kui") &&
        same_file("0:/KUI/apps/games/two.kui", &image_a, &a, "apps/games/two.kui") && absent("0:/KUI/replaced-01/assets/theme.bin") &&
        same_file("0:/KUI/apps/music/song.ogg", &image_a, &a, "apps/music/song.ogg") && mine_whole());
    unmount();
    GOOD(run(&a, "KUI", false));
    assert(folder.offer == KUI_FOLDER_NONE && folder.count[KUI_FOLDER_OTHER] == 1u);
    rewind_disk();
    /* K-UI's own two files: which offer each state gets. */
    static const struct { const char *runtime, *boot; enum kui_folder_offer offer; } states[] = {
        {"a", "a", KUI_FOLDER_NONE}, {"a", "", KUI_FOLDER_REPAIR}, {"", "a", KUI_FOLDER_REPAIR}, {"x", "a", KUI_FOLDER_REPAIR},
        {"a", "x", KUI_FOLDER_REPAIR}, {"", "", KUI_FOLDER_PUT}, {"x", "x", KUI_FOLDER_REPLACE}, {"x", "", KUI_FOLDER_REPLACE},
        {"b", "b", KUI_FOLDER_REPLACE}, {"b", "a", KUI_FOLDER_REPLACE}, {"a", "b", KUI_FOLDER_REPLACE}, {"b", "x", KUI_FOLDER_REPLACE},
        {"b", "", KUI_FOLDER_REPLACE}};
    for(unsigned i = 0; i < sizeof(states) / sizeof(states[0]); i++) {
        mount();
        for(unsigned n = 0; n < 2; n++) {
            const char *path = n ? "0:/KUI/boot.kui" : "0:/KUI/runtime.kui", *what = n ? states[i].boot : states[i].runtime;
            const struct kui_pack_entry *e = kui_pack_find(*what == 'b' ? &b : &a, "runtime.kui");
            assert(f_unlink(path) == FR_OK);
            if(*what == 'x') image_a.data[e->offset + 500u] ^= 1u;
            if(*what) put_file(path, (*what == 'b' ? &image_b : &image_a)->data + e->offset, e->bytes);
            if(*what == 'x') image_a.data[e->offset + 500u] ^= 1u;
        }
        unmount();
        GOOD(run(&a, "KUI", false));
        if(folder.offer != states[i].offer) { fprintf(stderr, "state %u: offer %d\n%s", i, folder.offer, log_text); abort(); }
        if(folder.offer != KUI_FOLDER_NONE) {
            GOOD(run(&a, "KUI", true));
            mount(); assert(all_there("KUI", &image_a, &a)); unmount();
        }
        rewind_disk();
    }
    puts("PASS same version: only the missing and damaged files are written; thirteen states of K-UI's two files");

    /* Another version: every differing file moves aside, whole. */
    GOOD(run(&b, "KUI", true));
    assert(folder.replaced == 1u && folder.count[KUI_FOLDER_SAME] == b.info.files);
    mount();
    assert(all_there("KUI", &image_b, &b) && mine_whole() && same_file("0:/KUI/replaced-01/runtime.kui", &image_a, &a, "runtime.kui") &&
        same_file("0:/KUI/replaced-01/boot.kui", &image_a, &a, "boot.kui") && absent("0:/KUI/replaced-01/assets/theme.bin"));
    unmount();
    GOOD(run(&a, "KUI", true));
    assert(folder.replaced == 2u);
    mount(); assert(same_file("0:/KUI/replaced-02/runtime.kui", &image_b, &b, "runtime.kui")); unmount();
    rewind_disk();

    /* A bad place on the disc: the second copy; both bad: nothing changed. */
    const uint32_t place = kui_pack_find(&b, "apps/games/one.kui")->offset / 2048u;
    bad_sector[0] = place;
    GOOD(run(&b, "KUI", true));
    assert(b.second == 1u);
    mount(); assert(all_there("KUI", &image_b, &b)); unmount();
    rewind_disk();
    bad_sector[0] = 0; wrong_sector[0] = place; bad_sector[1] = place;
    assert(says(run(&b, "KUI", true), "the disc could not be read"));
    bad_sector[1] = wrong_sector[0] = 0;
    mount(); assert(all_there("KUI", &image_a, &a) && mine_whole()); unmount();
    rewind_disk();
    /* Another card since the compare: refused before a byte is written. */
    GOOD(run(&b, "KUI", false));
    before = written;
    disk[boot_sector() * 512u + 100u] ^= 0x55u;
    mount(); assert(says(kui_folder_install(&folder), "another card is in the slot: compare again") && written == before); unmount();
    disk[boot_sector() * 512u + 100u] ^= 0x55u;
    /* Too little room. */
    mount();
    {
        FIL file;
        FATFS *mounted;
        DWORD clusters;
        assert(f_getfree("0:", &clusters, &mounted) == FR_OK);
        FSIZE_t fill = (FSIZE_t)clusters * mounted->csize * 512u - 1000u * 1024u;
        assert(f_open(&file, "0:/big", FA_CREATE_ALWAYS | FA_WRITE) == FR_OK && f_expand(&file, fill, 1) == FR_OK && f_close(&file) == FR_OK);
    }
    unmount();
    before = written;
    assert(says(run(&b, "KUI", true), "not enough room on the card") && folder.need > folder.room && written == before);
    rewind_disk();
    puts("PASS another version: old files kept whole in replaced-NN; bad disc places; too little room writes nothing");

    /* The power goes after every single sector written. */
    before = written;
    GOOD(run(&b, "KUI", true));
    uint64_t total = written - before;
    rewind_disk();
    unsigned swapping = 0, half = 0, again = 0;
    for(uint64_t n = 1; n <= total; n++) {
        written = 0;
        cut_at = n;
        const char *problem = run(&b, "KUI", true);
        assert(problem || n == total);
        const bool swapped = last_step == KUI_FOLDER_SWAP;
        swapping += swapped;
        cut_at = 0;
        mount();
        bool old_runtime = same_file("0:/KUI/runtime.kui", &image_a, &a, "runtime.kui"), old_boot = same_file("0:/KUI/boot.kui", &image_a, &a, "boot.kui");
        bool new_runtime = same_file("0:/KUI/runtime.kui", &image_b, &b, "runtime.kui"), new_boot = same_file("0:/KUI/boot.kui", &image_b, &b, "boot.kui");
        if(!(old_runtime || old_boot || new_runtime || new_boot) || (last_step != KUI_FOLDER_SWAP && !all_there("KUI", &image_a, &a))) {
            fprintf(stderr, "cut after %lu of %lu sectors: K-UI is not whole\n", (unsigned long)n, (unsigned long)total);
            abort();
        }
        unmount();
        problem = run(&b, "KUI", false);
        if(problem && fs_type == FS_EXFAT && last_step == KUI_FOLDER_COMPARE && !strncmp(problem, "a folder on the card is damaged", 31)) {
            /* exFAT, cut in the middle of a folder entry that lies across
             * two sectors: K-UI is whole (above), the second run says so. */
            half++;
            rewind_disk();
            continue;
        }
        GOOD(problem);
        if(folder.offer != KUI_FOLDER_NONE) GOOD(run(&b, "KUI", true));
        mount();
        if(!all_there("KUI", &image_b, &b) || !mine_whole()) {
            fprintf(stderr, "cut after %lu of %lu sectors: not whole after the second run\n%s", (unsigned long)n, (unsigned long)total, log_text);
            abort();
        }
        unmount();
        /* A leftover work folder can name the same place as a file of K-UI:
         * the next install, stopped before the first file moves, must not
         * have touched K-UI. */
        if(!swapped) { rewind_disk(); continue; }
        stop_after = 2u * a.info.files + 1u;
        assert(says(run(&a, "KUI", true), "Stopped"));
        stop_after = 0;
        mount();
        if(!all_there("KUI", &image_b, &b) || !mine_whole()) {
            fprintf(stderr, "cut after %lu: a later install that was stopped damaged K-UI\n%s", (unsigned long)n, log_text);
            abort();
        }
        unmount();
        again++;
        rewind_disk();
    }
    printf("PASS power cut: after each of %lu sectors, %u of them while files change places, K-UI is whole and a second run finishes, except\n"
        "     after %u of them: half a folder entry, and the second run asks for a check of the card\n",
        (unsigned long)total, swapping, half);
    printf("PASS leftover work folders: after %u cuts a later install, stopped while copying, left K-UI whole\n", again);
    assert(again);
    assert(half <= swapping / 20u && (fs_type == FS_EXFAT || !half));

    /* The rehearsal folder. */
    assert(says(run(&a, "KUI", false), NULL) || !folder.offer);
    mount(); assert(says(kui_folder_spoil(&folder), "only the test folder is spoiled")); unmount();
    GOOD(run(&a, "KUITEST", true));
    mount(); GOOD(kui_folder_spoil(&folder)); unmount();
    GOOD(run(&a, "KUITEST", false));
    assert(folder.offer == KUI_FOLDER_REPAIR && folder.count[KUI_FOLDER_MISSING] == 1u && folder.count[KUI_FOLDER_DAMAGED] == 1u);
    GOOD(run(&a, "KUITEST", true));
    mount(); GOOD(kui_folder_spoil(&folder)); unmount();        /* and once more */
    GOOD(run(&a, "KUITEST", true));
    mount(); assert(all_there("KUITEST", &image_a, &a) && all_there("KUI", &image_a, &a) && mine_whole()); unmount();
    rewind_disk();
    puts("PASS test folder: spoiled twice, repaired twice, KUI untouched");
}

int main(int argc, char **argv) {
    assert(argc == 4);
    struct image card = load(argv[1]);
    disk = card.data;
    disk_blocks = card.bytes / 512u;
    image_a = load(argv[2]);
    image_b = load(argv[3]);
    reader_tests();
    install_tests();
    kui_pack_close(&a);
    kui_pack_close(&b);
    free(disk); free(image_a.data); free(image_b.data); free(undo);
    return 0;
}
