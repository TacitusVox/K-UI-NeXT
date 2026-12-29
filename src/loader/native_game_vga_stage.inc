/* SPDX-License-Identifier: GPL-3.0-only */
#include "game_vga_cable.h"
#include "kui/game_vga.h"
#include "kui/hash.h"

/* Only this temporary boot stage owns the proofs. The gameplay reader and
 * its VMU/audio workers have no dependency on the VGA catalog. */
static const struct kui_game_vga_profile *native_vga_profile;
static uint8_t native_vga_sha[32];
static uint32_t native_vga_adler;

static void native_vga_identify(const uint8_t *ip, const uint8_t *boot) {
    const struct kui_game_vga_profile *profile = kui_game_vga_candidate(ip, exec_bytes);
    native_vga_profile = profile && kui_game_vga_connected() ? profile : NULL;
    if (!native_vga_profile) return;
    if (profile->sha256 && !kui_game_vga_target_sha(profile)) {
        struct kui_sha256 sha;
        kui_sha256_init(&sha);
        kui_sha256_update(&sha, boot, exec_bytes);
        kui_sha256_digest(&sha, native_vga_sha);
    }
    native_vga_adler = kui_game_vga_capture(profile, boot, exec_bytes, boot_crc, native_vga_sha);
}

#ifndef KUI_GAME_TV60
#define KUI_GAME_TV60 0
#endif
#if KUI_GAME_TV60
#include "kui/game_tv60.h"
/* docs/pal-60hz-tv-catalog.md: a matched PAL game on a TV cable on an NTSC
 * console gets its 60 Hz edits at the same handoff. A VGA cable and a TV
 * cable exclude each other, so at most one catalog applies. */
static const struct kui_game_vga_profile *native_tv60_profile;

static void native_tv60_identify(const uint8_t *ip) {
    const struct kui_game_vga_profile *profile = kui_game_tv60_candidate(ip, exec_bytes, boot_crc);
    native_tv60_profile = NULL;
    if (!profile) return;
    const volatile uint32_t *control = (const volatile uint32_t *)(uintptr_t)0xff80002cu;
    const volatile uint16_t *data = (const volatile uint16_t *)(uintptr_t)0xff800030u;
    bool tv = kui_game_tv60_cable_is_tv(*control, *data);
    uint8_t region[KUI_GAME_TV60_REGION_BYTES];
    const volatile uint8_t *flash = (const volatile uint8_t *)(uintptr_t)KUI_GAME_TV60_REGION_ADDRESS;
    for (unsigned i = 0; i < KUI_GAME_TV60_REGION_BYTES; ++i) region[i] = flash[i];
    enum kui_game_tv60_outcome outcome = kui_game_tv60_decide(profile, tv, region);
    if (outcome == KUI_GAME_TV60_NONE) return;
    static const char applied[] = "PAL 60 HZ ON TV: ";
    /* retail_display_line draws at most 50 characters: this one is 43. */
    static const char refused[] = "PAL 60 HZ ON TV: NOT APPLIED - REGION ";
    char line[sizeof refused + KUI_GAME_TV60_REGION_BYTES];
    _Static_assert(sizeof refused - 1 + KUI_GAME_TV60_REGION_BYTES <= 50, "line wider than the screen");
    _Static_assert(sizeof applied - 1 + 10 <= 50, "line wider than the screen");
    const char *head = outcome == KUI_GAME_TV60_APPLY ? applied : refused;
    unsigned n = 0;
    while (head[n]) { line[n] = head[n]; ++n; }
    if (outcome == KUI_GAME_TV60_APPLY) {
        for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
        native_tv60_profile = profile;
    } else {
        for (unsigned i = 0; i < KUI_GAME_TV60_REGION_BYTES; ++i)
            line[n++] = (region[i] >= '0' && region[i] <= '9') || (region[i] >= 'A' && region[i] <= 'Z') ?
                (char)region[i] : '.';  /* the stage font draws '.', not '?' */
    }
    line[n] = 0;
    retail_display_line(line);
}
#endif

#ifndef KUI_GAME_MEMORY_FIT
#define KUI_GAME_MEMORY_FIT 0
#endif
#ifndef KUI_GAME_MEMORY_FIT_OWN_SIZE
#define KUI_GAME_MEMORY_FIT_OWN_SIZE 0
#endif
#if KUI_GAME_MEMORY_FIT
#include "kui/game_memory_fit.h"
/* docs/cdda-speed-devils-5b-spec.md: a matched game asks for less memory
 * beside the CD music reader's lease. Its edits are checked here, on the
 * loaded copy, for the line, and applied at the same handoff. */
static const struct kui_game_vga_profile *native_memory_fit_profile;

