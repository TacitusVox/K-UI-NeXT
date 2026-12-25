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

#if defined(KUI_NATIVE_SOUND_ROWS) && KUI_NATIVE_SOUND_ROWS
/* Five games that read their sound banks from the disc straight into sound
 * memory, which no reader delivers: docs/cdda-sound-memory-games-study.md
 * 6.1 and 8.3, in reader sm only. The rows replace the body of the game's
 * own read routine with our own code: it takes one sector at a time into its
 * own buffer on the stack and copies it on, into sound memory with the sound
 * library's writer and into main memory with the game's own copy (Hydro
 * Thunder (US) has the latter for both). Its error path, its end and its
 * answer stay the game's. Never edited by hand:
 * docs/evidence/cdda-sound-memory-games-study/read_rows.py --rows FILE. */
/* Hydro Thunder (Europe) and its later US pressing V1.020, one program */
static const struct kui_game_vga_edit kui_memory_fit_hydro_thunder_v1009[] = {
    {0x089126, 0xd324, 0x6d63},
    {0x089128, 0x6163, 0x6853},
    {0x08912a, 0x430b, 0x7b1f},
    {0x08912c, 0x6053, 0xe0e0},
    {0x08912e, 0x6d03, 0x2b09},
    {0x089130, 0x2dd8, 0x3d82},
    {0x089132, 0x8d05, 0x8900},
    {0x089134, 0x6053, 0x68d3},
    {0x089136, 0x6463, 0x60c3},
    {0x089138, 0x345c, 0x66b3},
    {0x08913a, 0x34d8, 0xd321},
    {0x08913c, 0xa001, 0xe501},
    {0x08913e, 0x6143, 0x430b},
    {0x089140, 0x6163, 0x049e},
    {0x089142, 0xd31e, 0x2008},
    {0x089144, 0x430b, 0x8b52},
    {0x089146, 0x0009, 0x64a3},
    {0x089148, 0x2dd8, 0xd365},
    {0x08914a, 0x8f0c, 0x6043},
    {0x08914c, 0x6803, 0x4008},
    {0x08914e, 0xd31c, 0x4011},
    {0x089150, 0x60c3, 0x8900},
    {0x089152, 0x66a3, 0xd31a},
    {0x089154, 0x6583, 0x65b3},
    {0x089158, 0x049e, 0x6683},
    {0x08915a, 0x2008, 0x3a8c},
    {0x08915c, 0x8955, 0x3d88},
    {0x08915e, 0x9419, 0x2dd8},
    {0x089160, 0xd518, 0x8be6},
    {0x089162, 0xa045, 0xa052},
    {0x0891bc, 0xa4f4, 0x1e34},
    {0x0891be, 0x8c09, 0x8c0a},
};

/* Centipede (US) */
static const struct kui_game_vga_edit kui_memory_fit_centipede_us[] = {
    {0x09cdb0, 0x52f2, 0x6ef3},
    {0x09cdb2, 0x6423, 0x7e3b},
    {0x09cdb4, 0x55f4, 0xe0e0},
    {0x09cdb6, 0xd72b, 0x2e09},
    {0x09cdb8, 0x470b, 0x58f4},
    {0x09cdba, 0x0009, 0x51f2},
    {0x09cdbc, 0x035a, 0x3182},
    {0x09cdbe, 0x51f4, 0x8900},
    {0x09cdc0, 0x0317, 0x6813},
    {0x09cdc2, 0x011a, 0xd122},
    {0x09cdc4, 0x3218, 0x60f2},
    {0x09cdc6, 0x1f26, 0x4008},
    {0x09cdc8, 0x51f6, 0x041e},
    {0x09cdca, 0x2118, 0xd127},
    {0x09cdcc, 0x890e, 0xe501},
    {0x09cdce, 0x51f2, 0x410b},
    {0x09cdd0, 0x52f6, 0x66e3},
    {0x09cdd2, 0x3128, 0x2008},
    {0x09cdd4, 0x52f4, 0x8b2a},
    {0x09cdd6, 0x312c, 0x54f1},
    {0x09cdd8, 0x1f15, 0xd174},
    {0x09cdda, 0x54f5, 0x6043},
    {0x09cddc, 0x55f4, 0x4008},
    {0x09cdde, 0xd321, 0x4011},
    {0x09cde0, 0x430b, 0x8900},
    {0x09cde2, 0x0009, 0xd120},
    {0x09cde4, 0x025a, 0x65e3},
    {0x09cde6, 0x1f23, 0x410b},
    {0x09cde8, 0xa007, 0x6683},
    {0x09cdea, 0x0009, 0x51f1},
    {0x09cdec, 0x54f2, 0x318c},
    {0x09cdee, 0x55f4, 0x1f11},
    {0x09cdf0, 0xd31c, 0x51f2},
    {0x09cdf2, 0x430b, 0x3188},
    {0x09cdf4, 0x0009, 0x1f12},
    {0x09cdf6, 0x025a, 0x2118},
    {0x09cdf8, 0x1f23, 0x8bdf},
    {0x09cdfa, 0x51f6, 0xa0be},
    {0x09cdfc, 0x2118, 0x0009},
    {0x09ce64, 0x8d38, 0x2328},
};

