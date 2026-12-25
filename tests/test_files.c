/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/files.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void paths(void) {
    static const char *const good[] = {"/", "/Games", "/Games/Crazy Taxi/disc.gdi", "/KUI/covers/User Art.png",
        "/caf\xc3\xa9", "/a b/c.d.e"};
    static const char *const bad[] = {"", "Games", "//", "/Games/", "/Games//x", "/./x", "/../x", "/a/..",
        "/con", "/x/aux.txt", "/trailing.", "/trailing ", "/a:b", "/a\\b", "/tab\tname", "/bad\xc3"};
    for(size_t i = 0; i < sizeof(good) / sizeof(good[0]); ++i) assert(kui_files_path_valid(good[i]));
    for(size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) assert(!kui_files_path_valid(bad[i]));
    assert(!kui_files_path_valid(NULL));
    char longest[KUI_FILES_PATH_CAP + 8];
    memset(longest, 0, sizeof(longest));
    longest[0] = '/';
    for(size_t at = 1; at < KUI_FILES_PATH_CAP - 1u; ++at) longest[at] = at % 100u ? 'x' : '/';
    assert(kui_files_path_valid(longest) && strlen(longest) == KUI_FILES_PATH_CAP - 1u);
    longest[KUI_FILES_PATH_CAP - 1u] = 'y';
    assert(!kui_files_path_valid(longest));
    char name[KUI_FILES_NAME_CAP + 1];
    memset(name, 'n', sizeof(name) - 1u); name[sizeof(name) - 1u] = 0;
    char path[KUI_FILES_NAME_CAP + 4];
    snprintf(path, sizeof(path), "/%s", name);
    assert(!kui_files_path_valid(path));
    path[KUI_FILES_NAME_CAP] = 0; /* 127 letters: the longest name */
    assert(kui_files_path_valid(path));

    char out[KUI_FILES_PATH_CAP];
    assert(kui_files_join(out, "/", "Games") && !strcmp(out, "/Games"));
    assert(kui_files_join(out, "/Games", "Crazy Taxi") && !strcmp(out, "/Games/Crazy Taxi"));
    assert(!kui_files_join(out, "/Games", "a/b") && !out[0]);
    assert(!kui_files_join(out, "/Games", "..") && !kui_files_join(out, "/Games", "") && !kui_files_join(out, "Games", "x"));
    longest[KUI_FILES_PATH_CAP - 1u] = 0;
    assert(!kui_files_join(out, longest, "more") && !out[0]);
    assert(kui_files_parent(out, "/Games/Crazy Taxi") && !strcmp(out, "/Games"));
    assert(kui_files_parent(out, "/Games") && !strcmp(out, "/"));
    assert(kui_files_parent(out, "/") && !strcmp(out, "/"));
    assert(!kui_files_parent(out, "Games") && !out[0]);
    assert(!strcmp(kui_files_leaf("/Games/Crazy Taxi"), "Crazy Taxi") && !strcmp(kui_files_leaf("/"), ""));

    assert(kui_files_within("/Games/Crazy Taxi", "/Games") && kui_files_within("/Games", "/Games"));
    assert(kui_files_within("/games/crazy taxi", "/GAMES") && kui_files_within("/anything", "/"));
    assert(!kui_files_within("/Games2", "/Games") && !kui_files_within("/Game", "/Games"));
    assert(!kui_files_within("/Games", "/Games/Crazy Taxi") && !kui_files_within("bad", "/"));
    puts("PASS files paths: validation, join, parent, leaf, within");
}
static void protection(void) {
    static const char *const kept[] = {"/", "/KUI", "/kui", "/KUI/runtime.kui", "/KUI/RUNTIME.KUI", "/KUI/apps",
        "/KUI/apps/games", "/KUI/apps/games/retail-boot.kui"};
    static const char *const free_to_change[] = {"/KUI/covers", "/KUI/apps/music", "/KUI/apps/games/probe.kui",
        "/KUI/apps/games/image-probe.kui", "/KUI/runtime.kui.bak", "/Games", "/KUI2", "/KUI/runtime"};
    for(size_t i = 0; i < sizeof(kept) / sizeof(kept[0]); ++i) assert(kui_files_protected(kept[i]));
    for(size_t i = 0; i < sizeof(free_to_change) / sizeof(free_to_change[0]); ++i)
        assert(!kui_files_protected(free_to_change[i]));
    puts("PASS files protection: the runtime, the Games loader and their folders");
}
static void saves(void) {
    static const struct { const char *path; enum kui_files_saves saves; } rows[] = {
        {"/KUI/vmu-test", KUI_FILES_SAVES_CARDS}, {"/KUI/vmu-test/p0001", KUI_FILES_SAVES_CARDS},
        {"/KUI/vmu-test/p0001/card.vmd", KUI_FILES_SAVES_CARDS}, {"/kui/VMU-TEST/x", KUI_FILES_SAVES_CARDS},
        {"/KUI/vmu", KUI_FILES_SAVES_RECORDS}, {"/KUI/Vmu/history/a", KUI_FILES_SAVES_RECORDS},
        {"/KUI/backups", KUI_FILES_SAVES_BACKUPS}, {"/KUI/BACKUPS/vmu/one", KUI_FILES_SAVES_BACKUPS},
        /* FatFs drops trailing dots and spaces and repeated slashes. */
        {"/KUI/vmu-test.", KUI_FILES_SAVES_CARDS}, {"/KUI. /vmu ./cards", KUI_FILES_SAVES_RECORDS},
        {"/KUI//backups .. ", KUI_FILES_SAVES_BACKUPS}, {"//KUI/vmu/", KUI_FILES_SAVES_RECORDS},
        {"/", KUI_FILES_SAVES_NONE}, {"/KUI", KUI_FILES_SAVES_NONE}, {"/KUI/", KUI_FILES_SAVES_NONE},
        {"/KUI/vmu-test2", KUI_FILES_SAVES_NONE}, {"/KUI/vmu-tes", KUI_FILES_SAVES_NONE},
        {"/KUI/ vmu", KUI_FILES_SAVES_NONE}, {"/KUI/vm.u", KUI_FILES_SAVES_NONE}, {"/KUI/covers/vmu", KUI_FILES_SAVES_NONE},
        {"/vmu-test", KUI_FILES_SAVES_NONE}, {"/Games/KUI/vmu", KUI_FILES_SAVES_NONE}, {"/KUI2/vmu", KUI_FILES_SAVES_NONE},
        {"KUI/vmu", KUI_FILES_SAVES_NONE}, {"", KUI_FILES_SAVES_NONE}};
    for(size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) assert(kui_files_saves(rows[i].path) == rows[i].saves);
    assert(kui_files_saves(NULL) == KUI_FILES_SAVES_NONE);
    puts("PASS files saves: card, history and backup folders, by any name FatFs accepts");
}
static void names(void) {
    char out[KUI_FILES_NAME_CAP];
    assert(kui_files_numbered(out, "track03.bin", false, 2) && !strcmp(out, "track03 (2).bin"));
    assert(kui_files_numbered(out, "archive.tar.gz", false, 12) && !strcmp(out, "archive.tar (12).gz"));
    assert(kui_files_numbered(out, "Crazy Taxi", true, 3) && !strcmp(out, "Crazy Taxi (3)"));
    assert(kui_files_numbered(out, "v1.2", true, 2) && !strcmp(out, "v1.2 (2)"));
    assert(kui_files_numbered(out, ".hidden", false, 2) && !strcmp(out, ".hidden (2)"));
    assert(kui_files_numbered(out, "README", false, 99) && !strcmp(out, "README (99)"));
    assert(!kui_files_numbered(out, "x", false, 1) && !kui_files_numbered(out, "a/b", false, 2));
    char name[KUI_FILES_NAME_CAP];
    memset(name, 'n', sizeof(name) - 1u); name[sizeof(name) - 1u] = 0;
    assert(!kui_files_numbered(out, name, true, 2));
    name[sizeof(name) - 5u] = 0; /* 123 letters: " (2)" fits, " (10)" does not */
    assert(kui_files_numbered(out, name, true, 2) && strlen(out) == 127u);
    assert(!kui_files_numbered(out, name, true, 10));
    assert(kui_files_part_name("KUI-copy-1.kui-part") && kui_files_part_name("x.KUI-PART"));
    assert(!kui_files_part_name(".kui-part") && !kui_files_part_name("kui-part") && !kui_files_part_name(NULL));

    assert(kui_files_kind("Crazy Taxi", true) == KUI_FILES_KIND_FOLDER);
    assert(kui_files_kind("disc.GDI", false) == KUI_FILES_KIND_GDI);
    assert(kui_files_kind("song.ogg", false) == KUI_FILES_KIND_AUDIO && kui_files_kind("a.WAV", false) == KUI_FILES_KIND_AUDIO);
    assert(kui_files_kind("a.png", false) == KUI_FILES_KIND_PICTURE && kui_files_kind("a.JPEG", false) == KUI_FILES_KIND_PICTURE);
    assert(kui_files_kind("0GDTEX.PVR", false) == KUI_FILES_KIND_PICTURE && kui_files_kind("a.jpg", false) == KUI_FILES_KIND_PICTURE);
    assert(kui_files_kind("track01.bin", false) == KUI_FILES_KIND_OTHER && kui_files_kind(".gdi", false) == KUI_FILES_KIND_OTHER);
    assert(kui_files_kind("gdi", false) == KUI_FILES_KIND_OTHER && kui_files_kind(NULL, false) == KUI_FILES_KIND_OTHER);
    puts("PASS files names: numbered copies, partial copies, kinds");
}
static void order(void) {
    /* Folders first; then letters without case; then exact bytes. */
    static const struct { bool directory; const char *name; } sorted[] = {
        {true, "Alpha"}, {true, "beta"}, {true, "Beta2"}, {true, "zeta"}, {false, "a.txt"}, {false, "B.txt"},
        {false, "b.txt"}, {false, "b.txt2"}, {false, "caf\xc3\xa9"}, {false, "~last"}};
    size_t n = sizeof(sorted) / sizeof(sorted[0]);
    for(size_t i = 0; i < n; ++i)
        for(size_t j = 0; j < n; ++j) {
            int c = kui_files_compare(sorted[i].directory, sorted[i].name, sorted[j].directory, sorted[j].name);
            assert(i < j ? c < 0 : i > j ? c > 0 : c == 0);
        }
    puts("PASS files order: folders first, case-insensitive names, total order");
}
static void texts(void) {
    char out[20];
    kui_files_size_text(out, 0); assert(!strcmp(out, "0 B"));
    kui_files_size_text(out, 1023); assert(!strcmp(out, "1023 B"));
    kui_files_size_text(out, 1024); assert(!strcmp(out, "1.0 KB"));
    kui_files_size_text(out, 1536); assert(!strcmp(out, "1.5 KB"));
    kui_files_size_text(out, 102348); assert(!strcmp(out, "99.9 KB"));
    kui_files_size_text(out, 102350); assert(!strcmp(out, "100 KB"));
    kui_files_size_text(out, 1048576); assert(!strcmp(out, "1.0 MB"));
    kui_files_size_text(out, 1181616048ull); assert(!strcmp(out, "1.1 GB"));
    kui_files_size_text(out, 21474836480ull); assert(!strcmp(out, "20.0 GB"));
    kui_files_size_text(out, 0xffffffffffffffffull); assert(!strcmp(out, "16777216 TB"));
    kui_files_date_text(out, (uint16_t)((46u << 9) | (9u << 5) | 26u), (uint16_t)((14u << 11) | (3u << 5)));
    assert(!strcmp(out, "2026-09-26 14:03"));
    kui_files_date_text(out, 0, 0); assert(!strcmp(out, "No date"));
    kui_files_date_text(out, (uint16_t)((46u << 9) | (13u << 5) | 1u), 0); assert(!strcmp(out, "No date"));
    kui_files_date_text(out, (uint16_t)((46u << 9) | (1u << 5)), 0); assert(!strcmp(out, "No date"));
    kui_files_date_text(out, (uint16_t)((46u << 9) | (1u << 5) | 1u), (uint16_t)(24u << 11)); assert(!strcmp(out, "No date"));
    puts("PASS files text: sizes and dates");
}
static struct kui_files_sized sized(const char *name, bool directory, uint64_t bytes) {
    struct kui_files_sized row = {.bytes = bytes, .directory = directory, .source_crc = (uint32_t)bytes ^ 0x5au};
    snprintf(row.name, sizeof(row.name), "%s", name);
    return row;
}
static void sizes(void) {
    static struct kui_files_sizes table, before;
    struct kui_files_sizes_view view;
    struct kui_files_sized row;
    /* Larger first; equal sizes as a listing orders them. */
    static const struct { const char *name; bool directory; uint64_t bytes; } in[] = {{"b.bin", false, 10}, {"Small", true, 1},
        {"a.bin", false, 10}, {"Z", true, 10}, {"Huge", true, UINT64_C(5000000000)}, {"empty", false, 0}};
    static const char *const want[] = {"Huge", "Z", "a.bin", "b.bin", "Small", "empty"};
    memset(&table, 0, sizeof(table));
    for(unsigned i = 0; i < 6; ++i) {
        row = sized(in[i].name, in[i].directory, in[i].bytes);
        assert(kui_files_sizes_keep(&table, &row) && table.count == i + 1u);
    }
    for(unsigned i = 0; i < 6; ++i) assert(!strcmp(table.rows[i].name, want[i]));
    assert(table.rows[0].bytes == UINT64_C(5000000000) && table.rows[0].directory && !table.rows[2].directory);
    assert(!kui_files_sizes_keep(NULL, &row) && !kui_files_sizes_keep(&table, NULL));
    /* 64 rows: a smaller or later one is refused, a larger one drops the last. */
    memset(&table, 0, sizeof(table));
    for(unsigned i = 0; i < 64; ++i) {
        char name[16];
        snprintf(name, sizeof(name), "item%02u", i);
        row = sized(name, true, 100u + (i * 37u) % 64u);
        assert(kui_files_sizes_keep(&table, &row));
    }
    for(unsigned i = 0; i < 64; ++i) assert(table.rows[i].bytes == 163u - i);
    before = table;
    row = sized("least", true, 99); assert(!kui_files_sizes_keep(&table, &row));
    row = sized("zz", true, 100); assert(!kui_files_sizes_keep(&table, &row));
    assert(!memcmp(&before, &table, sizeof(table)));
    row = sized("aa", true, 100); assert(kui_files_sizes_keep(&table, &row));
    assert(table.count == 64 && !strcmp(table.rows[63].name, "aa") && table.rows[62].bytes == 101);
    row = sized("top", false, 999); assert(kui_files_sizes_keep(&table, &row));
    assert(table.count == 64 && !strcmp(table.rows[0].name, "top") && table.rows[63].bytes == 101);
    /* Pages of eight, the last page for a position past the end. */
    table.items = 70; table.unknown = 2; table.free_known = true; table.free_bytes = 7; table.total_bytes = 9;
    kui_files_sizes_view(&table, NULL, 0, &view);
    assert(view.present && view.count == 8 && !view.first && view.total == 64 && view.listed == 64);
    assert(view.items == 70 && view.unknown == 2 && view.free_known && view.free_bytes == 7 && view.total_bytes == 9);
    kui_files_sizes_view(&table, NULL, 15, &view);
    assert(view.first == 8 && !memcmp(&view.rows[7], &table.rows[15], sizeof(view.rows[7])));
    kui_files_sizes_view(&table, NULL, 200, &view); assert(view.first == 56 && view.count == 8);
    /* Only the marked rows. */
    uint32_t marks[2] = {1u | 1u << 31, 0x3ffu};
    kui_files_sizes_view(&table, marks, 3, &view);
    assert(view.total == 12 && !view.first && view.count == 8 && view.listed == 64);
    assert(!strcmp(view.rows[0].name, table.rows[0].name) && !strcmp(view.rows[1].name, table.rows[31].name) &&
        !strcmp(view.rows[2].name, table.rows[32].name));
    kui_files_sizes_view(&table, marks, 11, &view);
    assert(view.first == 8 && view.count == 4 && !strcmp(view.rows[3].name, table.rows[41].name));
    /* Taking rows out keeps the others in order; a bit past the end is nothing. */
    before = table;
    uint64_t gone = 0;
    for(unsigned i = 0; i < 64; ++i) if(marks[i / 32u] >> (i % 32u) & 1u) gone += table.rows[i].bytes;
    table.bytes = gone + 5000;
    kui_files_sizes_drop(&table, marks);
    assert(table.items == 58 && table.bytes == 5000 && table.unknown == 2); /* 12 of 70 are no longer there. */
    assert(table.count == 52 && table.rows[0].bytes == before.rows[1].bytes && table.rows[29].bytes == before.rows[30].bytes);
    assert(table.rows[30].bytes == before.rows[42].bytes && table.rows[51].bytes == before.rows[63].bytes);
    kui_files_sizes_view(&table, NULL, 51, &view); assert(view.first == 48 && view.count == 4 && view.total == 52);
    marks[0] = 0; marks[1] = 0x80000000u; kui_files_sizes_drop(&table, marks); assert(table.count == 52);
    assert(table.items == 58);
    table.items = 3; table.bytes = 7; /* Neither goes below zero. */
    marks[0] = marks[1] = UINT32_MAX; kui_files_sizes_drop(&table, marks); assert(!table.count && !table.items && !table.bytes);
    kui_files_sizes_view(&table, marks, 5, &view); assert(view.present && !view.count && !view.total && !view.first);
    kui_files_sizes_view(NULL, NULL, 0, &view); assert(!view.present && !view.count);
    puts("PASS files sizes: order, 64 rows, pages, marks, rows taken out");
}
int main(void) {
    paths(); protection(); saves(); names(); order(); texts(); sizes();
    return 0;
}
