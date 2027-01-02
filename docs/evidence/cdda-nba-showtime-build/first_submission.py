#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The reader's check at the game's first controller transfer, on the memory that the game's own start leaves.

usage: GAMES=DIR[:DIR..] RECORDS=DIR[:DIR..] KUI_SH=DIR first_submission.py MODEL WORK BUILDLOG BUILD   (repository root)
MODEL is the model of model_rows.py, WORK a new, private folder, BUILDLOG the make log of BUILD, the built reader.
The program runs on the model as it is and with the rows of rows.py, with the reader's bytes taken from its pool, until
it comes back from the start of its controller library. Of that memory two older host tools, compiled with the switches
that the log gives the start-up part, say what the reader would: lockcheck.c runs the check itself
(kui_vmu_native_live_prepare, 0 = accepted), terms.c goes through its terms one by one. Two things only the transfer
itself writes (set_by "submission"): they are put in by hand, and the check runs again. For comparison the same with NFL
Blitz 2000, which plays with its CD music on the console. Prints names of terms, addresses and values only."""
import hashlib
import json
import os
import re
import shlex
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(1, str(HERE.parent / "cdda-sound-memory-2-build"))
sys.dont_write_bytecode = True
import rows  # noqa: E402
import model_rows  # noqa: E402  (sm2's: the disc list, and the log of a run)

E = HERE.parent
LOCKCHECK = E / "cdda-f1-later-round-1/console-2026-12-14/diagnosis/lockcheck.c"
TERMS = E / "cdda-f1-later-round-1b-spec/terms.c"
CORE = ("vmu_native_program vmu_native_cache_seed vmu_native_resolution_cache vmu_native_discovery vmu_native_layout "
        "vmu_native_heap vmu_native_exit vmu_native_patch vmu_native_runtime vmu_native_live native_sdk_sci_family hash data "
        "vmu_native_stage_placement vmu_native_discovery_pd109 vmu_native_discovery_pd107 vmu_native_discovery_pd202").split()


def tools(log, build, tmp):
    flags = {}
    for line in log.replace("\\\n", " ").splitlines():
        m = re.search(r"\bsrc/core/(\w+)\.c\b", line)
        if m and f" -o {build}/stage/" in line:
            flags.setdefault(m[1], [w for w in shlex.split(line) if w.startswith("-DKUI_") and "KUI_BUILD_ID" not in w])
    main, objects = flags["vmu_native_resolution_cache"], []
    for c in CORE:
        objects.append(f"{tmp}/{c}.o")
        subprocess.run(["cc", "-std=c11", "-O1", "-w", "-fno-pie", *flags.get(c, main), "-Iinclude", "-c", f"src/core/{c}.c", "-o",
                        objects[-1]], check=True)
    for name, source in (("lockcheck", LOCKCHECK), ("terms", TERMS)):
        subprocess.run(["cc", "-std=c11", "-O1", "-w", "-fno-pie", "-no-pie", *main, "-Iinclude", str(source), *objects, "-o",
                        f"{tmp}/{name}"], check=True)


def run(*command):
    return subprocess.run(command, capture_output=True, text=True).stdout


def main():
    model, work = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    log, build = Path(sys.argv[3]).read_text(), Path(sys.argv[4]).resolve()
    os.makedirs(work)
    answers = {}
    with tempfile.TemporaryDirectory() as tmp:
        tools(log, build, tmp)
        programs = {**rows.PROGRAMS, "030": rows.sm2_programs["030"]}
        for i, p in programs.items():
            data = Path(rows.find(i)).read_bytes()
            disc = model_rows.disc(i, work)
            b = Path(model_rows.find("RECORDS", i + "-*/*.nvr")).read_bytes()
            wire = b[64:1088]
            assert wire[992:] == hashlib.sha256(wire[:992]).digest()
            Path(f"{tmp}/record").write_bytes(wire + wire[992:])
            w = struct.unpack("<%dI" % (len(b) // 4), b[:len(b) // 4 * 4])
            allocate, release, after, size = w[177], w[178], w[188], w[190]
            disc_file = rows.find(i)  # the start-up part reads K-UI's record with the program as it is on the disc
            said = json.loads(run(f"{tmp}/lockcheck", disc_file, f"{tmp}/record"))
            back = int(said["layout_call"], 16) + 4  # the instruction after the start of the controller library
            for changed in (False, True):
                name = os.path.join(work, i + ("new" if changed else "old"))
                with open(name + ".bin", "wb") as f:
                    f.write(rows.patched(data, rows.rows(p, data)) if changed else data)
                e = dict(os.environ, EMU_DISC=disc, EMU_GDLOG=name + ".gd", EMU_SND="12418:c,f8:43455845", EMU_DUMP=name + ".ram",
                         EMU_LEASE="%x,%x,%x,%x,%x" % (after, allocate, release, size - model_rows.LEASE - 0x40, model_rows.LEASE))
                with open(name + ".out", "w") as out, open(name + ".err", "w") as err:
                    subprocess.run([model, os.path.dirname(disc_file) + "/IP.BIN", name + ".bin", "400000000", "%x" % back,
                                    "1"], env=e, stdout=out, stderr=err, timeout=900)
                lease = next(model_rows.lines(name + ".err", "lease_calls"))["lease_calls"][1]
                check = json.loads(run(f"{tmp}/lockcheck", disc_file, f"{tmp}/record", name + ".ram", lease))
                terms = [json.loads(x) for x in run(f"{tmp}/terms", disc_file, f"{tmp}/record", name + ".ram", lease).splitlines()]
                failed = [t for t in terms if t.get("holds") is False]
                real = [t for t in failed if t["set_by"] != "submission"]
                # What the transfer itself writes, put into the memory by hand: then the check has to answer 0.
                ram = bytearray(Path(name + ".ram").read_bytes())
                for t in failed:
                    if t not in real:
                        width = 1 if t["term"].startswith("lock byte") else 4
                        at = (int(t["at"], 16) & 0x1FFFFFFF) - 0x0C000000
                        ram[at:at + width] = int(t["expected"], 16).to_bytes(width, "little")
                Path(name + ".ram").write_bytes(ram)
                then = json.loads(run(f"{tmp}/lockcheck", disc_file, f"{tmp}/record", name + ".ram", lease))["first_submission"]
                os.remove(name + ".ram")
                print(f"{p['name']}, {'with the rows' if changed else 'as it is'}:\n  lock cell {check['lock_cell']} holds "
                      f"{check['dump']['lock_cell_word']}, the reader wants {check['lock_expected']}; the reader's memory at {lease}\n"
                      f"  {sum(t.get('holds') is True for t in terms)} terms hold; not yet set by the transfer: "
                      f"{', '.join(t['term'] for t in failed if t not in real) or 'none'}; "
                      f"REFUSED: {', '.join(t['term'] for t in real) or 'none'}\n"
                      f"  the check itself, before the transfer: {check['first_submission']['live_prepare']}; "
                      f"with what the transfer writes: {then['live_prepare']}"
                      + (f" at {then['page']['at']}, which holds {then['page']['value']}" if then["live_prepare"] else ""), flush=True)
                answers[i, changed] = not real and then["live_prepare"] == 0
    # NFL Blitz 2000 passes both times, NBA Showtime only with the rows.
    ok = all(good == (changed or i == "030") for (i, changed), good in answers.items()) and len(answers) == 2 * len(rows.PROGRAMS) + 2
    print("PASS" if ok else "FAIL")
    sys.exit(not ok)


main()
