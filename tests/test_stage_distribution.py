#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the full distribution's input lock, exact inventory and runtime contracts."""
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import stage_distribution as dist


class Distribution(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        subprocess.run(["git", "init", "-q", str(self.root)], check=True)
        self.write("Makefile.worker", b"worker: src/core/common.c\n")
        self.write("src/core/common.c", b'#include "kui/layout.h"\n')
        self.write("include/kui/layout.h", b"#define SLOTS 128\n")
        self.write("src/loader/reader.S", b".text\n")
        self.write("src/dreamcast/main.c", b"/* GUI */\n")
        self.write("tests/test_reader.c", b"/* host test */\n")
        self.write("docs/guide.md", b"Use the release ZIP.")
        subprocess.run(["git", "add", "."], cwd=self.root, check=True)
        self.member = "apps/games/test-helper.bin"
        self.write(dist.SOFTWARE + "/" + self.member, b"test helper")
        self.config = {"schema": 1, "reader_inputs_sha256": dist.reader_digest(self.root),
                       "files": {self.member: hashlib.sha256(b"test helper").hexdigest()}}
        self.write(dist.CONFIG, json.dumps(self.config).encode())

    def write(self, path, data):
        dest = self.root / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)

    def test_source_coverage_and_unrelated_changes(self):
        baseline = dist.reader_digest(self.root)
        for path in ("src/dreamcast/main.c", "docs/guide.md", "tests/test_reader.c"):
            self.write(path, b"new")
            self.assertEqual(baseline, dist.reader_digest(self.root))
        for path in ("src/loader/reader.S", "Makefile.worker", "include/kui/layout.h", "src/core/common.c"):
            with self.subTest(path=path):
                original = (self.root / path).read_bytes()
                self.write(path, original + b"\n")
                with self.assertRaisesRegex(ValueError, "Reader or build inputs changed"):
                    dist.checked_inventory(self.root)
                self.write(path, original)

    def test_only_qualified_bytes(self):
        self.assertEqual(dist.checked_inventory(self.root), {self.member: b"test helper"})
        self.write(dist.SOFTWARE + "/" + self.member, b"damaged")
        with self.assertRaisesRegex(ValueError, "checksum differs"):
            dist.checked_inventory(self.root)
        (self.root / dist.SOFTWARE / self.member).unlink()
        with self.assertRaisesRegex(ValueError, "missing"):
            dist.checked_inventory(self.root)
        self.write(dist.SOFTWARE + "/" + self.member, b"test helper")
        self.write(dist.SOFTWARE + "/apps/disc/unplanned-helper.bin", b"unexpected")
        with self.assertRaisesRegex(ValueError, "unexpected"):
            dist.checked_inventory(self.root)

    def test_every_cd_music_reader_the_gui_names_is_distributed(self):
        source = b"".join(path.read_bytes() for folder in ("src/apps", "include/kui")
                          for path in sorted((ROOT / folder).iterdir()) if path.suffix in (".c", ".h", ".inc"))
        named = set(re.findall(rb"0:/KUI/(apps/games/retail-native-cdda[a-z0-9-]*\.kui)", source))
        self.assertGreaterEqual(len(named), 35)
        files = json.loads((ROOT / dist.CONFIG).read_text())["files"]
        self.assertEqual(set(), {name.decode() for name in named} - set(files))

    def test_the_windows_ce_readers_are_the_one_built_set(self):
        """Every distributed Windows CE reader but Armada's with the virtual VMU is in config/wince-readers.json, from one build or pinned there."""
        rows = json.loads((ROOT / "config/wince-readers.json").read_text())["files"]
        listed = {"apps/games/" + row["file"]: row for row in rows if not row.get("not_shipped")}
        files = json.loads((ROOT / dist.CONFIG).read_text())["files"]
        shipped = {name for name in files if name.startswith("apps/games/ce-")} - {"apps/games/ce-armada-all-on.kui"}
        self.assertEqual(shipped, set(listed))
        builds = set()
        for name, row in listed.items():
            build = (ROOT / dist.SOFTWARE / name).read_bytes()[40:52].decode()
            if row.get("build"):
                self.assertEqual((build, files[name]), (row["build"], row["sha256"]))
            else:
                builds.add(build)
        self.assertEqual(1, len(builds))

    def test_user_data_cannot_be_staged(self):
        for name in ("apps/games/vmu-session.bin", "assets/guides/player.kdm",
                     "assets/other.kav", "assets/guides/12345678.kdm.bak"):
            with self.subTest(name=name):
                self.config["files"] = {name: "0" * 64}
                self.write(dist.CONFIG, json.dumps(self.config).encode())
                with self.assertRaisesRegex(ValueError, "Invalid distribution software"):
                    dist.checked_inventory(self.root)

    def test_kernel_modules_need_every_matching_record(self):
        modules = {}
        for family, date, profile, pool in dist.GROUPS:
            record = json.loads((ROOT / f"docs/evidence/wince-cdda-{family}-kernels-{date}.json").read_text())
            for key, kernel in record["kernels"].items():
                if key == record["reference"]:
                    continue
                sha = kernel["kernel_sha256"]
                modules["apps/games/ce-cdda-" + sha[:12] + ".kui"] = bytes(64+0x300) + struct.pack(
                    "<8s6I32s", b"KUICDK01", 1, 64, profile, kernel["kernel_bytes"], pool, 0,
                    bytes.fromhex(sha))
        self.assertEqual(18, len(modules))
        dist.verify_kernel_routes(modules)
        removed, wrong = list(modules)[:2]
        old = modules.pop(removed)
        with self.assertRaisesRegex(ValueError, removed):
            dist.verify_kernel_routes(modules)
        modules[removed] = modules[wrong]
        with self.assertRaisesRegex(ValueError, removed):
            dist.verify_kernel_routes(modules)
        modules[removed] = old
        dist.verify_kernel_routes(modules)

    def test_personalized_armada_adapter_is_excluded(self):
        with self.assertRaisesRegex(ValueError, "Personalized Armada"):
            dist.verify_routes({dist.ARMADA_PRIVATE: b"personalized"}, self.root)

    def fixture_revision(self):
        subprocess.run(["git", "add", "."], cwd=self.root, check=True)
        subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                        "commit", "-qm", "fixture"], cwd=self.root, check=True)
        return subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=self.root, text=True).strip()

    def test_historical_assets_are_read_from_the_requested_commit(self):
        # Use a real prepared theme pack and the project's fixed G3 fixture.
        import shutil
        themes = self.root / "resources/themes"
        shutil.copytree(ROOT / "resources/themes/chrome-muramasa", themes / "chrome-muramasa")
        self.write("data/known-dumps/redump.db", b"old catalog")
        self.write("data/known-dumps/tosec.db", b"another catalog")
        music = ROOT / "resources/music"
        manifest = json.loads((music / "manifest.json").read_text())
        tracks = manifest["tracks"]
        classic = [track for track in tracks if "ogg" in track]
        self.assertEqual((len(classic), len(tracks)), (6, 20))
        for track in classic:
            name = track["ogg"]["file"]
            self.write("resources/music/" + name, (music / name).read_bytes())
        self.write("resources/music/manifest.json",
                   json.dumps({"tracks": [{"ogg": track["ogg"]} for track in classic]}).encode())
        old_revision = self.fixture_revision()
        for track in classic:
            name = track["adpcm"]["file"]
            self.write("resources/music/" + name, (music / name).read_bytes())
        self.write("resources/music/manifest.json", json.dumps({"tracks": classic}).encode())
        classic_revision = self.fixture_revision()
        for track in tracks[len(classic):]:
            name = track["adpcm"]["file"]
            self.write("resources/music/" + name, (music / name).read_bytes())
        self.write("resources/music/manifest.json", json.dumps(manifest).encode())
        revision = self.fixture_revision()
        self.write("data/known-dumps/redump.db", b"new uncommitted catalog")
        self.write("resources/music/menu-aica.wav", b"damaged")
        for version, codec, songs in ((old_revision, "ogg", classic), (classic_revision, "adpcm", classic),
                                      (revision, "adpcm", tracks)):
            hashes = dist.derived_hashes(version, self.root)
            self.assertEqual({name: digest for name, digest in hashes.items() if name.startswith("apps/music/")},
                             {"apps/music/" + t[codec]["file"]: t[codec]["sha256"] for t in songs})
        with self.assertRaisesRegex(ValueError, "Music differs"):
            dist.stage_assets(self.root / "out", self.root)
        self.assertFalse((self.root / "out").exists())
        self.assertEqual(hashes["redump.db"], hashlib.sha256(b"old catalog").hexdigest())
        self.assertEqual(hashes["assets/themes/index.txt"], hashlib.sha256(b"chrome-muramasa\n").hexdigest())
        self.assertEqual(hashes["apps/games/probe.dat"], dist.PROBE_SHA256)
        self.assertNotIn("assets/themes/chrome-muramasa/source.json", hashes)

    def test_rejects_mixed_or_unexpected_music_members(self):
        manifest = json.loads((ROOT / "resources/music/manifest.json").read_text())
        tracks = manifest["tracks"]
        for name in ("menu.wav", "../menu-aica.wav", tracks[1]["adpcm"]["file"]):
            tracks[0]["adpcm"]["file"] = name
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, "Invalid bundled music"):
                dist.music_records(manifest)
        del tracks[0]["adpcm"]
        with self.assertRaisesRegex(ValueError, "Incomplete bundled music"):
            dist.music_records(manifest)

    def test_preencoded_only_track_needs_matching_crc_even_with_correct_sha(self):
        music = ROOT / "resources/music"
        manifest = json.loads((music / "manifest.json").read_text())
        track = manifest["tracks"][-1]
        self.assertNotIn("ogg", track)
        data = track["adpcm"]
        data["crc32"] = f"{int(data['crc32'], 16) ^ 1:08x}"
        with self.assertRaisesRegex(ValueError, "Music differs"):
            dist.music_files(music, {"tracks": [track]})

    def test_empty_output_cannot_overwrite_an_install(self):
        with self.assertRaisesRegex(ValueError, "empty"):
            dist.empty_output(self.root)


