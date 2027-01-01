#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A reviewed pack disc's launch (docs/pack-quake3-background-spec.md, 7.3).

The actual Games launcher (src/apps/games_retail.c) prepares launches on FAT32
and exFAT card images, in the harness of tests/test_games_native_cdda_route.py.
The disc is authored: a launcher, a transfer file of 8,436 bytes that begins
with the known two instructions, and a row that names them (pack.row), by
wrapping the row lookup. The standalone New reader is the delivered one.
Host decisions only: no console and no game.
"""
import hashlib
import shutil
import struct
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
import make_pack_hook_stub as stub_tool
from pack_hook_model import parameters
from test_games_native_cdda_route import (
    CDDA, CDDA_PATH, DUAL_PATH, INSTALLED, LEGACY_Y, NEW_X, STANDALONE_PATH, STANDALONE_USED, Launch, build, exec_reads,
    identity, make_disc, refused, run, sparse_copy, synthetic_cdda_module)

PHYSICAL_PATH = "0:/KUI/apps/games/retail-physical.kui"
MODULE = INSTALLED / "retail-native-standalone.kui"
TRANSFER_BYTES, CODE_BYTES, FIRST = 8436, 244, 30   # GINXFER.BIN starts at sector 30 of track 3
PROGRAMS = ((0x8CF70000, 174, 0x8C04DEF8, 0x8C04DF84, 0x8C04E0EC, 0x8C041C54, 0x238D4),
            (0x8CE80000, 643, 0x8C128054, 0x8C1280E0, 0x8C128248, 0x8C11F704, 0x10DFF8))
NOT_REVIEWED = "Pack disc: this launcher is not the reviewed one; it starts as any game"
USED = "New reader: this disc starts 2 more programs; using standalone New without virtual VMU"
NO_MODULE = ("This disc starts more programs after its launcher."
             " Install the standalone New reader, or set Background loading Off")
HOOK_FILE, HOOK_OFF = (f"0:/KUI/apps/games/pack-hook-{name}" for name in ("session.bin", "off.txt"))
TESTED = ("T1211N", "V1.000", "U")                  # a game Virtual VMU is tested with


def make_pack_disc(folder, change=None, pressing=None, row=True):
    """make_disc's fixture with GINXFER.BIN in the root directory, and pack.row for it as made. change
    then alters one byte of the launcher, of the boot sectors or of the transfer file, or its directory
    record."""
    from games_fixture import record, RAW, DATA, SESSION
    make_disc(folder, pressing=pressing)
    track = folder / "track03.bin"
    raw = bytearray(track.read_bytes())
    at = lambda lba, offset=0: lba * RAW + 16 + offset
    transfer = bytes((n * 37 + (n >> 8) * 11 + 5) & 255 for n in range(8192))
    transfer += b"\x00\xb0\x09\x00" + bytes((n * 29 + 3) & 255 for n in range(4, CODE_BYTES))
    assert len(transfer) == TRANSFER_BYTES
    for n in range(0, len(transfer), DATA):
        chunk = transfer[n:n + DATA]
        raw[at(FIRST + n // DATA):at(FIRST + n // DATA) + len(chunk)] = chunk
    ip = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in range(16))
    launcher = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in (21, 22))
    entry = record(b"GINXFER.BIN;1", SESSION + FIRST, TRANSFER_BYTES)
    assert not any(raw[at(20, 116):at(20, 116 + len(entry))])
    raw[at(20, 116):at(20, 116 + len(entry))] = entry
    if change:
        raw[{"launcher": at(21, 1000), "boot sectors": at(3, 77), "transfer": at(FIRST + 4, 200),
             "transfer size": at(20, 116 + 10), "transfer name": at(20, 116 + 33)}[change]] ^= 1
        if change == "transfer size":
            raw[at(20, 116 + 17)] ^= 1                  # the record's other byte order
    track.write_bytes(bytes(raw))
    if row:
        product, version, region = pressing or ("KUI-TEST", "V1.000", "JUE")
        (folder / "pack.row").write_text(
            f"{product} {version} {region} {zlib.crc32(ip):08x} {len(launcher)} {hashlib.sha256(launcher).hexdigest()} "
            f"{TRANSFER_BYTES} {hashlib.sha256(transfer).hexdigest()} {len(PROGRAMS)}\n" +
            "".join(" ".join(f"{word:x}" for word in program) + "\n" for program in PROGRAMS), encoding="ascii")
    return folder


class Cards:
    """One seeded card for each launch, kept so that it can be read afterwards."""

    def __init__(self, binary, work, kind, clean):
        self.binary, self.work, self.kind, self.clean, self.count = binary, work, kind, clean, 0

    def launch(self, fixture, installs, flags=NEW_X, vmu="off", answer="ready", again=False, case="cdda-reader"):
        """again: the second launch on the same card."""
        self.count += 1
        card, out = self.work / f"{self.kind}-{self.count}.img", self.work / f"{self.kind}-{self.count}"
        sparse_copy(self.clean, card)
        run([self.binary, card, fixture, "seed", case, vmu, *(f"{path}={host or ''}" for path, host in installs)])
        if again:
            first = self.work / f"{self.kind}-{self.count}-first"
            first.mkdir()
            run([self.binary, card, fixture, "check", "cdda-reader", answer, "whole", f"{flags:x}", first])
        out.mkdir()
        before = card.read_bytes()
        ran = run([self.binary, card, fixture, "check", case, answer, "whole", f"{flags:x}", out])
        after = card.read_bytes()
        card.unlink()
        launch = Launch(ran.stdout, out, before != after)
        launch.card_before, launch.card = before, after
        return launch


def track_bytes(launch, number):
    """A track's file as the launched map places it on the card."""
    wire = launch.payload[0x1000:0x2000]
    tracks, slots = launch.map["tracks"], []
    for index in range(tracks + launch.map["extents"]):
        slots.append(struct.unpack_from("<3I", wire, 320 + 12 * index))
    first = tracks + sum(row[4] for row in launch.map_tracks[:number - 1])
    data = bytearray()
    for block, card, blocks in slots[first:first + launch.map_tracks[number - 1][4]]:
        assert block == len(data) // 512
        data += launch.card[card * 512:(card + blocks) * 512]
    return bytes(data)


