# SPDX-License-Identifier: GPL-3.0-only
"""The memory-fit rows of reader sm2: games that load sounds straight into sound memory, and two that lack room.

usage: python3 -I rows.py [--rows FILE] [ID ...]

The same change as in ../cdda-sound-memory-games-study/read_rows.py, for five more programs. All of them have the same
Sega sample routine. It reads every whole sector with one request straight to the place that the caller names, and only
a file's last piece through a buffer of its own. Our body takes every sector through that buffer, and from there to its
place: into sound memory with the sound library's own writer, into main memory with the game's own copy routine.

  - NFL Blitz 2000, three programs: one routine, the registers of Hydro Thunder (Europe). That study's code, unchanged.
  - NFL Blitz 2001 and Arabian Nights: the same source from another compiler. Its buffer lies at a fixed address, and it
    takes the library's hold on the disc before its reads and gives it back after them. SOURCE_G keeps both.

The writer is the sound library's own in each program (acG2Write; in NFL Blitz 2000 V2.000 it is called _acUtilMemCpy).
NFL Blitz 2000 V1.002's library has no checked one: its _acUtilMemCpy is the plain longword loop with which it installs
its driver in sound memory. Hydro Thunder V1.002 loads its sounds with the same kind of loop.

Two programs have no room for the reader's 0x47000 bytes, so one number of each changes, here named "numbers":
  - Arabian Nights: its drawing lists get 65,536 bytes less of 6,560,000. All of them come from the opaque list.
  - Record of Lodoss War (Japan): its main block gets 294,912 bytes less of 10,198,880. The number is what the block
    leaves of the pool.

Prints addresses, counts and our own halfwords only. --rows FILE writes the catalog rows, which hold the programs' old
halfwords too: give a path outside the repository's evidence. GAMES is a list of folders, separated by colons, that hold
the programs as ID-NAME/1ST_READ.BIN. KUI_SH names the folder with sh-elf-as, sh-elf-nm and sh-elf-objcopy.
"""
import glob
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "cdda-sound-memory-games-study"))
sys.dont_write_bytecode = True
from read_rows import COPY_WRITER, END_A, FIRST, START_A, indexed  # noqa: E402

TOOLS = os.environ.get("KUI_SH", os.path.join(ROOT, ".deps/sh-elf/bin"))
BASE = 0x8C010000

BLITZ = dict(two="r5", rem="r13", chunk="r8", buf="r11", dest="r10", **indexed("r12", "r9"))
# r8 holds 2048, r12 the destination, r13 the routine's own buffer, r6 the size. {index} holds the file's number.
SOURCE_G = """
        mov     r6,{rem}                ! bytes still to read
        add     #31,r13                 ! the routine's own buffer, on a 32 byte line
        mov     #-32,r0
        and     r0,r13
        mov.l   LOCK,r0
        jsr     @r0                     ! the library's hold on the disc, as before the routine's own reads
        mov     #1,r4
        mov.l   TABLE,r0
        shll2   {index}
        mov.l   @(r0,{index}),{index}   ! the file's handle
1:      cmp/hs  r8,{rem}
        bt      2f
        mov     {rem},r8                ! the last, shorter piece
2:      mov     {index},r4
        mov     r13,r6
        mov.l   READ,r3
        jsr     @r3                     ! gdFsRead(handle, 1, buffer)
        mov     #1,r5
        tst     r0,r0
        bf      FAIL
""" + COPY_WRITER.format(dest="r12", buf="r13") + """
        jsr     @r3                     ! copy(destination, buffer, piece)
        mov     r8,r6
        add     r8,r12
        sub     r8,{rem}
        tst     {rem},{rem}
        bf      1b
        bra     DONE
        nop
"""


def blitz_2000(name, size, crc, product, version, area, by, table, writer):
    """One routine, moved by `by` bytes: V2.000's addresses."""
    return dict(name=name, size=size, crc=crc, product=product, version=version, area=area,
                entry=0x8C0BA200 + by, fail=0x8C0BA340 + by, done=0x8C0BA35E + by, table=table,
                marks=dict(READ=0x8C0BA30C + by, COPY=0x8C0BA3AC + by, WRITE=0x8C0BA304 + by), writer=writer,
                piece=(0x8C0BA280 + by, 0x8C0BA300 + by, (FIRST + START_A + COPY_WRITER + END_A).format(**BLITZ)))


