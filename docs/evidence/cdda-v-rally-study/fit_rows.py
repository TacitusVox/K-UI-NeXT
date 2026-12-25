#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Prototype only, never applied to the tree: the two V-Rally rows in a copy of the memory-fit catalog.

usage: fit_rows.py TREE OUT

Copies TREE/include/kui/game_memory_fit.h and game_memory_fit_catalog.inc to OUT/include/kui and adds
the rows of rows.py to the copy, behind KUI_NATIVE_VRALLY, the way the page's commit 1 does:
the edits before the profile table, the profiles at its end. Works on any later catalog too.
"""
import os
import sys
import zlib

import importlib.util

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location("rows", os.path.join(HERE, "rows.py"))

GUARD = "#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY\n"
ID = {"1314": ("T15110N", "V1.001", "U", 2401060, 0x4F65A454, "kui_memory_fit_vrally_us"),
      "1393": ("T15105D 50", "V0.002", "E", 2399460, 0x9AD00B70, "kui_memory_fit_vrally2_eu")}


def main(tree, out):
    sys.argv = ["rows.py", "", "check"]
    rows = importlib.util.module_from_spec(SPEC)
    SPEC.loader.exec_module(rows)
    folder = os.path.join(out, "include", "kui")
    os.makedirs(folder, exist_ok=True)
    for name in ("game_memory_fit.h", "game_memory_fit_catalog.inc"):
        text = open(os.path.join(tree, "include", "kui", name)).read()
        if name.endswith(".inc"):
            table = "static const struct kui_game_vga_profile kui_game_memory_fit_profiles[] = {\n"
            assert text.count(table) == 1 and text.endswith("};\n") and "KUI_NATIVE_VRALLY" not in text
            edits, profiles = GUARD, GUARD
            for key, (product, version, area, size, crc, label) in ID.items():
                edits += "static const struct kui_game_vga_edit %s[] = {\n" % label
                edits += "".join("    {0x%06x, 0x%04x, 0x%04x},\n" % row for row in rows.G[key]["fit"]) + "};\n"
                profiles += '    {"%s", "%s", \'%s\', %du, 0x%08xu,\n        %s,\n        sizeof(%s) / sizeof(%s[0]),\n        NULL, 0, NULL, 0},\n' % (
                    product, version, area, size, crc, label, label, label)
            text = text.replace(table, edits + "#endif\n\n" + table)
            text = text[:-len("};\n")] + profiles + "#endif\n};\n"
        open(os.path.join(folder, name), "w").write(text)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
