#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Inspect a freshly built distribution GUI, including the functions allowed to reach SCI."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"


def symbols(path, undefined=False):
    output = subprocess.check_output(["readelf", "--wide", "--syms", path], text=True)
    result = set()
    for line in output.splitlines():
        fields = line.split()
        if len(fields) >= 8 and (fields[6] == "UND") == undefined:
            result.add(fields[7].lstrip("_"))
    return result


def linked_references():
    # Inspect the actual GUI link. Other builds (CD, probes and comparison
    # configurations) can legitimately leave old objects in build/dc.
    objects = {}
    for line in (BUILD / "kui-runtime.map").read_text().splitlines():
        if line.startswith("LOAD build/dc/") and line.endswith(".o"):
            name = line[len("LOAD build/dc/"):]
            objects[name] = symbols(BUILD / "dc" / name, undefined=True)
    assert "main-runtime.o" in objects, "Missing GUI objects in runtime map"
    return objects


# Check the calling function, not just the file. GD Play's SCI2 menu and
# its original launch path live in the same object. The adapter's internal
# call is for a pinned SCIF or IDE selection only.
LAUNCH_OPEN = {
    "src/apps/disc_launcher.o": {"kui_disc_launcher_prepare_module"},
    "src/apps/disc_region.o": {"kui_disc_region_load"},
    "src/apps/disc_vmu_launcher.o": {"kui_disc_launcher_prepare_vmu", "selected_card"},
    "src/apps/games_image_probe.o": {"kui_games_image_probe_prepare"},
    "src/apps/games_probe.o": {"kui_games_probe_prepare"},
    "src/apps/games_retail.o": {"prepare_source"},
    "src/apps/smash_launch_timing.o": {"kui_smash_launch_timing_finish"},
}
ADAPTER = "src/dreamcast/sd_gui.o"
SD_OPEN = {**LAUNCH_OPEN, ADAPTER: {"kui_sci_native_route"}}
RAW_IO = {
    ADAPTER: {
        "open_device": {"kui_sci_sd_acquire", "kui_sci_sd_bus", "kui_loader_sd_init_bus", "sd_init_ex"},
        "read_blocks": {"kui_loader_sd_read", "kui_loader_sd_read_multi", "sd_read_blocks"},
        "write_blocks": {"kui_sci_sd_write", "sd_write_blocks"},
        "sync_card": {"kui_sci_sd_sync", "sd_read_blocks"},
        "blocks": {"sd_get_size"},
        "kui_sd_disconnect": {"sd_shutdown", "kui_loader_sd_shutdown"},
    },
    "src/apps/disc_vmu_card.o": {"disc_card_raw_begin": {"kui_sd_raw_read_ops"}},
    "src/apps/games_retail.o": {"games_card_raw_begin": {"kui_sd_raw_read_ops"}},
    "src/loader/sd_reader.o": {"kui_loader_sd_read_multi": {"kui_loader_sd_stream_start"}},
    # Only the CID helper survives garbage collection in the stock GUI.
    "src/loader/vmu_backing.o": {"kui_vmu_backing_read": {"kui_loader_sd_read", "kui_loader_sd_stream_stop"}},
}
# The network adapters use the SCI pins for SPI. They never mount a card.
NETWORK_IO = {
    "src/dreamcast/sci_port.o": {
        "kui_sci_open": {"sci_init", "sci_shutdown"},
        "kui_sci_close": {"sci_shutdown"},
        "kui_sci_select": {"sci_spi_set_cs"},
        "kui_sci_dma_transfer": {"sci_spi_read_data", "sci_spi_rw_data"},
        "kui_sci_async": {"sci_spi_set_cs", "sci_spi_write_data"},
        "async_stop": {"sci_spi_set_cs"},
    },
    "src/dreamcast/w5500_sci.o": {
        "frame": {"sci_spi_read_data", "sci_spi_write_data", "kui_sci_dma_transfer", "kui_sci_select"},
        "frame_async": {"kui_sci_async"},
        "idle_async": {"kui_sci_idle"},
        "open_level": {"kui_sci_open"},
        "close_port": {"kui_sci_close"},
        "cancel_async": {"kui_sci_port_async_cancel"},
    },
    "src/dreamcast/wifi_sci.o": {
        "transfer": {"sci_spi_rw_data", "kui_sci_dma_transfer", "kui_sci_select"},
        "open_level": {"kui_sci_open"},
        "close_port": {"kui_sci_close"},
    },
}


ROUTES = {**RAW_IO, **NETWORK_IO}
GUARDED = {sym for funcs in ROUTES.values() for targets in funcs.values() for sym in targets}


def guarded(symbol):
    return symbol == "kui_sd_connect" or symbol in GUARDED or symbol.startswith((
        "sci_spi_", "sd_", "kui_loader_sd_read", "kui_loader_sd_stream_", "kui_loader_sd_init"))


def relocations(path):
    # The distribution builds with -ffunction-sections. Include pointers in
    # data/rodata as well, so a dispatch table cannot hide a new caller.
    output = subprocess.check_output(["readelf", "--wide", "--relocs", path], text=True)
    section = ""
    for line in output.splitlines():
        if line.startswith("Relocation section "):
            section = line.split("'")[1].removeprefix(".rela").removeprefix(".rel")
            continue
        if section.startswith((".debug", ".eh_frame")):
            continue
        fields = line.split()
        if len(fields) < 5 or not fields[2].startswith("R_SH_"):
            continue
        # GCC names cloned and split sections e.g. .text.function.isra.0.
        symbol = fields[4].removeprefix(".text.").lstrip("_").split(".")[0]
        if guarded(symbol):
            caller = section[6:].split(".")[0] if section.startswith(".text.") else section
            yield caller, symbol


