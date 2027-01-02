# SPDX-License-Identifier: GPL-3.0-only
"""Build the console test for the tiny virtual VMU (docs/vmu-lean-console-test-spec.md).

Rebuilds the delivered Standard reader from its recorded source, demands its
exact bytes, then rebuilds the same tree with two lines added to the launch
stage. No tracked reader source changes; the only products are in OUT.

Usage: build.py OUT_DIR    (sh-elf-* on PATH, .deps present)"""
import hashlib, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import build_vga_sd as vga
from runtime_package import envelope, verify
DELIVERED = ROOT / "resources/distribution/apps/games/retail-boot.kui"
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

def main(out):
    out.mkdir(parents=True, exist_ok=True)
    delivered = DELIVERED.read_bytes()
    binding = json.loads((ROOT / "resources/updater-bindings/vga-standard.json").read_text())
    if sha(delivered) != binding["module_sha256"]: raise SystemExit("the delivered Standard reader is not the recorded one")
    baseline, label, roles = vga.GROUPS[0]
    role = roles[0]
    if role[0] != "retail-boot": raise SystemExit("unexpected role order")
    revision = subprocess.check_output(["git", "-C", str(ROOT), "rev-parse", "HEAD"], text=True).strip()
    sources = sorted(p for p in HERE.iterdir() if p.is_file())
    test = sha(b"".join(p.name.encode() + b"\0" + p.read_bytes() for p in sources if p.suffix in (".c", ".h", ".S", ".ld", ".inc")))[:12]
    with tempfile.TemporaryDirectory(prefix="lean-watch-") as folder:
        tree = Path(folder) / "source"
        vga.git("worktree", "add", "-q", "--detach", str(tree), baseline)
        try:
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            vga.source_update(tree, binding["source"], False)
            base = vga.compile_roles(tree, [role], label, 8, out / "base.log")["retail-boot"]
            if envelope(base[0], base[1], binding["source"][:12]) != delivered:
                raise SystemExit("the unchanged build does not give the delivered bytes")
            kept = {n: (base[2] / n).read_bytes() for n in ("resident-sci.bin", "native-worker.bin", "native-worker.reloc", "vmu-sd-profile.bin")}
            image, memory, symbols = home(tree, out, test)
            loader = tree / "src/loader"
            stage = loader / "retail_stage.c"; text = stage.read_text()
            text = once(text, "void kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {",
                        '#include "watch_stage.inc"\nvoid kui_retail_stage_relay(const uint32_t *frame,uint32_t ccr) {')
            text = once(text, "#if KUI_NATIVE_RAM_MAP\n    ram_map_fill();\n#endif\n",
                        "#if KUI_NATIVE_RAM_MAP\n    ram_map_fill();\n#endif\n    lean_watch_install();\n")
            stage.write_text(text)
            for source in (HERE / "watch_stage.inc", HERE / "watch.h", out / "home/watch_home.h"):
                (loader / source.name).write_bytes(source.read_bytes())
            made = vga.compile_roles(tree, [role], label, 8, out / "test.log")["retail-boot"]
            for name, data in kept.items():
                if (made[2] / name).read_bytes() != data: raise SystemExit(name + " changed")
            for name in ("stage.elf", "entry.elf", "resident-sci.bin", "resident-sci.elf"):
                (out / name).write_bytes((made[2] / name).read_bytes())
        finally:
            vga.git("worktree", "remove", "--force", str(tree))
    module = envelope(made[0], made[1], test)
    (out / "retail-boot.kui").write_bytes(module)
    record = {"test_build": test, "base_source": binding["source"], "base_baseline": baseline,
              "delivered_sha256": sha(delivered), "delivered_reproduced": True,
              "test_sha256": sha(module), "test_bytes": len(module), "info": verify(module),
              "unchanged_parts": {n: sha(d) for n, d in kept.items()},
              "watch": {"address": "8C002000", "image_bytes": len(image), "memory_bytes": memory,
                        "code_bytes": symbols["__watch_code_end"] - 0x8c002000, "sha256": sha(image)},
              "branch_revision": revision}
    (out / "build.json").write_text(json.dumps(record, indent=1, default=str) + "\n")
    print(json.dumps(record, indent=1, default=str))

if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve())
