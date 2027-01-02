/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-speed-devils-5b-spec.md, check 1. Synthetic cases always run.
 * With arguments (for each row of the table below, in its order, the disc's
 * program and its IP.BIN; the owner's files, never committed) it also runs
 * the original-backed cases.
 * tests/test_game_memory_fit.py builds it with one macro for each option it
 * is given. The table holds the rows of all of them, as the catalog does. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include "kui/hash.h"

/* The spec's tables, written out independently of the catalog. */
struct spec_edit { uint32_t offset; uint16_t expected, replacement; };
/* A 32-bit word of the program before and after the row. */
struct spec_literal { uint32_t at, before, after; };
struct spec_entry {
    const char *product, *version; char area; uint32_t bytes, crc; const char *sha;
    const struct spec_edit *edits; size_t count;
    const struct spec_literal *literals; size_t literal_count;
    /* Design M and Stunt GP: the word that takes the pool's new end word. */
    uint32_t pad;
};
/* --sg2-room, docs/cdda-sg2-logo-memory.md: reader M's drawing list. */
#if defined(KUI_NATIVE_SG2_ROOM) && KUI_NATIVE_SG2_ROOM
#define SG2_LIST 0x00163000u
#else
#define SG2_LIST 0x00165000u
#endif
/* --roadsters-room, docs/cdda-roadsters-reboot.md: the drawing buffer's start
 * and its size in 4-byte words, more halfwords of two --sound-rows rows. */
#if defined(KUI_NATIVE_ROADSTERS_ROOM) && KUI_NATIVE_ROADSTERS_ROOM
#define ROOM(...) , __VA_ARGS__
#else
#define ROOM(...)
#endif
/* --hydro-picture, docs/lag-study-2027-01-02.md: one more halfword of one
 * --sound-rows program, on both its discs. */
#if defined(KUI_NATIVE_HYDRO_PICTURE) && KUI_NATIVE_HYDRO_PICTURE
#define PICTURE(...) , __VA_ARGS__
#else
#define PICTURE(...)
#endif
/* --quick-steer, docs/lag-study-2027-01-02.md: five more halfwords of two
 * --pad-queue programs. */
#if defined(KUI_NATIVE_QUICK_STEER) && KUI_NATIVE_QUICK_STEER
#define STEER(...) , __VA_ARGS__
#else
#define STEER(...)
#endif
#if defined(KUI_NATIVE_MK_CHANNELS) && KUI_NATIVE_MK_CHANNELS
#define CHANNELS(...) , __VA_ARGS__
#else
#define CHANNELS(...)
#endif
#if defined(KUI_NATIVE_SOUND_ROWS) && defined(KUI_NATIVE_ROADSTERS_ROOM)
#define ROADSTERS_ROOM 1
#else
#define ROADSTERS_ROOM 0
#endif
#define EDITS(...) .edits = (const struct spec_edit[]){__VA_ARGS__}, \
    .count = sizeof((const struct spec_edit[]){__VA_ARGS__}) / sizeof(struct spec_edit)
#define LITERALS(...) .literals = (const struct spec_literal[]){__VA_ARGS__}, \
    .literal_count = sizeof((const struct spec_literal[]){__VA_ARGS__}) / sizeof(struct spec_literal)

/* One block per option: the row's identity, the whole file's SHA-256, its
 * halfwords, and the 32-bit words they change (none, if the halfwords are
 * code). A new disc needs this block and nothing else here. The order here
 * need not be the catalog's: rows are found by their identity. The lines that
 * only name an option keep a place for work under way, so that branches merge
 * without a conflict: put your block directly under its name. An option that
 * changes Speed Devils' rows wraps these three in #if and #else. */
static const struct spec_entry spec[] = {
    /* --speed-devils */
#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
    /* docs/cdda-speed-devils-music-study.md 7.2: the race block and the
     * fixed places of the race recorder and the ghost; then block 0, the
     * picture block's place in both loaders and the menus' page block. */
    {"T17702N   ", "V1.004", 'U', 3564486u, 0x5cc79176u,
        "622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd",
        EDITS({0x00E19E, 0x0090, 0x008B}, {0x050FEE, 0x4C0B, 0xD0A8}, {0x05117E, 0x4C0B, 0xD044},
              {0x051290, 0x0009, 0x0000}, {0x051292, 0x0009, 0x8C27}, {0x053800, 0x4C0B, 0xD02E},
              {0x0538BC, 0x0009, 0x0000}, {0x0538BE, 0x0009, 0x8C29}, {0x00E19A, 0x0006, 0x0008},
              {0x0057E8, 0xE4FA, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE4FA, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A4300, 0x8D80, 0xA000}, {0x0A4302, 0x005B, 0x0058}),
        LITERALS({0x00E19C, 0x00900000u, 0x008b0000u}, {0x051290, 0x00090009u, 0x8c270000u},
                 {0x0538BC, 0x00090009u, 0x8c290000u}, {0x00E198, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e4fau, 0x8cfe0000u}, {0x005C38, 0x8c01e4fau, 0x8cfe0000u},
                 {0x0A4300, 0x005b8d80u, 0x0058a000u})},
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a",
        EDITS({0x00E33E, 0x0090, 0x008B}, {0x05114E, 0x4C0B, 0xD0A8}, {0x0512DE, 0x4C0B, 0xD044},
              {0x0513F0, 0x0009, 0x0000}, {0x0513F2, 0x0009, 0x8C27}, {0x053960, 0x4C0B, 0xD02E},
              {0x053A1C, 0x0009, 0x0000}, {0x053A1E, 0x0009, 0x8C29}, {0x00E33A, 0x0006, 0x0008},
              {0x0057E8, 0xE69A, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE69A, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A6260, 0x8D80, 0xA000}, {0x0A6262, 0x005B, 0x0058}),
        LITERALS({0x00E33C, 0x00900000u, 0x008b0000u}, {0x0513F0, 0x00090009u, 0x8c270000u},
                 {0x053A1C, 0x00090009u, 0x8c290000u}, {0x00E338, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e69au, 0x8cfe0000u}, {0x005C38, 0x8c01e69au, 0x8cfe0000u},
                 {0x0A6260, 0x005b8d80u, 0x0058a000u})},
    {"T17702M   ", "V1.005", 'J', 3564678u, 0x6d8d7037u,
        "ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7",
        EDITS({0x00E17E, 0x0090, 0x008B}, {0x05098E, 0x4C0B, 0xD0A8}, {0x050B1E, 0x4C0B, 0xD044},
              {0x050C30, 0x0009, 0x0000}, {0x050C32, 0x0009, 0x8C27}, {0x0531A0, 0x4C0B, 0xD02E},
              {0x05325C, 0x0009, 0x0000}, {0x05325E, 0x0009, 0x8C29}, {0x00E17A, 0x0006, 0x0008},
              {0x0057E8, 0xE4DA, 0x0000}, {0x0057EA, 0x8C01, 0x8CFE}, {0x00575C, 0x430B, 0x6033},
              {0x0057C4, 0x430B, 0x0009}, {0x005B40, 0x420B, 0x0009}, {0x005C38, 0xE4DA, 0x0000},
              {0x005C3A, 0x8C01, 0x8CFE}, {0x005BD0, 0x430B, 0x6033}, {0x005EB0, 0x430B, 0x0009},
              {0x0A4220, 0x8D80, 0xA000}, {0x0A4222, 0x005B, 0x0058}),
        LITERALS({0x00E17C, 0x00900000u, 0x008b0000u}, {0x050C30, 0x00090009u, 0x8c270000u},
                 {0x05325C, 0x00090009u, 0x8c290000u}, {0x00E178, 0x00066800u, 0x00086800u},
                 {0x0057E8, 0x8c01e4dau, 0x8cfe0000u}, {0x005C38, 0x8c01e4dau, 0x8cfe0000u},
                 {0x0A4220, 0x005b8d80u, 0x0058a000u})},
#else
    /* docs/cdda-speed-devils-5b-spec.md: the two size words side by side. */
    {"T17702N   ", "V1.004", 'U', 3564486u, 0x5cc79176u,
        "622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd",
        EDITS({0x00E198, 0x6800, 0x6000}, {0x00E19E, 0x0090, 0x008C}),
        LITERALS({0x00E198, 0x00066800u, 0x00066000u}, {0x00E19C, 0x00900000u, 0x008c0000u})},
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        "4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a",
        EDITS({0x00E33E, 0x0090, 0x008C}),
        LITERALS({0x00E338, 0x00066800u, 0x00066800u}, {0x00E33C, 0x00900000u, 0x008c0000u})},
    {"T17702M   ", "V1.005", 'J', 3564678u, 0x6d8d7037u,
        "ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7",
        EDITS({0x00E178, 0x6800, 0x6000}, {0x00E17E, 0x0090, 0x008C}),
        LITERALS({0x00E178, 0x00066800u, 0x00066000u}, {0x00E17C, 0x00900000u, 0x008c0000u})},
#endif
    /* --sg2 */
#if defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2
    /* docs/cdda-sg2-plasma-study.md 6.1: the translucent list's size; the new
     * end word over two padding halfwords; the start-up's literal, which
     * named crt0's end word, names the new word (load 8C010000). */
    {"6107181   ", "V1.000", 'J', 9513816u, 0x780dcabau,
        "21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f",
        EDITS({0x7F68DC, 0x7000, SG2_LIST & 0xFFFFu}, {0x7F68DE, 0x0017, 0x0016}, {0x852DAC, 0x0900, 0x2B40},
              {0x852DAE, 0x0900, 0x8C92}, {0x852DCC, 0x0594, 0x2DAC}, {0x852DCE, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68DC, 0x00177000u, SG2_LIST}, {0x852DAC, 0x09000900u, 0x8c922b40u},
                 {0x852DCC, 0x8c0a0594u, 0x8c862dacu}), .pad = 0x852DAC},
    {"T1204M    ", "V1.002", 'J', 9514072u, 0x3235bbf6u,
        "7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037",
        EDITS({0x7F68DC, 0x7000, SG2_LIST & 0xFFFFu}, {0x7F68DE, 0x0017, 0x0016}, {0x852D8C, 0x0900, 0x2C40},
              {0x852D8E, 0x0900, 0x8C92}, {0x852DAC, 0x05D4, 0x2D8C}, {0x852DAE, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68DC, 0x00177000u, SG2_LIST}, {0x852D8C, 0x09000900u, 0x8c922c40u},
                 {0x852DAC, 0x8c0a05d4u, 0x8c862d8cu}), .pad = 0x852D8C},
    {"T1207N    ", "V1.001", 'U', 9514104u, 0x0b9bd71cu,
        "925624720fa1825f9b107cbe860e168ae391f78046df8c3516a1e4a9dc9d493d",
        EDITS({0x7F68BC, 0x7000, SG2_LIST & 0xFFFFu}, {0x7F68BE, 0x0017, 0x0016}, {0x852D6C, 0x0900, 0x2C60},
              {0x852D6E, 0x0900, 0x8C92}, {0x852D8C, 0x06B4, 0x2D6C}, {0x852D8E, 0x8C0A, 0x8C86}),
        LITERALS({0x7F68BC, 0x00177000u, SG2_LIST}, {0x852D6C, 0x09000900u, 0x8c922c60u},
                 {0x852D8C, 0x8c0a06b4u, 0x8c862d6cu}), .pad = 0x852D6C},
#endif
    /* --viva */
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 2: the pool's RAM end. */
    {"T-45003D50", "V1.002", 'E', 1581356u, 0x148a42b9u,
        "de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c",
        EDITS({0x0A15FE, 0x0D00, 0x0CFF}), LITERALS({0x0A15FC, 0x0d000000u, 0x0cff0000u})},
