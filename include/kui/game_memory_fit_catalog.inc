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
};
