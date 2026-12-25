#!/usr/bin/env python3
"""7.5 of docs/cdda-sci3-port-spec.md: K-UI's admission of the SCI3 file and of the delivered standard file.
A wrapper over docs/evidence/cdda-b1-map-round/admission_harness.py's functions: they build K-UI's own
admission functions from the given commit (default 8132389774cc, the installed K-UI). The standard CD music
route of games_retail.c L1484-1488 at that commit: dual descriptor 1, session descriptor 0, map slots,
the Background module match for the reader, the card emulation mode with Virtual VMU Off. Both files must
hold it and every answer must be equal. Host only: no card and no launch.
usage: admission.py SCI3_FILE DELIVERED_FILE [--gui COMMIT] [--cc CC]"""
import argparse, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "docs/evidence/cdda-b1-map-round"))
import admission_harness as h  # noqa: E402
def standard_route(a):
    return (a["dual"] == "1" and a["session"] == "0" and a["map_slots"] != "0" and a["matches_async"] == "1"
            and a["emulation_off"].startswith("1"))
def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("sci3", type=Path); p.add_argument("delivered", type=Path)
    p.add_argument("--gui", default="8132389774cc"); p.add_argument("--cc", default="cc")
    args = p.parse_args()
    with tempfile.TemporaryDirectory(prefix="kui-admission-") as tmp:
        program = h.build(args.gui, args.cc, tmp)
        rows = {}
        for label, path in (("SCI3", args.sci3), ("control", args.delivered)):
            info, a = h.answers(program, path)
            rows[label] = (info, a)
            print(f"{label:8s} {path.name} build {info['build']} CRC32 {info['crc32']}: "
                  + " ".join(f"{k}={v.split(' ')[0]}" for k, v in sorted(a.items())))
        (si, s), (ci, c) = rows["SCI3"], rows["control"]
        differ = sorted(k for k in s if s[k] != c.get(k))
        print("answers that differ:", ", ".join(differ) if differ else "none")
        h.require(standard_route(c), "the delivered file fails games_retail.c L1484-1488")
        h.require(standard_route(s), "the SCI3 file fails games_retail.c L1484-1488")
        h.require(not differ, "answers differ")
        print(f"PASS K-UI {args.gui} admits the SCI3 file (build {si['build']}, CRC32 {si['crc32']}) on the standard "
              f"CD music route (L1484-1488); control (build {ci['build']}, CRC32 {ci['crc32']}) admitted too")
if __name__ == "__main__":
    main()
