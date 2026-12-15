# SPDX-License-Identifier: GPL-3.0-only
"""S2/S3 specs, step 0: K-UI's launch-check test fixture (tests/test_games_native_cache.c of a tree), changed as
round 1b's route_run.sh changes it (the production builder for an original program; the SDK proof record in the
reader module, SDP=1), and once more: for an original program the start-up pool rows' listed-image lookup is the
table's own answer (kui_vmu_native_heap_start_row_image), as the restart-call and late-row seams already do, so that a
row record is a row record here as on the console. usage: make_fixture.py TREE/tests/test_games_native_cache.c OUT.c"""
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
old = "    memcpy(before,module,sizeof(module));\n    memcpy(package.info.build"
assert s.count(old) == 1
s = s.replace(old, "    {static const uint8_t sdp[16]={'K','U','I','S','D','P','0','1',1,0,0,0,1,0,0,0};"
              "memcpy(module+0x1f0u,sdp,sizeof(sdp));}\n" + old)
old = """static bool fixture_start_row_image(const uint8_t sha256[32],uint32_t bytes) {
    uint8_t expected[32];
"""
assert s.count(old) == 1
s = s.replace(old, old + "    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_image(sha256,bytes);\n")
open(sys.argv[2], 'w').write(s)