#endif
    /* --space-race */
#if defined(KUI_NATIVE_SPACE_RACE_FIT) && KUI_NATIVE_SPACE_RACE_FIT
    /* docs/cdda-looney-tunes-l1-spec.md 3.2: SPACERACE.BIN, the disc's
     * second program; the first pool request 290,880 bytes smaller. */
    {"T15108D   ", "V1.001", 'E', 2217196u, 0xbdded551u,
        "9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10",
        EDITS({0x068954, 0x8800, 0x17C0}, {0x068956, 0xFFFF, 0xFFFB}),
        LITERALS({0x068954, 0xffff8800u, 0xfffb17c0u})},
#endif
    /* --space-race-us */
#if defined(KUI_NATIVE_SPACE_RACE_US_FIT) && KUI_NATIVE_SPACE_RACE_US_FIT
    {"T15116N   ", "V1.000", 'U', 2225388u, 0xd530f1a4u,
        "c2d6f81fd816f621eccada7a99a8b3a3f78c4f41087620faeda9545ddbc42465",
        EDITS({0x068DD4, 0x8800, 0x17C0}, {0x068DD6, 0xFFFF, 0xFFFB}), LITERALS({0x068DD4, 0xffff8800u, 0xfffb17c0u})},
#endif
    /* --yamazaki */
#if defined(KUI_NATIVE_YAMAZAKI_FIT) && KUI_NATIVE_YAMAZAKI_FIT
    /* docs/cdda-yamazaki-study.md 7.2: the 3D work area 262,144 bytes smaller. */
    {"HDR-0050  ", "V1.005", 'J', 911140u, 0xd6a1cbd6u,
        "54361edb729359e9d9440fc14dccd87514f5556b666d13b99a45f2e756b7943c",
        EDITS({0x002182, 0x0040, 0x003C}), LITERALS({0x002180, 0x00400000u, 0x003c0000u})},
#endif
    /* --plasma-e */
#if defined(KUI_NATIVE_PLASMA_E) && KUI_NATIVE_PLASMA_E
    /* docs/cdda-nine-mb-programs-study.md 7.2: design M's six halfwords at
     * Plasma Sword (Europe)'s places. */
    {"T7005D  50", "V1.001", 'E', 9518936u, 0xf28415d1u,
        "ece7c3532e3e8bf753bb870e1b17ec97c30c5c647832cb94cc4411f4ddfbde11",
        EDITS({0x7F6FA0, 0x7000, SG2_LIST & 0xFFFFu}, {0x7F6FA2, 0x0017, 0x0016}, {0x85368C, 0x0900, 0x3F40},
              {0x85368E, 0x0900, 0x8C92}, {0x8536AC, 0x06B4, 0x368C}, {0x8536AE, 0x8C0A, 0x8C86}),
        LITERALS({0x7F6FA0, 0x00177000u, SG2_LIST}, {0x85368C, 0x09000900u, 0x8c923f40u},
                 {0x8536AC, 0x8c0a06b4u, 0x8c86368cu}), .pad = 0x85368C},
#endif
    /* --sound-rows */
#if defined(KUI_NATIVE_SOUND_ROWS) && KUI_NATIVE_SOUND_ROWS
    /* docs/cdda-sound-memory-games-study.md 8.3: our own code in the game's
     * read routine (docs/evidence/cdda-sound-memory-games-study/read_rows.py
     * writes the halfwords), and the literal that names the sound library's
     * writer instead of a divide helper. */
    {"T-9702D-50", "V1.009", 'E', 1888290u, 0x55e9b520u,
        "d6e4e74828281cd06366c5d19d8b30d33c016677288a1bed243ab187443e8c2c",
        EDITS(
            {0x089126, 0xD324, 0x6D63}, {0x089128, 0x6163, 0x6853}, {0x08912A, 0x430B, 0x7B1F},
            {0x08912C, 0x6053, 0xE0E0}, {0x08912E, 0x6D03, 0x2B09}, {0x089130, 0x2DD8, 0x3D82},
            {0x089132, 0x8D05, 0x8900}, {0x089134, 0x6053, 0x68D3}, {0x089136, 0x6463, 0x60C3},
            {0x089138, 0x345C, 0x66B3}, {0x08913A, 0x34D8, 0xD321}, {0x08913C, 0xA001, 0xE501},
            {0x08913E, 0x6143, 0x430B}, {0x089140, 0x6163, 0x049E}, {0x089142, 0xD31E, 0x2008},
            {0x089144, 0x430B, 0x8B52}, {0x089146, 0x0009, 0x64A3}, {0x089148, 0x2DD8, 0xD365},
            {0x08914A, 0x8F0C, 0x6043}, {0x08914C, 0x6803, 0x4008}, {0x08914E, 0xD31C, 0x4011},
            {0x089150, 0x60C3, 0x8900}, {0x089152, 0x66A3, 0xD31A}, {0x089154, 0x6583, 0x65B3},
            {0x089158, 0x049E, 0x6683}, {0x08915A, 0x2008, 0x3A8C}, {0x08915C, 0x8955, 0x3D88},
            {0x08915E, 0x9419, 0x2DD8}, {0x089160, 0xD518, 0x8BE6}, {0x089162, 0xA045, 0xA052},
            {0x0891BC, 0xA4F4, 0x1E34}, {0x0891BE, 0x8C09, 0x8C0A}
            PICTURE({0x1A649C, 0x4E0B, 0x0009})),
        LITERALS({0x0891BC, 0x8c09a4f4u, 0x8c0a1e34u})},
    {"T-9702N   ", "V1.020", 'U', 1888290u, 0x55e9b520u,
        "d6e4e74828281cd06366c5d19d8b30d33c016677288a1bed243ab187443e8c2c",
        EDITS(
            {0x089126, 0xD324, 0x6D63}, {0x089128, 0x6163, 0x6853}, {0x08912A, 0x430B, 0x7B1F},
            {0x08912C, 0x6053, 0xE0E0}, {0x08912E, 0x6D03, 0x2B09}, {0x089130, 0x2DD8, 0x3D82},
            {0x089132, 0x8D05, 0x8900}, {0x089134, 0x6053, 0x68D3}, {0x089136, 0x6463, 0x60C3},
            {0x089138, 0x345C, 0x66B3}, {0x08913A, 0x34D8, 0xD321}, {0x08913C, 0xA001, 0xE501},
            {0x08913E, 0x6143, 0x430B}, {0x089140, 0x6163, 0x049E}, {0x089142, 0xD31E, 0x2008},
            {0x089144, 0x430B, 0x8B52}, {0x089146, 0x0009, 0x64A3}, {0x089148, 0x2DD8, 0xD365},
            {0x08914A, 0x8F0C, 0x6043}, {0x08914C, 0x6803, 0x4008}, {0x08914E, 0xD31C, 0x4011},
            {0x089150, 0x60C3, 0x8900}, {0x089152, 0x66A3, 0xD31A}, {0x089154, 0x6583, 0x65B3},
            {0x089158, 0x049E, 0x6683}, {0x08915A, 0x2008, 0x3A8C}, {0x08915C, 0x8955, 0x3D88},
            {0x08915E, 0x9419, 0x2DD8}, {0x089160, 0xD518, 0x8BE6}, {0x089162, 0xA045, 0xA052},
            {0x0891BC, 0xA4F4, 0x1E34}, {0x0891BE, 0x8C09, 0x8C0A}
            PICTURE({0x1A649C, 0x4E0B, 0x0009})),
        LITERALS({0x0891BC, 0x8c09a4f4u, 0x8c0a1e34u})},
    {"T40602N   ", "V1.004", 'U', 3332420u, 0x711a898au,
        "02c3a4d11ab7814e42bdb0d9de086b4a330bc0f1e73f3ab41b52b01ebbafad2e",
        EDITS(
            {0x09CDB0, 0x52F2, 0x6EF3}, {0x09CDB2, 0x6423, 0x7E3B}, {0x09CDB4, 0x55F4, 0xE0E0},
            {0x09CDB6, 0xD72B, 0x2E09}, {0x09CDB8, 0x470B, 0x58F4}, {0x09CDBA, 0x0009, 0x51F2},
            {0x09CDBC, 0x035A, 0x3182}, {0x09CDBE, 0x51F4, 0x8900}, {0x09CDC0, 0x0317, 0x6813},
            {0x09CDC2, 0x011A, 0xD122}, {0x09CDC4, 0x3218, 0x60F2}, {0x09CDC6, 0x1F26, 0x4008},
            {0x09CDC8, 0x51F6, 0x041E}, {0x09CDCA, 0x2118, 0xD127}, {0x09CDCC, 0x890E, 0xE501},
            {0x09CDCE, 0x51F2, 0x410B}, {0x09CDD0, 0x52F6, 0x66E3}, {0x09CDD2, 0x3128, 0x2008},
            {0x09CDD4, 0x52F4, 0x8B2A}, {0x09CDD6, 0x312C, 0x54F1}, {0x09CDD8, 0x1F15, 0xD174},
            {0x09CDDA, 0x54F5, 0x6043}, {0x09CDDC, 0x55F4, 0x4008}, {0x09CDDE, 0xD321, 0x4011},
            {0x09CDE0, 0x430B, 0x8900}, {0x09CDE2, 0x0009, 0xD120}, {0x09CDE4, 0x025A, 0x65E3},
            {0x09CDE6, 0x1F23, 0x410B}, {0x09CDE8, 0xA007, 0x6683}, {0x09CDEA, 0x0009, 0x51F1},
            {0x09CDEC, 0x54F2, 0x318C}, {0x09CDEE, 0x55F4, 0x1F11}, {0x09CDF0, 0xD31C, 0x51F2},
            {0x09CDF2, 0x430B, 0x3188}, {0x09CDF4, 0x0009, 0x1F12}, {0x09CDF6, 0x025A, 0x2118},
            {0x09CDF8, 0x1F23, 0x8BDF}, {0x09CDFA, 0x51F6, 0xA0BE}, {0x09CDFC, 0x2118, 0x0009},
            {0x09CE64, 0x8D38, 0x2328}),
        LITERALS({0x09CE64, 0x8c168d38u, 0x8c162328u})},
    {"T22901N   ", "V1.007", 'U', 815104u, 0xf918aae8u,
        "6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56",
        EDITS(
            {0x0537CA, 0xD310, 0xA021}, {0x0537CC, 0x6163, 0x6E63}, {0x053810, 0x0009, 0x6953},
            {0x053812, 0x0009, 0x7D1F}, {0x053814, 0x0009, 0xE0E0}, {0x053816, 0x0009, 0x2D09},
            {0x053818, 0x0009, 0x3E92}, {0x05381A, 0x0009, 0x8900}, {0x05381C, 0x0009, 0x69E3},
            {0x05381E, 0x0009, 0x60B3}, {0x053820, 0x6163, 0x66D3}, {0x053822, 0xD328, 0xD329},
            {0x053824, 0x430B, 0xE501}, {0x053826, 0x0009, 0x430B}, {0x053828, 0xD827, 0x04AE},
            {0x05382A, 0x2EE8, 0x2008}, {0x05382C, 0x8F09, 0x8B26}, {0x05382E, 0x6903, 0x64C3},
            {0x053830, 0x60B3, 0xD327}, {0x053832, 0x6593, 0x6043}, {0x053834, 0x66C3, 0x4008},
            {0x053836, 0x480B, 0x4011}, {0x053838, 0x04AE, 0x8900}, {0x05383A, 0x2008, 0xD322},
            {0x05383C, 0x8929, 0x65D3}, {0x05383E, 0xA01D, 0x430B}, {0x053840, 0x0009, 0x6693},
            {0x053842, 0xD322, 0x3C9C}, {0x053844, 0xE500, 0x3E98}, {0x053846, 0x66E3, 0x2EE8},
            {0x053848, 0x430B, 0x8BE6}, {0x05384A, 0x64F2, 0xA022}, {0x05384C, 0x79FF, 0x0009},
            {0x0538C4, 0x83B8, 0xAF86}
            ROOM({0x005C0C, 0x0000, 0xC000}, {0x005C0E, 0x000E, 0x000D}, {0x07FA12, 0x0CC0, 0x0CC1})),
        LITERALS({0x0538C4, 0x8c0783b8u, 0x8c07af86u}
            ROOM({0x005C0C, 0x000e0000u, 0x000dc000u}, {0x07FA10, 0x0cc00000u, 0x0cc10000u}))},
    {"T22901D 50", "V1.010", 'E', 840576u, 0x702d56a6u,
        "3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d",
        EDITS(
            {0x056FEA, 0xD310, 0xA021}, {0x056FEC, 0x6163, 0x6E63}, {0x057030, 0x0009, 0x6953},
            {0x057032, 0x0009, 0x7D1F}, {0x057034, 0x0009, 0xE0E0}, {0x057036, 0x0009, 0x2D09},
            {0x057038, 0x0009, 0x3E92}, {0x05703A, 0x0009, 0x8900}, {0x05703C, 0x0009, 0x69E3},
            {0x05703E, 0x0009, 0x60B3}, {0x057040, 0x6163, 0x66D3}, {0x057042, 0xD328, 0xD329},
            {0x057044, 0x430B, 0xE501}, {0x057046, 0x0009, 0x430B}, {0x057048, 0xD827, 0x04AE},
            {0x05704A, 0x2EE8, 0x2008}, {0x05704C, 0x8F09, 0x8B26}, {0x05704E, 0x6903, 0x64C3},
            {0x057050, 0x60B3, 0xD327}, {0x057052, 0x6593, 0x6043}, {0x057054, 0x66C3, 0x4008},
            {0x057056, 0x480B, 0x4011}, {0x057058, 0x04AE, 0x8900}, {0x05705A, 0x2008, 0xD322},
            {0x05705C, 0x8929, 0x65D3}, {0x05705E, 0xA01D, 0x430B}, {0x057060, 0x0009, 0x6693},
            {0x057062, 0xD322, 0x3C9C}, {0x057064, 0xE500, 0x3E98}, {0x057066, 0x66E3, 0x2EE8},
            {0x057068, 0x430B, 0x8BE6}, {0x05706A, 0x64F2, 0xA022}, {0x05706C, 0x79FF, 0x0009},
            {0x0570E4, 0xC8F8, 0xF516}
            ROOM({0x005DCC, 0x0000, 0xA000}, {0x005DCE, 0x000E, 0x000D}, {0x084D68, 0x0000, 0x8000},
                 {0x084D6A, 0x0CC0, 0x0CC1})),
        LITERALS({0x0570E4, 0x8c07c8f8u, 0x8c07f516u}
            ROOM({0x005DCC, 0x000e0000u, 0x000da000u}, {0x084D68, 0x0cc00000u, 0x0cc18000u}))},
    {"T-9702N   ", "V1.002", 'U', 1922582u, 0x0bd36dcbu,
        "5749211daa4bb371e4d9da4f600bcda38fb5b4c1b1450762f72a58ef337fb1dc",
        EDITS(
            {0x0AA358, 0xD214, 0x6D63}, {0x0AA35A, 0x6163, 0x6943}, {0x0AA35C, 0x420B, 0x7B1F},
            {0x0AA35E, 0x6043, 0xE0E0}, {0x0AA360, 0x6D03, 0x2B09}, {0x0AA362, 0x2DD8, 0x3D92},
            {0x0AA364, 0x8D05, 0x8900}, {0x0AA366, 0x6043, 0x69D3}, {0x0AA368, 0x6563, 0x66B3},
            {0x0AA36A, 0x354C, 0xD312}, {0x0AA36C, 0x35D8, 0xE501}, {0x0AA36E, 0xA001, 0x430B},
            {0x0AA370, 0x6153, 0x64A3}, {0x0AA372, 0x6163, 0x2008}, {0x0AA374, 0xD30E, 0x8B43},
            {0x0AA376, 0x430B, 0xD335}, {0x0AA378, 0x0009, 0x64C3}, {0x0AA37A, 0xD80E, 0x65B3},
            {0x0AA37C, 0x2DD8, 0x430B}, {0x0AA37E, 0x8F1F, 0x6693}, {0x0AA380, 0x6903, 0x3C9C},
            {0x0AA382, 0x6593, 0x3D98}, {0x0AA384, 0x66C3, 0x2DD8}, {0x0AA386, 0x480B, 0x8BEC},
            {0x0AA388, 0x64A3, 0xA048}, {0x0AA38A, 0x2008, 0x0009})},
