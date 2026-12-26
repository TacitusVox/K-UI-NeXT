/* CD music beside games that ask their sound driver for no stream ports.
 * The first seven entries are documented in docs/cdda-stream-ports-spec.md
 * and docs/cdda-stream-ports-study.md. Offsets are in the executable.
 * All halfwords are little-endian. No game data is shipped.
 *
 * Each of the first seven programs sets the split in its sound initializer.
 *     mov.l split,r2 ; mov #64,r5 ; mov #0,r6 ; jsr @r2 ; mov r6,r4
 * (MIDI voices 0, one-shot ports 64, stream ports 0). The entry writes
 * mov #62,r5, mov #2,r6 and, in the delay slot, mov #0,r4. The game then
 * opens 64 one-shot ports and does not read the answers; the library
 * refuses the last two and their handles stay 0. These four games ask
 * for ports 0..14, 0..7, 0..7 and 0..55. */

static const struct kui_game_vga_edit kui_port_split_boku_no_tennis_jp[] = {
    {0x003ea2, 0xe540, 0xe53e},
    {0x003ea4, 0xe600, 0xe602},
    {0x003ea8, 0x6463, 0xe400},
};

static const struct kui_game_vga_edit kui_port_split_coaster_works_pal[] = {
    {0x010bc6, 0xe540, 0xe53e},
    {0x010bc8, 0xe600, 0xe602},
    {0x010bcc, 0x6463, 0xe400},
};

static const struct kui_game_vga_edit kui_port_split_coaster_works_us[] = {
    {0x01066a, 0xe540, 0xe53e},
    {0x01066c, 0xe600, 0xe602},
    {0x010670, 0x6463, 0xe400},
};

static const struct kui_game_vga_edit kui_port_split_jet_coaster_dream_2_jp[] = {
    {0x016862, 0xe540, 0xe53e},
    {0x016864, 0xe600, 0xe602},
    {0x016868, 0x6463, 0xe400},
};

/* Bangai-O uses all 64 ports: 29 pairs in rotation (ports 0..57) and
 * three direct pairs (58..63). The entry also ends the rotation one pair
 * earlier: 28 new sounds a frame, direct pairs from pair 28, rotation
 * length 28. The game then uses ports 0..61. */

static const struct kui_game_vga_edit kui_port_split_bangaioh_jp[] = {
    {0x04055c, 0xe540, 0xe53e},
    {0x04055e, 0xe600, 0xe602},
    {0x040562, 0x6463, 0xe400},
    {0x040652, 0xe31d, 0xe31c},
    {0x0406d4, 0x721d, 0x721c},
    {0x04081c, 0xe01d, 0xe01c},
};

static const struct kui_game_vga_edit kui_port_split_bangai_o_pal[] = {
    {0x0415f0, 0xe540, 0xe53e},
    {0x0415f2, 0xe600, 0xe602},
    {0x0415f6, 0x6463, 0xe400},
    {0x0416e6, 0xe31d, 0xe31c},
    {0x041768, 0x721d, 0x721c},
    {0x0418b0, 0xe01d, 0xe01c},
};

static const struct kui_game_vga_edit kui_port_split_bangai_o_us[] = {
    {0x041430, 0xe540, 0xe53e},
    {0x041432, 0xe600, 0xe602},
    {0x041436, 0x6463, 0xe400},
    {0x041526, 0xe31d, 0xe31c},
    {0x0415a8, 0x721d, 0x721c},
    {0x0416f0, 0xe01d, 0xe01c},
};

/* A+B R3: the Expendable reader (direct tail) and the merged standard
 * reader (docs/cdda-r3-merge-spec.md, KUI_NATIVE_R3_ROWS) carry this row;
 * the Group E1b recipe has neither, so it rebuilds to its delivered bytes. */
#if (defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL) || \
    (defined(KUI_NATIVE_R3_ROWS) && KUI_NATIVE_R3_ROWS)
/* Marionette Handler 2 J requests 8 MIDI voices, 32 one-shot ports and
 * no streams. Keep the first two arguments. Its library accepts two
 * streams and still opens all 32 one-shot handles. MANATEE 2.02.07
 * assigns unused voices to MIDI, giving 30/32/2 and channels 62, 63. */
static const struct kui_game_vga_edit kui_port_split_marionette_handler_2_jp[] = {
    {0x038684, 0xe600, 0xe602},
};
#endif

#if defined(KUI_NATIVE_R3_ROWS) && KUI_NATIVE_R3_ROWS
/* Reader A of A+B R3 (cdda-r3/A-reader 88627460, 15237350), only in the
 * merged standard reader, so that the Expendable reader keeps its bytes.
 * MagForce Racing US builds a stereo pair from slots n and n+32.
 * Delay using 30 and 31, whose upper channels carry CD audio. The first
 * scan takes unused slots 12..29. The second retains 12..31, checks the
 * position of each unused or one-shot slot, and still skips loops.
 * tst #0xfe,r0 after extu.b accepts exactly flags 0 and 1. This does not
 * depend on a controller sample between initialization and the first
 * effect. The same rule applies after a sound reset or scene change. */
