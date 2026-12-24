#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Batch 1 soundness checks (docs/cdda-cl-batch1-port.md, "Soundness"): read each target's original
1ST_READ.BIN from the private corpus (B2_CORPUS, read in place, never copied) and check the facts each kit's rule
depends on. Prints one line per check: PASS/FAIL and what was checked. Run with python3 -I.
usage: B2_CORPUS=... python3 -I soundness.py"""
import hashlib, json, os, struct, sys, zlib
root = os.environ["B2_CORPUS"]
lib = {g["slug"]: g for g in json.load(open(os.path.join(root, "library.json")))["games"] if g["status"] == "bundled"}
fails = 0
def prog(slug):
    return open(os.path.join(root, "games", slug, lib[slug]["boot_path"]), "rb").read()
def check(ok, what):
    global fails
    fails += not ok
    print(("PASS " if ok else "FAIL ") + what)
def u16(p, o): return struct.unpack_from("<H", p, o)[0]
def u32(p, o): return struct.unpack_from("<I", p, o)[0]
def sha(b): return hashlib.sha256(b).hexdigest()
LOAD = 0x8c010000
def at(addr): return addr - LOAD

# Identity of every target against RELEASES.tsv (size, CRC-32, SHA-256).
targets = {
    "D1": ("473-HDR-0050-YAMAZAKI", 0xD6A1CBD6, "54361edb729359e9d9440fc14dccd87514f5556b666d13b99a45f2e756b7943c"),
    "D2": ("1326-T45002D-05-ROGUE-SPEAR", 0x6FD4BAEC, "0854775733e5b0e5824c382291d8e34c1abf95c6cda482fc2594d1897ee322cc"),
    "F1": ("1396-T-8110N-VANISHING-POINT", 0x417459B1, "a5100e072a74c25cdd09ece9f978e08aa195eb2ac50f4227ed524b535032f95b"),
    "F2": ("1395-T-8110D-50-VANISHING-POINT", 0xB0499FC2, "d530a34555d11ac5080e06e94b634be43112651709342757ae9c0d83b6ee24bd"),
    "G1": ("170-T36901M-COOL-BOARDERS-BURRRN", 0x9807B549, "d6c9862b8d8c65708f4dd69128a9d65673f0293f4ef67fa64cb7bc81642f7d06"),
    "H1": ("1398-T36501M-VIGILANTE8-SECOND-BATTLE", 0x6F076661, "3a255b477b78bbd5e329bf00f2f7c8482e69e4352637f6e5674b5ab8ef33e399"),
    "I1": ("1433-T36804N-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR", 0xF3C7105E, "ed5bc9d0a2a1914a77cb90a989642ce383808f8639362fc29d63a2a24073e6db"),
    "I2": ("1432-T36809D-50-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR", 0x35B5983A, "90fa5cecff6830a23ffa87612696b82a382fb62c5ebb66dc9f59cd2ed1ac8d2c"),
    "I3": ("131-T40602N-CENTIPEDE", 0x711A898A, "02c3a4d11ab7814e42bdb0d9de086b4a330bc0f1e73f3ab41b52b01ebbafad2e"),
}
P = {}
for run, (slug, crc, digest) in targets.items():
    p = prog(slug); P[run] = p
    g = lib[slug]
    check(zlib.crc32(p) == crc and sha(p) == digest and len(p) == g["boot_bytes"],
          "%s identity %s %s %s %s: %d bytes, CRC32 %08X, SHA-256 %s..." % (run, slug, g["product"], g["version"], g["region"], len(p), crc, digest[:12]))

# D: the long map. 224 slots must hold each disc's tracks and one piece per track (the floor); Rogue Spear's
# 1ST_READ.BIN is a launcher (its second program is not in the corpus).
for run in ("D1", "D2"):
    g = lib[targets[run][0]]
    tracks = g["tracks"] if isinstance(g["tracks"], int) else len(g["tracks"])
    floor = 2 * tracks
    check(160 < floor <= 224, "D %s: %d tracks, floor %d slots: over MAP160's 160, within the long map's 224 (%d spare)"
          % (run, tracks, floor, 224 - floor))
rs = lib[targets["D2"][0]]
check(not os.path.exists(os.path.join(root, "games", targets["D2"][0], "RELEASE.BIN")) and len(P["D2"]) == 169120,
      "D D2: Rogue Spear's 1ST_READ.BIN is the 169,120-byte launcher; RELEASE.BIN is not in the corpus")
others = sorted(((g["tracks"] if isinstance(g["tracks"], int) else len(g["tracks"])), s) for s, g in lib.items())
check(others[-3][0] <= 80, "D: every other disc has at most 80 tracks (largest %d, %s)" % others[-3])

# F: Vanishing Point's clear before syMalloc2.01 (include/kui/native_vpoint.h, kui_vmu_native_heap_preclear_plan).
helper = (0xe700, 0x6373, 0x3362, 0x8d05, 0x6043, 0x7701, 0x2050, 0x3762, 0x8ffb, 0x7001, 0x000b, 0x6043)
path = (0xd83c, 0xd13d, 0xe500, 0xd63d, 0x410b, 0x6483, 0xd13c, 0xd53b, 0x410b, 0x6483)
for run, clear, init, sentinel, table in (("F2", 0x8c133c48, 0x8c133320, 0x8c1844a4, 0x8c1425e0),
                                          ("F1", 0x8c133488, 0x8c132b60, 0x8c183c84, 0x8c141ea0)):
    p = P[run]
    check(all(u16(p, 0x7b728 + 2 * i) == path[i] for i in range(10)),
          "F %s: at 8C08B728 MOV.L R8,clear / MOV #0,R5 / MOV.L size,R6 / JSR / MOV R8,R4, then MOV.L init / JSR / MOV R8,R4" % run)
    check(all(u16(p, at(clear) + 2 * i) == helper[i] for i in range(12)),
          "F %s: the helper at %08X is the 12-instruction byte-store clear loop (R4 base, R5 value, R6 count)" % (run, clear))
    check((u32(p, 0x7b81c), u32(p, 0x7b820), u32(p, 0x7b824), u32(p, 0x7b828)) == (0x8c900000, clear, 0x6f0000, init),
          "F %s: literals: R4 = 8C900000, clear %08X, R6 = 006F0000 (ends 8CFF0000), then initializer %08X" % (run, clear, init))
    # The single-use literals: no other PC-relative load reads the clear's or the initializer's word.
    other = []
    for a in range(0, len(p) - 2, 2):
        op = u16(p, a)
        if op & 0xf000 == 0xd000:
            w = ((a + 4) & ~3) + 4 * (op & 255)
            if (w == 0x7b820 and a != 0x7b72a) or (w == 0x7b828 and a != 0x7b734): other.append(a)
    check(not other, "F %s: no other MOV.L reads the clear's or the initializer's literal" % run)
    check(u16(p, 0x7b792) == 0x410b and u16(p, 0x7b794) == 0xe400 and u16(p, 0x7b792 - 10) == 0x410b and u16(p, 0x7b792 - 8) == 0xe808,
          "F %s: rule D10's call at 8C08B792: JSR @R1 / MOV #0,R4 after the previous JSR's MOV #8,R8" % run)

# G: Cool Boarders Burrrn (J) T36901M: the early pair and the filled ordinary loader (vmu_native_exit.c), the
# restart call row (native_heap_restart.h and vmu_native_heap.c).
p = P["G1"]
check(len(p) == 1360672, "G G1: 1,360,672 bytes, the size every Burrrn row names")
check(u16(p, 0xcea48 + 114) != 0, "G G1: the loader at file 0xCEA48 has a non-zero halfword at +114 (%04X)" % u16(p, 0xcea48 + 114))
# The call row {startup slot 8C07BB58, second slot 8C07BC64, load 8C07BC08 into R3, return 8C07BC16, delay 7420}:
# both slots hold the same DIRECT32 initializer; the load reads the second slot; JSR @R3 with ADD #32,R4 in its slot.
d316 = u16(p, at(0x8c07bc08))
lit = ((0x8c07bc08 + 4) & ~3) + 4 * (d316 & 255)
check(d316 & 0xff00 == 0xd300 and lit == 0x8c07bc64, "G G1: 8C07BC08 is MOV.L @(disp,PC),R3 reading the second slot 8C07BC64")
check(u32(p, at(0x8c07bb58)) == u32(p, at(0x8c07bc64)) and 0x8c010000 <= u32(p, at(0x8c07bc64)) < 0x8c010000 + len(p),
      "G G1: the start-up slot 8C07BB58 and the second slot hold the same initializer %08X" % u32(p, at(0x8c07bc64)))
check(u16(p, at(0x8c07bc12)) == 0x430b and u16(p, at(0x8c07bc14)) == 0x7420,
      "G G1: JSR @R3 at 8C07BC12 with ADD #32,R4 (7420) in its delay slot; return 8C07BC16")
# H: Vigilante 8 Second Battle (J) T36501M: the zero tail, the prefix digest and the words family 25 checks.
p = P["H1"]
pre = 3425280
check(len(p) - pre == 131044 and not any(p[pre:-4]) and u32(p, len(p) - 4) == 0xdeaddead,
      "H H1: a 131,044-byte zero tail ending in the DEADDEAD mark (prefix 3,425,280; the accepted zero-tail form)")
check(sha(p[:pre]) == "805f043ac34d13d897f43720ec860a8b432101c7fe45c91daac823c5cbb5a152", "H H1: the prefix's SHA-256 is V8J_DIGEST")
check((u32(p, 0x7f528), u16(p, 0x7f4e6), u32(p, 0x4acd0), u32(p, 0x4ad88), u32(p, 0x2c), u32(p, 0x4ace0)) ==
      (0x8c008300, 0x470b, 0x8c08f4c0, 0x8c08f4c0, 0x8c05acd8, 0x8c05ace4),
      "H H1: the six words family 25 requires (8C008300 vector, JSR, two 8C08F4C0 restart literals, CRT jump)")
check((u16(p, 0x4b54c), u16(p, 0x4b54e), u16(p, 0x4b550), u16(p, 0x4b55e), u16(p, 0x4b560), u16(p, 0x4b562), u32(p, 0x4b564)) ==
      (0xd305, 0x430b, 9, 0x000b, 9, 0, 0x8c05b11c),
      "H H1: the apparent BSR at 8C05B564 is the low half of the literal 8C05B11C after RTS/NOP")
check(u16(p, at(0x8c05b788)) & 0xf000 == 0xd000 and u16(p, at(0x8c05b78a)) & 0xf0ff == 0x400b,
      "H H1: the start row's MOV.L/JSR pair at 8C05B788")

# I: F3 tails. Each whole image ends in a 131,044-byte zero tail; the prefix digests are the kit's rows.
for run, digest in (("I3", "db7188b852d0dd9cee7d1fd52a03ac301b38e1f0c89eb37790f44478cc19a1b1"),
                    ("I2", "b2a6f8929e7d834937bcebb18f3b8fe16e76ebbc2f00e7b8ee2b4c5c0dbb9917"),
                    ("I1", "3eb84a4b43bb2ee7344be188d43a04d76bb25b92d2f1fb26ff7ec35c7d6b5d56")):
    p = P[run]; cut = len(p) - 131044
    check(not any(p[cut:-4]) and u32(p, len(p) - 4) == 0xdeaddead and sha(p[:cut]) == digest, "I %s: zero tail of 131,044 bytes; prefix %d bytes, SHA-256 %s..." % (run, cut, digest[:12]))
for run, cell, lit, store, slot, alloc, heap, ctl in (
        ("I3", 0x8c021c64, 0x8c066d9c, 0x8c066c44, 0x8c066db8, 0x8c02442c, 0x8c066c6e, 0x8c066cbe),
        ("I2", 0x8c04631c, 0x8c0671c0, 0x8c0670be, 0x8c0671dc, 0x8c049540, 0x8c0670ec, 0x8c06711c),
        ("I1", 0x8c04631c, 0x8c067200, 0x8c0670fe, 0x8c06721c, 0x8c049540, 0x8c06712c, 0x8c06715c)):
    p = P[run]
    check(u32(p, at(cell)) == cell + 4 and u32(p, at(lit)) == cell and u32(p, at(lit) + 4) == 0xa0000000 and
          u16(p, at(store)) == 0x2312 and u32(p, at(slot)) == alloc and u16(p, at(heap)) == 0x410b and u16(p, at(ctl)) == 0x410b,
          "I %s: the lock cell, its literals, the in-place store, the allocator slot and the two JSRs (f3_roles)" % run)
# Centipede's stack: a helper at 8C0D616C loads R15 = 8C29D210 (MOV.L; RTS). The function holding the heap call
# (8C066C30) pushes R8 and PR and takes 108 more bytes: 0x74 in all, so the call runs with SP 8C29D19C.
p = P["I3"]
w = ((at(0x8c0d616c) + 4) & ~3) + 4 * (u16(p, at(0x8c0d616c)) & 255)
check(u16(p, at(0x8c0d616c)) & 0xff00 == 0xdf00 and u32(p, w) == 0x8c29d210 and u16(p, at(0x8c0d616e)) == 0x000b,
      "I I3: 8C0D616C MOV.L @(disp,PC),R15 = 8C29D210, then RTS")
check((u16(p, at(0x8c066c32)), u16(p, at(0x8c066c34)), u16(p, at(0x8c066c36))) == (0x2f86, 0x4f22, 0x7f94) and
      0x8c29d210 - 0x74 == 0x8c29d19c, "I I3: the heap call's function pushes R8, PR and ADD #-108: SP 8C29D210 - 0x74 = 8C29D19C")
check(0x8c29d210 < 0x8c010000 + len(p) - 131044, "I I3: that stack lies inside the image prefix, below the pool at 8C31D960")
for run in ("I1", "I2"):
    q = P[run]; s2 = [a for a in range(0, len(q) - 2, 2) if (u16(q, a) & 0xff00) == 0xdf00]
    print("INFO I %s: %d MOV.L @(disp,PC),R15 sites (the Disney rows take no stack window)" % (run, len(s2)))
print("FAILS", fails)
sys.exit(1 if fails else 0)
