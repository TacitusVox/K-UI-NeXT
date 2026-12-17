#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Inspect a freshly built distribution GUI, including per-object routing."""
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


def main():
    elf = BUILD / "kui-runtime.elf"
    header = subprocess.check_output(["readelf", "-h", elf], text=True)
    assert "Renesas / SuperH SH" in header
    required = {"kui_sci2_discover", "kui_sci2_check_card", "kui_sci_audit_copy",
                "kui_sci_audit_idle", "kui_disc_region_menu_load", "kui_disc_region_load"}
    required.update({"kui_sci2_native_open", "kui_sci2_native_close", "kui_sci2_native_finish_test",
                     "kui_sci_native_route", "kui_sci2_guard_vmu_writes"})
    required.update({"kui_storage_session_reopen", "kui_storage_session_retry_read",
                     "kui_storage_session_check", "kui_sci2_native_trial"})
    linked = symbols(elf)
    # The W5500 still uses kui_sci_async, unrelated to the SD experiments.
    legacy = {"kui_sci2_legacy_open", "kui_sci2_legacy_close", "kui_sci2_local_open",
              "kui_sci2_local_finish", "kui_sci2_capture_open", "kui_sci2_capture_close",
              "kui_sci2_saved_open", "kui_sci2_ftp_open", "kui_sci2_trial"}
    obsolete = (legacy & linked) | {s for s in linked if s.startswith(("kui_sd_async_", "kui_sci_async_"))}
    objects = linked_references()
    # Launch-time entry points live in these translation units. The shared
    # adapter also disconnects explicitly selected SCIF and IDE devices.
    launch = {"src/apps/" + app + ".o" for app in (
        "disc_launcher", "disc_region", "disc_vmu_launcher", "games_image_probe",
        "games_probe", "games_retail", "smash_launch_timing")}
    callers = {obj for obj, refs in objects.items() if "kui_sd_connect" in refs}
    assert callers == launch, ("unexpected SD opens", callers - launch, "missing", launch - callers)
    assert not obsolete, ("obsolete SCI paths", obsolete)
    assert required <= linked, ("missing SCI2 symbols", required - linked)
    raw = {"kui_sci_sd_acquire", "kui_sci_sd_write", "kui_loader_sd_init_bus",
           "kui_loader_sd_read", "kui_loader_sd_read_multi", "sd_init_ex",
           "sd_read_blocks", "sd_write_blocks"}
    for obj, refs in objects.items():
        if obj not in launch and obj != "src/dreamcast/storage_session.o":
            assert "kui_sd_disconnect" not in refs, obj
        if obj not in ("src/dreamcast/sd_gui.o", "src/loader/vmu_backing.o"):
            assert not raw & refs, (obj, raw & refs)
        if obj not in ("src/apps/disc_vmu_card.o", "src/apps/games_retail.o"):
            assert "kui_sd_raw_read_ops" not in refs, obj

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