#endif
    /* --sound-rows-2 */
#if defined(KUI_NATIVE_SOUND_ROWS2) && KUI_NATIVE_SOUND_ROWS2
    /* docs/cdda-few-tracks-failures.md: the same change in five more programs
     * (docs/evidence/cdda-sound-memory-2-build/rows.py writes the halfwords),
     * and in Arabian Nights the longwords of its opaque drawing list. */
    {"T-9703N   ", "V2.000", 'U', 2510532u, 0x8781a65eu,
        "0eea12c5c56613388098d2acbd9e9ab9d1deaf37fe15bd1bee6799750f206c5e",
        EDITS(
            {0x0AA280, 0xD320, 0x6D63}, {0x0AA282, 0x6163, 0x6853}, {0x0AA284, 0x430B, 0x7B1F},
            {0x0AA286, 0x6053, 0xE0E0}, {0x0AA288, 0x6D03, 0x2B09}, {0x0AA28A, 0x2DD8, 0x3D82},
            {0x0AA28C, 0x8D05, 0x8900}, {0x0AA28E, 0x6053, 0x68D3}, {0x0AA290, 0x6463, 0x60C3},
            {0x0AA292, 0x345C, 0x66B3}, {0x0AA294, 0x34D8, 0xD31D}, {0x0AA296, 0xA001, 0xE501},
            {0x0AA298, 0x6143, 0x430B}, {0x0AA29A, 0x6163, 0x049E}, {0x0AA29C, 0xD31A, 0x2008},
            {0x0AA29E, 0x430B, 0x8B4F}, {0x0AA2A0, 0x0009, 0x64A3}, {0x0AA2A2, 0x2DD8, 0xD342},
            {0x0AA2A4, 0x8F0C, 0x6043}, {0x0AA2A6, 0x6803, 0x4008}, {0x0AA2A8, 0xD318, 0x4011},
            {0x0AA2AA, 0x60C3, 0x8900}, {0x0AA2AC, 0x66A3, 0xD315}, {0x0AA2AE, 0x6583, 0x65B3},
            {0x0AA2B2, 0x049E, 0x6683}, {0x0AA2B4, 0x2008, 0x3A8C}, {0x0AA2B6, 0x8952, 0x3D88},
            {0x0AA2B8, 0x9422, 0x2DD8}, {0x0AA2BA, 0xD515, 0x8BE6}, {0x0AA2BC, 0xA042, 0xA04F},
            {0x0AA304, 0x6224, 0x0886}, {0x0AA306, 0x8C0B, 0x8C0C}),
        LITERALS({0x0AA304, 0x8c0b6224u, 0x8c0c0886u})},
    {"T-9703N   ", "V1.002", 'U', 2525092u, 0x3209e0dfu,
        "3bfd2c609274cd1f948872cc22a15ca5620d2a6d98bc0ce48b563150a4d3fb4f",
        EDITS(
            {0x0AB7A0, 0xD320, 0x6D63}, {0x0AB7A2, 0x6163, 0x6853}, {0x0AB7A4, 0x430B, 0x7B1F},
            {0x0AB7A6, 0x6053, 0xE0E0}, {0x0AB7A8, 0x6D03, 0x2B09}, {0x0AB7AA, 0x2DD8, 0x3D82},
            {0x0AB7AC, 0x8D05, 0x8900}, {0x0AB7AE, 0x6053, 0x68D3}, {0x0AB7B0, 0x6463, 0x60C3},
            {0x0AB7B2, 0x345C, 0x66B3}, {0x0AB7B4, 0x34D8, 0xD31D}, {0x0AB7B6, 0xA001, 0xE501},
            {0x0AB7B8, 0x6143, 0x430B}, {0x0AB7BA, 0x6163, 0x049E}, {0x0AB7BC, 0xD31A, 0x2008},
            {0x0AB7BE, 0x430B, 0x8B4F}, {0x0AB7C0, 0x0009, 0x64A3}, {0x0AB7C2, 0x2DD8, 0xD342},
            {0x0AB7C4, 0x8F0C, 0x6043}, {0x0AB7C6, 0x6803, 0x4008}, {0x0AB7C8, 0xD318, 0x4011},
            {0x0AB7CA, 0x60C3, 0x8900}, {0x0AB7CC, 0x66A3, 0xD315}, {0x0AB7CE, 0x6583, 0x65B3},
            {0x0AB7D2, 0x049E, 0x6683}, {0x0AB7D4, 0x2008, 0x3A8C}, {0x0AB7D6, 0x8952, 0x3D88},
            {0x0AB7D8, 0x9422, 0x2DD8}, {0x0AB7DA, 0xD515, 0x8BE6}, {0x0AB7DC, 0xA042, 0xA04F},
            {0x0AB824, 0x7740, 0x1500}, {0x0AB826, 0x8C0B, 0x8C0C}),
        LITERALS({0x0AB824, 0x8c0b7740u, 0x8c0c1500u})},
    {"T-9703D-50", "V1.006", 'E', 2521060u, 0xf58d2338u,
        "77107f674615c4939e4082e70233b8ec58c9f3de7c6a552082afb36c165b30a5",
        EDITS(
            {0x0AA2C0, 0xD320, 0x6D63}, {0x0AA2C2, 0x6163, 0x6853}, {0x0AA2C4, 0x430B, 0x7B1F},
            {0x0AA2C6, 0x6053, 0xE0E0}, {0x0AA2C8, 0x6D03, 0x2B09}, {0x0AA2CA, 0x2DD8, 0x3D82},
            {0x0AA2CC, 0x8D05, 0x8900}, {0x0AA2CE, 0x6053, 0x68D3}, {0x0AA2D0, 0x6463, 0x60C3},
            {0x0AA2D2, 0x345C, 0x66B3}, {0x0AA2D4, 0x34D8, 0xD31D}, {0x0AA2D6, 0xA001, 0xE501},
            {0x0AA2D8, 0x6143, 0x430B}, {0x0AA2DA, 0x6163, 0x049E}, {0x0AA2DC, 0xD31A, 0x2008},
            {0x0AA2DE, 0x430B, 0x8B4F}, {0x0AA2E0, 0x0009, 0x64A3}, {0x0AA2E2, 0x2DD8, 0xD342},
            {0x0AA2E4, 0x8F0C, 0x6043}, {0x0AA2E6, 0x6803, 0x4008}, {0x0AA2E8, 0xD318, 0x4011},
            {0x0AA2EA, 0x60C3, 0x8900}, {0x0AA2EC, 0x66A3, 0xD315}, {0x0AA2EE, 0x6583, 0x65B3},
            {0x0AA2F2, 0x049E, 0x6683}, {0x0AA2F4, 0x2008, 0x3A8C}, {0x0AA2F6, 0x8952, 0x3D88},
            {0x0AA2F8, 0x9422, 0x2DD8}, {0x0AA2FA, 0xD515, 0x8BE6}, {0x0AA2FC, 0xA042, 0xA04F},
            {0x0AA344, 0x6260, 0xF650}),
        LITERALS({0x0AA344, 0x8c0b6260u, 0x8c0bf650u})},
    {"T9712N    ", "V1.001", 'U', 1955320u, 0x247c466eu,
        "342a9a097c387800d2df7ff017e5cca7164a751756006fea65a885523bc35007",
        EDITS(
            {0x105AFE, 0xD33F, 0x6A63}, {0x105B00, 0x6463, 0x7D1F}, {0x105B02, 0x6583, 0xE0E0},
            {0x105B04, 0x430B, 0x2D09}, {0x105B06, 0x0009, 0xD03E}, {0x105B08, 0x025A, 0x400B},
            {0x105B0A, 0x0287, 0xE401}, {0x105B0C, 0x6A63, 0xD039}, {0x105B0E, 0x011A, 0x4B08},
            {0x105B10, 0x3A18, 0x0BBE}, {0x105B12, 0x2AA8, 0x3A82}, {0x105B14, 0x8905, 0x8900},
            {0x105B16, 0x36A8, 0x68A3}, {0x105B18, 0x6463, 0x64B3}, {0x105B1A, 0x6583, 0x66D3},
            {0x105B1C, 0x348C, 0xD339}, {0x105B1E, 0xA002, 0x430B}, {0x105B20, 0x0009, 0xE501},
            {0x105B22, 0x6463, 0x2008}, {0x105B24, 0x6583, 0x8B3F}, {0x105B26, 0x430B, 0x64C3},
            {0x105B28, 0x0009, 0xD338}, {0x105B2A, 0x095A, 0x6043}, {0x105B2C, 0xD834, 0x4008},
            {0x105B2E, 0xE401, 0x4011}, {0x105B30, 0x480B, 0x8900}, {0x105B32, 0x0009, 0xD332},
            {0x105B34, 0x2AA8, 0x65D3}, {0x105B36, 0x8B13, 0x430B}, {0x105B38, 0xD132, 0x6683},
            {0x105B3A, 0xD02E, 0x3C8C}, {0x105B3C, 0x4B08, 0x3A88}, {0x105B3E, 0x6593, 0x2AA8},
            {0x105B40, 0x66C3, 0x8BE7}, {0x105B42, 0x04BE, 0xA046}, {0x105B44, 0x410B, 0x0009},
            {0x105BFC, 0x4B38, 0xC0F0}, {0x105BFE, 0x8C12, 0x8C11}),
        LITERALS({0x105BFC, 0x8c124b38u, 0x8c11c0f0u})},
    {"T41405N   ", "V1.001", 'U', 759680u, 0x2555b9c2u,
        "b3bdfc13f64bcb9894f3b357a96ce09abe16f5e49ae044e984e045963f8f34e1",
        EDITS(
            {0x059498, 0xB290, 0x9290}, {0x096400, 0xD345, 0x6B63}, {0x096402, 0x430B, 0x7D1F},
            {0x096404, 0x6583, 0xE0E0}, {0x096406, 0x025A, 0x2D09}, {0x096408, 0x0287, 0xD044},
            {0x09640A, 0x6B63, 0x400B}, {0x09640C, 0x011A, 0xE401}, {0x09640E, 0x3B18, 0xD040},
            {0x096410, 0x2BB8, 0x4A08}, {0x096412, 0x8D04, 0x0AAE}, {0x096414, 0x6583, 0x3B82},
            {0x096416, 0x36B8, 0x8900}, {0x096418, 0x6463, 0x68B3}, {0x09641A, 0xA001, 0x64A3},
            {0x09641C, 0x348C, 0x66D3}, {0x09641E, 0x6463, 0xD340}, {0x096422, 0x0009, 0xE501},
            {0x096424, 0x095A, 0x2008}, {0x096426, 0xD83D, 0x8B4D}, {0x096428, 0x480B, 0x64C3},
            {0x09642A, 0xE401, 0xD33F}, {0x09642C, 0x2BB8, 0x6043}, {0x09642E, 0x8B17, 0x4008},
            {0x096430, 0x4A08, 0x4011}, {0x096432, 0xD13B, 0x8900}, {0x096434, 0xD036, 0xD338},
            {0x096436, 0x6593, 0x65D3}, {0x096438, 0x66C3, 0x430B}, {0x09643A, 0x410B, 0x6683},
            {0x09643C, 0x04AE, 0x3C8C}, {0x09643E, 0x6103, 0x3B88}, {0x096440, 0x2118, 0x2BB8},
            {0x096442, 0x8955, 0x8BE7}, {0x096444, 0x480B, 0xA054}, {0x096446, 0xE400, 0x0009},
            {0x096518, 0x7868, 0xF4F0}, {0x09651A, 0x8C0B, 0x8C0A}),
        LITERALS({0x059498, 0x0008b290u, 0x00089290u}, {0x096518, 0x8c0b7868u, 0x8c0af4f0u})},
    /* What Lodoss War's main block leaves of its pool. */
    {"T27903M   ", "V1.001", 'J', 3483108u, 0x55d54262u,
        "5913dd370402e25e604cd2ac53cc59c5ea5080a06691ec8e2e8d07e575456273",
        EDITS({0x00073C, 0x0B84, 0x8B84}, {0x00073E, 0x000E, 0x0012}), LITERALS({0x00073C, 0x000e0b84u, 0x00128b84u})},
