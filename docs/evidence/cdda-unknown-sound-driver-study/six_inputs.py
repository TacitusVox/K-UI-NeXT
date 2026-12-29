#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""six_inputs.py TREE PROGRAM OUT : trial copies of K-UI's sources with this study's six-input layout and arena row, for the
harness ggx_record.c only. Nothing in src/ or include/ changes. It writes to OUT:

  include/kui/native_ggx6.h, include/kui/vmu_native_runtime.h   the program's identity; the bank distance for six inputs
  layout.c, runtime.c, cache.c                                  copies of the three core files with the rule
  row.h                                                         the arena row, for the test hook of the B1 table

Every place it changes is one the build's commits 2 and 3 change too, beside today's Lake Masters lines.
"""
import hashlib, os, struct, sys
tree, program, out = sys.argv[1:]
image = open(program, "rb").read()
sha = hashlib.sha256(image).digest()
assert len(image) == 1480640 and sha.hex().startswith("bfd800e913e3940a"), "another program"
os.makedirs(os.path.join(out, "include/kui"), exist_ok=True)


def copy(name, to, *edits):
    s = open(os.path.join(tree, name)).read()
    for old, new in edits:
        assert s.count(old) == 1, (name, s.count(old), old[:80])
        s = s.replace(old, new)
    open(os.path.join(out, to), "w").write(s)


hexes = ",".join("0x%02x" % b for b in sha)
open(os.path.join(out, "include/kui/native_ggx6.h"), "w").write("""/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_GGX6_H
#define KUI_NATIVE_GGX6_H
#include "kui/vmu_native_discovery.h"
#include <string.h>
#define KUI_GGX6_BYTES 1480640u
static inline bool kui_native_ggx6_image(const struct kui_vmu_native_discovery *d) {
    static const uint8_t sha[32]={%s};
    return d->image_bytes==KUI_GGX6_BYTES && d->load_address==0x8c010000u &&
        d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && !memcmp(d->image_sha256,sha,32u);
}
#endif
""" % hexes)
copy("include/kui/vmu_native_runtime.h", "include/kui/vmu_native_runtime.h",
     ("((inputs)==13u?0x3400u:KUI_VMU_NATIVE_TX_BANK_BYTES)",
      "((inputs)==13u?0x3400u:(inputs)==6u?0x1800u:KUI_VMU_NATIVE_TX_BANK_BYTES)"))
copy("src/core/vmu_native_layout.c", "layout.c",
     ('#include "kui/native_lake13.h"\n', '#include "kui/native_lake13.h"\n#include "kui/native_ggx6.h"\n'),
     # rule D1's root matches today; the count check is what refuses
     ("    if(found!=1u || (count!=12u && count!=13u) ||",
      "    if(count==6u && (!after_call || !kui_native_ggx6_image(d) || r.initializer_call!=0x8c0101f0u ||\n"
      "       input!=0x8c0b1778u || index!=0x8c09cfdcu || tx!=0x8c114670u)) return false;\n"
      "    if(found!=1u || (count!=12u && count!=13u && count!=6u) ||"),
     ("#define LAYOUT_INPUTS(d,l,uniform) (lake_layout(d,l)?13u:((uniform)?1u:12u))",
      "static bool ggx6_layout(const struct kui_vmu_native_discovery *d,const struct kui_vmu_native_layout *l) {\n"
      "    static const uint8_t slots[6]={0,1,2,6,7,8};\n"
      "    if(!kui_native_ggx6_image(d) || l->rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48 ||\n"
      "       l->inputs!=6u || l->initializer_call!=0x8c0101f0u || l->tx_base!=0xac114680u ||\n"
      "       l->input_array!=0x8c0b1778u || l->index_array!=0x8c09cfdcu) return false;\n"
      "    for(unsigned i=0;i<6u;i++)\n"
      "        if(l->indices[i]!=slots[i] || l->input_values[i]!=0x8c1115b0u+i*0x820u) return false;\n"
      "    return true;\n"
      "}\n"
      "#define LAYOUT_INPUTS(d,l,uniform) (lake_layout(d,l)?13u:ggx6_layout(d,l)?6u:((uniform)?1u:12u))"),
     ("        if(l->inputs==13u) {\n", "        if(l->inputs!=12u) {\n"))
copy("src/core/vmu_native_runtime.c", "runtime.c",
     ('#include "kui/native_lake13.h"\n', '#include "kui/native_lake13.h"\n#include "kui/native_ggx6.h"\n'),
     ("    if(lake && c->rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48)",
      "    const bool six=kui_native_ggx6_image(d);\n"
      "    if((lake || six) && c->rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48)"),
     ("KUI_NATIVE_TX_STRIDE(lake?13u:12u)", "KUI_NATIVE_TX_STRIDE(lake?13u:six?6u:12u)"),
     ("    if(lake && nonzero!=26u) return KUI_VMU_NATIVE_RUNTIME_STATE;",
      "    if((lake && nonzero!=26u) || (six && nonzero!=12u)) return KUI_VMU_NATIVE_RUNTIME_STATE;"))
copy("src/core/vmu_native_resolution_cache.c", "cache.c",
     ('#include "kui/native_lake13.h"\n', '#include "kui/native_lake13.h"\n#include "kui/native_ggx6.h"\n'),
     ("        ((r->layout.inputs==13u)==kui_native_lake13_image(d)) &&\n",
      "        ((r->layout.inputs==13u)==kui_native_lake13_image(d)) &&\n"
      "        ((r->layout.inputs==6u)==kui_native_ggx6_image(d)) &&\n"),
     ("(r->layout.inputs==12u || r->layout.inputs==13u)", "(r->layout.inputs==12u || r->layout.inputs==13u || r->layout.inputs==6u)"))
open(os.path.join(out, "row.h"), "w").write(
    "#define KUI_VMU_NATIVE_HEAP_TEST_B1_ARENA_PLAN \\\n    {%du,{%s}, \\\n     UINT32_C(0x8c01014a),UINT32_C(0x8c01014c),"
    "UINT32_C(0x8c0101ac),UINT32_C(0x8c0c65b0), \\\n     UINT32_C(0x8cf72000),UINT32_C(0x00047000)}\n" % (len(image), hexes))
print("trial copies written")
