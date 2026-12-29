# SPDX-License-Identifier: GPL-3.0-only
"""The memory-fit rows that make a game read a file one sector at a time.

usage: python3 -I read_rows.py [--rows FILE] [ID ...]

Five games read their sound banks straight into sound memory with the same
Sega sample routine. Each entry below names, for one exact program, where
that routine's body starts, the registers it holds there, and the addresses
it already calls. The replacement body is our own code: every sector goes to
the routine's own stack buffer (as a file's last, partial sector does today)
and from there to its destination, in sound memory with the sound library's
own checked writer, in main memory with the game's own copy routine.
Hydro Thunder V1.002's library has no such writer and copies its driver to
sound memory with a plain longword loop; there the game's copy routine, the
same loop, does both.

Prints addresses, counts and our own halfwords only. --rows FILE writes the
catalog rows, which hold the program's old halfwords too: give a path outside
the repository's evidence.

B2_CORPUS is the folder that holds games/. KUI_SH names the folder with
sh-elf-as, sh-elf-nm and sh-elf-objcopy (default: the main checkout's).
"""
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import zlib

CORPUS = os.environ.get("B2_CORPUS", "")
TOOLS = os.environ.get("KUI_SH", "/home/user/K-UI-NeXT/.deps/sh-elf/bin")
BASE = 0x8C010000

# Optimised builds: count, buffer, destination and handle live in registers.
START_A = """
        mov     {two},{chunk}           ! 2048, which the routine has loaded
        add     #31,{buf}               ! the routine's own buffer, on a 32 byte line
        mov     #-32,r0
        and     r0,{buf}
1:      cmp/hs  {chunk},{rem}
        bt      2f
        mov     {rem},{chunk}           ! the last, shorter piece
2:      {handle}
        mov     {buf},r6
        mov.l   READ,r3
        mov     #1,r5
        jsr     @r3                     ! gdFsRead(handle, 1, buffer)
        {handle2}
        tst     r0,r0
        bf      FAIL
"""
COPY_WRITER = """
        mov     {dest},r4
        mov.l   COPY,r3                 ! main memory: the game's memcpy
        mov     r4,r0
        shll2   r0
        cmp/pz  r0                      ! bit 29 is set in the sound memory's address only
        bt      3f
        mov.l   WRITE,r3                ! sound memory: the library's acG2Write
3:      mov     {buf},r5
"""
COPY_PLAIN = """
        mov.l   COPY,r3
        mov     {dest},r4
        mov     {buf},r5
"""
END_A = """
        jsr     @r3                     ! copy(destination, buffer, piece)
        mov     {chunk},r6
        add     {chunk},{dest}
        sub     {chunk},{rem}
        tst     {rem},{rem}
        bf      1b
        bra     DONE
        nop
"""
FIRST = "        mov     r6,{rem}                ! bytes still to read\n"
JUMP = "        bra     BODY\n" + FIRST

# Centipede: the same source without optimisation; its state is on the stack.
SOURCE_C = """
        mov     r15,r14
        add     #59,r14                 ! its buffer starts at r15+28
        mov     #-32,r0
        and     r0,r14
        mov.l   @(16,r15),r8            ! 2048, which the routine has stored
1:      mov.l   @(8,r15),r1             ! bytes still to read
        cmp/hs  r8,r1
        bt      2f
        mov     r1,r8                   ! the last, shorter piece
2:      mov.l   TABLE,r1
        mov.l   @r15,r0
        shll2   r0
        mov.l   @(r0,r1),r4
        mov.l   READ,r1
        mov     #1,r5
        jsr     @r1                     ! gdFsRead(handle, 1, buffer)
        mov     r14,r6
        tst     r0,r0
        bf      FAIL
        mov.l   @(4,r15),r4
        mov.l   COPY,r1                 ! main memory: the game's memcpy
        mov     r4,r0
        shll2   r0
        cmp/pz  r0
        bt      3f
        mov.l   WRITE,r1                ! sound memory: the library's acG2Write
3:      mov     r14,r5
        jsr     @r1                     ! copy(destination, buffer, piece)
        mov     r8,r6
        mov.l   @(4,r15),r1
        add     r8,r1
        mov.l   r1,@(4,r15)
        mov.l   @(8,r15),r1
        sub     r8,r1
        mov.l   r1,@(8,r15)
        tst     r1,r1
        bf      1b
        bra     DONE
        nop
"""