#endif
    /* --nba-showtime */
#if defined(KUI_NATIVE_NBA_SHOWTIME) && KUI_NATIVE_NBA_SHOWTIME
    /* docs/cdda-nba-showtime.md: the same change, one program on two discs
     * (docs/evidence/cdda-nba-showtime-build/rows.py writes the halfwords). */
    {"T-9706N   ", "V1.003", 'U', 3175076u, 0x26543994u,
        "80261f3bb758cef39913be45f1e24bfb991f5770b059aab6fd05abad88045c9d",
        EDITS(
            {0x0D0652, 0x2312, 0x0009},
            {0x0E9E80, 0x51F8, 0xA022}, {0x0E9E82, 0x50F6, 0x0009}, {0x0E9EC8, 0x0009, 0xD31E},
            {0x0E9ECA, 0x0009, 0x430B}, {0x0E9ECC, 0x0009, 0xE401}, {0x0E9ECE, 0x0009, 0x52F8},
            {0x0E9ED0, 0x0009, 0x51F6}, {0x0E9ED2, 0x0009, 0x3212}, {0x0E9ED4, 0x0009, 0x8B00},
            {0x0E9ED6, 0x0009, 0x6213}, {0x0E9ED8, 0x0009, 0x1F27}, {0x0E9EDA, 0x0009, 0x56F3},
            {0x0E9EDC, 0x0009, 0x761F}, {0x0E9EDE, 0x0009, 0xE0E0}, {0x0E9EE0, 0x51F8, 0x2609},
            {0x0E9EE2, 0x50F6, 0x1F63}, {0x0E9EE4, 0xD216, 0x54FA}, {0x0E9EE6, 0x420B, 0x4408},
            {0x0E9EE8, 0x0009, 0xD017}, {0x0E9EEA, 0x1F07, 0x044E}, {0x0E9EEC, 0xE401, 0xD317},
            {0x0E9EEE, 0xD315, 0x430B}, {0x0E9EF0, 0x430B, 0xE501}, {0x0E9EF2, 0x0009, 0x2008},
            {0x0E9EF4, 0x52F4, 0x8B46}, {0x0E9EF6, 0x2228, 0x54F9}, {0x0E9EF8, 0x8B32, 0x6043},
            {0x0E9EFA, 0x56F9, 0x4008}, {0x0E9EFC, 0x55F7, 0xD353}, {0x0E9EFE, 0x54FA, 0x4011},
            {0x0E9F00, 0x4408, 0x8900}, {0x0E9F02, 0xD011, 0xD30F}, {0x0E9F04, 0x044E, 0x55F3},
            {0x0E9F06, 0xD311, 0x430B}, {0x0E9F08, 0x430B, 0x56F7}, {0x0E9F0A, 0x0009, 0x52F7},
            {0x0E9F0C, 0x2008, 0x51F9}, {0x0E9F0E, 0x8908, 0x312C}, {0x0E9F10, 0xE400, 0x1F19},
            {0x0E9F12, 0xD30C, 0x51F8}, {0x0E9F14, 0x430B, 0x3128}, {0x0E9F16, 0x0009, 0x2118},
            {0x0E9F18, 0xE000, 0x8FD9}, {0x0E9F1A, 0x7F2C, 0x1F18}, {0x0E9F1C, 0x4F26, 0xA07D},
            {0x0E9F1E, 0x000B, 0x0009}, {0x0E9F40, 0xB0F0, 0x7A4C}, {0x0E9F42, 0x8C0E, 0x8C0F}),
        LITERALS({0x0D0650, 0x2312212bu, 0x0009212bu}, {0x0E9F40, 0x8c0eb0f0u, 0x8c0f7a4cu})},
    {"T-9706D-50", "V1.001", 'E', 3175076u, 0x26543994u,
        "80261f3bb758cef39913be45f1e24bfb991f5770b059aab6fd05abad88045c9d",
        EDITS(
            {0x0D0652, 0x2312, 0x0009},
            {0x0E9E80, 0x51F8, 0xA022}, {0x0E9E82, 0x50F6, 0x0009}, {0x0E9EC8, 0x0009, 0xD31E},
            {0x0E9ECA, 0x0009, 0x430B}, {0x0E9ECC, 0x0009, 0xE401}, {0x0E9ECE, 0x0009, 0x52F8},
            {0x0E9ED0, 0x0009, 0x51F6}, {0x0E9ED2, 0x0009, 0x3212}, {0x0E9ED4, 0x0009, 0x8B00},
            {0x0E9ED6, 0x0009, 0x6213}, {0x0E9ED8, 0x0009, 0x1F27}, {0x0E9EDA, 0x0009, 0x56F3},
            {0x0E9EDC, 0x0009, 0x761F}, {0x0E9EDE, 0x0009, 0xE0E0}, {0x0E9EE0, 0x51F8, 0x2609},
            {0x0E9EE2, 0x50F6, 0x1F63}, {0x0E9EE4, 0xD216, 0x54FA}, {0x0E9EE6, 0x420B, 0x4408},
            {0x0E9EE8, 0x0009, 0xD017}, {0x0E9EEA, 0x1F07, 0x044E}, {0x0E9EEC, 0xE401, 0xD317},
            {0x0E9EEE, 0xD315, 0x430B}, {0x0E9EF0, 0x430B, 0xE501}, {0x0E9EF2, 0x0009, 0x2008},
            {0x0E9EF4, 0x52F4, 0x8B46}, {0x0E9EF6, 0x2228, 0x54F9}, {0x0E9EF8, 0x8B32, 0x6043},
            {0x0E9EFA, 0x56F9, 0x4008}, {0x0E9EFC, 0x55F7, 0xD353}, {0x0E9EFE, 0x54FA, 0x4011},
            {0x0E9F00, 0x4408, 0x8900}, {0x0E9F02, 0xD011, 0xD30F}, {0x0E9F04, 0x044E, 0x55F3},
            {0x0E9F06, 0xD311, 0x430B}, {0x0E9F08, 0x430B, 0x56F7}, {0x0E9F0A, 0x0009, 0x52F7},
            {0x0E9F0C, 0x2008, 0x51F9}, {0x0E9F0E, 0x8908, 0x312C}, {0x0E9F10, 0xE400, 0x1F19},
            {0x0E9F12, 0xD30C, 0x51F8}, {0x0E9F14, 0x430B, 0x3128}, {0x0E9F16, 0x0009, 0x2118},
            {0x0E9F18, 0xE000, 0x8FD9}, {0x0E9F1A, 0x7F2C, 0x1F18}, {0x0E9F1C, 0x4F26, 0xA07D},
            {0x0E9F1E, 0x000B, 0x0009}, {0x0E9F40, 0xB0F0, 0x7A4C}, {0x0E9F42, 0x8C0E, 0x8C0F}),
        LITERALS({0x0D0650, 0x2312212bu, 0x0009212bu}, {0x0E9F40, 0x8c0eb0f0u, 0x8c0f7a4cu})},
