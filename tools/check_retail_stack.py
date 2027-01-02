#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Worst-case private-stack depth of the background reader's resident.

That resident is linked with -fcallgraph-info=su: each LTO partition's .ci
file lists every emitted function with its static frame and its calls, with
indirect calls marked. The entries that run on the private stack are walked
to their deepest path: GD calls (kui_retail_resident_dispatch; the hook's own
frame is on the caller's stack), the stream interrupt (kui_retail_async_irq,
after the assembly entry pushes 44 bytes; in the Windows CE build
kui_retail_ce_irq, after kui_retail_ce_isr pushes 28) and the menu return.
Indirect calls reach only the resident's callbacks (bus transfer/select, GD
map/check, the cursor's writer and, under CE, the PIO stream's read_part),
so each counts as the deepest its source file can reach (INDIRECT); the menu
return's
jump to the boot ROM never comes back. Recursion, a dynamic or missing frame,
a missing callback or an indirect call from elsewhere fails the check.
"""
from pathlib import Path
import re
import sys

ROOTS = {"kui_retail_resident_dispatch": 0, "kui_retail_async_irq": 44,
         "kui_retail_menu_return": 0}
CE_ROOTS = {"kui_retail_resident_dispatch": 0, "kui_retail_ce_irq": 28,
            "kui_retail_menu_return": 0}
# Each source file's indirect calls and the callbacks they can reach.
INDIRECT = {
    "retail_gd.c": ("map_guest", "check_sectors"),   # ops.map, ops.check
    "sci_stream.c": ("transfer", "select_card"),     # bus.transfer, bus.select
    "retail_cursor.c": ("write_out",),               # the cursor's writer
    "retail_async.c": ("map_guest",),                # ops.map
}
CE_INDIRECT = dict(INDIRECT, **{
    "retail_gd.c": ("map_guest", "check_sectors", "kui_retail_async_read_part"),  # + read_part
})
# Jumps to the boot ROM that never return: the menu return and, in the WinCE
# data probe's test reader, its end-of-game writer.
REBOOT = {("kui_retail_menu_return", "retail_resident.c"),
          ("kui_wce_probe_terminal", "wce_probe_reader.inc")}
# The probe's card writes call the reader's own SCI bus (select, transfer and
# the byte-work clock it adds for them); its block callback is never linked.
PROBE_INDIRECT = {"sci_sd_storage.c": ("select_card", "transfer", "loan_ticks")}
# A reader with SCI3 (docs/sci3-spec.md 13.1): its stream calls its byte and
# select functions directly, so the old stream's line leaves the table and an
# indirect call from sci3.c fails as unexpected. Roots and margin unchanged.
SCI3_SOURCES = ("sci3.c", "sci_stream.c")
# Covers the compiler's library calls, which the call graph does not list:
# the resident links only __udivsi3, which pushes PR (4 bytes).
MARGIN = 64

NODE = re.compile(r'node: \{ title: "([^"]+)" label: "([^"]*)"')
EDGE = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)" label: "([^"]*)"')
# GCC writes calls into IPA-split clones (e.g. f.part.0) without a label.
# Only the WinCE data probe's gate counts them (load(bare=True)); every other
# gate keeps its recorded behaviour.
EDGE_BARE = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)" \}')


def name(title):
    return title if title.startswith("__") else title.rsplit(":", 1)[-1]


def base(function):
    return name(function).split(".", 1)[0]


def sci3_reader(reports):
    """True when the call graph holds SCI3's functions; both drivers is an error."""
    files = set()
    for report in reports:
        for source in re.findall(r'node: \{ title: "[^"]+" label: "[^"\\]*\\n([^":]+):\d+:\d+',
                                 Path(report).read_text()):
            files.add(source.rsplit("/", 1)[-1])
    found = files & set(SCI3_SOURCES)
    if len(found) > 1:
        raise ValueError("A reader with both SD drivers")
    return found == {"sci3.c"}


