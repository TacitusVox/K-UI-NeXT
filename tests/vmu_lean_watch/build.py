# SPDX-License-Identifier: GPL-3.0-only
"""Build the console test for the tiny virtual VMU (docs/vmu-lean-console-test-spec.md).

The base is the file K-UI loads for Standard with Virtual VMU Off,
retail-physical.kui. It is rebuilt from its recorded sources as
tools/build_sci4_physical.py does and must give the delivered bytes; then the
same tree is built again with two lines added to the launch stage. No tracked
reader source changes; the only products are in OUT.

Usage: build.py OUT_DIR    (sh-elf-* on PATH, .deps present)"""
import hashlib, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_sci4_physical as sci4
import build_vga_sd as vga
from runtime_package import envelope, flatten_elf, verify
DELIVERED = ROOT / "resources/distribution/apps/games/retail-physical.kui"
SH = ("-std=gnu11 -Os -Wall -Wextra -Werror -m4-single -ml -mdiv=call-div1 -mfixed-range=fr0-fr15,fpul-fpul "
      "-ffreestanding -fno-builtin -fno-stack-protector -fno-pic -ffunction-sections -fdata-sections "
      "-fno-jump-tables -fstack-usage -fno-strict-aliasing").split()

def sha(data): return hashlib.sha256(data).hexdigest()
def run(*a, **k): return subprocess.run([str(x) for x in a], check=True, **k)

def home(tree, out, label):
    """The watch itself: a flat image for 8C002000."""
    work = out / "home"; work.mkdir(parents=True, exist_ok=True)
    flags = SH + [f'-DKUI_BUILD_ID="{label}"', "-DKUI_NATIVE_VMU_ONLY=1", "-I" + str(tree / "include"),
                  "-I" + str(tree / "src/loader"), "-I" + str(HERE)]
    objects = []
    for name in ("watch_entry.S", "watch.c", "watch_page.c"):
        o = work / (name + ".o"); objects.append(o)
        run("sh-elf-gcc", *flags, "-c", HERE / name, "-o", o, cwd=work)
    elf = work / "watch.elf"
    run("sh-elf-gcc", "-m4-single", "-ml", "-nostdlib", "-Wl,--gc-sections", "-T" + str(HERE / "watch.ld"),
        "-Wl,-Map," + str(work / "watch.map"), *objects, "-lgcc", "-o", elf)
    run("sh-elf-objcopy", "-O", "binary", "-j", ".text", elf, work / "text.bin")
    run("sh-elf-objcopy", "-O", "binary", "-j", ".data", elf, work / "data.bin")
    symbols = {n: int(a, 16) for a, _, n in (x.split() for x in subprocess.check_output(
        ["sh-elf-nm", str(elf)], text=True).splitlines() if len(x.split()) == 3)}
    image = (work / "text.bin").read_bytes() + (work / "data.bin").read_bytes()
    image += bytes(-len(image) % 4)
    memory = symbols["__watch_end"] - 0xac002000
    if len(image) != symbols["__watch_code_end"] - 0x8c002000 + (work / "data.bin").stat().st_size + 0:
        raise SystemExit("watch image is not contiguous")
    stack = symbols["__watch_stack_top"] - symbols["__watch_stack_bottom"]
    rows = [",".join(f"0x{b:02x}" for b in image[i:i + 24]) for i in range(0, len(image), 24)]
    (work / "watch_home.h").write_text("static const uint8_t watch_home[] __attribute__((aligned(4)))={\n" + ",\n".join(rows) +
        f"}};\nenum {{watch_home_memory={memory}u,watch_home_stack={stack}u}};\n")
    (work / "watch.bin").write_bytes(image)
    return image, memory, symbols

def once(text, old, new):
    if text.count(old) != 1: raise SystemExit("stage source is not the expected one: " + old.strip()[:60])
    return text.replace(old, new)