def indexed(index, table):
    return {"handle": f"mov     {index},r0", "handle2": f"mov.l   @(r0,{table}),r4"}


ROADSTERS = dict(two="r5", rem="r14", chunk="r9", buf="r13", dest="r12", **indexed("r11", "r10"))
# pieces: (address, first address it may not reach, source). write: the unused
# divide literal that is pointed at acG2Write, and acG2Write's address.
PROGRAMS = {
    "571-T-9702D-50-HYDRO-THUNDER": dict(
        name="hydro_thunder_v1009", size=1888290, crc=0x55E9B520, product="T-9702D-50", version="V1.009", area="E",
        entry=0x8C0990D0, fail=0x8C0991EC, done=0x8C09920A, read=0x8C0991C0, copy=0x8C0992E0, table=0x8C39FE98,
        write=(0x8C0991BC, 0x8C0A1E34), pieces=[(0x8C099126, 0x8C09918A, FIRST + START_A + COPY_WRITER + END_A)],
        regs=dict(two="r5", rem="r13", chunk="r8", buf="r11", dest="r10", **indexed("r12", "r9"))),
    "131-T40602N-CENTIPEDE": dict(
        name="centipede_us", size=3332420, crc=0x711A898A, product="T40602N", version="V1.004", area="U",
        entry=0x8C0ACCEC, fail=0x8C0ACE2C, done=0x8C0ACF7A, read=0x8C0ACE68, copy=0x8C0ACFAC, table_at=0x8C0ACE4C,
        table=0x8C20B43C, write=(0x8C0ACE64, 0x8C162328), pieces=[(0x8C0ACDB0, 0x8C0ACE2C, SOURCE_C)], regs={}),
    "1019-T22901N-ROADSTERS-RC7": dict(
        name="roadsters_us", size=815104, crc=0xF918AAE8, product="T22901N", version="V1.007", area="U",
        entry=0x8C063790, fail=0x8C06387C, done=0x8C063892, read=0x8C0638C8, copy=0x8C0638D0, table=0x8CB62660,
        write=(0x8C0638C4, 0x8C07AF86), regs=ROADSTERS,
        pieces=[(0x8C0637CA, 0x8C063800, JUMP), (0x8C063810, 0x8C06387C, START_A + COPY_WRITER + END_A)]),
    "1018-T22901D-50-ROADSTERS": dict(
        name="roadsters_pal", size=840576, crc=0x702D56A6, product="T22901D 50", version="V1.010", area="E",
        entry=0x8C066FB0, fail=0x8C06709C, done=0x8C0670B2, read=0x8C0670E8, copy=0x8C0670F0, table=0x8CB6A060,
        write=(0x8C0670E4, 0x8C07F516), regs=ROADSTERS,
        pieces=[(0x8C066FEA, 0x8C067020, JUMP), (0x8C067030, 0x8C06709C, START_A + COPY_WRITER + END_A)]),
    "573-T-9702N-HYDRO-THUNDER": dict(
        name="hydro_thunder_v1002", size=1922582, crc=0x0BD36DCB, product="T-9702N", version="V1.002", area="U",
        entry=0x8C0BA2E4, fail=0x8C0BA3FE, done=0x8C0BA41C, read=0x8C0BA3B4, copy=0x8C0BA44C, table=None,
        write=None, pieces=[(0x8C0BA358, 0x8C0BA396, FIRST + START_A + COPY_PLAIN + END_A)],
        regs=dict(two="r4", rem="r13", chunk="r9", buf="r11", dest="r12", handle="", handle2="mov     r10,r4")),
}
# The later US pressing V1.020 of Hydro Thunder holds the PAL program byte for byte
# (include/kui/game_vga_catalog.inc names its size and digest): same rows, one more name.
ALSO = {"571-T-9702D-50-HYDRO-THUNDER": [("T-9702N", "V1.020", "U")]}


def program(ident):
    p = PROGRAMS[ident]
    path = os.path.join(CORPUS, "games", ident, "1ST_READ.BIN")
    with open(path, "rb") as f:
        data = f.read()
    if len(data) != p["size"] or zlib.crc32(data) & 0xFFFFFFFF != p["crc"]:
        sys.exit(f"{ident}: not the program this script knows")
    return p, data


def word(data, address):
    return struct.unpack_from("<I", data, address - BASE)[0]


