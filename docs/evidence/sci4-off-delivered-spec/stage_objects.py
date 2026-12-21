#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The objects of two builds' stages, section by section (host only).

usage: stage_objects.py TREE_A DIR_A TREE_B DIR_B

DIR_x is the module directory inside TREE_x (it holds stage.map). Every
object stage.map names is read with sh-elf-objdump as compiled, before the
link: each allocated section's bytes and its relocations (offset, type, the
symbol and addend; a reference to a string section is replaced by the string
it points at, so a string that moved inside its pool does not count). An
object is "same" when every such section is the same in both trees. For an
object that differs, the sections that differ are named; with
-ffunction-sections a .text.NAME section is one function.

Nothing is linked or run. Exit 0 always: this is a listing, not a gate."""
import re
import struct
import subprocess
import sys
from pathlib import Path


def sections(path):
    """{section name: (bytes, [(offset, type, target)])} of one object."""
    data = Path(path).read_bytes()
    assert data[:6] == b"\x7fELF\x01\x01", path
    shoff, = struct.unpack_from("<I", data, 32)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", data, 46)
    heads = [struct.unpack_from("<10I", data, shoff + i * shentsize) for i in range(shnum)]
    names_at = heads[shstrndx][4]

    def text(offset, base):
        end = data.index(b"\0", base + offset)
        return data[base + offset:end].decode()

    names = [text(h[0], names_at) for h in heads]
    body = {i: (b"" if h[1] == 8 else data[h[4]:h[4] + h[5]]) for i, h in enumerate(heads)}
    symtab = next(i for i, h in enumerate(heads) if h[1] == 2)
    strtab = heads[heads[symtab][6]][4]
    symbols = []
    for at in range(heads[symtab][4], heads[symtab][4] + heads[symtab][5], 16):
        name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", data, at)
        symbols.append((text(name, strtab), value, info & 15, shndx))
    out = {}
    for i, h in enumerate(heads):
        if not h[2] & 2 or h[1] not in (1, 8):  # SHF_ALLOC; PROGBITS or NOBITS
            continue
        out[names[i]] = [body[i] if h[1] == 1 else b"\0" * 0 + struct.pack("<I", h[5]), []]
    for i, h in enumerate(heads):
        if h[1] != 4:  # SHT_RELA
            continue
        target = names[h[7]]
        if target not in out:
            continue
        for at in range(h[4], h[4] + h[5], 12):
            offset, info, addend = struct.unpack_from("<IIi", data, at)
            name, value, kind, shndx = symbols[info >> 8]
            if kind == 3:  # a section symbol: name it, and read a string where it is one
                section = names[shndx]
                if section.startswith(".rodata.str") or ".str" in section:
                    end = body[shndx].find(b"\0", addend)
                    where = (section.rsplit(".", 1)[0], body[shndx][addend:end])
                else:
                    where = (section, addend)
            elif shndx and shndx < 0xff00 and name.startswith(".L"):
                where = (names[shndx], value + addend)
            else:
                where = (name, addend)
            out[target][1].append((offset, info & 255, where))
    return {name: (value[0], sorted(value[1], key=repr)) for name, value in out.items()}


def objects(tree, directory):
    names = re.findall(r"build/[A-Za-z0-9_./-]*\.o", (Path(tree) / directory / "stage.map").read_text())
    return sorted(set(names))


tree_a, dir_a, tree_b, dir_b = sys.argv[1:5]
a_objects, b_objects = objects(tree_a, dir_a), objects(tree_b, dir_b)
strip = lambda name, directory: name.replace(directory + "/", "<module>/")
pairs = {strip(n, dir_a): [n, None] for n in a_objects}
for n in b_objects:
    pairs.setdefault(strip(n, dir_b), [None, None])[1] = n
same = 0
for key in sorted(pairs):
    a, b = pairs[key]
    if a is None or b is None:
        print("%-52s only in %s" % (key, "A" if b is None else "B"))
        continue
    sa, sb = sections(Path(tree_a) / a), sections(Path(tree_b) / b)
    differing = sorted(n for n in set(sa) | set(sb) if sa.get(n) != sb.get(n))
    if not differing:
        same += 1
        print("%-52s same (%d sections)" % (key, len(sa)))
        continue
    functions = [n for n in set(sa) | set(sb) if n.startswith(".text")]
    print("%-52s DIFFERS in %d of %d sections (%d of %d code sections)" % (
        key, len(differing), len(set(sa) | set(sb)),
        len([n for n in differing if n.startswith(".text")]), len(functions)))
    for n in differing:
        how = "only in A" if n not in sb else "only in B" if n not in sa else (
            "%d and %d bytes" % (len(sa[n][0]), len(sb[n][0])) if len(sa[n][0]) != len(sb[n][0]) else
            "bytes differ" if sa[n][0] != sb[n][0] else "references differ")
        print("    %-48s %s" % (n, how))
print("%d of %d objects are the same in both trees" % (same, len(pairs)))