class DistributionMedia(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        owners = dist.checked_inventory()
        cls.files = {name: data for name, data in owners.items() if name.startswith("assets/")}
        cls.books = json.loads((ROOT / "config/quick-guides.json").read_text())

    def test_missing_extra_and_damaged_media(self):
        for name in self.files:
            with self.subTest(name=name):
                incomplete = self.files.copy()
                data = incomplete.pop(name)
                with self.assertRaisesRegex(ValueError, "Media inventory"):
                    dist.media_header(incomplete)
                incomplete[name] = data[:-1]
                with self.assertRaisesRegex(ValueError, "Media checksum"):
                    dist.media_header(incomplete)
        with self.assertRaisesRegex(ValueError, "Media inventory"):
            dist.media_header({**self.files, "assets/guides/12345678.kdm": b"unlisted"})

    def test_gui_requires_current_paths_guide_table_and_both_decoder_pins(self):
        kav = self.files["assets/preview.kav"]
        _, size, memory, relocs = struct.unpack_from("<4I", kav)
        end = 16 + size + 4 * relocs
        width = 40 * len(json.loads((ROOT / "config/media-avc/catalog.json").read_text()))
        chunks = [b"0:/KUI/assets/preview.kav", b"0:/KUI/assets/guides/",
                  b"".join(struct.pack("<I", int(b["key"], 16)) for b in self.books),
                  hashlib.sha256(kav[:end]).digest(), hashlib.sha256(kav[end:end+width]).digest()]
        header = dist.media_header(self.files, b"\0".join(chunks))
        self.assertIn(f"#define KUI_AVC_MEMORY_BYTES {memory}u", header)
        self.assertIn(f"#define KUI_AVC_DIRECTORY_BYTES {width}u", header)
        for i in range(len(chunks)):
            with self.subTest(omit=i), self.assertRaisesRegex(ValueError, "GUI lacks"):
                dist.media_header(self.files, b"\0".join(chunks[:i] + chunks[i+1:]))


if __name__ == "__main__":
    unittest.main()
