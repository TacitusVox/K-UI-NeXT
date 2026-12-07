#!/usr/bin/env python3
# C/D study tool: a scratch copy of src/core/vmu_native_program.c with the candidate short-tail rule for group C's
# "Rage" programs: the program extent's ordinary short-tail trim (at most 8 bytes past a 32-byte boundary) is also
# allowed for the direct 32-byte allocator (heap family DIRECT32, layout DIRECT) without the trailing IP bootstrap.
# Every other condition of reclaimed() is unchanged. Not production code.
# usage: python3 -I make_direct_tail.py REPO OUT.c
import sys
repo, out = sys.argv[1], sys.argv[2]
src = open(repo + '/src/core/vmu_native_program.c').read()
old = ('static bool reclaimed_heap(const struct kui_vmu_native_heap *heap,bool bootstrap) {\n'
       '    return (heap->family==KUI_VMU_NATIVE_HEAP_TAIL32 && heap->layout==KUI_VMU_NATIVE_HEAP_DISPATCH2) ||\n'
       '        (bootstrap && heap->family==KUI_VMU_NATIVE_HEAP_DIRECT32 && heap->layout==KUI_VMU_NATIVE_HEAP_DIRECT);\n')
new = ('static bool reclaimed_heap(const struct kui_vmu_native_heap *heap,bool bootstrap) {\n'
       '    (void)bootstrap;\n'
       '    return (heap->family==KUI_VMU_NATIVE_HEAP_TAIL32 && heap->layout==KUI_VMU_NATIVE_HEAP_DISPATCH2) ||\n'
       '        (heap->family==KUI_VMU_NATIVE_HEAP_DIRECT32 && heap->layout==KUI_VMU_NATIVE_HEAP_DIRECT);\n')
assert src.count(old) == 1
open(out, 'w').write(src.replace(old, new))
