#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI chooses the reader of a listed pack disc (docs/pack-auto-route-spec.md).

The actual Games launcher (src/apps/games_retail.c) prepares launches on FAT32
and exFAT card images, in the harness of tests/test_games_pack_route.py. The
discs are authored, with a listed disc's product number; both readers are
the files that are delivered. Host decisions only: no console and no game.
"""
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
from test_games_native_cdda_route import (
    CDDA, CDDA_PATH, DUAL_PATH, INSTALLED, LEGACY_Y, NEW_X, STANDALONE_PATH, build, exec_reads, identity,
    make_disc, run, synthetic_cdda_module)
from test_games_pack_route import HOOK_FILE, PHYSICAL_PATH, Cards, make_pack_disc

PACK_PATH = "0:/KUI/apps/games/retail-native-foreground.kui"
SMASH_PATH = "0:/KUI/apps/games/retail-smash-menu.kui"
MODULE = ROOT / "docs/evidence/pack-auto-route/retail-native-foreground-9e2427c951f6.kui"
OWN_PATH = "0:/KUI/apps/games/retail-native-pack.kui"
OWN_MODULE = ROOT / "docs/evidence/pack-new/retail-native-pack-e721601c9dd6.kui"
NEW_MODULE = INSTALLED / "retail-native-standalone.kui"
NEW = "Pack disc: its first program starts others; taking the pack New reader"
PLAIN_NEW = "Pack disc: its first program starts others; taking the standalone New reader"
NEW_UNKNOWN = "Pack disc: the New reader does not know its first program"
NO_MUSIC = "Pack disc: CD music does not apply to it"
TAKEN = "Pack disc: its first program starts others; taking the pack reader"
NOT_ASKED = "Pack disc: Background loading and CD music do not apply to it"
LONG_NEW = "Pack disc: its first program starts others; taking the standalone New reader, for its 98 tracks"
LONG_AS_SET = "Pack disc: 98 tracks are more than the pack readers list; starts as set"
ABSENT = "Pack disc: no retail-native-foreground.kui on this card; starts as before"
SMASH_TAKEN = "Pack disc: Smash Pack takes its own reader, whatever the settings say"
NEW_READER, PACK_READER = "Background New (X) for a pack disc (chosen by K-UI)", "Pack reader (chosen by K-UI)"
OWN_CARD = "Smash Pack: its own save card, whatever the Virtual VMU setting says"
SMASH = ("MK-51146", "V1.002", "U")
DREAMON, GENERATOR = ("8320040 50", "V1.000", "E"), ("51034", "V1.000", "U")
QUAKE, ORDINARY = ("MK-51061", "V0.800", "U"), ("T1203N", "V1.000", "U")
# Games behind a launcher: listed ones, and ones whose settings stand.
BEHIND = (("T15111N", "V1.000", "U"), ("T40402N", "V1.000", "U"), ("MK-5106150", "V1.000", "E"), ("T7021D  72", "V1.000", "E"))
LAUNCHERS = (("T1206N", "V1.000", "U"), ("T7021D  05", "V1.000", "E"))
SETTINGS = (("Off", 0), ("New (X)", NEW_X), ("Legacy (Y)", LEGACY_Y), ("CD music, Off", CDDA), ("CD music, New (X)", CDDA | NEW_X))
NEW_SETTINGS = [(name, flags) for name, flags in SETTINGS if flags & NEW_X]
KNOWN = "cdda-reader-family"            # the harness's case where the program has the table New needs


def audit():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    cases = []
    with tempfile.TemporaryDirectory(prefix="kui-pack-auto-") as folder:
        work = Path(folder)
        binary, without_route = build(work, pack=True, route=True), build(work, pack=True)
        formatter = private_formatter(work)
        pack, plain_new, new = (dict(zip(("build", "crc32", "payload"), identity(path.read_bytes())))
                            for path in (MODULE, NEW_MODULE, OWN_MODULE))
        assert (pack["build"], plain_new["build"], new["build"]) == ("9e2427c951f6", "8ba142e721b5", "e721601c9dd6")
        combined = work / "combined.kui"
        combined.write_bytes(synthetic_cdda_module())
        before = [(DUAL_PATH, combined), (STANDALONE_PATH, NEW_MODULE), (CDDA_PATH, combined),
                  (PHYSICAL_PATH, INSTALLED / "retail-physical.kui")]
        everything = before + [(PACK_PATH, MODULE), (OWN_PATH, OWN_MODULE)]
        no_own = [row for row in everything if row[0] != OWN_PATH] + [(OWN_PATH, None)]
        no_new = [row for row in no_own if row[0] != STANDALONE_PATH] + [(STANDALONE_PATH, None)]
        discs = {}
        for name, pressing in (("menu", DREAMON), ("generator", GENERATOR), ("game", ORDINARY),
                               *((pressing[0], pressing) for pressing in BEHIND + LAUNCHERS)):
            discs[name] = work / name
            make_disc(discs[name], pressing=pressing)
        # Rogue Spear (US) as it is: 98 tracks, and as many as the pack readers just list and just do not.
        for name, tracks in (("long", 98), ("fits", 61), ("over", 62)):
            discs[name] = work / name
            make_disc(discs[name], pressing=BEHIND[1], tracks=tracks)
        menu, generator, game = discs["menu"], discs["generator"], discs["game"]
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
            cards, plain = Cards(binary, work, kind, clean), Cards(without_route, work, f"{kind}-off", clean)

            def on_pack(got, flags):
                assert got.prepared and not got.refusal, (got.refusal, got.log[-4:])
                assert got.staged == pack and got.log.count(TAKEN) == 1 and got.opened(PACK_PATH) == 1
                assert got.log.count(NOT_ASKED) == (flags != 0) or NEW_UNKNOWN in got.log
                assert got.report["reader"] == PACK_READER and got.report["cd music"] == "off"
                assert got.report["package"] == "/kui/apps/games/retail-native-foreground.kui" and got.map["reader"] == 0

            def on_new(got, flags, module=new, text=NEW, path=OWN_PATH):
                assert got.prepared and not got.refusal, (got.refusal, got.log[-4:])
                assert got.staged == module and got.log.count(text) == 1
                assert [got.opened(other) for other in (STANDALONE_PATH, OWN_PATH)] == [path == STANDALONE_PATH, path == OWN_PATH]
                assert got.log.count(NO_MUSIC) == bool(flags & CDDA) and not got.opened(PACK_PATH) and not got.opened(CDDA_PATH)
                assert got.report["reader"] == NEW_READER and got.report["cd music"] == "off"
                assert got.report["package"] == path[2:].lower() and got.map["reader"] == NEW_X
                # The program is read once, and the combined reader's check is not made.
                assert got.route["builds"] == 0 and got.route["family"] == 1
                assert not any("GMCACHE" in path for mode, path in got.opens if mode == "write")

            first = {}
            for name, flags in SETTINGS:
                for vmu in ("off", "on"):
                    # New's table is there; the combined reader would take the program too (DreamOn 4).
                    got = cards.launch(menu, everything, flags=flags, vmu=vmu, case=KNOWN)
                    (on_new if flags & NEW_X else on_pack)(got, flags)
                    assert first.setdefault(bool(flags & NEW_X), got.payload) == got.payload
                    if flags & NEW_X:
                        assert exec_reads(got, 4096) == [1], got.reads
                    cases.append((kind, f"a menu disc, {name}, Virtual VMU {vmu}"))
                    got = cards.launch(generator, everything, flags=flags, vmu=vmu, case=KNOWN)
                    (on_new if flags & NEW_X else on_pack)(got, flags)
                    cases.append((kind, f"Generator, {name}, Virtual VMU {vmu}"))
                # A listed game behind a launcher: as a menu disc.
                for pressing in BEHIND:
                    got = cards.launch(discs[pressing[0]], everything, flags=flags, case=KNOWN)
                    (on_new if flags & NEW_X else on_pack)(got, flags)
                    cases.append((kind, f"{pressing[0]}, {name}"))
            for name, flags in SETTINGS:
                # More tracks than the pack readers list: standalone New with New (X), or the launch as set.
                got = cards.launch(discs["long"], everything, flags=flags, case=KNOWN)
                if flags & NEW_X:
                    on_new(got, flags, plain_new, LONG_NEW, STANDALONE_PATH)
                    assert got.map["tracks"] == 98 and got.map["extents"] < 128 - 98, got.map
                else:
                    old = plain.launch(discs["long"], everything, flags=flags, case=KNOWN)
                    assert got.log.count(LONG_AS_SET) == 1 and not got.opened(PACK_PATH) and not got.opened(OWN_PATH)
                    assert (got.prepared, got.staged, got.refusal, got.report, got.payload) == (
                        old.prepared, old.staged, old.refusal, old.report, old.payload), name
                    assert flags or got.prepared and got.map["tracks"] == 98, got.refusal
                cases.append((kind, f"98 tracks, {name}"))
            got = cards.launch(discs["long"], no_new, flags=NEW_X, case=KNOWN)
            old = plain.launch(discs["long"], no_new, flags=NEW_X, case=KNOWN)
            assert got.log.count(LONG_AS_SET) == 1 and not got.opened(PACK_PATH)
            assert (got.prepared, got.staged, got.refusal, got.payload) == (old.prepared, old.staged, old.refusal, old.payload)
            cases.append((kind, "98 tracks without the standalone New reader"))
            on_new(cards.launch(discs["fits"], everything, flags=NEW_X, case=KNOWN), NEW_X)
            on_new(cards.launch(discs["over"], everything, flags=NEW_X, case=KNOWN), NEW_X, plain_new,
                   LONG_NEW.replace("98", "62"), STANDALONE_PATH)
            cases.append((kind, "61 and 62 tracks"))
            for name, flags in NEW_SETTINGS:
                # The pack New reader is not on the card: standalone New, or the pack reader without that.
                got = cards.launch(menu, no_own, flags=flags, case=KNOWN)
                on_new(got, flags, plain_new, PLAIN_NEW, STANDALONE_PATH)
                got = cards.launch(menu, no_new, flags=flags, case=KNOWN)
                on_pack(got, flags)
                assert NEW not in got.log and PLAIN_NEW not in got.log
                # New does not know the program.
                got = cards.launch(menu, everything, flags=flags)
                on_pack(got, flags)
                assert got.log.count(NEW) == got.log.count(NEW_UNKNOWN) == 1
                # Generator: likewise, and never on the New reader without the sound-memory rule.
                got = cards.launch(generator, everything, flags=flags)
                on_pack(got, flags)
                assert got.log.count(NEW) == got.log.count(NEW_UNKNOWN) == 1
                got = cards.launch(generator, no_own, flags=flags, case=KNOWN)
                on_pack(got, flags)
                assert NEW not in got.log and PLAIN_NEW not in got.log
                # And no pack reader either: the launch the settings ask for.
                got = cards.launch(menu, before + [(PACK_PATH, None)], flags=flags)
                old = plain.launch(menu, before + [(PACK_PATH, None)], flags=flags)
                assert got.log.count(ABSENT) == got.log.count(NEW_UNKNOWN) == 1
                assert (got.prepared, got.staged, got.refusal, got.report["reader"], got.payload) == (
                    old.prepared, old.staged, old.refusal, old.report["reader"], old.payload), name
                cases.append((kind, f"a menu disc New does not know, {name}"))
            # A file there that is not the pack reader.
            bad = cards.launch(menu, before + [(PACK_PATH, INSTALLED / "retail-physical.kui")], flags=0)
            assert not bad.prepared and "Recopy KUI/apps/games/retail-native-foreground.kui" in bad.refusal, bad.refusal
            cases.append((kind, "another reader under the pack reader's name"))
            # An ordinary game, and a launcher disc that is not listed: as without the route.
            for disc in ("game", *(pressing[0] for pressing in LAUNCHERS)):
                for name, flags in SETTINGS[:3] + SETTINGS[4:]:
                    got, old = (which.launch(discs[disc], everything, flags=flags) for which in (cards, plain))
                    assert not any("Pack disc" in line for line in got.log) and not got.opened(PACK_PATH)
                    assert (got.prepared, got.staged, got.log, got.report, got.payload) == (
                        old.prepared, old.staged, old.log, old.report, old.payload), name
                    cases.append((kind, f"{disc}, {name}"))
            # Quake III (US) keeps the stand-alone New reader and its hook with New (X).
            got = cards.launch(quake, everything)
            assert got.report["reader"] == "New (X), hook on: 2 programs" and TAKEN not in got.log and NEW not in got.log
            got = cards.launch(quake, everything, flags=0)
            on_pack(got, 0)
            assert not got.opened(HOOK_FILE)
            cases.append((kind, "Quake III (US), New (X) and Off"))
            # Smash Pack: with every setting, Virtual VMU On or Off, the launch
            # that Background Off with Virtual VMU On always was.
            old = plain.launch(smash, everything + loader, flags=0, vmu="on")
            assert old.opened(SMASH_PATH) and not any("Pack disc" in line for line in old.log)
            for name, flags in SETTINGS:
                for vmu in ("off", "on"):
                    got = cards.launch(smash, everything + loader, flags=flags, vmu=vmu)
                    assert got.log.count(SMASH_TAKEN) == (flags != 0) and got.opened(SMASH_PATH) == old.opened(SMASH_PATH), name
                    assert (OWN_CARD in got.log) == (vmu == "off"), (name, vmu)
                    assert (got.prepared, got.refusal, got.staged, got.payload, got.report) == (
                        old.prepared, old.refusal, old.staged, old.payload, old.report), (name, vmu)
            # Without its loader on the card, Virtual VMU Off: as any menu disc.
            for name, flags in SETTINGS:
                got = cards.launch(smash, everything + [(SMASH_PATH, None)], flags=flags, case=KNOWN)
                (on_new if flags & NEW_X else on_pack)(got, flags)
                assert OWN_CARD not in got.log and not got.opened(SMASH_PATH)
            cases.append((kind, "Smash Pack"))
            # K-UI built without the route.
            for disc in (menu, generator, smash):
                for name, flags in SETTINGS:
                    got = plain.launch(disc, everything + loader, flags=flags, case=KNOWN)
                    assert not any("Pack disc" in line for line in got.log) and not got.opened(PACK_PATH), name
            cases.append((kind, "the route switched off"))
    return cases


if __name__ == "__main__":
    found = audit()
    print(f"PASS K-UI chooses a pack disc's reader: {len(found)} cases on FAT32 and exFAT")
