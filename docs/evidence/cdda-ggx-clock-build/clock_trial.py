# SPDX-License-Identifier: GPL-3.0-only
"""clock_trial.py AICADRV.BIN OUT   (from the repository root; needs unicorn; the driver is the owner's, read in place)

The reader's sound output for two minutes, as ../cdda-ggx-build/sound_real.py runs it, on two clocks:
  the game's own    : timer 0's count goes back to FFFFFFFF at the start of every frame (8C08AD90, 13,030 ticks apart)
  with the two values: the count runs on
It must starve on the first and play on the second."""
import os, re, shutil, subprocess, sys
sys.dont_write_bytecode = True
H = os.path.abspath("docs/evidence/cdda-unknown-sound-driver-study"); sys.path.insert(0, H)
import pool_model as pm
driver, out = sys.argv[1:]; os.makedirs(out, exist_ok=True)
s = open(os.path.join(H, "sound_trial.c")).read()
def sub(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a); s = s.replace(a, b)
sub("return TCNT_START - (uint32_t)now;\n", "return count();\n")
sub("static uint32_t reg[64][18]", """static uint64_t now;
#if FRAME_RESET
static uint32_t count(void) { return UINT32_MAX - (uint32_t)(now % 13030u); }
#else
static uint32_t count(void) { return TCNT_START - (uint32_t)now; }
#endif
static uint32_t reg[64][18]""")
sub("static uint64_t now, keyed_at;", "static uint64_t keyed_at;")
sub("D.base_counter = TCNT_START;", "D.base_counter = count();")
open(os.path.join(out, "clock_trial.c"), "w").write(s)
image = open(driver, "rb").read(); build = dict(pm.BUILDS[pm.le(image, 0xC4) & 0xFFFF]); build.update(pm.places(image))
memory = bytes(pm.start(image, build, "store").mu.mem_read(0, 0x10000))
switches = "HOOK DRIVE KEEP PICKUP SLIM SHARE CARD YIELD OUTPUT VOLUME ADPCM SPARE AUDIO64 RETURN LEND RESERVE WAIT WAIT_ALL AICADRV"
good, seen = True, []
for reset, title in ((1, "the game's own timer routine: the count goes back in every frame"), (0, "with the two values: the count runs on")):
    program = os.path.join(out, "clock_trial_%d" % reset)
    subprocess.check_call(["cc", "-std=c11", "-O1", "-g", "-w", "-DFRAME_RESET=%d" % reset, "-Iinclude", "-Isrc/loader", "-DKUI_TOY_CDDA_OUTPUT_HOST_TEST=1"]
                          + ["-DKUI_TOY_CDDA_%s=1" % x for x in switches.split()] + [os.path.join(out, "clock_trial.c"), "src/loader/toy_cdda_output.c", "-o", program])
    p = subprocess.run([program], input=memory, stdout=subprocess.PIPE); line = p.stdout.decode().strip()
    v = dict(re.findall(r"(\w+)=(\S+)", line)); seen.append(int(v.get("ring_stores", 0)))
    print("%s:\n  %s" % (title, line)); good = good and p.returncode == 0
print("samples stored: %d against %d" % tuple(seen))
good = good and seen[0] * 10 < seen[1]
print("as expected: it starves on the game's clock and plays with the two values" if good else "NOT as expected"); sys.exit(not good)
