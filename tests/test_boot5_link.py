#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the linked programs of boot disc version 5: the disc program, which
never writes to a card, and the tools program. docs/boot-disc-plan.md 2.12."""
import argparse
import struct
import subprocess
import sys

from test_sci2_boot_link import COMMON, KOS_COPY_LOOP, ROOT, WRITERS, check_cache_purge
from test_sci2_gui_link import relocations, symbols

sys.path.insert(0, str(ROOT / "tools"))
import runtime_package
from sh4_mini import Machine

TRANSPORT = struct.pack("<5I", 0x5349554b, 0x544f4f42, 1, 3, 0xfffffffc)


def undefined(path):
    """The names an object file asks the linker for."""
    out = subprocess.run(["sh-elf-nm", "-u", str(path)], check=True, capture_output=True, text=True).stdout
    return {line.split()[-1].lstrip("_") for line in out.splitlines() if line.strip()}


def origin_record(role):
    """include/kui/boot_origin.h: thirteen words, nothing filled in."""
    words = [0x4249554B, 0x4749524F, 2, role] + [0] * 8
    return struct.pack("<13I", *words, ~sum(words) & 0xFFFFFFFF)


def check(variant):
    directory = ROOT / "build/boot5" / variant
    tools = variant == "tools5"
    elf = directory / "bootstrap.elf"
    linked = symbols(elf)
    # The hand-over is the new one; the library's is not linked.
    missing = ((COMMON - {"arch_exec", "kui_boot_image_read_mode", "kui_bootstrap_start", "kui_bootstrap_measure"})
               | {"kui_boot_exec", "kui_boot_load", "kui_boot_load_files", "kui_boot_hand_over"}
               | (WRITERS if tools else {"kui_boot_check_card"})) - linked
    # The library's hand-over is in the disc program for the rehearsal page's
    # switch alone, and one file refers to it; the tools program has none.
    assert ("arch_exec" in linked) == (not tools), "the library's hand-over"
    # The objects of this link, from its map: the folder may hold older ones.
    objects = [ROOT / line.split()[1] for line in (directory / "bootstrap.map").read_text().splitlines()
               if line.startswith("LOAD build/boot5/") and line.endswith(".o")]
    assert len(objects) > 50
    users = sorted(str(path.relative_to(directory)) for path in objects if "arch_exec" in undefined(path))
    assert users == ([] if tools else ["src/bootdisc/rehearse.o"]), users
    # The loader is the new one: version 4's reads the file a second way.
    assert not linked & {"kui_boot_image_read_mode", "kui_runtime_read", "kui_bootstrap_load", "kui_bootstrap_start",
                         "kui_bootstrap_measure"}, "version 4's loader is linked"
    # The screens are the new ones, and the disc program has no worker thread.
    assert {"kui_b5_draw", "kui_b5_draw_load", "kui_b5_input"} <= linked
    assert not linked & {"kui_boot_ui_draw", "kui_boot_ui_input", "kui_boot_ui_init"}, "version 4's screens are linked"
    assert ("worker" in linked) == tools and ("thd_create_ex" in linked or not tools)
    title = b"K-UI Card tools v5\0" if tools else b"K-UI Bootloader v5\0"
    assert not missing, ("missing boot services", missing)
    forbidden = {s for s in linked if s.startswith((
        "kui_loader_sd_", "kui_sci_sd_", "kui_sci_async_", "kui_vmu_backing_",
        "kui_sci2_legacy_", "kui_games_", "kui_disc_launcher_", "kui_sci2_trial",
        "kui_measure_", "kui_disc_measure_",
    ))} - {"kui_measure_find_file", "kui_measure_find_table", "kui_disc_measure_begin", "kui_disc_measure_read"}
    assert not forbidden, ("legacy, launch or measuring code in a boot program", forbidden)
    if not tools:
        assert not linked & WRITERS, ("writer in the disc program", linked & WRITERS)
        # The port's own close ends a transmit that was left open; nothing in
        # this program can begin one.
        assert {s for s in linked if s.startswith("sci2_sh4_tx_")} <= {"sci2_sh4_tx_finish"}
    # Row 12: the library's start and stop of sound and video are replaced by
    # the routines without the clearing; its sound start is not linked at all.
    wraps = {"wrap_spu_init", "wrap_vid_init", "wrap_spu_shutdown", "wrap_vid_shutdown"}
    assert wraps <= linked and not linked & {"spu_init", "spu_cdda_init"}, wraps - linked
    # The inputs as well: only the card glue may call the serial card library,
    # and only the named functions may open a card for writing.
    references = set()
    allowed = {"sd_get_size", "sd_init_ex", "sd_read_blocks", "sd_shutdown"}
    if tools:
        allowed.add("sd_write_blocks")
    for line in elf.with_suffix(".map").read_text().splitlines():
        if not line.startswith("LOAD build/") or not line.endswith(".o"):
            continue
        path = ROOT / line[5:]
        name = path.relative_to(directory).as_posix()
        if name == "src/loader/vmu_backing.o":
            continue
        assert not name.startswith("src/loader/"), name
        for fn, target in relocations(path):
            if target == "kui_sd_connect":
                references.add((name, fn))
            else:
                assert name == "src/dreamcast/boot_sd.o" and target in allowed, (name, fn, target)
    expected = {("src/bootdisc/main.o", "worker"), ("src/bootdisc/main.o", "save_report"),
                ("src/dreamcast/bench.o", "reconnect"), ("src/dreamcast/bench.o", "kui_options_refresh"),
                ("src/dreamcast/boot_sd.o", "kui_boot_verify_report")}
    assert references == (expected if tools else set()), references

    package = (directory / "program.kui").read_bytes()
    info = runtime_package.verify(package)
    payload, memory = runtime_package.flatten_elf(elf.read_bytes())
    assert payload == elf.with_suffix(".bin").read_bytes() == package[64:]
    assert info["memory_bytes"] == memory
    assert b" build " + info["build"].encode() + b"\0" in payload
    assert title in payload and b"Bootloader v4" not in payload
    check_cache_purge(elf, payload)
    # The copy loop of the new hand-over is KallistiOS's, instruction for instruction.
    loop = Machine.symbols(elf)["_kui_boot_exec_template_loop"] - runtime_package.ADDRESS
    # The disc program also carries the library's own, for the rehearsal page.
    assert payload[loop:loop + 12] == KOS_COPY_LOOP and payload.count(KOS_COPY_LOOP) == (1 if tools else 2)
    assert payload.count(TRANSPORT) == 1 and payload.index(TRANSPORT) % 4 == 0
    # One origin record, blank, with this program's role, at a multiple of four.
    role = 2 if variant == "tools5" else 1
    blank = origin_record(role)
    assert payload.count(blank) == 1 and payload.index(blank) % 4 == 0
    # (The two names also stand together in literal pools; the loader asks for
    # the whole record, check word included.)
    assert not payload.count(origin_record(3 - role)), "the other program's record"
    assert {"kui_boot_origin_record", "kui_boot_origin_take"} <= linked
    print("PASS boot disc 5", variant, info["build"], len(package), "bytes: routes, transport record,",
          "writes" if tools else "no writing routine", "and package")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Link checks require Python assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=("disc5", "tools5"))
    check(parser.parse_args().variant)