static const struct kui_game_vga_edit kui_port_split_magforce_us[] = {
    {0x03875e, 0xe320, 0xe31e},
    {0x038792, 0x8801, 0xc8fe},
};
#endif

#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
/* Stunt GP (Europe), AUDIO64: docs/cdda-stunt-gp-study.md. The game's own
 * picker (8C060518) goes round all 64 entries of its port table and never
 * reads the driver's playing bytes, so it takes ports 62 and 63 in turn.
 * One halfword, its count, 64 to 62: it then uses ports 0..61. */
static const struct kui_game_vga_edit kui_port_split_stunt_gp_eu[] = {
    {0x050538, 0xe540, 0xe53e},
};
#endif

#if defined(KUI_NATIVE_FIRE_PRO) && KUI_NATIVE_FIRE_PRO
/* Fire Pro Wrestling D (Japan): docs/cdda-fire-pro-wrestling-d.md. Its one
 * call (8C041BC0) asks for 40 MIDI voices, 24 one-shot ports, no streams.
 * The one-shot ports are all opened and used, so the two stream ports come
 * from the music voices: 38/24/2. mov #0,r6 and, in the delay slot,
 * mov #40,r4. */
static const struct kui_game_vga_edit kui_port_split_fire_pro_d_jp[] = {
    {0x031bbc, 0xe600, 0xe602},
    {0x031bc2, 0xe428, 0xe426},
};
#endif

static const struct kui_game_vga_profile kui_game_port_split_profiles[] = {
    {"T41202M", "V1.005", 'J', 1492928u, 0x95b30df7u,
        kui_port_split_boku_no_tennis_jp,
        sizeof(kui_port_split_boku_no_tennis_jp) / sizeof(kui_port_split_boku_no_tennis_jp[0]),
        NULL, 0, NULL, 0},
    {"T44903D 50", "V1.002", 'E', 1135424u, 0x08724eb5u,
        kui_port_split_coaster_works_pal,
        sizeof(kui_port_split_coaster_works_pal) / sizeof(kui_port_split_coaster_works_pal[0]),
        NULL, 0, NULL, 0},
    {"T15128N", "V1.002", 'U', 1028672u, 0xdd2a8b75u,
        kui_port_split_coaster_works_us,
        sizeof(kui_port_split_coaster_works_us) / sizeof(kui_port_split_coaster_works_us[0]),
        NULL, 0, NULL, 0},
    {"T41201M", "V1.003", 'J', 2162400u, 0x9cae595au,
        kui_port_split_jet_coaster_dream_2_jp,
        sizeof(kui_port_split_jet_coaster_dream_2_jp) / sizeof(kui_port_split_jet_coaster_dream_2_jp[0]),
        NULL, 0, NULL, 0},
    {"T38702M", "V1.003", 'J', 559616u, 0x971d106cu,
        kui_port_split_bangaioh_jp,
        sizeof(kui_port_split_bangaioh_jp) / sizeof(kui_port_split_bangaioh_jp[0]),
        NULL, 0, NULL, 0},
    {"T7011D  50", "V1.001", 'E', 564160u, 0xc987ea8cu,
        kui_port_split_bangai_o_pal,
        sizeof(kui_port_split_bangai_o_pal) / sizeof(kui_port_split_bangai_o_pal[0]),
        NULL, 0, NULL, 0},
    {"T40217N", "V1.001", 'U', 564160u, 0x9afc1e31u,
        kui_port_split_bangai_o_us,
        sizeof(kui_port_split_bangai_o_us) / sizeof(kui_port_split_bangai_o_us[0]),
        NULL, 0, NULL, 0},
#if (defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL) || \
    (defined(KUI_NATIVE_R3_ROWS) && KUI_NATIVE_R3_ROWS)
    {"T2204M", "V1.004", 'J', 1650382u, 0x0c19faeau,
        kui_port_split_marionette_handler_2_jp,
        sizeof(kui_port_split_marionette_handler_2_jp) / sizeof(kui_port_split_marionette_handler_2_jp[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_R3_ROWS) && KUI_NATIVE_R3_ROWS
    {"T40208N", "V1.001", 'U', 535880u, 0xff1143d5u,
        kui_port_split_magforce_us,
        sizeof(kui_port_split_magforce_us) / sizeof(kui_port_split_magforce_us[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP
    {"T22904D 50", "V1.001", 'E', 2290668u, 0x350c57b6u,
        kui_port_split_stunt_gp_eu,
        sizeof(kui_port_split_stunt_gp_eu) / sizeof(kui_port_split_stunt_gp_eu[0]),
        NULL, 0, NULL, 0},
#endif
#if defined(KUI_NATIVE_FIRE_PRO) && KUI_NATIVE_FIRE_PRO
    {"T18805M", "V1.002", 'J', 1653248u, 0xba71a856u,
        kui_port_split_fire_pro_d_jp,
        sizeof(kui_port_split_fire_pro_d_jp) / sizeof(kui_port_split_fire_pro_d_jp[0]),
        NULL, 0, NULL, 0},
#endif
};
