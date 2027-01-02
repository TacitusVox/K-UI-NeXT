#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from runtime_package import envelope
import software_distribution as distribution
from update_package import CAPABILITY, ENGINE, HANDOFF_HEADER


class AcceptedBootDiscTests(unittest.TestCase):
    def test_reconstructs_console_tested_disc_from_pinned_tools(self):
        tools = distribution.ROOT / "resources/distribution/tools.kui"
        pin = json.loads((distribution.ROOT / "config/distribution.json").read_text())["files"]["tools.kui"]
        self.assertEqual(distribution.digest(tools), pin)
        with tempfile.TemporaryDirectory() as temporary:
            cdi = Path(temporary) / "boot.cdi"
            distribution.rebuild_v4(tools, cdi)
            self.assertEqual(cdi.stat().st_size, 158152841)
            self.assertEqual(distribution.digest(cdi),
                             "dc4d5bacb121c173db6cdf41045831bc98fb57572cbd86190ab1a91538c1277a")


class SoftwareDistributionTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        work = Path(temp.name)
        self.stage = work / "KUI"
        readers = self.stage / "apps/games"
        readers.mkdir(parents=True)
        self.revision = subprocess.check_output(["git", "rev-parse", "HEAD"],
                                                cwd=distribution.ROOT, text=True).strip()
        gui = CAPABILITY + ENGINE + HANDOFF_HEADER + bytes(180)
        (self.stage / "runtime.kui").write_bytes(envelope(gui, len(gui), self.revision[:12]))
        (readers / "reader.kui").write_bytes(envelope(bytes(16), 16, "222222222222"))
        self.tools = self.stage / "tools.kui"
        self.tools.write_bytes((distribution.ROOT / "resources/distribution/tools.kui").read_bytes())
        self.boot = work / "disc.cdi"
        self.boot.write_bytes(b"boot disc")
        self.addCleanup(patch.stopall)
        patch.object(distribution, "V4", distribution.V4._replace(
            size=9, sha256=distribution.digest(self.boot))).start()
        self.package, self.sd = work / "full.kup", work / "sd.zip"

    def produce(self):
        return distribution.write_distribution(self.stage, self.package, self.sd,
                                               revision=self.revision, label="RC fixture", boot_cdi=self.boot)

    def test_pair_is_reproducible_and_preserves_independent_reader_builds(self):
        report = self.produce()
        self.assertTrue(report["full"])
        self.assertEqual(report["consumer"]["engine_minimum"], 3)
        self.assertEqual([r["build"] for r in report["members"]],
                         [self.revision[:12], "222222222222", "f846ecf18e03"])
        with zipfile.ZipFile(self.sd) as z:
            self.assertEqual(z.read("KUI/boot.kui"), z.read("KUI/runtime.kui"))
            self.assertEqual(z.read("KUI/tools.kui"), self.tools.read_bytes())
            self.assertEqual(z.read("boot-cd/kui-bootloader-v4.cdi"), self.boot.read_bytes())
            self.assertNotIn(distribution.V3.path, z.namelist())
            self.assertEqual(json.loads(z.read("build.json"))["boot_disc"]["build"], "f846ecf18e03")
            self.assertIn(b"Existing V3 discs still work", z.read("START-HERE.md"))
            for name, expected in distribution.vga_files(self.revision).items():
                self.assertEqual(z.read(name), expected)
        first = distribution.digest(self.sd)
        self.produce()
        self.assertEqual(distribution.digest(self.sd), first)

    def test_final_release_pair_is_what_the_stable_feed_accepts(self):
        """The release feed's own check, on the files as release_candidate.py names them."""
        import publish_stable_feed as feed
        kup, sd = self.package.with_name("kui-3.0.0-full.kup"), self.sd.with_name("kui-3.0.0-release.zip")
        report = distribution.write_distribution(self.stage, kup, sd, revision=self.revision, label="K-UI 3.0",
                                                 boot_cdi=self.boot, version="3.0.0")
        self.assertEqual(report["channel"], "stable")
        sums = self.package.with_name("SHA256SUMS.txt")
        sums.write_text("".join(f"{distribution.digest(p)}  {p.name}\n" for p in (kup, sd)), encoding="ascii")
        assets = [dict(id=i, name=p.name, size=p.stat().st_size) for i, p in enumerate((kup, sd, sums))]
        release = dict(draft=False, prerelease=False, published_at="2027-01-03T12:00:00Z",
                       tag_name="v3.0.0", assets=assets)
        chosen = feed.assets_for(release)
        self.assertEqual(feed.verify_files(kup.parent, chosen, self.revision, "v3.0.0")[0], distribution.digest(kup))
        with self.assertRaisesRegex(ValueError, "does not identify"):
            feed.verify_files(kup.parent, chosen, self.revision, "v3.0.1")
        with zipfile.ZipFile(sd) as archive:
            self.assertNotIn(b"testing", archive.read("START-HERE.md"))
        # Neither channel's pair passes as the other's.
        with self.assertRaisesRegex(ValueError, "testing package"):
            distribution.verify_distribution(kup, sd, revision=self.revision)
        self.produce()
        with self.assertRaisesRegex(ValueError, "stable package"):
            distribution.verify_distribution(self.package, self.sd, revision=self.revision, version="3.0.0")

    def test_full_kup_and_sd_install_ship_identical_managed_media(self):
        import stage_distribution as dist
        import update_package
        media = {path: data for path, data in dist.checked_inventory().items()
                 if path == dist.PREVIEW or path.startswith(dist.GUIDE_DIR)}
        dist.media_header(media)
        for name, data in media.items():
            member = self.stage / name
            member.parent.mkdir(parents=True, exist_ok=True)
            member.write_bytes(data)
        report = self.produce()
        members = {row["path"]: row for row in report["members"]}
        with zipfile.ZipFile(self.sd) as archive:
            for name, data in media.items():
                with self.subTest(name=name):
                    self.assertEqual(members[name]["policy"], update_package.RAW_SOFTWARE)
                    self.assertEqual(members[name]["sha256"], hashlib.sha256(data).hexdigest())
                    self.assertEqual(archive.read("KUI/" + name), data)

    def test_vga_files_follow_the_requested_revision(self):
        repo = self.stage.parent / "source"
        subprocess.run(["git", "init", "-q", str(repo)], check=True)
        def commit():
            subprocess.run(["git", "add", "."], cwd=repo, check=True)
            subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                            "commit", "-qm", "fixture", "--allow-empty"], cwd=repo, check=True)
            return subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=repo, text=True).strip()
        historical = commit()
        for name in (*distribution.VGA_GUIDES, *distribution.VGA_TOOLS):
            path = repo / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(name)
        qualified = commit()
        (repo / distribution.VGA_GUIDES[0]).unlink()
        incomplete = commit()
        with patch.object(distribution, "ROOT", repo):
            self.assertEqual(distribution.vga_files(historical), {})
            contents = distribution.vga_files(qualified)
            for name in distribution.VGA_GUIDES:
                self.assertEqual(contents[name], name.encode())
            for name in distribution.VGA_TOOLS:
                self.assertEqual(contents["PC/" + name], name.encode())
            with self.assertRaisesRegex(ValueError, "Missing VGA distribution files"):
                distribution.vga_files(incomplete)

    def test_alias_omission_cannot_pass_even_with_valid_kup(self):
        self.produce()
        changed = self.sd.with_name("missing-alias.zip")
        with zipfile.ZipFile(self.sd) as src, zipfile.ZipFile(changed, "w") as dst:
            for entry in src.infolist():
                if entry.filename != "KUI/boot.kui":
                    dst.writestr(entry, src.read(entry))
        with self.assertRaisesRegex(ValueError, "inventory"):
            distribution.verify_distribution(self.package, changed, revision=self.revision)

    def test_supplying_a_different_cdi_is_detected_before_outputs(self):
        wrong = self.sd.with_name("other.cdi")
        wrong.write_bytes(b"bad bytes")
        with self.assertRaisesRegex(ValueError, "ZIP checksum"):
            distribution.write_distribution(self.stage, self.package, self.sd,
                                            revision=self.revision, label="RC fixture", boot_cdi=wrong)
        self.assertFalse(self.sd.exists())
        self.assertFalse(self.package.exists())

    def test_no_silent_downgrade_on_missing_or_mismatched_tools(self):
        self.tools.unlink()
        for replacement in (None, envelope(bytes(16), 16, distribution.V4.build)):
            if replacement:
                self.tools.write_bytes(replacement)
            with self.assertRaisesRegex(ValueError, "approved V4 Card tools"):
                self.produce()
            self.assertFalse(self.sd.exists())
            self.assertFalse(self.package.exists())


if __name__ == "__main__":
    unittest.main()
