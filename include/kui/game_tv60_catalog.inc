/* PAL games at 60 Hz on a TV cable. See docs/pal-60hz-tv-catalog.md for
 * each entry's reading of the game's own code. Offsets are in the
 * executable; halfwords little-endian. No game data is shipped. */

/* Giga Wing PAL: start-up gives the game's own 60 Hz mode 0x38 instead of
 * 0x3A (8C02D400 the display start-up's mode, 8C02D402 the current-mode
 * word). The game then skips its 50/60 question and sets its 60 Hz flag. */
static const struct kui_game_vga_edit kui_tv60_giga_wing_pal[] = {
    {0x01d400, 0xe43a, 0xe438},
    {0x01d402, 0xe33a, 0xe338},
};

/* Monaco Grand Prix Online PAL: the forced region letter '2' sets the
 * timing, the display start-up and the intro movie. Each takes the game's
 * own NTSC path: step 0x444 (8C0CED7E), display 0x38 at 60 (8C10CE5A),
 * intro_n.sfv (8C1061E6). Region and language are left as the game sets. */
static const struct kui_game_vga_edit kui_tv60_monaco_online_pal[] = {
    {0x0bed7e, 0x8832, 0x88ff},
    {0x0fce5a, 0x8b51, 0x0009},
    {0x0f61e6, 0x8b02, 0x0009},
};

#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
/* Speed Devils PAL: docs/cdda-speed-devils-music-study.md 5. The game starts
 * in the console's own standard, then its main menu applies its stored 50/60
 * choice, which is 50 until someone changes it (8C07DF7E loads it for the
 * routine at 8C01DD68). The menu now asks for 60 there; the routine then has
 * nothing to change. The options page still works. */
static const struct kui_game_vga_edit kui_tv60_speed_devils_pal[] = {
    {0x06df7e, 0x6430, 0xe401},
};
#endif

#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
/* South Park Rally PAL: docs/cdda-south-park-lock.md. The game asks for the
 * cable and the console's standard once (8C0AEBA0): 1 VGA, 2 an NTSC console
 * on a TV cable, 3 a PAL one. For 2 it shows "cannot play" and stays there.
 * That answer becomes 1: the game goes on at 60 Hz without its 50/60
 * question, as with VGA. The display start-up asks for itself and already
 * takes 60 Hz for an NTSC console (8C0AEA40). */
static const struct kui_game_vga_edit kui_tv60_south_park_rally_pal[] = {
    {0x09ebe0, 0xe002, 0xe001},
};
#endif

#if defined(KUI_NATIVE_ROGUE_SPEAR_TV60) && KUI_NATIVE_ROGUE_SPEAR_TV60
/* Rogue Spear PAL: docs/wince-pal-60hz.md. RELEASE.BIN takes mode 0x72 (PAL,
 * 480 lines, extended) on any TV cable: 8C212380 notes it, 8C2123BE starts the
 * display with it. Both now take 0x30, the same picture in NTSC: 60 Hz, all
 * 480 lines. The game's clock counts milliseconds. Its restart before a
 * mission keeps both (the memory row's list names them). */
static const struct kui_game_vga_edit kui_tv60_rogue_spear_pal[] = {
    {0x202380, 0xe072, 0xe030},
    {0x2023be, 0xe472, 0xe430},
};
#endif

static const struct kui_game_vga_profile kui_game_tv60_profiles[] = {
    {"T7008D  50", "V1.000", 'E', 1551232u, 0xf9217d1du,
        kui_tv60_giga_wing_pal, sizeof(kui_tv60_giga_wing_pal) / sizeof(kui_tv60_giga_wing_pal[0]),
        NULL, 0, NULL, 0},
    {"T-45006D50", "V1.002", 'E', 2092772u, 0x1679bbc1u,
        kui_tv60_monaco_online_pal, sizeof(kui_tv60_monaco_online_pal) / sizeof(kui_tv60_monaco_online_pal[0]),
        NULL, 0, NULL, 0},
#if defined(KUI_NATIVE_SPEED_DEVILS_FIT) && KUI_NATIVE_SPEED_DEVILS_FIT
    {"T17702D 50", "V1.004", 'E', 3565030u, 0x18eb83dau,
        kui_tv60_speed_devils_pal, sizeof(kui_tv60_speed_devils_pal) / sizeof(kui_tv60_speed_devils_pal[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    {"T-8112D-50", "V1.001", 'E', 1184772u, 0x5577bbf5u,
        kui_tv60_south_park_rally_pal, sizeof(kui_tv60_south_park_rally_pal) / sizeof(kui_tv60_south_park_rally_pal[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_ROGUE_SPEAR_TV60) && KUI_NATIVE_ROGUE_SPEAR_TV60
    {"T45002D-05", "V1.001", 'E', 3215524u, 0xcda7d79cu,
        kui_tv60_rogue_spear_pal, sizeof(kui_tv60_rogue_spear_pal) / sizeof(kui_tv60_rogue_spear_pal[0]),
        NULL, 0, NULL, 0},
#endif
};
