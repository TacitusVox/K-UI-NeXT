#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI chooses the pack reader for a listed disc (docs/pack-auto-route-spec.md, 6).

The actual Games launcher (src/apps/games_retail.c) prepares launches on FAT32
and exFAT card images, in the harness of tests/test_games_pack_route.py. The
discs are authored, with a listed disc's product number; the pack reader is
the file that is delivered. Host decisions only: no console and no game.
"""
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
from test_games_native_cdda_route import (
    CDDA, CDDA_PATH, DUAL_PATH, INSTALLED, LEGACY_Y, NEW_X, STANDALONE_PATH, build, identity, make_disc, refused, run,
    synthetic_cdda_module)
from test_games_pack_route import HOOK_FILE, PHYSICAL_PATH, Cards, make_pack_disc

PACK_PATH = "0:/KUI/apps/games/retail-native-foreground.kui"
SMASH_PATH = "0:/KUI/apps/games/retail-smash-menu.kui"
MODULE = ROOT / "docs/evidence/pack-auto-route/retail-native-foreground-9e2427c951f6.kui"
TAKEN = "Pack disc: its first program starts others; taking the pack reader"
NOT_ASKED = "Pack disc: Background loading and CD music do not apply to it"
ABSENT = "Pack disc: no retail-native-foreground.kui on this card; starts as before"
SMASH = ("MK-51146", "V1.002", "U")
SMASH_TAKEN = "Pack disc: Smash Pack takes its own reader, whatever the settings say"
SMASH_REFUSED = "Smash Pack runs on its own reader, which needs the virtual card. Set Virtual VMU On"
DREAMON, QUAKE, ORDINARY = ("8320011 50", "V1.000", "E"), ("MK-51061", "V0.800", "U"), ("T1203N", "V1.000", "U")
SETTINGS = (("Off", 0), ("New (X)", NEW_X), ("Legacy (Y)", LEGACY_Y), ("CD music, Off", CDDA), ("CD music, New (X)", CDDA | NEW_X))


def audit():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    cases = []
    with tempfile.TemporaryDirectory(prefix="kui-pack-auto-") as folder:
        work = Path(folder)
        binary = build(work, pack=True)
        formatter = private_formatter(work)
        build_id, module_crc, module_bytes = identity(MODULE.read_bytes())
        assert build_id == "9e2427c951f6"
        combined = work / "combined.kui"
        combined.write_bytes(synthetic_cdda_module())
        before = [(DUAL_PATH, combined), (STANDALONE_PATH, INSTALLED / "retail-native-standalone.kui"),
                  (CDDA_PATH, combined), (PHYSICAL_PATH, INSTALLED / "retail-physical.kui")]
        everything = before + [(PACK_PATH, MODULE)]
        menu = work / "menu"
        make_disc(menu, pressing=DREAMON)
        game = work / "game"
        make_disc(game, pressing=ORDINARY)
        quake = make_pack_disc(work / "quake", pressing=QUAKE)
        # Its numbers and its size, not its menu: the loader's own check of the
        # menu then turns the disc away, with every setting alike.
        smash = work / "smash"
        make_disc(smash, executable=bytes((n * 7 + 1) & 255 for n in range(212324)), data_sectors=160, pressing=SMASH)
        loader = [(SMASH_PATH, INSTALLED / "retail-smash-menu.kui")]
        for kind in ("fat32", "exfat"):
            volume, clean = work / f"{kind}.volume", work / f"{kind}.clean"
            run([formatter, kind, volume])
            partition_image(volume, clean, kind)
            cards = Cards(binary, work, kind, clean)
            pack = dict(build=build_id, crc32=module_crc, payload=module_bytes)
            first = None
            for name, flags in SETTINGS:
                for vmu in ("off", "on"):
                    got = cards.launch(menu, everything, flags=flags, vmu=vmu)
                    assert got.prepared and not got.refusal, (name, got.refusal, got.log[-4:])
                    assert got.staged == pack and got.log.count(TAKEN) == 1 and got.opened(PACK_PATH) == 1
                    assert got.log.count(NOT_ASKED) == (flags != 0)
                    assert not any(got.opened(path) for path in (DUAL_PATH, STANDALONE_PATH, CDDA_PATH, PHYSICAL_PATH))
                    assert got.report["reader"] == "Pack reader (chosen by K-UI)" and got.report["cd music"] == "off"
                    assert got.report["package"] == "/kui/apps/games/retail-native-foreground.kui"
                    assert got.map["reader"] == 0
                    assert first is None or got.payload == first    # the same launch for every setting
                    first = got.payload
                    cases.append((kind, f"a menu disc, {name}, Virtual VMU {vmu}"))
            # Without the file: the reader K-UI chose before this work.
            for name, flags in SETTINGS[:3] + SETTINGS[4:]:
                got = cards.launch(menu, before + [(PACK_PATH, None)], flags=flags)
                assert got.log.count(ABSENT) == 1 and TAKEN not in got.log and got.staged != pack
                plain = cards.launch(game, before + [(PACK_PATH, None)], flags=flags)
                assert (got.prepared, got.staged, got.report["reader"], got.report["package"]) == (
                    plain.prepared, plain.staged, plain.report["reader"], plain.report["package"]), name
                cases.append((kind, f"a menu disc without the file, {name}"))
            # A file there that is not the pack reader.
            bad = cards.launch(menu, before + [(PACK_PATH, INSTALLED / "retail-physical.kui")])
            assert not bad.prepared and "Recopy KUI/apps/games/retail-native-foreground.kui" in bad.refusal, bad.refusal
            cases.append((kind, "another reader under the pack reader's name"))
            # An ordinary game does not look for the file.
            for name, flags in SETTINGS[:3] + SETTINGS[4:]:
                got = cards.launch(game, everything, flags=flags)
                without = cards.launch(game, before, flags=flags)
                assert not any("Pack disc" in line for line in got.log) and not got.opened(PACK_PATH)
                assert (got.prepared, got.staged, got.log, got.report) == (
                    without.prepared, without.staged, without.log, without.report), name
                cases.append((kind, f"an ordinary game, {name}"))
            # Quake III (US) keeps the stand-alone New reader and its hook with New (X).
            got = cards.launch(quake, everything)
            assert got.report["reader"] == "New (X), hook on: 2 programs" and TAKEN not in got.log
            got = cards.launch(quake, everything, flags=0)
            assert got.staged == pack and not got.opened(HOOK_FILE)
            cases.append((kind, "Quake III (US), New (X) and Off"))
            # Smash Pack: the launch that Off chooses, and its words with Virtual VMU Off.
            off = cards.launch(smash, everything + loader, flags=0, vmu="on")
            assert off.opened(SMASH_PATH) and SMASH_TAKEN not in off.log
            for name, flags in SETTINGS[1:]:
                got = cards.launch(smash, everything + loader, flags=flags, vmu="on")
                assert got.log.count(SMASH_TAKEN) == 1 and got.opened(SMASH_PATH) == off.opened(SMASH_PATH), name
                assert (got.prepared, got.refusal, got.staged, got.payload, got.report) == (
                    off.prepared, off.refusal, off.staged, off.payload, off.report), name
            for name, flags in SETTINGS:
                got = cards.launch(smash, everything + loader, flags=flags)
                assert not got.prepared and got.refusal == SMASH_REFUSED and not got.opened(SMASH_PATH), (name, got.refusal)
            got = cards.launch(smash, everything + [(SMASH_PATH, None)], flags=0)
            assert got.refusal != SMASH_REFUSED
            cases.append((kind, "Smash Pack"))
    return cases


if __name__ == "__main__":
    found = audit()
    print(f"PASS the pack reader by itself: {len(found)} cases on FAT32 and exFAT")
