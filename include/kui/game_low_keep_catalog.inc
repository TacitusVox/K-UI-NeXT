/* Freestyle Scooter (PAL): keep the readers' low area. See
 * docs/freestyle-low-keep-spec.md, docs/freestyle-scooter-reboot.md and
 * docs/cdda-freestyle-study.md.
 * Offsets are in the executable; halfwords little-endian. No game data is
 * shipped.
 *
 * The TSLib set-up's first step, reached through the "NUCLEAR" record at
 * 8C0DE134, is the routine at 8C0A4760. It calls the game's byte fill
 * 8C0B1994(8C004100, 0, 0x3F00), which clears 8C004100-8C007FFF, where
 * every native reader lives. The call at 8C0A476C (jsr @r1) becomes a nop;
 * its delay slot (mov r15,r14) then runs as an ordinary instruction and the
 * routine returns as before.
 *
 * With KUI_LOW_KEEP_VBLANK the list has a second edit. The library's V-blank
 * callback 8C0AA320 (TSVsync.c) writes one zero byte at 8C004000 + (a timer's
 * count & 0x3FFF) at every V-blank, for as long as the word at 8C0DEE9C is 1
 * (it is 1 in the file, and the program never clears it). The store at
 * 8C0AA350 (mov.b r9,@(r0,r1)) becomes a nop. The program writes nowhere
 * else in that memory.
 *
 * With KUI_LOW_KEEP_RAZOR_US a second entry: Razor Freestyle Scooter (US),
 * whose 1ST_READ.BIN is the European disc's byte for byte. */

static const struct kui_game_vga_edit kui_low_keep_freestyle_pal[] = {
    {0x09476c, 0x410b, 0x0009},
#if KUI_LOW_KEEP_VBLANK
    {0x09a350, 0x0194, 0x0009},
#endif
};

static const struct kui_game_vga_profile kui_game_low_keep_profiles[] = {
    {"T40214D 50", "V1.000", 'E', 849824u, 0xe3bbd1f1u,
        kui_low_keep_freestyle_pal,
        sizeof(kui_low_keep_freestyle_pal) / sizeof(kui_low_keep_freestyle_pal[0]),
        NULL, 0, NULL, 0},
#if KUI_LOW_KEEP_RAZOR_US
    {"T40219N", "V1.000", 'U', 849824u, 0xe3bbd1f1u,
        kui_low_keep_freestyle_pal,
        sizeof(kui_low_keep_freestyle_pal) / sizeof(kui_low_keep_freestyle_pal[0]),
        NULL, 0, NULL, 0},
#endif
};
