#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-viva-stack-spec.md 4.1: Viva Rock Vegas's stack at the top of RAM.

usage: test_native_viva_stack.py [--corpus GAMES_DIR GAMES_JSON]

Through the repository's own headers (include/kui/native_viva_stack.h,
native_top_stack.h, game_memory_fit.h), built with and without
KUI_NATIVE_VIVA_STACK:
- the frame address is 8D000000 - 84 and the new r15 is the RAM end;
- with the start row's new pool size the pool ends at 8CFF0000, within the
  top window's pool end, and every r15 from 8D000000 down to 8CFF0100 passes
  the installers' check; with today's size none does;
- the relay's boot-stack test, as retail_stage.c writes it, admits 8CFFFFAC
  only when the stage made the IP write, and nothing else new;
- the stage's IP write is made only under Viva's memory-fit row and the old
  word, and is the only place that sets the flag;
- the memory-fit catalog has Viva's row, one halfword, only with the switch;
- the start row's pool size and the record pin change only under the switch;
- the repeat key's image test takes Viva's size and SHA-256 only.
With --corpus (the owner's files, read in place, never kept; run with
python3 -I), the memory-fit row's key and the image key each select one
program of the corpus: Viva's."""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")

PROBE = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_viva_stack.h"
#include "kui/native_top_stack.h"
#include "kui/game_memory_fit.h"

/* retail_stage.c, kui_retail_stage_relay: the boot-stack test as written
 * (both branches); edited is viva_stack_ip_edited. */
static int relay_admits(uint32_t frame, bool edited) {
    uint32_t address = (frame & 0x1fffffffu) | 0x80000000u;
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    return !(((address & 3u) || address < KUI_RETAIL_BOOT2_ADDRESS ||
              address > KUI_RETAIL_EXEC_ADDRESS - 21u * 4u) &&
             !kui_native_viva_stack_frame_ok((uint32_t)address, edited));
#else
    (void)edited;
    return !((address & 3u) || address < KUI_RETAIL_BOOT2_ADDRESS ||
             address > KUI_RETAIL_EXEC_ADDRESS - 21u * 4u);
#endif
}

static uint32_t crc32(const uint8_t *p, size_t n) {
    uint32_t c = UINT32_MAX;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return c ^ UINT32_MAX;
}

