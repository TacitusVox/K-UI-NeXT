#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec, sections 1 and 2: the accepted CD music reader's linked low heap hook, run in the
repository's SH model (tools/check_vmu_native_stage_stack.py, HeapHook, with the widening of
tests/test_native_top_stack.py) at MagForce's stack.

Part A runs the hook as linked. It is the diagnosis: the hook refuses MagForce's stack with fault 11.
Part B runs the same linked bytes with the two words of the second check holding MagForce's game window, as
the designed stage sets them for that one call (docs/cdda-magforce-stack-spec.md, 2.3). It is a model of
the design on the accepted bytes. It is not a reader build, and no source file is changed.

Each line is 18 runs: two register seeds, three interrupt masks, the stack pointer in three aliases. An
admitted run must call the game's initializer on the caller's stack with the caller's registers and SR, write
its 52-byte frame only below the stack pointer, publish it, enter the installer on the stage's stack and
return with every register as the initializer left it. A refused run must leave status 5 and error 11 and
call nothing.

usage: python3 hook_model.py BUILD      (the accepted reader's build folder)"""
import struct, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
for extra in (ROOT / 'tools', ROOT / 'tests', HERE):
    sys.path.insert(0, str(extra))
import test_native_top_stack as t  # noqa: E402
import window_rule as w  # noqa: E402
from check_vmu_native_worker_gateway import read_elf, symbol_bytes  # noqa: E402


def main():
    build = Path(sys.argv[1])
    css = t.stage_stack_model()
    stage, sci = read_elf(build / 'stage.elf'), read_elf(build / 'resident-sci.elf')
    stack = css.typed_stack(stage)
    base, hook, _ = symbol_bytes(sci, t.HOOK, 2)
    pair = hook.index(struct.pack('<II', *w.TOP))
    assert hook.count(struct.pack('<II', *w.TOP)) == 1 and not (base + pair) & 3
    print(f'the hook: {base:08X}, {len(hook)} bytes; its second check\'s two words at {base + pair:08X}: '
          f'{w.TOP[0]:08X} {w.TOP[1]:08X}; the installer\'s stack top {stack[2]:08X}')
    runs = [0]

    def result(sp, body):
        for refused, text in ((False, 'admitted'), (True, 'refused, fault 11')):
            try:
                runs[0] += t.hook_runs(css, sci, stage, stack, sp, refused, body=body)
                return text
            except AssertionError:
                continue
        return 'NEITHER (the model\'s checks fail)'

    def table(title, body, cases):
        print(title)
        bad = 0
        for label, sp, want in cases:
            got = result(sp, body)
            bad += got != want
            print(f'  {label}: {sp:08X}: {got}' + ('' if got == want else f'   EXPECTED {want}'))
        return bad

    e_window = w.game_window(0x0C093320, w.STAGE, 0x8C600000, 0x00A00000)
    u_window = w.game_window(0x0C092D48, w.STAGE, 0x8C600000, 0x00A00000)
    bad = table('A. the hook as linked (the accepted reader):', None, [
        ('MagForce E, the heap call', 0x0C15BD48, 'refused, fault 11'),
        ('MagForce E, the lowest entry stack', 0x0C15A99C, 'refused, fault 11'),
        ('MagForce U, the heap call', 0x0C15B768, 'refused, fault 11'),
        ('the IP window\'s low end', w.IP[0], 'admitted'),
        ('the IP window\'s high end', w.IP[1], 'admitted'),
        ('Unreal Tournament E', 0x0CFFFE6C, 'admitted'),
    ])

    def with_pair(window):
        return hook[:pair] + struct.pack('<II', *window) + hook[pair + 8:]
    low, high = e_window
    bad += table(f'B. the same bytes, the two words holding MagForce E\'s game window {low:08X} {high:08X}:',
                 with_pair(e_window), [
        ('MagForce E, the heap call', 0x0C15BD48, 'admitted'),
        ('MagForce E, the lowest entry stack', 0x0C15A99C, 'admitted'),
        ('the window\'s low end', low, 'admitted'),
        ('4 below it', low - 4, 'refused, fault 11'),
        ('the window\'s high end (the pool\'s start)', high, 'admitted'),
        ('4 above it', high + 4, 'refused, fault 11'),
        ('the IP window\'s low end', w.IP[0], 'admitted'),
        ('the IP window\'s high end', w.IP[1], 'admitted'),
        ('4 above the IP window', w.IP[1] + 4, 'refused, fault 11'),
        ('inside the loaded file', 0x0C080000, 'refused, fault 11'),
        ('inside the lease', 0x0C600040, 'refused, fault 11'),
        ('inside the stage', 0x0CE10000, 'refused, fault 11'),
        ('the top of RAM (Unreal Tournament\'s place)', 0x0CFFFE6C, 'refused, fault 11'),
    ])
    low, high = u_window
    bad += table(f'C. the same, MagForce U\'s game window {low:08X} {high:08X}:', with_pair(u_window), [
        ('MagForce U, the heap call', 0x0C15B768, 'admitted'),
        ('4 below the low end', low - 4, 'refused, fault 11'),
    ])
    print(f'{runs[0]} model runs; ' + ('PASS' if not bad else f'FAIL ({bad})'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
