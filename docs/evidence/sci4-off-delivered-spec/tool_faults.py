#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deliberate faults against tools/build_sci4_physical.py (host only).

usage: tool_faults.py REPO SCRATCH [REVISION]

Run with the SH toolchain on PATH and KOS's environ.sh sourced, as the tool
itself needs them. REPO is a checkout that holds the tool; REVISION (default
HEAD) is the commit it takes the driver, the recipe and the gate from. Each
fault changes one thing while the tool runs, in memory or in the tool's own
temporary tree, and never in REPO. The tool must stop with the message named
for that fault. One run without a fault comes first and must pass. Exit 1 if
that run fails or any fault is not caught by its own check.
"""
import importlib
from pathlib import Path
import subprocess
import sys

repo, scratch = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
sys.path.insert(0, str(repo / "tools"))
import build_sci4_physical as tool  # noqa: E402

revision = tool.vga.git("rev-parse", "--verify", (sys.argv[3] if len(sys.argv) > 3 else "HEAD") + "^{commit}").decode().strip()
STAGE_SOURCE = "src/loader/retail_stage.c"
STAGE_TEXT = b'"STORAGE WAS READ ONLY"'


class Make:
    """subprocess for the tool, with the exchange's make command rewritten."""

    def __init__(self, rewrite):
        self.rewrite = rewrite
        self.check_output = subprocess.check_output
        self.STDOUT = subprocess.STDOUT

    def run(self, command, **options):
        if command[0] == "make" and tool.RECIPE in command:
            command = self.rewrite(list(command))
        return subprocess.run(command, **options)


def swap(old, new):
    def rewrite(command):
        assert any(part.startswith(old) for part in command), (old, command)
        return [new if part.startswith(old) and new is not None else part
                for part in command if not (part.startswith(old) and new is None)]
    return rewrite


def chain(*rewrites):
    def rewrite(command):
        for step in rewrites:
            command = step(command)
        return command
    return rewrite


def after_exchange(change):
    original = tool.exchange

    def exchange(tree, revision, log):
        result = original(tree, revision, log)
        change(tree)
        return result
    tool.exchange = exchange


def stage_text(replacement):
    def change(tree):
        path = tree / STAGE_SOURCE
        body = path.read_bytes()
        assert body.count(STAGE_TEXT) == 1
        path.write_bytes(body.replace(STAGE_TEXT, replacement))
    return change


def parent_pin():
    tool.PARENT_SHA256 = "0" * 64


def sci3_only():
    tool.subprocess = Make(swap("KUI_SCI4=", "KUI_SCI4=0"))
    tool.SCI4_DIR = "build/retail-physical-sci3-test"


def old_driver():
    tool.subprocess = Make(chain(swap("KUI_SCI3=", "KUI_SCI3=0"), swap("KUI_SCI4=", "KUI_SCI4=0")))
    tool.SCI4_DIR = "build/retail-physical-control-test"


def other_label():
    tool.subprocess = Make(swap("BUILD_ID=", "BUILD_ID=0123456789ab"))


def no_own_label():
    tool.subprocess = Make(swap("KUI_SCI_BUILD_ID=", None))


def stage_changed():
    after_exchange(stage_text(b'"STORAGE WAS READ 0NLY"'))


def stage_grew():
    after_exchange(stage_text(b'"STORAGE WAS READ ONLY NOW"'))


def driver_present():
    original = tool.exchange

    def exchange(tree, revision, log):
        (tree / tool.DRIVER).parent.mkdir(parents=True, exist_ok=True)
        (tree / tool.DRIVER).write_bytes(b"/* already here */\n")
        return original(tree, revision, log)
    tool.exchange = exchange


def gate_differs():
    original = tool.show

    def show(revision, name):
        body = original(revision, name)
        if name == tool.GATE:
            assert body.count(b"STACK_GUARD_BYTES = 16") == 1
            body = body.replace(b"STACK_GUARD_BYTES = 16", b"STACK_GUARD_BYTES = 32")
        return body
    tool.show = show


FAULTS = (
    ("the pinned parent is another file", parent_pin, "Main's VGA build not reproduced"),
    ("the recipe builds SCI3 without the speed step", sci3_only, "does not report SCI4's capture"),
    ("the recipe builds the old driver", old_driver, "The SCI resident is still the parent's"),
    ("the exchange build has another build label", other_label, "Another resident changed"),
    ("the exchanged resident gets no label of its own", no_own_label, "does not name its own build"),
    ("one letter of a stage text changes", stage_changed, "differs from the parent's at payload offset"),
    ("a stage text grows by four bytes", stage_grew, "changed their length"),
    ("the recorded source already holds a driver file", driver_present, "The recorded source already holds"),
    ("the revision's gate reads a module differently", gate_differs, "reads the parent differently"),
)


def run(name):
    dest = scratch / name
    (dest / "release").mkdir(parents=True)
    return tool.qualify(dest, revision, 4)


status = 0
try:
    result = run("0-no-fault")
    print("PASS without a fault: module %s, %d bytes" % (result["module"]["sha256"][:12], result["module"]["bytes"]))
except Exception as error:  # noqa: BLE001
    print("FAILED without a fault: %r" % error)
    sys.exit(1)
for number, (what, plant, expected) in enumerate(FAULTS, 1):
    importlib.reload(tool)
    plant()
    try:
        run("%d-fault" % number)
        print("MISSED  %d. %s: the tool passed" % (number, what))
        status = 1
    except ValueError as error:
        caught = expected in str(error)
        print("%s  %d. %s\n        %s" % ("CAUGHT" if caught else "OTHER ", number, what, str(error)[:150]))
        status |= not caught
    except Exception as error:  # noqa: BLE001
        print("OTHER   %d. %s\n        %r" % (number, what, error))
        status = 1
print("NOT every fault was caught by its own check" if status else
      "%d of %d deliberate faults caught by their own check" % (len(FAULTS), len(FAULTS)))
sys.exit(status)