def compile_sci4(tree, label, build, log):
    with log.open("wb") as f:
        run("make", "-j8", "-f", sci4.RECIPE, "BUILD_ID=" + label, "KUI_SCI3=1", "KUI_SCI4=1", "KUI_SCI_BUILD_ID=" + build,
            sci4.ROLE, cwd=tree, stdout=f, stderr=subprocess.STDOUT)
    directory = tree / sci4.SCI4_DIR
    return (*flatten_elf((directory / "entry.elf").read_bytes()), directory)

def main(out):
    out.mkdir(parents=True, exist_ok=True)
    delivered = DELIVERED.read_bytes(); build = verify(delivered)["build"]
    if json.loads((ROOT / "config/distribution.json").read_text()).get("files", {}).get("apps/games/retail-physical.kui", sha(delivered)) != sha(delivered):
        raise SystemExit("the delivered reader is not the recorded one")
    baseline, label, role = sci4.role_group()
    revision = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "--verify", build + "^{commit}"], text=True).strip()
    sources = sorted(p for p in HERE.iterdir() if p.is_file())
    test = sha(b"".join(p.name.encode() + b"\0" + p.read_bytes() for p in sources if p.suffix in (".h", ".S", ".ld", ".inc") or p.name in ("watch.c", "watch_page.c")))[:12]
    with tempfile.TemporaryDirectory(prefix="lean-watch-") as folder:
        tree = Path(folder) / "source"
        vga.git("worktree", "add", "-q", "--detach", str(tree), baseline)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            vga.source_update(tree, sci4.VGA_REVISION, True)
            payload, memory, _ = vga.compile_roles(tree, [role], label, 8, out / "parent.log")[sci4.ROLE]
            if sha(envelope(payload, memory, sci4.VGA_REVISION[:12])) != sci4.PARENT_SHA256: raise SystemExit("parent not reproduced")
            sci4.exchange(tree, revision, out / "exchange.log")
            payload, memory, directory = compile_sci4(tree, label, build, out / "base.log")
            if envelope(payload, memory, build) != delivered:
                raise SystemExit("the unchanged build does not give the delivered bytes")
            kept = sci4.residents(directory)
            image, home_bytes, symbols = home(tree, out, test)
            loader = tree / "src/loader"
            stage = loader / "retail_stage.c"; text = stage.read_text()
            text = once(text, "void kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {",
                        '#include "watch_stage.inc"\nvoid kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {')
            text = once(text, "    /* Optional photo hold only; CPU/cache restoration is in the assembly. */\n",
                        "    lean_watch_install();\n    /* Optional photo hold only; CPU/cache restoration is in the assembly. */\n")
            stage.write_text(text)
            for source in (HERE / "watch_stage.inc", HERE / "watch.h", out / "home/watch_home.h"):
                (loader / source.name).write_bytes(source.read_bytes())
            payload, memory, directory = compile_sci4(tree, label, build, out / "test.log")
            if sci4.residents(directory) != kept: raise SystemExit("a resident changed")
            for name in ["stage.elf", "entry.elf"] + [f"resident-{n}.{k}" for n in kept for k in ("bin", "elf")]:
                (out / name).write_bytes((directory / name).read_bytes())
        finally:
            vga.git("worktree", "remove", "--force", str(tree))
    module = envelope(payload, memory, test)
    (out / "retail-physical.kui").write_bytes(module)
    record = {"test_build": test, "base_build": build, "base_source": revision, "base_baseline": baseline,
              "delivered_sha256": sha(delivered), "delivered_reproduced": True,
              "test_sha256": sha(module), "test_bytes": len(module), "info": verify(module),
              "residents_unchanged": {n: sha(d) for n, d in kept.items()},
              "watch": {"address": "8C002000", "image_bytes": len(image), "memory_bytes": home_bytes,
                        "code_bytes": symbols["__watch_code_end"] - 0x8c002000, "sha256": sha(image)}}
    (out / "build.json").write_text(json.dumps(record, indent=1, default=str) + "\n")
    print(json.dumps(record, indent=1, default=str))

if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve())
