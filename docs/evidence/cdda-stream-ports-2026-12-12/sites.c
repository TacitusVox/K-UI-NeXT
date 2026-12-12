/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-stream-ports-study.md: the sites the CD music reader finds and
 * patches in a game program, by the stage's own discovery code (driver,
 * layout, allocator and guarded exits, as
 * src/loader/vmu_native_passive_stage.inc uses them), against a row's edits.
 * It is docs/evidence/cdda-speed-devils-5b/sites.c with K-UI's second and
 * third passes for the exits (the rules of families 12 to 20 and the
 * data-word proof), which a program K-UI admits by a rule needs.
 * Host-only; the program is the owner's file, read in place, never copied.
 * Printed: addresses and sizes. No game bytes.
 * usage: sites 1ST_READ.BIN OFFSET... (each edit's file offset, a halfword)
 * build: see run.sh (KUI_NATIVE_EXIT_RULE_FORMS=1, KUI_NATIVE_EXIT_RULES=1) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_program.h"

#define LOAD UINT32_C(0x8c010000)
struct site { const char *what; uint32_t at, bytes; };
static struct site sites[64];
static unsigned count;
static void add(const char *what, uint32_t at, uint32_t bytes) {
    if (!at) return;
    sites[count++] = (struct site){what, (at & 0x1fffffffu) | 0x80000000u, bytes};
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s 1ST_READ.BIN OFFSET...\n", argv[0]); return 2; }
    FILE *f = fopen(argv[1], "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 2;
    long length = ftell(f);
    uint8_t *image = malloc((size_t)length);
    if (!image || fseek(f, 0, SEEK_SET) || fread(image, 1, (size_t)length, f) != (size_t)length) return 2;
    fclose(f);
    size_t n = (size_t)length, selected = 0;
    if (kui_vmu_native_program_extent(image, n, LOAD, &selected)) n = selected;
    struct kui_vmu_native_discovery d = {0};
    struct kui_vmu_native_layout l = {0};
    struct kui_vmu_native_heap h = {0};
    struct kui_vmu_native_exit e = {0};
    int dr = kui_vmu_native_discover(image, n, LOAD, &d);
    int hr = kui_vmu_native_heap_discover(image, n, LOAD, &h);
    bool lr = dr == KUI_VMU_NATIVE_RESOLVED && kui_vmu_native_layout_discover(image, n, &d, &l);
    printf("image %zu bytes; driver %d, layout %d, heap %d\n", n, dr, lr, hr);
    if (dr != KUI_VMU_NATIVE_RESOLVED || hr != KUI_VMU_NATIVE_HEAP_FOUND) return 1;
    const struct kui_vmu_native_patch_window w[3] = {{d.submit, 12u}, {h.initializer, 12u}, {h.release, 20u}};
    bool er = kui_vmu_native_exit_discover_guarded(image, n, LOAD, w, 3u, &e);
    const char *pass = "the first pass";
    uint32_t rules = 0;
    for (uint32_t f = KUI_VMU_NATIVE_EXIT_RULE_FIRST; f <= KUI_VMU_NATIVE_EXIT_RULE_LAST; ++f)
        rules |= KUI_VMU_NATIVE_EXIT_RULE_BIT(f);
    if (!er) {
        er = kui_vmu_native_exit_discover_rules(image, n, LOAD, w, 3u, rules, &e);
        pass = "the rules pass";
    }
    if (!er) {
        er = kui_vmu_native_exit_discover_proof(image, n, LOAD, w, 3u, 0u, &e) ||
            kui_vmu_native_exit_discover_proof(image, n, LOAD, w, 3u, rules, &e);
        pass = "the data-word proof pass";
    }
    printf("guarded exits %d (%s), family %u, %u entries\n", er, er ? pass : "no pass", e.family, e.count);
    if (!er) return 1;
    /* Patched windows. */
    add("driver submit (patched)", d.submit, 12);
    add("allocator initializer (patched)", h.initializer, 12);
    add("allocator release (patched)", h.release, 20);
    for (unsigned i = 0; i < e.count; ++i)
        add("exit entry (patched)", e.entries[i], kui_vmu_native_exit_window(&e, i));
    /* Words the reader records or reads in the program. */
    add("driver resume", d.resume, 2);
    add("driver initializer", d.initializer, 2);
    add("completion call", d.completion_call, 4);
    add("consumer", d.consumer, 2);
    add("gate", d.gate, 2);
    add("ready", d.ready, 2);
    add("manager cell", d.manager_cell, 4);
    add("lock cell", d.lock_cell, 4);
    add("completion slot", d.completion_slot, 4);
    add("layout initializer", l.initializer, 2);
    add("layout wrapper", l.initializer_wrapper, 2);
    add("layout call", l.initializer_call, 4);
    add("allocator slot", h.initializer_slot, 4);
    add("allocator target", h.initializer_target, 2);
    add("allocate", h.allocate, 2);
    add("dispatch cell", h.dispatch_cell, 4);
    add("cursor cell", h.cursor_cell, 4);
    add("begin cell", h.begin_cell, 4);
    add("bytes cell", h.bytes_cell, 4);
    add("begin copy cell", h.begin_copy_cell, 4);
    uint32_t nearest = UINT32_MAX;
    int bad = 0;
    for (int a = 2; a < argc; ++a) {
        uint32_t at = LOAD + (uint32_t)strtoul(argv[a], NULL, 0);
        for (unsigned i = 0; i < count; ++i) {
            const struct site *s = &sites[i];
            bool hit = at < s->at + s->bytes && s->at < at + 2u;
            uint32_t gap = hit ? 0 : at < s->at ? s->at - (at + 2u) : at - (s->at + s->bytes);
            if (gap < nearest) nearest = gap;
            if (hit) { printf("OVERLAP edit %08X with %s %08X+%u\n", at, s->what, s->at, s->bytes); bad = 1; }
        }
    }
    for (unsigned i = 0; i < count; ++i) printf("  %-32s %08X +%u\n", sites[i].what, sites[i].at, sites[i].bytes);
    printf("%s: %d edits, %u sites, nearest %u bytes away\n", bad ? "FAIL" : "PASS", argc - 2, count, nearest);
    return bad;
}