#endif
    /* --ready-2-rumble */
#if defined(KUI_NATIVE_READY_2_RUMBLE) && KUI_NATIVE_READY_2_RUMBLE
    /* docs/evidence/stragglers-for-3.0/rows.tsv: the programs without their
     * last 8,224 bytes, which are zeros. Three discs share one number and
     * version: an early one, and two pressings of the US disc. */
    {"T9704D  50", "V1.000", 'E', 2052096u, 0xa3b50242u,
        "45458f6fc9f54150483c0e91bf80b8bdf655b2c6d12391f6d369aae73cfe4d68",
        EDITS({0x050984, 0x2422, 0x0009})},
    {"T9704D  05", "V1.000", 'E', 2052000u, 0xcd7200fcu,
        "da3fd30552cfaef4c607dde03e770999a2f0e874cdb333156a7282a6ba8d85bd",
        EDITS({0x050984, 0x2422, 0x0009})},
    {"T9704N    ", "V1.000", 'U', 1927296u, 0x547e30b1u,
        "144880758f310c6be371980fd47cde90d32d05fca7f1bed8baf469ccf9ff9326",
        EDITS({0x03BC44, 0x2422, 0x0009})},
    {"T9704N    ", "V1.000", 'U', 2042816u, 0x12991c4cu,
        "de1949d6cff9810b527bd3f343f123afc46742b41deabd9fe52b76bcfd8f2c99",
        EDITS({0x04F0E4, 0x2422, 0x0009})},
    {"T9704N    ", "V1.000", 'U', 2052640u, 0x1f68ea9bu,
        "18c99f311c82558c2e5621087e8fb64b082a2670c67e8ccfd3e3ebec8ff7b3a9",
        EDITS({0x04F3A4, 0x2422, 0x0009})},
    {"HDR-0051  ", "V1.001", 'J', 2075584u, 0x7e4fd1cfu,
        "f50e12371edb4db2e23eae92c35f772bf76fe302d22c59081df29fb4e7ff71e6",
        EDITS({0x052424, 0x2422, 0x0009})},
#endif
    /* --pad-queue */
#if defined(KUI_NATIVE_PAD_QUEUE) && KUI_NATIVE_PAD_QUEUE
    /* docs/lag-study-2027-01-02.md: whole files, zeros at the end included. */
    {"T36501M   ", "V1.002", 'J', 3556324u, 0x6f076661u,
        "3a255b477b78bbd5e329bf00f2f7c8482e69e4352637f6e5674b5ab8ef33e399",
        EDITS({0x073F80, 0xC907, 0xC900}, {0x074054, 0xC907, 0xC900}
            STEER({0x0C530E, 0x73F0, 0x73E0}, {0x0C5348, 0x7310, 0x7320}, {0x0C5394, 0xE710, 0xE720}, {0x0C5396, 0xE720, 0xE740}, {0x0C53CA, 0x4200, 0x4280}))},
    {"T13002D   ", "V1.000", 'E', 3531172u, 0x8b124a00u,
        "bf1c70dd574beb682a45926b5fee26fd224a1145f39b4c797c01018358b42362",
        EDITS({0x07A060, 0xC907, 0xC900}, {0x07A134, 0xC907, 0xC900}
            STEER({0x0C290E, 0x73F0, 0x73E0}, {0x0C2948, 0x7310, 0x7320}, {0x0C2994, 0xE710, 0xE720}, {0x0C2996, 0xE720, 0xE740}, {0x0C29CA, 0x4200, 0x4280}))},
    {"T13010D 05", "V1.000", 'E', 3812260u, 0xed2b99edu,
        "bea8797033725629a4a65eb92c5d9364130f36cd0d03f5dee97e03195829a6a3",
        EDITS({0x03D760, 0xC907, 0xC900}, {0x03D834, 0xC907, 0xC900})},
#endif
    /* --rogue-spear */
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    /* docs/cdda-rogue-spear-study.md 6.2 (R3, R4): RELEASE.BIN, the program
     * the disc's launcher runs. The carry routine over helpers nothing calls,
     * the call that reaches it, where the heap's start is read from, and the
     * two searches for a sound port (19 ports, not 20). */
    {"T45002D-05", "V1.001", 'E', 3215524u, 0xcda7d79cu,
        "d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d",
        EDITS(
              {0x00069C, 0xFE72, 0x06A0}, {0x00069E, 0x8C2C, 0x8C01}, {0x0006A0, 0xD21F, 0x57E4},
              {0x0006A2, 0xE504, 0xD009}, {0x0006A4, 0x6322, 0x3708}, {0x0006A6, 0x73FC, 0xC709},
              {0x0006A8, 0x343C, 0x6603}, {0x0006AA, 0x3453, 0x6466}, {0x0006AC, 0x8900, 0x2448},
              {0x0006AE, 0x6453, 0x8909}, {0x0006B0, 0xE55F, 0x6566}, {0x0006B2, 0x3457, 0x6143},
              {0x0006B4, 0x8B00, 0x317C}, {0x0006B6, 0x6453, 0x6046}, {0x0006B8, 0x000B, 0x2102},
              {0x0006BA, 0x6043, 0x4510}, {0x0006BC, 0xD019, 0x8FFB}, {0x0006BE, 0x000B, 0x7104},
              {0x0006C0, 0x0009, 0xAFF3}, {0x0006C2, 0xD419, 0x0009}, {0x0006C4, 0x6340, 0x000B},
              {0x0006C6, 0x2338, 0xE0FF}, {0x0006C8, 0x8901, 0x0000}, {0x0006CA, 0x000B, 0x8C01},
              {0x0006CC, 0x6043, 0x4278}, {0x0006CE, 0xE000, 0x8C2F}, {0x0006D0, 0x000B, 0x0003},
              {0x0006D2, 0x0009, 0x0000}, {0x0006D4, 0xD415, 0x2D6C}, {0x0006D6, 0x6340, 0x8C2F},
              {0x0006D8, 0x2338, 0x0001}, {0x0006DA, 0x8D08, 0x0000}, {0x0006DC, 0xE500, 0x29EC},
              {0x0006DE, 0x6344, 0x8C2F}, {0x0006E0, 0x2338, 0x0001}, {0x0006E2, 0x8BFC, 0x0000},
              {0x0006E4, 0x7401, 0x6F50}, {0x0006E6, 0x6340, 0x8C2F}, {0x0006E8, 0x2338, 0x0003},
              {0x0006EA, 0x8FF8, 0x0000}, {0x0006EC, 0x7501, 0xFE8C}, {0x0006EE, 0x000B, 0x8C2C},
              {0x0006F0, 0x6053, 0x0004}, {0x0006F2, 0xD50E, 0x0000}, {0x0006F4, 0x6350, 0xA408},
              {0x0006F6, 0x2338, 0x8C24}, {0x0006F8, 0x8D0B, 0x0003}, {0x0006FA, 0xE600, 0x0000},
              {0x0006FC, 0x3640, 0x2BB0}, {0x0006FE, 0x8B01, 0x8C21}, {0x000700, 0x000B, 0x0001},
              {0x000702, 0x6053, 0x0000}, {0x000704, 0x6354, 0x1F00}, {0x000706, 0x2338, 0x8C13},
              {0x000708, 0x8BFC, 0x0001}, {0x00070A, 0x6350, 0x0000}, {0x00070C, 0x2338, 0x2390},
              {0x00070E, 0x8FF5, 0x8C13}, {0x000710, 0x7601, 0x0001}, {0x000712, 0xE000, 0x0000},
              {0x000714, 0x000B, 0x069C}, {0x000716, 0x0009, 0x8C01}, {0x000718, 0x0009, 0x0022},
              {0x00071A, 0x0009, 0x0000}, {0x00071C, 0x0009, 0x0000}, {0x00071E, 0x0009, 0x0000},
              {0x000720, 0xDF18, 0x04E0}, {0x000722, 0x8C25, 0x8C42}, {0x121F02, 0xE314, 0xE313},
              {0x122392, 0xE314, 0xE313}, {0x202BB0, 0x3F54, 0x0720}, {0x202BB2, 0x8C31, 0x8C01}),
        LITERALS({0x00069C, 0x8c2cfe72u, 0x8c0106a0u}, {0x202BB0, 0x8c313f54u, 0x8c010720u})},
#endif
    /* --v-rally */
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    /* docs/cdda-v-rally-study.md 7.2 (R1, R2): the memory-card library's
     * number, its buffer, the word where the heap starts, and the game's
     * number of sound slots. */
    {"T15110N   ", "V1.001", 'U', 2401060u, 0x4f65a454u,
        "7b65eb9067046e2e6c32011c7564af430de2990b1a00dada0c252597a1fb2bad",
        EDITS({0x0ADE54, 0xE47A, 0xE421}, {0x0ADE74, 0xA100, 0x1100}, {0x0ADE76, 0x0007, 0x0002},
              {0x23CD2C, 0xFA80, 0x6A80}, {0x23CD2E, 0x8C35, 0x8C3A}, {0x0A9CD0, 0xE040, 0xE03E}),
        LITERALS({0x0ADE74, 0x0007a100u, 0x00021100u}, {0x23CD2C, 0x8c35fa80u, 0x8c3a6a80u})},
    {"T15105D 50", "V0.002", 'E', 2399460u, 0x9ad00b70u,
        "493d1e7521ab33e5faf00c9e001a1f08159103e85088770ff4efb8747e72a06c",
        EDITS({0x0AD880, 0xE47A, 0xE421}, {0x0AD8A0, 0xA100, 0x1100}, {0x0AD8A2, 0x0007, 0x0002},
              {0x23C6EC, 0xF360, 0x6360}, {0x23C6EE, 0x8C35, 0x8C3A}, {0x0A96FC, 0xE040, 0xE03E}),
        LITERALS({0x0AD8A0, 0x0007a100u, 0x00021100u}, {0x23C6EC, 0x8c35f360u, 0x8c3a6360u})},
#endif
    /* --quake3 */
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    /* docs/pack-quake3-cdda-spec.md 5.3: QUAKE3/Q3_USA.BIN, the program K-UI
     * starts past the launcher. The word where the game's pool starts, the
     * game's number of looping sounds, and the way past the timer's change
     * in the routine that closes a file. */
    {"MK-51061  ", "V0.800", 'U', 1316164u, 0x21b6b077u,
        "42b40b4f2e94b56f16d81fbb132987a48f231a5d02962d0498e8e5a917cdd5ae",
        EDITS({0x13DA94, 0xB460, 0x2460}, {0x13DA96, 0x8C54, 0x8C59}, {0x040816, 0xE010, 0xE00E},
            {0x109CB6, 0x9394, 0xA0CF}),
        LITERALS({0x13DA94, 0x8c54b460u, 0x8c592460u})},
