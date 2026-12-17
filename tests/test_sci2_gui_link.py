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


def main():
    elf = BUILD / "kui-runtime.elf"
    header = subprocess.check_output(["readelf", "-h", elf], text=True)
    assert "Renesas / SuperH SH" in header
    required = {"kui_sci2_discover", "kui_sci2_check_card", "kui_sci_audit_copy",
                "kui_sci_audit_idle", "kui_disc_region_menu_load", "kui_disc_region_load"}
    missing = required - symbols(elf)
    assert not missing, missing
    direct = {"kui_sd_connect", "kui_sd_disconnect"}
    shared = {"kui_storage_session_open_media", "kui_storage_session_close"}
    for app in ("games_covers", "wifi_update", "disc_region", "disc_vmu_launcher"):
        refs = symbols(BUILD / "dc/src/apps" / (app + ".o"), undefined=True)
        expected = {"kui_games_storage_open", "kui_games_storage_release"} if app == "games_covers" else shared
        assert expected <= refs, (app, expected - refs)
        if app in ("disc_region", "disc_vmu_launcher"):
            # Launch-time entry points still live in the same translation unit.
            assert direct <= refs, app
        else:
            assert not direct & refs, app
    main_refs = symbols(BUILD / "dc/main-runtime.o", undefined=True)
    assert {"kui_disc_region_menu_load", "kui_sci2_check_card", "kui_sci_audit_copy"} <= main_refs
    print("PASS SH-4 distribution GUI, menu routes, launch isolation and SCI2 diagnostic")


if __name__ == "__main__":
    main()
