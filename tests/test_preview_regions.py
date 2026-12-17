#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check art and preview joins against synthetic metadata and the shipped catalogues."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import index_avc_packets as av
from build_internet_cover_catalog import ART_GROUPS, box_group, generate as generate_art
from index_internet_extras import (MOVIE_RELEASES, US_MANUALS, US_PREVIEWS, audit_pages,
                                   cover_names, generate,
                                   hash_name, indexed_books, manifest_leaves, page_counts,
                                   preferred_clip, region_previews, release_key, select_manuals,
                                   write_region_previews)


class RegionalPreviews(unittest.TestCase):
    def test_priority_and_identity(self):
        jp = "Example 2 (Japan) (En,Ja) (Disc 2)"
        us = "Example 2 (USA)"
        eu = "Example 2 (Europe)"
        excluded = ["Example 2 (Japan) (" + tag + ")" for tag in
                    ("Demo", "Bonus Disc", "Shokai Genteiban", "Shenmue Passport")]
        sources = [us, eu, "Example 2 (Japan) (Disc 1)", "Example 2 (Japan) (Disc 2)",
                   "Example 3 (USA) (Demo)", "Example 3 (Europe) (Disc 4)"]
        result = {h: (usa[0], pal[0]) for h, usa, pal, shared in
                  region_previews([jp, us, eu, "Example 3 (Japan)", *excluded], sources)}
        self.assertEqual(result, {hash_name(jp): (us, eu),
                                  hash_name(us): ("", eu),
                                  hash_name(eu): (us, "")})

    def test_alternate_market_ambiguity(self):
        rows = region_previews(["Example (Japan)"], ["Example (USA)", "Example (USA) (Rev A)",
                               "Example (Europe) (Disc 1)", "Example (Europe) (Disc 2)"])
        self.assertEqual(rows, [(hash_name("Example (Japan)"), ("", 0), ("Example (Europe) (Disc 1)", 0), ("", 0))])

    def test_alternates_keep_slot_order(self):
        game = "Example (Japan)"
        clips = ["Example (Europe)", "Example (USA)"]
        with TemporaryDirectory() as temp:
            output = Path(temp) / "regions"
            write_region_previews([game], clips, output)
            self.assertEqual(output.read_text().splitlines()[1:], [
                f'{{0x{hash_name(game):08x}u, "Example (USA)", 0, 0}},',
                f'{{0x{hash_name(game):08x}u, "Example (Europe)", 1, 0}},',
            ])

    def test_us_specific_capture_matches_only_the_right_edition(self):
        us = "Super Runabout - San Francisco Edition (USA)"
        eu = "Super Runabout - San Francisco Edition (Europe)"
        self.assertEqual(region_previews([us, eu, "Super Runabout (Japan)"], []),
                         sorted((hash_name(s), ("/016860/016860.ogv", 18), ("", 0), ("", 0)) for s in (eu, us)))

    def test_generator_only_exact_us_first_volume(self):
        release = "Generator Vol. 1 (USA)"
        rows = region_previews([release, "Generator Vol. 1 (Japan)", "Generator Vol. 2 (USA)",
                                release + " (Demo)", release + " (Rev A)"], [])
        recording = "mc_demoderby_dreamcast_generator_s4twV5tH_11142014_800"
        self.assertEqual(rows, [(hash_name(release), (f"/{recording}/{recording}.ogv", 95),
                                 ("", 0), ("", 0))])

    def test_kanon_commercial_only_for_japanese_retail(self):
        release = "Kanon (Japan)"
        movie = "/Kanon_2000_NEC_Interchannel_JP.mpg/Kanon_2000_NEC_Interchannel_JP.ogv"
        rows = region_previews([release, release + " (Demo)", release + " (Rev A)",
                                "Kanon (USA)", "Kanon 2 (Japan)"], [])
        self.assertEqual(rows, [(hash_name(release), ("", 0), ("", 0), (movie, 3))])

    def test_cool_boarders_trial_requires_exact_donor(self):
        trial = "Cool Boarders Burrrn! (Japan) (Taikenban)"
        movie = "Rippin' Riders (USA)"
        names = [trial, trial + " (Rev A)", "Cool Boarders Burrrn! (Japan) (Demo)",
                 "Cool Boarders Burrrn! (Europe) (Taikenban)"]
        self.assertFalse(region_previews(names, [movie + " (Demo)"]))
        self.assertEqual(region_previews(names, [movie]),
                         [(hash_name(trial), (movie, 0), ("", 0), ("", 0))])
        self.assertIsNone(release_key(trial))

    def test_avc_catalogue_pins_public_directories_and_releases(self):
        items = [None] * len(av.CATALOG)
        route = next(e for e in av.CATALOG if e["key"] == "T38801M")
        self.assertEqual(route["releases"], ["Sengoku Turb (Japan)", "Dorimaga GD Vol. 1 (Japan)"])
        self.assertEqual(route["provider"], "culturejv")
        self.assertEqual(av.route_table(items), (av.DEST / "avc_routes.h").read_text())
        self.assertEqual(av.source_url(route), "https://filedn.eu/lGIV3VPPAjx7ayc4hqhxCLu/"
                         "games/Dreamcast/videos/Sengoku%20Turb.mp4")
        for changes in [
            dict(provider="other"),
            dict(path="other/videos/Sengoku Turb.mp4"),
            dict(path=route["path"].replace("videos/", "videos/../")),
            dict(path=route["path"].replace("videos/", "videos/subdir/")),
            dict(releases=["Dorimaga GD Vol. 1 (Japan)"] * 2),
            dict(releases=["Dreamon Volume 4 (USA)"]),
        ]:
            with self.subTest(changes=changes), patch.dict(route, changes):
                with self.assertRaises(ValueError):
                    av.route_table(items)

    def test_shared_source_is_specific_to_game(self):
        rows = region_previews(["Sega Rally 2 (Japan)", "Sega Rally 2 (Japan) (Demo)",
                                "Sega Rally 3 (Japan)"], [])
        self.assertEqual(rows, [(hash_name("Sega Rally 2 (Japan)"), ("", 0), ("", 0), ("/011564/011564.ogv", 0))])

    def test_reviewed_import_only_uses_the_named_clip(self):
        release = "Jet Set Radio (Japan)"
        donor = "Jet Grind Radio (USA)"
        covers = [release, release + " (Demo)", release + " (Shokai Genteiban)",
                  "Jet Set Radio 2 (Japan)", "De La Jet Set Radio (Japan)"]
        self.assertFalse(region_previews(covers, [donor + " (Disc 2)"]))
        self.assertEqual(region_previews(covers, [donor]),
                         [(hash_name(release), (donor, 0), ("", 0), ("", 0))])

    def test_base_capture_and_later_discs(self):
        base = "Grandia II (USA)"
        discs = [base + " (Disc 1)", base + " (Disc 2)"]
        self.assertEqual(preferred_clip([*discs, base]), base)
        self.assertEqual(preferred_clip(discs), discs[0])
        self.assertFalse(preferred_clip(discs[1:]))
        self.assertFalse(preferred_clip([base, base + " (Rev A)"]))
        self.assertFalse(preferred_clip([base, discs[0] + " (Rev B)"]))

    def test_missing_and_unusable_clips_stay_missing(self):
        msr = "MSR - Metropolis Street Racer (USA) (Rev A)"
        alias = MOVIE_RELEASES[msr]
        covers = ["Example (USA)", "Other (USA)", msr,
                  "MSR - Metropolis Street Racer (Europe) (En,Fr,De,Es)"]
        files = [{"name": name + ".ogv", "size": "100"} for name in
                 ("Example (USA) (Disc 2)", "Other (USA) (Special Edition)", "folder/" + alias)]
        files += [{"name": alias + ".ogv", "size": size} for size in ("", 0, "bad", 32 * 1024**2 + 1)]
        files += [{"name": alias + ".ogv", "size": 100, "private": True},
                  {"name": alias + ".ogv", "size": 100, "format": "MPEG4"}]
        with TemporaryDirectory() as temp:
            output = Path(temp) / "extra"
            regions = Path(temp) / "regions"
            # A manual remains eligible even when no clip can be used.
            manual = {"title": "Example (U)", "identifier": "example", "imagecount": 2}
            generate(covers, [manual], {"files": files}, "", output, regions)
            self.assertEqual(output.read_text().splitlines()[1:],
                             [f'{{0x{hash_name(covers[0]):08x}u,2,"example",NULL,NULL}},'])
            self.assertEqual(len(regions.read_text().splitlines()), 1)
            files.append({"name": alias + ".ogv", "size": 1024})
            generate(covers, [manual], {"files": files}, "", output, regions)
            self.assertIn(f'0x{hash_name(msr):08x}u,0,NULL,NULL,"{alias}"', output.read_text())
            self.assertIn(f'0x{hash_name(covers[-1]):08x}u, "{alias}", 0, 0', regions.read_text())