def load(reports, *, qualified=False, scope=None, bare=False):
    frames, calls = {}, {}
    # The isolated excerpt links separate non-LTO C units. Keep GCC's
    # source-qualified local names there instead of merging equal locals
    # across units. Ordinary residents retain their existing graph format.
    def graph_name(title):
        result = title if qualified else name(title)
        return scope + ":" + result if scope and result != "__indirect_call" else result
    for report in reports:
        text = report.read_text()
        if not text.rstrip().endswith("\n}"):
            raise ValueError(f"Truncated compiler callgraph: {report}")
        for title, label in NODE.findall(text):
            function = graph_name(title)
            if function == "__indirect_call":
                continue
            found = re.search(r"\\n(\d+) bytes \((\w+)\)", label)
            if not found:
                continue  # an external (e.g. libgcc) function: checked below if called
            if found.group(2) != "static":
                raise ValueError(f"Dynamic stack frame: {function}")
            frames[function] = max(frames.get(function, 0), int(found.group(1)))
        for source, target, label in EDGE.findall(text):
            calls.setdefault(graph_name(source), []).append((graph_name(target), label.rsplit("/", 1)[-1]))
        if bare:
            for source, target in EDGE_BARE.findall(text):
                calls.setdefault(graph_name(source), []).append((graph_name(target), None))
    return frames, calls


# Leaf library helpers the compiler calls; their frames are small and fixed.
LIBRARY = {"__udivsi3": 0, "__sdivsi3": 0, "__udivsi3_i4i": 0, "__sdivsi3_i4i": 0,
           "memcpy": 0, "memset": 0}
# This authored leaf saves SR in r1, masks interrupts, performs one MOV,
# executes eight NOPs and restores SR. It never touches r15. The excerpt's
# linked-byte auditor separately pins every byte and the sole P2 caller.
EXCERPT_ASM_FRAMES = {"kui_armada_ce_excerpt_array_read": 0}
# These execute only after leaving the private GD stack. Include the
# integer-only native-owner dispatcher too: absence of FPU instructions is
# insufficient to make a kernel callback/native API safe on the GD stack.
EXCERPT_NATIVE_PATH = frozenset({
    "kui_armada_ce_excerpt_attempt", "kui_armada_ce_excerpt_ce_call",
    "kui_armada_ce_excerpt_deferred", "kui_armada_ce_excerpt_dispatch",
    "kui_armada_ce_excerpt_owner_callback", "kui_armada_ce_excerpt_owner_deferred",
    "revalidate",
})
STREAM_NATIVE_PATH = frozenset({
    "kui_armada_ce_stream_bind_deferred", "kui_armada_ce_stream_bind_native",
    "kui_armada_ce_stream_worker", "kui_armada_ce_stream_native_start",
    "kui_armada_ce_stream_native_reap", "kui_armada_ce_stream_native_ticks",
    "kui_armada_ce_stream_native_sleep", "kui_armada_ce_stream_native_write_begin",
    "kui_armada_ce_stream_native_write_end", "kui_armada_ce_stream_native_table",
    "native_call", "native_publish",
    "kui_armada_ce_stream_owner_word", "mapped_word", "read_native",
    "kui_armada_ce_stream_rebind_owner", "kui_armada_ce_stream_rebind_word",
    "worker_mapped_read", "worker_native_read", "worker_address",
    "worker_mask_begin", "worker_mask_end", "worker_sr",
    "bind_initial", "kui_armada_ce_stream_discover_owner", "kui_armada_ce_stream_admit_owner", "kui_armada_ce_stream_initial_owner",
    "kui_armada_ce_stream_initial_module", "kui_armada_ce_stream_initial_address",
    "kui_armada_ce_stream_trace_event", "kui_armada_ce_stream_trace_sample",
    "kui_armada_ce_stream_trace_source_begin", "kui_armada_ce_stream_trace_source_end",
    "record",
    "kui_ce_report_visit", "end_game",
})
# The saved report (KUI_CE_REPORT_SAVE, src/loader/armada_ce_stream_report.c):
# the terminal page's save calls the controller's own byte bus, never the low
# reader's. The hold and the way out of the game run on the worker's stack.
STREAM_REPORT_VISIT = "kui_ce_report_visit"
STREAM_REPORT_INDIRECT = {
    source: ("excerpt:sci_sd_bus.c:select_card", "excerpt:sci_sd_bus.c:transfer",
             "excerpt:sci_sd_bus.c:loan_ticks", "excerpt:armada_ce_stream_report.c:port_held")
    for source in ("sd_reader.c", "sci_sd_storage.c", "armada_ce_stream_report.c")}
