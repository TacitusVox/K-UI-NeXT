#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build a media-link index from public catalogue metadata; never download media.

Indexes the release names already present in K-UI. This maintainer tool is
unnecessary on a console.
"""
import argparse
from collections import defaultdict
from csv import DictReader
from html.parser import HTMLParser
import json
from pathlib import Path
import re
import time
from urllib.parse import urlencode
from urllib.request import urlopen
from xml.etree import ElementTree

ARCHIVE = "https://archive.org"
MOVIES = "SegaDreamcastVideoSnaps"
DP = "https://www.digitpress.com/library/manuals/dreamcast/index.html"
REGIONS = {"U": "USA", "US": "USA", "J": "Japan", "JP": "Japan", "E": "Europe",
           "GB": "Europe", "UK": "Europe", "E Fr": "France", "Fr": "France"}
# Names with different wording between the publishers' catalogues.
ALIASES = {"segarallychampionship2": "segarally2", "smashpackv1": "segasmashpackvol1",
           "quake3arena": "quakeiiiarena", "lodossrecordoflodosswar": "recordoflodosswar"}
# Exact same-market catalogue names. These joins concern clips only and
# must not affect a release's manual, PDF, or box. Keep edition/disc names
# explicit, e.g. the two Gundam discs contain different games.
MOVIE_RELEASES = {
    "Conflict Zone (USA)": "Conflict Zone - Modern War Strategy (USA)",
    "Cyber Troopers - Virtual-On - Oratorio Tangram (USA)": "Virtual On - Oratorio Tangram (USA)",
    "Dance Dance Revolution - Club Version - Dreamcast Edition (Japan)":
        "Dance Dance Revolution Club Mix (Japan)",
    "Dance Dance Revolution 2nd Mix - Dreamcast Edition (Japan)":
        "Dance Dance Revolution 2nd Mix (Japan)",
    "Dead or Alive 2 (Japan) (Shokai Genteiban)": "Dead or Alive 2 - Limited Edition (Japan)",
    "Derby Tsuku - Derby-ba o Tsukurou! (Japan)": "Dabitsuku (Japan)",
    "Disney's 102 Dalmatians - Puppies to the Rescue (USA)":
        "102 Dalmatians - Puppies to the Rescue (USA)",
    "Disney-Pixar Buzz Lightyear of Star Command (USA)": "Buzz Lightyear of Star Command (USA)",
    "Disney-Pixar Toy Story 2 - Buzz Lightyear to the Rescue! (USA)":
        "Toy Story 2 - Buzz Lightyear to the Rescue! (USA)",
    "ESPN International Track _ Field (USA)": "ESPN International Track & Field (USA)",
    "Eldorado Gate Dai-1-kan (Japan)": "Eldorado Gate Vol. 1 (Japan)",
    "Eldorado Gate Dai-2-kan (Japan)": "Eldorado Gate Vol. 2 (Japan)",
    "Eldorado Gate Dai-3-kan (Japan)": "Eldorado Gate Vol. 3 (Japan)",
    "Elemental Gimmick Gear (USA)": "EGG - Elemental Gimmick Gear (USA)",
    "F1 World Grand Prix II for Dreamcast (Europe) (En,Fr,De,Es,It)":
        "F1 World Grand Prix II (Europe)",
    "Giant Gram - Zen Nihon Pro Wres 2 in Nihon Budoukan (Japan)":
        "Giant Gram - All-Japan Pro Wrestling 2 (Japan)",
    "Giant Gram 2000 - Zen Nihon Pro Wres 3 Eikou no Yuusha-tachi (Japan)":
        "Giant Gram 2000 - All-Japan Pro Wrestling 3 (Japan)",
    "Godzilla Generations - Maximum Impact (Japan)": "Godzilla Generation Maximum Impact (Japan)",
    "Golf Shiyou yo - Course Data-shuu - Adventure-hen (Japan)": "Golf Shiyouyo Adventure Hen (Japan)",
    "Hidden _ Dangerous (USA)": "Hidden & Dangerous (USA)",
    "Kidou Senshi Gundam - Renpou vs. Zeon _ DX (Japan) (Disc 1) (Kidou Senshi Gundam - Renpou vs. Zeon)":
        "Kidou Senshi Gundam - Renpou vs. Zeon DX (Japan) (Disc 1)",
    "Kidou Senshi Gundam - Renpou vs. Zeon _ DX (Japan) (Disc 2) (Kidou Senshi Gundam - Renpou vs. Zeon DX)":
        "Kidou Senshi Gundam - Renpou vs. Zeon DX (Japan) (Disc 2)",
    "King of Fighters, The - Dream Match 1999 (USA) (En,Ja,Es,Pt)":
        "King of Fighters Dream Match 1999, The (USA)",
    "King of Fighters, The - Evolution (USA) (En,Ja,Es,Pt)":
        "King of Fighters '99 Evolution, The (USA)",
    "Last Blade 2, The - Heart of the Samurai (USA)": "Last Blade 2 - Heart of the Samurai, The (USA)",
    "MSR - Metropolis Street Racer (USA) (Rev A)": "Metropolis Street Racer (USA)",
    "MTV Sports - Skateboarding featuring Andy Macdonald (USA)":
        "MTV Sports - Skateboarding Featuring Andy McDonald (USA)",
    "Marvel vs. Capcom - Clash of Super Heroes (USA)": "Marvel vs. Capcom (USA)",
    "Max Steel - Covert Missions (USA)": "Max Steel (USA)",
    "NCAA College Football 2K2 - Road to the Rose Bowl (USA)": "NCAA College Football 2K2 (USA)",
    "Net de Tennis (Japan)": "Netto de Tennis (Japan)",
    "Next Tetris, The - On-Line Edition (USA)": "Next Tetris - On-line Edition, The (USA)",
    "Power Jet Racing 2001 (Japan)": "Power Jet Racing (Japan)",
    "Puyo Puyo Da! Featuring Ellena System (Japan)": "Puyo Puyo Da! (Japan)",
    "Puyo Puyoon (Japan)": "Puyo Puyo 4 (Japan)",
    "Railroad Tycoon II (USA)": "Railroad Tycoon II - Gold Edition (USA)",
    "Ring, The - Terror's Realm (USA)": "Ring - Terror's Realm, The (USA)",
    "SGGG - Segagaga (Japan)": "Segagaga (Japan)",
    "Sakura Taisen - Hanagumi Taisen Columns 2 (Japan)": "Hanagumi Taisen Columns II (Japan)",
    "Shikigami no Shiro II (Japan)": "Castle Shikigami 2 (Japan)",
    "Soukou no Kihei - Space Griffon (Japan)": "Aoi Hagane no Kihei - Space Griffon (Japan)",
    "Super Puzzle Fighter II X for Matching Service (Japan)": "Super Puzzle Fighter 2 X (Japan)",
    "Super Street Fighter II X for Matching Service (Japan)": "Super Street Fighter 2 X (Japan)",
    "Taisen Net Gimmick - Capcom _ Psikyo All Stars (Japan)":
        "Taisen Net Gimmick - Capcom & Psikyo All Stars (Japan)",
    "Taxi 2 - Le Jeu (France)": "Taxi 2 (France)",
    "Tom Clancy's Rainbow Six - Rogue Spear + Mission Pack - Urban Operations (USA)":
        "Tom Clancy's Rainbow Six - Rogue Spear (USA)",
}
# Retitled imports with an identified US gameplay clip. Use only these
# complete release filenames, after the native preview. Do not generalize
# to other releases in a series, trial discs or special editions.
US_PREVIEWS = {
    "Aero Dancing F (Japan)": "AeroWings 2 - Air Strike (USA)",
    "Aero Dancing featuring Blue Impulse (Japan)": "AeroWings (USA)",
    "Bakumatsu Roman Daini Maku - Gekka no Kenshi - Final Edition (Japan)":
        "Last Blade 2 - Heart of the Samurai, The (USA)",
    "Bakuretsu Muteki Bangaioh (Japan)": "Bangai-O (USA)",
    "Biohazard - Code - Veronica (Japan) (Disc 1)": "Resident Evil Code - Veronica (USA) (Disc 1)",
    "Biohazard 3 - Last Escape (Japan)": "Resident Evil 3 - Nemesis (USA)",
    "Capcom vs. SNK - Millennium Fight 2000 (Japan)": "Capcom vs. SNK (USA)",
    "Choukou Senki Kikaioh (Japan)": "Tech Romancer (USA)",
    "Cool Boarders Burrrn! (Japan)": "Rippin' Riders (USA)",
    "Daytona USA 2001 (Europe) (En,Fr,De,Es)": "Daytona USA (USA)",
    "Daytona USA 2001 (Japan)": "Daytona USA (USA)",
    "Deadly Skies (Europe) (En,Fr,De,Es,It)": "AirForce Delta (USA)",
    "Dennou Senki - Virtual-On - Oratorio Tangram (Japan)": "Virtual On - Oratorio Tangram (USA)",
    "Disney's Donald Duck - Quack Attack (Europe) (En,Fr,De,Es,It)":
        "Disney's Donald Duck - Goin' Quackers (USA)",
    "Disney-Pixar Captain Buzz Lightyear - Star Command (Germany)":
        "Buzz Lightyear of Star Command (USA)",
    "Disney-Pixar Les Aventures de Buzz L'Eclair (France)": "Buzz Lightyear of Star Command (USA)",
    "Disney-Pixar Toy Story 2 - Buzz Lightyear eilt zur Hilfe! (Germany)":
        "Toy Story 2 - Buzz Lightyear to the Rescue! (USA)",
    "Disney-Pixar Toy Story 2 - Buzz l'Eclair a la Rescousse! (France)":
        "Toy Story 2 - Buzz Lightyear to the Rescue! (USA)",
    "Dragons Blood (Europe) (En,Fr,De)": "Draconus - Cult of the Wyrm (USA)",
    "Dynamite Deka 2 (Japan)": "Dynamite Cop! (USA)",
    "Eternal Arcadia (Japan) (Disc 1)": "Skies of Arcadia (USA) (Disc 1)",
    "F1 World Grand Prix for Dreamcast (Japan)": "F1 World Grand Prix (USA)",
    "F355 Challenge (Japan)": "F355 Challenge - Passione Rossa (USA)",
    "Fish Eyes + Wild (Japan)": "Reel Fishing - Wild (USA)",
    "Garou - Mark of the Wolves (Japan)": "Fatal Fury - Mark of the Wolves (USA)",
    "Get Bass (Japan)": "Sega Bass Fishing (USA)",
    "Get Bass 2 (Japan)": "Sega Bass Fishing 2 (USA)",
    "Gunspike (Japan)": "Cannon Spike (USA)",
    "Incoming - Jinrui Saishuu Kessen (Japan)": "Incoming (USA)",
    "Jet Coaster Dream (Japan)": "Coaster Works (USA)",
    "Jet Set Radio (Europe) (En,Fr,De,Es)": "Jet Grind Radio (USA)",
    "Jet Set Radio (Japan)": "Jet Grind Radio (USA)",
    "King of Fighters '99, The - Evolution (Japan)": "King of Fighters '99 Evolution, The (USA)",
    "Marvel vs. Capcom 2 - New Age of Heroes (Europe)": "Marvel vs. Capcom 2 (USA)",
    "Marvel vs. Capcom 2 - New Age of Heroes (Japan)": "Marvel vs. Capcom 2 (USA)",
    "Millennium Soldier - Expendable (Europe) (En,Fr,De,Es,It)": "Expendable (USA)",
    "Monaco Grand Prix Racing Simulation 2 (Japan)": "Monaco Grand Prix (USA)",
    "Nomad Soul, The (Europe) (En,Fr,De,Es,It)": "Omikron - The Nomad Soul (USA)",
    "Nomad Soul, The (France) (En,Fr,De,Es,It)": "Omikron - The Nomad Soul (USA)",
    "Nomad Soul, The (Germany)": "Omikron - The Nomad Soul (USA)",
    "POD 2 - Multiplayer Online (Europe)": "POD - Speedzone (USA)",
    "PenPen (Europe) (En,Fr,De,Es,It,Nl)": "Pen Pen TriIcelon (USA)",
    "Power Smash - Sega Professional Tennis (Japan)": "Virtua Tennis (USA)",
    "Power Smash 2 - Sega Professional Tennis (Japan)": "Tennis 2K2 (USA)",
    "Project Justice - Rival Schools 2 (Europe)": "Project Justice (USA)",
    "Puzzle Bobble 4 (Japan)": "Bust-A-Move 4 (USA)",
    "Racing Simulation - Monaco Grand Prix (Europe) (En,Fr,De,Es,It)": "Monaco Grand Prix (USA)",
    "Ready 2 Rumble Boxing - Uchikome Warai no Megaton Punch!! (Japan) (En,Ja,Fr,De)":
        "Ready 2 Rumble Boxing (USA)",
    "Record of Lodoss War - The Advent of Cardice (Japan)": "Record of Lodoss War (USA)",
    "Sega Extreme Sports (Europe) (En,Fr,De,Es)": "Xtreme Sports (USA)",
    "Sega Extreme Sports (Japan)": "Xtreme Sports (USA)",
    "Sega GT - Homologation Special (Japan)": "Sega GT (USA)",
    "Seitai Heiki Expendable (Japan)": "Expendable (USA)",
    "Seventh Cross (Japan)": "Seventh Cross Evolution (USA)",
    "Shenmue - Ichishou Yokosuka (Japan)": "Shenmue (USA) (Disc 1)",
    "Shutokou Battle (Japan)": "Tokyo Xtreme Racer (USA)",
    "Shutokou Battle 2 (Japan)": "Tokyo Xtreme Racer 2 (USA)",
    "Snow Surfers (Europe)": "Rippin' Riders (USA)",
    "Star Gladiator 2 - Nightmare of Bilstein (Japan)": "Plasma Sword - Nightmare of Bilstein (USA)",
    "Street Fighter III - 3rd Strike - Fight for the Future (Japan)":
        "Street Fighter III - 3rd Strike (USA)",
    "Street Fighter III - W Impact (Japan)": "Street Fighter III - Double Impact (USA)",
    "Street Fighter Zero 3 - Saikyo-ryu Dojo (Japan)": "Street Fighter Alpha 3 (USA)",
    "Super Magnetic Niuniu (Japan)": "Super Magnetic Neo (USA)",
    "Super Speed Racing (Japan)": "Flag to Flag (USA)",
    "Tokyo Highway Challenge (Europe)": "Tokyo Xtreme Racer (USA)",
    "Tokyo Highway Challenge 2 (Europe)": "Tokyo Xtreme Racer 2 (USA)",
    "Tony Hawk's Skateboarding (Europe)": "Tony Hawk's Pro Skater (USA)",
    "Totsugeki! Teketeke!! Toy Ranger (Japan) (En,Ja,Fr,Es)": "Toy Commander (USA)",
    "US Shenmue (Japan) (En,Ja) (Disc 1)": "Shenmue (USA) (Disc 1)",
    "V-Rally 2 - Expert Edition (Europe) (En,Fr,De)": "Test Drive V-Rally (USA)",
    "Vigilante 8 - 2nd Battle (Japan)": "Vigilante 8 - 2nd Offense (USA)",
    "Virtua Athlete 2K (Europe) (En,Fr,De,Es)": "Virtua Athlete 2000 (USA)",
    "Virtua Athlete 2K (Japan)": "Virtua Athlete 2000 (USA)",
    "Virtua Striker 2 Ver. 2000.1 (Europe) (En,Ja,Fr,De,Es)": "Virtua Striker 2 (USA)",
    "Virtua Tennis - Sega Professional Tennis (Europe) (En,Fr,De,Es)": "Virtua Tennis (USA)",
    "Virtua Tennis 2 - Sega Professional Tennis (Europe) (En,Fr,De,Es)": "Tennis 2K2 (USA)",
}

# These scans use alternative titles or distinct limited-edition product numbers.
MANUAL_RELEASES = {
    "4_x_4_Evolution_2000_U_color":
        "4x4 Evo (USA)",
    "Akihabara_Dennou_Kumi_Peta_Pies_1999_J_color":
        "Akihabara Dennou-gumi Pata Pies! (Japan)",
    "Dead_Or_Alive_2_Limited_Edition_2000_J_color_w_pages_1819":
        "Dead or Alive 2 (Japan) (Shokai Genteiban)",
    "Death_Crimson_2_Meranito_No_Saidan_19999_J_color_w_back_cover":
        "Death Crimson 2 (Japan)",
    "Disney-Pixars_Toy_Story_2_Buzz_Lightyear_To_The_Rescue_2000_U":
        "Disney-Pixar Toy Story 2 - Buzz Lightyear to the Rescue! (USA)",
    "Eldorado_Gate_Vol._3_2001_J_color":
        "Eldorado Gate Dai-3-kan (Japan)",
    "Elemental_Gimmick_Gear_-E.G.G.-_1999_J_color":
        "Elemental Gimmick Gear (Japan)",
    "Get_Bass_Sega_Bass_Fishing_1999_J_color":
        "Get Bass (Japan)",
    "King_Of_Fighters_Evolution_The_2000_J_color":
        "King of Fighters '99, The - Evolution (Japan)",
    "King_Of_Fighters_Dream_Match_1999_The_1999_J_color":
        "King of Fighters, The - Dream Match 1999 (Japan) (En,Ja,Es,Pt)",
    "King_Of_Fighters_Dream_Match_99_The_1999_U_color":
        "King of Fighters, The - Dream Match 1999 (USA) (En,Ja,Es,Pt)",
    "King_Of_Fighters_Evolution_The_2000_U_color":
        "King of Fighters, The - Evolution (USA) (En,Ja,Es,Pt)",
    "Last_Blade_2_Heart_Of_The_Samurai_The_2001_U":
        "Last Blade 2, The - Heart of the Samurai (USA)",
    "Metropolis_Street_Racer_2000_U":
        "MSR - Metropolis Street Racer (USA) (Rev A)",
    "MTV_Sports_Skateboarding_Ft._Andy_MacDonald_2000_U":
        "MTV Sports - Skateboarding featuring Andy Macdonald (USA)",
    "Mars_Matrix_Hyper_Solid_Shooting_2000_J_color":
        "Mars Matrix (Japan) (En,Ja)",
    "Matt_Hoffmans_Pro_BMX_2001_U_w_pages_67":
        "Mat Hoffman's Pro BMX (USA)",
    "Midways_Greatest_Arcade_Hits_Vol1_2000_U_color":
        "Midway's Greatest Arcade Hits - Volume 1 (USA)",
    "Midways_Greatest_Arcade_Hits_Vol2_2000_U":
        "Midway's Greatest Arcade Hits - Volume 2 (USA)",
    "NCAA_College_Football_2K2_2001_U_color":
        "NCAA College Football 2K2 - Road to the Rose Bowl (USA)",
    "Next_Tetris_On-Line_Edition_The_2000_U":
        "Next Tetris, The - On-Line Edition (USA)",
    "PenPen_Trilcelon_1998_J_color":
        "PenPen TriIcelon (Japan) (Rev A)",
    "Pen_Pen_Trilcelon_1999_U_color":
        "PenPen TriIcelon (USA)",
    "Puzzle_Bubble_4_2000_J_color":
        "Puzzle Bobble 4 (Japan)",
    "Railroad_Tycoon_II_Gold_Edition_2000_U":
        "Railroad Tycoon II (USA)",
    "Ring_Terrors_Realm_The_2000_U":
        "Ring, The - Terror's Realm (USA)",
    "Rippin_Riders_Snowboarding_1999_U":
        "Rippin' Riders (USA)",
    "SGGG_2001_J_color":
        "SGGG - Segagaga (Japan)",
    "Sega_GT_Homologation_Special_Manual_Book_2000_J_color":
        "Sega GT - Homologation Special (Japan)",
    "Sega_Rally_2_Championship_1999_U":
        "Sega Rally 2 (USA)",
    "Shenmue_Passport_2000_U":
        "Shenmue (USA) (Shenmue Passport)",
    "Shutoko_Battle_1999_J_color":
        "Shutokou Battle (Japan)",
    "Shutoko_Battle_2_2000_J_color":
        "Shutokou Battle 2 (Japan)",
    "Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color":
        "Star Wars - Episode I - Jedi Power Battles (USA)",
    "Street_Fighter_III_3rd_Strike_2000_J_color":
        "Street Fighter III - 3rd Strike - Fight for the Future (Japan)",
}
# Explicit cross-market books. The exact release, manual identifier and
# US source must all match. No general title-based book sharing, even for
# releases whose previews can be shared. Native books and PDFs win first.
US_MANUALS = {
    "Dave Mirra Freestyle BMX (Europe)":
        ("Dave Mirra Freestyle BMX (USA)", "Dave_Mirra_Freestyle_BMX_2000_U"),
    "Freestyle Scooter (Europe)":
        ("Razor Freestyle Scooter (USA)", "Razor_Freestyle_Scooter_2001_U"),
    "Hydro Thunder (Europe)":
        ("Hydro Thunder (USA)", "Hydro_Thunder_1999_U_color"),
    "MagForce Racing (Europe) (En,Fr,De,Es,It)":
        ("MagForce Racing (USA) (En,Fr,De,Es,It)", "MagForce_Racing_2000_U"),
    "PenPen (Europe) (En,Fr,De,Es,It,Nl)":
        ("PenPen TriIcelon (USA)", "Pen_Pen_Trilcelon_1999_U_color"),
    "Re-Volt (Europe) (En,Fr,De,Es,It)": ("Re-Volt (USA)", "Re-Volt_1999_U"),
    "Re-Volt (Japan)": ("Re-Volt (USA)", "Re-Volt_1999_U"),
    "Roadsters (Europe) (En,Fr,De,Es,It,Nl)":
        ("Roadsters (USA)", "Roadsters_2000_U"),
    "Sega Extreme Sports (Europe) (En,Fr,De,Es)":
        ("Xtreme Sports (USA)", "Xtreme_Sports_2000_U"),
    "Snow Surfers (Europe)":
        ("Rippin' Riders (USA)", "Rippin_Riders_Snowboarding_1999_U"),
    "Spec Ops II - Omega Squad (Europe) (En,Fr,De,Es,It)":
        ("Spec Ops II - Omega Squad (USA)", "Spec-Ops_II_Omega_Squad_2000_U"),
    "Speed Devils (Europe) (En,Fr,De,Es,It)":
        ("Speed Devils (USA)", "Speed_Devils_1999_U"),
    "Speed Devils (Japan)":
        ("Speed Devils (USA)", "Speed_Devils_1999_U"),
    "Star Wars - Demolition (Europe)":
        ("Star Wars - Demolition (USA)", "Star_Wars_Demolition_2000_U_color"),
    "Suzuki Alstare - Extreme Racing (Europe) (En,Fr,De,Es,It)":
        ("Suzuki Alstare - Extreme Racing (USA)", "Suzuki_Alstare_Extreme_Racing_1999_U"),
    "Totsugeki! Teketeke!! Toy Ranger (Japan) (En,Ja,Fr,Es)":
        ("Toy Commander (USA) (En,Fr,De,Es)", "Toy_Commander_1999_U"),
    "Toy Commander (Europe) (En,Fr,De,Es)":
        ("Toy Commander (USA) (En,Fr,De,Es)", "Toy_Commander_1999_U"),
    "Vigilante 8 - 2nd Offense (Europe)":
        ("Vigilante 8 - 2nd Offense (USA)", "Vigilante_8_2nd_Offense_1999_U"),
}
# Verified downloadable Archive PDFs alongside their BookReader editions.
# A leading slash denotes an Archive item/file pair, never a provider URL.
ARCHIVE_PDFS = {
    "Re-Volt_1999_U": "/Re-Volt_1999_U/Re-Volt_1999_U.pdf",
    "Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color":
        "/Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color/Star_Wars_Episode_I_Jedi_Power_Battles_2000_U_color.pdf",
}
# Some public listings omit imagecount and use a different scan filename.
# Verify the book ID inside the XML as usual.
MANIFEST_FILES = {
    "denpa-shonenteki-nasubi-manual-disc": "Denpa%20Shonenteki%20Nasubi%20-%20Manual_scandata.xml",
    "ilovepdf-merged-2_202106": "Kanon%20Dreamcast%20Manual_scandata.xml",
    "Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color":
        "Star_Wars_Episode_I_Jedi_Power_Battles_2000_U_color_scandata.xml",
}
# Exact language editions. Keep these tied to the audited item, title,
# public page count and explicit release(s). A French scan alone does
# not qualify other multilingual European editions.
EDITION_MANUALS = {
    "denpa-shonenteki-nasubi-manual-disc":
        ("Denpa Shonenteki Kenshoseikatsu Soft Nasubi no Heya Disc and Manual Scans / 電波少年的懸賞生活ソフト なすびの部屋",
         "Denpa Shounen-teki Kenshou Seikatsu Soft - Nasubi no Heya (Japan)"),
    "Toy_Racer_2000_E-Fr":
        ("Toy Racer (2000)(E Fr)", "Toy Racer (Europe) (En,Fr,De,Es)"),
    "UEFA_Dream_Soccer_2000_E-Fr":
        ("UEFA Dream Soccer (2000)(E Fr)", "UEFA Dream Soccer (France) (En,Fr,De,Es)",
         "UEFA Dream Soccer (Europe) (En,Fr,De,Es)", "UEFA Dream Soccer (Germany) (En,Fr,De,Es)"),
    "F1_World_Grand_Prix_II_2000_E-Fr":
        ("F1 World Grand Prix II (2000)(E Fr)", "F1 World Grand Prix II for Dreamcast (Europe) (En,Fr,De,Es,It)"),
    "f1racing_dcmanpt":
        ("F1 Racing Championship Dreamcast Portuguese Manual", "F1 Racing Championship (Europe) (En,Fr,De,Es,It)"),
    "ilovepdf-merged-2_202106":
        ("Kanon Dreamcast Manual", "Kanon (Japan)"),
}
REGION = re.compile(r"\s*\((USA|Europe|Japan|UK|France|Germany|Australia)\)")


def textkey(title):
    title = title.casefold().replace("&", "and")
    title = re.sub(r",\s*the$", "", title)
    title = re.sub(r"^the\s+", "", title)
    key = re.sub(r"[^a-z0-9]", "", title)
    return ALIASES.get(key, key)


def release_key(stem):
    match = REGION.search(stem)
    if not match or re.search(r"\((?:Demo|Beta|Proto|Taikenban|Sample|Shenmue Passport|"
                             r"Dream Passport|Bonus Disc)\b", stem, re.I):
        return None
    region = match[1]
    return textkey(stem[:match.start()]), ("Europe" if region == "UK" else region)


# Additional verified editions and nonstandard page manifests.
EDITION_MANUALS.update({'Bakumatsu_Rouman_Dai_Ni_Maku_Gekka_No_Kenshi_Final_Edition_2000_J_color': ('Bakumatsu Rouman Dai Ni Maku '
                                                                             'Gekka No Kenshi Final Edition '
                                                                             '(2000)(J)(color)',
                                                                             'Bakumatsu Roman Daini Maku - '
                                                                             'Gekka no Kenshi - Final '
                                                                             'Edition (Japan)'),
 'Bangai-O_1999_J_color': ('Bangai O (1999)(J)(color)', 'Bakuretsu Muteki Bangaioh (Japan)'),
 'D2-Japanese-Dreamcast-Scans': ('D2 (Dの食卓2) (DC) (T-30004M) Scans (Box) (Inserts) (Manual) (1200DPI)',
                                 'D2 - D no Shokutaku 2 (Japan)'),
 'Derby_Tsuku_Derby_Ba_Wo_Tsukurou_2000_J_color': ('Derby Tsuku Derby Ba Wo Tsukurou! (2000)(J)(color)',
                                                   'Derby Tsuku - Derby-ba o Tsukurou! (Japan)'),
 'Dreamkey_v1.0_200x_Au': ('Dreamkey v1.0 (200x)(Au)', 'Dreamkey (Australia)'),
 'ESPN_International_Track_Field_2000_U': ('ESPN International Track & Field (2000)(U)',
                                           'ESPN International Track _ Field (USA)'),
 'Evil_Twin_Cypriens_Chronicles_2002_E-Fr': ("Evil Twin Cyprien's Chronicles (2002)(E Fr)",
                                             "Evil Twin - Cyprien's Chronicles (Europe) (En,Fr)"),
 'Floigan_Bros._Ede_1_2001_U': ('Floigan Bros. Ede 1 (2001)(U)', 'Floigan Bros. - Episode 1 (USA)'),
 'Hidden_Dangerous_2000_U': ('Hidden & Dangerous (2000)(U)', 'Hidden _ Dangerous (USA)'),
 'Jimmy_Whites_2_Cueball_2000_E-Fr': ("Jimmy White's 2 Cueball (2000)(E Fr)",
                                      "Jimmy White's 2 - Cueball (Europe) (En,Fr,De,Es,It)"),
 'Metropolis_Street_Racer_2000_E-Fr': ('Metropolis Street Racer (2000)(E Fr)',
                                       'MSR - Metropolis Street Racer (Europe) (En,Fr,De,Es)'),
 'Planet_Ring_2000_E-Fr': ('Planet Ring (2000)(E Fr)', 'Planet Ring (Europe) (En,Fr,De,Es)'),
 'Resident_Evil_3_Nemesis_2000_Virgin_GB': ('Sega Dreamcast Manual: Resident Evil 3 - Nemesis '
                                            '(2000)(Virgin)(GB)',
                                            'Resident Evil 3 - Nemesis (Europe)'),
 'Rez_2002_E-Fr': ('Rez (2002)(E Fr)', 'Rez (Europe) (En,Ja,Fr,De,Es,It)'),
 'Sega_Dreamcast_Web_Browser_1999_U': ('Sega Dreamcast Web Browser (1999)(U)', 'Web Browser (USA)'),
 'Soccer_Tsuku_Tokudaigou_J.League_Pro_Soccer_Club_O_Tsukurou_2000_J_color': ('Soccer Tsuku Tokudaigou '
                                                                              'J.League Pro Soccer Club O '
                                                                              'Tsukurou! (2000)(J)(color)',
                                                                              'Saka Tsuku Tokudai-gou - '
                                                                              'J.League Pro Soccer Club o '
                                                                              'Tsukurou! (Japan)'),
 'Star_Wars_Ede_I_Racer_2000_U_color': ('Star Wars Ede I Racer (2000)(U)(color)',
                                        'Star Wars - Episode I - Racer (USA)'),
 'Super_Magnetic_Neo_2000_J_color': ('Super Magnetic Neo (2000)(J)(color)', 'Super Magnetic Niuniu (Japan)'),
 'Tom_Clancys_Rainbow_Six_Rogue_Spear_2000_U': ("Tom Clancy's Rainbow Six Rogue Spear (2000)(U)",
                                                "Tom Clancy's Rainbow Six - Rogue Spear + Mission Pack - "
                                                'Urban Operations (USA)'),
 'Virtua_Tennis_2_2001_E-Fr': ('Virtua Tennis 2 (2001)(E Fr)',
                               'Virtua Tennis 2 - Sega Professional Tennis (Europe) (En,Fr,De,Es)'),
 'blue-stinger-manual-jp_202506': ('SEGA Dreamcast Blue Stinger JP Manual (1999)', 'Blue Stinger (Japan)'),
 'buggy-heat-dreamcast': ('Buggy Heat (Dreamcast)', 'Buggy Heat (Europe) (En,Fr,De,Es)'),
 'ccf-20210618-merged-1': ('Air Dreamcast Manual', 'Air (Japan) (Rev A)'),
 'el-dorado-gate-vol-1': ('Eldorado Gate Vol. 1 (2000)(J)(color)', 'Eldorado Gate Dai-1-kan (Japan)'),
 'eldorado-gate-vol.-4': ('Eldorado Gate Vol. 4 (2001)(J)(color)', 'Eldorado Gate Dai-4-kan (Japan)'),
 'lackoflovemanual': ('L.O.L. - Lack of Love Manual (HQ)', 'L.O.L. - Lack of Love (Japan)'),
 'pro-pinball-trilogy-dc-eu-manual': ('Pro Pinball Trilogy Manual (Europe) (DC)',
                                      'Pro Pinball Trilogy (Europe)'),
 'shiren-asuka-dc-hires-ozidual': ('Shiren the Wanderer Side Story: Swordswoman Asuka Arrives! (J) DC Hi Res',
                                   'Fushigi no Dungeon - Fuurai no Shiren Gaiden - Onna Kenshi Asuka Kenzan! '
                                   '(Japan)'),
 'wind-a-breath-of-heart-dreamcast-manual': ('Wind -a breath of heart- Dreamcast Manual',
                                             'Wind - A Breath of Heart (Japan)')})
MANIFEST_FILES.update({'D2-Japanese-Dreamcast-Scans': 'D2%20JPN%20Manual_scandata.xml',
 'ESPN_International_Track_Field_2000_U': 'ESPN_International_Track__Field_2000_U_scandata.xml',
 'Floigan_Bros._Ede_1_2001_U': 'Floigan_Bros._Episode_1_2001_U_scandata.xml',
 'Hidden_Dangerous_2000_U': 'Hidden__Dangerous_2000_U_scandata.xml',
 'Resident_Evil_3_Nemesis_2000_Virgin_GB': 'Resident_Evil_3_Nemesis_2000_Virgin_GB_scandata.xml',
 'Star_Wars_Ede_I_Racer_2000_U_color': 'Star_Wars_Episode_I_Racer_2000_U_color_scandata.xml',
 'blue-stinger-manual-jp_202506': 'BLUE%20STINGER%20MANUAL%20JP_scandata.xml',
 'buggy-heat-dreamcast': 'Buggy%20Heat%20%28Dreamcast%29_scandata.xml',
 'ccf-20210618-merged-1': 'Air%20Dreamcast%20Manual_scandata.xml',
 'el-dorado-gate-vol-1': 'El%20Dorado%20Gate%20Vol%201_scandata.xml',
 'eldorado-gate-vol.-4': 'Eldorado%20Gate%20Vol.%204_scandata.xml',
 'pro-pinball-trilogy-dc-eu-manual': 'Pro-Pinball%20Trilogy%20%28Europe%29_scandata.xml',
 'shiren-asuka-dc-hires-ozidual': 'Shiren%20Asuka%20DC%20-%20Manual_scandata.xml',
 'wind-a-breath-of-heart-dreamcast-manual': 'Wind%20-a%20breath%20of%20heart-%20Dreamcast%20Manual_scandata.xml'})


def ia_manuals():
    # Nasubi and Blue Stinger Japan are filed outside the main collection.
    # Include the two verified editions explicitly.
    query = "(collection:segadreamcastmanuals OR identifier:denpa-shonenteki-nasubi-manual-disc OR identifier:blue-stinger-manual-jp_202506)"
    args = [("q", query), ("output", "json"), ("rows", "2000")]
    fields = ["identifier", "title", "imagecount", "access-restricted-item"]
    url = ARCHIVE + "/advancedsearch.php?" + urlencode(args + [("fl[]", f) for f in fields])
    return json.load(urlopen(url, timeout=90))["response"]["docs"]


PAGE_COUNTS = Path(__file__).resolve().parents[1] / "resources/game-media/manual-pages.tsv"


def manifest_leaves(item, data):
    # K-UI requests n0, n1, ... . Reject scans with offsets, missing leaves
    # or access restrictions. Printed page numbers can differ from leafNum.
    book = ElementTree.fromstring(data)
    leaves = book.findall("pageData/page")
    if (book.findtext("bookData/bookId") != item or not 1 <= len(leaves) <= 256
            or book.findtext("bookData/leafCount") != str(len(leaves))
            or any(page.get("leafNum") != str(i) or page.findtext("addToAccessFormats") != "true"
                   for i, page in enumerate(leaves))):
        raise ValueError(f"{item}: cannot verify contiguous public leaves starting at zero")
    return len(leaves)


def indexed_books(index):
    pattern = r'^\{0x[0-9a-f]{8}u,(?:US_MANUAL\((\d+)\)|(\d+)),"([A-Za-z0-9_.-]+)",'
    result = {}
    for imported, native, item in re.findall(pattern, index, re.MULTILINE):
        pages = int(imported or native)
        if result.setdefault(item, pages) != pages:
            raise ValueError(f"{item}: inconsistent page counts")
    if not result:
        raise ValueError("No indexed manuals")
    return result


def fetch_manifest(item, name):
    url = f"{ARCHIVE}/download/{item}/{name}"
    for attempt, delay in enumerate((1, 5)):
        time.sleep(delay)
        try:
            with urlopen(url, timeout=90) as response:
                return response.read(512 * 1024)
        except OSError as error:
            if attempt or getattr(error, "code", 500) < 500:
                raise RuntimeError(f"Cannot download {url}: {error}") from error


def audit_pages(docs, index, cache):
    # Fetch only scan metadata. Interrupted audits can resume from the
    # validated files. Publish the table only after checking every book.
    counts = {d["identifier"]: int(d.get("imagecount") or 0) for d in docs
              if not d.get("access-restricted-item")}
    books = indexed_books(index)
    cache.mkdir(parents=True, exist_ok=True)
    rows = ["item\timagecount\tleaves\n"]
    for item in sorted(books):
        if item not in counts or (not counts[item] and item not in MANIFEST_FILES):
            raise ValueError(f"{item}: missing public listing")
        path = cache / (item + "_scandata.xml")
        if path.exists():
            leaves = manifest_leaves(item, path.read_bytes())
        else:
            data = fetch_manifest(item, MANIFEST_FILES.get(item, path.name))
            leaves = manifest_leaves(item, data)
            path.write_bytes(data)
        rows.append(f"{item}\t{counts[item]}\t{leaves}\n")
    return "".join(rows)


def page_counts():
    with PAGE_COUNTS.open(encoding="utf-8", newline="") as source:
        return {r["item"]: (int(r["imagecount"]), int(r["leaves"]))
                for r in DictReader(source, delimiter="\t")}


def select_manuals(docs):
    # Some listings include a non-page image. Apply each verified count
    # only while the item's advertised imagecount matches the audit.
    counts = page_counts()
    result = defaultdict(list)
    by_release = {}
    for doc in docs:
        title = doc["title"].removeprefix("Sega Dreamcast Manual: ")
        item = doc["identifier"]
        pages = int(doc.get("imagecount") or 0)
        verified = counts.get(item)
        if item in EDITION_MANUALS:
            expected, *releases = EDITION_MANUALS[item]
            if (doc["title"] == expected and verified and pages == verified[0]
                    and 1 <= verified[1] <= 256 and not doc.get("access-restricted-item")):
                for release in releases:
                    by_release[release] = (verified[1], item)
            continue
        if verified and pages == verified[0]:
            pages = verified[1]
        tags = re.findall(r"\(([^)]*)\)", title)
        region = next((REGIONS[t] for t in tags if t in REGIONS), None)
        if (not region or not 1 <= pages <= 256 or doc.get("access-restricted-item")
                or not re.fullmatch(r"[A-Za-z0-9_.-]+", item)):
            continue
        # Prefer color scans, then the fewest network requests for the same game.
        if item in MANUAL_RELEASES:
            release = MANUAL_RELEASES[item]
            market = REGION.search(release)
            if market and market[1] == region:
                by_release[release] = (pages, item)
        title = title.partition("(")[0].strip()
        key = textkey(title)
        result[key, region].append(("color" not in tags, pages, item))
    return {k: min(values)[1:] for k, values in result.items()}, by_release


class DpLinks(HTMLParser):
    def __init__(self):
        super().__init__()
        self.link = ""
        self.title = ""
        self.items = {}

    def handle_starttag(self, tag, attrs):
        if tag == "a":
            self.link = dict(attrs).get("href", "")
            self.title = ""

    def handle_endtag(self, tag):
        if tag == "a" and re.fullmatch(r"[a-z0-9_-]+\.pdf", self.link):
            key = textkey(self.title.removesuffix(" (UK)"))
            region = "Europe" if "-uk" in self.link or self.link == "shenmue_2.pdf" else "USA"
            self.items[key, region] = self.link
        if tag == "a":
            self.link = ""

    def handle_data(self, data):
        if self.link:
            self.title += data


def hash_name(s):
    h = 2166136261
    for octet in s.encode():
        h = ((h ^ octet) * 16777619) & 0xffffffff
    return h


# These are media markets, independent of the release used to select a manual.
PREVIEW_MARKETS = {"USA": 2, "Japan": 1, "Europe": 4, "UK": 4, "France": 4,
                   "Germany": 4, "Italy": 4, "Spain": 4, "Portugal": 4, "Australia": 4}


def preview_family(stem):
    # Only ignore language, retail revision and disc-number tags. Unknown
    # editions, demos, bonus discs and compilations keep their own identities.
    match = re.fullmatch(r"([^()]+?)\s*\(([^()]+)\)((?:\s*\([^()]+\))*)", stem)
    if not match or match[2] not in PREVIEW_MARKETS:
        return None
    languages = {"En", "Ja", "Fr", "De", "Es", "It", "Pt", "Nl", "Sv", "No", "Da"}
    for tag in re.findall(r"\(([^()]+)\)", match[3]):
        if not (set(tag.split(",")) <= languages or re.fullmatch(r"Disc [1-9][0-9]*|Rev [A-Z0-9]+", tag)):
            return None
    return textkey(match[1]), PREVIEW_MARKETS[match[2]]


# Dreamcast gameplay verified with K-UI's decoder. The US trailer can fill
# a missing US slot for a domestic or imported game. A recording whose
# release region is unspecified is offered after all regional sources.
# The start in seconds skips the publisher intro for this particular recording.
US_GAMEPLAY = {"superrunaboutsanfranciscoedition": ("/016860/016860.ogv", 18)}
SHARED_GAMEPLAY = {"segarally2": ("/011564/011564.ogv", 0)}
# The only source with the extended, silent title/menu window.
GENERATOR_US = "mc_demoderby_dreamcast_generator_s4twV5tH_11142014_800"
# Dreamcast-specific commercial. The title and platform are shown near 12 s.
KANON_JP = "/Kanon_2000_NEC_Interchannel_JP.mpg/Kanon_2000_NEC_Interchannel_JP.ogv"


def preferred_clip(options):
    # Never infer a game from a later disc. A single unnumbered capture
    # can coexist with disc captures (e.g. Grandia II). Distinct revisions
    # or multiple first discs with no base capture remain ambiguous.
    base = [name for name in options if not re.search(r"\(Disc [0-9]+\)", name)]
    if len(base) == 1 and any(re.sub(r" \(Disc [0-9]+\)", "", name) != base[0] for name in options):
        return ""
    choices = base or [name for name in options if "(Disc 1)" in name]
    return choices[0] if len(choices) == 1 else ""


def region_previews(covers, movie_names):
    movie_names = set(movie_names)
    aliases = {name: stem for stem, name in MOVIE_RELEASES.items()}
    donors = defaultdict(set)
    for movie in movie_names:
        for stem in (movie, aliases.get(movie, movie)):
            family = preview_family(stem)
            if family:
                donors[family].add(movie)
    records = []
    seen = set()
    for stem in sorted(set(covers)):
        release = hash_name(stem)
        if release in seen:
            raise ValueError("Ambiguous title fingerprint: " + stem)
        seen.add(release)
        # The standalone Japanese trial has no confirmed direct recording.
        # Offer the explicitly labeled US retail sample for this disc only.
        if stem == "Cool Boarders Burrrn! (Japan) (Taikenban)":
            clip = "Rippin' Riders (USA)"
            if clip in movie_names:
                records.append((release, (clip, 0), ("", 0), ("", 0)))
            continue
        family = preview_family(stem)
        if not family:
            continue
        key, market = family
        sources = []
        for wanted in (2, 4):
            options = donors[key, wanted] if market != wanted else set()
            source = (preferred_clip(options), 0)
            if not source[0] and wanted == 2:
                imported = US_PREVIEWS.get(stem)
                if market != wanted and imported in movie_names:
                    source = (imported, 0)
                else:
                    source = US_GAMEPLAY.get(key, ("", 0))
                    if stem == "Generator Vol. 1 (USA)":
                        source = (f"/{GENERATOR_US}/{GENERATOR_US}.ogv", 95)
            sources.append(source)
        sources.append((KANON_JP, 3) if stem == "Kanon (Japan)" else SHARED_GAMEPLAY.get(key, ("", 0)))
        if any(movie for movie, start in sources):
            records.append((release, *sources))
    return sorted(records)


def write_region_previews(covers, movie_names, output):
    with output.open("w", encoding="utf-8", newline="\n") as f:
        f.write("/* Generated by tools/index_internet_extras.py from public media metadata. */\n")
        for release, *sources in region_previews(covers, movie_names):
            for slot, (name, start) in enumerate(sources):
                if name:
                    f.write(f"{{0x{release:08x}u, {literal(name)}, {slot}, {start}}},\n")


# Encode UTF-8 as octal escapes so the C bytes do not depend on locale.
def literal(s):
    if not s:
        return "NULL"
    return '"' + ''.join(chr(c) if 32 <= c < 127 and c not in (34, 92)
                         else '\\%03o' % c for c in s.encode()) + '"'


def generate(covers, manuals, movie_metadata, dp_html, output, regions=None):
    manuals, by_release = select_manuals(manuals)
    movie_names = set()
    for file in movie_metadata["files"]:
        name, size = file.get("name"), str(file.get("size", ""))
        if (isinstance(name, str) and re.fullmatch(r"[^/\\\x00-\x1f]+\.ogv", name)
                and file.get("format", "Ogg Video") == "Ogg Video"
                and not file.get("private") and size.isdecimal() and 0 < int(size) <= 32 * 1024**2):
            movie_names.add(name[:-4])
    if regions is not None:
        write_region_previews(covers, movie_names, regions)
    by_key = defaultdict(list)
    for name in movie_names:
        if preview_family(name):
            by_key[release_key(name)].append(name)
    pdfs = DpLinks()
    pdfs.feed(dp_html)
    records = {}
    us_books = set()
    seen = {}
    for stem in sorted(set(covers)):
        h = hash_name(stem)
        if h in seen and seen[h] != stem:
            raise ValueError("Ambiguous title fingerprint: " + stem)
        seen[h] = stem
        key = release_key(stem)
        if key is None:
            # A bonus disc can have a separately published booklet. Never
            # borrow a retail manual, PDF or movie for an excluded edition.
            if stem in by_release:
                pages, item = by_release[stem]
                records[h] = (pages, item, "", "")
            continue
        # Match complete names first. Never relax edition constraints for
        # a lone source, e.g. a demo with no retail clip or vice versa.
        movie = stem if stem in movie_names else ""
        if not movie and MOVIE_RELEASES.get(stem) in movie_names:
            movie = MOVIE_RELEASES[stem]
        if not movie and preview_family(stem):
            movie = preferred_clip(by_key[key])
        n, item = by_release.get(stem, manuals.get(key, (0, "")))
        pdf = pdfs.items.get(key, "")
        if not item and not pdf and stem in US_MANUALS:
            donor, identifier = US_MANUALS[stem]
            source = by_release.get(donor, manuals.get(release_key(donor)))
            if source and source[1] == identifier:
                n, item = source
                us_books.add(h)
        if item and not pdf:
            pdf = ARCHIVE_PDFS.get(item, "")
        if item or pdf or movie:
            records[h] = (n, item, pdf, movie)
    if not records:
        raise ValueError("Empty catalogue")
    with output.open("w", encoding="utf-8", newline="\n") as f:
        f.write("/* Generated by tools/index_internet_extras.py from public media metadata. */\n")
        for h, (pages, item, pdf, movie) in sorted(records.items()):
            info = f"US_MANUAL({pages})" if h in us_books else pages
            f.write(f'{{0x{h:08x}u,{info},{literal(item)},{literal(pdf)},{literal(movie)}}},\n')
    print(len(records), "release filenames;", len({r[1] for r in records.values()} - {""}),
          "page sets;", len({r[3] for r in records.values()} - {""}), "movies")


def cover_names(path):
    # The checked-in cover table contains escaped strings for C. In this
    # ASCII catalogue the quoted string escapes are also valid JSON.
    pattern = r'^\s*\{("(?:[^"\\]|\\.)*"), \d+, \d+, \d+\}'
    return [json.loads(s) for s in re.findall(pattern, path.read_text(), re.MULTILINE)]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--covers", type=Path, default=Path("src/apps/internet_cover_catalog.inc"))
    p.add_argument("--output", type=Path, default=Path("src/apps/internet_extra_data.inc"))
    p.add_argument("--regions", type=Path, default=Path("src/apps/internet_preview_regions.inc"))
    p.add_argument("--audit-pages", type=Path, metavar="CACHE",
                   help="refresh verified page counts for the existing index and exit")
    args = p.parse_args()
    if args.audit_pages:
        table = audit_pages(ia_manuals(), args.output.read_text(), args.audit_pages)
        PAGE_COUNTS.write_text(table, encoding="utf-8")
        return
    generate(cover_names(args.covers), ia_manuals(), json.load(urlopen(ARCHIVE + "/metadata/" + MOVIES, timeout=90)),
             urlopen(DP, timeout=60).read().decode("latin-1"), args.output, args.regions)


if __name__ == "__main__":
    main()