#endif
    /* --mk-gold */
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    /* docs/cdda-mk-gold-study.md: our own code in the game's file routine
     * (docs/evidence/cdda-mk-gold-study/mk_rows.py writes the halfwords); in
     * V1.006 also the literal that names the sound library's writer. */
    {"T-9701N   ", "V1.006", 'U', 6326337u, 0x8ffa4f89u,
        "0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a",
        EDITS(
            {0x051064, 0xD341, 0x6A63}, {0x051066, 0x6463, 0xDD3B}, {0x051068, 0x430B, 0x4908},
            {0x05106A, 0x6573, 0x6873}, {0x05106C, 0x025A, 0x7B1F}, {0x05106E, 0x0277, 0xE0E0},
            {0x051070, 0x6A63, 0x2B09}, {0x051072, 0x011A, 0x3A82}, {0x051074, 0x3A18, 0x8900},
            {0x051076, 0x2AA8, 0x68A3}, {0x051078, 0x8D04, 0x6093}, {0x05107A, 0x6573, 0x66B3},
            {0x05107C, 0x36A8, 0xD33C}, {0x05107E, 0x6463, 0xE501}, {0x051080, 0xA001, 0x430B},
            {0x051082, 0x347C, 0x04DE}, {0x051084, 0x6463, 0x2008}, {0x051086, 0x430B, 0x8B3B},
            {0x051088, 0x2AA8, 0x64C3}, {0x05108A, 0x8F19, 0xD33C}, {0x05108C, 0x085A, 0x6043},
            {0x05108E, 0xD138, 0x4008}, {0x051090, 0xD030, 0x4011}, {0x051092, 0x4908, 0x8900},
            {0x051094, 0x6583, 0xD335}, {0x051096, 0x66C3, 0x65B3}, {0x051098, 0x410B, 0x430B},
            {0x05109A, 0x049E, 0x6683}, {0x05109C, 0x6103, 0x3C8C}, {0x05109E, 0x2118, 0x3A88},
            {0x0510A0, 0x8D46, 0x2AA8}, {0x0510A2, 0xE001, 0x8BE6}, {0x0510A4, 0xA02C, 0xA043},
            {0x05116C, 0x8D08, 0x46DA}
            CHANNELS({0x0506D4, 0x8840, 0x883E}, {0x050858, 0x8840, 0x883E})),
        LITERALS({0x05116C, 0x8c178d08u, 0x8c1746dau})},
    {"T-9701N   ", "V1.001", 'U', 6290273u, 0x556a02efu,
        "e2421ea4c502a59380e0ff7b9335aa84878161061471d8505b0c81ed362a998c",
        EDITS(
            {0x050104, 0xD341, 0x6A63}, {0x050106, 0x6463, 0xDD3B}, {0x050108, 0x430B, 0x4908},
            {0x05010A, 0x6573, 0x6873}, {0x05010C, 0x025A, 0x7B1F}, {0x05010E, 0x0277, 0xE0E0},
            {0x050110, 0x6A63, 0x2B09}, {0x050112, 0x011A, 0x3A82}, {0x050114, 0x3A18, 0x8900},
            {0x050116, 0x2AA8, 0x68A3}, {0x050118, 0x8D04, 0x6093}, {0x05011A, 0x6573, 0x66B3},
            {0x05011C, 0x36A8, 0xD33C}, {0x05011E, 0x6463, 0xE501}, {0x050120, 0xA001, 0x430B},
            {0x050122, 0x347C, 0x04DE}, {0x050124, 0x6463, 0x2008}, {0x050126, 0x430B, 0x8B3B},
            {0x050128, 0x2AA8, 0xD33C}, {0x05012A, 0x8F19, 0x64C3}, {0x05012C, 0x085A, 0x65B3},
            {0x05012E, 0xD138, 0x430B}, {0x050130, 0xD030, 0x6683}, {0x050132, 0x4908, 0x3C8C},
            {0x050134, 0x6583, 0x3A88}, {0x050136, 0x66C3, 0x2AA8}, {0x050138, 0x410B, 0x8BEB},
            {0x05013A, 0x049E, 0xA048}, {0x05013C, 0x6103, 0x0009}
            CHANNELS({0x162F9E, 0x60D3, 0xE03E}))},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    {"T9701D    ", "V1.006", 'E', 6327873u, 0x5e5e3c93u,
        "7a7d07f56dd5d7a56ec60a8f370168b33eefda74bffdcc173f38f27a97fb344e",
        EDITS(
            {0x051064, 0xD341, 0x6A63}, {0x051066, 0x6463, 0xDD3B}, {0x051068, 0x430B, 0x4908},
            {0x05106A, 0x6573, 0x6873}, {0x05106C, 0x025A, 0x7B1F}, {0x05106E, 0x0277, 0xE0E0},
            {0x051070, 0x6A63, 0x2B09}, {0x051072, 0x011A, 0x3A82}, {0x051074, 0x3A18, 0x8900},
            {0x051076, 0x2AA8, 0x68A3}, {0x051078, 0x8D04, 0x6093}, {0x05107A, 0x6573, 0x66B3},
            {0x05107C, 0x36A8, 0xD33C}, {0x05107E, 0x6463, 0xE501}, {0x051080, 0xA001, 0x430B},
            {0x051082, 0x347C, 0x04DE}, {0x051084, 0x6463, 0x2008}, {0x051086, 0x430B, 0x8B3B},
            {0x051088, 0x2AA8, 0x64C3}, {0x05108A, 0x8F19, 0xD33C}, {0x05108C, 0x085A, 0x6043},
            {0x05108E, 0xD138, 0x4008}, {0x051090, 0xD030, 0x4011}, {0x051092, 0x4908, 0x8900},
            {0x051094, 0x6583, 0xD335}, {0x051096, 0x66C3, 0x65B3}, {0x051098, 0x410B, 0x430B},
            {0x05109A, 0x049E, 0x6683}, {0x05109C, 0x6103, 0x3C8C}, {0x05109E, 0x2118, 0x3A88},
            {0x0510A0, 0x8D46, 0x2AA8}, {0x0510A2, 0xE001, 0x8BE6}, {0x0510A4, 0xA02C, 0xA043},
            {0x05116C, 0x91C8, 0x4B9A}
            CHANNELS({0x0506D4, 0x8840, 0x883E}, {0x050858, 0x8840, 0x883E})),
        LITERALS({0x05116C, 0x8c1791c8u, 0x8c174b9au})},
#endif
    /* --hoopz */
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    /* docs/stragglers-for-3.0-study.md 5.1: the distance from the program's
     * end to the game's memory manager. */
    {"T9709N    ", "V2.000", 'U', 11634177u, 0xd2146285u,
        "00d54803d78b18e4d51b80a00e25d8cc506deb802f2d7b7be5fdb5889a8bea3f",
        EDITS({0x0488C0, 0x0000, 0x7000}, {0x0488C2, 0x0002, 0x0006},
            {0x04FD4A, 0x74B5, 0x7400}, {0x04FDE6, 0x0200, 0x0000}, {0x04FE10, 0x53BC, 0x0000}, {0x04FE12, 0xFFFF, 0x0000}),
        LITERALS({0x0488C0, 0x00020000u, 0x00067000u}, {0x04FE10, 0xffff53bcu, 0x00000000u})},
    {"T9713D    ", "V1.000", 'E', 11683073u, 0xcc072ddfu,
        "d9e0620c55166d75e123ab02947818cc2deb9d0b1c9e95f0523afdac9088f783",
        EDITS({0x0488C0, 0x0000, 0x7000}, {0x0488C2, 0x0002, 0x0006},
            {0x04FE0A, 0x74B5, 0x7400}, {0x04FEA6, 0x0200, 0x0000}, {0x04FED0, 0x53BC, 0x0000}, {0x04FED2, 0xFFFF, 0x0000}),
        LITERALS({0x0488C0, 0x00020000u, 0x00067000u}, {0x04FED0, 0xffff53bcu, 0x00000000u})},
#endif
    /* --soccer */
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    /* 5.2 of the same file: the word with the program's end, where the
     * game's memory manager starts. */
    {"51031-50  ", "V1.200", 'E', 1089680u, 0x50c5418bu,
        "f9e288aec707e73ced550dce89a6388b45f586b4fcbe2684fff2d2864fce0e20",
        EDITS({0x108A64, 0x7600, 0xE600}, {0x108A66, 0x8C19, 0x8C1D}),
        LITERALS({0x108A64, 0x8c197600u, 0x8c1de600u})},
    {"51031-50  ", "V1.300", 'E', 1089744u, 0x97756a82u,
        "83d27bd0d0aa3557af70ebdd5b92465887b55efb504c2671bff7ecc612b62cfa",
        EDITS({0x108AA4, 0x7640, 0xE640}, {0x108AA6, 0x8C19, 0x8C1D}),
        LITERALS({0x108AA4, 0x8c197640u, 0x8c1de640u})},
    {"MK51083 50", "V1.030", 'E', 1386340u, 0xef16c821u,
        "5677accc75e2f899714bae30b14e27914c746d2eb199cbd5067f72d1fc936e62",
        EDITS({0x1452D0, 0xD840, 0x4840}, {0x1452D2, 0x8C1F, 0x8C24}),
        LITERALS({0x1452D0, 0x8c1fd840u, 0x8c244840u})},
#endif
    /* --ggx */
#if defined(KUI_NATIVE_GGX_FIT) && KUI_NATIVE_GGX_FIT
    /* docs/cdda-unknown-sound-driver-study.md 5.2: the picture buffer's
     * address, the tune loader, the end of the sound start and the frame's
     * timer routine; the words are the new code's own constants. */
    {"T-2402M   ", "V2.000", 'J', 1480640u, 0x8e04d305u,
        "bfd800e913e3940a2d8278d9e6e4624a4fb58e4a003a7eef665ee9a2a7fc8dc5",
        EDITS(
            {0x000318, 0xC000, 0x9000}, {0x00031A, 0x0CF9, 0x0CFB}, {0x063C48, 0x2FE6, 0x2FE6},
            {0x063C4A, 0x2FD6, 0x4F22}, {0x063C4C, 0x4F22, 0xD030}, {0x063C4E, 0x9054, 0x4408},
            {0x063C50, 0x3F0C, 0x044E}, {0x063C52, 0x9053, 0x2448}, {0x063C54, 0x65F3, 0x8917},
            {0x063C56, 0xD32F, 0x9E1A}, {0x063C58, 0xD22D, 0x4E28}, {0x063C5A, 0x430B, 0x50E2},
            {0x063C5C, 0x61F3, 0x2008}, {0x063C5E, 0x6E43, 0x8B12}, {0x063C60, 0x4E08, 0xD32E},
            {0x063C62, 0x3E5C, 0x65E3}, {0x063C64, 0x63E2, 0x430B}, {0x063C66, 0x2338, 0x7520},
            {0x063C68, 0x890E, 0x2008}, {0x063C6A, 0xDD2B, 0x8B04}, {0x063C6C, 0xD32B, 0xD32C},
            {0x063C6E, 0x65D3, 0x64E3}, {0x063C70, 0x430B, 0x7420}, {0x063C72, 0x64E2, 0x430B},
            {0x063C74, 0x6403, 0xE507}, {0x063C76, 0x2448, 0x2F06}, {0x063C78, 0x8B04, 0xD305},
            {0x063C7A, 0xD329, 0x64E3}, {0x063C7C, 0xE507, 0xE517}, {0x063C7E, 0x430B, 0x430B},
            {0x063C80, 0x64D3, 0x4528}, {0x063C82, 0x6403, 0xA001}, {0x063C84, 0x6043, 0x60F6},
            {0x063C86, 0x0009, 0xE000}, {0x063C88, 0x9138, 0x4F26}, {0x063C8A, 0x3F1C, 0x000B},
            {0x063C8C, 0x4F26, 0x6EF6}, {0x063C8E, 0x6DF6, 0x0C19}, {0x063C90, 0x000B, 0x5F10},
            {0x063C92, 0x6EF6, 0x8C02}, {0x06423E, 0x2008, 0xD302}, {0x064240, 0x8D05, 0xD402},
            {0x064242, 0x6403, 0xD503}, {0x064244, 0x6543, 0x432B}, {0x064246, 0xD233, 0x4F26},
            {0x064248, 0xD431, 0x02D0}, {0x06424A, 0x422B, 0x8C09}, {0x06424C, 0x4F26, 0x3E02},
            {0x06424E, 0x4F26, 0x4B00}, {0x064250, 0x000B, 0xB300}, {0x064252, 0x0009, 0xA080},
            {0x07ADAA, 0x2520, 0x0009}, {0x07ADBE, 0x2262, 0x0009}),
        LITERALS({0x000318, 0x0cf9c000u, 0x0cfb9000u}, {0x063C90, 0x6ef6000bu, 0x8c025f10u},
                 {0x064248, 0x422bd431u, 0x8c0902d0u}, {0x06424C, 0x4f264f26u, 0x4b003e02u}, {0x064250, 0x0009000bu, 0xa080b300u})},
