#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build and run the Windows CE boot audit (docs/wince-boot-audit.md).

Without arguments: a generated disc through tests/test_wince_boot_audit.c, and
the faults it must refuse. With private inputs (never committed):

    test_wince_boot_audit.py --discs LIST MODULE.kui...  > results.jsonl

LIST names one text file for each disc: a line with the number of tracks,
session LBA, boot file LBA and size, boot file name, the IP.BIN's and the boot
file's paths and a label, then a line for each track with its first and end
LBA, control, sector size and file size.

The stage's admission code is cut verbatim from src/loader/retail_stage.c.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def function(source, signature):
    start = source.index(signature)
    at = source.index("{", start) + 1
    depth = 1
    while depth:
        depth += (source[at] == "{") - (source[at] == "}")
        at += 1
    return source[start:at]


def stage_code():
    source = (ROOT / "src/loader/retail_stage.c").read_text()
    begin = source.index("static uint8_t ce_prefix[")
    tables = "static uint32_t ce_kernel[KUI_RETAIL_CE_KERNEL_WORDS];"
    end = source.index(tables) + len(tables)
    last = "    return plan.body.bytes;\n}\n"
    begin_load = source.index("static uint32_t ce_literal(")
    return "\n".join([function(source, "static void load_sectors("), source[begin:end],
                      source[begin_load:source.index(last, begin_load) + len(last)]])


def make(directory):
    listing = subprocess.run(["make", "-s", "-pn", "-f", "Makefile", "__none__"], cwd=ROOT,
                             capture_output=True, text=True).stdout
    values = dict(line.replace(" := ", " = ", 1).split(" = ", 1) for line in listing.splitlines()
                  if line.startswith(("KWLINK = ", "INCLUDES = ", "ARMADA_PREPARE_TEST_SOURCES := ")))
    includes = values["INCLUDES"].replace("$(KWLINK)", values["KWLINK"]).split()
    sources = values["ARMADA_PREPARE_TEST_SOURCES"].split()
    (directory / "wince_boot_audit_stage.inc").write_text(stage_code())
    compiler = os.environ.get("CC", "cc")
    flags = ["-std=c11", "-O2", "-g", "-Wall", "-Wextra", "-Werror", "-Wno-misleading-indentation", "-Wno-unused-function",
             "-fsanitize=undefined", "-fno-sanitize-recover=all", "-ffunction-sections", "-fdata-sections",
             "-Itests", "-Isrc/dreamcast", f"-I{directory}"] + includes
    whole = ["-DKUI_RETAIL_MANIFEST_CAPACITY=1", "-DKUI_RETAIL_EXTENDED_MAP=1"]
    jobs = [("audit.o", "tests/test_wince_boot_audit.c", whole),
            ("map96.o", "tests/retail_image_map96.c", whole),
            ("stage.o", "tests/wince_boot_audit_stage.c", whole + ["-DKUI_RETAIL_CE=1"]),
            ("metadata.o", "src/core/game_metadata.c", ["-Dkui_game_metadata_read=audit_metadata_read",
                                                          "-Dkui_game_metadata_status_text=audit_metadata_text"])]
    sources += ["src/core/ce_load_plan.c", "src/core/japanese_text.c"]
    jobs += [(f"s{i}.o", name, whole) for i, name in enumerate(sources)]
    running, objects = [], []
    for name, source, extra in jobs:
        objects.append(str(directory / name))
        while len([p for p in running if p.poll() is None]) >= 2:
            next(p for p in running if p.poll() is None).wait()
        running.append(subprocess.Popen([compiler, *flags, *extra, "-c", source, "-o", objects[-1]], cwd=ROOT))
    if any(p.wait() for p in running):
        sys.exit("the audit did not compile")
    subprocess.run([compiler, "-fsanitize=undefined", *objects, "-Wl,--gc-sections", "-o", str(directory / "audit")],
                   cwd=ROOT, check=True)
    return directory / "audit"


def main():
    with tempfile.TemporaryDirectory(prefix="kui-wince-audit-") as name:
        program = make(Path(os.environ.get("WINCE_AUDIT_BUILD", name)))
        return subprocess.run([str(program), *(sys.argv[1:] or ["--self-test"])]).returncode


if __name__ == "__main__":
    sys.exit(main())
