#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/build_sci4_physical.py: the rule that accounts for the entry and the
stage of the rebuilt module, on made-up words (docs/sci4-off-delivered-spec.md
6.3). Host only; needs no toolchain. With a directory the tool wrote, the rule
is also run again on that output and must give the recorded counts.

    python3 tests/test_sci4_physical_account.py [TOOL_OUTPUT]
"""
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import build_sci4_physical as tool  # noqa: E402

END = tool.MOVED_FROM
OLD = [(0x8ce00000, "_start"), (0x8ce10000, "__retail_resident_sci_blob_start"), (0x8ce12000, END),
       (0x8ce12000, "__retail_resident_ide_blob_start"), (0x8ce14000, "_buffer"), (0x8ce14100, "_count")]
NEW = [(0x8ce00000, "_start"), (0x8ce10000, "__retail_resident_sci_blob_start"), (0x8ce11d00, END),
       (0x8ce11d00, "__retail_resident_ide_blob_start"), (0x8ce13d20, "_buffer"), (0x8ce13e20, "_count")]
SIZES = {(0x14000, 0x13d00)}


def words(*values):
    return struct.pack("<%dI" % len(values), *values)


def refused(old, new, text, old_symbols=OLD, new_symbols=NEW):
    try:
        tool.account_words(old, new, old_symbols, new_symbols, SIZES)
    except ValueError as error:
        assert text in str(error), (text, str(error))
        return
    raise AssertionError("accepted: " + text)


# What the rule accepts: equal words, the stage's length, and addresses that
# moved down with their symbol, with and without an offset, by either name of
# one address.
rows = tool.account_words(
    words(0x1234, 0x14000, 0x8ce12000, 0x8ce14000, 0x8ce14010, 0x8ce14104, 0x8ce10000),
    words(0x1234, 0x13d00, 0x8ce11d00, 0x8ce13d20, 0x8ce13d30, 0x8ce13e24, 0x8ce10000), OLD, NEW, SIZES)
assert [(row[0], row[3]) for row in rows] == [(4, "size"), (8, "address"), (12, "address"), (16, "address"),
                                              (20, "address")], rows
assert rows[1][4] in (END, "__retail_resident_ide_blob_start") and rows[3][4] == "_buffer+0x10", rows

# What it refuses.
refused(words(1, 2), words(1, 2, 3), "changed their length")
refused(words(1, 2) + b"\0\0", words(1, 2) + b"\0\0", "changed their length")
refused(words(0xe000d001), words(0xe000d002), "payload offset 0x0")          # an instruction changed
refused(words(0, 0x13d00), words(0, 0x14000), "payload offset 0x4")          # the size the wrong way round
refused(words(0x8ce10000), words(0x8ce0fff0), "payload offset 0x0",          # in front of the resident: must not move,
        new_symbols=[(0x8ce0fff0 if n.endswith("sci_blob_start") else a, n) for a, n in NEW])  # even with its symbol
refused(words(0x8ce14000), words(0x8ce13d24), "payload offset 0x0")          # moved by another distance
refused(words(0x8ce14000), words(0x8ce13e20), "payload offset 0x0")          # now points at another symbol
refused(words(0x8ce14000), words(0x8ce14020), "payload offset 0x0",          # moved up, with its symbol
        new_symbols=[(0x8ce14020 if n == "_buffer" else a, n) for a, n in NEW])
refused(words(0x8ce14000), words(0x8ce13d20), "does not name the end",
        old_symbols=[row for row in OLD if row[1] != END])
print("PASS the account's rule on made-up words: 5 accepted kinds, 9 refusals")

# An output folder is this script's own argument, never unittest discovery's.
if __name__ == "__main__" and len(sys.argv) > 1:
    out = Path(sys.argv[1])
    record = json.loads((out / "qualification.json").read_text())
    blobs = {}
    for folder, key in (("parent", "parent"), ("sci4", "module")):
        payload, _ = tool.flatten_elf((out / folder / "entry.elf").read_bytes())
        assert len(payload) == record[key]["runtime"]["payload_bytes"], folder
        blobs[folder] = payload
    module = (out / "release" / "retail-physical.kui").read_bytes()
    assert module[64:] == blobs["sci4"] and tool.vga.sha(module) == record["module"]["sha256"]
    assert tool.vga.sha(tool.envelope(blobs["parent"], record["parent"]["runtime"]["memory_bytes"],
                                      record["parent"]["runtime"]["build"])) == tool.PARENT_SHA256
    rows = tool.account(blobs["parent"], out / "parent", blobs["sci4"], out / "sci4")
    counts = {kind: sum(1 for row in rows if row[3] == kind) for kind in ("size", "address")}
    assert counts == record["account"]["words"], (counts, record["account"])
    listed = (out / "account.txt").read_text().splitlines()
    assert len(listed) == len(rows)
    print("PASS %s: parent %s reproduced from its files, %d size and %d address words, as recorded"
          % (out, tool.PARENT_SHA256[:12], counts["size"], counts["address"]))
