# SPDX-License-Identifier: GPL-3.0-only
"""The rows of read_rows.py through the reader's own row code (include/kui/game_memory_fit.h).

usage: python3 -I apply_test.py

In a temporary folder the catalog gets the five programs' rows. Then, for each
disc's own IP.BIN and program, the header's identify, check and apply steps run
as the stage runs them, compiled for the host. K-UI's record names a shorter
program for Centipede (3,201,376 of 3,332,420 bytes, results/launch-answers.txt)
and the stage applies rows with that number, so the apply runs twice: with the
number the stage has at the handoff, and with the row's own. Last, every other
per-game table is searched for rows of the same programs at the same places.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import read_rows  # noqa: E402

NAMED = {"131-T40602N-CENTIPEDE": 3201376}  # every other program is named whole
HARNESS = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
static uint8_t *file(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); if (!f) exit(2);
    fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); rewind(f);
    uint8_t *b = malloc(*n); if (fread(b, 1, *n, f) != *n) exit(2);
    fclose(f); return b;
}
int main(int c, char **v) { /* IP PROGRAM WANTED CRC NAMED [PRODUCT VERSION AREA] */
    size_t n, m, k; uint8_t *ip = file(v[1], &k), *a = file(v[2], &n), *w = file(v[3], &m), *b = malloc(n);
    uint32_t crc = (uint32_t)strtoul(v[4], 0, 16), named = (uint32_t)strtoul(v[5], 0, 10);
    if (c > 6) { /* the same program under another disc's name */
        memset(ip + 0x40, ' ', 16); memcpy(ip + 0x40, v[6], strlen(v[6])); memcpy(ip + 0x4a, v[7], strlen(v[7]));
        memset(ip + 0x30, ' ', 8); ip[0x30 + (v[8][0] == 'J' ? 0 : v[8][0] == 'U' ? 1 : 2)] = (uint8_t)v[8][0];
    }
    const struct kui_game_vga_profile *p = kui_game_memory_fit_candidate(ip, (uint32_t)n, crc);
    if (!p || m != n) { puts("no row"); return 1; }
    memcpy(b, a, n);
    int expected = kui_game_memory_fit_expected(p, a, (uint32_t)n);
    int first = kui_game_memory_fit_apply(p, b, named, crc), clean = !memcmp(b, first ? w : a, n);
    memcpy(b, a, n);
    int second = kui_game_memory_fit_apply(p, b, p->bytes, crc), right = !memcmp(b, w, n);
    printf("%u rows, old halfwords %s; apply with the stage's %u bytes: %s; with the row's own %u: %s\n", (unsigned)p->count,
        expected ? "match" : "DIFFER", named, first ? "applied" : "NOTHING WRITTEN", p->bytes, second && right ? "applied, the wanted program" : "WRONG");
    return !(expected && clean && second && right);
}
"""


def others():
    """Rows of the five programs in the reader's other per-game tables (include/kui/*catalog*.inc)."""
    sizes = {p["size"]: ident for ident, p in read_rows.PROGRAMS.items()}
    failed = 0
    for path in sorted(glob.glob(os.path.join(ROOT, "include", "kui", "*catalog*.inc"))):
        with open(path) as f:
            text = f.read()
        edits = {m[1]: {int(x, 16) for x in re.findall(r"\{\s*0x([0-9a-fA-F]+)u?\s*,", m[2])}
                 for m in re.finditer(r"edit (\w+)\[\]\s*=\s*\{(.*?)\n\};", text, re.S)}
        for m in re.finditer(r'\{"([^"]+)",\s*"([^"]+)",\s*\'(.)\',\s*(\d+)u?,[^{}]*?((?:kui_)\w+)', text, re.S):
            if int(m[4]) in sizes:
                p, data = read_rows.program(sizes[int(m[4])])
                shared = edits.get(m[5], set()) & {o for o, _, _ in read_rows.rows(p, data)}
                failed |= bool(shared)
                print(f"{os.path.basename(path)}: {m[1]} {m[2]} has {len(edits.get(m[5], ()))} row(s), {len(shared)} at the same place")
    return failed


def main():
    failed = others()
    with tempfile.TemporaryDirectory() as tmp:
        shutil.copytree(os.path.join(ROOT, "include", "kui"), os.path.join(tmp, "kui"))
        listing = os.path.join(tmp, "rows.inc")
        subprocess.run([sys.executable, "-I", os.path.join(HERE, "read_rows.py"), "--rows", listing], check=True,
                       stdout=subprocess.DEVNULL)
        with open(listing) as f:
            text = f.read()
        profiles = "\n".join(re.findall(r"/\* profile \*/ (.*)", text))
        arrays = re.sub(r"/\* profile \*/ .*\n", "", text)
        catalog = os.path.join(tmp, "kui", "game_memory_fit_catalog.inc")
        with open(catalog) as f:
            old = f.read()
        mark = "static const struct kui_game_vga_profile kui_game_memory_fit_profiles[] = {\n"
        assert old.count(mark) == 1
        with open(catalog, "w") as f:
            f.write(old.replace(mark, arrays + mark + profiles + "\n"))
        source, binary = os.path.join(tmp, "t.c"), os.path.join(tmp, "t")
        with open(source, "w") as f:
            f.write(HARNESS)
        subprocess.run(["cc", "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", "-I", tmp, "-I", os.path.join(ROOT, "include"),
                        source, os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"), "-o", binary], check=True)
        for ident in read_rows.PROGRAMS:
            p, data = read_rows.program(ident)
            wanted = os.path.join(tmp, "wanted")
            with open(wanted, "wb") as f:
                f.write(read_rows.patched(data, read_rows.rows(p, data)))
            folder = os.path.join(read_rows.CORPUS, "games", ident)
            for name in [None] + read_rows.ALSO.get(ident, []):
                r = subprocess.run([binary, os.path.join(folder, "IP.BIN"), os.path.join(folder, "1ST_READ.BIN"), wanted,
                                    f"{p['crc']:08x}", str(NAMED.get(ident, p["size"])), *(name or [])], capture_output=True, text=True)
                failed |= r.returncode
                print(f"{name[0] + ' ' + name[1] if name else p['product'] + ' ' + p['version']}: {r.stdout.strip() or r.stderr.strip()}")
    sys.exit("FAIL" if failed else 0)


if __name__ == "__main__":
    main()
