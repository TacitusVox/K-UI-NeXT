#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read Championship Surfer's movie rows (T, TM, TK, TI) from a returned STREAM.TXT, beside the reader's own counters.
usage: result.py STREAM.TXT
T: state, samples, samples with the game's own clock and budget, count word, launch number at the end.
TM, TK, TI: samples N, MINPCM, MINDS, LOW10, LATE, first to last request in ms, samples with nothing ready, requests."""
import re, sys


def movies(data):
    out = []
    for block in re.split(rb"(?===== SLOT \d+ PART 0 )", data):
        head = re.match(rb"==== SLOT (\d+) PART 0 .*?LAUNCH ====\s+SURVEY \d+ BUILD (\w+)\s+PRODUCT T41403N\s", block)
        if not head or b"END REPORT" not in block: continue
        text = block.split(b"TEST CE1", 1)[-1].split(b"END REPORT")[0].decode("ascii")
        row = {p[0]: [int(v, 16) for v in p[1:]] for p in (l.split() for l in text.splitlines()) if p and p[0] in ("D", "R", "RR", "T", "TM", "TK", "TI")}
        if "T" not in row: continue
        state, live, matched, word, end = row["T"]
        r = dict(slot=int(head[1]), build=head[2].decode(), state=state, samples=live, matched=matched, run=word & 255, exit=end, movies={},
                 blocks=row["R"][0], lost=row["R"][4], slow=row["RR"][4], sectors=row["D"][1], last_sector=row["D"][2], error=row["D"][3], pending=row["D"][5])
        for i, (key, film) in enumerate((("TM", "Mattel"), ("TK", "Krome"), ("TI", "Live intro"))):
            m = dict(zip(("N", "MINPCM", "MINDS", "LOW10", "LATE", "ms", "empty", "reads"), (None if v == 0xffffffff else v for v in row[key])))
            m["SHORT"] = word >> 8 * (i + 1) & 255 if r["run"] > i else None
            r["movies"][film] = m
        out.append(r)
    return out


if __name__ == "__main__":
    for r in movies(open(sys.argv[1], "rb").read()):
        print("slot %(slot)03d reader %(build)s: state %(state)d, samples %(samples)d, own clock and budget %(matched)d, RUN %(run)d, EXIT %(exit)d" % r)
        print("  blocks %d, half speed %.1f%%, lost %.1f per 1,000; sectors %d, last %d; error %d, pending %d" % (
            r["blocks"], 100 * r["slow"] / r["blocks"], 1000 * r["lost"] / r["blocks"], r["sectors"], r["last_sector"], r["error"], r["pending"]))
        if r["state"] != 1 or not r["samples"] or r["matched"] != r["samples"]: print("  DOES NOT COUNT: the counter was not in place, or the player was not the game's own")
        for film, m in r["movies"].items():
            print("  %-10s" % film, "  ".join("%s %s" % (k, m[k]) for k in ("SHORT", "N", "LATE", "MINPCM", "MINDS", "LOW10", "empty", "reads", "ms")),
                  "  late %.0f%%" % (100 * m["LATE"] / m["N"]) if m["N"] else "")