# Changes in the game's program (armada_ce_program_change.h): one take of the
# game's block.
STREAM_PROGRAM_VISIT = "program_visit"
# The hold seen from Windows CE's timer (KUI_CE_REPORT_TICK): on a stack of
# its own (armada_ce_report_tick.inc), below the seven registers saved there.
# The way out of the game belongs to it.
STREAM_REPORT_TICK = "kui_ce_report_tick_visit"
STREAM_REPORT_TICK_STACK = 1536 - 28
# The immutable resident bus descriptor is separately pinned in the linked
# audit. These indirect targets cross back to that low image only; they may
# never resolve to an equal-named controller helper or to a native worker.
STREAM_BUS_CALLBACKS = (
    "open_bus", "hook", "unhook", "stream_wake", "kui_sci_stream_busy",
    "kui_sci_stream_ready", "kui_sci_stream_poll", "kui_sci_stream_wait",
    "kui_sci_stream_fetch", "kui_sci_stream_take", "kui_sci_stream_discard",
    "kui_sci_stream_token_budget")
STREAM_BUS_INDIRECT = {
    ("finish", "armada_ce_stream_transport.c"):
        ("kui_sci_stream_busy", "kui_sci_stream_poll", "kui_sci_stream_wait"),
    ("release_audio", "armada_ce_stream_transport.c"):
        ("kui_sci_stream_discard", "stream_wake"),
    # Both public pump bridges call this one source-qualified helper. The
    # wrappers have no indirect calls; retain the same finite bus targets.
    ("pump", "armada_ce_stream_transport.c"):
        tuple(n for n in STREAM_BUS_CALLBACKS if n not in ("kui_sci_stream_wait", "kui_sci_stream_ready")),
    ("kui_armada_ce_stream_transport_event", "armada_ce_stream_transport.c"):
        ("kui_sci_stream_busy", "kui_sci_stream_take", "kui_sci_stream_token_budget", "unhook"),
}
# The music by runs (docs/wince-music-runs.md): two more callbacks, in a build
# whose controller has the worker's run visit; an older one admits neither.
STREAM_BUS_RUN_CALLBACKS = ("kui_sci_stream_run", "kui_sci_stream_stored")
STREAM_RUN_VISIT = "kui_armada_ce_stream_transport_run_visit"
STREAM_BUS_RUN_INDIRECT = {
    ("audio_grant", "armada_ce_stream_transport.c"):
        ("kui_sci_stream_busy", "kui_sci_stream_take", "kui_sci_stream_discard"),
    ("run_over", "armada_ce_stream_transport.c"): ("kui_sci_stream_stored",),
    # The run's next part, from the pumps and the worker's visit alike.
    ("run_pump", "armada_ce_stream_transport.c"):
        ("open_bus", "hook", "kui_sci_stream_busy", "kui_sci_stream_poll", "kui_sci_stream_wait",
         "kui_sci_stream_run"),
    (STREAM_RUN_VISIT, "armada_ce_stream_transport.c"):
        ("kui_sci_stream_stored", "kui_sci_stream_wait"),
    ("pump", "armada_ce_stream_transport.c"):
        tuple(n for n in STREAM_BUS_CALLBACKS if n != "kui_sci_stream_ready"),
    ("kui_armada_ce_stream_transport_event", "armada_ce_stream_transport.c"):
        STREAM_BUS_INDIRECT[("kui_armada_ce_stream_transport_event", "armada_ce_stream_transport.c")] +
        ("kui_sci_stream_wait", "kui_sci_stream_poll"),
}


