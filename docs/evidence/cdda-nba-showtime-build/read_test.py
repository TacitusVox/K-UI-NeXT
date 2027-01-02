# SPDX-License-Identifier: GPL-3.0-only
"""NBA Showtime's sound loading routine and the head of its start-up, before and after the rows of rows.py.

usage: python3 -I read_test.py     (GAMES and KUI_SH as for rows.py)

As read_test.py of ../cdda-sound-memory-2-build, whose machine this uses. The routine, the game's own memcpy and the
sound library's writer run as the program has them. Answered here: the disc library's read (gdFsRead), the divide
helpers, the library's fill, its hold on the disc, the two calls that pause and resume the sound DMA, its error print,
and the FIFO register, which says "busy" now and then. Checked, for every size and place:
  the same bytes arrive, nothing outside the wanted bytes and the routine's own buffer changes, the same number of
  sectors is taken, the same answer comes back, the caller's registers, stack and interrupt mask come back; the hold is
  taken once before the first read and given back once after the last, also when a read fails; with the rows no disc
  read is ever asked for a place in sound memory, and every read is one sector into the routine's own buffer; a sound
  file is written in longwords only, with the FIFO found empty before every eighth longword and the DMA paused.
The start-up runs to its first call: with the rows the lock's pointer stays as the program has it, and nothing else
differs."""
import importlib.util
import json
import os
import random
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import rows  # noqa: E402

spec = importlib.util.spec_from_file_location("sm2_read_test", os.path.join(os.path.dirname(HERE), "cdda-sound-memory-2-build", "read_test.py"))
sm2 = importlib.util.module_from_spec(spec)  # finds the rows above under the name "rows"
spec.loader.exec_module(sm2)

P = rows.NBA
SOUND, MAIN, STACK_LOW, STACK_TOP = sm2.SOUND, sm2.MAIN, sm2.STACK_LOW, sm2.STACK_TOP
LIBRARY = 0x8C440000  # the handle table and the routine's buffer, behind the program
OWN = P["buffer"] + 31 & ~31
HELPERS = {0x8C0EB260: "mod", 0x8C0EB0F0: "div", 0x8C0EB700: "fill", 0x8C0E1882: "hold", 0x8C0F5358: "print",
           0x8C0FC7B4: "pause", 0x8C0FC7F6: "resume"}
GUARD, FD, HANDLE = 64, 3, 0x8C123450


