#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_l1.c: kit D's start-up model (docs/evidence/cdda-kit-d-diagnosis/model.sh,
emu.c SHA-256 8d184260...bb63) with one more opt-in option, for docs/cdda-looney-tunes-l1-spec.md.

usage: python3 -I make_emu_l1.py <kit D's emu.c> <out.c>

EMU_POKE=offset=halfword[,offset=halfword ...]  (hex, up to 4)
    After the program is loaded, write each halfword (little endian) at that
    file offset of the program in the model's RAM. The owner's file is read in
    place and never written; the model edits only its own copy in memory, as
    the stage's memory-fit row would.
Without EMU_POKE the output is the kit D model's output.
"""
import hashlib, sys

src = open(sys.argv[1], encoding='ascii').read()
want = '8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63'
if hashlib.sha256(src.encode('ascii')).hexdigest() != want:
    sys.exit('not kit D\'s model')
old = "    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n"
new = old + ("    if(getenv(\"EMU_POKE\")){char *e=getenv(\"EMU_POKE\");unsigned q=0;\n"
             "        while(*e&&q<4){uint32_t o=(uint32_t)strtoul(e,&e,16);if(*e=='=')++e;uint32_t v=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;\n"
             "            if((o&1u)||o+2u>n)return 3;ram[0x10000u+o]=(uint8_t)v;ram[0x10001u+o]=(uint8_t)(v>>8);++q;\n"
             "            fprintf(stderr,\"{\\\"poke\\\":\\\"%06x\\\",\\\"halfword\\\":\\\"%04x\\\"}\\n\",o,v&0xffffu);}}\n")
if src.count(old) != 1:
    sys.exit('the load line moved')
open(sys.argv[2], 'w', encoding='ascii').write(src.replace(old, new))
