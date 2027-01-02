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

/* Reader M's drawing list, its size's low halfword (the rows below). */
#if defined(KUI_NATIVE_SG2_ROOM) && KUI_NATIVE_SG2_ROOM
#define KUI_SG2_LIST_LOW 0x3000
#else
#define KUI_SG2_LIST_LOW 0x5000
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
 *   past the program instead of 32 bytes into its code.
 * With KUI_NATIVE_SG2_ROOM the size is 0x00163000 instead (5.3% of the
 * list), which leaves the pool 32,768 bytes more: with 0x00165000 the
 * Capcom logo's last model found no room (docs/cdda-sg2-logo-memory.md). */
static const struct kui_game_vga_edit kui_memory_fit_sg2_trial_jp[] = {
    {0x7f68dc, 0x7000, KUI_SG2_LIST_LOW},
    {0x7f68de, 0x0017, 0x0016},
    {0x852dac, 0x0900, 0x2b40},
    {0x852dae, 0x0900, 0x8c92},
    {0x852dcc, 0x0594, 0x2dac},
    {0x852dce, 0x8c0a, 0x8c86},
};

static const struct kui_game_vga_edit kui_memory_fit_sg2_jp[] = {
    {0x7f68dc, 0x7000, KUI_SG2_LIST_LOW},
    {0x7f68de, 0x0017, 0x0016},
    {0x852d8c, 0x0900, 0x2c40},
    {0x852d8e, 0x0900, 0x8c92},
    {0x852dac, 0x05d4, 0x2d8c},
    {0x852dae, 0x8c0a, 0x8c86},
};

static const struct kui_game_vga_edit kui_memory_fit_plasma_us[] = {
    {0x7f68bc, 0x7000, KUI_SG2_LIST_LOW},
    {0x7f68be, 0x0017, 0x0016},
    {0x852d6c, 0x0900, 0x2c60},
    {0x852d6e, 0x0900, 0x8c92},
    {0x852d8c, 0x06b4, 0x2d6c},
    {0x852d8e, 0x8c0a, 0x8c86},
};
#endif

#if defined(KUI_NATIVE_PLASMA_E) && KUI_NATIVE_PLASMA_E
/* Plasma Sword (Europe) with CD music On: the same six halfwords as design
 * M's, at this program's places (docs/cdda-nine-mb-programs-study.md). */
