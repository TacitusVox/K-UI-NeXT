#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The measuring sessions in a WCEDATA.BIN (KUI_WCE_PROBE=3,
docs/wince-measuring-run.md): what each Windows CE game's time went to.

usage: wce_measure.py WCEDATA.BIN [--slot N] [--step SECONDS] [--idle BEGIN-END ...] [--json OUT]

The record is struct kui_wce_measure (include/kui/wce_probe.h) in the pool the
seed names. Samples are 5.2 ms apart: a share of samples is a share of time.
Code that runs with interrupts masked shows at the address where they are
allowed again. --idle names address ranges of the kernel's idle loop (hex),
once the list of busiest addresses has shown it."""
import argparse
import bisect
import json
import struct
import sys
import tempfile
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import wce_probe_data as wd  # noqa: E402
import wce_probe_mine as wm  # noqa: E402

MAGIC, BYTES = 0x4d454357, 0x40000
SAMPLES, LOSSES, REQUESTS, HEAD = 24576, 3072, 768, 4096
TICK_NS = 80
ROUND = (1 << 32) * TICK_NS / 1e9  # the clock goes round every 343.6 s
PERIOD = 0.005243  # one sample
FIELDS = ("magic version bytes starts tstr tcr2 first_ms end_ms first end samples sample_at losses loss_at "
          "requests current open token pictures shown entry_was sample_ticks call_ticks call_wraps irq_ticks "
          "irq_wraps snap0 snap1 snap2 snap3 irq_blocks call_blocks lost_all slow_all").split()
REQUEST = struct.Struct("<IIIHBBIIHHHH")
assert HEAD + SAMPLES * 8 + LOSSES * 12 + REQUESTS * REQUEST.size == BYTES


def decode(image, address):
    """The record as lists, oldest first. Times are seconds before the end."""
    at = address - wd.RAM_BEGIN
    raw = bytes(image[at:at + BYTES])
    if len(raw) < BYTES:
        return None
    h = dict(zip(FIELDS, struct.unpack_from(f"<{len(FIELDS)}I", raw)))
    if h["magic"] != MAGIC or h["bytes"] != BYTES:
        return None

    def before(when):  # up to 343 s back, by 32 bits of 80 ns
        return ((h["end"] - when) & 0xffffffff) * TICK_NS / 1e9

    def unwrap(rows):  # newest first, an age never falls: each fall is a round of the clock
        turn, last = 0.0, 0.0
        for row in reversed(rows):
            if row["before"] + turn < last - 1e-3:
                turn += ROUND
            row["before"] += turn
            last = row["before"]
    kept, first = min(h["samples"], SAMPLES), h["sample_at"] if h["samples"] >= SAMPLES else 0
    samples = []
    for n in range(kept):
        pc, when = struct.unpack_from("<2I", raw, HEAD + (first + n) % SAMPLES * 8)
        samples.append({"pc": pc, "before": before(when & ~0xff), "asid": when & 31,
                        "open": bool(when & 32), "picture": bool(when & 64)})
    # `losses` counts lost bytes, not entries: a filled ring has no blank slot.
    at, losses = HEAD + SAMPLES * 8, []
    for n in range(LOSSES):
        when, pc, state = struct.unpack_from("<3I", raw, at + (h["loss_at"] + n) % LOSSES * 12)
        if state >> 24:
            losses.append({"before": before(when), "pc": pc, "count": state >> 24, "left": state & 0xfff,
                           "channel2": state >> 12 & 3, "half": bool(state >> 14 & 1),
                           "graphics_dma_ended": bool(state >> 15 & 1)})
    unwrap(losses)
    at, requests, count = at + LOSSES * 12, [], min(h["requests"], REQUESTS)
    for n in range(count):
        i = (h["current"] - count + 1 + n) % REQUESTS
        v = REQUEST.unpack_from(raw, at + i * REQUEST.size)
        ended = bool(v[5] & 1)
        requests.append({"before": before(v[0]), "ms": ((v[1] - v[0]) & 0xffffffff) * TICK_NS / 1e6 if ended else None,
                         "lba": v[2], "sectors": v[3], "command": wd.COMMANDS.get(v[4], v[4]), "ended": ended,
                         "failed": bool(v[5] & 2), "replaced": bool(v[5] & 4), "call_ms": v[6] * TICK_NS / 1e6,
                         "irq_ms": v[7] * TICK_NS / 1e6, "calls": v[8], "overruns": v[9], "slow_blocks": v[10]})
    unwrap(requests)
    h["seconds"] = ((h["end"] - h["first"]) & 0xffffffff) * TICK_NS / 1e9
    ms = (h["end_ms"] - h["first_ms"]) & 0xffffffff
    if ms > 300000:  # the 80 ns clock went round: CE's own count stands
        h["seconds"] = ms / 1000
    h["call_s"] = (h["call_wraps"] << 32 | h["call_ticks"]) * TICK_NS / 1e9
    h["irq_s"] = (h["irq_wraps"] << 32 | h["irq_ticks"]) * TICK_NS / 1e9
    return {"head": h, "samples": samples, "losses": losses, "requests": requests}


class Places:
    """Names for addresses, from the saved kernel: the code of its ROM modules
    (in main RAM, and where each DLL runs), the modules loaded from the disc
    and the processes. header: the stage report's ROMHDR address."""

    def __init__(self, image, ttb=0, header=0):
        self.rom, self.modules, self.process = [], [], {}
        ram = wm.Ram(image, ttb)
        kd, _ = wm.kdata_from(ram)
        if kd:
            header = ram.word(kd + wm.INFO_PTOC) or header
            self.process = {p["slot"]: p["name"] for p in (wm.processes(ram, kd) or {}).get("processes", [])}
            for m in wm.modules(ram, kd)["modules"]:
                base = int(m["base"], 16) & 0x01ffffff
                if base and m["bytes"] and m["name"]:
                    self.modules.append((base, base + m["bytes"], m["name"]))
        for i in range((wm.rom_header_at(ram, header) or {}).get("modules", 0)):
            entry = header + wm.ROMHDR_BYTES + i * wm.TOC_ENTRY_BYTES
            pointer, e32, o32 = (ram.word(entry + x) for x in (16, 20, 24))
            name = ram.string(pointer, False) if pointer else None
            objects = (ram.word(e32) or 0) & 0xffff if e32 else 0
            for k in range(min(objects, 16) if name and o32 else 0):
                # o32_rom: vsize, rva, psize, dataptr, realaddr, flags
                size, _, _, data, real, flags = (ram.word(o32 + k * 24 + 4 * x) or 0 for x in range(6))
                if not flags & 0x20:  # code only
                    continue
                self.rom.append((data & 0x1fffffff, (data & 0x1fffffff) + size, name))
                if real >= 0x02000000:  # a DLL runs at the same place in every process
                    self.modules.append((real & 0x01ffffff, (real & 0x01ffffff) + size, name))

    def name(self, pc, asid):
        if pc >= 0x80000000:
            low = pc & 0x1fffffff
            for begin, end, name in self.rom:
                if begin <= low < end:
                    return name
            return "reader" if 0x0c008000 <= low < 0x0c00e000 else "kernel or physical RAM"
        inside = pc & 0x01ffffff
        for begin, end, name in self.modules:
            if begin <= inside < end:
                return name
        slot = pc >> 25 or None
        return (self.process.get(slot - 1) if slot else None) or f"process {asid}"


