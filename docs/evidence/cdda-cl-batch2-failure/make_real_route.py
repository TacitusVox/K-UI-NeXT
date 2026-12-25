# SPDX-License-Identifier: GPL-3.0-only
"""C-L batch 2 failure diagnosis: step 0's route (kspeed_route.c with step0r.sh's changes) with
one more change. K-UI's SDK check reads the reader through package->data. Step 0 hands it the
fixture's 4,096-byte module, which carries only the real file's KUIXRL01 word (and KUIXRL02 by
step0r's copy) and the fixture's own KUISDP01 record. Here package->data is the real file's
payload, as K-UI reads it from the card: every record at its real place, the real build ID, CRC
and size. The seed read after a READY launch is the real file's seed slot.
usage: make_real_route.py KSPEED_ROUTE.c KUI_MASK OUT.c"""
import sys
s = open(sys.argv[1]).read(); mask = sys.argv[2]
def sub(old, new, count=1):
    global s
    assert s.count(old) == count, old
    s = s.replace(old, new)
sub("i<io.gmcache_stats && i<16u", "i<io.gmcache_stats && i<sizeof(io.gmcache)/sizeof(io.gmcache[0])")
sub("test_kui_exit_rule_bits=0x3ffu;", "test_kui_exit_rule_bits=%su;" % mask)
# The real payload, kept apart from the fixture's module; restored before each launch.
sub("static char preload_names[8][80];static unsigned preloads;",
    "static char preload_names[8][80];static unsigned preloads;\n"
    "static uint8_t real_payload[1u<<20],real_before[1u<<20];static size_t real_bytes;\n"
    "static uint32_t real_crc;static char real_build[13];\n"
    "static void real_package(void) {memcpy(real_payload,real_before,real_bytes);\n"
    "    package=(struct kui_runtime_image){.data=real_payload,.info={.payload_bytes=(uint32_t)real_bytes}};\n"
    "    package.info.crc32=real_crc;memcpy(package.info.build,real_build,13u);}")
sub("    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;",
    "    memcpy(module,before,sizeof(module));real_package();log_used=0u;log_text[0]=0;")
sub("        if(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin)) {",
    "        const size_t slot=kui_vmu_native_cache_seed_find(real_payload,real_bytes);\n"
    "        if(slot!=SIZE_MAX && kui_vmu_native_cache_seed_read(real_payload+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin)) {")
sub("    if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) return 3;",
    "    if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) return 3;\n"
    "    real_bytes=n-64u;memcpy(real_before,m+64,real_bytes);\n"
    "    real_crc=(uint32_t)m[32]|(uint32_t)m[33]<<8|(uint32_t)m[34]<<16|(uint32_t)m[35]<<24;\n"
    "    memcpy(real_build,m+40,12u);real_build[12]=0;\n"
    "    if(kui_crc32(0,real_before,real_bytes)!=real_crc) return 4;")
open(sys.argv[3], "w").write(s)