def worst(frames, calls, ce=False, armada_bind=False, armada_excerpt=False,
          armada_stream=False, roots_override=None, armada_maple=False,
          armada_maple_proof=False, sci3=False, leaves=()):
    if armada_maple_proof and not (ce and armada_bind and armada_maple):
        raise ValueError("CE Maple mapping proof requires its isolated metadata controller")
    roots, indirect = (CE_ROOTS, CE_INDIRECT) if ce else (ROOTS, INDIRECT)
    if ce and any(base(f) == "kui_wce_probe_terminal" for f in frames):
        indirect = dict(indirect, **PROBE_INDIRECT)
    if roots_override is not None:
        roots = roots_override
    if sci3:
        indirect = {source: targets for source, targets in indirect.items() if source != "sci_stream.c"}
    by_function = {}
    narrow_files = set()
    if armada_bind:
        if not ce:
            raise ValueError("Armada binding controller requires CE")
        if armada_maple:
            if armada_excerpt or armada_stream:
                raise ValueError("CE Maple discovery cannot share an audio controller")
            # Metadata accepts bounded P1 addresses and fixed registers.
            indirect = dict(indirect, **{"armada_ce_maple_observe.h": ("read_word",)})
            if armada_maple_proof:
                # Separate signatures and address domains: never admit a
                # broad header-wide callback union that invents recursion.
                by_function = {
                    ("kui_armada_ce_maple_proof_read", "armada_ce_maple_proof.h"): ("read_word",),
                    ("kui_armada_ce_maple_proof_cache_read", "armada_ce_maple_proof.h"): ("read_cache",),
                    ("read_cache", "armada_ce_maple_probe.c"): ("kui_armada_ce_excerpt_array_read",),
                    ("kui_armada_ce_maple_headers_read", "armada_ce_maple_headers.h"): ("kui_armada_ce_maple_proof_cache_read",),
                }
                narrow_files = {"armada_ce_maple_proof.h", "armada_ce_maple_probe.c",
                                "armada_ce_maple_mapping.h", "armada_ce_cache_word.h",
                                "armada_ce_maple_headers.h"}
        else:
            indirect = dict(indirect, **{"armada_ce_ram_bind.h": ("read_ram",)})
            indirect["armada_ce_live_sound.h" if armada_excerpt else
                     "armada_ce_table_trace.h"] = ("read_ram",)
        if armada_excerpt:
            # The physical and mapped readers have different signatures and
            # different callees. A file-wide union here would invent a cycle
            # through live_mapped and conceal an unexpected callback site.
            by_function = {
                ("kui_armada_ce_live_physical", "armada_ce_live_sound.h"): ("read_ram",),
                ("kui_armada_ce_live_mapped", "armada_ce_live_sound.h"): ("read_mapped",),
                ("kui_armada_ce_live_word", "armada_ce_ram_bind.h"):
                    ("kui_armada_ce_live_physical", "kui_armada_ce_live_mapped"),
                ("kui_armada_ce_ram_bind_with_reader", "armada_ce_ram_bind.h"):
                    ("kui_armada_ce_live_physical", "kui_armada_ce_live_mapped"),
                ("read_mapped", "armada_ce_cache_word.h"): ("read_cache",),
                ("kui_armada_ce_cache_word", "armada_ce_cache_word.h"): ("read_cache",),
                ("read_cache", "armada_ce_excerpt_entry.c"):
                    ("kui_armada_ce_excerpt_array_read",),
            }
            narrow_files = {source for _, source in by_function}
            if armada_stream:
                bus = dict(STREAM_BUS_INDIRECT)
                if any(base(f) == STREAM_RUN_VISIT for f in frames):
                    bus.update(STREAM_BUS_RUN_INDIRECT)
                by_function.update({key: tuple("resident:" + n for n in values)
                                    for key, values in bus.items()})
                if any(base(f) == STREAM_PROGRAM_VISIT for f in frames):
                    by_function[(STREAM_PROGRAM_VISIT, "armada_ce_stream_transport.c")] = (
                        "resident:kui_sci_stream_take",)
                narrow_files.add("armada_ce_stream_transport.c")
                if any(f.startswith("excerpt:") and base(f) == STREAM_REPORT_VISIT for f in frames):
                    indirect = dict(indirect, **STREAM_REPORT_INDIRECT)
    callbacks = {}
    required_callbacks = {c for targets in list(indirect.values()) + list(by_function.values())
                          for c in targets}
    if armada_stream:
        required_callbacks.add("excerpt:write_audio")
    for callback in sorted(required_callbacks):
        domain, _, target = callback.partition(":")
        # A target may name its source: sd_reader.c has a transfer of its own.
        unit, _, local = target.rpartition(":")
        found = ([f for f in frames if base(f) == local and
                  f.startswith("excerpt:") == (domain == "excerpt") and
                  (not unit or f.rsplit(":", 1)[0].rsplit("/", 1)[-1] == unit)]
                 if domain in ("resident", "excerpt") else
                 [f for f in frames if base(f) == callback])
        if not found:
            raise ValueError(f"Missing callback frame: {callback}")
        callbacks[callback] = found
    memo = {}

    def depth(function, path):
        if armada_excerpt and base(function) not in leaves and base(function) in (
                EXCERPT_NATIVE_PATH | (STREAM_NATIVE_PATH if armada_stream else frozenset())):
            raise ValueError("Native excerpt path reached private GD stack: " +
                             " -> ".join(path + (function,)))
        if function in path:
            raise ValueError("Recursion: " + " -> ".join(path + (function,)))
        if function in memo:
            return memo[function]
        if function not in frames:
            if base(function) in LIBRARY:
                return (LIBRARY[base(function)], [function])
            # Identical code folding leaves a merged clone (e.g. a second
            # reverse.lto_priv.N) as an alias without a node of its own:
            # count the deepest emitted function of that name instead.
            twins = [f for f in frames if base(f) == base(function)]
            if not twins:
                raise ValueError(f"Call to a function without a frame: {function}")
            return max(depth(twin, path) for twin in twins)
        best = (0, [])
        for target, label in calls.get(function, []):
            if label is None:
                if target == "__indirect_call":
                    raise ValueError(f"Unlabelled indirect call in {function}")
                targets = [target]
            elif target == "__indirect_call":
                source_file = label.split(":", 1)[0]
                if (base(function), source_file) in REBOOT:
                    continue
                selected = by_function.get((base(function), source_file))
                if (armada_stream and function.startswith("excerpt:") and
                        (base(function), source_file) == ("kui_retail_cursor_feed", "retail_cursor.c")):
                    selected = ("excerpt:write_audio",)
                if selected is None and source_file in narrow_files:
                    raise ValueError(f"Unexpected excerpt callback in {function} at {label}")
                if selected is None and source_file not in indirect:
                    raise ValueError(f"Unexpected indirect call in {function} at {label}")
                targets = [f for c in (selected if selected is not None else indirect[source_file])
                           for f in callbacks[c]]
            else:
                targets = [target]
            for callee in targets:
                found = depth(callee, path + (function,))
                if found[0] > best[0]:
                    best = found
        memo[function] = (frames[function] + best[0], [f"{function}({frames[function]})"] + best[1])
        return memo[function]

    result = {}
    for root, entry in roots.items():
        roots = [f for f in frames if base(f) == root]
        if len(roots) != 1:
            raise ValueError(f"Missing or duplicated stack root: {root}")
        total, chain = depth(roots[0], ())
        result[root] = {"bytes": total + entry, "path": " -> ".join(chain)}
    return result


