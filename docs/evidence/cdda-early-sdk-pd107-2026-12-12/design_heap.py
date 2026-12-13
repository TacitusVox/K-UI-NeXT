# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study: write a copy of src/core/vmu_native_heap.c with the study's three allocator assumptions, for
the host harness landing107.c only. Never a source change and never linked into K-UI or a reader.

The three assumptions are the design of docs/cdda-early-sdk-pd107-spec.md, 3.3 (working family 7, layout 4):
  1. a fourth heap shape, syMalloc 1.01: the module through release's two literals (0x268 bytes), allocate's
     body at +0xAA, release's head at +0x166, a 4-aligned initializer;
  2. layout 4 is direct, as layout 2: no dispatch cell and no table;
  3. the start-up proof admits NEG Rm,Rn (0x6m nB) for family 7 only, with today's known-value rules.
Each anchor must occur exactly once in the source, else the script stops. Writes the copy and a unified diff.

usage: python3 -I design_heap.py REPO OUT_DIR"""
import difflib, os, sys
sys.dont_write_bytecode = True

repo, out = sys.argv[1:3]
src = open(os.path.join(repo, 'src/core/vmu_native_heap.c')).read()
edits = [
    ("#define HEAP_LAYOUT_LIMIT 2u\n"
     "static const struct heap_shape heap_shapes[3]={\n"
     "    {0x1d0u,0xe2u,0x1b0u,1u},{0x268u,0xaeu,0x160u,3u},{0x270u,0xe4u,0x1b0u,3u}\n"
     "};\n",
     "#define HEAP_LAYOUT_LIMIT 3u\n"
     "static const struct heap_shape heap_shapes[4]={\n"
     "    {0x1d0u,0xe2u,0x1b0u,1u},{0x268u,0xaeu,0x160u,3u},{0x270u,0xe4u,0x1b0u,3u},\n"
     "    {0x268u,0xaau,0x166u,3u} /* pd 1.07 study: syMalloc 1.01 */\n"
     "};\n"),
    ("    bool direct=h->layout==KUI_VMU_NATIVE_HEAP_DIRECT;\n",
     "    bool direct=h->layout==KUI_VMU_NATIVE_HEAP_DIRECT || h->layout==4u; /* pd 1.07 study */\n"),
    ("        } else if((op&0xf00fu)==0x2009u || (op&0xf00fu)==0x200bu ||\n",
     "        } else if(h->family==7u && (op&0xf00fu)==0x600bu) {\n"
     "            /* pd 1.07 study: NEG Rm,Rn in syMalloc 1.01's start-up only. */\n"
     "            if(target_loaded && (r==target || m==target)) return false;\n"
     "            if(!(known&other)) return false;\n"
     "            value[r]=0u-value[m];known|=bit;\n"
     "        } else if((op&0xf00fu)==0x2009u || (op&0xf00fu)==0x200bu ||\n"),
]
copy = src
for old, new in edits:
    if copy.count(old) != 1:
        raise SystemExit('anchor not found exactly once: %r' % old[:60])
    copy = copy.replace(old, new)
os.makedirs(out, exist_ok=True)
open(os.path.join(out, 'heap_design.c'), 'w').write(copy)
diff = difflib.unified_diff(src.splitlines(True), copy.splitlines(True), 'src/core/vmu_native_heap.c',
                            'heap_design.c (pd 1.07 study)')
open(os.path.join(out, 'heap_design.diff'), 'w').write(''.join(diff))
print('heap_design.c written with %d edits' % len(edits))
