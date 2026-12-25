#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The reader's two serial entries across Shutokou Battle trial's restart.

At the heap call the reader's stage writes its own handler into two entries of the game's interrupt table. The game's
second start-up copy fills that table again. The reader's front page then binds them again at its next stream, but
only if the game's vector base is the saved one and both entries hold the default handler that the stage saved
(kui_wire_route_hook, src/loader/toy_wire_stream.c). This runs the game's own two start-up copies in the model of
twin_pad.py, asks the reader's own admission code (src/core/native_sdk_sci_route.c, with the recipe's switches) at the
first heap call, and looks at what the rule would find after each restart. It also lists the processor registers
that the second copy writes."""
import ctypes
import os
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import twin_pad as P  # noqa: E402

U32 = ctypes.c_uint32
READ = ctypes.CFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, U32, ctypes.POINTER(U32))
CALLBACK = 0x8C006400       # any even place in the low reader: the rule only compares it
NAMES = {0xFF00001C: "CCR", 0xFF000038: "QACR0", 0xFF00003C: "QACR1", 0xFFD00000: "ICR", 0xFFD00004: "IPRA", 0xFFD00008: "IPRB",
         0xFFD0000C: "IPRC", 0xFFD80000: "TOCR", 0xFFD80004: "TSTR", 0xFFD80008: "TCOR0", 0xFFD8000C: "TCNT0",
         0xFFD80010: "TCR0", 0xFFD80014: "TCOR1", 0xFFD80018: "TCNT1", 0xFFD8001C: "TCR1", 0xFFD80020: "TCOR2",
         0xFFD80024: "TCNT2", 0xFFD80028: "TCR2"}


class Plan(ctypes.Structure):
    _fields_ = [(n, U32) for n in ("version", "bytes", "vbr", "common", "eri", "rxi", "callback", "previous")]


def library():
    out = os.environ["OUT"] + "/route.so"
    subprocess.check_call(["cc", "-std=c11", "-O1", "-Wall", "-Wextra", "-fPIC", "-shared", "-Iinclude",
                           "-DKUI_NATIVE_SDK_SCI_ROUTE=1", "-DKUI_NATIVE_SDK_SCI_STRUCTURAL=1",
                           "-DKUI_NATIVE_SCI_EARLY_LOOP=1", "-DKUI_NATIVE_SCI_EARLY_UNROLLED=1",
                           "src/core/native_sdk_sci_route.c", "src/core/hash.c", "src/core/data.c", "-o", out], cwd=os.environ["PROOF"])
    lib = ctypes.CDLL(out)
    lib.kui_native_sdk_sci_route_discover.argtypes = [ctypes.c_char_p, ctypes.c_size_t, U32, U32, U32, U32, READ,
                                                      ctypes.c_void_p, ctypes.POINTER(Plan)]
    return lib


def main():
    lib = library()
    g = P.Game(os.environ["OUT"], True)
    m = g.m
    seen = {"writes": [], "on": False, "plan": None}
    base_write, base_stand = m.write, m.stand_in

    def write(address, value, count=4):
        if seen["on"] and address & 0xFFFFFFFF >= 0xFF000000:
            seen["writes"].append((address & 0xFFFFFFFF, value, count))
        return base_write(address, value, count)

    def admit():
        """What the stage's bind does at the heap call: the reader's own admission on the live table."""
        plan = Plan()

        @READ
        def read(_, address, out):
            out[0] = m.read(address)
            return True
        code = lib.kui_native_sdk_sci_route_discover(g.image, len(g.image), 0x8C010000, m.vbr, m.sr & 0xFFFFFFFF,
                                                     CALLBACK, read, None, ctypes.byref(plan))
        return code, plan

    def stand_in(pc):
        if pc == 0x8C0A9784 and seen["plan"] is None:
            code, plan = admit()
            assert code == 1, code
            seen["plan"] = plan
            print("first copy, at its heap call: IMASK %d, admission %d; vector base %08X, entries %08X and %08X held the "
                  "default %08X, the game's common handler %08X" % (
                      m.sr >> 4 & 15, code, plan.vbr, plan.eri, plan.rxi, plan.previous, plan.common))
            m.write(plan.eri, CALLBACK)
            m.write(plan.rxi, CALLBACK)
        return base_stand(pc)

    m.write, m.stand_in = write, stand_in
    g.start(P.COPY_A)
    plan = seen["plan"]
    assert (m.read(plan.eri), m.read(plan.rxi)) == (CALLBACK, CALLBACK)
    print("end of the first copy: both entries still hold the reader's handler")
    for turn in range(1, 6):
        for _ in range(4):
            g.ordinary()
        m.write(0xFFD80004, 7, 1)       # all three timers run, as they would with music and the game's own frame timer
        seen["on"] = turn == 1
        g.start(P.COPY_B)
        seen["on"] = False
        for _ in range(2):
            g.ordinary()
        entries = m.read(plan.eri), m.read(plan.rxi)
        same = m.vbr == plan.vbr
        assert same and entries == (plan.previous, plan.previous)
        print("restart %d: vector base the same: %s; both entries hold the saved default: %s -> the rule binds them again" % (
            turn, same, entries == (plan.previous,) * 2))
        m.write(plan.eri, CALLBACK)
        m.write(plan.rxi, CALLBACK)
    print("processor registers that the second copy writes, with TSTR 7 before it (register: values; the graphics, the heap start and "
          "the disc library are stand-ins):")
    out = {}
    for a, v, n in seen["writes"]:
        out.setdefault(a, []).append(v)
    for a in sorted(out):
        v = out[a]
        print("  %08X %-5s %s%s" % (a, NAMES.get(a, ""), " ".join("%X" % x for x in v[:4]), " ... (%d writes)" % len(v) if len(v) > 4 else ""))


if __name__ == "__main__":
    main()