def check_hook(launch, plain, disc):
    """The fifth sector of the transfer file reads as the prepared one, every other byte of the track as in
    the image; the image's files on the card are unchanged."""
    original = (disc / "track03.bin").read_bytes()
    at = (FIRST + 4) * 2352 + 16
    code = original[at:at + CODE_BYTES]
    stub = stub_tool.committed()
    prepared = b"\x7e\xa0" + code[2:] + bytes(12) + stub[:4] + parameters([row + (0,) for row in PROGRAMS]) + stub[148:]
    expected = original[:at] + prepared.ljust(2048, b"\0") + original[at + 2048:]
    assert track_bytes(launch, 3)[:len(original)] == expected
    assert launch.map["extents"] == plain.map["extents"] + 2
    for number, name in ((1, "track01.bin"), (2, "music track02.raw"), (4, "music track04.raw")):
        assert track_bytes(launch, number)[:(disc / name).stat().st_size] == (disc / name).read_bytes()
    # The map without the hook still finds the image on the card the hooked launch left.
    launch, kept = plain, launch
    before, launch.card = launch.card, kept.card
    assert track_bytes(launch, 3)[:len(original)] == original
    launch.card = before


def same(launch, other, but=()):
    """The same launch to the byte, and the same log but for these lines."""
    assert (launch.prepared, launch.refusal, launch.writes) == (other.prepared, other.refusal, other.writes)
    assert launch.payload == other.payload
    differ = {key for key in other.route if launch.route[key] != other.route[key]}
    # The launcher's own hash is one read more; the harness counts it in its first phase.
    assert differ <= ({"ip-reads"} if but else set()), (launch.route, other.route)
    assert [line for line in launch.log if line not in but] == other.log, (launch.log, other.log)
    assert all(launch.log.count(line) == 1 for line in but)
    assert launch.report == other.report