def check_routes(objects):
    expected = {(obj, fn) for obj, functions in SD_OPEN.items() for fn in functions}
    opens = set()
    for obj, undefined in objects.items():
        found = set()
        for caller, symbol in relocations(BUILD / "dc" / obj):
            found.add(symbol)
            if symbol == "kui_sd_connect":
                opens.add((obj, caller))
                continue
            allowed = ROUTES.get(obj, {}).get(caller, set())
            assert symbol in allowed, ("unexpected raw SD or SCI reference", obj, caller, symbol)
        unresolved = {sym for sym in undefined if guarded(sym)} - found
        assert not unresolved, ("unattributed SD or SCI reference", obj, unresolved)
    assert opens == expected, ("unexpected SD opens", opens - expected, "missing", expected - opens)


def main():
    if not __debug__:
        raise RuntimeError("Link checks require Python assertions")
    assert (BUILD / "dc/sci2-storage.config").read_text().split() == ["1"] * 5, "SCI2 route disabled"
    elf = BUILD / "kui-runtime.elf"
    header = subprocess.check_output(["readelf", "-h", elf], text=True)
    assert "Renesas / SuperH SH" in header
    required = {"kui_sci2_discover", "kui_sci2_check_card", "kui_sci_audit_copy",
                "kui_sci_audit_idle", "kui_disc_region_menu_load", "kui_disc_region_load"}
    required.update({"kui_sci2_native_open", "kui_sci2_native_close", "kui_sci2_native_finish_test",
                     "kui_sci_native_route", "kui_sci2_guard_vmu_writes"})
    required.update({"kui_storage_session_reopen", "kui_storage_session_retry_read",
                     "kui_storage_session_check", "kui_sci2_native_trial"})
    required.update({"kui_games_retail_prepare_launch_session_card", "kui_disc_launcher_prepare_module",
                     "kui_disc_launcher_prepare_vmu", "kui_vmu_sd_identity_read"})
    linked = symbols(elf)
    # The W5500 still uses kui_sci_async, unrelated to the SD experiments.
    legacy = {"kui_sci2_legacy_open", "kui_sci2_legacy_close", "kui_sci2_local_open",
              "kui_sci2_local_finish", "kui_sci2_capture_open", "kui_sci2_capture_close",
              "kui_sci2_saved_open", "kui_sci2_ftp_open", "kui_sci2_trial"}
    obsolete = (legacy & linked) | {s for s in linked if s.startswith(("kui_sd_async_", "kui_sci_async_"))}
    objects = linked_references()
    check_routes(objects)
    assert "kui_vmu_backing_read" not in linked, "raw VMU backing reader retained by the GUI"
    assert not obsolete, ("obsolete SCI paths", obsolete)
    assert required <= linked, ("missing SCI2 symbols", required - linked)
    for obj, refs in objects.items():
        if obj not in LAUNCH_OPEN and obj != "src/dreamcast/storage_session.o":
            assert "kui_sd_disconnect" not in refs, obj

    def expect(obj, expected):
        assert expected <= objects[obj], (obj, expected - objects[obj])

    shared = {"kui_storage_session_open_media", "kui_storage_session_close"}
    expect("bench-runtime.o", {"kui_storage_session_open_benchmark", "kui_storage_session_close"})
    expect("src/apps/games_covers.o", {"kui_games_storage_open", "kui_games_storage_release"})
    expect("src/apps/wifi_update.o", shared)
    for app in ("disc_region", "disc_vmu_launcher"):
        expect("src/apps/" + app + ".o", shared | {"kui_sd_disconnect"})
    expect("src/dreamcast/storage_session.o", {"kui_sci2_native_open", "kui_sci2_native_finish_test",
                                               "kui_sci2_native_close", "kui_sci_native_route"})
    expect("src/dreamcast/sci2_native.o", {"kui_sci2_discover", "kui_sci2_native_stream",
                                          "kui_sci2_native_enable_write"})
    for app in ("vmu", "vmu_import"):
        expect("src/apps/" + app + ".o", {"kui_sci2_guard_vmu_writes", "kui_sci2_card_identity",
                                         "kui_storage_session_open", "kui_storage_session_close"})
    expect("src/apps/ftp_server.o", shared | {"kui_storage_session_owned", "kui_storage_sci_reserved"})
    expect("src/apps/games_storage.o", shared | {"kui_storage_session_retry_read",
                                                "kui_storage_session_reopen_report",
                                                "kui_storage_session_open_report"})
    expect("src/apps/games_media.o", {"kui_games_scan_prepare_report"})
    expect("src/dreamcast/capture.o", {"kui_storage_session_open", "kui_storage_session_close",
                                      "kui_sci2_native_trial", "kui_sci2_native_verify_reads"})
    expect("src/dreamcast/sci2_trial.o", {"kui_storage_session_reopen", "kui_storage_session_reopen_bounded"})
    expect("src/dreamcast/sci2_check.o", {"kui_storage_session_check", "kui_storage_session_close",
                                         "kui_sci2_card_identity"})
    expect("main-runtime.o", {"kui_disc_region_menu_load", "kui_sci2_check_card", "kui_sci_audit_copy",
                              "kui_storage_session_open", "kui_storage_session_close", "kui_sci2_native_trial",
                              "kui_sci2_native_verify_recovered"})
    assert "kui_disc_region_load" not in objects["main-runtime.o"]
    print("PASS SH-4 GUI SCI2 routes, launch isolation and exclusion of legacy probes")


if __name__ == "__main__":
    main()
