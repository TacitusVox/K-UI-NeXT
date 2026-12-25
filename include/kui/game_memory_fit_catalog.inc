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

#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
/* Rogue Spear (Europe) with CD music On: docs/cdda-rogue-spear-study.md 5 and
 * 6.2, in reader R only. The disc's launcher runs RELEASE.BIN, and the row is
 * that program's.
 * - 202BB0: the address of the word that says where the game's heap starts
 *   (one load reads it). It now names our own word at 8C010720, 8C4204E0, so
 *   the heap starts 0x47000 bytes higher, above the reader's memory.
 * - 00069C to 000723: the game loads and starts a fresh copy of itself before
 *   every mission. Its last call before the jump, to a helper that does
 *   nothing there, now goes to our own routine at 8C0106A0, in the place of
 *   helpers nothing calls: the routine copies the reader's changes, and this
 *   row's, onto the fresh copy. Its source is
 *   docs/evidence/cdda-rogue-spear-study/carry.S; the test compares.
 * - 121F02 and 122392: the two searches for a free sound port for a looping
 *   sound ask 19 ports from port 43 on instead of 20. Port 62 stays free for
 *   the CD music, which plays on ports 62 and 63. */
static const struct kui_game_vga_edit kui_memory_fit_rogue_spear_eu[] = {
    {0x00069c, 0xfe72, 0x06a0}, {0x00069e, 0x8c2c, 0x8c01}, {0x0006a0, 0xd21f, 0x57e4}, {0x0006a2, 0xe504, 0xd009},
    {0x0006a4, 0x6322, 0x3708}, {0x0006a6, 0x73fc, 0xc709}, {0x0006a8, 0x343c, 0x6603}, {0x0006aa, 0x3453, 0x6466},
    {0x0006ac, 0x8900, 0x2448}, {0x0006ae, 0x6453, 0x8909}, {0x0006b0, 0xe55f, 0x6566}, {0x0006b2, 0x3457, 0x6143},
    {0x0006b4, 0x8b00, 0x317c}, {0x0006b6, 0x6453, 0x6046}, {0x0006b8, 0x000b, 0x2102}, {0x0006ba, 0x6043, 0x4510},
    {0x0006bc, 0xd019, 0x8ffb}, {0x0006be, 0x000b, 0x7104}, {0x0006c0, 0x0009, 0xaff3}, {0x0006c2, 0xd419, 0x0009},
    {0x0006c4, 0x6340, 0x000b}, {0x0006c6, 0x2338, 0xe0ff}, {0x0006c8, 0x8901, 0x0000}, {0x0006ca, 0x000b, 0x8c01},
    {0x0006cc, 0x6043, 0x4278}, {0x0006ce, 0xe000, 0x8c2f}, {0x0006d0, 0x000b, 0x0003}, {0x0006d2, 0x0009, 0x0000},
    {0x0006d4, 0xd415, 0x2d6c}, {0x0006d6, 0x6340, 0x8c2f}, {0x0006d8, 0x2338, 0x0001}, {0x0006da, 0x8d08, 0x0000},
    {0x0006dc, 0xe500, 0x29ec}, {0x0006de, 0x6344, 0x8c2f}, {0x0006e0, 0x2338, 0x0001}, {0x0006e2, 0x8bfc, 0x0000},
    {0x0006e4, 0x7401, 0x6f50}, {0x0006e6, 0x6340, 0x8c2f}, {0x0006e8, 0x2338, 0x0003}, {0x0006ea, 0x8ff8, 0x0000},
    {0x0006ec, 0x7501, 0xfe8c}, {0x0006ee, 0x000b, 0x8c2c}, {0x0006f0, 0x6053, 0x0004}, {0x0006f2, 0xd50e, 0x0000},
    {0x0006f4, 0x6350, 0xa408}, {0x0006f6, 0x2338, 0x8c24}, {0x0006f8, 0x8d0b, 0x0003}, {0x0006fa, 0xe600, 0x0000},
    {0x0006fc, 0x3640, 0x2bb0}, {0x0006fe, 0x8b01, 0x8c21}, {0x000700, 0x000b, 0x0001}, {0x000702, 0x6053, 0x0000},
    {0x000704, 0x6354, 0x1f00}, {0x000706, 0x2338, 0x8c13}, {0x000708, 0x8bfc, 0x0001}, {0x00070a, 0x6350, 0x0000},
    {0x00070c, 0x2338, 0x2390}, {0x00070e, 0x8ff5, 0x8c13}, {0x000710, 0x7601, 0x0001}, {0x000712, 0xe000, 0x0000},
    {0x000714, 0x000b, 0x069c}, {0x000716, 0x0009, 0x8c01}, {0x000718, 0x0009, 0x0022}, {0x00071a, 0x0009, 0x0000},
    {0x00071c, 0x0009, 0x0000}, {0x00071e, 0x0009, 0x0000}, {0x000720, 0xdf18, 0x04e0}, {0x000722, 0x8c25, 0x8c42},
    {0x121f02, 0xe314, 0xe313}, {0x122392, 0xe314, 0xe313}, {0x202bb0, 0x3f54, 0x0720}, {0x202bb2, 0x8c31, 0x8c01},
};
#endif

#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
/* Test Drive V-Rally (US) and V-Rally 2 Expert Edition (E) with CD music On:
 * docs/cdda-v-rally-study.md, in their own reader only. The game gives its
 * memory-card library work memory for eight 1 MB cards. With memory for eight
 * 256 KB cards it asks its heap for 0x59000 bytes less: the library's capacity
 * goes from 122 to 33 (one immediate) and the buffer from 0x7A100 to 0x21100
 * bytes (one literal). The word at the program's end, where the game's heap
 * starts, goes up by the lease's 0x47000 bytes: the reader gets the place.
 * The last halfword is the game's own sound slots, 62 instead of 64 (one
 * immediate): slot and channel are the same number, and the music plays on
 * 62 and 63. */
static const struct kui_game_vga_edit kui_memory_fit_vrally_us[] = {
    {0x0ade54, 0xe47a, 0xe421}, {0x0ade74, 0xa100, 0x1100}, {0x0ade76, 0x0007, 0x0002},
    {0x23cd2c, 0xfa80, 0x6a80}, {0x23cd2e, 0x8c35, 0x8c3a}, {0x0a9cd0, 0xe040, 0xe03e},
};
static const struct kui_game_vga_edit kui_memory_fit_vrally2_eu[] = {
    {0x0ad880, 0xe47a, 0xe421}, {0x0ad8a0, 0xa100, 0x1100}, {0x0ad8a2, 0x0007, 0x0002},
    {0x23c6ec, 0xf360, 0x6360}, {0x23c6ee, 0x8c35, 0x8c3a}, {0x0a96fc, 0xe040, 0xe03e},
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
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    {"T45002D-05", "V1.001", 'E', 3215524u, 0xcda7d79cu,
        kui_memory_fit_rogue_spear_eu,
        sizeof(kui_memory_fit_rogue_spear_eu) / sizeof(kui_memory_fit_rogue_spear_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
    {"T15110N", "V1.001", 'U', 2401060u, 0x4f65a454u,
        kui_memory_fit_vrally_us,
        sizeof(kui_memory_fit_vrally_us) / sizeof(kui_memory_fit_vrally_us[0]),
        NULL, 0, NULL, 0},
    {"T15105D 50", "V0.002", 'E', 2399460u, 0x9ad00b70u,
        kui_memory_fit_vrally2_eu,
        sizeof(kui_memory_fit_vrally2_eu) / sizeof(kui_memory_fit_vrally2_eu[0]),
        NULL, 0, NULL, 0},
#endif
};
