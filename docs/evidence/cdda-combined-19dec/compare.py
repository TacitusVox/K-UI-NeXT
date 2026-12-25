# SPDX-License-Identifier: GPL-3.0-only
# Combined round: K-UI 3b9385f0698b's production route against K-UI 0bc8f83d42a4's (group E round 3's record).
import json, sys, collections
C, R3, TRI = sys.argv[1:4]
def load(p): return {json.loads(l)["id"]: json.loads(l) for l in open(p)}
std, ostd = load(C + "/sdk/std-426.jsonl"), load(R3 + "/prod-std-426.jsonl")
print("standard reader rows:", len(std), "of", len(ostd))
diff = collections.Counter(); rows = 0
for i in ostd:
    d = [k for k in ostd[i] if std[i].get(k) != ostd[i][k]]
    if d: rows += 1; diff.update(d)
print("standard reader, rows differing from 0bc8f83d42a4's in any field:", rows, dict(diff))
print("standard READY first/repeat:", sum(r["first"]["result"] == "READY" for r in std.values()),
      sum(r["repeat"]["result"] == "READY" for r in std.values()))
for k in "CDFGHIJL":
    new, old = load(C + "/sdk/kit%s.jsonl" % k), load(R3 + "/kit%s.jsonl" % k)
    for i in new:
        d = [f for f in new[i] if new[i][f] != old[i].get(f)]
        sub = {f: sorted(x for x in new[i][f] if new[i][f][x] != old[i][f].get(x)) for f in d if isinstance(new[i][f], dict)}
        print("kit %s %s %s/%s; vs 0bc8f83d42a4: %s" % (k, i, new[i]["first"]["result"], new[i]["repeat"]["result"],
              sub or d or "same in every field"), "record", (new[i]["first"].get("record") or "")[:8])
v = load(C + "/sdk/kitV.jsonl")
for i in v: print("V %s %s/%s record %s" % (i, v[i]["first"]["result"], v[i]["repeat"]["result"], (v[i]["first"].get("record") or "")[:8]))
new, old = load(C + "/routed426.jsonl"), load(R3 + "/routed426.jsonl")
moved = [(i, old[i]["result"], new[i]["result"], old[i]["reader"], new[i]["reader"]) for i in old
         if (old[i]["result"], old[i]["log"]) != (new[i]["result"], new[i]["log"]) or old[i]["reader"] != new[i]["reader"]]
print("routed READY: 0bc8f83d42a4", sum(r["result"] == "READY" for r in old.values()), "-> 3b9385f0698b",
      sum(r["result"] == "READY" for r in new.values()))
print("routed rows that move (answer, log or reader):")
for m in moved: print("  ", *m)
print("named rows:")
tri = {l.split("\t")[0]: l.rstrip("\n").split("\t") for l in open(TRI)}
copies = [i for i in tri if len(tri[i]) > 10 and tri[i][10] == "copy"]
for i in ["987-T15002M-REDLINE-RACER", "457-T-45003D50-VIVA-ROCK-VEGAS", "1146-6107134-SHUTOKOU-BATTLE",
          "606-T40902M-JETCOASTER-DREAM", "698-T40208N-MAGFORCE-RACING"] + sorted(copies):
    print("  %-58s %-14s %-5s %s" % (i, new[i]["result"], new[i]["reader"], "; ".join(new[i]["log"])[:90]))
print("copies:", len(copies), "all READY on std:", all(new[i]["result"] == "READY" and new[i]["reader"] == "std" for i in copies))