static uint8_t *load(const char *path, size_t *bytes) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = malloc(n ? (size_t)n : 1);
    assert(data && fread(data, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *bytes = (size_t)n;
    return data;
}

static const struct kui_game_vga_profile *viva_row(void) {
    const struct kui_game_vga_profile *found = NULL;
    for (size_t i = 0; i < KUI_GAME_MEMORY_FIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_memory_fit_profiles[i];
        if (!strcmp(p->product, "T-45003D50")) { assert(!found); found = p; }
    }
    return found;
}

int main(int argc, char **argv) {
    unsigned checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr, "viva stack failed at line %d\n", __LINE__); return 1; } } while (0)
    const uint32_t today = 0x00df4b20u;
    CHECK(KUI_NATIVE_VIVA_STACK_FRAME == 0x8cffffacu);
    CHECK(KUI_NATIVE_VIVA_STACK_NEW_R15 == KUI_RETAIL_RAM_END);
    CHECK(KUI_NATIVE_VIVA_STACK_NEW_R15 - KUI_NATIVE_VIVA_STACK_FRAME == 84u);
    CHECK(KUI_NATIVE_VIVA_STACK_OLD_R15 == 0x8c00f400u && KUI_NATIVE_VIVA_STACK_IP_OFFSET == 0x60bcu);
    /* The pool and the top window. */
    const uint32_t begin = KUI_NATIVE_VIVA_STACK_POOL_BEGIN, cut = KUI_NATIVE_VIVA_STACK_POOL_BYTES;
    CHECK(((begin & 0x1fffffffu) + cut) == 0x0cff0000u && (begin & 0x1fffffffu) + cut <= KUI_NATIVE_TOP_STACK_POOL_END);
    CHECK((begin & 0x1fffffffu) + today > KUI_NATIVE_TOP_STACK_POOL_END);
    CHECK(today - cut == 0x10000u);
    unsigned admitted = 0;
    for (uint32_t sp = 0x8d000000u; sp >= 0x8cff0100u; sp -= 4u) {
        CHECK(kui_native_owner_stack_ok(sp, begin, cut));
        CHECK(!kui_native_owner_stack_ok(sp, begin, today));
        ++admitted;
    }
    CHECK(admitted == 65280u / 4u + 1u);
    CHECK(!kui_native_owner_stack_ok(0x8cff00fcu, begin, cut));
    /* The relay's added address. */
    CHECK(kui_native_viva_stack_frame_ok(0x8cffffacu, true));
    CHECK(!kui_native_viva_stack_frame_ok(0x8cffffacu, false));
    CHECK(!kui_native_viva_stack_frame_ok(0x8cffffa8u, true) && !kui_native_viva_stack_frame_ok(0x8cffffb0u, true));
    CHECK(relay_admits(0x8c00f3acu, false) && relay_admits(0x8c00f3acu, true));
    CHECK(relay_admits(0xac00f3acu, true) && !relay_admits(0x8c00ffb0u, true) && !relay_admits(0x8c00dffcu, true));
    unsigned top = 0;
    /* Every word frame in P1 above the IP window, to the RAM end. */
    for (uint32_t f = 0x8c010000u; f < 0x8d000000u; f += 4u) top += relay_admits(f, true) || relay_admits(f, false);
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    CHECK(relay_admits(0x8cffffacu, true) && relay_admits(0xacffffacu, true) && relay_admits(0x0cffffacu, true));
    CHECK(!relay_admits(0x8cffffacu, false));
    /* Above the IP window, only the one frame. */
    CHECK(top == 1u);
    const struct kui_game_vga_profile *p = viva_row();
    CHECK(p && !strcmp(p->version, "V1.002") && p->area == 'E' && p->bytes == 1581356u && p->crc == 0x148a42b9u);
    CHECK(p->count == 1u && p->edits[0].offset == 0x0a15feu && p->edits[0].expected == 0x0d00u &&
          p->edits[0].replacement == 0x0cffu && !p->sha256 && !p->span_count);
#else
    CHECK(!relay_admits(0x8cffffacu, true));
    CHECK(top == 0u);
    CHECK(!viva_row());
