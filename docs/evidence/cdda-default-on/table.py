#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The discs whose CD music is On by default: src/apps/games_cdda_works.inc, from the records.
Regular discs: the 183 of the triage without the 19 that do not play (docs/cdda-what-is-left.md, "Left"), the four
US discs the count missed that are done (three), and Tetris 4D (console, 12 December). Windows CE discs: by product
and program size, docs/accepted-progress.md and docs/wince-roadmap.md S3, S4. usage: table.py [--check]"""
import csv
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = ROOT / "src/apps/games_cdda_works.inc"
# by the triage's id prefix
LEFT = {
    "1445": "What's Shenmue", "574": "Idol Janshi",
    "1102": "Sengoku Turb F.I.D.", "336": "DreamOn 1", "333": "DreamOn HW2", "302": "Dreamcast Express Extra",
    "483": "Dreamcast Generator (J)", "274": "Dreamcast Magazine 3", "276": "Dreamcast Magazine 5",
    "279": "Dreamcast Magazine 8", "1421": "Visual Park", "1440": "Dreamcast Browser 2.62",
    "944": "Quake III (E)", "945": "Quake III (U)", "865": "Panzer Front", "354": "DreamOn 4",
    "268": "Dreamcast Magazine 1", "484": "Dreamcast Generator (U)", "1090": "Sega Smash Pack"}
MORE = [("T17718N", "V1.002", 506932, "Speed Devils Online (U)"), ("T15116N", "V1.000", 108344, "Looney Tunes Space Race (U)"),
        ("T40219N", "V1.000", 849824, "Razor Freestyle Scooter (U)"), ("T20801M", "V1.005", 1045056, "Tetris 4D (J)")]
CE = [("T40301N 00", 1253376, "Armada (U)"), ("T-8117N", 1830912, "Bust-A-Move 4 (U)"),
      ("T40601N", 1110016, "Worms Armageddon (U)"), ("T22904N", 1828864, "Worms World Party (U)"),
      ("T42301M", 1830912, "Puzzle Bobble 4 (J)"), ("HDR-0061", 1632256, "Virtua Cop 2 (J)"),
      ("T41902N", 1116160, "Railroad Tycoon II (U)"), ("T41903N", 1705984, "4x4 Evolution (U)"),
      ("T-8113N", 1288192, "Ducati World (U): its first race"), ("T1205N", 1206272, "Resident Evil 2 (U)")]


def rows():
    triage = list(csv.DictReader(open(ROOT / "docs/evidence/cdda-per-game-triage/outputs/soundtrack.tsv"), delimiter="\t"))
    ids = [r["id"].split("-")[0] for r in triage]
    assert len(triage) == 183 and len(set(ids)) == 183 and set(LEFT) <= set(ids) and len(LEFT) == 19
    regular = [(r["product"], r["version"], int(r["bytes"]), f'{r["title"].title()} ({r["region"]})')
               for i, r in zip(ids, triage) if i not in LEFT] + MORE
    assert len(regular) == 164 + len(MORE) and len({r[:3] for r in regular}) == len(regular)
    return regular, CE


def text():
    regular, ce = rows()
    out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
           "/* Made by docs/evidence/cdda-default-on/table.py; do not edit. The discs whose CD music plays on a console:",
           " * product, version (1002 is V1.002; 0 is any) and the boot program's bytes. They are offered with CD music On",
           " * until the user chooses otherwise. The launch keeps all of its own checks. */",
           "static const struct cdda_works_row {char product[11];uint16_t version;uint32_t boot_bytes;} cdda_works_rows[]={"]
    for product, version, size, name in sorted(regular):
        assert len(product) <= 10 and version[0] == "V" and version[2] == "."
        out.append(f'    {{"{product}",{int(version[1] + version[3:])}u,{size}u}}, /* {name} */')
    out.append("    /* Windows CE */")
    out += [f'    {{"{product}",0u,{size}u}}, /* {name} */' for product, size, name in ce]
    return "\n".join(out + ["};", ""])


if __name__ == "__main__":
    made = text()
    if "--check" in sys.argv:
        sys.exit(0 if OUT.read_text() == made else "src/apps/games_cdda_works.inc is not table.py's output")
    OUT.write_text(made)
    print(len(rows()[0]), "regular discs and", len(CE), "Windows CE discs")
