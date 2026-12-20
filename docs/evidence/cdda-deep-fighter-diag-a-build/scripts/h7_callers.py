#!/usr/bin/env python3
# H7 (docs/cdda-deep-fighter-diag-a-spec.md 7): callers and readers in the linked resident.
# - Call graph (-fcallgraph-info=su, the LTO unit's .ci): callers of stop_step, retail_display_line,
#   retail_display_values, native_stream_report, native_reader_report.
# - Linked disassembly (sh-elf-objdump -d): every branch or call into _stop_step, with the source line
#   of each (sh-elf-addr2line -i), and every literal-pool word holding its address.
# - The resident's own C units, preprocessed with their own compile commands from the tool's on.log
#   (sh-elf-gcc -E, line markers kept): every use of diag.rejected / calls / read_steps / sectors_read,
#   and every line naming KUI_GD_ERROR_IO (stores marked), each with its source line and whether that line is linked
#   (present in the resident's decoded DWARF line table).
# - Strings: the strings passed to the page's drawing calls, found in the resident binary.
# usage: h7_callers.py TOOL_OUT_DIR TREE
import re, subprocess, sys, shlex
from pathlib import Path
out, tree = Path(sys.argv[1]), Path(sys.argv[2])
on = out / "on"; elf = on / "resident-sci.elf"
def sh(*a): return subprocess.check_output(a, cwd=tree).decode(errors="replace")

print("== call graph (.ci) ==")
t = (on / "resident-sci.elf.ltrans0.ltrans.ci").read_text()
edges = re.findall(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)" label: "([^"]+)" \}', t)
short = lambda s: s.split(":")[-1]
for tgt in ("stop_step", "retail_display_line", "retail_display_values", "native_stream_report",
            "native_reader_report"):
    calls = [(short(a), l) for a, b, l in edges if short(b) == tgt]
    print(f"{tgt}: {len(calls)} call edges")
    for a, l in calls: print(f"    from {a} at {l}")

print("== disassembly: branches into _stop_step ==")
nm = {l.split()[2]: int(l.split()[0], 16) for l in sh("sh-elf-nm", str(elf)).splitlines() if len(l.split()) == 3}
target = nm["_stop_step"]
dis = sh("sh-elf-objdump", "-d", str(elf))
hits = [l for l in dis.splitlines() if re.search(r"\b(bsr|bra|jsr|jmp|bt|bf)\S*\s.*<_stop_step>", l)]
dl = dis.splitlines()
pool = [i for i, l in enumerate(dl) if re.search(rf"mov\.l\s.*! {target:08x} <_stop_step>", l)]
print(f"_stop_step at {target:08x}; branch/call instructions naming it: {len(hits)}; "
      f"literal loads of its address (then jsr): {len(pool)}")
for l in hits:
    addr = l.split(":")[0].strip()
    src = sh("sh-elf-addr2line", "-i", "-f", "-e", str(elf), "0x" + addr).split("\n")
    print(f"    {l.strip()}  <- {' / '.join(x for x in src if x)}")

for i in pool:
    print("    literal load and call:")
    for l in dl[max(0, i - 3):i + 3]: print("      " + l.strip())

print("== the resident's C units: counter uses and KUI_GD_ERROR_IO stores ==")
lines_linked = set()
cur = None
for l in sh("sh-elf-objdump", "--dwarf=decodedline", str(elf)).splitlines():
    m = re.match(r"^(\S+\.(?:c|h|inc|S))\s+(\d+)\s+0x", l)
    if m: lines_linked.add((Path(m.group(1)).name, int(m.group(2))))
cmds = [l for l in (out / "on.log").read_text().splitlines()
        if l.startswith("sh-elf-gcc") and " -c " in l and "/resident/" in l and l.split(" -c ")[1].split()[0].endswith(".c")]
pat = re.compile(r"(?:\.|->)\s*(rejected|calls|read_steps|sectors_read)\b|(KUI_GD_ERROR_IO)\b")
for c in cmds:
    t = shlex.split(c); src = t[t.index("-c") + 1]
    flags = [x for i, x in enumerate(t[1:], 1) if x not in ("-c", "-MMD", "-MP") and x != src
             and t[i - 1] not in ("-o", "-MF", "-MT") and x not in ("-o", "-MF", "-MT")]
    pp = subprocess.run([t[0], "-E", *flags, src], cwd=tree, capture_output=True, text=True, check=True).stdout
    file, line, found = src, 0, []
    for raw in pp.splitlines():
        m = re.match(r'^# (\d+) "([^"]+)"', raw)
        if m: line, file = int(m.group(1)), m.group(2); continue
        for h in pat.finditer(raw):
            what = h.group(1) or ("store KUI_GD_ERROR_IO" if re.search(r"(?<![=!<>])=\s*KUI_GD_ERROR_IO\b", raw)
                                  else "other KUI_GD_ERROR_IO use")
            found.append((file, line, what, raw.strip()[:110]))
        line += 1
    print(f"{src}: {len(found)} uses")
    for f, n, what, text in found:
        linked = (Path(f).name, n) in lines_linked
        print(f"    {f}:{n} {what:24s} {'linked' if linked else 'NOT LINKED'}  | {text}")

print("== strings the page draws, in resident-sci.bin ==")
blob = (on / "resident-sci.bin").read_bytes()
label = nm and re.search(rb"BUILD ([0-9a-f]{12})", blob)
for s in [b"GD STOP", b"RET", b"BUILD " + (label.group(1) if label else b"?"), b"FN CMD", b"LBA COUNT DEST",
          b"STEP", b"SD DMA PIO CMD KEEP", b"SD OVR CRC TOK FOR", b"SD FIX AHEAD DEFER", b"0123456789ABCDEF"]:
    ok = re.fullmatch(rb"[A-Za-z0-9 ]+", s) is not None
    print(f"    {s.decode():22s} in binary: {(s + b'\\0') in blob or s in blob}  letters/digits/spaces: {ok}")
