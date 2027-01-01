#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What a search of Quake III's game program shows, for docs/pack-quake3-cdda-spec.md.

usage: facts.py FILES > outputs/facts.txt

FILES is the unpacked folder of the owner's files (IP.BIN, QUAKE3/Q3_USA.BIN, QUAKE3/INTRO.BIN and the
two AUDIO64.DRV). Read in place. Every line is an address, a count, a size, a hash or an answer; no
program code and no disc data is printed. Most facts have a check that stops the script if it is not so.
"Loads" are MOV.L instructions that read a literal word; a load found in data would show too.
"""
import hashlib
import os
import struct
import sys

BASE = 0x8C010000


class Program:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        self.loads_of = {}
        self.calls_of = {}
        for a in range(0, len(self.d) - 1, 2):
            op = self.h(BASE + a)
            if op >> 12 == 0xD:
                at = ((BASE + a + 4) & ~3) + 4 * (op & 255)
                if at - BASE + 4 <= len(self.d):
                    self.loads_of.setdefault(self.w(at), []).append(BASE + a)
            if op >> 12 == 0xB:
                disp = (op & 0xFFF) - (0x1000 if op & 0x800 else 0)
                self.calls_of.setdefault(BASE + a + 4 + 2 * disp, []).append(BASE + a)

    def h(self, a):
        return struct.unpack_from("<H", self.d, a - BASE)[0]

    def w(self, a):
        return struct.unpack_from("<I", self.d, a - BASE)[0]

    def lit(self, a):
        """The value a MOV.L or MOV.W @(disp,PC) at a loads."""
        op = self.h(a)
        if op >> 12 == 0xD:
            return self.w(((a + 4) & ~3) + 4 * (op & 255))
        assert op >> 12 == 0x9, "%08X" % a
        return self.h(a + 4 + 2 * (op & 255))

    def loads(self, value):
        return self.loads_of.get(value, [])

    def reached(self, entry):
        return sorted(self.loads(entry) + self.calls_of.get(entry, []))

    def flow(self, roots):
        """The halfwords a walk of the code reaches from roots: fall-through, branches, calls, and every
        even address inside the file that a reached MOV.L loads (taken as code: more is reached than runs)."""
        end, seen, todo = BASE + len(self.d), set(), list(roots)
        while todo:
            a = todo.pop()
            while BASE <= a < end - 1 and a % 2 == 0 and a not in seen:
                seen.add(a)
                op, target = self.h(a), None
                if op >> 12 in (0xA, 0xB):
                    target = a + 4 + 2 * ((op & 0xFFF) - (0x1000 if op & 0x800 else 0))
                elif op & 0xFF00 in (0x8900, 0x8B00, 0x8D00, 0x8F00):
                    target = a + 4 + 2 * ((op & 0xFF) - (0x100 if op & 0x80 else 0))
                elif op >> 12 == 0xD:
                    at = ((a + 4) & ~3) + 4 * (op & 255)
                    if at - BASE + 4 <= len(self.d):
                        target = self.w(at)
                if target is not None and BASE <= target < end and target % 2 == 0:
                    todo.append(target)
                if op >> 12 == 0xA or op in (0x000B, 0x002B) or op & 0xF0FF in (0x402B, 0x0023):
                    seen.add(a + 2)     # BRA, RTS, RTE, JMP, BRAF: the delay slot, then no fall-through
                    break
                a += 2
        return seen

    def words(self, value):
        return [BASE + i for i in range(0, len(self.d) - 3, 4) if struct.unpack_from("<I", self.d, i)[0] == value]

    def text(self, a):
        return self.d[a - BASE:self.d.index(b"\0", a - BASE)].decode("latin1")


def show(title, places):
    print("  %s: %s" % (title, " ".join("%08X" % a for a in places) or "nowhere"))
    return places


def main(files):
    q = Program(os.path.join(files, "QUAKE3", "Q3_USA.BIN"))
    i = Program(os.path.join(files, "QUAKE3", "INTRO.BIN"))

    print("== the start")
    assert q.lit(0x8C01001A) == 0x8C118340 and q.h(0x8C01001C) == 0x402B
    print("  the entry 8C010000 jumps to the start code 8C118340")
    assert q.lit(0x8C11834A) == 0x8C00C000 and q.lit(0x8C118348) == 0x8C00F400
    print("  it fills 8C00C000-8C00F400 with a marker (the console's usual stack area), then clears and copies its data")
    begin, end = q.lit(0x8C1183AC), q.lit(0x8C1183AE)
    assert (begin, end) == (0x8C14DA88, 0x8C14DA94) and q.h(0x8C1183B4) == 0x2540
    print("  the clearing loop at 8C1183B4 runs from the address in %08X (%08X) to the address in %08X (%08X)" % (
        begin, q.w(begin), end, q.w(end)))
    assert show("loads of the end word's address %08X" % end, q.loads(end)) == [0x8C05505E, 0x8C1183AE]
    assert show("words that hold the end address %08X itself" % q.w(end), q.words(q.w(end))) == [end]
    assert q.lit(0x8C11835E) == 0x8C0559D6
    print("  then it calls the main routine 8C0559D6")
    assert q.lit(0x8C0559DA) == 0x8D000000 and q.lit(0x8C0559D8) == 0x8C057964 and q.lit(0x8C0559E0) == 0x8C054FEA
    print("  the main routine first moves the stack to 8D000000 (routine 8C057964), then calls the start-up 8C054FEA")
    assert show("the start-up 8C054FEA is reached from", q.reached(0x8C054FEA)) == [0x8C0559E0]
    assert show("the main routine 8C0559D6 is reached from", q.reached(0x8C0559D6)) == [0x8C11835E]

    print("== the start-up's memory steps, in this order")
    assert (q.h(0x8C055058) >> 12, q.h(0x8C05505A), q.h(0x8C05505C)) == (0xD, 0x430B, 0x0009)
    assert q.lit(0x8C055058) == 0x8C11C208
    print("  8C055058: load of the word at 8C055174 (8C11C208), call, empty delay slot: the start of the hardware")
    assert q.lit(0x8C05505E) == end and q.lit(0x8C055062) == 0x8CFF0000 and q.lit(0x8C05506A) == 0x8C11B720
    assert q.h(0x8C055066) >> 8 == 0x95 and q.lit(0x8C055066) == 0x4000 and q.h(0x8C055072) == 0x64E3
    print("  8C05505E: the end word, rounded up to 32, is the pool's start; 8C055062: the level memory's top, 8CFF0000")
    print("  8C055070: the pool starts there with 4000h bytes (routine 8C11B720); the level memory begins 4000h higher")
    assert show("loads of the pool routine 8C11B720", q.loads(0x8C11B720)) == [0x8C05506A]
    assert show("loads of the top 8CFF0000", q.loads(0x8CFF0000)) == [0x8C055062]
    assert show("the level memory's start routine 8C0746B8 is reached from", q.reached(0x8C0746B8)) != []

    print("== the launcher's notes, 8C0080F0-8C0080FD")
    assert show("loads of 8C0080F0 (the folder)", q.loads(0x8C0080F0)) == [0x8C118D86]
    assert show("loads of 8C0080FC (the flag)", q.loads(0x8C0080FC)) == [0x8C11DFA8]
    assert show("loads of 8C0080FD (the first audio track)", q.loads(0x8C0080FD)) == []
    assert show("loads of 8C0080FE", q.loads(0x8C0080FE)) == [0x8C11DFB8]
    cell = q.lit(0x8C118D8C)
    assert cell == 0x8C52E158 and q.lit(0x8C118D8A) == 0x8C52E140
    assert show("the disc library keeps them at 8C52E140; loads of its pointer %08X" % cell, q.loads(cell)) == [
        0x8C118D8C, 0x8C119150, 0x8C11962A]
    assert (q.h(0x8C119162), q.h(0x8C119164)) == (0x60A1, 0x8801) and (q.h(0x8C119632), q.h(0x8C119634)) == (0x6041, 0x8801)
    assert (q.h(0x8C11963A), q.h(0x8C11963E)) == (0x8541, 0x75FC)
    print("  8C119150: a path that begins with a slash takes the folder only if the flag is 1")
    print("  8C11962A: a CD track request adds (first audio track - 4) to both tracks only if the flag is 1")
    a, b = i.lit(0x8C01044E), i.lit(0x8C01044C)
    assert i.lit(0x8C01044A) == 0x8C01234A and i.h(0x8C010452) == 0xE604
    print("  the intro starts the game with: path length %d, folder %r, first audio track %d" % (len(i.text(a)), i.text(b), i.h(0x8C010452) & 255))
    assert i.text(b) == "\\" and i.text(a).upper().endswith("Q3_USA.BIN")
    print("  so on the disc the folder is the root and the shift is 4 - 4 = 0: the same files and tracks as with the flag not 1")

    print("== the way out")
    assert q.lit(0x8C11DFA8) == 0x8C0080FC and q.h(0x8C11DFB4) == 0x8801
    assert q.lit(0x8C11DFD6) == 0x8C0000E0 and q.h(0x8C11DFDC) == 0xE401 and q.h(0x8C11DFD4) == 0xE403
    print("  8C11DFA8: flag 1 asks the firmware to restart the disc (3); anything else asks for its menu (1)")
    show("the exit routine 8C11DFA8 is reached from", q.reached(0x8C11DFA8))

    print("== the sounds")
    assert q.lit(0x8C050FA0) == 0x8C2D6F58 and q.h(0x8C050FA2) == 0xE630 and q.h(0x8C050FB4) == 0x124B
    assert q.lit(0x8C050FE4) == 0x8C2D7858 and q.lit(0x8C050FE2) == 0x300 and q.h(0x8C050FE0) == 0x6563 and q.h(0x8C050FEE) == 0x145B
    print("  table 1 at 8C2D6F58: 48 records of 48 bytes, sound channels 0 to 47 (set at 8C050FA0)")
    print("  table 2 at 8C2D7858: 16 records of 48 bytes, sound channels 48 to 63 (set at 8C050FE0)")
    assert q.h(0x8C050816) == 0xE010 and q.lit(0x8C050818) == 0x8C2D7858
    assert q.h(0x8C050842) == 0x7E01 and q.h(0x8C050844) == 0x3E03
    r0 = [a for a in range(0x8C050818, 0x8C05084C, 2) if q.h(a) >> 12 in (0x6, 0xE, 0xD, 0x9) and (q.h(a) >> 8 & 15) == 0 and q.h(a) >> 12 != 0x6]
    assert not r0, r0
    print("  8C050810 picks a record of table 2: the first 16 (the number at 8C050816), compared at 8C050844; R0 has no other use in the loop")
    assert show("that routine is reached from", q.reached(0x8C050810)) == [0x8C050BB6]
    show("loads of table 2's address", q.loads(0x8C2D7858))
    assert q.loads(0x8C2D7858) == [0x8C050818, 0x8C050B10, 0x8C050D6C, 0x8C050FE4, 0x8C05444A]
    assert show("the library's channel open 8C0B9BAC is reached from", q.reached(0x8C0B9BAC)) == [0x8C054262, 0x8C0E09B8]
    assert q.h(0x8C054268) == 0x54EB
    print("  8C054262 (the game's one call): the channel is the record's word 44")
    assert q.h(0x8C054204) == 0xC840 and q.h(0x8C054206) == 0x8D17
    print("  8C0541F2 (stop one record) calls the library only for a record that was opened (bit 40h); 8C050D74 skips an unused record")
    voice = [0x8C0E0864, 0x8C0E073E, 0x8C0E057C, 0x8C0E0634]
    assert q.calls_of.get(voice[0]) == [0x8C0E083C] and q.calls_of.get(voice[1]) == [0x8C0E0620, 0x8C0E0662]
    assert not any(q.loads(a) for a in voice)
    near = q.flow([BASE])
    wide = q.flow([BASE] + [v for v in (q.w(BASE + i) for i in range(0, len(q.d) - 3, 4))
                            if BASE <= v < BASE + len(q.d) and v % 2 == 0])
    assert 0x8C054262 in near and 0x8C050816 in near and 0x8C053EC0 in near
    assert not any(a in wide for a in voice + [0x8C0E09B8, 0x8C0E083C, 0x8C0E0620, 0x8C0E0662])
    print("  8C0E09B8 lies in the sound library's own voice layer (its play routine, entry 8C0E0864, called from"
          " 8C0E073E, that from 8C0E057C and 8C0E0634)")
    print("  a walk of the code from the program's entry reaches %d of its %d halfwords, the game's own open"
          " at 8C054262 among them, and none of those four routines" % (len(near), len(q.d) // 2))
    print("  the same walk started also at every address-like word of the file reaches %d halfwords,"
          " and none of those four routines: the voice layer's play routine is not used" % len(wide))

    print("== the CD music")
    assert q.lit(0x8C053EC0) == 0x8C11A908 and q.h(0x8C053EC2) == 0xE60F
    assert q.h(0x8C053E94) == 0x70FF and q.h(0x8C053E9C) == 0xC90F and q.h(0x8C053EB2) == 0x7E04
    print("  8C053E7C plays track ((n - 1) and 15) + 4, so 4 to 19, first = last, with the repeat count 15")
    show("it is reached from", q.reached(0x8C053E7C))
    assert show("the disc library's play call 8C11A908 is reached from", q.reached(0x8C11A908)) == [0x8C053EC0]
    show("the sound library's CD volume 8C0BAA88 is reached from", q.reached(0x8C0BAA88))
    show("the sound library's CD balance 8C0BAB0C is reached from", q.reached(0x8C0BAB0C))

    print("== the sound driver")
    assert q.lit(0x8C05454E) == 0x8C0BB5D8
    print("  the game reads the driver file itself and starts it at 8C05454E (library routine 8C0BB5D8)")
    assert show("the driver's start routine 8C0BB5D8 is reached from", q.reached(0x8C0BB5D8)) == [0x8C05454E]
    assert show("the game's sound start 8C0544E0, which holds that call, is reached from", q.reached(0x8C0544E0)) == [0x8C055226]
    ends = [a for a in sorted(near) if a > 0x8C054FEA and q.h(a) == 0x000B][:1]
    assert ends == [0x8C055244] and 0x8C0550F0 < 0x8C055226 < ends[0] and 0x8C055226 in near
    print("  8C055226 lies in the start-up itself (its first return is at 8C055244), after the level memory's"
          " start: the driver is started once")
    # A sound's place in sound memory: the game's own running address (the word R12 points to), kept in
    # the record's word 32, then moved on by the size rounded up to 4. The bytes come from main memory.
    assert q.lit(0x8C0541D0) == 0x8C0BAEFA and q.h(0x8C0541D6) == 0x64C2 and q.h(0x8C0541CE) == 0x1E38
    copies = show("the sound library's copy into sound memory 8C0BAEFA is loaded at", q.reached(0x8C0BAEFA))
    assert copies == [0x8C0541D0, 0x8C0BB81C, 0x8C0CE946, 0x8C0E1B9E]
    assert [a for a in copies if a in near] == [0x8C0541D0, 0x8C0BB81C] and 0x8C0BB5D8 < 0x8C0BB81C < 0x8C0BB8E4
    print("  the walk from the entry reaches two of them: 8C0541D0, the game's one call, and 8C0BB81C, inside the"
          " driver's start routine")
    print("  8C0541D0: to the game's own running place in sound memory, from a buffer in main memory that its"
          " caller hands in")
    for name in (os.path.join("QUAKE3", "BASEQ3", "SYSTEM", "AUDIO64.DRV"), os.path.join("QUAKE3", "INTRO", "AUDIO64.DRV")):
        blob = open(os.path.join(files, name), "rb").read()
        print("  %s: %d bytes, SHA-256 %s" % (name.replace(os.sep, "/"), len(blob), hashlib.sha256(blob).hexdigest()))

    print("== the timers (loads of each register's address; not every load is reached in play)")
    for name, reg in (("timer 0 control", 0xFFD80010), ("timer 1 control", 0xFFD8001C), ("timer 2 control", 0xFFD80028), ("start register", 0xFFD80004)):
        show(name, q.loads(reg))


main(sys.argv[1])
