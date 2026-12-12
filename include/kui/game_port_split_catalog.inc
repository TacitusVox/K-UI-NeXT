/* CD music beside games that ask their sound driver for 64 one-shot ports
 * and no stream port. See docs/cdda-stream-ports-spec.md and
 * docs/cdda-stream-ports-study.md for each entry's reading of the game's
 * own code. Offsets are in the executable; halfwords little-endian. No
 * game data is shipped.
 *
 * Each program sets the split once, in its sound initializer:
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
};
