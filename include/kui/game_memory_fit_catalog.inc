/* Speed Devils with CD music On: fix 5b. See docs/cdda-speed-devils-5b-spec.md
 * for each entry's reading of the game's own code. Offsets are in the
 * executable; halfwords little-endian. No game data is shipped.
 *
 * Each program's channel allocator (US 8C01E0C0) reads two side-by-side
 * size words: channel 0, the boot block, 0x00066800; channel 1, the race's
 * block, 0x00900000. Channel 1 asks for 256 KiB less (high half 0x0090 to
 * 0x008C) in all three. Channel 0 asks for 2 KiB less (low half 0x6800 to
 * 0x6000) in US and JP only: on a French console PAL has no proven spare. */

#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
/* Speed Devils with CD music On, in place of fix 5b's lists:
 * docs/cdda-speed-devils-music-study.md 7.2. Twenty halfwords per program.
 * Races: channel 1 (US 8C01E19C) asks 0x008b0000 bytes, 327,680 fewer than
 * the game. The race recorder's buffer (480,000 bytes, or 96,000 in time
 * attack) and the ghost's (96,000) no longer come out of it: their call
 * sites load a fixed address, 8C270000 and 8C290000, from a padding word
 * behind their routines. Both lie in the menu engine's letter pictures
 * (562,408 bytes), which no race uses and every menu start clears.
 * Menus: channel 0 asks 131,072 bytes more; nothing hands those out, and
 * they are the top 128 KiB of RAM, 8CFE0000. The two picture loaders use
 * that address for the 128 KiB they asked the pool for: the request's
 * literal, its call (jsr to mov) and the three releases (jsr to nop). The
 * menu engine's page block asks 5,808,128 bytes for 6,000,000. */
static const struct kui_game_vga_edit kui_memory_fit_speed_devils_us[] = {
    /* races */
    {0x00e19e, 0x0090, 0x008b}, {0x050fee, 0x4c0b, 0xd0a8},
    {0x05117e, 0x4c0b, 0xd044}, {0x051290, 0x0009, 0x0000},
    {0x051292, 0x0009, 0x8c27}, {0x053800, 0x4c0b, 0xd02e},
    {0x0538bc, 0x0009, 0x0000}, {0x0538be, 0x0009, 0x8c29},
    /* menus */
    {0x00e19a, 0x0006, 0x0008}, {0x0057e8, 0xe4fa, 0x0000},
    {0x0057ea, 0x8c01, 0x8cfe}, {0x00575c, 0x430b, 0x6033},
    {0x0057c4, 0x430b, 0x0009}, {0x005b40, 0x420b, 0x0009},
    {0x005c38, 0xe4fa, 0x0000}, {0x005c3a, 0x8c01, 0x8cfe},
    {0x005bd0, 0x430b, 0x6033}, {0x005eb0, 0x430b, 0x0009},
    {0x0a4300, 0x8d80, 0xa000}, {0x0a4302, 0x005b, 0x0058},
};

static const struct kui_game_vga_edit kui_memory_fit_speed_devils_pal[] = {
    /* races */
    {0x00e33e, 0x0090, 0x008b}, {0x05114e, 0x4c0b, 0xd0a8},
    {0x0512de, 0x4c0b, 0xd044}, {0x0513f0, 0x0009, 0x0000},
    {0x0513f2, 0x0009, 0x8c27}, {0x053960, 0x4c0b, 0xd02e},
    {0x053a1c, 0x0009, 0x0000}, {0x053a1e, 0x0009, 0x8c29},
    /* menus */
    {0x00e33a, 0x0006, 0x0008}, {0x0057e8, 0xe69a, 0x0000},
    {0x0057ea, 0x8c01, 0x8cfe}, {0x00575c, 0x430b, 0x6033},
    {0x0057c4, 0x430b, 0x0009}, {0x005b40, 0x420b, 0x0009},
    {0x005c38, 0xe69a, 0x0000}, {0x005c3a, 0x8c01, 0x8cfe},
    {0x005bd0, 0x430b, 0x6033}, {0x005eb0, 0x430b, 0x0009},
    {0x0a6260, 0x8d80, 0xa000}, {0x0a6262, 0x005b, 0x0058},
};

