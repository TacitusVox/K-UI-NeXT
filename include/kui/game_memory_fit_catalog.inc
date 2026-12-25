/* Speed Devils with CD music On: fix 5b. See docs/cdda-speed-devils-5b-spec.md
 * for each entry's reading of the game's own code. Offsets are in the
 * executable; halfwords little-endian. No game data is shipped.
 *
 * Each program's channel allocator (US 8C01E0C0) reads two side-by-side
 * size words: channel 0, the boot block, 0x00066800; channel 1, the race's
 * block, 0x00900000. Channel 1 asks for 256 KiB less (high half 0x0090 to
 * 0x008C) in all three. Channel 0 asks for 2 KiB less (low half 0x6800 to
 * 0x6000) in US and JP only: on a French console PAL has no proven spare. */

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

#if defined(KUI_NATIVE_SEVENTH_CROSS_FIT) && KUI_NATIVE_SEVENTH_CROSS_FIT
/* Seventh Cross Evolution (US) with CD music On:
 * docs/cdda-hidden-start-study.md. No memory moves. One halfword: the high
 * half of the mask at 8C124884, from 0xA0000000 to 0. The controller
 * library's two start-up routines (8C1247CA and 8C124828, the only loads)
 * OR it into the address of their one-byte lock; without it they store the
 * cached address, as the 126 other programs with this interrupt routine
 * do, and the reader's check of that address holds. */
static const struct kui_game_vga_edit kui_memory_fit_seventh_cross_us[] = {
    {0x114886, 0xa000, 0x0000},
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
#if defined(KUI_NATIVE_SEVENTH_CROSS_FIT) && KUI_NATIVE_SEVENTH_CROSS_FIT
    {"T41301N", "V1.000", 'U', 1709892u, 0x84379c0cu,
        kui_memory_fit_seventh_cross_us,
        sizeof(kui_memory_fit_seventh_cross_us) / sizeof(kui_memory_fit_seventh_cross_us[0]),
        NULL, 0, NULL, 0},
#endif
};
