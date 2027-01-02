#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The host checks of docs/wince-surfer-own-player.md, one a call: the Surfer 3 kit's tests with this reader's values.
usage: checks.py edits|counter|piece|token|transport|observer|report
Needs KIT (the unpacked Surfer 3 kit), REPO (the patched source), SURF (the US disc image, private), B (build.sh's OUT/own)
and sh-elf binutils on PATH. Private data stays in a temporary folder. Nothing here runs the game or a console."""
import ast, hashlib, json, os, re, runpy, shutil, struct, subprocess as sp, sys, tempfile, zlib
from pathlib import Path as P
KIT, REPO, SURF, B = (P(os.environ[k]).resolve() for k in ("KIT", "REPO", "SURF", "B"))
KEEP = (0x84184, 0x8421e, 0x84d90, 0x85842, 0x85866)
WINDOWS = (0x84000, 0x84800, 0x85800)
os.environ.update(PYTHONPATH=f"{REPO}/tests:{KIT}/qvu1", PYTHONDONTWRITEBYTECODE="1", LIBCHDR=str(KIT / "qvu1/native/libchdr-linux-x86_64.so"))
sys.path[:0] = [str(REPO / "tests"), str(KIT / "qvu1")]
sha = lambda b: hashlib.sha256(b).hexdigest()


def sub(s, old, new, n=1):
    assert s.count(old) == n, (s.count(old), old)
    return s.replace(old, new)


def program():
    """the disc's SURF.EXE, and it with the five counter edits of the kit"""
    from chd_reader import Disc
    from scan_quartz import inventory
    with Disc(SURF) as d:
        f = {}; inventory(d.read, f); raw = d.read(*f["/SURF.EXE"])
    assert sha(raw) == "763d1734ad15a798458c62a4d99e41850c0dde2551b34ec72944891b2c5ec1cc"
    tree = ast.parse((KIT / "live/apply.py").read_text())
    plan = dict(ast.literal_eval(next(n for n in tree.body if isinstance(n, ast.If)).body[0].value))
    edits = {o: bytes.fromhex(plan[o]) for o in KEEP}
    new = bytearray(raw)
    for o, b in edits.items(): new[o:o + len(b)] = b
    return raw, bytes(new), edits


def edits():
    raw, new, plan = program()
    s = (REPO / "src/loader/qsk.c").read_text()
    table = lambda name: re.search(re.escape(name) + r"\[\]=\{(.*?)\n\};", s, re.S)[1]
    got = [tuple(int(v.rstrip("u"), 0) for v in r.split(",")) for r in re.findall(r"\{([^}]*)\}", table("sfd_checks"))]
    assert got == [(w, zlib.crc32(raw[w:w + 2048]), zlib.crc32(new[w:w + 2048])) for w in WINDOWS], got
    got = [tuple(int(v.rstrip("u"), 0) for v in r.split(",")) for r in re.findall(r"\{([^}]*)\}", table("sfd_ranges"))]
    at, want = 0, []
    for o, b in plan.items(): want.append((o, at, len(b))); at += len(b)
    assert got == want
    code = bytes(int(v, 16) for v in re.findall(r"0x([0-9a-f]{2}),", table("sfd_code")))
    assert code == b"".join(plan.values())
    changed = [i for i in range(0, len(raw), 2048) if raw[i:i + 2048] != new[i:i + 2048]]
    assert changed == list(WINDOWS)
    print("PASS the reader's table is the kit's five counter edits, %d bytes, in three 2 KiB windows; the program becomes %s" % (len(code), sha(new)))


def counter():
    """the kit's counter test, with the game's own clean-up in place of Surfer 2's"""
    with tempfile.TemporaryDirectory() as t:
        t = P(t); shutil.copytree(KIT / "counter", t / "c")
        s = (t / "c/test.py").read_text()
        s = re.sub(r"(?m)^user\[0x841e2.*\n", "", s); assert "user[0x841e2" not in s
        # Surfer 2 also made a second close, with no worker left, return early. The disc's own code then asks Windows CE
        # to change an empty handle, which fails, and reports it: here both versions must do exactly that alike.
        s = sub(s, "        assert a==self.flag and self.read(handle,4)==a and b in (0,7)\n        self.last.append(('prio',b));ret=self.ok",
                "        assert a in (0,self.flag) and self.read(handle,4)==a and b in (0,7)\n        self.last.append(('prio',a,b));ret=self.ok if a else 0")
        s = sub(s, "    assert v.run(0x94dd8)==0 and v.run(0x94dd8)==0 and v.closes==i\n",
                "    assert v.run(0x94dd8)==0 and v.closes==i\n    v.second=(v.run(0x94dd8),list(v.last));assert v.closes==i\n")
        s = sub(s, " assert list(t.slots[:4])==[min(i,4)", " assert o.second==t.second and ('prio',0,0) in o.second[1]\n assert list(t.slots[:4])==[min(i,4)")
        (t / "c/test.py").write_text(s); (t / "surf.exe").write_bytes(program()[0])
        sp.run([sys.executable, "-B", "test.py", str(t / "surf.exe")], cwd=t / "c", check=True)


def piece():
    """the linked reader's admission, install and edit of the program's three transfer pieces, on a SH-4 model"""
    raw, new, plan = program()
    s = (KIT / "checks/piece.py").read_text()
    s = re.sub(r"(?m)^EDITS=.*$", "EDITS=" + repr([i for o, b in plan.items() for i in range(o, o + len(b))]), s)
    s, n = re.subn(r"for v in \[0x83000,.*?\]\]", "for v in [0x84000,0x84184,0x841e0,0x8421c,0x84230,0x847fc,0x84800,0x84d90,0x85800,0x85840,0x85864,0x85ffc]]", s); assert n == 1
    last = max(o for o, b in plan.items()); j = next(i for i in range(last, last + len(plan[last])) if raw[i] != new[i])
    s = sub(s, "j=0x9e376;l=0x93172", "j=%#x;l=%#x" % (j, next(i for i in range(KEEP[0], KEEP[0] + 82) if raw[i] != new[i])))
    s = sub(s, "m.set(m.at+0x93000,0xdeadbeef)", "m.set(m.at+0x84000,0xdeadbeef)")
    with tempfile.TemporaryDirectory() as t:
        t = P(t); (t / "piece.py").write_text(s); (t / "changes.json").write_text(json.dumps({"exe_sha256": sha(new)}))
        r = json.loads(sp.run([sys.executable, "-B", "piece.py", str(B), str(KIT / "evidence/exe-load.csv"), "changes.json"], cwd=t, check=True, stdout=sp.PIPE, text=True).stdout)
    assert r["patched"] == sha(new) and r["writes_before_dma_end"] == [0, sum(map(len, plan.values())), 0]
    r.pop("observed"); r.pop("stage_reads")
    print(json.dumps(r, indent=1)); print("PASS")


def kit_run(name, change, env=()):
    with tempfile.TemporaryDirectory() as t:
        d = P(t) / name; shutil.copytree(KIT / name, d)
        s = (d / "run.sh").read_text()
        (d / "run.sh").write_text(sub(s, "SLOW_BLOCKS=16u -DKUI_SCI_STREAM_SLOW_ADAPT=2", "SLOW_BLOCKS=2u -DKUI_SCI_STREAM_SLOW_ADAPT=3"))
        change(d)
        sp.run(["bash", str(d / "run.sh")], check=True, env={**os.environ, **dict(env)})


def token():
    def change(d):
        m = (d / "memory.h").read_text()
        (d / "memory.h").write_text(sub(m, "VWORD(0x1ff868u+0x92c)=2;VWORD(0xcd140u+72)=4416;", "VWORD(0x1ff868u+0x92c)=1;VWORD(0xcd140u+72)=1152;"))
        c = (d / "cases.c").read_text()
        # the saved rows first, as on the console, then the screen's
        (d / "cases.c").write_text(sub(c, "    kui_sfd_result(&shot);\n", """    uint32_t v[8];
    kui_sfd_export(3,v);
    CHECK(v[0]==1 && v[1]==17 && v[2]==17 && v[3]==0x301 && v[4]==1);
    kui_sfd_export(0,v);
    CHECK(v[0]==17 && !v[1] && v[2]==336 && v[3]==17 && v[4]==5 && v[5]==400 && v[6]==6 && v[7]==17);
    for(unsigned i=1;i<3;i++) {kui_sfd_export(i,v);CHECK(!v[0] && v[1]==UINT32_MAX && v[2]==UINT32_MAX && !v[4] && !v[7]);}
    printf("Saved rows PASS\\n");
    kui_sfd_result(&shot);
"""))
    kit_run("token", change)


def transport():
    kit_run("transport", lambda d: None, {"AFTER": sha(program()[1])})


def observer():
    """the kit's observer test on a memory image made here, as no capture of the game is at hand: its page tables and
    player words as the test expects them, and the program's own code, whose clock and budget instructions are read"""
    _, new, _ = program()
    s = (KIT / "proof/proof.c").read_text()
    s = sub(s, "matched==is_mod", "matched==!is_mod"); s = sub(s, "    if(is_mod){\n", "    if(!is_mod){\n")
    s = sub(s, 'verdict(is_mod?"SFD LIVE":"SFD INSTALLED")', 'verdict(!is_mod?"SFD LIVE":"SFD INSTALLED")')
    s = sub(s, ',is_mod?"SFD LIVE":"SFD INSTALLED");', ',!is_mod?"SFD LIVE":"SFD INSTALLED");')
    s = sub(s, "W(d+72)=i==2?2240:4416;", "W(d+72)=i==2?576:1152;"); s = sub(s, "W(PLAYER+0x92c)=2;", "W(PLAYER+0x92c)=1;"); s = sub(s, "W(d+72)=2240;", "W(d+72)=576;")
    with tempfile.TemporaryDirectory() as t:
        t = P(t); (t / "proof.c").write_text(s); shots = []
        for rate, budget in ((22050, 576), (44100, 1152)):
            ram = bytearray(1 << 24); w = lambda a, v: struct.pack_into("<I", ram, a & 0xffffff, v); V = lambda a, v: w(0x300000 + a, v)
            kd, slots = 0x1e1800, 0x240000
            w(0x174c8, 0x8c000000 | kd); w(kd + 0x304, 4096); w(kd + 188, 0x8c000000 | slots); w(kd + 0x88, 12345)
            for i in range(64):
                w(slots + 4 * i, 0x8c000000 | slots + 0x1000 + i * 128)
                for j in range(16): w(slots + 0x1000 + i * 128 + 12 + 4 * j, 0x0c30017d + i * 65536 + j * 4096)
            ram[0x311000:0x311000 + 0x9e400 - 0x400] = new[0x400:0x9e400]
            pl, drv, snd, wrap, ds, ring = 0x1ff868, 0xcd140, 0x222760, 0x222260, 0x250000, 0x260000
            for a, v in ((pl + 0x40, 4), (pl + 0x92c, 1), (pl + 0x33f0, drv), (drv + 56, 60), (drv + 12, snd), (drv + 72, budget), (snd + 48, 16384), (snd + 12, rate),
                         (snd + 60, 32), (snd + 64, wrap), (wrap + 4, ds), (ds, 0x1c21240), (ds + 56, 65536), (ds + 132, 4 * rate), (ds + 80, ring), (ring + 24, 6144),
                         (ring + 40, 0x270000), (ring + 4, 2720), (ring + 8, 128), (0x204abc, 1)): V(a, v)
            f = t / f"{rate}.ram"; f.write_bytes(ram); shots.append(str(f))
        sp.run(["cc", "-std=c11", "-O2", "-fno-pie", "-no-pie", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined",
                "-DKUI_ARMADA_CE_STREAM=1", f"-I{REPO}/include", f"-I{REPO}/src/loader", "proof.c", "-o", "proof"], cwd=t, check=True)
        sp.run(["./proof", *shots], cwd=t, check=True, env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})