static const struct kui_game_vga_edit kui_memory_fit_speed_devils_jp[] = {
    /* races */
    {0x00e17e, 0x0090, 0x008b}, {0x05098e, 0x4c0b, 0xd0a8},
    {0x050b1e, 0x4c0b, 0xd044}, {0x050c30, 0x0009, 0x0000},
    {0x050c32, 0x0009, 0x8c27}, {0x0531a0, 0x4c0b, 0xd02e},
    {0x05325c, 0x0009, 0x0000}, {0x05325e, 0x0009, 0x8c29},
    /* menus */
    {0x00e17a, 0x0006, 0x0008}, {0x0057e8, 0xe4da, 0x0000},
    {0x0057ea, 0x8c01, 0x8cfe}, {0x00575c, 0x430b, 0x6033},
    {0x0057c4, 0x430b, 0x0009}, {0x005b40, 0x420b, 0x0009},
    {0x005c38, 0xe4da, 0x0000}, {0x005c3a, 0x8c01, 0x8cfe},
    {0x005bd0, 0x430b, 0x6033}, {0x005eb0, 0x430b, 0x0009},
    {0x0a4220, 0x8d80, 0xa000}, {0x0a4222, 0x005b, 0x0058},
};
#else
static const struct kui_game_vga_edit kui_memory_fit_speed_devils_us[] = {
    {0x00e198, 0x6800, 0x6000},
    {0x00e19e, 0x0090, 0x008c},
};

static const struct kui_game_vga_edit kui_memory_fit_speed_devils_pal[] = {
    {0x00e33e, 0x0090, 0x008c},
};

static const struct kui_game_vga_edit kui_memory_fit_speed_devils_jp[] = {
    {0x00e178, 0x6800, 0x6000},
    {0x00e17e, 0x0090, 0x008c},
};
#endif

#if defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2
/* Star Gladiator 2 (J, trial and retail) and Plasma Sword (U) with CD music
 * On: design M of docs/cdda-sg2-plasma-study.md (6.1 to 6.3), in trial
 * reader M only. Per program, six halfwords:
 * - the first two cut the translucent polygon list's size literal from
 *   0x00177000 to 0x00165000 (the vertex buffer's set-up, 4.8% of that
 *   list), so that the game keeps its room beside the reader's lease;
 * - the next two write a new end word (the program's end, rounded) into
 *   the 0x0900 padding after the SDK start-up's last branch, which no load
 *   or branch reaches;
 * - the last two point the start-up's end-word literal (only that one;
 *   crt0 keeps its own) at the new word, so the SDK pool starts 8 bytes
 *   past the program instead of 32 bytes into its code. */
static const struct kui_game_vga_edit kui_memory_fit_sg2_trial_jp[] = {
    {0x7f68dc, 0x7000, 0x5000},
    {0x7f68de, 0x0017, 0x0016},
    {0x852dac, 0x0900, 0x2b40},
    {0x852dae, 0x0900, 0x8c92},
    {0x852dcc, 0x0594, 0x2dac},
    {0x852dce, 0x8c0a, 0x8c86},
};

static const struct kui_game_vga_edit kui_memory_fit_sg2_jp[] = {
    {0x7f68dc, 0x7000, 0x5000},
    {0x7f68de, 0x0017, 0x0016},
    {0x852d8c, 0x0900, 0x2c40},
    {0x852d8e, 0x0900, 0x8c92},
    {0x852dac, 0x05d4, 0x2d8c},
    {0x852dae, 0x8c0a, 0x8c86},
};

static const struct kui_game_vga_edit kui_memory_fit_plasma_us[] = {
    {0x7f68bc, 0x7000, 0x5000},
    {0x7f68be, 0x0017, 0x0016},
    {0x852d6c, 0x0900, 0x2c60},
    {0x852d6e, 0x0900, 0x8c92},
    {0x852d8c, 0x06b4, 0x2d6c},
    {0x852d8e, 0x8c0a, 0x8c86},
};
#endif

