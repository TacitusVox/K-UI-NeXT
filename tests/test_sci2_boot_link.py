#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the actual boot image, including its SD envelope and SH-4 callers."""
from pathlib import Path
import argparse
import hashlib
import struct
import subprocess
import sys

from test_sci2_gui_link import ROOT, relocations, symbols

sys.path.insert(0, str(ROOT / "tools"))
import rebuild_boot_v3
import runtime_package

COMMON = {
    "arch_exec", "kui_boot_image_read_mode", "kui_ext4_boot_read_path", "kui_bootstrap_start",
    "kui_bootstrap_measure", "kui_boot_read_open", "kui_boot_sci_close", "kui_boot_storage_halted",
    "sci2_sh4_open", "sci2_sh4_close", "sci2_read_stream", "kui_sci2_card_identity",
    "kui_sci2_boot_raw", "kui_sci2_close", "kui_vmu_sd_identity_read",
    "sd_init_ex", "sd_read_blocks", "kui_ata_read",
}
WRITERS = {
    "kui_boot_verify_report", "kui_bench_start", "kui_report_save", "kui_storage_probe",
    "kui_sci2_native_open", "kui_sci2_native_enable_write", "kui_sci2_native_close",
    "kui_sci2_guard_vmu_writes", "sci2_write", "sci2_sync", "sci2_sh4_tx_frame",
    "disk_write", "f_write", "sd_write_blocks", "kui_ata_write", "kui_sd_connect",
}


# KOS copies the next program into place with these six instructions.
KOS_COPY_LOOP = bytes.fromhex("06633221ff721542fa8d0471")


def check_measuring(directory, elf, payload):
    """What the measuring program times is the disc's own code: KOS's copy
    loop, instruction for instruction, and the starter's own object."""
    places = {}
    for row in subprocess.check_output(["readelf", "--wide", "--syms", elf], text=True).splitlines():
        fields = row.split()
        if len(fields) == 8 and fields[7] in ("_copy_loop", "__arch_exec_template"):
            places[fields[7]] = int(fields[1], 16) - runtime_package.ADDRESS
    template, ours = places["__arch_exec_template"] + 12, payload.find(KOS_COPY_LOOP, places["_copy_loop"])
    assert payload[template:template + 12] == KOS_COPY_LOOP, "KOS copies in another way now"
    assert ours - places["_copy_loop"] in range(0, 20, 4) and payload.count(KOS_COPY_LOOP) == 2, places
    assert (directory / "src/bootstage/stage1_load.o").read_bytes() == \
        (ROOT / "build/stage1/stage1_load.o").read_bytes()
    assert hashlib.sha256((ROOT / "build/stage1/stage1.bin").read_bytes()).hexdigest() == rebuild_boot_v3.STAGE_SHA, \
        "the starter built here is not the one on the disc"
    assert payload.count(b"Boot disc measuring\0") == 1 and b"K-UI Bootloader v4\0" not in payload
    print("PASS the measured copy loop is KOS's and the measured check is the burned starter's")


def check_cache_purge(elf, payload):
    """KOS's arch_dcache_purge_all() does nothing in code built with -Os: it
    writes 0 to F4000008+32i, and with that association bit only an entry of
    tag 0 would obey (SH7750 manual, 4.5.3). KOS's write-back loops use the
    same address rightly: they write back the tag they have just read."""
    users, constant = set(), struct.pack("<I", 0xf4000008)
    functions = [(int(f[1], 16), int(f[2], 0), f[7]) for f in map(str.split, subprocess.check_output(
        ["readelf", "--wide", "--syms", elf], text=True).splitlines()) if len(f) == 8 and f[3] == "FUNC"]
    for at in range(0, len(payload) - 3, 4):
        if payload[at:at + 4] == constant:
            address = runtime_package.ADDRESS + at
            users |= {name for start, size, name in functions if start <= address < start + size}
    assert users <= {"_arch_dcache_wback_range", "_dma_map_src_dst"}, ("whole-cache purge without effect", users)


def check(variant):
    directory = ROOT / "build/boot5" / variant
    rw = variant in ("rw", "v4", "measure", "pack")
    pictures = variant in ("v4", "measure", "pack")
    elf = directory / "bootstrap.elf"
    linked = symbols(elf)
    missing = (COMMON | (WRITERS if rw else set())) - linked
    assert not missing, ("missing boot services", missing)
    forbidden = {s for s in linked if s.startswith((
        "kui_loader_sd_", "kui_sci_sd_", "kui_sci_async_", "kui_vmu_backing_",
        "kui_sci2_legacy_", "kui_games_", "kui_disc_launcher_", "kui_sci2_trial",
    ))}
    assert not forbidden, ("legacy or launch code survived boot link", forbidden)
    assert (variant in ("measure", "pack")) == any(s.startswith("kui_measure_") for s in linked)
    assert (variant == "measure") == any(s.startswith("kui_disc_measure_") for s in linked)
    assert (variant == "pack") == any(s in linked for s in ("kui_zx_unpack", "kui_lz4_unpack", "kui_lzo_unpack"))
    if not rw:
        assert not linked & WRITERS, ("writer in read-only image", linked & WRITERS)
        assert not any(s.startswith("sci2_sh4_tx_") for s in linked)
    # Look at inputs as well. The original vmu_backing object supplies
    # CMD10 only. Its unlinked reader functions are covered by the ELF check.
    references = set()
    allowed = {"sd_get_size", "sd_init_ex", "sd_read_blocks", "sd_shutdown"}
    if rw:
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
    expected = {("src/dreamcast/" + name + ".o", fn) for name, fn in (
        ("main", "worker"), ("main", "save_report"), ("bench", "reconnect"),
        ("bench", "kui_options_refresh"), ("boot_sd", "kui_boot_verify_report"))}
    assert references == (expected if rw else set()), references

    package = (directory / "tools.kui").read_bytes()
    info = runtime_package.verify(package)
    payload, memory = runtime_package.flatten_elf(elf.read_bytes())
    assert payload == elf.with_suffix(".bin").read_bytes() == package[64:]
    assert info["memory_bytes"] == memory
    assert b" CD bootstrap build " + info["build"].encode() + b"\0" in payload
    assert (b"SCI2 / Card tools" if rw else b"SCI2 / Read only") in payload
    check_cache_purge(elf, payload)
    if variant == "measure":
        check_measuring(directory, elf, payload)
    elif variant == "pack":
        assert payload.count(b"Compressed sector times\0") == 1 and b"Boot disc measuring\0" not in payload
        assert b"K-UI Bootloader v4\0" not in payload
    else:
        assert (b"K-UI Bootloader v4\0" if variant == "v4" else b"K-UI Bootloader v3\0") in payload
    if pictures:
        from build_boot_v4 import ART, frame
        import zlib
        for name in ART:
            assert payload.count(zlib.compress(frame(name), 9)) == 1, name
        assert b"K-UI Bootloader v3\0" not in payload
        print("PASS V4 menu and all three exact compressed pictures in the SH-4 program")
    marker = struct.pack("<5I", 0x5349554b, 0x544f4f42, 1, 3, 0xfffffffc)
    assert payload.count(marker) == 1 and payload.index(marker) % 4 == 0
    print("PASS SCI2", variant, info["build"], "boot routes, SD marker, writer policy and package")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Link checks require Python assertions")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("variant", choices=("ro", "rw", "v4", "measure", "pack"))
    check(parser.parse_args().variant)
