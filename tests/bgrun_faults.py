#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deliberate faults against the run reader's host test (docs/background-run-spec.md 6.3).

Each fault is one small edit to a copy of src/experimental/sci3/sci3.c. The copy
must still compile, and tests/test_bgrun.c (quick sweep) must then fail (the full sweep). A fault
the test lets through is reported as SURVIVED and the script exits non-zero.
A host check on a model, not a console result.

Left out as harmless (the test passes with them, and the spec says why, 6.3):
skipping a wrong token byte and searching on (the CRC16 then stops the run on
the next false token); reading to DAR less 32 bytes without rounding to a line
(the line before that byte is always wholly stored); trusting what a run stored
before another owner took the channel (those bytes are the card's); not
checking the source address while sorting a live run (a takeover leaves the
receiver without its channel, so it overruns within two bytes and the running
test ends the run; the end of a reception checks ownership itself).

    python3 tests/bgrun_faults.py [output directory]
"""
import os, subprocess, sys, tempfile

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCI3 = os.path.join(REPO, "src/experimental/sci3/sci3.c")

FAULTS = [
    ("no purge before arming", "    sci3_host_run_purge(base, count);\n", "\n"),
    ("no line margin while running",
     "(at & ~(uint32_t)(RUN_LINE - 1u)) - RUN_LINE : 0", "at : 0"),
    ("half a line of margin while running",
     "(at & ~(uint32_t)(RUN_LINE - 1u)) - RUN_LINE : 0", "at - 16u : 0"),
    ("stopped reception not ended", "run_running(dmac) ? run_stored(r, dmac) : ~UINT32_C(0)", "run_stored(r, dmac)"),
    ("no one-block margin", "uint32_t base = (from + 512u + RUN_LINE - 1u)", "uint32_t base = (from + RUN_LINE - 1u)"),
    ("margin short of a block", "uint32_t base = (from + 512u + RUN_LINE - 1u)", "uint32_t base = (from + 448u + RUN_LINE - 1u)"),
    ("end not rounded to a line", "    end &= ~(uint32_t)(RUN_LINE - 1u);\n    if(r->state", "    if(r->state"),
    ("no 64 KiB cap", "    if(count > RUN_MAX) count = RUN_MAX;\n", "\n"),
    ("4 KiB floor dropped", "end - base < RUN_MIN ||", "end - base < 1u ||"),
    ("busy channel not refused", "!channel_idle(dmac_base()) || !kui_sci_sd_healthy()) return false;", "!kui_sci_sd_healthy()) return false;"),
    ("second run while one is held", "if(r->state != RUN_IDLE || s->state == DMA ||", "if(s->state == DMA ||"),
    ("card not stopped before CMD18", "(s->state != CLOSED && stop_card(s) != KUI_SCI_STREAM_OK) || start(s, lba, 0)", "start(s, lba, 0)"),
    ("pin latch not checked", "    if((SCI_R(sci, sptr) & PIN_CONTROL) != PIN_EXPECTED) return false;\n", ""),
    ("bit order left LSB first", "arm(s, RUN_PHYSICAL(base), count, SDIR)", "arm(s, RUN_PHYSICAL(base), count, 0)"),
    ("game's channel not restored", "            for(unsigned j = 0; j < 4u; ++j) DMA_IW(dmac, j, s->saved[j]);\n        }\n    }\n    *status", "        }\n    }\n    *status"),
    ("foreign channel's registers overwritten", "bool ours = DMA_R(dmac, sar) == RDR_PHYSICAL && DMA_R(dmac, dar) - base <= bytes;", "bool ours = DMA_R(dmac, dar) - base <= bytes;"),
    ("module not reset after an overrun", "((*status & ORER) && !reset_module()) || !configure(s->sptr)", "!configure(s->sptr)"),
    ("card left selected at the end", "    *status = drain(sci, tail);\n    select(false);\n", "    *status = drain(sci, tail);\n"),
    ("fast setting not restored", "!reset_module()) || !configure(s->sptr)) {\n        port.fault = true;\n        return -1;", "!reset_module())) {\n        port.fault = true;\n        return -1;"),
    ("token not checked", "            if(RUN_BYTE(r, at) != TOKEN_SENT) {", "            if(0) {"),
    ("CRC not checked", "    if(crc != ((uint32_t)RUN_BYTE(r, at + 512u) << 8 | RUN_BYTE(r, at + 513u))) {", "    if(0) {"),
    ("CRC bytes swapped", "((uint32_t)RUN_BYTE(r, at + 512u) << 8 | RUN_BYTE(r, at + 513u))", "((uint32_t)RUN_BYTE(r, at + 513u) << 8 | RUN_BYTE(r, at + 512u))"),
    ("CRC bytes not required stored", "have - at < 514u", "have - at < 512u"),
    ("block numbers not advanced", "    *lba = r->lba++;", "    *lba = r->lba;"),
    ("data flag kept after a block", "    r->parsed = at + 514u;\n    r->data = 0;", "    r->parsed = at + 514u;"),
    ("parse skips the CRC bytes short", "    r->parsed = at + 514u;", "    r->parsed = at + 513u;"),
    ("a failed block is skipped over", "        r->bad = 1;\n        ++s->stats.crc_errors;", "        r->parsed = at + 514u; r->data = 0;\n        ++s->stats.crc_errors;"),
    ("ended run reported pending", "r->state == RUN_LIVE ? KUI_SCI_STREAM_PENDING : KUI_SCI_STREAM_OVERRUN", "KUI_SCI_STREAM_PENDING"),
    ("stop leaves the reception going", "    bool healthy = r->state != RUN_LIVE || run_finish(state_base(), r);", "    bool healthy = true;"),
    ("running test ignores the overrun", "    return !(control & 2u) && (control & 1u) && !(SCI_R(sci_base(), ssr) & ORER) &&\n        (DMA_R(dmac, dmaor) & 7u) == 1u;\n}\n/* The next checked", "    return !(control & 2u) && (control & 1u) &&\n        (DMA_R(dmac, dmaor) & 7u) == 1u;\n}\n/* The next checked"),
    ("stream not told the card moved", "    r->state = RUN_LIVE;\n    return true;", "    r->state = RUN_LIVE;\n    s->state = CLOSED;\n    return true;"),
    ("wrong address to CMD18", "|| start(s, lba, 0) != KUI_SCI_STREAM_OK", "|| start(s, lba + 1u, 0) != KUI_SCI_STREAM_OK"),
    ("channel counted past its region", "arm(s, RUN_PHYSICAL(base), count, SDIR)", "arm(s, RUN_PHYSICAL(base), count + 64u, SDIR)"),
    # The still guard (docs/background-call-spec.md 5.3).
    ("still guard removed", "        else if(!++r->still) have = ~UINT32_C(0);\n", ""),
    ("still guard trips at the first still look", "else if(!++r->still) have", "else if(++r->still) have"),
]

def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(REPO, "build/bgrun-faults")
    os.makedirs(out, exist_ok=True)
    source = open(SCI3).read()
    survived = 0
    for number, (name, old, new) in enumerate(FAULTS, 1):
        if source.count(old) != 1:
            print(f"BROKEN {number:2} {name}: the text to change occurs {source.count(old)} times")
            survived += 1
            continue
        path = os.path.join(out, f"fault{number}.c")
        open(path, "w").write(source.replace(old, new))
        exe = os.path.join(out, f"fault{number}")
        build = subprocess.run(["cc", "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined",
            "-fno-sanitize-recover=undefined", "-DSCI3_HOST", "-DSCI3_HOST_STREAM", "-DKUI_SCI3=1",
            "-DKUI_BG_RUN=1", "-I" + os.path.join(REPO, "include"), "-I" + os.path.join(REPO, "src/loader"),
            os.path.join(REPO, "tests/test_bgrun.c"), path, "-o", exe], capture_output=True, text=True)
        if build.returncode:
            print(f"BROKEN {number:2} {name}: does not compile")
            survived += 1
            continue
        try:
            run = subprocess.run([exe], capture_output=True, text=True, timeout=300)
            caught = run.returncode != 0
            why = (run.stderr.strip().splitlines() or ["exit %d" % run.returncode])[0][:110]
        except subprocess.TimeoutExpired:
            caught, why = True, "timed out (a hang counts as caught)"
        print(f"{'CAUGHT' if caught else 'SURVIVED'} {number:2} {name}: {why if caught else ''}")
        survived += not caught
    print(f"{len(FAULTS) - survived} of {len(FAULTS)} deliberate faults caught")
    return 1 if survived else 0

if __name__ == "__main__":
    sys.exit(main())