/* Roadsters (US) */
static const struct kui_game_vga_edit kui_memory_fit_roadsters_us[] = {
    {0x0537ca, 0xd310, 0xa021},
    {0x0537cc, 0x6163, 0x6e63},
    {0x053810, 0x0009, 0x6953},
    {0x053812, 0x0009, 0x7d1f},
    {0x053814, 0x0009, 0xe0e0},
    {0x053816, 0x0009, 0x2d09},
    {0x053818, 0x0009, 0x3e92},
    {0x05381a, 0x0009, 0x8900},
    {0x05381c, 0x0009, 0x69e3},
    {0x05381e, 0x0009, 0x60b3},
    {0x053820, 0x6163, 0x66d3},
    {0x053822, 0xd328, 0xd329},
    {0x053824, 0x430b, 0xe501},
    {0x053826, 0x0009, 0x430b},
    {0x053828, 0xd827, 0x04ae},
    {0x05382a, 0x2ee8, 0x2008},
    {0x05382c, 0x8f09, 0x8b26},
    {0x05382e, 0x6903, 0x64c3},
    {0x053830, 0x60b3, 0xd327},
    {0x053832, 0x6593, 0x6043},
    {0x053834, 0x66c3, 0x4008},
    {0x053836, 0x480b, 0x4011},
    {0x053838, 0x04ae, 0x8900},
    {0x05383a, 0x2008, 0xd322},
    {0x05383c, 0x8929, 0x65d3},
    {0x05383e, 0xa01d, 0x430b},
    {0x053840, 0x0009, 0x6693},
    {0x053842, 0xd322, 0x3c9c},
    {0x053844, 0xe500, 0x3e98},
    {0x053846, 0x66e3, 0x2ee8},
    {0x053848, 0x430b, 0x8be6},
    {0x05384a, 0x64f2, 0xa022},
    {0x05384c, 0x79ff, 0x0009},
    {0x0538c4, 0x83b8, 0xaf86},
};

/* Roadsters (Europe) */
static const struct kui_game_vga_edit kui_memory_fit_roadsters_pal[] = {
    {0x056fea, 0xd310, 0xa021},
    {0x056fec, 0x6163, 0x6e63},
    {0x057030, 0x0009, 0x6953},
    {0x057032, 0x0009, 0x7d1f},
    {0x057034, 0x0009, 0xe0e0},
    {0x057036, 0x0009, 0x2d09},
    {0x057038, 0x0009, 0x3e92},
    {0x05703a, 0x0009, 0x8900},
    {0x05703c, 0x0009, 0x69e3},
    {0x05703e, 0x0009, 0x60b3},
    {0x057040, 0x6163, 0x66d3},
    {0x057042, 0xd328, 0xd329},
    {0x057044, 0x430b, 0xe501},
    {0x057046, 0x0009, 0x430b},
    {0x057048, 0xd827, 0x04ae},
    {0x05704a, 0x2ee8, 0x2008},
    {0x05704c, 0x8f09, 0x8b26},
    {0x05704e, 0x6903, 0x64c3},
    {0x057050, 0x60b3, 0xd327},
    {0x057052, 0x6593, 0x6043},
    {0x057054, 0x66c3, 0x4008},
    {0x057056, 0x480b, 0x4011},
    {0x057058, 0x04ae, 0x8900},
    {0x05705a, 0x2008, 0xd322},
    {0x05705c, 0x8929, 0x65d3},
    {0x05705e, 0xa01d, 0x430b},
    {0x057060, 0x0009, 0x6693},
    {0x057062, 0xd322, 0x3c9c},
    {0x057064, 0xe500, 0x3e98},
    {0x057066, 0x66e3, 0x2ee8},
    {0x057068, 0x430b, 0x8be6},
    {0x05706a, 0x64f2, 0xa022},
    {0x05706c, 0x79ff, 0x0009},
    {0x0570e4, 0xc8f8, 0xf516},
};

