#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Test 91's CD music reader: CD music On with Background loading New (X).

The actual Games launcher (src/apps/games_retail.c, built with its
virtual-card code and launch timing) prepares launches on FAT32 and exFAT
card images (tests/test_games_native_cdda_route.c). The Games options send
KUI_RETAIL_READER_ASYNC|KUI_GAMES_RETAIL_CDDA (0x801). An executable that
binds Toy Commander's or MDK2's adapter keeps it, exactly as 0x800 does,
but for the US Toy Commander with Virtual VMU Off (B2 round 1); it and
every other one take the CD music reader at retail-native-cdda.kui, or are
refused with the setting that starts the game. A refusal leaves the card byte
for byte as it was and writes nothing.

Every executable here is synthetic, so the real SDK check refuses it; its
answer is authored, as in test_games_native_route.py. Toy Commander's and
MDK2's are forged to their exact sizes and CRC32s; no other byte is theirs.
The adapters are the installed files of resources/distribution/apps/games.
Without --module the CD music reader is a synthetic module with every record
K-UI's admission reads; --module names the actual packaged module instead.
Host decisions only: no console, game or music claim.
"""
import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
sys.path.insert(0, str(ROOT / "tools"))

ENV = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0", "UBSAN_OPTIONS": "halt_on_error=1"}
GAMES = "0:/KUI/apps/games/"
CDDA_PATH = GAMES + "retail-native-cdda.kui"
CART_PATH = GAMES + "retail-native-cdda-cart.kui"
DUAL_PATH = GAMES + "retail-native-dual.kui"
STANDALONE_PATH = GAMES + "retail-native-standalone.kui"
INSTALLED = ROOT / "resources/distribution/apps/games"
# Exact adapters and the checked compatibility adapters they fall back to.
EXACT = ("cdda-toy-raw.kui", "cdda-toy-cooked.kui", "retail-cdda-mdk2.kui")
COMPAT = ("cdda-native-toy-raw.kui", "cdda-native-toy-cooked.kui", "cdda-native-mdk2.kui")
NEW_X, LEGACY_Y, CDDA = 0x1, 0x2, 0x800
SYNTHETIC_BUILD = "c0dda0091000"
TOY = ("Toy Commander", 748444, 0xCDC493B3, "cdda-native-toy-raw.kui")
MDK2 = ("MDK2", 750804, 0x682D90E3, "cdda-native-mdk2.kui")

TAKES = "CD music: New (X) with Virtual VMU Off takes the CD music reader"
US_TOY = "CD music: the US Toy Commander takes the CD music reader"
DRIVERS = "CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only"
READER = "Retail boot reader: CD music reader, New (X), physical VMUs"
BOTH = " Set CD music Off and Background loading Off"
MUSIC = " Set CD music Off"
R1 = ("This CD music reader has no virtual VMU, and Virtual VMU is On."
      " Set CD music Off, or Virtual VMU Off; saves then need a real VMU")
R2 = ("The CD music reader file is missing or unreadable on this card."
      " Copy KUI/apps/games/retail-native-cdda.kui, or set CD music Off")
R3 = ("The file at the CD music reader's path is not one K-UI can use."
      " Recopy KUI/apps/games/retail-native-cdda.kui, or set CD music Off")
R4 = "This CD music reader's map cannot hold this game's audio files. Set CD music Off and Background loading Off"
R5 = re.compile(r"CD music reader map exceeds 160 slots: 99 tracks \+ (\d+) pieces need (\d+)\."
                r" Copy the game again, then delete the old copy\. Set CD music Off and Background loading Off")
# The data files fit and the audio files do not, but would in one piece each: the file to copy again.
R12 = re.compile(r"CD music reader map exceeds 160 slots: 60 tracks \+ (\d+) pieces need (\d+)\."
                 r" Track 3 is in (\d+) pieces: copy its file again, then delete the old one\.")
R6 = "This game's pool is too small for the CD music reader's worker." + BOTH
R7 = "The CD music reader can't recognize this game's system library." + BOTH
R8 = "This game's program is still too large for the CD music reader." + BOTH
R9 = "This CD music reader is too old for this game's system library." + BOTH
R10 = "This game's SDK pool covers its program; no lease for CD music." + BOTH
R11 = "Only standalone New can take this game, but it has no CD music."
# The title route (docs/cdda-early-sdk-cart-lease-delivery.md): CART Flag to Flag (U) and Super Speed
# Racing, by size and CRC32 (include/kui/native_cart_lease.h), take the CART lease reader.
CART = ("CART Flag to Flag (U)", 1219876, 0xFAB286DD)
SSR = ("Super Speed Racing", 1219236, 0x0F4FD98F)
CART_TAKES = "CD music: this program takes the CART lease reader"
CART_R2 = ("The CART lease reader file is missing or unreadable on this card."
           " Copy KUI/apps/games/retail-native-cdda-cart.kui, or set CD music Off")
CART_R3 = ("The file at the CART lease reader's path is not one K-UI can use."
           " Recopy KUI/apps/games/retail-native-cdda-cart.kui, or set CD music Off")
EARLY_802 = "CDDA launch: unsupported profile; use native GDI, standard reader and original boot encoding"
NO_BINDING_800 = "Experimental CD music: unrecognized native runtime; turn CD music Off to launch"
UNSUPPORTED_CDDA = "unsupported CDDA profile; supported SCI/native GDI required"
ADAPTER_ABSENT = "runtime file I/O failed or file missing"
# CD music Off, New (X), Virtual VMU Off, as today (native_cache_refusal).
OFF_POOL_INSTALL = ("This game's memory pool is too small for the Background worker."
                    " Install the standalone New reader, or set Background loading Off")
OFF_SDK_INSTALL = ("Background loading cannot recognize this game's system library."
                   " Install the standalone New reader, or set Background loading Off")
STANDALONE_USED = "New reader: virtual-A2 module cannot admit this executable; using standalone New without virtual VMU"
# A game with a reader file of its own (src/apps/games_cdda_trials.inc), by product, version, region and size:
# Freestyle Scooter (Europe). tests/test_games_cdda_trial_text.py holds every reader's two texts.
OWN = ("T40214D 50", "V1.000", "E", 849824, "0:/KUI/apps/games/retail-native-cdda-rows.kui")
OWN_MISSING = ("This game's own CD music reader file is missing or unreadable."
               " Copy KUI/apps/games/retail-native-cdda-rows.kui, or set CD music Off")
OWN_WRONG = ("This game's own CD music reader file does not match this K-UI."
             " Recopy KUI/apps/games/retail-native-cdda-rows.kui, or set CD music Off")
# Direct start (docs/cdda-f2-handover-spec.md, 5.3 and 5.6 check 2).
DIRECT_TARGET = "GAME.BIN"
DIRECT_LINE = "CD music: this disc's launcher is skipped; starting " + DIRECT_TARGET
DIRECT_NOT_REVIEWED = "CD music: this launcher is not the reviewed one; it starts as it is"
DIRECT_A = ("CD music starts this disc's game program in place of its launcher; RAM patches cannot follow."
            " Turn the RAM patches off, or set CD music Off")
DIRECT_B = "This disc's game program is not the reviewed one, so CD music cannot start it. Set CD music Off"
RAM_PATCHES_CDDA = "RAM patches require a native game with CD music Off"
HARNESS = ("CDDA-READER-OPEN ", "ROUTE ", "TRACK03-READS", "STAGED ", "MAP ", "REFUSAL ", "TIMING ", "SEEDED")
FIRST_LINE = 76 - len("Retail boot: ")
# The virtual-card code needs these beyond build/games-retail's sources;
# launch timing needs the last four.
EXTRA_SOURCES = (
    "src/core/vmu_game_card.c", "src/core/vmu_persist_profile.c", "src/core/vmu_game_card_service.c",
    "src/core/vmu_game_candidates.c", "src/core/vmu_game_assign.c", "src/core/vmu_image.c",
    "src/core/vmu_library.c", "src/core/vmu_fs_admission.c", "src/core/vmu_collection.c",
    "src/core/vmu_description.c", "src/core/game_cover.c", "src/core/native_vmu_standard.c",
    "src/core/native_source_owner.c", "src/core/smash_menu_return.c", "src/core/smash_native_menu.c",
    "src/core/smash_menu_capsule.c", "src/core/smash_genesis_save_header.c", "src/core/smash_card_session.c",
    "src/loader/smash_fat_read_cache.c", "src/core/pack_hook.c", "src/core/pack_route.c",
    "src/apps/smash_launch_timing.c", "src/core/smash_phase_clock.c", "src/core/smash_phase_video.c",
    "src/core/smash_phase_trace.c")


def run(command, env=None):
    result = subprocess.run([str(part) for part in command], cwd=ROOT, env=env or ENV, capture_output=True, text=True)
    if result.returncode:
        raise AssertionError(f"{shlex.join(map(str, command))}\n{result.stdout[-6000:]}{result.stderr[-6000:]}")
    return result


def build(work, direct=False, pack=False, route=False, own=False):
    """build/games-retail's own recipe, with the virtual-card code and launch timing; direct: with
    K-UI's direct start and short start switches (Makefile.dc) and the test's own rows (direct.row,
    short.row) for authored discs; pack: with the test's own pack disc row (pack.row) for one;
    route: with K-UI's own choice for pack discs (GUI_PACK_ROUTE=1, Makefile.dc); own: with the
    test's own hash (own.row) for an authored program that stands for a listed one."""
    plan = run(["make", "-n", "-B", "build/games-retail"]).stdout
    commands = [shlex.split(line) for line in plan.splitlines() if "tests/games_retail.c" in line and " -o " in line]
    assert len(commands) == 1
    command = commands[0]
    command[command.index("tests/games_retail.c")] = "tests/test_games_native_cdda_route.c"
    binary = work / ("cdda-route-direct" if direct else ("pack-auto" if route else "pack-route") if pack else
                     f"own-route-{int(route)}" if own else "cdda-route")
    command[command.index("-o") + 1] = str(binary)
    manifest = ROOT / "resources/updater-bindings/native-cdda-manifest.h"
    command += ["-Itests", "-Isrc/apps", "-fno-pie", "-no-pie", "-fno-sanitize-recover=all",
                "-DKUI_VMU_GAME_CARDS=1", "-DKUI_SMASH_LAUNCH_TIMING=1", "-DKUI_SMASH_PHASE_CLOCK_HOST_TEST=1",
                # The GUI's own adapter cohort (Makefile.dc).
                f'-DKUI_NATIVE_CDDA_MANIFEST="{manifest}"',
                "-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc",
                "-Wl,--wrap=kui_vmu_native_resolution_cache_build_prefixed"]
    command += [source for source in EXTRA_SOURCES if source not in command]
    if direct:
        command += ["-DKUI_NATIVE_DIRECT_START=1", "-Wl,--wrap=kui_native_direct_start_candidate",
                    "-DKUI_NATIVE_SHORT_START=1", "-Wl,--wrap=kui_native_short_start_candidate"]
    if route:
        command += ["-DKUI_PACK_ROUTE=1"]
    if pack:
        command += ["-DROUTE_PACK_DISC=1", "-Wl,--wrap=kui_pack_disc_candidate"]
    if own:
        command += ["-DROUTE_OWN_PROGRAM=1", "-Wl,--wrap=kui_sha256_digest"]
    run(command)
    return binary


