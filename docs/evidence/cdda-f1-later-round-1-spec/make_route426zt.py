# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 1 spec (check 4 prototype): route426.c (pd 1.07 round 3's check-4 harness) with one change for the zero-tail prototype: the
"replay" a READY row prints is the stage's as the prototype changes it (3.6 of the round-1 spec): after the
extent proof, a record that names fewer bytes than the whole file replays over that prefix only where the
zero-tail check holds; otherwise as before. usage: make_route426zt.py route426.c OUT.c"""
import sys
s = open(sys.argv[1]).read()
old = '''                kui_vmu_native_program_extent(boot,(size_t)length,load,&program_bytes) &&
                kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out);'''
assert s.count(old) == 1
new = '''                kui_vmu_native_program_extent(boot,(size_t)length,load,&program_bytes) &&
                zero_tail_prefix(boot,(size_t)length,load,wire,&program_bytes) &&
                kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out);
            if(seeded && program_bytes!=(size_t)length) printf(",\\"replayed_prefix\\":%u",(unsigned)program_bytes);'''
s = s.replace(old, new)
old = '''static const char *result_name(enum native_cache_result r) {'''
assert s.count(old) == 1
s = s.replace(old, '''/* The prototype stage's step (round 1 spec 3.6): only the whole file; a record naming fewer bytes replays over
 * them only where the zero tail holds. Always true: it changes the length or leaves it. */
static bool zero_tail_prefix(const uint8_t *boot,size_t length,uint32_t at,const uint8_t *wire,size_t *n) {
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    const uint32_t named=(uint32_t)wire[24]|(uint32_t)wire[25]<<8|(uint32_t)wire[26]<<16|(uint32_t)wire[27]<<24;
    if(*n==length && named<length && kui_vmu_native_program_zero_tail(boot,length,at,named)) *n=named;
#else
    (void)boot;(void)length;(void)at;(void)wire;(void)n;
#endif
    return true;
}
''' + old)
open(sys.argv[2], 'w').write(s)
