#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Where a startup record's files sit against its tracks.

Usage: python3 -I layout.py <startup-info.json> [...]
Reads only the record (file names, LBAs, sizes, track bounds). Prints, per
record: the data tracks, how many files each holds, the first and last file
sector in each, the distance to the track's ends, and every file that leaves
its track or lies in no data track.
"""
import json
import sys


def main():
    for path in sys.argv[1:]:
        record = json.load(open(path))
        tracks = record["tracks"]
        data = [t for t in tracks if t["control"] & 4]
        print("%s %s: %d tracks, %d data, %d files" % (
            record.get("product"), record.get("title"), len(tracks),
            len(data), len(record["inventory"])))
        for w in record.get("warnings", []):
            print("  warning: %s" % str(w)[:160])
        held = {t["number"]: [] for t in data}
        stray = []
        for f in record["inventory"]:
            first = f["lba"]
            last = first + max(1, (f["bytes"] + 2047) // 2048) - 1
            home = [t for t in data if t["start_lba"] <= first < t["end_lba"]]
            if not home:
                stray.append((f["path"], first, last, "in no data track"))
                continue
            t = home[0]
            held[t["number"]].append((first, last, f["path"]))
            if last >= t["end_lba"]:
                stray.append((f["path"], first, last, "runs past track %d end %d" % (
                    t["number"], t["end_lba"])))
        for t in data:
            files = sorted(held[t["number"]])
            line = "  track %d: LBA %d-%d (%d sectors), %d files" % (
                t["number"], t["start_lba"], t["end_lba"],
                t["end_lba"] - t["start_lba"], len(files))
            if files:
                line += ", first file sector %d, last file sector %d, %d sectors to the end" % (
                    files[0][0], max(x[1] for x in files),
                    t["end_lba"] - 1 - max(x[1] for x in files))
            print(line)
            kinds = {}
            for _, _, name in files:
                ext = name.rsplit(".", 1)[-1].upper() if "." in name else "(none)"
                kinds[ext] = kinds.get(ext, 0) + 1
            if kinds:
                print("    kinds: " + ", ".join("%s %d" % kv for kv in sorted(kinds.items())))
        print("  files outside their track: %d" % len(stray))
        for name, first, last, why in stray:
            print("    %s sectors %d-%d: %s" % (name, first, last, why))


if __name__ == "__main__":
    main()
