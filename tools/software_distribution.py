#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package the same managed software for the Dreamcast updater and a physical SD card."""
import argparse
import hashlib
from io import BytesIO
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
from typing import NamedTuple
import zipfile

from channel_feed import COMMIT
from make_update import make_update
from update_package import ENGINE_CURRENT, RAW_SOFTWARE, SELF_KUI, current_consumer_check, verify

ROOT = Path(__file__).resolve().parents[1]


class BootDisc(NamedTuple):
    path: str
    build: str
    size: int
    sha256: str
    tools_sha256: str


# Preserve exact verification of historical V3 candidates. New installations
# pair the console-tested V4 disc with the same program in KUI/tools.kui.
V3 = BootDisc("boot-cd/kui-bootloader-v3.cdi", "0e4ab5a", 156085481,
              "9cc3b808fef4a2bdc7f8c446d3a21ab34ce9ed127a12014ef25b89eddb5a1b0a",
              "876aae6a75b3a11cbbc2e23a2f3b7d2080f4d934636f72bf06b7f4a990246e0f")
V4 = BootDisc("boot-cd/kui-bootloader-v4.cdi", "f846ecf18e03", 158152841,
              "dc4d5bacb121c173db6cdf41045831bc98fb57572cbd86190ab1a91538c1277a",
              "2d028f7a49805d8790c531024e14aa4fe47b885b850ab1ac1fc95607a16bc67e")
VGA_GUIDES = ("docs/automatic-vga.md", "docs/vga-prescriptions.md",
              "docs/evidence/automatic-vga/boot-admission.md",
              "docs/evidence/automatic-vga/expanded/community-index.md",
              "docs/evidence/automatic-vga/expanded/japan.json",
              "docs/evidence/automatic-vga/expanded/pal-executable-ppf.json",
              "docs/evidence/automatic-vga/expanded/seven-mansions.json",
              "docs/evidence/automatic-vga/regional-surveys.csv")
VGA_TOOLS = ("tools/prepare_vga_companion.py", "tools/gdi_optimize.py")


def digest(path):
    with Path(path).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def auxiliary_files():
    return {p.relative_to(ROOT).as_posix(): p for p in
            [ROOT / "LICENSE", ROOT / "THIRD_PARTY.md", *sorted((ROOT / "LICENSES").glob("*"))]
            if p.is_file()}


def vga_files(revision):
    """Pin PC tools and guides to the packaged source, including historical RCs."""
    paths = (*VGA_GUIDES, *VGA_TOOLS)
    entries = subprocess.check_output(["git", "ls-tree", "-z", revision, "--", *paths], cwd=ROOT)
    objects = {}
    for entry in entries.decode("utf-8").split("\0"):
        if entry:
            meta, name = entry.split("\t")
            mode, kind, oid = meta.split()
            if mode not in ("100644", "100755") or kind != "blob" or name not in paths:
                raise ValueError("Invalid VGA distribution input: " + name)
            objects[name] = oid
    if VGA_TOOLS[0] not in objects:
        return {}
    if set(objects) != set(paths):
        raise ValueError("Missing VGA distribution files: " + ", ".join(sorted(set(paths) - set(objects))))
    return {("PC/" + name if name in VGA_TOOLS else name):
            subprocess.check_output(["git", "cat-file", "blob", oid], cwd=ROOT)
            for name, oid in objects.items()}


def require_software(report, revision, version=None):
    channel = "stable" if version else "testing"
    if not COMMIT.fullmatch(revision) or report["format"] != 2 or not report["full"] or \
            report["channel"] != channel or report["engine_minimum"] != ENGINE_CURRENT:
        raise ValueError(f"A full, current-engine {channel} package and exact source commit are required")
    members = {member["path"]: member for member in report["members"]}
    if any(row["policy"] not in (SELF_KUI, RAW_SOFTWARE) for row in members.values()):
        raise ValueError("A self-contained distribution must supply all its managed files")
    if members["runtime.kui"]["build"] != revision[:12]:
        raise ValueError("GUI build differs from distribution source")
    if not any(p.startswith("apps/games/") and p.endswith(".kui") for p in members):
        raise ValueError("Missing Games software")
    return members


