# SPDX-License-Identifier: GPL-3.0-only
# boot_programs.py CORPUS: the path of every disc's boot program, one a line.
import glob, json, os, sys
for j in sorted(glob.glob(sys.argv[1] + '/games/*/startup-info.json')):
    d = os.path.dirname(j); name = json.load(open(j))['boot_path']
    if not os.path.isfile(os.path.join(d, name)):
        name = next((x for x in os.listdir(d) if x.upper() == os.path.basename(name).upper()), '')
    if name: print(os.path.join(d, name))