class ReleaseCatalog(unittest.TestCase):
    def test_art_joins_preserve_market_and_edition(self):
        base = "Shenmue - Isshou Yokosuka (Japan)"
        art = ART_GROUPS[base]
        uk = "Chicken Run (UK)"
        names = [art, "Shenmue (USA)", uk, "Chicken Run (Europe)", "NHL 2K (USA)"]
        dat = ""
        for stem, region, serial in [
                (base + " (Disc 2)", "Japan", "HDR-0016"),
                (base + " (Shenmue Passport)", "Japan", "HDR-0031"),
                (uk, "", "T-0001"),
                ("Chicken Run (Europe)", "", "T-0002"),
                ("NHL 2K (USA, Canada)", "USA / Canada", "51010")]:
            area = f' region "{region}"\n' if region else ""
            dat += f'game (\n name "{stem}"\n{area} serial "{serial}"\n)\n'
        data, releases, _ = generate_art(dat, names)
        self.assertEqual(releases, 3)
        self.assertIn(f'"{art}", 1,', data)
        self.assertIn(f'"{uk}", 4,', data)
        self.assertIn('"NHL 2K (USA)", 2,', data)
        self.assertIn('"hdr0016"', data)
        self.assertNotIn('"hdr0031"', data)
        self.assertNotIn('"t0002"', data)
        self.assertNotIn('"Shenmue (USA)"', data)
        # Once an exact group is available it supersedes the spelling join.
        self.assertIn(f'"{base}", 1,', generate_art(dat, names + [base])[0])

    def test_book_fallback_is_explicit_and_native_first(self):
        us, jp, eu = "Re-Volt (USA)", "Re-Volt (Japan)", "Re-Volt (Europe) (En,Fr,De,Es,It)"
        donor = {"title": "Re Volt (1999)(U)", "identifier": "Re-Volt_1999_U", "imagecount": 12}
        book = {"title": "Re Volt (1999)(J)", "identifier": "Re-Volt_1999_J", "imagecount": 10}
        with TemporaryDirectory() as temp:
            output = Path(temp) / "extras"
            def make(books, pdf=""):
                covers = [us, jp, eu, jp + " (Demo)", jp + " (Limited Edition)", "Re-Volt 2 (Japan)"]
                generate(covers, books, {"files": []}, pdf, output)
                return {int(line[1:11], 16): line for line in output.read_text().splitlines()[1:]}
            rows = make([donor])
            self.assertEqual(set(rows), {hash_name(name) for name in (us, jp, eu)})
            self.assertNotIn("US_MANUAL", rows[hash_name(us)])
            for release in (jp, eu):
                self.assertIn('US_MANUAL(12),"Re-Volt_1999_U"', rows[hash_name(release)])
                self.assertIn('"/Re-Volt_1999_U/Re-Volt_1999_U.pdf"', rows[hash_name(release)])
            rows = make([book, donor], '<a href="revolt-uk.pdf">Re Volt (UK)</a>')
            self.assertIn('10,"Re-Volt_1999_J",NULL', rows[hash_name(jp)])
            self.assertIn('0,NULL,"revolt-uk.pdf"', rows[hash_name(eu)])
            self.assertNotIn('US_MANUAL', output.read_text())
            for changed in ({"access-restricted-item": True}, {"identifier": "other_book"}):
                rows = make([book, {**donor, **changed}])
                self.assertNotIn(hash_name(eu), rows)
                self.assertNotIn('Re-Volt_1999_U.pdf', output.read_text())

    def test_imported_books_are_exact_copies_of_the_pinned_us_source(self):
        index = Path(__file__).resolve().parents[1] / "src/apps/internet_extra_data.inc"
        rows = {int(line[1:11], 16): line for line in index.read_text().splitlines()[1:]}
        counts = page_counts()
        self.assertEqual({key for key, row in rows.items() if "US_MANUAL(" in row},
                         {hash_name(release) for release in US_MANUALS})
        for release, (source, item) in US_MANUALS.items():
            with self.subTest(release=release):
                pages = counts[item][1]
                self.assertIn(f',{pages},"{item}",', rows[hash_name(source)])
                self.assertIn(f',US_MANUAL({pages}),"{item}",', rows[hash_name(release)])

    def test_language_editions_require_the_exact_audited_listing(self):
        from index_internet_extras import EDITION_MANUALS

        counts = page_counts()
        for item, (title, *releases) in EDITION_MANUALS.items():
            with self.subTest(item=item):
                listed, pages = counts[item]
                doc = {"identifier": item, "title": title}
                if listed:
                    doc["imagecount"] = listed
                self.assertTrue(releases)
                self.assertEqual(select_manuals([doc]), ({}, {r: (pages, item) for r in releases}))
                for change in ({"identifier": "different"}, {"imagecount": listed + 1},
                               {"title": title + " (Sample)"}, {"access-restricted-item": True}):
                    self.assertTrue(set(releases).isdisjoint(select_manuals([{**doc, **change}])[1]))

    def test_jedi_manual_requires_a_public_listing_and_verified_manifest(self):
        item = "Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color"
        release = "Star Wars - Episode I - Jedi Power Battles (USA)"
        book = {"identifier": item, "title": "Star Wars Ede I Jedi Power Battles (2000)(U)(color)"}
        restricted = dict(book, **{"access-restricted-item": True})
        self.assertEqual(select_manuals([book])[1][release], (9, item))
        for invalid in (restricted, dict(book, identifier="unknown"), dict(book, title="Jedi (J)")):
            self.assertNotIn(release, select_manuals([invalid])[1])
        index = f'{{0x12345678u,9,"{item}",NULL,NULL}},'
        xml = (f'<book><bookData><bookId>{item}</bookId><leafCount>9</leafCount></bookData>'
               '<pageData>' + ''.join(f'<page leafNum="{i}"><addToAccessFormats>true</addToAccessFormats>'
                                   '</page>' for i in range(9)) + '</pageData></book>')
        with TemporaryDirectory() as temp:
            with patch("index_internet_extras.fetch_manifest", return_value=xml.encode()) as fetch:
                self.assertEqual(audit_pages([book], index, Path(temp)),
                                 f"item\timagecount\tleaves\n{item}\t0\t9\n")
                fetch.assert_called_once_with(item,
                    "Star_Wars_Episode_I_Jedi_Power_Battles_2000_U_color_scandata.xml")
            for unavailable in ([], [restricted]):
                with self.assertRaises(ValueError):
                    audit_pages(unavailable, index, Path(temp))

    def test_verified_page_count_only_applies_to_observed_version(self):
        book = {"title": "NHL 2K (U)", "identifier": "NHL_2K_2000_U"}
        for listed, actual in [(19, 18), (20, 20)]:
            manuals, _ = select_manuals([dict(book, imagecount=listed)])
            self.assertEqual(manuals["nhl2k", "USA"], (actual, book["identifier"]))

    def test_manifest_requires_the_right_book_and_public_zero_based_leaves(self):
        xml = ('<book><bookData><bookId>test</bookId><leafCount>2</leafCount></bookData><pageData>'
               '<page leafNum="0"><addToAccessFormats>true</addToAccessFormats></page>'
               '<page leafNum="1"><addToAccessFormats>true</addToAccessFormats>'
               '<pageNumber>7</pageNumber></page></pageData></book>')
        for bad in [xml.replace('test', 'other'), xml.replace('>2<', '>3<'),
                    xml.replace('"0"', '"1"'), xml.replace('"1"', '"2"'),
                    xml.replace('true', 'false', 1)]:
            with self.assertRaises(ValueError):
                manifest_leaves('test', bad)
        index = ('{0x12345678u,3,"test",NULL,NULL},\n'
                 '{0x23456789u,US_MANUAL(3),"test",NULL,NULL},\n')
        with TemporaryDirectory() as temp:
            doc = {"identifier": "test", "imagecount": 3}
            (Path(temp) / 'test_scandata.xml').write_text(xml)
            self.assertEqual(audit_pages([doc], index, Path(temp)),
                             "item\timagecount\tleaves\ntest\t3\t2\n")
            with self.assertRaises(ValueError):
                audit_pages([dict(doc, **{"access-restricted-item": True})], index, Path(temp))

    def test_all_indexed_books_use_their_verified_leaf_counts(self):
        index = Path(__file__).resolve().parents[1] / "src/apps/internet_extra_data.inc"
        counts = page_counts()
        self.assertEqual(indexed_books(index.read_text()),
                         {item: leaves for item, (_, leaves) in counts.items()})
        self.assertEqual(counts["Quake_III_Arena_2000_U_color"], (19, 18))
        self.assertEqual(counts["Silver_2000_U"], (13, 12))
        self.assertEqual(counts["Time_Stalkers_2000_U"], (19, 18))
        self.assertEqual(counts["Re-Volt_1999_U"], (12, 12))

    def test_checked_in_aliases_and_release_ids(self):
        root = Path(__file__).resolve().parents[1] / "src" / "apps"
        covers = cover_names(root / "internet_cover_catalog.inc")
        self.assertEqual(covers, sorted(set(covers)))
        ids = {hash_name(name) for name in covers}
        self.assertEqual(len(ids), len(covers))
        self.assertLessEqual(set(ART_GROUPS.values()), {box_group(name) for name in covers})
        for filename, aliases in [("internet_extra_data.inc", MOVIE_RELEASES),
                                  ("internet_preview_regions.inc", US_PREVIEWS)]:
            lines = (root / filename).read_text().splitlines()[1:]
            keys = []
            for row in lines:
                # Alternate rows are sorted by release and then slot.
                slot = 0 if aliases is MOVIE_RELEASES else int(row.rsplit(",", 3)[1])
                self.assertIn(slot, (0, 1, 2))
                keys.append((int(row[1:11], 16), slot))
            self.assertEqual(keys, sorted(set(keys)))
            self.assertLessEqual({key for key, _ in keys}, ids)
            rows = dict(zip(keys, lines))
            for release, movie in aliases.items():
                with self.subTest(release=release):
                    self.assertIn(release, covers)
                    self.assertIn('"' + movie + '"', rows[hash_name(release), 0])
                    source = release_key(movie)[1]
                    if aliases is MOVIE_RELEASES:
                        self.assertEqual(source, release_key(release)[1])
                    else:
                        self.assertEqual(source, "USA")
                        self.assertNotEqual(source, release_key(release)[1])


if __name__ == "__main__":
    unittest.main()
