# SPDX-License-Identifier: GPL-3.0-only
# CD music Off, Background New (X), Virtual VMU Off: the first step that can
# refuse these two after the image checks is the track map (games_retail.c,
# "else if(background)"). map_tracks returns MAP_FULL at once when the track
# count exceeds the module's slots; background_map_refusal then writes the
# message below, counting the data tracks' pieces on the card. The card's
# pieces are not known on the host: one piece per data track is the floor,
# and the console's own totals (STREAM.TXT, kit D run) give the ceiling.
# usage: python3 -I check.py CORPUS_GAMES_DIR SLOTS
import sys, zlib
games, slots = sys.argv[1], int(sys.argv[2])
rows = [('473-HDR-0050-YAMAZAKI', 'D6A1CBD6', 911140, 107),
        ('1326-T45002D-05-ROGUE-SPEAR', '6FD4BAEC', 169120, 114)]
for slug, crc, size, console_extents in rows:
    lines = [l.split() for l in open(f'{games}/{slug}/disc.gdi').read().split('\n')[1:] if l.strip()]
    prog = open(f'{games}/{slug}/1ST_READ.BIN', 'rb').read()
    assert len(prog) == size and '%08X' % zlib.crc32(prog) == crc
    tracks = len(lines); data = sum(1 for l in lines if l[2] == '4')
    mapped_files = tracks  # every track has a file; the console mapped all of them
    lo = data; hi = data + (console_extents - mapped_files)
    print(f'{slug}: program {size} bytes CRC32 {crc}; {tracks} tracks, {data} data tracks; '
          f'module slots {slots}; tracks > slots: {tracks > slots}')
    for p in sorted({lo, hi}):
        act = 'A fresh copy may reduce fragmentation.' if tracks + data <= slots and p > data \
            else 'Use a reader with more map slots.'
        print(f'  pieces {p}: "Background map exceeds {slots} slots: {tracks} tracks + {p} data pieces '
              f'need {tracks + p}. {act}"')
