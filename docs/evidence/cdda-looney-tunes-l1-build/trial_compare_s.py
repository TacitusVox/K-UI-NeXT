# SPDX-License-Identifier: GPL-3.0-only
"""Looney Tunes L1 build, check H10: the trial routing at commit 3 against the V′ build's (18 rows).
The 18 rows must be equal in every field; the 19th, kit S's, must: name S's pins on its file, refuse
run A at the checksum, stage S at its path in run B, and refuse run C at the reader pin.
usage: python3 -I trial_compare_s.py BASE.jsonl NEW.jsonl"""
import json, sys
a = [json.loads(l) for l in open(sys.argv[1])]; b = [json.loads(l) for l in open(sys.argv[2])]
key = lambda r: (r["kit"], r["product"])
A = {key(r): r for r in a}; B = {key(r): r for r in b}; bad = 0
if set(B) - set(A) != {("s", "T15108D")} or set(A) - set(B): print("row sets differ beyond kit S's"); bad += 1
for k in sorted(A):
    if k not in B: continue
    d = sorted(f for f in set(A[k]) | set(B[k]) if A[k].get(f) != B[k].get(f))
    if not d: print(f"same  {k[0]} {k[1]}"); continue
    bad += 1; print(f"MOVED {k[0]} {k[1]}: " + "; ".join(f"{f} {A[k].get(f)!r} -> {B[k].get(f)!r}" for f in d))
s = B.get(("s", "T15108D"), {})
want = dict(build="08d46058a9ed", crc32="8EA2F36E", payload=380100)
checks = [("row", (s.get("version"), s.get("region"), s.get("bytes")) == ("V1.001", "E", 108344)),
          ("reader path", s.get("reader_path") == "0:/KUI/apps/games/retail-native-cdda-s.kui"),
          ("file pins", s.get("reader_file_pins") == dict(build=True, payload=True, crc=True)),
          ("trial line", s.get("trial_line") == "CD music C-L trial: T15108D 08d46058a9ed"),
          ("run A refuses at the checksum", s.get("A_production_refusal") == "C-L trial game checksum mismatch. Check the original disc revision." and not s.get("A_prepared")),
          ("run B stages S", s.get("B_override_prepared") and s.get("B_refusal") is None and s.get("B_staged") == want
           and (s.get("B_report") or {}).get("package") == "/kui/apps/games/retail-native-cdda-s.kui" and s.get("B_staged_changes") == []),
          ("run C refuses at the reader pin", s.get("C_wrong_reader_refusal") == "C-L trial reader mismatch. Copy the complete KUI folder.")]
for n, ok in checks:
    print(("ok    " if ok else "FAIL  ") + "s T15108D: " + n); bad += not ok
print(f"{len(B)} rows; " + ("PASS: the 18 rows equal the V′ build's; kit S's row as specified" if not bad else f"FAIL: {bad}"))
