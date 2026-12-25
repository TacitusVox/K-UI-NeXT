# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b (option C) study: from the round-1 zero-tail route harness source (make_route426zt.py's
# output), a copy whose builder fixture also prints, to standard error, each record the production builder
# returns: the driver family, the heap family and call, the Maple call, the exit family, whether the call is the
# tail form, whether the record is an extended SDK proof, and the rules asked. Ids and addresses only.
# usage: python3 -I make_route_debug.py TEST_GAMES_NATIVE_CACHE.c OUT.c
import sys
s = open(sys.argv[1]).read()
old = ("    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
       "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
assert s.count(old) == 1
new = ("    if(!io.authored_resolution) {++io.builds;bool ok_=kui_vmu_native_resolution_cache_build_heap(image,bytes,"
       "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);\n"
       "        if(ok_ && out) fprintf(stderr,\"{\\\"bytes\\\":%u,\\\"rules\\\":\\\"%08x\\\",\\\"v201\\\":%d,\\\"driver_family\\\":%u,"
       "\\\"heap_family\\\":%u,\\\"slot\\\":\\\"%08x\\\",\\\"call_load\\\":\\\"%08x\\\",\\\"call\\\":\\\"%08x\\\","
       "\\\"maple_call\\\":\\\"%08x\\\",\\\"exit_family\\\":%u,\\\"tail\\\":%d,\\\"extended\\\":%d,\\\"proof\\\":%d}\\n\","
       "(unsigned)bytes,(unsigned)rules,(int)heap_v201,(unsigned)out->driver.family,(unsigned)out->heap.family,"
       "(unsigned)out->heap.initializer_slot,(unsigned)out->call.load,(unsigned)out->call.call,"
       "(unsigned)out->layout.initializer_call,(unsigned)out->exits.family,"
       "(int)kui_vmu_native_heap_call_is_tail(&out->heap,&out->call),(int)kui_vmu_native_extended_sdk_proof(out),"
       "proof?(int)*proof:-1);\n"
       "        else fprintf(stderr,\"{\\\"bytes\\\":%u,\\\"rules\\\":\\\"%08x\\\",\\\"built\\\":false}\\n\",(unsigned)bytes,(unsigned)rules);\n"
       "        return ok_;}\n")
s = s.replace(old, new)
open(sys.argv[2], 'w').write(s)
