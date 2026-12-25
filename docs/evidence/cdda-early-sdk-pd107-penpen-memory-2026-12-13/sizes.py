# SPDX-License-Identifier: GPL-3.0-only
"""sizes.py: the disc directory's names and byte sizes, for the model's EMU_FS.

usage: python3 -I sizes.py <game folder>/startup-info.json > sizes.txt
Reads only the extraction record's "inventory" (the disc's ISO directory:
path, LBA, bytes). Prints "NAME BYTES" per file. No disc data is read.
"""
import json, sys
for e in json.load(open(sys.argv[1]))['inventory']:
    print(e['path'].split('/')[-1], e['bytes'])