#endif
    /* --ggs */
#if defined(KUI_NATIVE_GGS_FIT) && KUI_NATIVE_GGS_FIT
    /* Section 6 of the same file: its sample disc. */
    {"6107937   ", "V1.001", 'J', 1419392u, 0x3d6e0e02u,
        "b9126b5f9a6e906b11eb1c2e644d436c5b44c323007b758e067112264b8fbb70",
        EDITS(
            {0x000310, 0xC000, 0xF000}, {0x000312, 0x0CF9, 0x0CFB}, {0x05CE0A, 0x60D3, 0xDE32},
            {0x05CE0C, 0x0009, 0x60D3}, {0x05CE0E, 0x8817, 0x8817}, {0x05CE10, 0x8B02, 0x8907},
            {0x05CE12, 0xDE30, 0xDE31}, {0x05CE14, 0xA00A, 0x881B}, {0x05CE16, 0x0009, 0x8B04},
            {0x05CE18, 0xD42F, 0xDE32}, {0x05CE1A, 0x60D3, 0x50E2}, {0x05CE1C, 0x0009, 0x2008},
            {0x05CE1E, 0x8818, 0x8B19}, {0x05CE20, 0x8B01, 0x7E20}, {0x05CE22, 0xA003, 0x64D3},
            {0x05CE24, 0x6E43, 0x4408}, {0x05CE26, 0x881B, 0x34FC}, {0x05CE28, 0x8B00, 0x65E3},
            {0x05CE2A, 0x6E43, 0xD22C}, {0x05CE2C, 0x64D3, 0x420B}, {0x05CE2E, 0x63F3, 0x6442},
            {0x05CE30, 0xD22A, 0xD32B}, {0x05CE32, 0x4408, 0xE507}, {0x05CE34, 0x65E3, 0x430B},
            {0x05CE36, 0x343C, 0x64E3}, {0x05CE38, 0x420B, 0x60D3}, {0x05CE3A, 0x6442, 0x881B},
            {0x05CE3C, 0xD328, 0x8B0A}, {0x05CE3E, 0xE507, 0xD429}, {0x05CE40, 0x430B, 0xE517},
            {0x05CE42, 0x64E3, 0xD302}, {0x05CE44, 0x2008, 0x430B}, {0x05CE46, 0x8D05, 0x4528},
            {0x05CE48, 0x6403, 0xA004}, {0x05CE4A, 0x6543, 0x0009}, {0x05CE4C, 0xD326, 0x4BCC},
            {0x05CE4E, 0xD425, 0x8C02}, {0x05CE50, 0x430B, 0x0009}, {0x05CE52, 0x0009, 0x0009},
            {0x05CEE4, 0x2A58, 0x0000}, {0x05CEE6, 0x8C09, 0x0C19}, {0x05D402, 0x2008, 0xD302},
            {0x05D404, 0x8D05, 0xD402}, {0x05D406, 0x6403, 0xD503}, {0x05D408, 0x6543, 0x432B},
            {0x05D40A, 0xD225, 0x4F26}, {0x05D40C, 0xD423, 0xFF30}, {0x05D40E, 0x422B, 0x8C07},
            {0x05D410, 0x4F26, 0x3E02}, {0x05D412, 0x4F26, 0x4B00}, {0x05D414, 0x000B, 0xB300},
            {0x05D416, 0x0009, 0xA080}, {0x06AA0A, 0x2520, 0x0009}, {0x06AA1E, 0x2262, 0x0009}),
        LITERALS({0x000310, 0x0cf9c000u, 0x0cfbf000u}, {0x05CE4C, 0xd425d326u, 0x8c024bccu}, {0x05CEE4, 0x8c092a58u, 0x0c190000u},
                 {0x05D40C, 0x422bd423u, 0x8c07ff30u}, {0x05D410, 0x4f264f26u, 0x4b003e02u}, {0x05D414, 0x0009000bu, 0xa080b300u})},
#endif
    /* --seventh-cross */
#if defined(KUI_NATIVE_SEVENTH_CROSS_FIT) && KUI_NATIVE_SEVENTH_CROSS_FIT
    /* docs/cdda-hidden-start-study.md 7.3: the controller lock's address
     * stays as the reader expects it with this interrupt routine. */
    {"T41301N   ", "V1.000", 'U', 1709892u, 0x84379c0cu,
        "876e0589320da3de94d6f5e022e56abab5136a5afb9df88c48efd5c226cffc26",
        EDITS({0x114886, 0xA000, 0x0000}), LITERALS({0x114884, 0xa0000000u, 0x00000000u})},
#endif
    /* --coaster2 */
#if defined(KUI_NATIVE_COASTER2_FIT) && KUI_NATIVE_COASTER2_FIT
    /* docs/cdda-jet-coaster-dream-2-study.md 8.2: the 3D vertex table 327,680
     * bytes smaller. */
    {"T41201M   ", "V1.003", 'J', 2162400u, 0x9cae595au,
        "461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad",
        EDITS({0x00022E, 0x003A, 0x0035}), LITERALS({0x00022C, 0x003a9800u, 0x00359800u})},
#endif
    /* --speed-devils-online */
#if defined(KUI_NATIVE_SDO_FIT) && KUI_NATIVE_SDO_FIT
    /* docs/cdda-speed-devils-online-study.md 9.5: the race block 131,072
     * bytes smaller. */
    {"T17713D 50", "V1.003", 'E', 1524332u, 0x50b0defcu,
        "c4c8dfec6e89fc4ec4a368e91bfac2a4a2009f634754a38e73c1d53003e31d7a",
        EDITS({0x053F1E, 0x0080, 0x007E}), LITERALS({0x053F1C, 0x00800000u, 0x007e0000u})},
#endif
    /* --speed-devils-online-us */
#if defined(KUI_NATIVE_SDO_US_FIT) && KUI_NATIVE_SDO_US_FIT
    {"T17718N   ", "V1.002", 'U', 1523980u, 0x2520a748u,
        "af48ce1ff6d7c982c5d628bf7e9a81a4ac25e8e4a87001f58102fe8aa7c808d5",
        EDITS({0x053EE2, 0x0080, 0x007E}), LITERALS({0x053EE0, 0x00800000u, 0x007e0000u})},
#endif
    /* --stunt-gp */
#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
    /* docs/cdda-stunt-gp-study.md 4: the start-up's literal names the word
     * of the dead maths module; that word is the pool's new end word; the
     * controllers' send buffer lies between the two. */
    {"T22904D 50", "V1.001", 'E', 2290668u, 0x350c57b6u,
        "41de18ab9d084b65da714b2e1092fc39f446925f878a58fbe251d8a38c855dfc",
        EDITS({0x02C7E8, 0x500C, 0xF0BC}, {0x02C7EA, 0x8C0D, 0x8C23}, {0x22F0BC, 0xF3E4, 0x5420},
              {0x22F0BE, 0x8C23, 0x8C24}, {0x02EB04, 0xE64C, 0xF400}, {0x02EB06, 0x8C19, 0x8C23}),
        LITERALS({0x02C7E8, 0x8c0d500cu, 0x8c23f0bcu}, {0x22F0BC, 0x8c23f3e4u, 0x8c245420u},
                 {0x02EB04, 0x8c19e64cu, 0x8c23f400u}), .pad = 0x22F0BC},
#endif
    /* --large-fit */
#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
    /* docs/cdda-large-programs-study.md 2.2: the world block, 9,000,000 to
     * 8,672,320 bytes, in the load routine's check and in the request. */
    {"T15003M   ", "V1.001", 'J', 4932582u, 0xd1f8f4f2u,
        "a8a0f37353f2f4e38eded816cff7bcc651aa70c3481fca3646029dfd42abbde2",
        EDITS({0x004266, 0x0089, 0x0084}, {0x034006, 0x0089, 0x0084}),
        LITERALS({0x004264, 9000000u, 8672320u}, {0x034004, 9000000u, 8672320u})},
#endif
};
#define SPEC_COUNT (sizeof spec / sizeof spec[0])

static uint32_t crc32(const uint8_t *p, size_t n) {
    uint32_t c = UINT32_MAX;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return c ^ UINT32_MAX;
}

static uint16_t word(const uint8_t *at) { return (uint16_t)(at[0] | at[1] << 8); }
static uint32_t long_word(const uint8_t *at) { return word(at) | (uint32_t)word(at + 2) << 16; }
static void put_word(uint8_t *at, uint16_t v) { at[0] = (uint8_t)v; at[1] = (uint8_t)(v >> 8); }

static void make_ip(uint8_t ip[256], const struct spec_entry *e) {
    memset(ip, ' ', 256);
    ip[0x30 + (e->area == 'J' ? 0 : e->area == 'U' ? 1 : 2)] = (uint8_t)e->area;
    memcpy(ip + 0x40, e->product, strlen(e->product));
    memcpy(ip + 0x4a, e->version, strlen(e->version));
}

/* The stage's whole decision: identify and read the expected halfwords in
 * the loaded file, then apply in the handoff. */
static bool stage(const uint8_t *ip, uint8_t *exec, uint32_t bytes, uint32_t crc) {
    const struct kui_game_vga_profile *p = kui_game_memory_fit_candidate(ip, bytes, crc);
    if (!p || !kui_game_memory_fit_expected(p, exec, bytes)) return false;
    return kui_game_memory_fit_apply(p, exec, bytes, crc);
}

/* The catalog's row for a spec entry: exactly one has its identity. */
static const struct kui_game_vga_profile *row_of(const struct spec_entry *e) {
    const struct kui_game_vga_profile *found = NULL;
    for (size_t i = 0; i < KUI_GAME_MEMORY_FIT_COUNT; ++i) {
        const struct kui_game_vga_profile *p = &kui_game_memory_fit_profiles[i];
        char product[11];
        size_t n = strlen(p->product);
        assert(n <= 10);
        memset(product, ' ', 10);
        memcpy(product, p->product, n);
        product[10] = 0;
        if (strcmp(product, e->product) || strcmp(p->version, e->version) || p->area != e->area ||
            p->bytes != e->bytes || p->crc != e->crc) continue;
        assert(!found);
        found = p;
    }
    if (!found) fprintf(stderr, "no row for %s %s, %u bytes\n", e->product, e->version, (unsigned)e->bytes);
    assert(found);
    return found;
}