def audit():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    cases = []
    with tempfile.TemporaryDirectory(prefix="kui-pack-route-") as folder:
        work = Path(folder)
        binary = build(work, pack=True)
        formatter = private_formatter(work)
        build_id, module_crc, module_bytes = identity(MODULE.read_bytes())
        combined, damaged = work / "combined.kui", work / "damaged.kui"
        combined.write_bytes(synthetic_cdda_module())
        damaged.write_bytes(MODULE.read_bytes()[:-1] + b"\x00")
        both = [(DUAL_PATH, combined)]                  # the combined New reader, as on every card
        one_byte = work / "off.txt"
        one_byte.write_bytes(b"x")
        standalone = both + [(STANDALONE_PATH, MODULE)]
        everything = standalone + [(CDDA_PATH, combined), (PHYSICAL_PATH, INSTALLED / "retail-physical.kui")]
        disc = make_pack_disc(work / "disc")
        # The same files without the row: what K-UI did before this work.
        plain = make_pack_disc(work / "disc-plain", row=False)
        for kind in ("fat32", "exfat"):
            volume, clean = work / f"{kind}.volume", work / f"{kind}.clean"
            run([formatter, kind, volume])
            partition_image(volume, clean, kind)
            cards = Cards(binary, work, kind, clean)

            def done(name):
                cases.append((kind, name))

            # The row's disc: the delivered standalone New reader, with no check for the combined one.
            hooked = cards.launch(disc, standalone)
            assert hooked.prepared and not hooked.refusal, hooked.stdout[-4000:]
            assert hooked.staged == dict(build=build_id, crc32=module_crc, payload=module_bytes)
            assert hooked.descriptors.groups() == ("0", "0", "1") and hooked.opened(STANDALONE_PATH) == 1
            assert USED in hooked.log and STANDALONE_USED not in hooked.log
            assert hooked.route["builds"] == 0 and hooked.route["family"] == 0 and hooked.route["source-passes"] == 0
            assert exec_reads(hooked, 4096) == [2]                  # the launcher's hash, then its CRC32
            assert hooked.map["reader"] == NEW_X and hooked.map["flags"] == 4 and hooked.map["boot_bytes"] == 4096
            assert hooked.report["package"] == "/kui/apps/games/retail-native-standalone.kui"
            assert hooked.timing["source_module_build"] == build_id
            assert not any("GMCACHE" in path for mode, path in hooked.opens if mode == "write")
            assert hooked.report["reader"] == "New (X), hook on: 2 programs"
            assert [path for mode, path in hooked.opens if mode == "write" and "hook" in path] == [HOOK_FILE]
            said = [line for line in hooked.log if line.startswith("Pack hook: ")]
            assert said[:2] == ["Pack hook: KUI-TEST V1.000 JUE, 2 programs",
                                f"Pack hook: GINXFER.BIN at LBA {45000 + FIRST}, 8436 bytes"] and len(said) == 4, said
            assert said[2].startswith("Pack hook: file of 5 blocks at card block ") and said[2].endswith(
                "; map slots 10, were 8 of 128") and said[3].startswith("Pack hook: applied in "), said
            off = cards.launch(disc, standalone + [(HOOK_OFF, one_byte)])
            assert off.prepared and off.staged == hooked.staged and off.map["extents"] == 4
            assert off.report["reader"] == "New (X), hook off: pack-hook-off.txt" and not any("hook-s" in p for _, p in off.opens)
            check_hook(hooked, off, disc)
            done("the row's disc")
            done("pack-hook-off.txt")
            again = cards.launch(disc, standalone, again=True)
            assert again.report["reader"] == hooked.report["reader"]
            check_hook(again, off, disc)
            done("the same disc again, with the last hook file there")
            # The hook file cannot be written, or reads back wrong: no hook.
            for case in ("full", "spoil"):
                failed = cards.launch(disc, standalone, case="cdda-reader-hook-" + case)
                assert failed.prepared and failed.map == off.map and failed.map_tracks == off.map_tracks, case
                assert failed.report["reader"] == "New (X), hook off: cannot write the hook file", failed.report["reader"]
                done(f"the hook file: {case}")
            # Not the known transfer file: the standalone reader, no hook, and why.
            for change in ("transfer", "transfer size", "transfer name"):
                other = cards.launch(make_pack_disc(work / f"{kind}-{change}", change=change), standalone)
                assert other.prepared and other.staged == hooked.staged and other.map["extents"] == 4, change
                assert other.report["reader"] == "New (X), hook off: unknown transfer file", other.report["reader"]
                assert not other.opened(HOOK_FILE)
                done(f"another {change}")
            # Virtual VMU On with a game it is not tested with counts as Off.
            untested = cards.launch(disc, standalone, vmu="on")
            check_hook(untested, off, disc)
            assert untested.report == hooked.report
            done("Virtual VMU On, a game it is not tested with")

            # No standalone reader on the card, or one that is damaged: refused, nothing written.
            absent = cards.launch(disc, both + [(STANDALONE_PATH, None)])
            refused(absent, NO_MODULE)
            done("no standalone module")
            bad = cards.launch(disc, both + [(STANDALONE_PATH, damaged)])
            refused(bad, "standalone New module unreadable or capability missing; reinstall it")
            done("a damaged standalone module")

            # As before this work, to the byte: the same files with and without the row.
            for change in ("launcher", "boot sectors"):
                changed = make_pack_disc(work / f"{kind}-{change}", change=change)
                other = make_pack_disc(work / f"{kind}-{change}-plain", change=change, row=False)
                for answer in ("ready", "small"):
                    with_row = cards.launch(changed, everything, answer=answer)
                    same(with_row, cards.launch(other, everything, answer=answer), but=(NOT_REVIEWED,))
                    assert with_row.prepared == (answer == "ready") and USED not in with_row.log
                done(f"one byte of the {change} changed")
            for name, flags in (("Background loading Off", 0), ("CD music On", CDDA | NEW_X), ("Legacy (Y)", LEGACY_Y)):
                with_row = cards.launch(disc, everything, flags=flags)
                same(with_row, cards.launch(plain, everything, flags=flags))
                assert with_row.prepared and with_row.staged["build"] != build_id, (name, with_row.refusal, with_row.log[-3:])
                done(name)
            tested = make_pack_disc(work / f"{kind}-tested", pressing=TESTED)
            other = make_pack_disc(work / f"{kind}-tested-plain", pressing=TESTED, row=False)
            with_row = cards.launch(tested, everything, vmu="on", answer="small")
            same(with_row, cards.launch(other, everything, vmu="on", answer="small"))
            assert not with_row.prepared and "Virtual VMU Off" in with_row.refusal
            assert cards.launch(tested, everything).staged["build"] == build_id
            done("Virtual VMU On, a game it is tested with")
    return cases


if __name__ == "__main__":
    found = audit()
    print(f"PASS pack disc routes: {len(found)} cases on FAT32 and exFAT")