#endif
    /* The repeat key's image test. */
    static const uint8_t sha[32] = KUI_NATIVE_VIVA_STACK_IMAGE_SHA256;
    uint8_t other[32];
    CHECK(kui_native_viva_stack_image(sha, 1581356u));
    CHECK(!kui_native_viva_stack_image(sha, 1581354u) && !kui_native_viva_stack_image(sha, 1581360u));
    for (unsigned i = 0; i < 32u; ++i) {
        memcpy(other, sha, 32u);
        other[i] ^= 1u;
        CHECK(!kui_native_viva_stack_image(other, 1581356u));
    }
    /* The corpus: pairs of IP.BIN and boot file, each read in place. */
    unsigned rows = 0, images = 0;
    for (int i = 1; i + 2 < argc; i += 3) {
        size_t ipn = 0, n = 0;
        uint8_t *ip = load(argv[i], &ipn), *boot = load(argv[i + 1], &n);
        CHECK(ip && boot && ipn >= 256u);
        const struct kui_game_vga_profile *row = kui_game_memory_fit_candidate(ip, (uint32_t)n, crc32(boot, n));
        if (row && row->product[0] == 'T' && !strcmp(row->product, "T-45003D50")) {
            ++rows;
            CHECK(kui_game_memory_fit_expected(row, boot, (uint32_t)n));
            printf("memory-fit row: %s\n", argv[i + 2]);
        }
        uint8_t digest[32];
        {
            /* The image key over the whole boot file. */
            extern void kui_sha256_whole(const uint8_t *, size_t, uint8_t[32]);
            kui_sha256_whole(boot, n, digest);
        }
        if (kui_native_viva_stack_image(digest, (uint32_t)n)) { ++images; printf("image key: %s\n", argv[i + 2]); }
        free(ip);
        free(boot);
    }
    if (argc > 1) {
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
        CHECK(rows == 1u);
#else
        CHECK(rows == 0u);
#endif
        CHECK(images == 1u);
        printf("corpus: %d programs; memory-fit row %u, image key %u\n", (argc - 1) / 3, rows, images);
    }
    printf("viva stack: %u checks passed\n", checks);
    return 0;
}
'''

HASH = r'''
#include "kui/hash.h"
void kui_sha256_whole(const uint8_t *p, size_t n, uint8_t out[32]) {
    struct kui_sha256 h;
    kui_sha256_init(&h);
    kui_sha256_update(&h, p, n);
    kui_sha256_digest(&h, out);
}
'''


def fail(message):
    sys.exit("FAIL: " + message)


def source_checks():
    stage = open(os.path.join(ROOT, "src/loader/retail_stage.c")).read()
    if stage.count("viva_stack_ip_edited=true;") != 1:
        fail("the stage sets the IP-write flag other than once")
    m = re.search(r"#if KUI_STAGE_VIVA_STACK\n(.*?)#endif\n    install_resident\(\);", stage, re.S)
    if not m or "native_memory_fit_profile->edits==kui_memory_fit_viva_pal" not in m.group(1) or \
            "old==KUI_NATIVE_VIVA_STACK_OLD_R15" not in m.group(1) or "viva_stack_ip_edited=true" not in m.group(1):
        fail("the IP write is not under Viva's memory-fit row and the old word, beside the bootstrap flag")
    if "kui_native_viva_stack_frame_ok((uint32_t)address,viva_stack_ip_edited)" not in stage:
        fail("the relay does not test the flag")
    probe = open(os.path.join(ROOT, "src/loader/vmu_native_heap_probe_stage.c")).read()
    if 'relay_stopped("VIVA STACK WITHOUT ITS RECORD"' not in probe or \
            "kui_native_viva_start(&native_cached_resolution)" not in probe:
        fail("the probe stage does not stop on another record")
    heap = open(os.path.join(ROOT, "src/core/vmu_native_heap.c")).read()
    m = re.search(r"#if defined\(KUI_NATIVE_VIVA_STACK\) && KUI_NATIVE_VIVA_STACK\n.*?"
                  r"UINT32_C\(0x8c20b4e0\),UINT32_C\((0x[0-9a-f]+)\).*?#else\n.*?UINT32_C\(0x8c20b4e0\),"
                  r"UINT32_C\((0x[0-9a-f]+)\).*?#endif", heap, re.S)
    if not m or (int(m.group(1), 16), int(m.group(2), 16)) != (0x00de4b20, 0x00df4b20):
        fail("the start row's pool size")
    repeat = open(os.path.join(ROOT, "src/apps/games_native_repeat.inc")).read()
    if repeat.count('"viva top stack 1"') != 1 or \
            "kui_native_viva_stack_image(image_hash,map->boot_bytes)" not in repeat:
        fail("the repeat key's text")


def corpus_args(games_dir, games_json):
    out = []
    for g in json.load(open(games_json)):
        folder = os.path.join(games_dir, g["id"])
        out += [os.path.join(folder, "IP.BIN"), os.path.join(folder, g["boot"]), g["id"]]
    return out


def main():
    args = sys.argv[1:]
    extra = []
    if args[:1] == ["--corpus"]:
        if len(args) != 3:
            sys.exit(__doc__)
        extra = corpus_args(args[1], args[2])
    elif args:
        sys.exit(__doc__)
    source_checks()
    with tempfile.TemporaryDirectory() as tmp:
        probe = os.path.join(tmp, "probe.c")
        helper = os.path.join(tmp, "hash_whole.c")
        open(probe, "w").write(PROBE)
        open(helper, "w").write(HASH)
        for switch in ([], ["-DKUI_NATIVE_VIVA_STACK=1"]):
            binary = os.path.join(tmp, "probe" + ("-on" if switch else "-off"))
            subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror"] + switch +
                           ["-I", os.path.join(ROOT, "include"), probe, helper,
                            os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                            "-o", binary], check=True)
            r = subprocess.run([binary] + extra, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            sys.stdout.write(("switch on\n" if switch else "switch off\n") + r.stdout)
            if r.returncode:
                fail("test_native_viva_stack" + (" (switch on)" if switch else " (switch off)"))
    print("test_native_viva_stack: ok" + (" with the corpus" if extra else " (no corpus)"))


if __name__ == "__main__":
    main()