def assemble(p):
    """Our code, assembled at its address: [(address, halfwords)]."""
    marks = {"READ": p["read"], "COPY": p["copy"], "FAIL": p["fail"], "DONE": p["done"], "BODY": p["pieces"][-1][0]}
    if p["write"]:
        marks["WRITE"] = p["write"][0]
    if "table_at" in p:
        marks["TABLE"] = p["table_at"]
    first = p["pieces"][0][0] & ~3
    places = [(a, 1, f"piece{i}:\n{s.format(**p['regs'])}over{i}:") for i, (a, _, s) in enumerate(p["pieces"])]
    places += [(a, 0, f"{name}:") for name, a in marks.items()]
    text = [".section .text,\"ax\"", ".align 2"]
    for address, _, body in sorted(places, key=lambda x: x[:2]):
        text += [f"        .org {address - first:#x}", body]
    text.append(f"        .org {max(marks.values()) - first + 4:#x}")
    with tempfile.TemporaryDirectory() as tmp:
        source, obj, raw = (os.path.join(tmp, n) for n in ("a.s", "a.o", "a.bin"))
        with open(source, "w") as f:
            f.write("\n".join(text) + "\n")
        subprocess.run([os.path.join(TOOLS, "sh-elf-as"), "-little", "--isa=sh4", "-o", obj, source], check=True)
        table = subprocess.run([os.path.join(TOOLS, "sh-elf-nm"), obj], check=True, capture_output=True, text=True).stdout
        where = {line.split()[2]: int(line.split()[0], 16) for line in table.splitlines() if len(line.split()) == 3}
        subprocess.run([os.path.join(TOOLS, "sh-elf-objcopy"), "-O", "binary", "-j", ".text", obj, raw], check=True)
        with open(raw, "rb") as f:
            image = f.read()
    out = []
    for i, (address, end, _) in enumerate(p["pieces"]):
        body = image[address - first:where[f"over{i}"]]
        if address + len(body) > end:
            sys.exit(f"{p['name']}: piece {i} does not fit")
        out.append((address, struct.unpack(f"<{len(body) // 2}H", body)))
    if p["write"]:
        out.append((p["write"][0], struct.unpack("<2H", struct.pack("<I", p["write"][1]))))
    return out


def rows(p, data):
    """(offset, old, new) for every halfword that changes."""
    out = []
    for address, code in assemble(p):
        for i, new in enumerate(code):
            offset = address - BASE + 2 * i
            old = struct.unpack_from("<H", data, offset)[0]
            if old != new:
                out.append((offset, old, new))
    return sorted(out)


def patched(data, edits):
    image = bytearray(data)
    for offset, old, new in edits:
        if struct.unpack_from("<H", image, offset)[0] != old:
            sys.exit("an old halfword does not match")
        struct.pack_into("<H", image, offset, new)
    return image


def main():
    args = sys.argv[1:]
    listing = None
    if args[:1] == ["--rows"]:
        listing, args = args[1], args[2:]
    catalog = []
    for ident in args or PROGRAMS:
        p, data = program(ident)
        code, edits = assemble(p), rows(p, data)
        digest = hashlib.sha256(b"".join(struct.pack("<IH", BASE + o, n) for o, _, n in edits)).hexdigest()[:16]
        print(f"{ident}: routine {p['entry']:08X}, {len(edits)} rows = {8 * len(edits)} bytes, new halfwords sha256 {digest}")
        print(f"  calls gdFsRead {word(data, p['read']):08X}, memcpy {word(data, p['copy']):08X}"
              + (f", acG2Write {p['write'][1]:08X} (literal {p['write'][0]:08X}, was {word(data, p['write'][0]):08X})" if p["write"] else "")
              + f"; fail {p['fail']:08X}, done {p['done']:08X}")
        for address, body in code:
            print(f"  {address:08X}: " + " ".join(f"{h:04x}" for h in body))
        catalog.append(f"static const struct kui_game_vga_edit kui_memory_fit_{p['name']}[] = {{")
        catalog += [f"    {{0x{o:06x}, 0x{a:04x}, 0x{b:04x}}}," for o, a, b in edits]
        catalog.append("};")
        for product, version, area in [(p["product"], p["version"], p["area"])] + ALSO.get(ident, []):
            catalog.append(f'/* profile */ {{"{product}", "{version}", \'{area}\', {p["size"]}u, 0x{p["crc"]:08x}u, '
                           f'kui_memory_fit_{p["name"]}, {len(edits)}u, NULL, 0u, NULL, 0u}},')
    if listing:
        with open(listing, "w") as f:
            f.write("\n".join(catalog) + "\n")


if __name__ == "__main__":
    main()