def identity(data):
    """A runtime envelope's build, payload CRC32 and payload size, checked."""
    assert data[:8] == b"KUIRUN1\0" and zlib.crc32(data[:60]) == struct.unpack_from("<I", data, 60)[0]
    size, = struct.unpack_from("<I", data, 16)
    crc, = struct.unpack_from("<I", data, 32)
    assert size == len(data) - 64 and crc == zlib.crc32(data[64:])
    return data[40:52].decode("ascii"), crc, size


def rewrap(module, build_id):
    from runtime_package import envelope
    return envelope(module[64:], len(module) - 64, build_id)


def synthetic_cdda_module():
    """Every record K-UI's admission reads, and nothing it would refuse."""
    from test_games_retail import synthetic_package
    from vmu_native_cache_seed import template_seed
    records = (struct.pack("<8I", 0x3152444B, 0x4C415544, 1, 32, 1, 2, 0x47000, 0) +      # KDR1DUAL, compact lease
               struct.pack("<8I", 0x5649554B, 0x3130544D, 1, 32, 7, 0x47000, 0x30000, 1) +  # KUIVMT01 toggle
               b"KUINVM01" + struct.pack("<II", 1, 32) + bytes(16) +                         # v1 mode slot: normal
               template_seed())                                                             # KUINVS01, empty
    return rewrap(synthetic_package(dual=records, native_wide=True), SYNTHETIC_BUILD)       # KUINMP01, 160 slots


def synthetic_cart_module():
    """synthetic_cdda_module with the CART lease reader's two records: the descriptor's 0x37000 lease and
    its title flag, and the toggle record's 0x37000 lease."""
    general = synthetic_cdda_module()
    module = bytearray(general[64:])
    dual = module.find(struct.pack("<8I", 0x3152444B, 0x4C415544, 1, 32, 1, 2, 0x47000, 0))
    toggle = module.find(struct.pack("<8I", 0x5649554B, 0x3130544D, 1, 32, 7, 0x47000, 0x30000, 1))
    assert dual >= 0 and toggle >= 0
    struct.pack_into("<II", module, dual + 24, 0x37000, 1)
    struct.pack_into("<I", module, toggle + 20, 0x37000)
    return rewrap(general[:64] + bytes(module), SYNTHETIC_BUILD)


def session_cdda_module():
    """A session-control build of the combined module with the VMU toggle and the mode slot:
    only its session descriptor (KUISES01, the 0x51000 lease) keeps it from the CD music
    reader's path, which prepares no in-game session."""
    from test_games_retail import synthetic_package
    from vmu_native_cache_seed import template_seed
    descriptor = bytearray(18432)
    descriptor[:8] = b"KUISES01"
    struct.pack_into("<II", descriptor, 8, 1, len(descriptor))
    records = (struct.pack("<8I", 0x3152444B, 0x4C415544, 1, 32, 1, 2, 0x51000, 0) +      # KDR1DUAL, general lease
               struct.pack("<8I", 0x5649554B, 0x3130544D, 1, 32, 7, 0x47000, 0x30000, 1) +  # KUIVMT01 toggle
               b"KUINVM01" + struct.pack("<II", 1, 32) + bytes(16) +                         # v1 mode slot
               template_seed() + bytes(descriptor))
    return rewrap(synthetic_package(dual=records, native_wide=True), SYNTHETIC_BUILD)


def refused_modules(module):
    """Files at the CD music reader's path that K-UI must not use (R2, R3)."""
    from test_games_retail import synthetic_package, dual_package
    corrupt = bytearray(module)
    corrupt[-1] ^= 1
    plain_dual = dual_package("cdda-warning")                          # CD music Off's module before the toggle
    general = synthetic_cdda_module()                                   # the 0x51000 lease without session controls
    payload = bytearray(general[64:])
    lease = payload.find(struct.pack("<II", 0x3152444B, 0x4C415544)) + 24
    struct.pack_into("<I", payload, lease, 0x51000)
    malformed_map = bytearray(synthetic_cdda_module()[64:])
    malformed_map[0x160 + 12] = 100                                    # KUINMP01 naming 100 slots
    return {"R2 corrupt": (bytes(corrupt), R2),
            "R3 Standard package": (synthetic_package(), R3),
            "R3 session-control dual package": (dual_package("native-dual-session-report", 0x51000, session=True), R3),
            "R3 session-control dual package with the VMU toggle": (session_cdda_module(), R3),
            "R3 dual package without the VMU toggle": (plain_dual, R3),
            "R3 general lease without session controls": (rewrap(general[:64] + bytes(payload), SYNTHETIC_BUILD), R3),
            "R3 malformed map capability": (rewrap(general[:64] + bytes(malformed_map), SYNTHETIC_BUILD), R3)}


def crc_tail(body, crc):
    """Four bytes that make body + them hash to crc (CRC-32, run backwards)."""
    table = []
    for n in range(256):
        value = n
        for _ in range(8):
            value = (value >> 1) ^ 0xEDB88320 if value & 1 else value >> 1
        table.append(value)
    inverse = {entry >> 24: n for n, entry in enumerate(table)}
    register = crc ^ 0xFFFFFFFF
    for _ in range(4):
        index = inverse[register >> 24]
        register = ((register ^ table[index]) << 8 & 0xFFFFFFFF) | index
    tail = (register ^ zlib.crc32(body) ^ 0xFFFFFFFF).to_bytes(4, "little")
    assert zlib.crc32(body + tail) == crc
    return tail


def forged_executable(size, crc, salt):
    """size bytes whose CRC32 is crc: a pattern, then four forged bytes."""
    body = bytes((n * 167 + (n >> 11) * 13 + salt) & 255 for n in range(size - 4))
    data = body + crc_tail(body, crc)
    assert len(data) == size and zlib.crc32(data) == crc
    return data


def exact_layouts():
    """The owner's two disc layouts, as src/core/games_cdda_profile.h admits them."""
    source = (ROOT / "src/core/games_cdda_profile.h").read_text()
    toy = source[source.index("kui_games_cdda_toy_profile("):source.index("kui_games_cdda_mdk2_identity(")]
    mdk2 = source[source.index("kui_games_cdda_mdk2_identity("):source.index("kui_games_cdda_profile(")]

    def words(text, name, count):
        found = [int(value.strip().rstrip("u")) for value in
                 re.search(name + r"\[" + str(count) + r"\]=\{(.*?)\};", text, re.S).group(1).split(",")]
        assert len(found) == count
        return tuple(found)

    def number(text, pattern):
        return int(re.search(pattern, text).group(1), 0)

    return {"Toy Commander": dict(starts=words(toy, "starts", 15), ends=words(toy, "ends", 15), data=(0, 2, 14),
                                  boot_lba=number(toy, r"m->boot_lba!=(\d+)u"),
                                  ip_crc=number(toy, r"m->ip_crc32!=UINT32_C\((0x[0-9a-f]+)\)"),
                                  gdi_crc=number(toy, r"!cooked && m->gdi_crc32!=UINT32_C\((0x[0-9a-f]+)\)"),
                                  exact="cdda-toy-raw.kui", known="known-disc Toy Commander raw GDI"),
            "MDK2": dict(starts=words(mdk2, "starts", 31), ends=words(mdk2, "ends", 31), data=(0, 2, 30),
                         boot_lba=number(mdk2, r"m->boot_lba==(\d+)u"),
                         ip_crc=number(mdk2, r"m->ip_crc32==UINT32_C\((0x[0-9a-f]+)\)"),
                         gdi_crc=number(mdk2, r"m->gdi_crc32==UINT32_C\((0x[0-9a-f]+)\)"),
                         exact="retail-cdda-mdk2.kui", known="known-disc MDK2 raw GDI")}


def forged_gdi(rows, crc):
    """A GDI for rows whose CRC32 is crc. Its parser takes a space or a tab
    between fields alike: the choice at each separator forges the CRC."""
    text, separators = bytearray(f"{len(rows)}\n".encode()), []
    for row in rows:
        for index, field in enumerate(row):
            if index:
                separators.append(len(text))
                text += b" "
            text += str(field).encode("ascii")
        text += b"\n"
    base = zlib.crc32(text)
    basis = {}                                  # pivot bit -> (difference, separators chosen)
    for index, at in enumerate(separators):
        text[at] ^= 0x29                        # " " -> "\t"
        vector, chosen = zlib.crc32(text) ^ base, 1 << index
        text[at] ^= 0x29
        for bit in reversed(range(32)):
            if vector >> bit & 1:
                if bit not in basis:
                    basis[bit] = (vector, chosen)
                    break
                vector, chosen = vector ^ basis[bit][0], chosen ^ basis[bit][1]
    goal, chosen = crc ^ base, 0
    for bit in reversed(range(32)):
        if goal >> bit & 1:
            goal, chosen = goal ^ basis[bit][0], chosen ^ basis[bit][1]
    for index, at in enumerate(separators):
        if chosen >> index & 1:
            text[at] = 0x09
    assert zlib.crc32(text) == crc
    return bytes(text)


def make_exact_disc(folder, layout, executable):
    """The owner's layout as sparse track files: the fixture's IP (its CRC32
    forged to the owner's), volume descriptor and root directory at 45000,
    the forged executable at the owner's LBA in the last data track, and a
    GDI whose CRC32 is the owner's. No other sector holds data."""
    from test_games_retail import make_retail_fixture
    from games_fixture import dual32, raw_sector, RAW, DATA, SESSION
    make_retail_fixture(folder, "cdda-warning", 0x47000)        # its packages; its disc is replaced
    source = (folder / "track03.bin").read_bytes()
    for name in ("track01.bin", "music track02.raw", "track03.bin", "music track04.raw", "disc.gdi"):
        (folder / name).unlink()
    head = [bytearray(source[at + 16:at + 16 + DATA]) for at in range(0, 21 * RAW, RAW)]
    dual32(head[20], 68 + 2, layout["boot_lba"])                # 1ST_READ.BIN's extent and size
    dual32(head[20], 68 + 10, len(executable))
    dual32(head[16], 80, layout["ends"][-1])                    # the volume's size
    ip = b"".join(head[:16])
    head[15][-4:] = crc_tail(ip[:-4], layout["ip_crc"])
    assert zlib.crc32(b"".join(head[:16])) == layout["ip_crc"]
    rows, names, boot = [], [], None
    for index, (start, end) in enumerate(zip(layout["starts"], layout["ends"])):
        data = index in layout["data"]
        name = f"track{index + 1:02d}.{'bin' if data else 'raw'}"
        holds = start <= layout["boot_lba"] < end
        with (folder / name).open("wb") as out:
            out.truncate((end - start) * RAW)
            if start == SESSION:
                for n, sector in enumerate(head):
                    out.seek(n * RAW)
                    out.write(raw_sector(SESSION + n, bytes(sector)))
            if holds:
                boot = (name, layout["boot_lba"] - start)
                for at in range(0, len(executable), DATA):
                    lba = layout["boot_lba"] + at // DATA
                    out.seek((lba - start) * RAW)
                    out.write(raw_sector(lba, executable[at:at + DATA].ljust(DATA, b"\0")))
        rows.append((index + 1, start, 4 if data else 0, RAW, name, 0))
        names.append(name + " sparse" + (" counted" if holds else ""))
    (folder / "disc.gdi").write_bytes(forged_gdi(rows, layout["gdi_crc"]))
    (folder / "cdda.files").write_text("\n".join(names) + "\n", encoding="ascii")
    return boot


ZERO_BLOCK = bytes(1 << 20)


