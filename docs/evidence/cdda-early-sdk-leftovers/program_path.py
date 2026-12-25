# SPDX-License-Identifier: GPL-3.0-only
# The program file of one corpus row, read from the bundle's library.json. usage: program_path.py BUNDLE ID
import json,sys,os
root=os.path.realpath(sys.argv[1])
g=[g for g in json.load(open(root+'/library.json'))['games'] if g.get('slug')==sys.argv[2] and g.get('status')=='bundled'][0]
print(os.path.join(root,'games',sys.argv[2],g['boot_path']))
