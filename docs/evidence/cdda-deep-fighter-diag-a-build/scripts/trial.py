# Trials (spec 4.4): reset the replay tree to its replay commit, git apply a draft diff (no fuzz;
# a failed apply is a stop), build the standalone with STANDALONE_DISC_HEADER=1 and the given
# STANDALONE_STOP_STEP, and print the image end, .bss start and end, and the growth against fix A.
# usage: python3 trial.py REPO TREE NAME STOP_STEP [DIFF]
import sys, hashlib, json, subprocess, shutil
from pathlib import Path
sys.path.insert(0, sys.argv[1] + "/tools")
import build_standalone_disc_header as t
tree, name, switch = Path(sys.argv[2]), sys.argv[3], sys.argv[4]
diff = sys.argv[5] if len(sys.argv) > 5 else None
subprocess.run(["git", "checkout", "-q", "--", "."], cwd=tree, check=True)
subprocess.run(["git", "clean", "-q", "-f", "--", "include/kui/native_stop_step.h"], cwd=tree, check=True)
if diff:
    subprocess.run(["git", "apply", diff], cwd=tree, check=True)
shutil.rmtree(tree / t.FOLDER, ignore_errors=True)
out = Path(sys.argv[1]).parent / "x"  # unused
log = tree.parent / f"trial-{name}.log"
with log.open("wb") as f:
    r = subprocess.run(["make", "-j4", "-f", t.RECIPE, "BUILD_ID=2397bf1951ca", "STANDALONE_DISC_HEADER=1",
                        "STANDALONE_STOP_STEP=" + switch, t.FOLDER + "/retail-native-standalone.kui"],
                       cwd=tree, stdout=f, stderr=subprocess.STDOUT)
FIXA = {"__retail_resident_binary_end": 0x8c007014}
if r.returncode:
    # A link that does not fit still leaves resident-sci.elf? Report from the log.
    tail = log.read_text(errors="replace").splitlines()[-6:]
    print(f"{name}: BUILD FAILED (see {log.name})"); print("\n".join(tail))
    elf = tree / t.FOLDER / "resident-sci.elf"
    sys.exit(1)
sym = t.symbols(tree / t.FOLDER / "resident-sci.elf")
payload, mem = t.flatten_elf((tree / t.FOLDER / "entry.elf").read_bytes())
blob = t.envelope(payload, mem, "2397bf1951ca")
room = t.room(sym)
grow = sym["__retail_resident_binary_end"] - FIXA["__retail_resident_binary_end"]
print(f"{name}: image end {sym['__retail_resident_binary_end']:08X} bss {sym['__retail_resident_bss_begin']:08X}-"
      f"{sym['__retail_resident_bss_end']:08X} (size {sym['__retail_resident_bss_end']-sym['__retail_resident_bss_begin']:#x}) "
      f"stack bottom {sym['__retail_hook_stack_bottom']:08X} growth {grow:+d} (fits: {'yes' if grow <= 12 else 'NO'}; "
      f"further growth that links {room['growth_that_still_links']}); module sha256 {hashlib.sha256(blob).hexdigest()[:16]}")
for k in ("stop_step", "native_stream_report", "retail_display_line", "failure", "deliver", "start"):
    pass