def check(directory, available, ce=False):
    # A build directory's LTO reports, or one reader's call graph (.ci).
    reports = ([Path(directory)] if Path(directory).suffix == ".ci" else
               sorted(Path(directory).glob("lto/*.ci")))
    if not reports:
        raise ValueError("Missing compiler call-graph reports")
    excerpt_report = Path(directory).parent / "excerpt.ci"
    armada_excerpt = excerpt_report.is_file()
    armada_stream = (Path(directory).parent / "stream-native.ci").is_file()
    if armada_excerpt and not ce:
        raise ValueError("Armada excerpt controller requires CE")
    # The WinCE data probe's resident: count label-less calls too.
    probe = ce and any("kui_wce_probe_terminal" in r.read_text() for r in reports)
    frames, calls = load(reports, qualified=armada_excerpt, bare=probe)
    armada_bind = "kui_armada_ce_bind_probe" in {
        base(target) for edges in calls.values() for target, _ in edges}
    if armada_bind:
        if not ce:
            raise ValueError("Armada binding controller requires CE")
        probe_report=Path(directory).parent / "bind-probe.ci"
        if not probe_report.is_file():
            raise ValueError("Missing retained Armada controller call graph")
        extra_reports = [probe_report]
        if armada_excerpt:
            minic_report = Path(directory).parent / "excerpt-minic.ci"
            if not minic_report.is_file():
                raise ValueError("Missing retained excerpt minic call graph")
            extra_reports += [excerpt_report, minic_report]
            # The high Armada stream profile can add separate integer-only
            # model/transport/native units. Retain their real frames rather
            # than treating a cross-unit callback as an assumed leaf.
            extra_reports += sorted(Path(directory).parent.glob("stream-*.ci"))
            # Resident and controller are separately linked ELFs, each with
            # its own minic helpers. Only this one authored entry crosses
            # the image boundary; controller globals resolve in its image.
            calls = {source: [("excerpt:" + target if target ==
                               "kui_armada_ce_bind_probe" else target, label)
                              for target, label in edges]
                     for source, edges in calls.items()}
        for report in extra_reports:
            more_frames, more_calls=load([report], qualified=armada_excerpt,
                                        scope="excerpt" if armada_excerpt else None)
            if set(frames)&set(more_frames):
                raise ValueError("Armada controller call graph name collision")
            frames.update(more_frames); calls.update(more_calls)
        if armada_excerpt:
            for symbol, size in EXCERPT_ASM_FRAMES.items():
                key = "excerpt:" + symbol
                if any(base(frame) == symbol for frame in frames):
                    raise ValueError("Authored excerpt assembly leaf has a compiler frame")
                frames[key] = size
    elif armada_excerpt:
        raise ValueError("Excerpt graph has no admitted resident controller call")
    armada_maple = any(base(f)=="kui_armada_ce_maple_read_address" for f in frames)
    if armada_maple and not armada_bind:
        raise ValueError("CE Maple discovery has no admitted controller entry")
    armada_maple_proof = any(base(f)=="kui_armada_ce_maple_proof_read" for f in frames)
    if armada_maple_proof:
        if not armada_maple:
            raise ValueError("CE Maple mapping proof has no metadata controller")
        for symbol, size in EXCERPT_ASM_FRAMES.items():
            if symbol in frames:
                raise ValueError("Authored Maple assembly leaf has a compiler frame")
            frames[symbol] = size  # complete bytes are pinned by the Maple audit
    sci3 = sci3_reader(reports)
    result = worst(frames, calls, ce, armada_bind, armada_excerpt, armada_stream,
                   armada_maple=armada_maple, armada_maple_proof=armada_maple_proof,
                   sci3=sci3)
    deepest = max(entry["bytes"] for entry in result.values())
    if deepest + MARGIN > available:
        raise ValueError(f"Resident worst-case stack {deepest} + {MARGIN} exceeds {available}")
    checked = {"worst_bytes": deepest, "margin": MARGIN, "available_bytes": available,
               "paths": result}
    if armada_excerpt:
        checked["excerpt_graph_qualified"] = True
        checked["stream_native_paths_excluded"] = armada_stream
    if armada_stream:
        # Worker storage visits the same controller transport under a short
        # CLI region on its native stack. Retain the real cross-image SCI
        # frames and apply the same native-call prohibition and 2KiB budget.
        worker = worst(frames, calls, ce, armada_bind, armada_excerpt, True,
                       roots_override=({STREAM_RUN_VISIT: 0} if any(
                           base(f) == STREAM_RUN_VISIT for f in frames) else {}) | {"kui_armada_ce_stream_transport_pump": 0,
                                       "kui_armada_ce_stream_transport_pump_worker": 0,
                                       "kui_armada_ce_stream_transport_submit": 0,
                                       "kui_armada_ce_stream_transport_snapshot": 0,
                                       "kui_armada_ce_stream_transport_cancel": 0},
                       sci3=sci3)
        worker_worst = max(entry["bytes"] for entry in worker.values())
        if worker_worst + MARGIN > available:
            raise ValueError("Stream masked worker transport exceeds the admitted private-stack budget")
        checked["stream_masked_worker_transport"] = {
            "worst_bytes": worker_worst, "margin": MARGIN, "available_bytes": available, "paths": worker}
        if any(base(f) == STREAM_REPORT_TICK for f in frames):
            tick = worst(frames, calls, ce, armada_bind, armada_excerpt, True,
                         roots_override={STREAM_REPORT_TICK: 0}, sci3=sci3, leaves=("end_game",))
            if tick[STREAM_REPORT_TICK]["bytes"] + MARGIN > STREAM_REPORT_TICK_STACK:
                raise ValueError("The timer's look exceeds its own stack")
            checked["stream_report_tick"] = {"available_bytes": STREAM_REPORT_TICK_STACK, "paths": tick}
    return checked


def main():
    import json
    directory = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("build/retail/scia")
    available = int(sys.argv[2], 0) if len(sys.argv) > 2 else 352 - 48
    print(json.dumps(check(directory, available), indent=1))


if __name__ == "__main__":
    main()