static void native_memory_fit_identify(const uint8_t *ip, const uint8_t *boot) {
    const struct kui_game_vga_profile *profile = kui_game_memory_fit_candidate(ip, exec_bytes, boot_crc);
    native_memory_fit_profile = NULL;
    if (!profile) return;
    static const char applied[] = "MEMORY FIT: ";
    /* retail_display_line draws at most 50 characters: this one is 36. */
    static const char refused[] = "MEMORY FIT: NOT APPLIED - ";
    char line[sizeof refused + 10];
    _Static_assert(sizeof refused - 1 + 10 <= 50, "line wider than the screen");
    bool ok = kui_game_memory_fit_expected(profile, boot, exec_bytes);
    const char *head = ok ? applied : refused;
    unsigned n = 0;
    while (head[n]) { line[n] = head[n]; ++n; }
    for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
    while (n && line[n - 1] == ' ') --n;
    line[n] = 0;
    if (ok) native_memory_fit_profile = profile;
    retail_display_line(line);
}
#endif

#ifndef KUI_GAME_LOW_KEEP
#define KUI_GAME_LOW_KEEP 0
#endif
#if KUI_GAME_LOW_KEEP
#include "kui/game_low_keep.h"
/* docs/freestyle-low-keep-spec.md: a matched game's clear of the readers'
 * low area is skipped. Its edits are checked here, on the loaded copy, for
 * the line, and applied at the same handoff. */
static const struct kui_game_vga_profile *native_low_keep_profile;

static void native_low_keep_identify(const uint8_t *ip, const uint8_t *boot) {
    const struct kui_game_vga_profile *profile = kui_game_low_keep_candidate(ip, exec_bytes, boot_crc);
    native_low_keep_profile = NULL;
    if (!profile) return;
    static const char applied[] = "LOW AREA KEPT: ";
    /* retail_display_line draws at most 50 characters: this one is 39. */
    static const char refused[] = "LOW AREA KEPT: NOT APPLIED - ";
    char line[sizeof refused + 10];
    _Static_assert(sizeof refused - 1 + 10 <= 50, "line wider than the screen");
    bool ok = kui_game_low_keep_expected(profile, boot, exec_bytes);
    const char *head = ok ? applied : refused;
    unsigned n = 0;
    while (head[n]) { line[n] = head[n]; ++n; }
    for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
    while (n && line[n - 1] == ' ') --n;
    line[n] = 0;
    if (ok) native_low_keep_profile = profile;
    retail_display_line(line);
}
#endif

#ifndef KUI_GAME_PORT_SPLIT
#define KUI_GAME_PORT_SPLIT 0
#endif
#if KUI_GAME_PORT_SPLIT
#include "kui/game_port_split.h"
/* docs/cdda-stream-ports-spec.md: a matched game asks its sound driver
 * for 62 one-shot ports and 2 stream ports, not 64 and 0: the CD music
 * takes the two. Its edits are checked here, on the loaded copy, for the
 * line, and applied at the same handoff. */
static const struct kui_game_vga_profile *native_port_split_profile;

static void native_port_split_identify(const uint8_t *ip, const uint8_t *boot) {
    const struct kui_game_vga_profile *profile = kui_game_port_split_candidate(ip, exec_bytes, boot_crc);
    native_port_split_profile = NULL;
    if (!profile) return;
    static const char applied[] = "CD MUSIC PORTS: ";
    /* retail_display_line draws at most 50 characters: this one is 40. */
    static const char refused[] = "CD MUSIC PORTS: NOT APPLIED - ";
    char line[sizeof refused + 10];
    _Static_assert(sizeof refused - 1 + 10 <= 50, "line wider than the screen");
    bool ok = kui_game_port_split_expected(profile, boot, exec_bytes);
    const char *head = ok ? applied : refused;
    unsigned n = 0;
    while (head[n]) { line[n] = head[n]; ++n; }
    for (unsigned i = 0; i < 10; ++i) line[n++] = (char)ip[0x40 + i];
    while (n && line[n - 1] == ' ') --n;
    line[n] = 0;
    if (ok) native_port_split_profile = profile;
    retail_display_line(line);
}
#endif

void kui_native_vga_handoff(void) {
    if (native_vga_profile)
        kui_game_vga_apply_profile(native_vga_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc, native_vga_sha, native_vga_adler);
#if KUI_GAME_TV60
    if (native_tv60_profile)
        kui_game_tv60_apply(native_tv60_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc);
#endif
#if KUI_GAME_MEMORY_FIT
    if (native_memory_fit_profile)
        kui_game_memory_fit_apply(native_memory_fit_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
#if KUI_GAME_MEMORY_FIT_OWN_SIZE
            /* The whole file was identified above. For a program with a zero or
             * reviewed tail exec_bytes has since become the shorter size K-UI's
             * record names, and the apply would refuse it without a word. */
            native_memory_fit_profile->bytes, boot_crc);
#else
            exec_bytes, boot_crc);
#endif
#endif
#if KUI_GAME_LOW_KEEP
    if (native_low_keep_profile)
        kui_game_low_keep_apply(native_low_keep_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc);
#endif
#if KUI_GAME_PORT_SPLIT
    if (native_port_split_profile)
        kui_game_port_split_apply(native_port_split_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc);
#endif
}
