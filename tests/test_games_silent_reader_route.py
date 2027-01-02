#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music Off, for the games that only their own CD music reader starts (docs/cdda-music-off.md).

The actual Games launcher (src/apps/games_retail.c) prepares launches on FAT32 and exFAT card images, in the harness of
tests/test_games_native_cdda_route.py. The discs are authored: each has a listed game's product, version, region, size
and CRC-32, and the harness answers its SHA-256 with the listed one (own.row). The readers are the files that are
delivered. Host decisions only: no console, no game and no music.
"""
import hashlib
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
from test_games_native_cdda_route import (
    CDDA, CDDA_PATH, DUAL_PATH, ENV, GAMES, INSTALLED, LEGACY_Y, NEW_X, STANDALONE_PATH, Cards, build, exec_reads,
    forged_executable, identity, make_disc, payload_accounting, refused, run, synthetic_cdda_module)

PHYSICAL_PATH = GAMES + "retail-physical.kui"
LINE = "CD music Off: this game still takes its own CD music reader, without music"
SILENT, MUSIC = "CD music reader, silent (chosen by K-UI)", "CD music reader, New (X)"
OFF = (("New (X)", NEW_X), ("Legacy (Y)", LEGACY_Y), ("Background Off", 0))
# The readers whose games read into sound memory, and the one game of theirs that is here for its memory.
READERS, LODOSS = ("trial_sm", "trial_ht", "trial_rd", "trial_sm2", "trial_sm3"), "T27903M"
MISSING = "This game's own CD music reader file is missing or unreadable. Copy KUI/apps/games/retail-native-cdda-%s.kui"
WRONG = "This game's own CD music reader file does not match this K-UI. Recopy KUI/apps/games/retail-native-cdda-%s.kui"
MUSIC_OFF = ", or set CD music Off"


def rows():
    """games_cdda_trials.inc's games: product, version, region, size, CRC-32, SHA-256 and the reader's name."""
    text = (ROOT / "src/apps/games_cdda_trials.inc").read_text()
    found = re.findall(r'\{"([^"]+)",\s*"([^"]+)",\s*"([A-Z]+)",\s*(\d+)u,\s*0x([0-9a-f]{8})u,\s*\{([^}]*)\},&(trial_\w+)\}', text)
    return [(p, v, r, int(size), int(crc, 16), "".join(re.findall("0x([0-9a-f]{2})", sha)), reader)
            for p, v, r, size, crc, sha, reader in found]


def disc(folder, row, size=None, listed=True, audio=True):
    product, version, region, bytes_, crc, sha, _ = row
    program = forged_executable(size or bytes_, crc, len(folder.name))
    make_disc(folder, executable=program, pressing=(product, version, region))
    if listed:
        (folder / "own.row").write_text(f"{hashlib.sha256(program).hexdigest()} {sha}\n")
    if not audio:       # a copy without the high-density audio track
        lines, files = (folder / "disc.gdi").read_text().splitlines(), (folder / "cdda.files").read_text().splitlines()
        (folder / "disc.gdi").write_text("\n".join(["3"] + lines[1:4]) + "\n")
        (folder / "cdda.files").write_text("\n".join(files[:3]) + "\n")
    return folder


def audit():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    table = rows()
    ours = [row for row in table if row[6] in READERS]
    assert len(ours) == 14 and [row[0] for row in ours].count(LODOSS) == 1, len(ours)
    cases = []
    with tempfile.TemporaryDirectory(prefix="kui-silent-") as folder:
        work = Path(folder)
        binaries = {route: build(work, route=route, own=True) for route in (False, True)}
        formatter = private_formatter(work)
        combined = work / "combined.kui"
        combined.write_bytes(synthetic_cdda_module())
        others = [(DUAL_PATH, combined), (STANDALONE_PATH, INSTALLED / "retail-native-standalone.kui"), (CDDA_PATH, combined),
                  (PHYSICAL_PATH, INSTALLED / "retail-physical.kui")]
        names = {row: row[6].removeprefix("trial_") for row in ours}
        files = {name: INSTALLED / f"retail-native-cdda-{name}.kui" for name in names.values() if name != "ht"}
        [files["ht"]] = (ROOT / "docs/evidence/lag-fixes-build").glob("retail-native-cdda-ht-*.kui")       # not in the release yet
        readers = [(GAMES + f"retail-native-cdda-{name}.kui", path) for name, path in files.items()]
        discs = {row: disc(work / f"disc-{n}", row) for n, row in enumerate(ours)}
        volumes = {}
        for kind in ("fat32", "exfat"):
            volume, volumes[kind] = work / f"{kind}.volume", work / f"{kind}.clean"
            run([formatter, kind, volume])
            partition_image(volume, volumes[kind], kind)

        def as_set(got, flags):
            """The launch as the settings say: no reader of its own, and the audio tracks' files in the map."""
            assert got.prepared, (got.refusal, got.log[-4:])
            assert got.report["reader"] == {NEW_X: "Background New (X)", LEGACY_Y: "Background Legacy (Y)", 0: "Standard"}[flags]
            assert got.report["cd music"] == "off" and not any(got.opened(path) for path, _ in readers)
            assert all(extents for *_, extents in got.map_tracks)

        def silent(got, row, music):
            name, path = names[row], GAMES + f"retail-native-cdda-{names[row]}.kui"
            installed = files[name].read_bytes()
            assert got.prepared and not got.refusal, (row[:3], got.refusal, got.log[-4:])
            assert got.log.count(LINE) == 1 and got.staged == dict(zip(("build", "crc32", "payload"), identity(installed)))
            assert got.opened(path) == 1 and not any(got.opened(other) for other, _ in others)
            assert (got.report["reader"], got.report["cd music"], got.report["profile"]) == (SILENT, "off", "Off")
            assert got.report["package"] == path[2:].lower() and got.timing["reader"] == "CD music reader, silent"
            # The same map as with CD music On, but for the audio tracks' files; the same bytes beside it.
            assert got.map["reader"] == NEW_X and got.map["boot_crc"] == row[4]
            assert [track[:4] for track in got.map_tracks] == [track[:4] for track in music.map_tracks]
            assert [bool(extents) for *_, extents in got.map_tracks] == [bool(control) for _, _, _, control, _ in got.map_tracks]
            assert {**got.map, "extents": 0} == {**music.map, "extents": 0} and got.map["extents"] == 2
            assert got.payload[:0x1000] + got.payload[0x2000:] == music.payload[:0x1000] + music.payload[0x2000:]
            payload_accounting(installed, got)
            assert exec_reads(got, row[3]) == [1], got.reads

        for kind, route in (("fat32", False), ("fat32", True), ("exfat", True)):
            cards = Cards(binaries[route], work, f"{kind}-{int(route)}", volumes[kind])

            def launch(where, installs, flags, vmu="off", env=None):
                [got] = cards.launches(where, "cdda-reader", vmu, installs, [("ready", "whole", flags)], env=env)
                return got

            # Every game with CD music On as it was, and with it Off silent, whatever Background loading says.
            for row in ours if (kind, route) == ("fat32", True) else ours[:1]:
                music = launch(discs[row], others + readers, CDDA | NEW_X)
                assert music.prepared, (row[:3], music.refusal, music.log[-4:])
                assert (music.report["reader"], music.report["cd music"]) == (MUSIC, "on") and LINE not in music.log
                assert all(extents for *_, extents in music.map_tracks)
                cases.append((kind, route, row[0], "CD music On"))
                for name, flags in OFF:
                    got = launch(discs[row], others + readers, flags)
                    if row[0] == LODOSS and not flags:      # its block fits beside no background reader, and here there is none
                        as_set(got, flags)
                        assert LINE not in got.log
                    else:
                        silent(got, row, music)
                    cases.append((kind, route, row[0], name))
            nba = next(row for row in ours if row[0] == "T-9706N")
            music = launch(discs[nba], others + readers, CDDA | NEW_X)
            # Virtual VMU On: no console has run it with this game, so the real one is used, and the reader is the same.
            silent(launch(discs[nba], others + readers, NEW_X, vmu="on"), nba, music)
            # Its file is missing, damaged, or another reader's: the refusal names it, and does not advise what is set.
            path, wrong = GAMES + "retail-native-cdda-sm3.kui", work / "damaged.kui"
            wrong.write_bytes(files["sm3"].read_bytes()[:-1] + bytes([files["sm3"].read_bytes()[-1] ^ 1]))
            rest = [pair for pair in others + readers if pair[0] != path]
            for installs, text in ((rest, MISSING), (rest + [(path, wrong)], MISSING), (rest + [(path, files["sm2"])], WRONG)):
                got = launch(discs[nba], installs, NEW_X)
                refused(got, text % "sm3")
                assert not any(got.opened(other) for other, _ in others) and got.log.count(LINE) == 1
                refused(launch(discs[nba], installs, CDDA | NEW_X), text % "sm3" + MUSIC_OFF)
            cases += [(kind, route, nba[0], case) for case in ("Virtual VMU On", "file missing", "file damaged", "another file")]
            # Another program of its size, or of another size, RAM patches, or no audio track: as the settings say.
            changed = [("another program", dict(listed=False), 1, None), ("another size", dict(size=nba[3] + 4), 0, None),
                       ("no audio track", dict(audio=False), 0, None), ("RAM patch", {}, 0, {"CDDA_ROUTE_RAM_PATCH": "1"})]
            for name, options, lines, env in changed:
                where = work / name.replace(" ", "-")
                where = where if where.exists() else disc(where, nba, **options)
                for setting, flags in OFF if not env else OFF[2:]:
                    got = launch(where, others + readers, flags, env={**ENV, **env} if env else None)
                    if lines:       # its own reader was read before the program was
                        assert got.prepared and got.log.count(LINE) == 1 and got.opened(path) == 1
                        assert got.report["reader"] in ("Background New (X)", "Background Legacy (Y)", "Standard")
                        assert got.report["cd music"] == "off" and all(extents for *_, extents in got.map_tracks)
                    else:
                        as_set(got, flags)
                        assert LINE not in got.log
                    cases.append((kind, route, name, setting))
            # A game with a reader of its own that other readers start as well.
            other = next(row for row in table if row[0] == "T40214D 50")
            where = work / "other"
            where = where if where.exists() else disc(where, other)
            for setting, flags in OFF:
                got = launch(where, others + readers, flags)
                as_set(got, flags)
                assert LINE not in got.log
                cases.append((kind, route, other[0], setting))
    print(f"PASS {len(cases)} launches: with CD music Off {len(ours)} games take their own CD music reader and no audio file; "
          "every other one starts as its settings say")


if __name__ == "__main__":
    audit()