# writer: the address that the unused literal WRITE is pointed at (it held a divide helper of the replaced code).
# piece: (address, first address that it may not reach, source).
PROGRAMS = {
    "030": blitz_2000("nfl_blitz_2000_v2000", 2510532, 0x8781A65E, "T-9703N", "V2.000", "U", 0, 0x8C4A4928, 0x8C0C0886),
    "031": blitz_2000("nfl_blitz_2000_v1002", 2525092, 0x3209E0DF, "T-9703N", "V1.002", "U", 0x1520, 0x8C4A8A68, 0x8C0C1500),
    "029": blitz_2000("nfl_blitz_2000_eu", 2521060, 0xF58D2338, "T-9703D-50", "V1.006", "E", 0x40, 0x8C4A7248, 0x8C0BF650),
    "032": dict(name="nfl_blitz_2001_us", size=1955320, crc=0x247C466E, product="T9712N", version="V1.001", area="U",
                entry=0x8C115AC0, fail=0x8C115BA6, done=0x8C115BD2, table=0x8C433380,
                marks=dict(READ=0x8C115C04, COPY=0x8C115C0C, WRITE=0x8C115BFC, LOCK=0x8C115C00, TABLE=0x8C115BF4),
                writer=0x8C11C0F0, piece=(0x8C115AFE, 0x8C115B54, SOURCE_G.format(rem="r10", index="r11"))),
    "039": dict(name="arabian_nights_us", size=759680, crc=0x2555B9C2, product="T41405N", version="V1.001", area="U",
                entry=0x8C0A63C0, fail=0x8C0A64C4, done=0x8C0A64F0, table=0x8C0F1150,
                marks=dict(READ=0x8C0A6520, COPY=0x8C0A6528, WRITE=0x8C0A6518, LOCK=0x8C0A651C, TABLE=0x8C0A6510),
                writer=0x8C0AF4F0, piece=(0x8C0A6400, 0x8C0A6448, SOURCE_G.format(rem="r11", index="r10")),
                # its opaque drawing list, in longwords a frame (570,000 of 820,000 for all lists, and two frames)
                numbers=[(0x8C069498, 0x0008B290, 0x00089290)]),
}
# Programs that change a number only: (address, old word, new word).
NUMBERS = {
    "984": dict(name="lodoss_war_jp", size=3483108, crc=0x55D54262, product="T27903M", version="V1.001", area="J",
                # what its main block leaves of the pool for the drawing lists
                numbers=[(0x8C01073C, 0x000E0B84, 0x00128B84)]),
}


def find(ident):
    """The folder of a program, by the number that its name begins with."""
    for folder in os.environ.get("GAMES", "").split(":"):
        for path in sorted(glob.glob(os.path.join(folder, ident + "-*", "1ST_READ.BIN"))):
            return path
    sys.exit(f"{ident}: no 1ST_READ.BIN under GAMES")


def program(ident):
    p = {**PROGRAMS, **NUMBERS}[ident]
    with open(find(ident), "rb") as f:
        data = f.read()
    if len(data) != p["size"] or zlib.crc32(data) & 0xFFFFFFFF != p["crc"]:
        sys.exit(f"{ident}: not the program this script knows")
    return p, data


def word(data, address):
    return struct.unpack_from("<I", data, address - BASE)[0]


def assemble(p):
    """Our code, assembled at its address, and every word that changes: [(address, halfwords)]."""
    out = [(a, struct.unpack("<2H", struct.pack("<I", new))) for a, _, new in p.get("numbers", ())]
    if "piece" not in p:
        return out
    address, end, source = p["piece"]
    marks = dict(p["marks"], FAIL=p["fail"], DONE=p["done"])
    first = address & ~3
    text = [".section .text,\"ax\"", ".align 2", f"        .org {address - first:#x}", source, "over:"]
    for name, at in sorted(marks.items(), key=lambda x: x[1]):
        text += [f"        .org {at - first:#x}", f"{name}:"]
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
    body = image[address - first:where["over"]]
    if address + len(body) > end:
        sys.exit(f"{p['name']}: the code does not fit")
    return [(address, struct.unpack(f"<{len(body) // 2}H", body)),
            (p["marks"]["WRITE"], struct.unpack("<2H", struct.pack("<I", p["writer"])))] + out


def rows(p, data):
    """(offset, old, new) for every halfword that changes."""
    for address, old, _ in p.get("numbers", ()):
        if word(data, address) != old:
            sys.exit(f"{p['name']}: {address:08X} does not hold {old:08X}")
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
    return bytes(image)


def main():
    args = sys.argv[1:]
    listing = None
    if args[:1] == ["--rows"]:
        listing, args = args[1], args[2:]
    lists, profiles = [], []
    for ident in args or [*PROGRAMS, *NUMBERS]:
        p, data = program(ident)
        code, edits = assemble(p), rows(p, data)
        digest = hashlib.sha256(b"".join(struct.pack("<IH", BASE + o, n) for o, _, n in edits)).hexdigest()[:16]
        print(f"{p['name']} ({p['product']} {p['version']} {p['area']}, {p['size']} bytes, {p['crc']:08X}): "
              f"{len(edits)} halfwords, sha256 {digest}")
        if "piece" in p:
            m = p["marks"]
            print(f"  routine {p['entry']:08X}; calls gdFsRead {word(data, m['READ']):08X}, memcpy {word(data, m['COPY']):08X}"
                  + (f", the hold {word(data, m['LOCK']):08X}" if "LOCK" in m else "")
                  + f", the writer {p['writer']:08X} (literal {m['WRITE']:08X}, was {word(data, m['WRITE']):08X})"
                  + f"; fail {p['fail']:08X}, done {p['done']:08X}")
        for address, old, new in p.get("numbers", ()):
            print(f"  {address:08X}: {old:08X} becomes {new:08X}")
        for address, body in code[:1] if "piece" in p else []:
            print(f"  {address:08X}: " + " ".join(f"{h:04x}" for h in body))
        lists.append(f"static const struct kui_game_vga_edit kui_memory_fit_{p['name']}[] = {{")
        lists += [f"    {{0x{o:06x}, 0x{a:04x}, 0x{b:04x}}}," for o, a, b in edits]
        lists.append("};")
        profiles.append(f'    {{"{p["product"]}", "{p["version"]}", \'{p["area"]}\', {p["size"]}u, 0x{p["crc"]:08x}u,\n'
                        f'        kui_memory_fit_{p["name"]},\n'
                        f'        sizeof(kui_memory_fit_{p["name"]}) / sizeof(kui_memory_fit_{p["name"]}[0]),\n'
                        f'        NULL, 0, NULL, 0}},')
    if listing:
        with open(listing, "w") as f:
            f.write("\n".join(lists + profiles) + "\n")


if __name__ == "__main__":
    main()