def rebuild_v4(tools, target):
    """Reuse the checked MIL-CD template without storing a second disc image."""
    import rebuild_boot_v3
    import runtime_package
    data = tools.read_bytes()
    if hashlib.sha256(data).hexdigest() != V4.tools_sha256 or runtime_package.verify(data)["build"] != V4.build:
        raise ValueError("V4 Card tools differ from the approved bootstrap")
    track, stage1, _ = rebuild_boot_v3.template()
    result = rebuild_boot_v3.build(track, stage1, data[64:], target)
    if (result["cdi_bytes"], result["cdi_sha256"]) != (V4.size, V4.sha256):
        raise ValueError("Rebuilt V4 disc differs from the tested image")


def install_guide(label, revision, disc, *, vga=False, version=None):
    update = "full\nKUP" if version else "full\ntesting KUP"
    burn = f"For a new disc, burn {disc.path} as a disc image."
    if disc == V4:
        burn = ("Existing V3 discs still work. The optional V4 disc adds SCI2 startup.\n"
                f"{burn}\n"
                "Choose Card tools to run KUI/tools.kui from the physical card.\n"
                "Installing a KUP leaves that file and the CD unchanged.")
    guide = f"""# {label}

For an SD card installation, power down and merge the supplied KUI folder into
the card root. Replace the supplied files. Keep your games, virtual memory cards,
and preferences. Cold boot with your working independent K-UI boot disc.
{burn}

For a console with the current software updater, install the separate {update} in Settings → Updates, then choose Restart K-UI to use its bank.
After a manual copy, a previously selected bank can still start from Restart
K-UI. To use this build on both cold boot and Restart, also install the matching
full KUP from the new GUI.

Diagnostics shows build {revision[:12]}. The managed software inventory and the
individual component builds are in build.json.
"""
    if vga:
        guide += ("\nSee [Automatic VGA compatibility](docs/automatic-vga.md) for supported releases. "
                  "The [VGA companion guide](docs/vga-prescriptions.md) explains how to prepare "
                  "full-disc fixes on your computer.\n")
    return guide


def record(label, revision, report, disc, version=None):
    # The stable feed reads these two fields; candidates and nightlies stay as they were.
    final = {"kind": "release", "release": {"version": version}} if version else {}
    return {**final, "label": label, "commit": revision, "source": "https://github.com/TacitusVox/K-UI-NeXT/tree/" + revision,
            "updater": {"channel": report["channel"], "full": report["full"], "build": report["build"],
                        "manifest_sha256": report["manifest_sha256"]},
            "software": report["members"],
            "boot_disc": {"build": disc.build, "bytes": disc.size, "sha256": disc.sha256}}


def put(archive, name, stream):
    # Fix timestamps and permissions so identical release inputs yield identical ZIPs.
    entry = zipfile.ZipInfo(name)
    entry.create_system = 3
    entry.external_attr = 0o100644 << 16
    entry.compress_type = zipfile.ZIP_DEFLATED
    with archive.open(entry, "w") as dest:
        shutil.copyfileobj(stream, dest, 1024 * 1024)


