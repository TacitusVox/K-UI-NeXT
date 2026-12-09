/* Freestyle Scooter (PAL): keep the readers' low area. See
 * docs/freestyle-low-keep-spec.md and docs/freestyle-scooter-reboot.md.
 * Offsets are in the executable; halfwords little-endian. No game data is
 * shipped.
 *
 * The TSLib set-up's first step, reached through the "NUCLEAR" record at
 * 8C0DE134, is the routine at 8C0A4760. It calls the game's byte fill
 * 8C0B1994(8C004100, 0, 0x3F00), which clears 8C004100-8C007FFF, where
 * every native reader lives. The call at 8C0A476C (jsr @r1) becomes a nop;
 * its delay slot (mov r15,r14) then runs as an ordinary instruction and the
 * routine returns as before. The game uses that memory for nothing else. */

static const struct kui_game_vga_edit kui_low_keep_freestyle_pal[] = {
    {0x09476c, 0x410b, 0x0009},
};

static const struct kui_game_vga_profile kui_game_low_keep_profiles[] = {
    {"T40214D 50", "V1.000", 'E', 849824u, 0xe3bbd1f1u,
        kui_low_keep_freestyle_pal,
        sizeof(kui_low_keep_freestyle_pal) / sizeof(kui_low_keep_freestyle_pal[0]),
        NULL, 0, NULL, 0},
};