def sparse_copy(source, destination, prefix=b"", suffix=b""):
    """A byte-exact copy that leaves the source's empty megabytes unwritten."""
    with source.open("rb") as stream, destination.open("wb") as out:
        out.write(prefix)
        while block := stream.read(len(ZERO_BLOCK)):
            if block == ZERO_BLOCK[:len(block)]:
                out.seek(len(block), 1)
            else:
                out.write(block)
        out.write(suffix)
        out.truncate()


def large_card(work, kind, megabytes):
    """tests/format_fatfs_fixture.c for a larger card (4 KiB clusters), with
    test_loader_probe_images.partition_image's MBR, written sparsely."""
    from test_games_library_images import fatfs_source
    from test_loader_probe_images import PARTITION_START
    source = (ROOT / "tests/format_fatfs_fixture.c").read_text()
    for old in ("96u*1024u*1024u/512u", ".au_size=exfat?4096u:512u"):
        assert source.count(old) == 1, old
    copy = work / "format-large-fixture.c"
    copy.write_text(source.replace("96u*1024u*1024u/512u", f"{megabytes}u*1024u*1024u/512u")
                          .replace(".au_size=exfat?4096u:512u", ".au_size=4096u"))
    binary = work / "format-large-fixture"
    if not binary.exists():
        config = (ROOT / "config/ffconf.h").read_text()
        assert config.count("#define FF_USE_MKFS 0") == 1
        header = work / "format-large-ffconf.h"
        header.write_text(config.replace("#define FF_USE_MKFS 0", "#define FF_USE_MKFS 1"))
        run([*shlex.split(os.environ.get("HOST_CC", "cc")), "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
             "-Wpedantic", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer",
             "-fno-pie", "-no-pie", "-include", header, "-I" + str(ROOT / "include"), "-I" + str(fatfs_source()),
             copy, fatfs_source() / "ff.c", fatfs_source() / "ffunicode.c", "-o", binary])
    volume, card = work / f"{kind}-large.volume", work / f"{kind}-large.clean"
    run([binary, kind, volume])
    sectors = volume.stat().st_size // 512
    mbr = bytearray(512)
    mbr[450] = 0x0C if kind == "fat32" else 0x07
    struct.pack_into("<II", mbr, 454, PARTITION_START, sectors)
    mbr[510:512] = b"\x55\xaa"
    sparse_copy(volume, card, bytes(mbr) + b"\xa7" * (PARTITION_START * 512 - 512), b"\xc3" * (17 * 512))
    volume.unlink()
    return card