/* Hydro Thunder (US) */
static const struct kui_game_vga_edit kui_memory_fit_hydro_thunder_v1002[] = {
    {0x0aa358, 0xd214, 0x6d63},
    {0x0aa35a, 0x6163, 0x6943},
    {0x0aa35c, 0x420b, 0x7b1f},
    {0x0aa35e, 0x6043, 0xe0e0},
    {0x0aa360, 0x6d03, 0x2b09},
    {0x0aa362, 0x2dd8, 0x3d92},
    {0x0aa364, 0x8d05, 0x8900},
    {0x0aa366, 0x6043, 0x69d3},
    {0x0aa368, 0x6563, 0x66b3},
    {0x0aa36a, 0x354c, 0xd312},
    {0x0aa36c, 0x35d8, 0xe501},
    {0x0aa36e, 0xa001, 0x430b},
    {0x0aa370, 0x6153, 0x64a3},
    {0x0aa372, 0x6163, 0x2008},
    {0x0aa374, 0xd30e, 0x8b43},
    {0x0aa376, 0x430b, 0xd335},
    {0x0aa378, 0x0009, 0x64c3},
    {0x0aa37a, 0xd80e, 0x65b3},
    {0x0aa37c, 0x2dd8, 0x430b},
    {0x0aa37e, 0x8f1f, 0x6693},
    {0x0aa380, 0x6903, 0x3c9c},
    {0x0aa382, 0x6593, 0x3d98},
    {0x0aa384, 0x66c3, 0x2dd8},
    {0x0aa386, 0x480b, 0x8bec},
    {0x0aa388, 0x64a3, 0xa048},
    {0x0aa38a, 0x2008, 0x0009},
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
#if defined(KUI_NATIVE_SOUND_ROWS) && KUI_NATIVE_SOUND_ROWS
    {"T-9702D-50", "V1.009", 'E', 1888290u, 0x55e9b520u,
        kui_memory_fit_hydro_thunder_v1009,
        sizeof(kui_memory_fit_hydro_thunder_v1009) / sizeof(kui_memory_fit_hydro_thunder_v1009[0]),
        NULL, 0, NULL, 0},
    {"T-9702N", "V1.020", 'U', 1888290u, 0x55e9b520u,
        kui_memory_fit_hydro_thunder_v1009,
        sizeof(kui_memory_fit_hydro_thunder_v1009) / sizeof(kui_memory_fit_hydro_thunder_v1009[0]),
        NULL, 0, NULL, 0},
    {"T40602N", "V1.004", 'U', 3332420u, 0x711a898au,
        kui_memory_fit_centipede_us,
        sizeof(kui_memory_fit_centipede_us) / sizeof(kui_memory_fit_centipede_us[0]),
        NULL, 0, NULL, 0},
    {"T22901N", "V1.007", 'U', 815104u, 0xf918aae8u,
        kui_memory_fit_roadsters_us,
        sizeof(kui_memory_fit_roadsters_us) / sizeof(kui_memory_fit_roadsters_us[0]),
        NULL, 0, NULL, 0},
    {"T22901D 50", "V1.010", 'E', 840576u, 0x702d56a6u,
        kui_memory_fit_roadsters_pal,
        sizeof(kui_memory_fit_roadsters_pal) / sizeof(kui_memory_fit_roadsters_pal[0]),
        NULL, 0, NULL, 0},
    {"T-9702N", "V1.002", 'U', 1922582u, 0x0bd36dcbu,
        kui_memory_fit_hydro_thunder_v1002,
        sizeof(kui_memory_fit_hydro_thunder_v1002) / sizeof(kui_memory_fit_hydro_thunder_v1002[0]),
        NULL, 0, NULL, 0},
#endif
};
