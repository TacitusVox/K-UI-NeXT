#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""exit_rules.py VMU_NATIVE_EXIT_C OUT.c: a copy of K-UI's exit proof with this study's trial rows, for the harness only.
Five programs have the pd 1.46 exit pair and one more load of 8C008300: a call the game's own main makes, on a condition,
before the hook runs and never after (the study, "Exits"). A row names the image and that one load; the census then skips
that load and nothing else. The exits themselves (the pair, both entries intercepted) are found as today."""
import sys
from pathlib import Path
s = open(sys.argv[1]).read()
inc = (Path(sys.argv[1]).parent / "vmu_native_firmware_exit.inc").read_text()
def sub(old, new, count):
    global s
    assert s.count(old) == count, (s.count(old), old[:60])
    s = s.replace(old, new)
sub("static bool early_consumers(", """static bool trial_start_boot(size_t bytes,uint32_t load,size_t at) {
    static const uint32_t rows[][2]={{1184772u,0x8c0b59eau},{1182628u,0x8c0b526au},
        {6327873u,0x8c05e460u},{6326337u,0x8c05e460u},{6290273u,0x8c05d8c0u}};
    for(unsigned i=0;i<5u;i++) if(rows[i][0]==bytes && load==0x8c010000u && rows[i][1]-load==at) return true;
    return false;
}
static bool early_consumers(""", 1)
sub("            if(exec==SIZE_MAX || at!=exec+EXIT_RULES_PICK(boot,78u)) EXIT_CENSUS_REFUSE(at,false);\n",
    "            if(trial_start_boot(bytes,load,at)) continue;\n"
    "            if(exec==SIZE_MAX || at!=exec+EXIT_RULES_PICK(boot,78u)) EXIT_CENSUS_REFUSE(at,false);\n", 1)
assert s.count('#include "vmu_native_firmware_exit.inc"') == 1
s = s.replace('#include "vmu_native_firmware_exit.inc"', inc)
sub("            /* K-UI's second pass, rule d: beside one compact loader, that\n",
    "            if(trial_start_boot(bytes,load,at)) continue;\n"
    "            /* K-UI's second pass, rule d: beside one compact loader, that\n", 1)
open(sys.argv[2], "w").write(s)