def share(n, total):
    return round(100 * n / total, 1) if total else None


def clean_blocks(record):
    """What a card block costs in reads that lost nothing and ran at full
    speed: DMA reads of 8 sectors or more. The stored sector's size comes from
    the whole launch's blocks a sector (4 for 2,048 bytes, 4.6 for 2,352)."""
    h, reads = record["head"], [q for q in record["requests"] if q["ended"]]
    kept = sum(q["sectors"] for q in reads)
    if not kept or h["requests"] > len(record["requests"]):
        ratio = None  # reads were dropped from the record: blocks and sectors no longer match
    else:
        ratio = (h["irq_blocks"] + h["call_blocks"]) / kept
    size = 2048 if ratio and ratio < 4.3 else 2352
    clean = [q for q in reads if not (q["failed"] or q["replaced"] or q["overruns"] or q["slow_blocks"])
             and q["sectors"] >= 8 and str(q["command"]).startswith("DMAREAD")]
    blocks = sum(q["sectors"] for q in clean) * size / 512
    if not blocks:
        return None
    return {"reads": len(clean), "sector_bytes": size, "sector_bytes_known": ratio is not None,
            "interrupt_us": round(1000 * sum(q["irq_ms"] for q in clean) / blocks, 1),
            "call_us": round(1000 * sum(q["call_ms"] for q in clean) / blocks, 1),
            "card_us": round(1000 * sum(q["ms"] for q in clean) / blocks, 1)}