def verify_distribution(package_path, sd_zip_path, *, revision, version=None):
    """`version` is a final release's own number; without it the pair is a testing one."""
    report = verify(package_path)
    members = require_software(report, revision, version)
    tools_sha = members.get("tools.kui", {}).get("sha256")
    disc = next((d for d in (V4, V3) if d.tools_sha256 == tools_sha), None)
    if disc is None:
        raise ValueError("Missing or unapproved Card tools")
    current_consumer_check(package_path)
    notices = auxiliary_files()
    vga = vga_files(revision)
    owned = {"KUI/" + name: (item["bytes"], item["sha256"]) for name, item in members.items()}
    owned["KUI/boot.kui"] = owned["KUI/runtime.kui"]
    expected = dict(owned)
    expected.update({name: (len(data), hashlib.sha256(data).hexdigest()) for name, data in vga.items()})
    expected[disc.path] = disc.size, disc.sha256
    expected.update({name: (path.stat().st_size, digest(path)) for name, path in notices.items()})
    with zipfile.ZipFile(sd_zip_path) as archive:
        names = archive.namelist()
        if set(names) != set(expected) | {"build.json", "START-HERE.md"} or len(names) != len(set(names)):
            raise ValueError("SD ZIP inventory differs from the KUP and physical boot files")
        for name, (size, sha) in expected.items():
            entry = archive.getinfo(name)
            if entry.file_size != size or entry.external_attr >> 16 != 0o100644:
                raise ValueError("Unexpected ZIP member size or file type: " + name)
            with archive.open(entry) as stream:
                if hashlib.file_digest(stream, "sha256").hexdigest() != sha:
                    raise ValueError("SD ZIP checksum mismatch: " + name)
        if archive.getinfo("build.json").file_size > 262144 or archive.getinfo("START-HERE.md").file_size > 8192:
            raise ValueError("Oversized distribution metadata")
        actual = json.loads(archive.read("build.json"))
        label = actual["label"]
        if not isinstance(label, str) or not label.isprintable() or not 1 <= len(label) <= 120 or \
                actual != record(label, revision, report, disc, version) or \
                archive.read("START-HERE.md") != install_guide(label, revision, disc, vga=bool(vga), version=version).encode():
            raise ValueError("SD ZIP metadata differs from the checked KUP")
    return report


def write_distribution(stage, package_path, sd_zip_path, *, revision, label, boot_cdi=None, version=None):
    stage, package_path, sd_zip_path = map(Path, (stage, package_path, sd_zip_path))
    if not isinstance(label, str) or not label.isprintable() or not 1 <= len(label) <= 120:
        raise ValueError("Invalid distribution label")
    if package_path.suffix != ".kup" or sd_zip_path.suffix != ".zip" or \
            package_path.parent.resolve() != sd_zip_path.parent.resolve() or \
            package_path.resolve().is_relative_to(stage.resolve()):
        raise ValueError("Use sibling .kup and .zip outputs outside the stage")
    parent = package_path.parent
    parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".kui-distribution-", dir=parent) as work:
        kup, sd_zip = Path(work) / "software.kup", Path(work) / "sd.zip"
        report = make_update(stage, kup, full=True, channel="stable" if version else "testing")
        members = require_software(report, revision, version)
        if members.get("tools.kui", {}).get("sha256") != V4.tools_sha256:
            raise ValueError("New distributions require the approved V4 Card tools")
        if boot_cdi is None:
            boot_cdi = Path(work) / "boot.cdi"
            rebuild_v4(stage / "tools.kui", boot_cdi)
        sources = {"KUI/" + name: stage / name for name in members}
        sources["KUI/boot.kui"] = stage / "runtime.kui"
        sources.update(auxiliary_files())
        vga = vga_files(revision)
        with zipfile.ZipFile(sd_zip, "x", compression=zipfile.ZIP_DEFLATED) as archive:
            for name, path in sorted(sources.items()):
                with path.open("rb") as stream:
                    put(archive, name, stream)
            for name, data in sorted(vga.items()):
                put(archive, name, BytesIO(data))
            with Path(boot_cdi).open("rb") as stream:
                put(archive, V4.path, stream)
            put(archive, "START-HERE.md", BytesIO(install_guide(label, revision, V4, vga=bool(vga),
                                                                  version=version).encode()))
            put(archive, "build.json", BytesIO((json.dumps(record(label, revision, report, V4, version), indent=2) + "\n").encode()))
        verify_distribution(kup, sd_zip, revision=revision, version=version)
        kup.replace(package_path)
        sd_zip.replace(sd_zip_path)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", type=Path)
    parser.add_argument("package", type=Path)
    parser.add_argument("sd_zip", type=Path)
    parser.add_argument("--revision", required=True)
    parser.add_argument("--label", required=True)
    args = parser.parse_args()
    write_distribution(args.stage, args.package, args.sd_zip, revision=args.revision, label=args.label)