#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
/* Viva Rock Vegas (Europe) with CD music On: docs/cdda-viva-stack-spec.md 2,
 * in trial reader V′ only. One halfword: the pool's RAM-end literal (one
 * load reads it) from 0D000000 to 0CFF0000, so that the pool ends below
 * the game's stack at the top 64 KiB of RAM. The stage moves the stack
 * there (kui/native_viva_stack.h) only when this row matched. */
static const struct kui_game_vga_edit kui_memory_fit_viva_pal[] = {
    {0x0a15fe, 0x0d00, 0x0cff},
};
#endif

#if defined(KUI_NATIVE_SPACE_RACE_FIT) && KUI_NATIVE_SPACE_RACE_FIT
/* Looney Tunes Space Race (Europe) with CD music On:
 * docs/cdda-looney-tunes-l1-spec.md, in trial reader S only. Two halfwords:
 * the start-up's literal at 8C078954 (one load reads it) from FFFF8800 to
 * FFFB17C0, so that the game's first pool request (the pool less 0x7800)
 * asks 290,880 bytes less, 0xD72640 bytes, and fits beside the reader's
 * lease. */
static const struct kui_game_vga_edit kui_memory_fit_space_race_eu[] = {
    {0x068954, 0x8800, 0x17c0},
    {0x068956, 0xffff, 0xfffb},
};
#endif

#if defined(KUI_NATIVE_YAMAZAKI_FIT) && KUI_NATIVE_YAMAZAKI_FIT
/* Yamazaki (Japan) with CD music On: docs/cdda-yamazaki-study.md, in reader
 * Y only. One halfword: the literal at 8C012180 (one load reads it), the 3D
 * work area's size, from 0x400000 to 0x3C0000 bytes, so that the game's
 * four pool requests fit beside the reader's lease. The game's 3D library
 * uses at most the block's first 0x200000 bytes. */
static const struct kui_game_vga_edit kui_memory_fit_yamazaki_jp[] = {
    {0x002182, 0x0040, 0x003c},
};
#endif

#if defined(KUI_NATIVE_COASTER2_FIT) && KUI_NATIVE_COASTER2_FIT
/* Jet Coaster Dream 2 (Japan) with CD music On:
 * docs/cdda-jet-coaster-dream-2-study.md. One halfword: the literal at
 * 8C01022C (one load reads it), the 3D vertex table's size, from 0x3A9800 to
 * 0x359800 bytes, so that the vertex buffer asked for after it fits beside
 * the reader's lease. The game's 3D library reaches at most 54,611 entries
 * of 64 bytes, 0x3554C0 bytes. */
static const struct kui_game_vga_edit kui_memory_fit_jet_coaster_dream_2_jp[] = {
    {0x00022e, 0x003a, 0x0035},
};
#endif

#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
/* Stunt GP (Europe) with CD music On: docs/cdda-stunt-gp-study.md. Six
 * halfwords:
 * - the first two point the start-up's end-word literal (8C03C7E8, both its
 *   loads are the pool's; crt0 keeps its own) at a word of the maths module
 *   that lies behind the zero-filled memory and is dead once the pool starts;
 * - the next two put the new end there: 8C245420, so the pool starts at
 *   8C245440 instead of 32 bytes into that module;
 * - the last two move the controllers' send buffer into the room this
 *   leaves (8C23F400): the library's receive room runs over the game's own
 *   send buffer, and the reader refuses two that overlap. */
static const struct kui_game_vga_edit kui_memory_fit_stunt_gp_eu[] = {
    {0x02c7e8, 0x500c, 0xf0bc},
    {0x02c7ea, 0x8c0d, 0x8c23},
    {0x22f0bc, 0xf3e4, 0x5420},
    {0x22f0be, 0x8c23, 0x8c24},
    {0x02eb04, 0xe64c, 0xf400},
    {0x02eb06, 0x8c19, 0x8c23},
};
#endif

#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
/* Expendable (Japan) with CD music On: docs/cdda-large-programs-study.md 2.2.
 * Two halfwords, one size: the block that holds the game's world, 9,000,000
 * bytes (0x00895440), asks 327,680 bytes less (0x00845440) and fits beside
 * the reader's lease. The literal at 8C044004 is the request; the one at
 * 8C014264 is the bound the load routine checks. The largest level set of
 * the disc and the staff roll stay below the new size. */