def analyse(record, places, step=5.0, idle=()):
    h, samples = record["head"], record["samples"]
    n = len(samples)
    by, hot = Counter(), Counter()
    for s in samples:
        s["idle"] = any(b <= s["pc"] < e for b, e in idle)
        by["(idle)" if s["idle"] else places.name(s["pc"], s["asid"])] += 1
        hot[s["pc"] & ~15] += 1
    rows, length = [], max((s["before"] for s in samples), default=0)
    for k in range(int(length // step), -1, -1):
        part = [s for s in samples if k * step <= s["before"] < (k + 1) * step]
        if not part:
            continue
        span = len(part) * length / n if n > 1 else step
        reads = [q for q in record["requests"] if k * step <= q["before"] < (k + 1) * step]
        rows.append({"from_end_s": round((k + 1) * step, 1), "pictures_s": round(sum(s["picture"] for s in part) / span, 1),
                     "idle_pct": share(sum(s["idle"] for s in part), len(part)) if idle else None,
                     "read_open_pct": share(sum(s["open"] for s in part), len(part)),
                     "read_kib_s": round(sum(q["sectors"] for q in reads if q["ended"]) * 2 / span),
                     "losses": sum(x["count"] for x in record["losses"] if k * step <= x["before"] < (k + 1) * step),
                     "most": places.name(Counter(s["pc"] for s in part).most_common(1)[0][0], 0)})
    waits = sorted(q["ms"] for q in record["requests"] if q["ended"] and not q["replaced"])
    # A sample's own interrupt could delay the reader's: losses that close.
    times = sorted(s["before"] for s in samples)
    near = sum(1 for x in record["losses"]
               if (i := bisect.bisect_left(times, x["before"])) < len(times) and times[i] - x["before"] < 40e-6)
    lost = Counter()
    for x in record["losses"]:
        lost["found by a GD call" if not x["pc"] else places.name(x["pc"], 0)] += x["count"]
    warnings = []
    if not h["tstr"] & 4 or h["tcr2"] & 7:
        warnings.append("Windows CE's timer was not at 80 ns a tick: times are not to be used")
    ordered = times[::-1]
    gap = max((a - b for a, b in zip(ordered, ordered[1:])), default=0)
    covered = share(n * PERIOD, length + PERIOD)
    if n and (covered < 95 or gap > 0.1):
        warnings.append("sampling was not continuous: shares are of the samples, not of all the time")
    return {"warnings": warnings, "sampled_pct": covered, "longest_gap_ms": round(gap * 1000, 1), "seconds": round(h["seconds"], 1), "samples": h["samples"], "kept": n, "kept_s": round(length, 1),
            "watchdog_starts": h["starts"], "pictures": h["pictures"],
            "pictures_s": round(sum(s["picture"] for s in samples) / length, 1) if length else None,
            "reader_pct": {"calls": share(h["call_s"], h["seconds"]), "interrupts": share(h["irq_s"], h["seconds"]),
                           "samples": share(h["sample_ticks"] * TICK_NS / 1e9, h["seconds"])},
            "read_open_pct": share(sum(s["open"] for s in samples), n),
            "idle_pct": share(by["(idle)"], n) if idle else None,
            "time_by_place_pct": {k: share(v, n) for k, v in by.most_common(20)},
            "busiest": [{"at": f"{a:#010x}", "pct": share(v, n), "place": places.name(a, 0)}
                        for a, v in hot.most_common(24)],
            "reads": {"begun": h["requests"], "kept": len(record["requests"]),
                      "ms_median": round(waits[len(waits) // 2], 2) if waits else None,
                      "ms_p90": round(waits[int(0.9 * len(waits))], 2) if waits else None,
                      "ms_max": round(waits[-1], 2) if waits else None},
            "lost_bytes": {"all": h["lost_all"], "since_record": h["losses"], "slow_blocks": h["slow_all"],
                           "by_place": dict(lost.most_common(12)), "within_40us_of_a_sample": near,
                           "graphics_dma_ended": sum(x["graphics_dma_ended"] for x in record["losses"]),
                           "entries": len(record["losses"])},
            "blocks": {"interrupt": h["irq_blocks"], "call": h["call_blocks"]}, "clean_block": clean_blocks(record),
            "timeline": rows}


def ranges(texts):
    return [tuple(int(x, 16) for x in t.split("-")) for t in texts]


def read(path, slot=None, step=5.0, idle=()):
    out = []
    with tempfile.TemporaryDirectory() as scratch:
        for s in wd.read(path, None, scratch)["sessions"]:
            if "state" not in s or (slot is not None and s["slot"] != slot):
                continue
            stage, terminal = s.get("stage") or {}, s.get("terminal") or {}
            if not stage.get("flags", 0) & wd.STAGE_MEASURE_BUILD:
                continue
            row = {"slot": s["slot"], "state": s["state"], "game": stage["ip"].get("title"),
                   "product": stage["ip"].get("product"), "build": stage["build"], "end": terminal.get("reason")}
            pool = (terminal.get("seed") or {}).get("reserved", 0)
            if not terminal:
                row["error"] = "no report: the game was not ended with A+B+X+Y+Start"
            elif not pool:
                row["error"] = "this kernel gave no pool: nothing measured"
            else:
                image = Path(s["dump_file"]).read_bytes()
                record = decode(image, pool)
                if record:
                    row["measured"] = analyse(record, Places(image, int(terminal["registers"]["TTB"], 16),
                                                              int(stage["rom_header"], 16)), step, idle)
                else:
                    row["error"] = "no record in the save"
            out.append(row)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("data")
    parser.add_argument("--slot", type=int)
    parser.add_argument("--step", type=float, default=5.0)
    parser.add_argument("--idle", action="append", default=[], metavar="BEGIN-END")
    parser.add_argument("--json")
    args = parser.parse_args()
    rows = read(args.data, args.slot, args.step, ranges(args.idle))
    if args.json:
        Path(args.json).write_text(json.dumps(rows, indent=1) + "\n")
    print(json.dumps(rows, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
