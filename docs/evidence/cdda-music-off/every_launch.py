#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Every owner's program on hand through the actual Games launcher, under each setting, before and after the change.

usage: GAMES=DIR[:DIR..] GUI_PACK_ROUTE=1 every_launch.py TREE READERS OUT.json      (KOS's environ.sh sourced; TREE has .deps)
       every_launch.py --compare NEW.json OLD.json
As ../cdda-sound-memory-2-build/whole_launch.py, whose launcher and discs these are: the owner's program and disc header in an
authored disc image, K-UI's own tables, switches and launch check, and the reader files on the card, here all that are delivered.
GAMES holds the unpacked programs as ID-NAME/ (IP.BIN and the file that it names), read in place. OUT holds answers, log lines
and digests, no byte of a file."""
import glob
import hashlib
import importlib.util
import json
import os
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("whole_launch", HERE.parent / "cdda-sound-memory-2-build/whole_launch.py")
W = importlib.util.module_from_spec(spec)
sys.dont_write_bytecode = True
spec.loader.exec_module(W)
SETTINGS = (("CD music Off, New (X)", 0x1), ("CD music Off, Legacy (Y)", 0x2), ("CD music Off, Background Off", 0x0),
            ("CD music On, New (X)", 0x801), ("CD music On, Background Off", 0x800))


def compare(new, old):
    new, old = (json.loads(Path(x).read_text()) for x in (new, old))
    assert set(new) == set(old)
    what = lambda r: f"{r['staged']['build']}, {r['report']['reader']}" if r["ready"] else f"not started: {r['refusal']}"
    same = [name for name in new if new[name] == old[name]]
    for name in sorted(set(new) - set(same)):
        print(f"{name}: {what(new[name])} | before: {what(old[name])}")
        assert "CD music Off" in name, name
    games = {name.split(" CD music")[0] for name in new}
    other = games - {name.split(" CD music")[0] for name in set(new) - set(same)}
    ready = sum(new[name]["ready"] for name in same)
    print(f"{len(games)} programs, {len(new)} launches. {len(same)} are the same in every answer, report, log line and staged byte ({ready} ready, "
          f"{len(same) - ready} refused), among them every launch of {len(other)} programs and every one with CD music On")


def main():
    tree, readers, out = (Path(x).resolve() for x in sys.argv[1:4])
    games = {}
    for folder in sorted(f for d in os.environ["GAMES"].split(":") for f in glob.glob(os.path.join(os.path.abspath(d), "[0-9]*-*"))):
        ip = Path(folder, "IP.BIN").read_bytes()
        boot = Path(folder, ip[96:112].decode("ascii").strip())
        if boot.is_file():
            games[os.path.basename(folder).split("-")[0]] = (folder, boot)
        else:
            print("left out, no program:", os.path.basename(folder), file=sys.stderr)
    sys.path[:0] = [str(tree / "tests"), str(tree / "tools")]
    os.chdir(tree)
    import test_games_native_cdda_route as T
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    with tempfile.TemporaryDirectory(prefix="kui-every-") as temporary:
        work = Path(temporary)
        binary, formatter = W.build(T, tree, work), private_formatter(work)
        volume, clean = work / "fat32.volume", work / "fat32.clean"
        T.run([formatter, "fat32", volume])
        partition_image(volume, clean, "fat32")
        installs = [(f"0:/KUI/apps/games/{path.name}", path) for path in sorted(readers.glob("retail-*.kui"))]

        def launches(i):
            folder, boot = games[i]
            private = work / ("game" + i)          # the harness wants the usual name
            private.mkdir()
            (private / "1ST_READ.BIN").symlink_to(boot)
            (private / "IP.BIN").symlink_to(Path(folder, "IP.BIN"))
            answers = {}
            try:
                W.disc(T, work / i, private)
                cards = T.Cards(binary, work, "card" + i, clean)
                made = cards.launches(work / i, "cdda-reader", "off", installs, [("ready", "whole", flags) for _, flags in SETTINGS])
            except AssertionError as error:
                print("the harness can't hold", os.path.basename(folder), str(error)[-300:].replace("\n", " "), file=sys.stderr)
                return {}
            for (name, _), launch in zip(SETTINGS, made):
                report = launch.report and {k: v for k, v in launch.report.items() if k != "sequence"}
                answers[f"{os.path.basename(folder)} {name}"] = dict(
                    ready=launch.prepared, refusal=launch.refusal, staged=launch.staged, map=launch.map, report=report,
                    payload=launch.payload and hashlib.sha256(launch.payload).hexdigest(), log=launch.log)
            return answers
        results = {}
        with ThreadPoolExecutor(int(os.environ.get("JOBS", 2))) as pool:
            for answers in pool.map(launches, games):
                results |= answers
    out.write_text(json.dumps(results, indent=1, sort_keys=True) + "\n")


if __name__ == "__main__":
    compare(*sys.argv[2:]) if sys.argv[1] == "--compare" else main()