def report():
    """the production save on the repository's card model, with the movie rows, read back from the slot"""
    from test_ce_report import COMMON, READER
    s = (REPO / "tests/test_ce_report.c").read_text()
    s = sub(s, '#include "../src/loader/armada_ce_stream_report.c"', '''#include "armada_ce_stream_report.c"
static uint32_t read_guest(uint32_t a) {return a==0x8c008338u?483398u:a==0x8cfbc004u?0x53464431u:a==0x8cfbcc80u?1u:0u;}
#define SFD_TEST_READ(a) read_guest(a)
#include "sfd_proof.inc"
''')
    s = sub(s, "assert(values==(name==2u", "if(row[0]=='T') {assert(values==(row[1]==' '?5u:8u));} else assert(values==(name==2u")
    s = sub(s, '.product="T-1",.product_bytes=3u', '.product="T41403N",.product_bytes=7u')
    s = sub(s, "    /* The launch record,", """    (void)sfd_sample;live=matched=1016;counts=0x53052a03;at_exit=3;
    for(unsigned k=0;k<3;++k) clips[k]=(struct sfd_window){.reads=101+k,.span=10599,.seen=100+k,.empty=7,.minpcm=576,.minds=1520,.ds_seen=95,.low=0,.late=49+k};
    /* The launch record,""")
    with tempfile.TemporaryDirectory() as t:
        t = P(t); (t / "fixture.c").write_text(s)
        core = [str(REPO / "src/core" / k) for k in ("toy_survey.c", "retail_image.c", "data.c", "wce_probe_fat.c")]
        sp.run(["cc", *COMMON, *READER, f"-I{REPO}/tests", "-DKUI_CE_SFD_PROOF=1", "-DKUI_WINCE_CDDA_WWP=1", "-DKUI_CE_SCI_SLOW_AFTER_OVERRUN=1", "-DKUI_SCI3=1", "-DKUI_SCI3_SLICE=1",
                "-DKUI_SCI_STREAM_TOKEN_SLICED=1", "-fsanitize=undefined", "-fno-sanitize-recover=all", "-fno-pie", "-no-pie", "fixture.c", str(REPO / "src/loader/sd_reader.c"),
                str(REPO / "src/dreamcast/sci_sd_storage.c"), *core, "-o", "test"], cwd=t, check=True)
        sp.run(["./test", "STREAM.TXT"], cwd=t, check=True)
        sys.path.insert(0, str(P(__file__).resolve().parent)); import result
        r = result.movies((t / "STREAM.TXT").read_bytes())
        assert len(r) == 1 and r[0]["state"] == 1 and r[0]["matched"] == 1016 and r[0]["run"] == r[0]["exit"] == 3
        assert [(m["N"], m["SHORT"], m["LATE"], m["MINPCM"], m["reads"]) for m in r[0]["movies"].values()] == [(100, 42, 49, 576, 101), (101, 5, 50, 576, 102), (102, 83, 51, 576, 103)]
        print("PASS the movie rows come back from a saved slot with every other row in place")


if __name__ == "__main__": globals()[sys.argv[1]]()