/* What the stage finds for one entry's program under another entry's IP: the
 * other's row if both discs hold the same program, its own if both discs have
 * the same product, version and area, else nothing. */
static const struct kui_game_vga_profile *cross(const struct spec_entry *program, const struct spec_entry *ip) {
    if (program->bytes == ip->bytes && program->crc == ip->crc) return row_of(ip);
    return !strcmp(program->product, ip->product) && !strcmp(program->version, ip->version) &&
        program->area == ip->area ? row_of(program) : NULL;
}

/* The catalog equals the spec, row by row and edit by edit: as many rows, and
 * each entry finds a row of its own. */
static void check_catalog(void) {
    if (KUI_GAME_MEMORY_FIT_COUNT != SPEC_COUNT)
        fprintf(stderr, "the catalog holds %zu rows, the spec %zu\n", KUI_GAME_MEMORY_FIT_COUNT, SPEC_COUNT);
    assert(KUI_GAME_MEMORY_FIT_COUNT == SPEC_COUNT);
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct spec_entry *e = &spec[i];
        const struct kui_game_vga_profile *p = row_of(e);
        for (size_t j = 0; j < i; ++j) assert(row_of(&spec[j]) != p);
        assert(!p->sha256 && !p->adler && !p->spans && !p->span_count);
        assert(p->count == e->count);
        for (size_t k = 0; k < e->count; ++k) {
            assert(p->edits[k].offset == e->edits[k].offset);
            assert(p->edits[k].expected == e->edits[k].expected);
            assert(p->edits[k].replacement == e->edits[k].replacement);
        }
        /* The spec's 32-bit words are what its halfwords make of them. */
        for (size_t k = 0; k < e->literal_count; ++k) {
            const struct spec_literal *l = &e->literals[k];
            assert(!(l->at & 3u) && l->at <= e->bytes - 4u);
            for (unsigned half = 0; half < 2u; ++half) {
                uint16_t before = (uint16_t)(l->before >> 16 * half), after = before;
                for (size_t m = 0; m < e->count; ++m)
                    if (e->edits[m].offset == l->at + 2u * half) {
                        assert(e->edits[m].expected == before);
                        after = e->edits[m].replacement;
                    }
                assert(after == (uint16_t)(l->after >> 16 * half));
            }
        }
    }
}

#if ROADSTERS_ROOM
/* Roadsters: the drawing buffer ends where the game's own does, starts on a
 * cache line, and lies above the reader's lease at the pool's bottom (0x47000
 * bytes, a 32-byte header of the pool's before and behind it). The game's own
 * start lies inside the lease. */
static void check_roadsters_room(void) {
    static const struct { uint32_t bytes, pool, start_at, size_at; } game[2] = {
        {815104u, 0x0cbc8620u, 0x07FA10, 0x005C0C}, {840576u, 0x0cbd0020u, 0x084D68, 0x005DCC}};
    for (size_t i = 0; i < 2u; ++i) {
        const uint32_t behind = game[i].pool + 32u + 0x47000u + 32u;
        uint32_t start[2] = {0, 0}, size[2] = {0, 0};
        for (size_t k = 0; k < SPEC_COUNT; ++k)
            for (size_t m = 0; spec[k].bytes == game[i].bytes && m < spec[k].literal_count; ++m) {
                const struct spec_literal *l = &spec[k].literals[m];
                if (l->at == game[i].start_at) { start[0] = l->before; start[1] = l->after; }
                if (l->at == game[i].size_at) { size[0] = l->before; size[1] = l->after; }
            }
        assert(start[0] + 4u * size[0] == 0x0cf80000u && start[1] + 4u * size[1] == 0x0cf80000u);
        assert(start[0] > game[i].pool && start[0] < behind);
        assert(!(start[1] & 31u) && start[1] >= behind && start[1] - behind < 0x1000u);
    }
}
#endif

/* One executable (synthetic or original) against its spec entry. */
static void check_entry(size_t index, const uint8_t *ip, const uint8_t *original, uint32_t crc,
        bool real) {
    const struct spec_entry *e = &spec[index];
    const struct kui_game_vga_profile *p = row_of(e);
    uint32_t n = e->bytes;
    uint8_t *x = malloc(n), *y = malloc(n);
    assert(x && y);
    assert(kui_game_memory_fit_candidate(ip, n, crc) == p);
    assert(kui_game_memory_fit_expected(p, original, n));

    /* Applied: exactly the listed halfwords change. */
    memcpy(x, original, n);
    assert(stage(ip, x, n, crc));
    for (uint32_t at = 0; at + 1u < n; at += 2) {
        size_t k = 0;
        while (k < e->count && e->edits[k].offset != at) ++k;
        if (k < e->count) {
            assert(word(original + at) == e->edits[k].expected);
            assert(word(x + at) == e->edits[k].replacement);
        } else {
            assert(word(x + at) == word(original + at));
        }
    }
    if (n & 1u) assert(x[n - 1] == original[n - 1]);
    if (real) {
        /* The program's own words before and after. */
        for (size_t k = 0; k < e->literal_count; ++k) {
            const struct spec_literal *l = &e->literals[k];
            assert(long_word(original + l->at) == l->before && long_word(x + l->at) == l->after);
        }
        /* The start-up's arithmetic from the new end word: the
         * pool's first byte 32 past its 32-byte unit, to 8D000000, and
         * behind the program. */
        if (e->pad) {
            const uint32_t end_word = long_word(x + e->pad);
            const uint32_t begin = (end_word | 0x80000000u) & ~31u;
            assert(begin == end_word && begin + 32u > 0x8c010000u + e->bytes);
        }
    }

    /* A non-matching IP field: product, version, area slot. */
    uint8_t other[256];
    const size_t fields[] = {0x40, 0x46, 0x49, 0x4a, 0x4f, 0x30 + (e->area == 'J' ? 0u : e->area == 'U' ? 1u : 2u)};
    for (size_t f = 0; f < sizeof fields / sizeof fields[0]; ++f) {
        memcpy(other, ip, 256);
        other[fields[f]] ^= 0x01;
        memcpy(x, original, n);
        assert(!stage(other, x, n, crc));
        assert(!memcmp(x, original, n));
    }
    /* Wrong size or CRC. */
    assert(!kui_game_memory_fit_candidate(ip, n - 2, crc));
    assert(!kui_game_memory_fit_candidate(ip, n + 2, crc));
    assert(!kui_game_memory_fit_candidate(ip, n, crc ^ 1u));
    memcpy(x, original, n);
    assert(!kui_game_memory_fit_apply(p, x, n, crc ^ 1u));
    assert(!memcmp(x, original, n));
    /* One wrong expected value: each site in turn, nothing written. */
    for (size_t k = 0; k < e->count; ++k) {
        memcpy(y, original, n);
        put_word(y + e->edits[k].offset, (uint16_t)(e->edits[k].expected ^ 0x0100u));
        memcpy(x, y, n);
        assert(!kui_game_memory_fit_expected(p, x, n));
        assert(!stage(ip, x, n, crc));
        assert(!memcmp(x, y, n));
        assert(!kui_game_memory_fit_apply(p, x, n, crc));
        assert(!memcmp(x, y, n));
    }
    free(x);
    free(y);
}

static void synthetic(void) {
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        const struct spec_entry *e = &spec[i];
        uint8_t ip[256], *x = malloc(e->bytes);
        assert(x);
        for (uint32_t at = 0; at < e->bytes; ++at) x[at] = (uint8_t)(at * 7u + i);
        for (size_t k = 0; k < e->count; ++k) put_word(x + e->edits[k].offset, e->edits[k].expected);
        make_ip(ip, e);
        /* The synthetic file stands in under the entry's CRC; the
         * stage passes the CRC it computed over the loaded file. */
        check_entry(i, ip, x, e->crc, false);
        /* Each entry matches only its own IP (or that of a disc with the
         * same program). */
        for (size_t j = 0; j < SPEC_COUNT; ++j) {
            uint8_t other[256];
            make_ip(other, &spec[j]);
            assert(kui_game_memory_fit_candidate(other, e->bytes, e->crc) == cross(e, &spec[j]));
        }
        free(x);
    }
    assert(!kui_game_memory_fit_candidate(NULL, spec[0].bytes, spec[0].crc));
    assert(!kui_game_memory_fit_apply(NULL, NULL, 0, 0));
}

static uint8_t *load(const char *path, size_t *bytes) {
    FILE *f = fopen(path, "rb");
    assert(f);
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = malloc(n ? (size_t)n : 1);
    assert(data && fread(data, 1, (size_t)n, f) == (size_t)n);
    fclose(f);
    *bytes = (size_t)n;
    return data;
}

static void hex(const uint8_t d[32], char out[65]) {
    for (int i = 0; i < 32; ++i) sprintf(out + 2 * i, "%02x", d[i]);
}

static void originals(char **paths) {
    uint8_t *exec[SPEC_COUNT], *ip[SPEC_COUNT];
    size_t bytes[SPEC_COUNT];
    uint32_t crc[SPEC_COUNT];
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        size_t ipn;
        exec[i] = load(paths[2 * i], &bytes[i]);
        ip[i] = load(paths[2 * i + 1], &ipn);
        assert(ipn >= 256 && bytes[i] == spec[i].bytes);
        struct kui_sha256 sha;
        uint8_t digest[32];
        char text[65];
        kui_sha256_init(&sha);
        kui_sha256_update(&sha, exec[i], bytes[i]);
        kui_sha256_digest(&sha, digest);
        hex(digest, text);
        assert(!strcmp(text, spec[i].sha));
        crc[i] = crc32(exec[i], bytes[i]);
        assert(crc[i] == spec[i].crc);
    }
    for (size_t i = 0; i < SPEC_COUNT; ++i) {
        check_entry(i, ip[i], exec[i], crc[i], true);
        /* Each file matches only its own entry, under any IP (or, under
         * the IP of a disc with the same program, that disc's). */
        for (size_t j = 0; j < SPEC_COUNT; ++j)
            assert(kui_game_memory_fit_candidate(ip[j], (uint32_t)bytes[i], crc[i]) == cross(&spec[i], &spec[j]));
        printf("original %s %s: %zu edits", spec[i].product, spec[i].version, spec[i].count);
        for (size_t k = 0; k < spec[i].literal_count; ++k)
            printf("%s %08X -> %08X", k ? "," : ", words", (unsigned)spec[i].literals[k].before,
                (unsigned)spec[i].literals[k].after);
        printf(", applied and refused as specified\n");
    }
    for (size_t i = 0; i < SPEC_COUNT; ++i) { free(exec[i]); free(ip[i]); }
}

int main(int argc, char **argv) {
    if (argc != 1 && argc != 1 + 2 * (int)SPEC_COUNT) {
        fprintf(stderr, "this catalog takes %zu programs, each with its IP.BIN, in this order:\n", SPEC_COUNT);
        for (size_t i = 0; i < SPEC_COUNT; ++i)
            fprintf(stderr, "  %s %s %c, %u bytes, CRC-32 %08X\n", spec[i].product, spec[i].version, spec[i].area,
                (unsigned)spec[i].bytes, (unsigned)spec[i].crc);
        return 2;
    }
    check_catalog();
#if ROADSTERS_ROOM
    check_roadsters_room();
#endif
    synthetic();
    if (argc > 1) originals(argv + 1);
    else printf("originals not supplied: synthetic cases only\n");
    printf("game memory fit: ok\n");
    return 0;
}