static const struct kui_game_vga_edit kui_memory_fit_expendable_jp[] = {
    {0x004266, 0x0089, 0x0084},
    {0x034006, 0x0089, 0x0084},
};
#endif

static const struct kui_game_vga_profile kui_game_memory_fit_profiles[] = {
    {"T17702N", "V1.004", 'U', 3564486u, 0x5cc79176u,
        kui_memory_fit_speed_devils_us,
        sizeof(kui_memory_fit_speed_devils_us) / sizeof(kui_memory_fit_speed_devils_us[0]),
        NULL, 0, NULL, 0},
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        kui_memory_fit_speed_devils_pal,
        sizeof(kui_memory_fit_speed_devils_pal) / sizeof(kui_memory_fit_speed_devils_pal[0]),
        NULL, 0, NULL, 0},
    {"T17702M", "V1.005", 'J', 3564678u, 0x6d8d7037u,
        kui_memory_fit_speed_devils_jp,
        sizeof(kui_memory_fit_speed_devils_jp) / sizeof(kui_memory_fit_speed_devils_jp[0]),
        NULL, 0, NULL, 0},
#if defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2
    {"6107181", "V1.000", 'J', 9513816u, 0x780dcabau,
        kui_memory_fit_sg2_trial_jp,
        sizeof(kui_memory_fit_sg2_trial_jp) / sizeof(kui_memory_fit_sg2_trial_jp[0]),
        NULL, 0, NULL, 0},
    {"T1204M", "V1.002", 'J', 9514072u, 0x3235bbf6u,
        kui_memory_fit_sg2_jp,
        sizeof(kui_memory_fit_sg2_jp) / sizeof(kui_memory_fit_sg2_jp[0]),
        NULL, 0, NULL, 0},
    {"T1207N", "V1.001", 'U', 9514104u, 0x0b9bd71cu,
        kui_memory_fit_plasma_us,
        sizeof(kui_memory_fit_plasma_us) / sizeof(kui_memory_fit_plasma_us[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    {"T-45003D50", "V1.002", 'E', 1581356u, 0x148a42b9u,
        kui_memory_fit_viva_pal,
        sizeof(kui_memory_fit_viva_pal) / sizeof(kui_memory_fit_viva_pal[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_SPACE_RACE_FIT) && KUI_NATIVE_SPACE_RACE_FIT
    {"T15108D", "V1.001", 'E', 2217196u, 0xbdded551u,
        kui_memory_fit_space_race_eu,
        sizeof(kui_memory_fit_space_race_eu) / sizeof(kui_memory_fit_space_race_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_YAMAZAKI_FIT) && KUI_NATIVE_YAMAZAKI_FIT
    {"HDR-0050", "V1.005", 'J', 911140u, 0xd6a1cbd6u,
        kui_memory_fit_yamazaki_jp,
        sizeof(kui_memory_fit_yamazaki_jp) / sizeof(kui_memory_fit_yamazaki_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_COASTER2_FIT) && KUI_NATIVE_COASTER2_FIT
    {"T41201M", "V1.003", 'J', 2162400u, 0x9cae595au,
        kui_memory_fit_jet_coaster_dream_2_jp,
        sizeof(kui_memory_fit_jet_coaster_dream_2_jp) / sizeof(kui_memory_fit_jet_coaster_dream_2_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
    {"T22904D 50", "V1.001", 'E', 2290668u, 0x350c57b6u,
        kui_memory_fit_stunt_gp_eu,
        sizeof(kui_memory_fit_stunt_gp_eu) / sizeof(kui_memory_fit_stunt_gp_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
    {"T15003M", "V1.001", 'J', 4932582u, 0xd1f8f4f2u,
        kui_memory_fit_expendable_jp,
        sizeof(kui_memory_fit_expendable_jp) / sizeof(kui_memory_fit_expendable_jp[0]),
        NULL, 0, NULL, 0},
#endif
};