def make_disc(folder, executable=None, data_sectors=64, tracks=4, fragmented=False, witness=False, cooked=False,
              device=b"GD-ROM", pressing=None):
    """tests/test_games_retail.py's four-track CD music fixture: data, low-density
    audio, the 45000 data track with its executable at sector 21, high-density
    audio. Optionally a forged executable, a longer data track, more audio
    tracks, a data track written one cluster per piece, the Maple witness, or
    a cooked (2048-byte) data track, or another IP device field, or another pressing's product, version and region."""
    from test_games_retail import make_retail_fixture
    from games_fixture import dual32, raw_sector, RAW, DATA, SESSION
    make_retail_fixture(folder, "cdda-warning", 0x47000)
    track = folder / "track03.bin"
    raw = track.read_bytes()
    logical = [bytearray(raw[at + 16:at + 16 + DATA]) for at in range(0, len(raw), RAW)]
    size = 4096 if executable is None else len(executable)
    count = max(data_sectors, 21 + (size + DATA - 1) // DATA + 3)
    logical += [bytearray(DATA) for _ in range(count - len(logical))]
    assert logical[0][37:43] == b"GD-ROM"
    logical[0][37:43] = device
    if pressing:
        for at, width, value in zip((64, 74, 48), (10, 6, 8), pressing):
            logical[0][at:at + width] = value.encode("ascii").ljust(width)
    if executable is not None:
        for at in range(0, len(executable), DATA):
            chunk = executable[at:at + DATA]
            logical[21 + at // DATA][:] = chunk.ljust(DATA, b"\0")
        dual32(logical[20], 68 + 10, len(executable))       # 1ST_READ.BIN's size
    dual32(logical[16], 80, SESSION + count)                # the volume's size
    track.write_bytes(b"".join(raw_sector(SESSION + n, bytes(sector)) for n, sector in enumerate(logical)))
    gdi = folder / "disc.gdi"
    lines = gdi.read_text().splitlines()
    assert lines[0] == "4" and lines[4] == '4 45064 0 2352 "music track04.raw" 0'
    lines[4] = f'4 {SESSION + count} 0 2352 "music track04.raw" 0'
    names = ["track01.bin", "music track02.raw", "track03.bin" + (" fragmented" if fragmented else ""),
             "music track04.raw"]
    if tracks > 4:
        lines[0] = str(tracks)
        for number in range(5, tracks + 1):
            name = f"track{number:02d}.raw"
            shutil.copyfile(folder / "music track02.raw", folder / name)
            lines.append(f"{number} {SESSION + count + (number - 4) * 4} 0 2352 {name} 0")
            names.append(name)
    gdi.write_text("\n".join(lines) + "\n", encoding="ascii")
    (folder / "cdda.files").write_text("\n".join(names) + "\n", encoding="ascii")
    if witness:
        from test_games_native_route import fixture_program
        fixture_program(folder, True)
    if cooked:
        raw = track.read_bytes()
        track.write_bytes(b"".join(raw[at + 16:at + 16 + DATA] for at in range(0, len(raw), RAW)))
        text = gdi.read_text()
        assert text.count("3 45000 4 2352 track03.bin 0") == 1
        gdi.write_text(text.replace("3 45000 4 2352 track03.bin 0", "3 45000 4 2048 track03.bin 0"), encoding="ascii")
    return size


def make_direct_disc(folder, game, launcher_change=False, ip_change=False, entry=True, entry_bytes=None,
                     game_change=False):
    """make_disc's fixture with a second root file, GAME.BIN (game, from sector 30), and direct.row: the
    test's own direct start row for that authored launcher and game pair. The row holds the pair as made;
    launcher_change, ip_change and game_change then change one byte of the boot file, of the boot sectors
    (outside the IP fields K-UI reads) or of the game file; entry False leaves GAME.BIN out of the root
    directory, and entry_bytes gives its directory record another size."""
    from games_fixture import record, RAW, DATA, SESSION
    make_disc(folder)
    track = folder / "track03.bin"
    raw = bytearray(track.read_bytes())
    at = lambda lba, offset=0: lba * RAW + 16 + offset
    first = 30
    assert len(raw) // RAW >= first + (len(game) + DATA - 1) // DATA
    for n in range(0, len(game), DATA):
        chunk = game[n:n + DATA]
        raw[at(first + n // DATA):at(first + n // DATA) + len(chunk)] = chunk
    ip = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in range(16))
    launcher = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in (21, 22))[:4096]
    assert raw[at(20, 68 + 33):at(20, 68 + 47)] == b"1ST_READ.BIN;1"
    if entry:
        entry_record = record(DIRECT_TARGET.encode("ascii") + b";1", SESSION + first,
                              len(game) if entry_bytes is None else entry_bytes)
        assert not any(raw[at(20, 116):at(20, 116 + len(entry_record))])
        raw[at(20, 116):at(20, 116 + len(entry_record))] = entry_record
    if launcher_change:
        raw[at(21, 1000)] ^= 0x20
    if ip_change:
        assert raw[at(3, 77)] == 0
        raw[at(3, 77)] ^= 0x01
    if game_change:
        raw[at(first, 777)] ^= 0x10
    track.write_bytes(bytes(raw))
    (folder / "direct.row").write_text(
        f"KUI-TEST V1.000 JUE {zlib.crc32(ip):08x} {len(launcher)} {hashlib.sha256(launcher).hexdigest()} "
        f"{DIRECT_TARGET} {len(game)} {hashlib.sha256(game).hexdigest()}\n", encoding="ascii")
    return dict(ip_crc=zlib.crc32(ip), launcher=launcher, first=first)


def make_short_disc(folder, program, tail, change=None, row=True):
    """make_disc's fixture whose boot file is PROGRAM and then TAIL, bytes that the game never uses, and
    short.row: the test's own short start row. The row holds the file as made; change then alters one byte
    of the program, of the tail or of the boot sectors (outside the IP fields K-UI reads)."""
    from games_fixture import RAW, DATA
    size = make_disc(folder, executable=program + tail)
    assert size == len(program) + len(tail)
    track = folder / "track03.bin"
    raw = bytearray(track.read_bytes())
    at = lambda lba, offset=0: lba * RAW + 16 + offset
    ip = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in range(16))
    if row:
        (folder / "short.row").write_text(
            f"KUI-TEST V1.000 JUE 1ST_READ.BIN {zlib.crc32(ip):08x} {size} {len(program)} "
            f"{hashlib.sha256(program).hexdigest()}\n", encoding="ascii")
    if change:
        raw[{"program": at(21, 500), "tail": at(21 + (size - 1) // DATA, 100), "boot sectors": at(3, 77)}[change]] ^= 1
        track.write_bytes(bytes(raw))


def wire_map(payload):
    """The staged launch map (src/core/retail_image.c's KUIRTI03 wire at 0x1000),
    its CRC32 checked: its header, and per track (number, start, end, control,
    extent count)."""
    wire = bytearray(payload[0x1000:0x2000])
    assert wire[:8] == b"KUIRTI03" and struct.unpack_from("<II", wire, 8)[1] == 4096
    saved, = struct.unpack_from("<I", wire, 16)
    struct.pack_into("<I", wire, 16, 0)
    assert zlib.crc32(wire) == saved
    tracks, extents, storage = struct.unpack_from("<3I", wire, 20)
    session, boot_lba, boot_bytes, gdi_crc = struct.unpack_from("<4I", wire, 56)
    boot_crc, ip_crc, reader, flags = struct.unpack_from("<4I", wire, 256)
    rows = []
    for index in range(tracks):
        start, end = struct.unpack_from("<II", wire, 320 + 12 * index)
        rows.append((index + 1, start, end, wire[320 + 12 * index + 8] & 4, wire[320 + 12 * index + 9]))
    assert sum(row[4] for row in rows) == extents
    return dict(reader=reader, flags=flags, storage=storage, tracks=tracks, extents=extents, session=session,
                boot_lba=boot_lba, boot_bytes=boot_bytes, boot_crc=boot_crc, ip_crc=ip_crc, gdi_crc=gdi_crc), rows


def fields(data):
    """A K-UI record's "name: value" lines, after checking its own CRC32."""
    body, footer = data.rsplit(b"crc32: ", 1)
    assert len(footer) == 9 and footer.endswith(b"\n") and int(footer, 16) == zlib.crc32(body)
    return dict(line.split(": ", 1) for line in body.decode("ascii").splitlines()[1:] if ": " in line)


class Launch:
    """One preparation: what it said, opened, read, wrote and staged."""

    def __init__(self, stdout, out, changed):
        self.stdout = stdout
        lines = stdout.splitlines()
        self.log = [line for line in lines if not line.startswith(HARNESS)]
        route = re.search(r"^ROUTE (.*)$", stdout, re.M)
        assert route, stdout[-4000:]
        self.route = {key: int(value) for key, value in (item.split("=") for item in route.group(1).split())}
        self.prepared = bool(self.route["prepared"])
        self.writes = self.route["writes"]
        self.changed = changed
        found = re.search(r"^REFUSAL (.*)$", stdout, re.M)
        self.refusal = found.group(1) if found else None
        assert self.prepared == (found is None), stdout[-4000:]
        self.opens = [tuple(line.split(" ", 2)[1:]) for line in lines if line.startswith("CDDA-READER-OPEN ")]
        self.reads = {}
        for first, last, count in re.findall(r" (\d+)-(\d+):(\d+)", re.search(r"^TRACK03-READS(.*)$", stdout, re.M).group(1)):
            for sector in range(int(first), int(last) + 1):
                self.reads[sector] = int(count)
        found = re.search(r"^STAGED build=(\w+) crc32=(\w+) payload=(\d+)$", stdout, re.M)
        self.staged = dict(build=found[1], crc32=int(found[2], 16), payload=int(found[3])) if found else None
        self.descriptors = re.search(r"^STAGED dual=(-?\d) session=(-?\d) standalone=(-?\d)$", stdout, re.M)
        self.modes = [(int(at), int(value)) for at, value in re.findall(r"^STAGED mode at=(\d+) value=(\d+)$", stdout, re.M)]
        found = re.search(r"^STAGED seed at=(\d+) filled=(\d)$", stdout, re.M)
        self.seed = (int(found[1]), found[2] == "1") if found else None
        self.payload = (out / "staged.bin").read_bytes() if (out / "staged.bin").exists() else None
        found = re.search(r"^MAP decoded=(\d)$", stdout, re.M)
        self.decoded = found[1] == "1" if found else None
        self.map, self.map_tracks = wire_map(self.payload) if self.payload else (None, [])
        timing = out / "launch-timing.txt"
        self.timing = fields(timing.read_bytes()) if timing.exists() else None
        reports = [fields(path.read_bytes()) for path in sorted(out.glob("last-launch-*.txt"))]
        assert len(reports) >= self.prepared, stdout[-3000:]
        self.reports = len(reports)
        self.report = max(reports, key=lambda report: int(report["sequence"])) if reports else None

    def opened(self, path):
        return sum(1 for mode, name in self.opens if name == path)

    def said(self):
        """The refusal as the launcher logged it, after "Retail boot: "."""
        said = [line[len("Retail boot: "):] for line in self.log
                if line.startswith("Retail boot: ") and "; product=" not in line]
        return said[-1] if said else None

    def before(self, line):
        """The launcher's log line just before the first line starting with line."""
        at = next(n for n, text in enumerate(self.log) if text.startswith(line))
        return self.log[at - 1]


class Cards:
    def __init__(self, binary, work, kind, clean):
        self.binary, self.work, self.kind, self.clean = binary, work, kind, clean
        self.count = 0

    def launches(self, fixture, case, vmu, installs, runs, clean=None, in_turn=False, env=None):
        """Seed one card; run each (answer, memory, reader) on its own copy of it,
        or, in_turn, each after the one before on the same copy (env: the checks' environment)."""
        from test_loader_probe_images import digest
        self.count += 1
        card = self.work / f"{self.kind}-{self.count}.img"
        sparse_copy(clean or self.clean, card)
        seeded = run([self.binary, card, fixture, "seed", case, vmu, *(f"{path}={host or ''}" for path, host in installs)])
        assert f"virtual-vmu={vmu}" in seeded.stdout
        results = []
        for index, (answer, memory, reader) in enumerate(runs):
            copy = card if in_turn else self.work / f"{self.kind}-{self.count}-{index}.img"
            if not in_turn:
                sparse_copy(card, copy)
            out = self.work / f"{self.kind}-{self.count}-{index}"
            out.mkdir()
            before = digest(copy)
            ran = run([self.binary, copy, fixture, "check", case, answer, memory, f"{reader:x}", out], env)
            results.append(Launch(ran.stdout, out, digest(copy) != before))
            if not in_turn:
                copy.unlink()
        card.unlink()
        return results


def refused(launch, expected, admitted=None, module_line=None):
    """A refusal: its reason, nothing written, the card unchanged."""
    assert not launch.prepared and not launch.writes and not launch.changed, (expected, launch.stdout[-3000:])
    assert launch.refusal == expected and launch.said() == expected, (expected, launch.refusal, launch.said())
    assert not launch.payload and not launch.reports
    assert all(mode == "read" for mode, _ in launch.opens), launch.opens
    if admitted is not None:
        # The admitted module is named last, beside the result.
        assert (launch.before("Retail boot: " + expected) == module_line) == admitted, launch.stdout[-3000:]
        assert (module_line in launch.log) == admitted


def exec_reads(launch, size, first=21):
    """How many times each executable sector was read: one entry per count."""
    return sorted({launch.reads.get(sector, 0) for sector in range(first, first + (size + 2047) // 2048)})


def payload_accounting(installed, launch):
    """The staged payload is the installed one but for its map, mode word and seed."""
    original = bytearray(installed[64:])
    staged = launch.payload
    assert len(staged) == len(original)
    [(mode_at, mode)] = launch.modes
    seed_at, filled = launch.seed
    assert mode == 7 and filled and original[mode_at:mode_at + 8] == b"KUINVM01"
    assert original[seed_at:seed_at + 8] == b"KUINVS01" and staged[seed_at + 16] == 1 and original[seed_at + 16] == 0
    for begin, end in ((0x1000, 0x2000), (mode_at + 16, mode_at + 20), (seed_at, seed_at + 1120)):
        original[begin:end] = staged[begin:end]
    assert bytes(original) == staged, "the staged payload changed outside its map, mode and seed"
    assert staged[0x1000:0x1008] != installed[64 + 0x1000:64 + 0x1008]


def audit(module_file=None, cart_file=None):
    from test_games_library_images import private_formatter
    from test_games_retail import standalone_package
    from test_loader_probe_images import partition_image
    rows = []
    with tempfile.TemporaryDirectory(prefix="kui-cdda-route-") as folder:
        work = Path(folder)
        binary = build(work)
        direct_binary = build(work, direct=True)
        module = module_file.read_bytes() if module_file else synthetic_cdda_module()
        build_id, module_crc, module_bytes = identity(module)
        module_line = f"CD music reader {build_id} CRC32 {module_crc:08X} {module_bytes} bytes"
        cart = cart_file.read_bytes() if cart_file else synthetic_cart_module()
        cart_build, cart_crc, cart_bytes = identity(cart)
        cart_line = f"CART lease reader {cart_build} CRC32 {cart_crc:08X} {cart_bytes} bytes"
        # A tail-call proof is admitted by a module with KUIHAP01 (the linked reader has it).
        tail_admitted = module[64 + 0x170:64 + 0x178] == b"KUIHAP01"
        host = {"module": work / "cdda.kui", "standalone": work / "standalone.kui"}
        host["module"].write_bytes(module)
        host["cart"] = work / "cart.kui"
        host["cart"].write_bytes(cart)
        host["standalone"].write_bytes(standalone_package("native-dual-standalone-report"))
        unusable = refused_modules(module)
        for name, (data, _) in unusable.items():
            host[name] = work / (re.sub(r"\W+", "-", name) + ".kui")
            host[name].write_bytes(data)
        # Without its KUINMP01 record a module is admitted with the original 64-slot map, as
        # the combined module is; with it, 160 slots.
        blank_map = bytearray(synthetic_cdda_module())
        blank_map[64 + 0x160:64 + 0x170] = bytes(16)
        host["blank map"] = work / "blank-map.kui"
        host["blank map"].write_bytes(rewrap(bytes(blank_map), SYNTHETIC_BUILD))
        host["wide map"] = work / "wide-map.kui"
        host["wide map"].write_bytes(synthetic_cdda_module())
        adapters = {name: identity((INSTALLED / name).read_bytes()) for name in EXACT + COMPAT}
        layouts = exact_layouts()
        all_adapters = [(GAMES + name, INSTALLED / name) for name in EXACT + COMPAT]
        formatter = private_formatter(work)
        fixtures = {}

        def fixture(name, **options):
            if name not in fixtures:
                path = work / ("fixture-" + name)
                fixtures[name] = (path, make_disc(path, **options))
            return fixtures[name]

        ordinary, _ = fixture("ordinary")
        toy_exe = forged_executable(TOY[1], TOY[2], 11)
        mdk2_exe = forged_executable(MDK2[1], MDK2[2], 29)
        sized_exe = forged_executable(TOY[1], 0x01234567, 47)            # Toy Commander's size, another CRC
        executable = (ordinary / "track03.bin").read_bytes()
        executable = b"".join(executable[at + 16:at + 2064] for at in range(21 * 2352, 23 * 2352, 2352))[:4096]
        for kind in ("fat32", "exfat"):
            volume, clean = work / f"{kind}.volume", work / f"{kind}.clean"
            run([formatter, kind, volume])
            partition_image(volume, clean, kind)
            cards = Cards(binary, work, kind, clean)
            direct_cards = Cards(direct_binary, work, kind + "-direct", clean)

            def row(name, launch, **extra):
                rows.append(dict(filesystem=kind, case=name, prepared=launch.prepared,
                                 refusal=launch.refusal, card_unchanged=not launch.changed, **extra))

            # READY: the CD music reader prepares; the standalone and dual modules stay shut.
            [ready] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["module"]),
                                     (STANDALONE_PATH, host["standalone"])], [("ready", "whole", CDDA | NEW_X)])
            assert ready.prepared and ready.writes and not ready.refusal, ready.stdout[-4000:]
            assert ready.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
            assert ready.descriptors.groups() == ("1", "0", "0")
            payload_accounting(module, ready)
            assert ready.map["reader"] == NEW_X and ready.map["flags"] == 4 and ready.map["storage"] == 1 and ready.decoded
            assert ready.map["boot_bytes"] == 4096 and ready.map["boot_crc"] == zlib.crc32(executable)
            assert [track[0] for track in ready.map_tracks] == [1, 2, 3, 4]
            assert all(extents >= 1 for _, _, _, _, extents in ready.map_tracks), "an audio track was left unmapped"
            assert [control for _, _, _, control, _ in ready.map_tracks] == [4, 0, 4, 0]
            # One source read of the executable answers the SDK check and gives its CRC.
            assert ready.route["source-passes"] == 1 and ready.route["crc-passes"] == 0 and ready.route["builds"] == 1
            assert ready.route["exec-reads"] == 1 and exec_reads(ready, 4096) == [1]
            assert ready.route["family"] == 0 and ready.route["standalone-opens"] == 0 and ready.route["dual-opens"] == 0
            assert ready.opened(CDDA_PATH) == 1 and not ready.opened(STANDALONE_PATH) and not ready.opened(DUAL_PATH)
            assert [mode for mode, path in ready.opens if mode == "write"] and all(
                path.startswith((GAMES + "last-launch-", "0:/KUI/GMCACHE/")) for mode, path in ready.opens if mode == "write")
            order = [ready.log.index(line) for line in (TAKES, DRIVERS, READER, module_line)]
            assert order == sorted(order), ready.log
            assert ready.before("Retail boot prepared: ") == module_line
            assert "CD music reader: cooked data tracks found; only raw ones are tested" not in ready.log
            report = ready.report
            assert (report["reader"], report["profile"], report["cd music"], report["package"]) == (
                "CD music reader, New (X)", "CD music reader", "on", "/kui/apps/games/retail-native-cdda.kui")
            assert (report["source module build"], report["source module crc32"],
                    report["source module payload bytes"]) == (build_id, f"{module_crc:08X}", str(module_bytes))
            assert report["storage"] == "SCI microSD" and report["source executable crc32"] == f"{zlib.crc32(executable):08X}"
            timing = ready.timing
            assert timing and timing["state"] == "prepared before handoff; game start unconfirmed"
            assert (timing["reader"], timing["virtual_vmu"], timing["source_module_path"], timing["source_module_build"]) == (
                "CD music reader, New (X)", "Off", CDDA_PATH, build_id)
            assert timing["metric.module_crc32"] == f"0x{module_crc:08X}" and timing["metric.module_bytes"] == str(module_bytes)
            row("READY 0x801 Virtual VMU Off", ready, module=build_id, staged_mode=7, seed_filled=True,
                map_reader=ready.map["reader"], executable_sector_reads=exec_reads(ready, 4096))

            # A cooked data track: prepared, and said to be untested.
            cooked, _ = fixture("cooked", cooked=True)
            [untested] = cards.launches(cooked, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                        [("ready", "whole", CDDA | NEW_X)])
            cooked_line = "CD music reader: cooked data tracks found; only raw ones are tested"
            assert untested.prepared and untested.log.index(DRIVERS) + 1 == untested.log.index(cooked_line)
            assert untested.before("Retail boot prepared: ") == module_line and untested.map["reader"] == NEW_X
            row("READY with a cooked data track", untested, logged=cooked_line)

            # The map's capacity is the module's: 40 tracks fit 160 slots with their audio, not 64.
            forty, _ = fixture("40", tracks=40)
            for name, prepared in (("wide map", True), ("blank map", False)):
                [capacity] = cards.launches(forty, "cdda-reader", "off", [(CDDA_PATH, host[name])],
                                            [("ready", "whole", CDDA | NEW_X)])
                if prepared:
                    assert capacity.prepared and len(capacity.map_tracks) == 40
                    assert all(extents == 1 for _, _, _, _, extents in capacity.map_tracks)
                    # 80 slots: more than the fixed 64-slot decoder admits, as the encoder was told.
                    assert capacity.map["tracks"] + capacity.map["extents"] == 80 and capacity.decoded is False
                else:
                    _, blank_crc, blank_bytes = identity(host[name].read_bytes())
                    refused(capacity, R4, admitted=True,
                            module_line=f"CD music reader {SYNTHETIC_BUILD} CRC32 {blank_crc:08X} {blank_bytes} bytes")
                row(f"40 tracks, module {'with KUINMP01 (160 slots)' if prepared else 'without KUINMP01 (64 slots)'}",
                    capacity)

            # EQUALITY: the same card, the same module at both paths; 0x801 against 0x1 (CD music Off, New (X)).
            music, off = cards.launches(ordinary, "cdda-reader", "off",
                                        [(CDDA_PATH, host["module"]), (DUAL_PATH, host["module"])],
                                        [("ready", "whole", CDDA | NEW_X), ("ready", "whole", NEW_X)])
            assert music.prepared and off.prepared
            assert music.payload == off.payload, "0x801 staged other bytes than CD music Off"
            assert music.staged == off.staged and music.map == off.map and music.map_tracks == off.map_tracks
            assert music.opened(CDDA_PATH) == 1 and not music.opened(DUAL_PATH)
            assert off.opened(DUAL_PATH) == 1 and not off.opened(CDDA_PATH)
            assert "Virtual A2 Off: physical VMUs pass through; the full reader cache remains reserved" in off.log
            assert off.report["reader"] == "Background New (X)" and off.report["profile"] == "Off"
            differ = {key for key in music.report if music.report[key] != off.report.get(key)}
            assert differ == {"reader", "cd music", "profile", "package"}, differ
            assert off.timing["reader"] == "Background New" and off.timing["source_module_path"] == DUAL_PATH
            row("EQUALITY 0x801 (CD music reader path) = 0x1 (dual path)", music, staged_bytes=len(music.payload),
                staged_sha256=hashlib.sha256(music.payload).hexdigest(), equal=True)

            # REPEAT: the first launch's GMCACHE record gives the next one its proof; the same bytes.
            first, again = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                          [("ready", "whole", CDDA | NEW_X), ("unresolved", "whole", CDDA | NEW_X)],
                                          in_turn=True)
            reused = "Native reader mapping: reused proof for the verified executable and reader"
            assert first.prepared and again.prepared and reused not in first.log and reused in again.log
            assert [path for mode, path in first.opens if mode == "write" and path.startswith("0:/KUI/GMCACHE/")]
            assert again.payload == first.payload, "the reused proof staged other bytes"
            assert first.route["builds"] == 1 and again.route["builds"] == 0, "the second launch asked the SDK check again"
            assert again.route["source-passes"] == 1 and exec_reads(again, 4096) == [1]
            assert again.reports == 2 and int(again.report["sequence"]) == 2
            assert again.report["reader"] == "CD music reader, New (X)" and again.before("Retail boot prepared: ") == module_line
            row("REPEAT 0x801 after 0x801 on the same card: GMCACHE proof reused", again, staged_equal=True,
                sdk_checks={"first": 1, "repeat": 0}, executable_sector_reads=[1])

            # Virtual VMU On, a game it is not tested with (include/kui/game_vmu_tested.h): the same launch as Off.
            for flags, path, same in ((CDDA | NEW_X, CDDA_PATH, music), (NEW_X, DUAL_PATH, off)):
                [untested] = cards.launches(ordinary, "cdda-reader", "on", [(CDDA_PATH, host["module"]),
                                            (DUAL_PATH, host["module"])], [("ready", "whole", flags)])
                assert untested.prepared and untested.payload == same.payload and untested.map == same.map
                assert untested.opened(path) == 1 and untested.report == same.report
                assert "Native VMU emulation: not tested with this game; the real VMU is used" in untested.log
                row("Virtual VMU On, a game it is not tested with: as Off", untested, module_opened=True)

            # R1: Virtual VMU On and a game it is tested with; the module is never opened.
            tested, _ = fixture("virtual VMU tested", pressing=("T1211N", "V1.000", "U"))
            [vmu_on] = cards.launches(tested, "cdda-reader", "on", [(CDDA_PATH, host["module"])],
                                      [("ready", "whole", CDDA | NEW_X)])
            refused(vmu_on, R1, admitted=False, module_line=module_line)
            assert not vmu_on.opened(CDDA_PATH) and not vmu_on.route["builds"] and vmu_on.timing is None
            assert "Native VMU emulation: On; background reader selection is unchanged" in vmu_on.log
            row("R1 Virtual VMU On", vmu_on, module_opened=False)

            # Not SCI: SCIF storage, with Virtual VMU Off and On. Refused as 0x800 is, before
            # the program or the module is read.
            for vmu in ("off", "on"):
                [scif] = cards.launches(ordinary, "cdda-reader-scif", vmu, [(CDDA_PATH, host["module"])],
                                        [("ready", "whole", CDDA | NEW_X)])
                refused(scif, UNSUPPORTED_CDDA, admitted=False, module_line=module_line)
                assert not scif.opened(CDDA_PATH) and "Retail boot storage: SCIF microSD" in scif.log
                assert exec_reads(scif, 4096) == [0] and TAKES not in scif.log
                row(f"NOT SCI (SCIF) Virtual VMU {vmu.capitalize()}", scif, module_opened=False)

            # R2 absent, then every file at the path that K-UI must not use.
            [absent] = cards.launches(ordinary, "cdda-reader", "off", [], [("ready", "whole", CDDA | NEW_X)])
            refused(absent, R2, admitted=False, module_line=module_line)
            row("R2 module absent", absent)
            # A game with its own reader file: absent, damaged, or another reader's file in its place. The
            # everyday reader beside it is not used.
            own, _ = fixture("own", executable=forged_executable(OWN[3], 0x01234567, 5), pressing=OWN[:3])
            for name, installs, expected in (
                    ("absent", [(CDDA_PATH, host["module"])], OWN_MISSING),
                    ("corrupt", [(OWN[4], host["R2 corrupt"])], OWN_MISSING),
                    ("another reader", [(OWN[4], host["module"])], OWN_WRONG)):
                [bad] = cards.launches(own, "cdda-reader", "off", installs, [("ready", "whole", CDDA | NEW_X)])
                refused(bad, expected, admitted=False, module_line=module_line)
                assert not bad.opened(CDDA_PATH) and not bad.route["builds"]
                row("own reader file, " + name, bad)

            for name, (_, expected) in unusable.items():
                [bad] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host[name])],
                                       [("ready", "whole", CDDA | NEW_X)])
                refused(bad, expected, admitted=False, module_line=module_line)
                assert bad.opened(CDDA_PATH) == 1 and not bad.route["builds"] and not bad.opened(DUAL_PATH)
                row(name, bad)

            # The title route: both programs take the CART lease reader; every near miss, setting and
            # file that is not it keeps today's route or is refused with the file named.
            both = [(CDDA_PATH, host["module"]), (CART_PATH, host["cart"])]
            for title, size, crc in (CART, SSR):
                game, _ = fixture("title " + title, executable=forged_executable(size, crc, 53))
                [taken] = cards.launches(game, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
                assert taken.prepared and not taken.refusal, taken.stdout[-4000:]
                assert taken.staged == dict(build=cart_build, crc32=cart_crc, payload=cart_bytes)
                assert taken.descriptors.groups() == ("0", "0", "0") and "STAGED title=1" in taken.stdout
                payload_accounting(cart, taken)
                assert taken.opened(CART_PATH) == 1 and not taken.opened(CDDA_PATH) and not taken.opened(DUAL_PATH)
                assert CART_TAKES in taken.log and TAKES not in taken.log
                assert taken.before("Retail boot prepared: ") == cart_line
                assert taken.map["reader"] == NEW_X and taken.map["boot_bytes"] == size and taken.map["boot_crc"] == crc
                assert taken.timing["source_module_path"] == CART_PATH and taken.report["package"] == "/kui/apps/games/retail-native-cdda-cart.kui"
                row(f"TITLE {title}: the CART lease reader", taken, module=cart_build, staged_mode=7)
            # Near misses: the CD music reader as today.
            for name, size, crc in (("one-bit CRC change", CART[1], CART[2] ^ 1),
                                    ("the right CRC with the wrong size", CART[1] + 4, CART[2])):
                game, _ = fixture("title " + name, executable=forged_executable(size, crc, 59))
                [kept] = cards.launches(game, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
                assert kept.prepared and kept.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
                assert kept.opened(CDDA_PATH) == 1 and not kept.opened(CART_PATH)
                assert TAKES in kept.log and CART_TAKES not in kept.log and kept.before("Retail boot prepared: ") == module_line
                row(f"TITLE near miss, {name}: the CD music reader", kept, module=build_id)
            cart_game, _ = fixture("title " + CART[0], executable=forged_executable(CART[1], CART[2], 53))
            # Virtual VMU On, as a game it is tested with: R1, neither file opened.
            cart_tested, _ = fixture("title, virtual VMU tested", executable=forged_executable(CART[1], CART[2], 53),
                                     pressing=("T1211N", "V1.000", "U"))
            [vmu_on] = cards.launches(cart_tested, "cdda-reader", "on", both, [("ready", "whole", CDDA | NEW_X)])
            refused(vmu_on, R1)
            assert not vmu_on.opened(CART_PATH) and not vmu_on.opened(CDDA_PATH)
            row("TITLE Virtual VMU On", vmu_on, module_opened=False)
            # The title file missing; a file at its path without the title flag (the CD music reader's).
            for name, installs, expected in (("missing", [(CDDA_PATH, host["module"])], CART_R2),
                                             ("without the title flag", [(CDDA_PATH, host["module"]),
                                                                         (CART_PATH, host["module"])], CART_R3)):
                [bad] = cards.launches(cart_game, "cdda-reader", "off", installs, [("ready", "whole", CDDA | NEW_X)])
                refused(bad, expected, admitted=False, module_line=cart_line)
                assert not bad.opened(CDDA_PATH) and not bad.route["builds"]
                row(f"TITLE file {name}", bad)
            # The CD music reader's path offered the title-flagged module: R3.
            [flagged] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["cart"])],
                                       [("ready", "whole", CDDA | NEW_X)])
            refused(flagged, R3, admitted=False, module_line=module_line)
            assert flagged.opened(CDDA_PATH) == 1 and not flagged.opened(CART_PATH)
            row("TITLE-flagged module at the CD music reader's path", flagged)
            # CD music Off: the combined module as today; the title file is not opened.
            [music_off] = cards.launches(cart_game, "cdda-reader", "off",
                                         both + [(DUAL_PATH, host["module"])], [("ready", "whole", NEW_X)])
            assert music_off.prepared and music_off.opened(DUAL_PATH) == 1
            assert not music_off.opened(CART_PATH) and not music_off.opened(CDDA_PATH) and CART_TAKES not in music_off.log
            assert music_off.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
            row("TITLE program, CD music Off: the combined module", music_off)

            # The CD music reader's own check: R6-R10 name both settings; none falls back.
            checks = [("R6 pool too small", "small", "whole", R6), ("R7 SDK unresolved, no family", "unresolved", "whole", R7),
                      ("R7 program too large, no Maple witness", "unresolved", "large", R7),
                      ("R10 pool over the program", "overlap", "whole", R10)]
            if not tail_admitted:
                checks.append(("R9 proof this reader cannot admit", "old", "whole", R9))
            for name, answer, memory, expected in checks:
                [check] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["module"]),
                                         (STANDALONE_PATH, host["standalone"])], [(answer, memory, CDDA | NEW_X)])
                refused(check, expected, admitted=True, module_line=module_line)
                assert check.route["family"] == (0 if memory == "large" else 1), check.route
                assert check.route["refused-allocations"] == (1 if memory == "large" else 0)
                assert check.route["builds"] == (0 if memory == "large" else 1)
                assert exec_reads(check, 4096) == [1] and not check.opened(STANDALONE_PATH)
                assert check.timing and check.timing["state"] == "preparation failed"
                assert expected[FIRST_LINE] == " " and expected[FIRST_LINE - 1] == "."
                row(name, check, executable_sector_reads=[1])
            # A program that does not fit at first: the launch's memory release
            # (K-UI's menu songs) runs once, and the whole-program check then
            # runs as with room to spare (docs/cdda-ab-r3-port.md).
            [freed] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["module"]),
                                     (STANDALONE_PATH, host["standalone"])], [("unresolved", "freed", CDDA | NEW_X)])
            refused(freed, R7, admitted=True, module_line=module_line)
            assert freed.route["released"] == 1 and freed.route["refused-allocations"] == 1, freed.route
            assert freed.route["family"] == 1 and freed.route["builds"] == 1 and not freed.route["piece-passes"], freed.route
            assert any("does not fit; freeing the menu music" in line for line in freed.log), freed.log
            row("R7 program held after the memory release", freed, executable_sector_reads=[1])
            witness, _ = fixture("witness", witness=True)
            [unchecked] = cards.launches(witness, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                         [("unresolved", "large", CDDA | NEW_X)])
            refused(unchecked, R8, admitted=True, module_line=module_line)
            assert unchecked.route["piece-passes"] == 1 and not unchecked.route["builds"] and exec_reads(unchecked, 4096) == [1]
            assert "Native reader: the SDK's Maple code is in it; the full check needs it whole" in unchecked.log
            row("R8 program too large, Maple witness present", unchecked)

            # R11: only standalone New could take it; installed or not, then CD music Off as today.
            for answer in ("small", "unresolved"):
                for installed in (True, False):
                    installs = [(CDDA_PATH, host["module"]), (DUAL_PATH, host["module"])]
                    if installed:
                        installs.append((STANDALONE_PATH, host["standalone"]))
                    music, off = cards.launches(ordinary, "cdda-reader-family", "off", installs,
                                                [(answer, "whole", CDDA | NEW_X), (answer, "whole", NEW_X)])
                    refused(music, R11 + (MUSIC if installed else BOTH), admitted=True, module_line=module_line)
                    assert not music.opened(STANDALONE_PATH) and music.route["family"] == 1
                    if installed:
                        assert off.prepared and off.opened(STANDALONE_PATH) == 1 and STANDALONE_USED in off.log
                        assert off.descriptors.groups() == ("0", "0", "1")
                        assert off.report["reader"] == "Background New (X), no virtual VMU"
                    else:
                        refused(off, OFF_POOL_INSTALL if answer == "small" else OFF_SDK_INSTALL)
                    row(f"R11 standalone candidate ({answer}), standalone {'installed' if installed else 'absent'}",
                        music, then_cd_music_off=("prepared with standalone New" if off.prepared else off.refusal))

            # R4: 99 tracks; the map holds the data tracks only. R5: nor those, in pieces.
            many, _ = fixture("99", tracks=99)
            [audio] = cards.launches(many, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                     [("ready", "whole", CDDA | NEW_X)])
            refused(audio, R4, admitted=True, module_line=module_line)
            assert not audio.route["builds"], "the map was refused before the SDK check"
            row("R4 audio files cannot be mapped (99 tracks)", audio)
            pieces, _ = fixture("99-fragmented", tracks=99, data_sectors=128, fragmented=True)
            [full] = cards.launches(pieces, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                    [("ready", "whole", CDDA | NEW_X)])
            found = R5.fullmatch(full.refusal or "")
            assert found and int(found[1]) > 160 - 99 and int(found[2]) == 99 + int(found[1]), full.refusal
            refused(full, full.refusal, admitted=True, module_line=module_line)
            row("R5 data pieces exceed the map (99 tracks, fragmented data track)", full)
            # R12: 60 tracks, the data track in pieces. The audio files are counted, one piece each. On exFAT
            # only: FAT32's small clusters make so many pieces that the data files do not fit either.
            if kind == "exfat":
                copyable, _ = fixture("60-fragmented", tracks=60, data_sectors=128, fragmented=True)
                [again] = cards.launches(copyable, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                         [("ready", "whole", CDDA | NEW_X)])
                found = R12.fullmatch(again.refusal or "")
                assert found, again.refusal
                pieces_now, need, data = map(int, found.groups())
                assert data > 41 and pieces_now == data + 59 and need == 60 + pieces_now, again.refusal
                assert 60 + data + 2 <= 160, "the data files fit"
                assert f"Retail boot: track 3 is in {data} pieces on the card" in again.log
                refused(again, again.refusal, admitted=True, module_line=module_line)
                assert not again.route["builds"], "the map was refused before the SDK check"
                row("R12 audio files exceed the map, one fragmented data track (60 tracks)", again)

            def us_toy_reader(standard, music, size, crc, package, first=21):
                """The US Toy Commander, Virtual VMU Off: 0x800 keeps its adapter; 0x801 takes the reader."""
                assert US_TOY in music.log and music.log.index(US_TOY) + 1 == music.log.index(TAKES), music.log
                assert not any(line.startswith("CD music: this executable keeps") for line in music.log + standard.log)
                assert US_TOY not in standard.log and TAKES not in standard.log
                assert music.prepared and not music.refusal and READER in music.log, music.stdout[-4000:]
                assert music.before("Retail boot prepared: ") == module_line
                assert music.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
                assert music.map["reader"] == NEW_X and music.map["boot_bytes"] == size and music.map["boot_crc"] == crc
                assert music.opened(CDDA_PATH) == 1 and not any(music.opened(GAMES + name) for name in EXACT + COMPAT)
                # Read twice, as any program of this size is: the binding check, then the SDK preflight.
                assert music.route["source-passes"] == 1 and music.route["crc-passes"] == 0 and music.route["builds"] == 1
                assert exec_reads(music, size, first) == [2] and exec_reads(standard, size, first) == [1]
                assert (music.report["reader"], music.report["profile"], music.report["cd music"], music.report["package"]) == (
                    "CD music reader, New (X)", "CD music reader", "on", "/kui/apps/games/retail-native-cdda.kui")
                assert not standard.opened(CDDA_PATH) and not standard.route["builds"]
                if package is None:
                    assert standard.refusal == ADAPTER_ABSENT and not standard.changed
                else:
                    assert standard.prepared and standard.opened(GAMES + package) == 1
                    assert standard.report["profile"] == "Native admitted profile"
                    assert standard.report["package"] == "/kui/apps/games/" + package and standard.map["reader"] == 0

            # Other readers with CD music keep their early refusals; 0x800 without a binding too.
            [eager] = cards.launches(ordinary, "cdda-reader", "off", [(CDDA_PATH, host["module"])],
                                     [("ready", "whole", CDDA | LEGACY_Y)])
            assert not eager.prepared and not eager.writes and not eager.changed and EARLY_802 in eager.log
            assert eager.refusal == "" and not eager.route["connects"] and not eager.opens
            row("0x802 Legacy (Y) with CD music: early refusal", eager, logged=EARLY_802)
            for vmu in ("off", "on"):
                [standard] = cards.launches(ordinary, "cdda-reader", vmu, [(CDDA_PATH, host["module"])] + all_adapters,
                                            [("ready", "whole", CDDA)])
                refused(standard, NO_BINDING_800, admitted=False, module_line=module_line)
                assert not standard.opened(CDDA_PATH) and not standard.route["builds"]
                assert not any(standard.opened(GAMES + name) for name in EXACT + COMPAT)
                row(f"0x800 without a binding, Virtual VMU {vmu.capitalize()}", standard)

            # A disc that CD music cannot use (its IP names a CD-ROM): 0x801 refuses it as 0x800 does,
            # before the program or the module is read, so a missing module is not asked for.
            cd_rom, _ = fixture("cd-rom", device=b"CD-ROM")
            for installs, label in (([(CDDA_PATH, host["module"])], "module installed"), ([], "module absent")):
                standard, music = cards.launches(cd_rom, "cdda-reader", "off", installs,
                                                 [("ready", "whole", CDDA), ("ready", "whole", CDDA | NEW_X)])
                refused(standard, UNSUPPORTED_CDDA)
                refused(music, UNSUPPORTED_CDDA)
                assert not music.opened(CDDA_PATH) and TAKES not in music.log
                assert exec_reads(music, 4096) == [0] == exec_reads(standard, 4096)
                row(f"not native GD (IP names CD-ROM), {label}: 0x800 and 0x801 refused alike", music,
                    same_as_0x800=True, module_opened=False)

            # Toy Commander's size with another CRC: no binding; the CD music reader takes it.
            # Its binding check reads the program and keeps no proof without a binding, so the
            # preflight reads it again: twice, where every other CD music reader launch reads once.
            sized, _ = fixture("sized", executable=sized_exe)
            [other] = cards.launches(sized, "cdda-reader", "off", [(CDDA_PATH, host["module"])] + all_adapters,
                                     [("ready", "whole", CDDA | NEW_X)])
            assert other.prepared and TAKES in other.log and not any(line.startswith("CD music: this executable keeps") for line in other.log)
            assert not any(other.opened(GAMES + name) for name in EXACT + COMPAT) and other.opened(CDDA_PATH) == 1
            assert other.route["source-passes"] == 1 and other.route["crc-passes"] == 0
            assert exec_reads(other, TOY[1]) == [2], exec_reads(other, TOY[1])
            row("748,444 bytes, another CRC: the CD music reader", other, executable_sector_reads=[2],
                note="read twice: the binding check, then the SDK preflight")

            # Toy Commander and MDK2: 0x801 takes exactly 0x800's adapter route, but for the US
            # Toy Commander with Virtual VMU Off, which takes the CD music reader.
            for title, size, crc, compat in (TOY, MDK2):
                game, _ = fixture(title, executable=toy_exe if title == TOY[0] else mdk2_exe,
                                  pressing=("MK-57020", "V1.000", "U") if title == TOY[0] else None)
                keeps = f"CD music: this executable keeps its {title} adapter"
                variants = [("all adapters", "cdda-reader", vmu, all_adapters) for vmu in ("off", "on")]
                variants += [("exact adapters absent", "cdda-reader", "off", [(GAMES + name, INSTALLED / name) for name in COMPAT]),
                             ("checked adapters absent", "cdda-reader", "off", [(GAMES + name, INSTALLED / name) for name in EXACT])]
                if title == TOY[0]:
                    variants.append(("all adapters, SCIF", "cdda-reader-scif", "off", all_adapters))
                for label, case, vmu, installs in variants:
                    standard, music = cards.launches(game, case, vmu, [(CDDA_PATH, host["module"])] + installs,
                                                     [("ready", "whole", CDDA), ("ready", "whole", CDDA | NEW_X)])
                    if title == TOY[0] and vmu == "off" and not label.endswith("SCIF"):
                        us_toy_reader(standard, music, size, crc, None if label == "checked adapters absent" else compat)
                        row(f"{title} {label}, Virtual VMU Off: 0x801 takes the CD music reader", music,
                            outcome="prepared with retail-native-cdda.kui", same_as_0x800=False,
                            cd_music_reader_opened=True,
                            executable_sector_reads={"0x800": exec_reads(standard, size), "0x801": exec_reads(music, size)})
                        continue
                    # On SCIF both are refused before the binding: no "keeps" line, no read.
                    assert (keeps in music.log) == (not label.endswith("SCIF")) and keeps not in standard.log
                    assert [line for line in music.log if line != keeps] == standard.log, "0x801 took another route"
                    assert (music.prepared, music.refusal, music.writes > 0) == (standard.prepared, standard.refusal, standard.writes > 0)
                    assert music.payload == standard.payload and music.map == standard.map and music.map_tracks == standard.map_tracks
                    assert music.decoded == standard.decoded and music.decoded in (True, None)
                    assert {path for _, path in music.opens} == {path for _, path in standard.opens}
                    assert not music.opened(CDDA_PATH) and not standard.opened(CDDA_PATH)
                    assert not any(music.opened(GAMES + name) for name in EXACT), "a synthetic disc opened an exact adapter"
                    # Once each: 0x801's binding check supplies the CRC its later pass would read.
                    # SCIF refuses both before any read of it.
                    reads = (exec_reads(standard, size), exec_reads(music, size))
                    assert reads == (([0], [0]) if label.endswith("SCIF") else ([1], [1])), (label, reads)
                    assert not music.route["builds"] and not music.route["family"] and music.timing is None is standard.timing
                    assert TAKES not in music.log and DRIVERS not in music.log and READER not in music.log
                    if music.prepared:
                        assert music.opened(GAMES + compat) == 1
                        assert music.staged == standard.staged and music.staged["build"] == adapters[compat][0]
                        assert music.map["reader"] == 0 and music.map["boot_crc"] == crc
                        expected = {key: value for key, value in standard.report.items() if key != "profile"}
                        assert {key: value for key, value in music.report.items() if key != "profile"} == expected
                        assert standard.report["profile"] == "Native admitted profile"
                        assert music.report["profile"] == "Native admitted profile (New (X) chosen)"
                        assert music.report["package"] == "/kui/apps/games/" + compat
                        assert music.report["reader"] == "Standard" and music.report["cd music"] == "on"
                        payload = (INSTALLED / compat).read_bytes()[64:]
                        assert music.payload[:0x1000] == payload[:0x1000] and music.payload[0x2000:] == payload[0x2000:]
                    else:
                        assert not music.changed and not standard.changed and not music.writes
                    outcome = "prepared with " + compat if music.prepared else music.refusal
                    if label == "checked adapters absent":
                        assert music.refusal == ADAPTER_ABSENT
                    elif label.endswith("SCIF"):
                        assert music.refusal == UNSUPPORTED_CDDA
                    else:
                        assert music.prepared, (title, label, music.stdout[-4000:])
                    row(f"{title} {label}, Virtual VMU {vmu.capitalize()}: 0x800 and 0x801", music,
                        outcome=outcome, same_as_0x800=True, cd_music_reader_opened=False,
                        executable_sector_reads={"0x800": reads[0], "0x801": reads[1]})

            # Direct start (docs/cdda-f2-handover-spec.md, 5.6 check 2): the disc has a second root file,
            # GAME.BIN, and the test its own row for that authored launcher and game pair. direct_cards is
            # K-UI's launcher with the switch at 1; cards, the same code with it at 0 (today's).
            game = bytes((n * 89 + (n >> 9) * 7 + 31) & 255 for n in range(6001))
            direct_fixtures = {}

            def direct_fixture(name, **options):
                if name not in direct_fixtures:
                    path = work / f"fixture-direct-{name}"
                    direct_fixtures[name] = (path, make_direct_disc(path, game, **options))
                return direct_fixtures[name]

            both = [(CDDA_PATH, host["module"]), (DUAL_PATH, host["module"])]
            direct_disc, made = direct_fixture("pair")
            launcher_crc = zlib.crc32(made["launcher"])
            first = made["first"]

            # On, New (X), Virtual VMU Off: the game file is the program read, checked and named.
            [started] = direct_cards.launches(direct_disc, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            assert started.prepared and not started.refusal and DIRECT_LINE in started.log, started.stdout[-4000:]
            assert started.log.index(TAKES) < started.log.index(DIRECT_LINE) < started.log.index(module_line)
            assert started.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
            payload_accounting(module, started)
            assert started.map["boot_lba"] == 45000 + first and started.map["boot_bytes"] == len(game)
            assert started.map["boot_crc"] == zlib.crc32(game) and started.map["ip_crc"] == made["ip_crc"]
            assert started.map["reader"] == NEW_X
            assert (started.report["bootfile"], started.report["source executable bytes"],
                    started.report["source executable crc32"]) == (DIRECT_TARGET, str(len(game)), f"{zlib.crc32(game):08X}")
            assert started.report["ip crc32"] == f"{made['ip_crc']:08X}"
            assert started.route["builds"] == 1 and started.route["source-passes"] == 1
            assert started.route["direct-candidates"] >= 1 and started.route["short-candidates"] == 0
            # The launcher is hashed once (step 1); the game once, by the launch check's read.
            assert exec_reads(started, 4096) == [1] and exec_reads(started, len(game), first) == [1]
            row("DIRECT START 0x801 Virtual VMU Off: the game file is the boot program", started,
                logged=DIRECT_LINE, map_boot_bytes=started.map["boot_bytes"], report_bootfile=DIRECT_TARGET,
                executable_sector_reads={"launcher": [1], "game": [1]})

            def same_as_today(new, old):
                """The switch at 1 against 0: the same result, log, reads and staged bytes."""
                assert (new.prepared, new.refusal, new.writes > 0) == (old.prepared, old.refusal, old.writes > 0)
                assert new.log == old.log and new.reads == old.reads, (new.log, old.log)
                assert new.payload == old.payload and new.map == old.map and new.map_tracks == old.map_tracks
                assert {path for _, path in new.opens} == {path for _, path in old.opens}
                assert DIRECT_LINE not in new.log and DIRECT_NOT_REVIEWED not in new.log

            # Virtual VMU On, a game it is not tested with: started directly too, with Off's bytes and map.
            [on], [vmu_off] = (direct_cards.launches(direct_disc, "cdda-reader", vmu, both, [("ready", "whole", CDDA | NEW_X)])
                               for vmu in ("on", "off"))
            assert on.prepared and DIRECT_LINE in on.log and on.route["direct-candidates"] >= 1
            assert on.payload == vmu_off.payload and on.map == vmu_off.map and on.report == vmu_off.report
            row("DIRECT START Virtual VMU On, a game it is not tested with: as Off", on)

            # CD music Off, and Background loading other than New (X): today's reads and
            # result; the candidate is not asked, so the boot file is not hashed.
            for label, vmu, reader in (("CD music Off, New (X)", "off", NEW_X),
                                       ("Background loading Legacy (Y)", "off", CDDA | LEGACY_Y),
                                       ("Background loading Off (Standard)", "off", CDDA)):
                [new] = direct_cards.launches(direct_disc, "cdda-reader", vmu, both, [("ready", "whole", reader)])
                [old] = cards.launches(direct_disc, "cdda-reader", vmu, both, [("ready", "whole", reader)])
                same_as_today(new, old)
                assert new.route["direct-candidates"] == 0
                if new.prepared:
                    assert new.map["boot_bytes"] == 4096 and new.map["boot_lba"] == 45000 + 21
                row(f"DIRECT START not allowed: {label}", new, same_as_switch_0=True,
                    outcome="prepared with the launcher" if new.prepared else (new.refusal or "early refusal"))

            # The switch at 0: the launcher starts, as today.
            [off_switch] = cards.launches(direct_disc, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            assert off_switch.prepared and DIRECT_LINE not in off_switch.log and DIRECT_NOT_REVIEWED not in off_switch.log
            assert off_switch.map["boot_bytes"] == 4096 and off_switch.map["boot_crc"] == launcher_crc
            assert off_switch.map["boot_lba"] == 45000 + 21 and off_switch.report["bootfile"] == "1ST_READ.BIN"
            assert exec_reads(off_switch, 4096) == [1] and exec_reads(off_switch, len(game), first) == [0]
            row("DIRECT START switch 0: the launcher starts as today", off_switch, map_boot_bytes=4096)

            # A boot file with one changed byte, and other boot sectors: the launcher starts as today, with
            # step 2's line; the only other difference is the one more read of the boot file.
            for name, options in (("launcher", dict(launcher_change=True)), ("boot sectors", dict(ip_change=True))):
                changed, _ = direct_fixture(name, **options)
                [new] = direct_cards.launches(changed, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
                [old] = cards.launches(changed, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
                assert new.prepared and old.prepared and DIRECT_NOT_REVIEWED in new.log and DIRECT_LINE not in new.log
                assert [line for line in new.log if line != DIRECT_NOT_REVIEWED] == old.log
                assert new.payload == old.payload and new.map == old.map and new.map["boot_bytes"] == 4096
                assert exec_reads(new, 4096) == [2] and exec_reads(old, 4096) == [1]
                assert exec_reads(new, len(game), first) == [0]
                row(f"DIRECT START {name} not the row's: the launcher starts", new, logged=DIRECT_NOT_REVIEWED,
                    staged_equal_to_switch_0=True, launcher_sector_reads={"switch 1": [2], "switch 0": [1]})

            # The game file absent, or of another size: text B, the card byte for byte.
            for name, options in (("absent", dict(entry=False)), ("larger", dict(entry_bytes=len(game) + 2048)),
                                  ("smaller", dict(entry_bytes=len(game) - 1))):
                missing, _ = direct_fixture(name, **options)
                [refusal] = direct_cards.launches(missing, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
                refused(refusal, DIRECT_B)
                assert not refusal.route["builds"] and exec_reads(refusal, 4096) == [1]
                assert any(line.startswith("CD music: " + DIRECT_TARGET) for line in refusal.log), refusal.log
                row(f"DIRECT START game file {name}: text B", refusal)

            # The game file with one changed byte: text B after the launch check's read; nothing starts.
            # The launch check may store its record for that other program.
            other, _ = direct_fixture("game", game_change=True)
            [refusal] = direct_cards.launches(other, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            assert not refusal.prepared and refusal.refusal == DIRECT_B and refusal.said() == DIRECT_B
            assert not refusal.payload and not refusal.reports
            assert refusal.route["builds"] == 1 and exec_reads(refusal, len(game), first) == [1]
            assert all(path.startswith("0:/KUI/GMCACHE/") for mode, path in refusal.opens if mode == "write")
            assert f"CD music: {DIRECT_TARGET} is not the reviewed program" in refusal.log
            row("DIRECT START game file with one changed byte: text B after the launch check", refusal,
                gmcache_writes=len([1 for mode, _ in refusal.opens if mode == "write"]))

            # RAM patches on. The spec expects text A (step 3). Today's earlier rule refuses RAM patches with
            # CD music On before any disc read, so step 3 is not reached: the result is that rule's, the same
            # with the switch at 0.
            patched_env = {**ENV, "CDDA_ROUTE_RAM_PATCH": "1"}
            [new] = direct_cards.launches(direct_disc, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)],
                                          env=patched_env)
            [old] = cards.launches(direct_disc, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)],
                                   env=patched_env)
            same_as_today(new, old)
            assert not new.prepared and RAM_PATCHES_CDDA in new.log and new.refusal == "" and not new.opens
            assert new.route["direct-candidates"] == 0 and DIRECT_A not in new.log
            row("DIRECT START RAM patches on: refused by today's earlier rule (text A not reached)", new,
                logged=RAM_PATCHES_CDDA, spec_expected="text A")

            # A disc that is no candidate: exactly today's card reads.
            [new] = direct_cards.launches(ordinary, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            [old] = cards.launches(ordinary, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            same_as_today(new, old)
            assert new.prepared and new.route["direct-candidates"] >= 1
            row("DIRECT START no candidate: today's reads", new, same_as_switch_0=True)
            for path, _ in direct_fixtures.values():
                shutil.rmtree(path)

            # Short start (docs/cdda-4-wheel-thunder-study.md, section 5, check 4): a boot file of 15 sectors
            # whose last 9,000 bytes, a boot sector's copy, the game never uses. direct_cards has the switch
            # at 1; cards at 0.
            program = bytes((n * 73 + (n >> 8) * 11 + 5) & 255 for n in range(21000))
            tail = b"SEGA SEGAKATANA " + bytes((n * 31 + 7) & 255 for n in range(9000 - 16))
            short_line = f"CD music: this disc's program starts without its unused last {len(tail)} bytes"
            used, every = (len(program) + 2047) // 2048, (len(program) + len(tail) + 2047) // 2048
            short_fixtures = []

            def short_launches(name, reader=CDDA | NEW_X, **options):
                path = work / f"fixture-short-{name}"
                if path not in short_fixtures:
                    make_short_disc(path, program, tail, **options)
                    short_fixtures.append(path)
                return [each.launches(path, "cdda-reader", "off", both, [("ready", "whole", reader)])[0]
                        for each in (direct_cards, cards)]

            # The row fits; and a changed byte in the unused end, which nobody reads: the program alone is
            # read once, checked, mapped and named, from the same sector. Without the switch: refused.
            for name, options in (("fits", {}), ("tail", dict(change="tail"))):
                new, old = short_launches(name, **options)
                assert new.prepared and not new.refusal and new.log.count(short_line) == 1, new.stdout[-4000:]
                payload_accounting(module, new)
                assert new.map["boot_bytes"] == len(program) and new.map["boot_lba"] == 45000 + 21
                assert new.map["boot_crc"] == zlib.crc32(program)
                assert (new.report["source executable bytes"], new.report["source executable crc32"]) == (
                    str(len(program)), f"{zlib.crc32(program):08X}")
                assert new.route["builds"] == 1 and new.route["source-passes"] == 1
                assert [new.reads.get(21 + n, 0) for n in range(every)] == [1] * used + [0] * (every - used)
                assert not old.prepared and not old.changed and short_line not in old.log
                assert any("executable extent not proved" in line for line in old.log), old.log
                row(f"SHORT START {name}: the program without its unused end", new, logged=short_line,
                    map_boot_bytes=new.map["boot_bytes"], switch_0=old.refusal)

            # One changed byte of the program: refused after the launch check's read; nothing starts.
            new, _ = short_launches("program", change="program")
            assert not new.prepared and new.refusal == DIRECT_B and new.said() == DIRECT_B
            assert not new.payload and not new.reports and new.route["builds"] == 1
            assert "CD music: the shortened program is not the reviewed one" in new.log
            assert all(path.startswith("0:/KUI/GMCACHE/") for mode, path in new.opens if mode == "write")
            row("SHORT START program with one changed byte: refused after the launch check", new)

            # Other boot sectors, no row, CD music Off, the usual disc: exactly as without the switch.
            for name, reader, asked, options in (
                    ("boot sectors", CDDA | NEW_X, True, dict(change="boot sectors")),
                    ("none", CDDA | NEW_X, True, dict(row=False)), ("fits", NEW_X, False, {})):
                new, old = short_launches(name, reader, **options)
                same_as_today(new, old)
                assert not new.prepared and short_line not in new.log and bool(new.route["short-candidates"]) == asked
                row(f"SHORT START not applied: {name}, reader {reader:#x}", new, same_as_switch_0=True)
            [new] = direct_cards.launches(ordinary, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            [old] = cards.launches(ordinary, "cdda-reader", "off", both, [("ready", "whole", CDDA | NEW_X)])
            same_as_today(new, old)
            assert new.prepared and new.route["short-candidates"] >= 1
            row("SHORT START no row: today's reads", new, same_as_switch_0=True)
            for path in short_fixtures:
                shutil.rmtree(path)

            # The owner's layouts bind the exact adapter; without its file, the checked one.
            large = large_card(work, kind, 1536)
            for title, size, crc, compat in (TOY, MDK2):
                layout = layouts[title]
                game = work / f"fixture-{title}-exact-{kind}"
                _, boot_first = make_exact_disc(game, layout, toy_exe if title == TOY[0] else mdk2_exe)
                keeps = f"CD music: this executable keeps its {title} adapter"
                for label, installs, package in (
                        ("exact adapter installed", all_adapters, layout["exact"]),
                        ("exact adapter absent", [(GAMES + name, INSTALLED / name) for name in COMPAT], compat)):
                    standard, music = cards.launches(game, "cdda-reader", "off", [(CDDA_PATH, host["module"])] + installs,
                                                     [("ready", "whole", CDDA), ("ready", "whole", CDDA | NEW_X)], clean=large)
                    assert standard.prepared and music.prepared, (title, label, standard.stdout[-5000:])
                    if title == TOY[0]:
                        us_toy_reader(standard, music, size, crc, package, boot_first)
                        assert music.map["tracks"] == len(layout["starts"])
                        assert [(start, end) for _, start, end, _, _ in music.map_tracks] == list(zip(layout["starts"], layout["ends"]))
                        row(f"{title} owner's layout, {label}: 0x801 takes the CD music reader", music,
                            outcome="prepared with retail-native-cdda.kui", same_as_0x800=False,
                            cd_music_reader_opened=True)
                        continue
                    assert keeps in music.log and [line for line in music.log if line != keeps] == standard.log
                    assert music.payload == standard.payload and music.map == standard.map and music.map_tracks == standard.map_tracks
                    assert music.staged == standard.staged and music.staged["build"] == adapters[package][0]
                    assert music.report["package"] == standard.report["package"] == "/kui/apps/games/" + package
                    assert music.report["profile"] == "Native admitted profile (New (X) chosen)"
                    assert standard.report["profile"] == "Native admitted profile"
                    binding = layout["known"] if package == layout["exact"] else "experimental " + layout["known"][11:]
                    assert f"CDDA launch: {binding} binding; executable SHA, driver and hook guards remain mandatory" in music.log
                    fell_back = "CD music: exact module absent; selecting Experimental checked native adapter" in music.log
                    assert fell_back == (package == compat)
                    assert music.opened(GAMES + package) == 1 and not music.opened(CDDA_PATH)
                    assert music.map["tracks"] == len(layout["starts"]) and music.map["boot_crc"] == crc
                    assert [(start, end) for _, start, end, _, _ in music.map_tracks] == list(zip(layout["starts"], layout["ends"]))
                    reads = (exec_reads(standard, size, boot_first), exec_reads(music, size, boot_first))
                    assert reads == ([1], [1]), reads
                    assert not music.route["builds"] and music.timing is None is standard.timing
                    row(f"{title} owner's layout, {label}: 0x800 and 0x801", music, outcome="prepared with " + package,
                        fell_back=fell_back, same_as_0x800=True, cd_music_reader_opened=False,
                        executable_sector_reads={"0x800": reads[0], "0x801": reads[1]})
                shutil.rmtree(game)
            large.unlink()
    return dict(schema="kui.gui.native-cdda-route.v1", result="PASS", cases=rows,
                module=dict(source=str(module_file) if module_file else "synthetic", build=build_id,
                            payload_crc32=f"{module_crc:08X}", payload_bytes=module_bytes,
                            sha256=hashlib.sha256(module).hexdigest()),
                cart_module=dict(source=str(cart_file) if cart_file else "synthetic", build=cart_build,
                                 payload_crc32=f"{cart_crc:08X}", payload_bytes=cart_bytes,
                                 sha256=hashlib.sha256(cart).hexdigest()),
                adapters={name: dict(build=value[0], payload_crc32=f"{value[1]:08X}", payload_bytes=value[2],
                                     sha256=hashlib.sha256((INSTALLED / name).read_bytes()).hexdigest())
                          for name, value in adapters.items()},
                sdk_check="authored answer after the actual check refuses each synthetic executable; "
                          "the launcher, FatFs, module admission, maps and messages are the production code",
                exact_layouts="the owner's Toy Commander (raw) and MDK2 layouts are rebuilt as sparse track files "
                              "from src/core/games_cdda_profile.h, with the IP and GDI CRC32s forged to the owner's; "
                              "only the IP, volume descriptor, root directory and executable sectors hold data",
                not_covered=["Toy Commander's cooked layout (cdda-toy-cooked.kui and its cdda-native-toy-cooked.kui "
                             "fallback): the raw layouts take the same branch", "any console, game or music behavior"] +
                            (["R9: this module admits the tail-call proof (KUIHAP01), so no authored answer is "
                              "too old for it"] if tail_admitted else []))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--module", type=Path, help="the actual packaged CD music reader (retail-native-cdda.kui)")
    parser.add_argument("--cart-module", type=Path,
                        help="the actual packaged CART lease reader (retail-native-cdda-cart.kui)")
    args = parser.parse_args()
    report = audit(args.module.resolve() if args.module else None,
                   args.cart_module.resolve() if args.cart_module else None)
    print(json.dumps(report, indent=2))
    print(f"PASS CD music reader routes: {len(report['cases'])} cases on FAT32 and exFAT; "
          "0x801 stages CD music Off's bytes; MDK2, and Toy Commander with Virtual VMU On, keep 0x800's "
          "adapter route; the US Toy Commander with Virtual VMU Off takes the CD music reader; "
          "each refusal names its setting and leaves the card unchanged")