def run(image, size, dest, fail_at=None):
    m = sm2.Machine()
    m.map(rows.BASE, bytearray(image))
    m.map(STACK_LOW, bytes([0xA5]) * (STACK_TOP + 0x100 - STACK_LOW))
    library = m.map(LIBRARY, bytes([0x3C]) * 0x1000)
    m.write(P["table"] + 4 * FD, HANDLE, 4)
    untouched = bytes(library)
    area = bytes([0x5A]) * (size + 2 * GUARD)
    store = m.map(dest - GUARD, area)
    data = random.Random(size).randbytes((size + 2047) // 2048 * 2048)
    reads, held, printed = [], [], []

    def forget():
        for r in range(1, 8):  # nothing the caller may not count on survives
            m.r[r] = 0xBAD00000 | r

    def disc():
        handle, count, target = m.r[4], m.r[5], m.r[6]
        assert handle == HANDLE and target % 32 == 0 and held == [1]
        at = sum(r[0] for r in reads)
        reads.append((count, target))
        if fail_at is not None and len(reads) == fail_at:
            forget()
            m.r[0] = 7
            return
        chunk = data[at * 2048:(at + count) * 2048]
        assert len(chunk) == count * 2048, "read past the wanted sectors"
        if count:  # the untouched routine asks for no sectors when a file is shorter than one
            s, o = m._find(target, len(chunk))
            s[o:o + len(chunk)] = chunk
        forget()
        m.r[0] = 0

    def helper(kind):
        def go():
            if kind in ("mod", "div"):
                q, rem = divmod(m.r[1], m.r[0])
                m.r[0] = q if kind == "div" else rem
            elif kind == "fill":
                s, o = m._find(m.r[4], m.r[6])
                s[o:o + m.r[6]] = bytes([m.r[5] & 255]) * m.r[6]
            elif kind == "hold":
                held.append(m.r[4])
                forget()
            elif kind == "print":
                printed.append(m.r[5])
            else:
                assert m.paused == (kind == "resume") and m.sr & 0xF0 == 0xF0
                m.paused = kind == "pause"
        return go

    m.hooks = {rows.word(image, P["marks"]["READ"]): disc, **{a: helper(k) for a, k in HELPERS.items()}}
    answer = m.call(P["entry"], FD, dest, size, stack=STACK_TOP)
    assert m.sr == 0x40000000 and not m.paused and not printed
    assert held == [1, 0]
    assert bytes(store[:GUARD]) == area[:GUARD] and bytes(store[GUARD + size:]) == area[:GUARD], "bytes outside changed"
    own = OWN - LIBRARY
    # The untouched routine clears the head of its buffer before it aligns it, so up to 31 bytes before the line.
    assert bytes(library[:P["buffer"] - LIBRARY]) == untouched[:P["buffer"] - LIBRARY]
    assert bytes(library[own + 2048:]) == untouched[own + 2048:], "bytes past the buffer changed"
    return dict(answer=answer, reads=reads, got=bytes(store[GUARD:GUARD + size]), data=data[:size], sound=m.sound,
                low=STACK_TOP - m.low, longest=m.longest, checked=m.checked, before=bytes(library[:own]) == untouched[:own],
                own=all(c == 1 and t == OWN for c, t in reads))


def alone(data):
    """Nothing else jumps into the replaced code, names a place in it, or uses the literal that now names the writer."""
    first, last = 0x8C0F9E80, P["fail"]  # the code from here on is replaced, or was reached only from there
    half = struct.unpack(f"<{len(data) // 2}H", data[:len(data) // 2 * 2])
    loads, branches = {}, []
    for i, h in enumerate(half):
        pc, low = rows.BASE + 2 * i, h & 255
        if h >> 12 == 0xD:
            loads.setdefault((pc & ~3) + 4 + 4 * low, []).append(pc)
        elif h >> 12 == 0x9:
            loads.setdefault(pc + 4 + 2 * low, []).append(pc)
        elif h >> 12 in (0xA, 0xB):
            branches.append((pc, pc + 4 + 2 * ((h & 0xFFF) - ((h & 0x800) << 1))))
        elif h >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
            branches.append((pc, pc + 4 + 2 * (low - ((low & 0x80) << 1))))
    users = loads[P["marks"]["WRITE"]]
    assert all(first <= pc < last for pc in users), "another user of the literal"
    stray = [(pc, to) for pc, to in branches if first < to < last and not first <= pc < last and not {pc, pc - 2} & loads.keys()]
    assert not stray, [(hex(a), hex(b)) for a, b in stray]
    words = struct.unpack(f"<{len(data) // 4}I", data[:len(data) // 4 * 4])
    assert not [w for w in words if first < w < last], "an address in the replaced code"
    return len(users)


def start(image):
    """The start-up 8C0E0640 to its first call: its registers, and every changed byte of the program."""
    m, seen = sm2.Machine(), {}
    before = bytes(image)
    memory = m.map(rows.BASE, bytearray(image))
    m.map(STACK_LOW, bytes(STACK_TOP + 0x100 - STACK_LOW))

    def call():
        seen.update(r=list(m.r[:16]), pr=m.pr, sr=m.sr, changed={rows.BASE + i: memory[i] for i in range(len(before))
                                                              if memory[i] != before[i]})
        raise StopIteration
    m.hooks = {0x8C2DA4EC: call}
    try:
        m.call(0x8C0E0640, 1, 1, 1, stack=STACK_TOP)
    except StopIteration:
        return seen
    raise AssertionError("no first call")


def main():
    _, data = rows.program("028")
    edits = rows.rows(P, data)
    assert edits == rows.rows(rows.PROGRAMS["027"], rows.program("027")[1])
    new, users = rows.patched(data, edits), alone(data)
    with open(os.path.join(os.path.dirname(rows.find("028")), "startup-info.json")) as f:
        files = json.load(f)["inventory"]
    banks = sorted({e["bytes"] for e in files if e["path"].upper().endswith((".KAT", ".DRV"))})
    assert all(e % 4 == 0 for e in banks), "a sound file that is not whole longwords"
    large = [e for e in banks if e > 0x200000 - 0x20080]  # the game's own places for sounds begin at 0x20080
    banks = [e for e in banks if e not in large]
    cases = widths = 0
    deep, old = [0, 0], set()
    for size in [1, 4, 31, 32, 2044, 2047, 2048, 2049, 2377, 4096, 6144, 65536 + 100] + banks:
        for dest in (SOUND + 0x20080, MAIN + 0xAA20):  # bit 7 set in both, as the game's own places are
            if (dest == MAIN + 0xAA20 and size in banks and size != 20824) or (dest != MAIN + 0xAA20 and size % 4):
                continue
            a, b = run(data, size, dest), run(new, size, dest)
            n = (size + 2047) // 2048
            assert a["answer"] == b["answer"] == 1 and a["got"] == b["got"] == a["data"]
            assert sum(r[0] for r in a["reads"]) == sum(r[0] for r in b["reads"]) == n
            assert len(b["reads"]) == n and b["own"] and b["before"]
            deep[0], deep[1] = max(deep[0], a["low"]), max(deep[1], b["low"])
            if dest != MAIN + 0xAA20:
                assert set(b["sound"]) == {4} and b["sound"][4] == size // 4 == b["checked"] and b["longest"] <= 8
                old |= set(a["sound"])
                widths += 1
            else:
                assert not b["sound"]
            cases += 1
    fails = 0
    for size in (2048, 6000, 8192):
        for nth in range(1, (size + 2047) // 2048 + 1):
            assert run(new, size, SOUND + 0x20080, nth)["answer"] == 0
            fails += 1
    assert run(data, 6000, SOUND + 0x20080, 1)["answer"] == 0
    a, b = run(data, banks[-1], SOUND + 0x20080), run(new, banks[-1], SOUND + 0x20080)
    into_sound = sum(c for c, t in a["reads"] if t >> 21 == SOUND >> 21)
    print(f"sound loading: ok, {cases} reads alike, {widths} of them into sound memory ({len(banks)} sizes of sound files); "
          f"{fails} failing reads answered 0")
    print(f"  left out, larger than the sound memory itself: {len(large)} file(s), {large} bytes")
    print(f"  into sound memory: longwords only, by the library's checked writer; the untouched routine's own tail copy "
          f"wrote {sorted(old)} bytes at a time")
    print(f"  nothing else in the program jumps into the replaced code; the literal that is pointed at the writer was "
          f"loaded {users} time(s), all in the replaced code")
    print(f"  largest sound file, {banks[-1]} bytes: before {len(a['reads'])} disc reads, {into_sound} sectors straight into "
          f"sound memory; after {len(b['reads'])} reads of one sector, none; own stack at most {deep[0]} bytes before, {deep[1]} after")
    a, b = start(data), start(new)
    cell = struct.pack("<I", 0x8C2D976C ^ 0xAC2D976C)
    assert {k: v for k, v in a.items() if k != "changed"} == {k: v for k, v in b.items() if k != "changed"}
    assert a["changed"] == {0x8C2D9768 + 3: 0xAC} and cell == b"\0\0\0\x20" and not b["changed"]
    print("start-up: ok, to its first call every register is alike; the lock's pointer becomes AC2D976C before, and stays "
          "8C2D976C after; nothing else in the program's memory changes")


if __name__ == "__main__":
    main()