static const struct kui_game_vga_edit kui_memory_fit_plasma_pal[] = {
    {0x7f6fa0, 0x7000, KUI_SG2_LIST_LOW},
    {0x7f6fa2, 0x0017, 0x0016},
    {0x85368c, 0x0900, 0x3f40},
    {0x85368e, 0x0900, 0x8c92},
    {0x8536ac, 0x06b4, 0x368c},
    {0x8536ae, 0x8c0a, 0x8c86},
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

#if defined(KUI_NATIVE_SPACE_RACE_US_FIT) && KUI_NATIVE_SPACE_RACE_US_FIT
/* Looney Tunes Space Race (US) with CD music On: the European row's change
 * in the US program (docs/cdda-looney-tunes-l1-spec.md,
 * docs/evidence/cdda-us-twins-build). The literal is at 8C078DD4; one load
 * reads it, 8C078D66. The request, the pool less 0x7800, asks 290,880 bytes
 * less, 0xD70640 bytes, and leaves the same 960 units beside the lease. */
static const struct kui_game_vga_edit kui_memory_fit_space_race_us[] = {
    {0x068dd4, 0x8800, 0x17c0},
    {0x068dd6, 0xffff, 0xfffb},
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

#if defined(KUI_NATIVE_SDO_FIT) && KUI_NATIVE_SDO_FIT
/* Speed Devils Online (Europe) with CD music On:
 * docs/cdda-speed-devils-online-study.md 9.5. One halfword of its SDO.BIN:
 * the literal at 8C063F1C (one load reads it, 8C063E56, in the routine that
 * makes the game's three blocks), the race block's size, from 0x800000 to
 * 0x7E0000 bytes. The 131,072 bytes go to the pool: the menus read one plain
 * 512 x 256 picture, 262,144 bytes, and beside the reader's lease the pool
 * is 85,921 to 102,817 bytes short of it. */
static const struct kui_game_vga_edit kui_memory_fit_speed_devils_online_eu[] = {
    {0x053f1e, 0x0080, 0x007e},
};
#endif

#if defined(KUI_NATIVE_SDO_US_FIT) && KUI_NATIVE_SDO_US_FIT
/* Speed Devils Online (US) with CD music On: the same block of its SDO.BIN,
 * from 0x800000 to 0x7E0000 bytes, for the same picture (the two discs'
 * picture files have the same sizes). The literal is at 8C063EE0; one load
 * reads it, 8C063E1A. */
static const struct kui_game_vga_edit kui_memory_fit_speed_devils_online_us[] = {
    {0x053ee2, 0x0080, 0x007e},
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
/* Hydro Thunder (Europe) and its later US pressing V1.020, one program. With
 * KUI_NATIVE_HYDRO_PICTURE (docs/lag-study-2027-01-02.md, reader ht) one more:
 * at every refresh the game switches the picture off, changes the display's
 * address and switches it on again. The call that switches it off is a NOP. */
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
#if defined(KUI_NATIVE_HYDRO_PICTURE) && KUI_NATIVE_HYDRO_PICTURE
    {0x1a649c, 0x4e0b, 0x0009},
#endif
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

/* Roadsters (US)
 * With KUI_NATIVE_ROADSTERS_ROOM (docs/cdda-roadsters-reboot.md) the last
 * halfwords of this row and the next move the start of the game's drawing
 * buffer. It lies at a fixed address, 8CC00000, which the reader's lease
 * covers. Here it starts above the lease, at 8CC10000 (US) or 8CC18000
 * (Europe), and ends where it did, at 8CF80000: 1.8% or 2.7% smaller. The
 * size literal counts 4-byte words. */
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
#if defined(KUI_NATIVE_ROADSTERS_ROOM) && KUI_NATIVE_ROADSTERS_ROOM
    {0x005c0c, 0x0000, 0xc000},
    {0x005c0e, 0x000e, 0x000d},
    {0x07fa12, 0x0cc0, 0x0cc1},
#endif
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
#if defined(KUI_NATIVE_ROADSTERS_ROOM) && KUI_NATIVE_ROADSTERS_ROOM
    {0x005dcc, 0x0000, 0xa000},
    {0x005dce, 0x000e, 0x000d},
    {0x084d68, 0x0000, 0x8000},
    {0x084d6a, 0x0cc0, 0x0cc1},
#endif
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

#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
/* Quake III Arena (US) with CD music On: docs/pack-quake3-cdda-spec.md 5.3, in
 * its own reader only; the program is QUAKE3/Q3_USA.BIN, which K-UI starts in
 * place of the disc's launcher. The word at the program's end, where the
 * game's 16 KB pool and behind it its level memory start, goes up by the
 * lease's 0x47000 bytes: the reader gets the place, and the level memory,
 * which ends at 8CFF0000, is that much smaller.
 * The third halfword is the number of the game's looping sounds, 14 instead
 * of 16 (one immediate): they have the sound channels from 48 up, and the
 * music plays on 62 and 63.
 * The last halfword is a branch in the disc library's routine that closes a
 * file (8C119C80). Behind its real work that routine sets timer 0 to another
 * rate, with an interrupt; the music's clock is that timer as the library's
 * own start leaves it, so every play was dropped (console, 1 January 2027).
 * The branch goes past that stretch, which does nothing else, to the
 * routine's own end. */
static const struct kui_game_vga_edit kui_memory_fit_quake3_us[] = {
    {0x13da94, 0xb460, 0x2460}, {0x13da96, 0x8c54, 0x8c59}, {0x040816, 0xe010, 0xe00e},
    {0x109cb6, 0x9394, 0xa0cf},
};
#endif

#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* Mortal Kombat Gold (US, V1.006 and V1.001) with CD music On:
 * docs/cdda-mk-gold-study.md, in their own reader only. The game reads its
 * sound banks from the disc straight into sound memory, which no reader
 * serves. Its own file routine now reads one sector at a time into the buffer
 * that it already has on its stack, and copies each one on. V1.006 copies
 * with the sound library's writer for sound memory and with memcpy for the
 * rest; V1.001 with memcpy, as that program does itself. Written by
 * docs/evidence/cdda-mk-gold-study/mk_rows.py.
 * With KUI_NATIVE_MK_CHANNELS the last halfwords keep the game's sounds off
 * channels 62 and 63, which carry the reader's music: V1.006 plays each sound
 * on the next channel and now goes round after 61, not 63; V1.001 takes the
 * sound library's first free channel, whose search now ends at 61. */
static const struct kui_game_vga_edit kui_memory_fit_mortal_kombat_gold_v1006[] = {
    {0x051064, 0xd341, 0x6a63}, {0x051066, 0x6463, 0xdd3b}, {0x051068, 0x430b, 0x4908}, {0x05106a, 0x6573, 0x6873},
    {0x05106c, 0x025a, 0x7b1f}, {0x05106e, 0x0277, 0xe0e0}, {0x051070, 0x6a63, 0x2b09}, {0x051072, 0x011a, 0x3a82},
    {0x051074, 0x3a18, 0x8900}, {0x051076, 0x2aa8, 0x68a3}, {0x051078, 0x8d04, 0x6093}, {0x05107a, 0x6573, 0x66b3},
    {0x05107c, 0x36a8, 0xd33c}, {0x05107e, 0x6463, 0xe501}, {0x051080, 0xa001, 0x430b}, {0x051082, 0x347c, 0x04de},
    {0x051084, 0x6463, 0x2008}, {0x051086, 0x430b, 0x8b3b}, {0x051088, 0x2aa8, 0x64c3}, {0x05108a, 0x8f19, 0xd33c},
    {0x05108c, 0x085a, 0x6043}, {0x05108e, 0xd138, 0x4008}, {0x051090, 0xd030, 0x4011}, {0x051092, 0x4908, 0x8900},
    {0x051094, 0x6583, 0xd335}, {0x051096, 0x66c3, 0x65b3}, {0x051098, 0x410b, 0x430b}, {0x05109a, 0x049e, 0x6683},
    {0x05109c, 0x6103, 0x3c8c}, {0x05109e, 0x2118, 0x3a88}, {0x0510a0, 0x8d46, 0x2aa8}, {0x0510a2, 0xe001, 0x8be6},
    {0x0510a4, 0xa02c, 0xa043}, {0x05116c, 0x8d08, 0x46da},
#if defined(KUI_NATIVE_MK_CHANNELS) && KUI_NATIVE_MK_CHANNELS
    {0x0506d4, 0x8840, 0x883e}, {0x050858, 0x8840, 0x883e},
#endif
};
static const struct kui_game_vga_edit kui_memory_fit_mortal_kombat_gold_v1001[] = {
    {0x050104, 0xd341, 0x6a63}, {0x050106, 0x6463, 0xdd3b}, {0x050108, 0x430b, 0x4908}, {0x05010a, 0x6573, 0x6873},
    {0x05010c, 0x025a, 0x7b1f}, {0x05010e, 0x0277, 0xe0e0}, {0x050110, 0x6a63, 0x2b09}, {0x050112, 0x011a, 0x3a82},
    {0x050114, 0x3a18, 0x8900}, {0x050116, 0x2aa8, 0x68a3}, {0x050118, 0x8d04, 0x6093}, {0x05011a, 0x6573, 0x66b3},
    {0x05011c, 0x36a8, 0xd33c}, {0x05011e, 0x6463, 0xe501}, {0x050120, 0xa001, 0x430b}, {0x050122, 0x347c, 0x04de},
    {0x050124, 0x6463, 0x2008}, {0x050126, 0x430b, 0x8b3b}, {0x050128, 0x2aa8, 0xd33c}, {0x05012a, 0x8f19, 0x64c3},
    {0x05012c, 0x085a, 0x65b3}, {0x05012e, 0xd138, 0x430b}, {0x050130, 0xd030, 0x6683}, {0x050132, 0x4908, 0x3c8c},
    {0x050134, 0x6583, 0x3a88}, {0x050136, 0x66c3, 0x2aa8}, {0x050138, 0x410b, 0x8beb}, {0x05013a, 0x049e, 0xa048},
    {0x05013c, 0x6103, 0x0009},
#if defined(KUI_NATIVE_MK_CHANNELS) && KUI_NATIVE_MK_CHANNELS
    {0x162f9e, 0x60d3, 0xe03e},
#endif
};
#endif

#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
/* Mortal Kombat Gold (Europe, V1.006), in a reader of its own: US V1.006's
 * halfwords at the same places; the sound library's writer lies elsewhere. */
static const struct kui_game_vga_edit kui_memory_fit_mortal_kombat_gold_eu[] = {
    {0x051064, 0xd341, 0x6a63}, {0x051066, 0x6463, 0xdd3b}, {0x051068, 0x430b, 0x4908}, {0x05106a, 0x6573, 0x6873},
    {0x05106c, 0x025a, 0x7b1f}, {0x05106e, 0x0277, 0xe0e0}, {0x051070, 0x6a63, 0x2b09}, {0x051072, 0x011a, 0x3a82},
    {0x051074, 0x3a18, 0x8900}, {0x051076, 0x2aa8, 0x68a3}, {0x051078, 0x8d04, 0x6093}, {0x05107a, 0x6573, 0x66b3},
    {0x05107c, 0x36a8, 0xd33c}, {0x05107e, 0x6463, 0xe501}, {0x051080, 0xa001, 0x430b}, {0x051082, 0x347c, 0x04de},
    {0x051084, 0x6463, 0x2008}, {0x051086, 0x430b, 0x8b3b}, {0x051088, 0x2aa8, 0x64c3}, {0x05108a, 0x8f19, 0xd33c},
    {0x05108c, 0x085a, 0x6043}, {0x05108e, 0xd138, 0x4008}, {0x051090, 0xd030, 0x4011}, {0x051092, 0x4908, 0x8900},
    {0x051094, 0x6583, 0xd335}, {0x051096, 0x66c3, 0x65b3}, {0x051098, 0x410b, 0x430b}, {0x05109a, 0x049e, 0x6683},
    {0x05109c, 0x6103, 0x3c8c}, {0x05109e, 0x2118, 0x3a88}, {0x0510a0, 0x8d46, 0x2aa8}, {0x0510a2, 0xe001, 0x8be6},
    {0x0510a4, 0xa02c, 0xa043}, {0x05116c, 0x91c8, 0x4b9a},
#if defined(KUI_NATIVE_MK_CHANNELS) && KUI_NATIVE_MK_CHANNELS
    {0x0506d4, 0x8840, 0x883e}, {0x050858, 0x8840, 0x883e},
#endif
};
#endif

#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
/* NBA Hoopz (US and Europe; docs/stragglers-for-3.0-study.md 5.1), in its own
 * reader only: the game's memory manager starts at the program's end plus
 * 0x67000 instead of 0x20000, above the reader's place.
 * Once at its start the game looks for its music's first sound: 150 raw
 * sectors from 75 before track 4, so half of them from the gap, which no disc
 * image holds. Here it reads from the track's first sector, and its count of
 * samples starts at 0 instead of -44100: the same answer, as the gap is
 * silent. It also asks the drive for CD-DA sectors (type 0x200), which the
 * reader's disc service does not know: type 0, any sector, gives the same
 * bytes (docs/stragglers-for-3.0-build.md, NBA Hoopz's start). */
static const struct kui_game_vga_edit kui_memory_fit_nba_hoopz[] = {
    {0x0488c0, 0x0000, 0x7000}, {0x0488c2, 0x0002, 0x0006},
    {0x04fd4a, 0x74b5, 0x7400}, {0x04fde6, 0x0200, 0x0000}, {0x04fe10, 0x53bc, 0x0000}, {0x04fe12, 0xffff, 0x0000},
};
static const struct kui_game_vga_edit kui_memory_fit_nba_hoopz_eu[] = {
    {0x0488c0, 0x0000, 0x7000}, {0x0488c2, 0x0002, 0x0006},
    {0x04fe0a, 0x74b5, 0x7400}, {0x04fea6, 0x0200, 0x0000}, {0x04fed0, 0x53bc, 0x0000}, {0x04fed2, 0xffff, 0x0000},
};
#endif

#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
/* Sega Worldwide Soccer 2000 (Europe, V1.200 and V1.300) and its Euro
 * Edition (docs/stragglers-for-3.0-study.md 5.2), in their own reader only:
 * the word that holds the program's end, where the game's memory manager
 * starts, goes up by 0x47000, above the reader's place. */
static const struct kui_game_vga_edit kui_memory_fit_soccer_2000_v1200[] = {
    {0x108a64, 0x7600, 0xe600}, {0x108a66, 0x8c19, 0x8c1d},
};
static const struct kui_game_vga_edit kui_memory_fit_soccer_2000_v1300[] = {
    {0x108aa4, 0x7640, 0xe640}, {0x108aa6, 0x8c19, 0x8c1d},
};
static const struct kui_game_vga_edit kui_memory_fit_soccer_2000_euro[] = {
    {0x1452d0, 0xd840, 0x4840}, {0x1452d2, 0x8c1f, 0x8c24},
};
#endif

#if defined(KUI_NATIVE_GGX_FIT) && KUI_NATIVE_GGX_FIT
/* Guilty Gear X (Japan) with CD music On, in its own reader only
 * (docs/cdda-unknown-sound-driver-study.md 4): the picture buffer starts at
 * 0CFB9000, above the reader's place; the menu tunes go to the sound chip
 * through the game's own empty memory instead of that place; and at the end
 * of the sound start the driver's list of channels leaves out 62 and 63, with
 * the mark that the reader's sound output looks for. The last two: the main
 * loop's timer routine, 8C08AD90, no longer stops timer 0 and no longer sets
 * its count back in every frame; the reader's music keeps time by that count.
 * Written by docs/evidence/cdda-unknown-sound-driver-study/ggx_edits.py. */
static const struct kui_game_vga_edit kui_memory_fit_guilty_gear_x_jp[] = {
    {0x000318, 0xc000, 0x9000}, {0x00031a, 0x0cf9, 0x0cfb}, {0x063c48, 0x2fe6, 0x2fe6}, {0x063c4a, 0x2fd6, 0x4f22},
    {0x063c4c, 0x4f22, 0xd030}, {0x063c4e, 0x9054, 0x4408}, {0x063c50, 0x3f0c, 0x044e}, {0x063c52, 0x9053, 0x2448},
    {0x063c54, 0x65f3, 0x8917}, {0x063c56, 0xd32f, 0x9e1a}, {0x063c58, 0xd22d, 0x4e28}, {0x063c5a, 0x430b, 0x50e2},
    {0x063c5c, 0x61f3, 0x2008}, {0x063c5e, 0x6e43, 0x8b12}, {0x063c60, 0x4e08, 0xd32e}, {0x063c62, 0x3e5c, 0x65e3},
    {0x063c64, 0x63e2, 0x430b}, {0x063c66, 0x2338, 0x7520}, {0x063c68, 0x890e, 0x2008}, {0x063c6a, 0xdd2b, 0x8b04},
    {0x063c6c, 0xd32b, 0xd32c}, {0x063c6e, 0x65d3, 0x64e3}, {0x063c70, 0x430b, 0x7420}, {0x063c72, 0x64e2, 0x430b},
    {0x063c74, 0x6403, 0xe507}, {0x063c76, 0x2448, 0x2f06}, {0x063c78, 0x8b04, 0xd305}, {0x063c7a, 0xd329, 0x64e3},
    {0x063c7c, 0xe507, 0xe517}, {0x063c7e, 0x430b, 0x430b}, {0x063c80, 0x64d3, 0x4528}, {0x063c82, 0x6403, 0xa001},
    {0x063c84, 0x6043, 0x60f6}, {0x063c86, 0x0009, 0xe000}, {0x063c88, 0x9138, 0x4f26}, {0x063c8a, 0x3f1c, 0x000b},
    {0x063c8c, 0x4f26, 0x6ef6}, {0x063c8e, 0x6df6, 0x0c19}, {0x063c90, 0x000b, 0x5f10}, {0x063c92, 0x6ef6, 0x8c02},
    {0x06423e, 0x2008, 0xd302}, {0x064240, 0x8d05, 0xd402}, {0x064242, 0x6403, 0xd503}, {0x064244, 0x6543, 0x432b},
    {0x064246, 0xd233, 0x4f26}, {0x064248, 0xd431, 0x02d0}, {0x06424a, 0x422b, 0x8c09}, {0x06424c, 0x4f26, 0x3e02},
    {0x06424e, 0x4f26, 0x4b00}, {0x064250, 0x000b, 0xb300}, {0x064252, 0x0009, 0xa080},
    {0x07adaa, 0x2520, 0x0009}, {0x07adbe, 0x2262, 0x0009},
};
#endif

#if defined(KUI_NATIVE_GGS_FIT) && KUI_NATIVE_GGS_FIT
/* Its sample disc (6107937) with CD music On, in that disc's own reader
 * (section 6): the picture buffer starts at 0CFBF000; of the three menu tunes
 * only 27, the one that reached above the reader's place, goes through the
 * game's own empty memory; the sound start's end and the timer routine are the
 * full game's changes. Written by docs/evidence/cdda-ggs-guard-build/ggs_edits.py. */
static const struct kui_game_vga_edit kui_memory_fit_guilty_gear_x_sample_jp[] = {
    {0x000310, 0xc000, 0xf000}, {0x000312, 0x0cf9, 0x0cfb}, {0x05ce0a, 0x60d3, 0xde32}, {0x05ce0c, 0x0009, 0x60d3},
    {0x05ce0e, 0x8817, 0x8817}, {0x05ce10, 0x8b02, 0x8907}, {0x05ce12, 0xde30, 0xde31}, {0x05ce14, 0xa00a, 0x881b},
    {0x05ce16, 0x0009, 0x8b04}, {0x05ce18, 0xd42f, 0xde32}, {0x05ce1a, 0x60d3, 0x50e2}, {0x05ce1c, 0x0009, 0x2008},
    {0x05ce1e, 0x8818, 0x8b19}, {0x05ce20, 0x8b01, 0x7e20}, {0x05ce22, 0xa003, 0x64d3}, {0x05ce24, 0x6e43, 0x4408},
    {0x05ce26, 0x881b, 0x34fc}, {0x05ce28, 0x8b00, 0x65e3}, {0x05ce2a, 0x6e43, 0xd22c}, {0x05ce2c, 0x64d3, 0x420b},
    {0x05ce2e, 0x63f3, 0x6442}, {0x05ce30, 0xd22a, 0xd32b}, {0x05ce32, 0x4408, 0xe507}, {0x05ce34, 0x65e3, 0x430b},
    {0x05ce36, 0x343c, 0x64e3}, {0x05ce38, 0x420b, 0x60d3}, {0x05ce3a, 0x6442, 0x881b}, {0x05ce3c, 0xd328, 0x8b0a},
    {0x05ce3e, 0xe507, 0xd429}, {0x05ce40, 0x430b, 0xe517}, {0x05ce42, 0x64e3, 0xd302}, {0x05ce44, 0x2008, 0x430b},
    {0x05ce46, 0x8d05, 0x4528}, {0x05ce48, 0x6403, 0xa004}, {0x05ce4a, 0x6543, 0x0009}, {0x05ce4c, 0xd326, 0x4bcc},
    {0x05ce4e, 0xd425, 0x8c02}, {0x05ce50, 0x430b, 0x0009}, {0x05ce52, 0x0009, 0x0009}, {0x05cee4, 0x2a58, 0x0000},
    {0x05cee6, 0x8c09, 0x0c19}, {0x05d402, 0x2008, 0xd302}, {0x05d404, 0x8d05, 0xd402}, {0x05d406, 0x6403, 0xd503},
    {0x05d408, 0x6543, 0x432b}, {0x05d40a, 0xd225, 0x4f26}, {0x05d40c, 0xd423, 0xff30}, {0x05d40e, 0x422b, 0x8c07},
    {0x05d410, 0x4f26, 0x3e02}, {0x05d412, 0x4f26, 0x4b00}, {0x05d414, 0x000b, 0xb300}, {0x05d416, 0x0009, 0xa080},
    {0x06aa0a, 0x2520, 0x0009}, {0x06aa1e, 0x2262, 0x0009},
};
#endif

#if defined(KUI_NATIVE_SOUND_ROWS2) && KUI_NATIVE_SOUND_ROWS2
/* Five more programs that read their sound banks from the disc straight into
 * sound memory, in reader sm2 only: docs/cdda-few-tracks-failures.md. The
 * change is the one of KUI_NATIVE_SOUND_ROWS above. NFL Blitz 2000's three
 * programs take the same code. NFL Blitz 2001 and Arabian Nights have the
 * routine from another compiler: its buffer lies at a fixed address, and it
 * keeps the library's hold on the disc around its reads. Arabian Nights'
 * first two halfwords make its opaque drawing list 65,536 bytes smaller (all
 * lists had 6,560,000), so that its 8 MB block fits beside the reader. Never
 * edited by hand: docs/evidence/cdda-sound-memory-2-build/rows.py --rows FILE. */
/* NFL Blitz 2000 (US, V2.000) */
static const struct kui_game_vga_edit kui_memory_fit_nfl_blitz_2000_v2000[] = {
    {0x0aa280, 0xd320, 0x6d63}, {0x0aa282, 0x6163, 0x6853}, {0x0aa284, 0x430b, 0x7b1f},
    {0x0aa286, 0x6053, 0xe0e0}, {0x0aa288, 0x6d03, 0x2b09}, {0x0aa28a, 0x2dd8, 0x3d82},
    {0x0aa28c, 0x8d05, 0x8900}, {0x0aa28e, 0x6053, 0x68d3}, {0x0aa290, 0x6463, 0x60c3},
    {0x0aa292, 0x345c, 0x66b3}, {0x0aa294, 0x34d8, 0xd31d}, {0x0aa296, 0xa001, 0xe501},
    {0x0aa298, 0x6143, 0x430b}, {0x0aa29a, 0x6163, 0x049e}, {0x0aa29c, 0xd31a, 0x2008},
    {0x0aa29e, 0x430b, 0x8b4f}, {0x0aa2a0, 0x0009, 0x64a3}, {0x0aa2a2, 0x2dd8, 0xd342},
    {0x0aa2a4, 0x8f0c, 0x6043}, {0x0aa2a6, 0x6803, 0x4008}, {0x0aa2a8, 0xd318, 0x4011},
    {0x0aa2aa, 0x60c3, 0x8900}, {0x0aa2ac, 0x66a3, 0xd315}, {0x0aa2ae, 0x6583, 0x65b3},
    {0x0aa2b2, 0x049e, 0x6683}, {0x0aa2b4, 0x2008, 0x3a8c}, {0x0aa2b6, 0x8952, 0x3d88},
    {0x0aa2b8, 0x9422, 0x2dd8}, {0x0aa2ba, 0xd515, 0x8be6}, {0x0aa2bc, 0xa042, 0xa04f},
    {0x0aa304, 0x6224, 0x0886}, {0x0aa306, 0x8c0b, 0x8c0c},
};
/* NFL Blitz 2000 (US, V1.002) */
static const struct kui_game_vga_edit kui_memory_fit_nfl_blitz_2000_v1002[] = {
    {0x0ab7a0, 0xd320, 0x6d63}, {0x0ab7a2, 0x6163, 0x6853}, {0x0ab7a4, 0x430b, 0x7b1f},
    {0x0ab7a6, 0x6053, 0xe0e0}, {0x0ab7a8, 0x6d03, 0x2b09}, {0x0ab7aa, 0x2dd8, 0x3d82},
    {0x0ab7ac, 0x8d05, 0x8900}, {0x0ab7ae, 0x6053, 0x68d3}, {0x0ab7b0, 0x6463, 0x60c3},
    {0x0ab7b2, 0x345c, 0x66b3}, {0x0ab7b4, 0x34d8, 0xd31d}, {0x0ab7b6, 0xa001, 0xe501},
    {0x0ab7b8, 0x6143, 0x430b}, {0x0ab7ba, 0x6163, 0x049e}, {0x0ab7bc, 0xd31a, 0x2008},
    {0x0ab7be, 0x430b, 0x8b4f}, {0x0ab7c0, 0x0009, 0x64a3}, {0x0ab7c2, 0x2dd8, 0xd342},
    {0x0ab7c4, 0x8f0c, 0x6043}, {0x0ab7c6, 0x6803, 0x4008}, {0x0ab7c8, 0xd318, 0x4011},
    {0x0ab7ca, 0x60c3, 0x8900}, {0x0ab7cc, 0x66a3, 0xd315}, {0x0ab7ce, 0x6583, 0x65b3},
    {0x0ab7d2, 0x049e, 0x6683}, {0x0ab7d4, 0x2008, 0x3a8c}, {0x0ab7d6, 0x8952, 0x3d88},
    {0x0ab7d8, 0x9422, 0x2dd8}, {0x0ab7da, 0xd515, 0x8be6}, {0x0ab7dc, 0xa042, 0xa04f},
    {0x0ab824, 0x7740, 0x1500}, {0x0ab826, 0x8c0b, 0x8c0c},
};
/* NFL Blitz 2000 (Europe) */
static const struct kui_game_vga_edit kui_memory_fit_nfl_blitz_2000_eu[] = {
    {0x0aa2c0, 0xd320, 0x6d63}, {0x0aa2c2, 0x6163, 0x6853}, {0x0aa2c4, 0x430b, 0x7b1f},
    {0x0aa2c6, 0x6053, 0xe0e0}, {0x0aa2c8, 0x6d03, 0x2b09}, {0x0aa2ca, 0x2dd8, 0x3d82},
    {0x0aa2cc, 0x8d05, 0x8900}, {0x0aa2ce, 0x6053, 0x68d3}, {0x0aa2d0, 0x6463, 0x60c3},
    {0x0aa2d2, 0x345c, 0x66b3}, {0x0aa2d4, 0x34d8, 0xd31d}, {0x0aa2d6, 0xa001, 0xe501},
    {0x0aa2d8, 0x6143, 0x430b}, {0x0aa2da, 0x6163, 0x049e}, {0x0aa2dc, 0xd31a, 0x2008},
    {0x0aa2de, 0x430b, 0x8b4f}, {0x0aa2e0, 0x0009, 0x64a3}, {0x0aa2e2, 0x2dd8, 0xd342},
    {0x0aa2e4, 0x8f0c, 0x6043}, {0x0aa2e6, 0x6803, 0x4008}, {0x0aa2e8, 0xd318, 0x4011},
    {0x0aa2ea, 0x60c3, 0x8900}, {0x0aa2ec, 0x66a3, 0xd315}, {0x0aa2ee, 0x6583, 0x65b3},
    {0x0aa2f2, 0x049e, 0x6683}, {0x0aa2f4, 0x2008, 0x3a8c}, {0x0aa2f6, 0x8952, 0x3d88},
    {0x0aa2f8, 0x9422, 0x2dd8}, {0x0aa2fa, 0xd515, 0x8be6}, {0x0aa2fc, 0xa042, 0xa04f},
    {0x0aa344, 0x6260, 0xf650},
};
/* NFL Blitz 2001 (US) */
static const struct kui_game_vga_edit kui_memory_fit_nfl_blitz_2001_us[] = {
    {0x105afe, 0xd33f, 0x6a63}, {0x105b00, 0x6463, 0x7d1f}, {0x105b02, 0x6583, 0xe0e0},
    {0x105b04, 0x430b, 0x2d09}, {0x105b06, 0x0009, 0xd03e}, {0x105b08, 0x025a, 0x400b},
    {0x105b0a, 0x0287, 0xe401}, {0x105b0c, 0x6a63, 0xd039}, {0x105b0e, 0x011a, 0x4b08},
    {0x105b10, 0x3a18, 0x0bbe}, {0x105b12, 0x2aa8, 0x3a82}, {0x105b14, 0x8905, 0x8900},
    {0x105b16, 0x36a8, 0x68a3}, {0x105b18, 0x6463, 0x64b3}, {0x105b1a, 0x6583, 0x66d3},
    {0x105b1c, 0x348c, 0xd339}, {0x105b1e, 0xa002, 0x430b}, {0x105b20, 0x0009, 0xe501},
    {0x105b22, 0x6463, 0x2008}, {0x105b24, 0x6583, 0x8b3f}, {0x105b26, 0x430b, 0x64c3},
    {0x105b28, 0x0009, 0xd338}, {0x105b2a, 0x095a, 0x6043}, {0x105b2c, 0xd834, 0x4008},
    {0x105b2e, 0xe401, 0x4011}, {0x105b30, 0x480b, 0x8900}, {0x105b32, 0x0009, 0xd332},
    {0x105b34, 0x2aa8, 0x65d3}, {0x105b36, 0x8b13, 0x430b}, {0x105b38, 0xd132, 0x6683},
    {0x105b3a, 0xd02e, 0x3c8c}, {0x105b3c, 0x4b08, 0x3a88}, {0x105b3e, 0x6593, 0x2aa8},
    {0x105b40, 0x66c3, 0x8be7}, {0x105b42, 0x04be, 0xa046}, {0x105b44, 0x410b, 0x0009},
    {0x105bfc, 0x4b38, 0xc0f0}, {0x105bfe, 0x8c12, 0x8c11},
};
/* Arabian Nights (US) */
static const struct kui_game_vga_edit kui_memory_fit_arabian_nights_us[] = {
    {0x059498, 0xb290, 0x9290}, {0x096400, 0xd345, 0x6b63}, {0x096402, 0x430b, 0x7d1f},
    {0x096404, 0x6583, 0xe0e0}, {0x096406, 0x025a, 0x2d09}, {0x096408, 0x0287, 0xd044},
    {0x09640a, 0x6b63, 0x400b}, {0x09640c, 0x011a, 0xe401}, {0x09640e, 0x3b18, 0xd040},
    {0x096410, 0x2bb8, 0x4a08}, {0x096412, 0x8d04, 0x0aae}, {0x096414, 0x6583, 0x3b82},
    {0x096416, 0x36b8, 0x8900}, {0x096418, 0x6463, 0x68b3}, {0x09641a, 0xa001, 0x64a3},
    {0x09641c, 0x348c, 0x66d3}, {0x09641e, 0x6463, 0xd340}, {0x096422, 0x0009, 0xe501},
    {0x096424, 0x095a, 0x2008}, {0x096426, 0xd83d, 0x8b4d}, {0x096428, 0x480b, 0x64c3},
    {0x09642a, 0xe401, 0xd33f}, {0x09642c, 0x2bb8, 0x6043}, {0x09642e, 0x8b17, 0x4008},
    {0x096430, 0x4a08, 0x4011}, {0x096432, 0xd13b, 0x8900}, {0x096434, 0xd036, 0xd338},
    {0x096436, 0x6593, 0x65d3}, {0x096438, 0x66c3, 0x430b}, {0x09643a, 0x410b, 0x6683},
    {0x09643c, 0x04ae, 0x3c8c}, {0x09643e, 0x6103, 0x3b88}, {0x096440, 0x2118, 0x2bb8},
    {0x096442, 0x8955, 0x8be7}, {0x096444, 0x480b, 0xa054}, {0x096446, 0xe400, 0x0009},
    {0x096518, 0x7868, 0xf4f0}, {0x09651a, 0x8c0b, 0x8c0a},
};
/* Record of Lodoss War (Japan) lacks room only, in the same reader. Its main
 * block takes the game's whole pool but for the bytes this word leaves for
 * the drawing lists. 294,912 more are left, so that both fit beside the
 * reader, and the block is that much smaller (of 10,198,880). */
static const struct kui_game_vga_edit kui_memory_fit_lodoss_war_jp[] = {
    {0x00073c, 0x0b84, 0x8b84}, {0x00073e, 0x000e, 0x0012},
};
#endif

#if defined(KUI_NATIVE_NBA_SHOWTIME) && KUI_NATIVE_NBA_SHOWTIME
/* NBA Showtime (US, V1.003, and Europe, V1.001: one program), in reader sm3
 * only: docs/cdda-nba-showtime.md. Its sound routine is the one of the rows
 * above, built without optimisation: every value stands on the stack. Two
 * halfwords lead from its checks to our body in its padding; the last two
 * name the sound library's own writer. The first halfword of the list is the
 * start-up's: it no longer makes the controller library's lock pointer
 * uncached. The library is NFL Blitz 2000's, and the pointer stays as there.
 * Never edited by hand: docs/evidence/cdda-nba-showtime-build/rows.py
 * --rows FILE. */
static const struct kui_game_vga_edit kui_memory_fit_nba_showtime[] = {
    {0x0d0652, 0x2312, 0x0009},
    {0x0e9e80, 0x51f8, 0xa022}, {0x0e9e82, 0x50f6, 0x0009}, {0x0e9ec8, 0x0009, 0xd31e},
    {0x0e9eca, 0x0009, 0x430b}, {0x0e9ecc, 0x0009, 0xe401}, {0x0e9ece, 0x0009, 0x52f8},
    {0x0e9ed0, 0x0009, 0x51f6}, {0x0e9ed2, 0x0009, 0x3212}, {0x0e9ed4, 0x0009, 0x8b00},
    {0x0e9ed6, 0x0009, 0x6213}, {0x0e9ed8, 0x0009, 0x1f27}, {0x0e9eda, 0x0009, 0x56f3},
    {0x0e9edc, 0x0009, 0x761f}, {0x0e9ede, 0x0009, 0xe0e0}, {0x0e9ee0, 0x51f8, 0x2609},
    {0x0e9ee2, 0x50f6, 0x1f63}, {0x0e9ee4, 0xd216, 0x54fa}, {0x0e9ee6, 0x420b, 0x4408},
    {0x0e9ee8, 0x0009, 0xd017}, {0x0e9eea, 0x1f07, 0x044e}, {0x0e9eec, 0xe401, 0xd317},
    {0x0e9eee, 0xd315, 0x430b}, {0x0e9ef0, 0x430b, 0xe501}, {0x0e9ef2, 0x0009, 0x2008},
    {0x0e9ef4, 0x52f4, 0x8b46}, {0x0e9ef6, 0x2228, 0x54f9}, {0x0e9ef8, 0x8b32, 0x6043},
    {0x0e9efa, 0x56f9, 0x4008}, {0x0e9efc, 0x55f7, 0xd353}, {0x0e9efe, 0x54fa, 0x4011},
    {0x0e9f00, 0x4408, 0x8900}, {0x0e9f02, 0xd011, 0xd30f}, {0x0e9f04, 0x044e, 0x55f3},
    {0x0e9f06, 0xd311, 0x430b}, {0x0e9f08, 0x430b, 0x56f7}, {0x0e9f0a, 0x0009, 0x52f7},
    {0x0e9f0c, 0x2008, 0x51f9}, {0x0e9f0e, 0x8908, 0x312c}, {0x0e9f10, 0xe400, 0x1f19},
    {0x0e9f12, 0xd30c, 0x51f8}, {0x0e9f14, 0x430b, 0x3128}, {0x0e9f16, 0x0009, 0x2118},
    {0x0e9f18, 0xe000, 0x8fd9}, {0x0e9f1a, 0x7f2c, 0x1f18}, {0x0e9f1c, 0x4f26, 0xa07d},
    {0x0e9f1e, 0x000b, 0x0009}, {0x0e9f40, 0xb0f0, 0x7a4c}, {0x0e9f42, 0x8c0e, 0x8c0f},
};
#endif

#if defined(KUI_NATIVE_READY_2_RUMBLE) && KUI_NATIVE_READY_2_RUMBLE
/* Ready 2 Rumble Boxing, six discs, in reader r2r only
 * (docs/stragglers-for-3.0-study.md, 2). The start-up makes the controller
 * library's lock pointer uncached; the library is NFL Blitz 2000's, and the
 * pointer stays as there, as in NBA Showtime above. Its one store becomes a
 * NOP. K-UI starts these programs without the 8,224 zero bytes at their end,
 * where the game's pool begins, and the rows below name that shorter
 * program's size and CRC-32. */
static const struct kui_game_vga_edit kui_memory_fit_ready_2_rumble_eu[] = {{0x050984, 0x2422, 0x0009}};
static const struct kui_game_vga_edit kui_memory_fit_ready_2_rumble_early[] = {{0x03bc44, 0x2422, 0x0009}};
static const struct kui_game_vga_edit kui_memory_fit_ready_2_rumble_us[] = {{0x04f0e4, 0x2422, 0x0009}};
static const struct kui_game_vga_edit kui_memory_fit_ready_2_rumble_us2[] = {{0x04f3a4, 0x2422, 0x0009}};
static const struct kui_game_vga_edit kui_memory_fit_ready_2_rumble_jp[] = {{0x052424, 0x2422, 0x0009}};
#endif

#if defined(KUI_NATIVE_PAD_QUEUE) && KUI_NATIVE_PAD_QUEUE
/* Vigilante 8 (Second Battle, Second Offense) and Star Wars Demolition, one
 * engine, in reader v8 only (docs/lag-study-2027-01-02.md). The controller
 * readings go through a queue of eight, written once a refresh and read once
 * a step of the game: a slow picture leaves old readings in it, and the
 * controls then answer late. Both places of the queue, the writer's and the
 * reader's, are kept in range by "and #7,r0"; with "and #0,r0" there is one
 * place, which always holds the newest reading.
 * With KUI_NATIVE_QUICK_STEER the two Vigilante 8 games also turn a player's
 * wheels twice as far in each step: by 32 of 682, not 16, towards where the
 * stick asks or with the direction pad, and by 64, not 32, with the button
 * held that makes them turn faster (five halfwords; the last is the upper
 * half of a float, 32.0 to 64.0). Computer drivers do not come this way. */
static const struct kui_game_vga_edit kui_memory_fit_vigilante_8_second_battle_jp[] = {
    {0x073f80, 0xc907, 0xc900},
    {0x074054, 0xc907, 0xc900},
#if defined(KUI_NATIVE_QUICK_STEER) && KUI_NATIVE_QUICK_STEER
    {0x0c530e, 0x73f0, 0x73e0},
    {0x0c5348, 0x7310, 0x7320},
    {0x0c5394, 0xe710, 0xe720},
    {0x0c5396, 0xe720, 0xe740},
    {0x0c53ca, 0x4200, 0x4280},
#endif
};
static const struct kui_game_vga_edit kui_memory_fit_vigilante_8_second_offense_eu[] = {
    {0x07a060, 0xc907, 0xc900},
    {0x07a134, 0xc907, 0xc900},
#if defined(KUI_NATIVE_QUICK_STEER) && KUI_NATIVE_QUICK_STEER
    {0x0c290e, 0x73f0, 0x73e0},
    {0x0c2948, 0x7310, 0x7320},
    {0x0c2994, 0xe710, 0xe720},
    {0x0c2996, 0xe720, 0xe740},
    {0x0c29ca, 0x4200, 0x4280},
#endif
};
static const struct kui_game_vga_edit kui_memory_fit_star_wars_demolition_eu[] = {
    {0x03d760, 0xc907, 0xc900},
    {0x03d834, 0xc907, 0xc900},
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
#if defined(KUI_NATIVE_PLASMA_E) && KUI_NATIVE_PLASMA_E
    {"T7005D  50", "V1.001", 'E', 9518936u, 0xf28415d1u,
        kui_memory_fit_plasma_pal,
        sizeof(kui_memory_fit_plasma_pal) / sizeof(kui_memory_fit_plasma_pal[0]),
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
#if defined(KUI_NATIVE_SPACE_RACE_US_FIT) && KUI_NATIVE_SPACE_RACE_US_FIT
    {"T15116N", "V1.000", 'U', 2225388u, 0xd530f1a4u,
        kui_memory_fit_space_race_us,
        sizeof(kui_memory_fit_space_race_us) / sizeof(kui_memory_fit_space_race_us[0]),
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
#if defined(KUI_NATIVE_SDO_FIT) && KUI_NATIVE_SDO_FIT
    {"T17713D 50", "V1.003", 'E', 1524332u, 0x50b0defcu,
        kui_memory_fit_speed_devils_online_eu,
        sizeof(kui_memory_fit_speed_devils_online_eu) / sizeof(kui_memory_fit_speed_devils_online_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_SDO_US_FIT) && KUI_NATIVE_SDO_US_FIT
    {"T17718N", "V1.002", 'U', 1523980u, 0x2520a748u,
        kui_memory_fit_speed_devils_online_us,
        sizeof(kui_memory_fit_speed_devils_online_us) / sizeof(kui_memory_fit_speed_devils_online_us[0]),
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
#if defined(KUI_NATIVE_SEVENTH_CROSS_FIT) && KUI_NATIVE_SEVENTH_CROSS_FIT
    {"T41301N", "V1.000", 'U', 1709892u, 0x84379c0cu,
        kui_memory_fit_seventh_cross_us,
        sizeof(kui_memory_fit_seventh_cross_us) / sizeof(kui_memory_fit_seventh_cross_us[0]),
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
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
    {"MK-51061", "V0.800", 'U', 1316164u, 0x21b6b077u,
        kui_memory_fit_quake3_us,
        sizeof(kui_memory_fit_quake3_us) / sizeof(kui_memory_fit_quake3_us[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    {"T-9701N", "V1.006", 'U', 6326337u, 0x8ffa4f89u,
        kui_memory_fit_mortal_kombat_gold_v1006,
        sizeof(kui_memory_fit_mortal_kombat_gold_v1006) / sizeof(kui_memory_fit_mortal_kombat_gold_v1006[0]),
        NULL, 0, NULL, 0},
    {"T-9701N", "V1.001", 'U', 6290273u, 0x556a02efu,
        kui_memory_fit_mortal_kombat_gold_v1001,
        sizeof(kui_memory_fit_mortal_kombat_gold_v1001) / sizeof(kui_memory_fit_mortal_kombat_gold_v1001[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    {"T9701D", "V1.006", 'E', 6327873u, 0x5e5e3c93u,
        kui_memory_fit_mortal_kombat_gold_eu,
        sizeof(kui_memory_fit_mortal_kombat_gold_eu) / sizeof(kui_memory_fit_mortal_kombat_gold_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    {"T9709N", "V2.000", 'U', 11634177u, 0xd2146285u,
        kui_memory_fit_nba_hoopz, 6, NULL, 0, NULL, 0},
    {"T9713D", "V1.000", 'E', 11683073u, 0xcc072ddfu,
        kui_memory_fit_nba_hoopz_eu, 6, NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    {"51031-50", "V1.200", 'E', 1089680u, 0x50c5418bu,
        kui_memory_fit_soccer_2000_v1200, 2, NULL, 0, NULL, 0},
    {"51031-50", "V1.300", 'E', 1089744u, 0x97756a82u,
        kui_memory_fit_soccer_2000_v1300, 2, NULL, 0, NULL, 0},
    {"MK51083 50", "V1.030", 'E', 1386340u, 0xef16c821u,
        kui_memory_fit_soccer_2000_euro, 2, NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_GGX_FIT) && KUI_NATIVE_GGX_FIT
    {"T-2402M", "V2.000", 'J', 1480640u, 0x8e04d305u,
        kui_memory_fit_guilty_gear_x_jp,
        sizeof(kui_memory_fit_guilty_gear_x_jp) / sizeof(kui_memory_fit_guilty_gear_x_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_GGS_FIT) && KUI_NATIVE_GGS_FIT
    {"6107937", "V1.001", 'J', 1419392u, 0x3d6e0e02u,
        kui_memory_fit_guilty_gear_x_sample_jp,
        sizeof(kui_memory_fit_guilty_gear_x_sample_jp) / sizeof(kui_memory_fit_guilty_gear_x_sample_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_SOUND_ROWS2) && KUI_NATIVE_SOUND_ROWS2
    {"T-9703N", "V2.000", 'U', 2510532u, 0x8781a65eu,
        kui_memory_fit_nfl_blitz_2000_v2000,
        sizeof(kui_memory_fit_nfl_blitz_2000_v2000) / sizeof(kui_memory_fit_nfl_blitz_2000_v2000[0]),
        NULL, 0, NULL, 0},
    {"T-9703N", "V1.002", 'U', 2525092u, 0x3209e0dfu,
        kui_memory_fit_nfl_blitz_2000_v1002,
        sizeof(kui_memory_fit_nfl_blitz_2000_v1002) / sizeof(kui_memory_fit_nfl_blitz_2000_v1002[0]),
        NULL, 0, NULL, 0},
    {"T-9703D-50", "V1.006", 'E', 2521060u, 0xf58d2338u,
        kui_memory_fit_nfl_blitz_2000_eu,
        sizeof(kui_memory_fit_nfl_blitz_2000_eu) / sizeof(kui_memory_fit_nfl_blitz_2000_eu[0]),
        NULL, 0, NULL, 0},
    {"T9712N", "V1.001", 'U', 1955320u, 0x247c466eu,
        kui_memory_fit_nfl_blitz_2001_us,
        sizeof(kui_memory_fit_nfl_blitz_2001_us) / sizeof(kui_memory_fit_nfl_blitz_2001_us[0]),
        NULL, 0, NULL, 0},
    {"T41405N", "V1.001", 'U', 759680u, 0x2555b9c2u,
        kui_memory_fit_arabian_nights_us,
        sizeof(kui_memory_fit_arabian_nights_us) / sizeof(kui_memory_fit_arabian_nights_us[0]),
        NULL, 0, NULL, 0},
    {"T27903M", "V1.001", 'J', 3483108u, 0x55d54262u,
        kui_memory_fit_lodoss_war_jp,
        sizeof(kui_memory_fit_lodoss_war_jp) / sizeof(kui_memory_fit_lodoss_war_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_NBA_SHOWTIME) && KUI_NATIVE_NBA_SHOWTIME
    {"T-9706N", "V1.003", 'U', 3175076u, 0x26543994u,
        kui_memory_fit_nba_showtime,
        sizeof(kui_memory_fit_nba_showtime) / sizeof(kui_memory_fit_nba_showtime[0]),
        NULL, 0, NULL, 0},
    {"T-9706D-50", "V1.001", 'E', 3175076u, 0x26543994u,
        kui_memory_fit_nba_showtime,
        sizeof(kui_memory_fit_nba_showtime) / sizeof(kui_memory_fit_nba_showtime[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_READY_2_RUMBLE) && KUI_NATIVE_READY_2_RUMBLE
    {"T9704D  50", "V1.000", 'E', 2052096u, 0xa3b50242u,
        kui_memory_fit_ready_2_rumble_eu, 1, NULL, 0, NULL, 0},
    {"T9704D  05", "V1.000", 'E', 2052000u, 0xcd7200fcu,
        kui_memory_fit_ready_2_rumble_eu, 1, NULL, 0, NULL, 0},
    /* an early disc; its area is JUE */
    {"T9704N", "V1.000", 'U', 1927296u, 0x547e30b1u,
        kui_memory_fit_ready_2_rumble_early, 1, NULL, 0, NULL, 0},
    {"T9704N", "V1.000", 'U', 2042816u, 0x12991c4cu,
        kui_memory_fit_ready_2_rumble_us, 1, NULL, 0, NULL, 0},
    {"T9704N", "V1.000", 'U', 2052640u, 0x1f68ea9bu,
        kui_memory_fit_ready_2_rumble_us2, 1, NULL, 0, NULL, 0},
    {"HDR-0051", "V1.001", 'J', 2075584u, 0x7e4fd1cfu,
        kui_memory_fit_ready_2_rumble_jp, 1, NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_PAD_QUEUE) && KUI_NATIVE_PAD_QUEUE
    {"T36501M", "V1.002", 'J', 3556324u, 0x6f076661u,
        kui_memory_fit_vigilante_8_second_battle_jp,
        sizeof(kui_memory_fit_vigilante_8_second_battle_jp) / sizeof(kui_memory_fit_vigilante_8_second_battle_jp[0]), NULL, 0, NULL, 0},
    {"T13002D", "V1.000", 'E', 3531172u, 0x8b124a00u,
        kui_memory_fit_vigilante_8_second_offense_eu,
        sizeof(kui_memory_fit_vigilante_8_second_offense_eu) / sizeof(kui_memory_fit_vigilante_8_second_offense_eu[0]), NULL, 0, NULL, 0},
    {"T13010D 05", "V1.000", 'E', 3812260u, 0xed2b99edu,
        kui_memory_fit_star_wars_demolition_eu, 2, NULL, 0, NULL, 0},
#endif
};
