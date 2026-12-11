#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec (docs/cdda-magforce-stack-spec.md, section 2): the launch's second stack window,
as a reference model on the host. It is the design's rule written out, not production code.

  today(sp, pool)        what the accepted reader does with a caller's stack at the first heap call
  launch_window(...)     the design's window for one launch
  designed(sp, ...)      what the designed reader does

Run by itself it prints the rule's edge cases. Physical addresses; a stack pointer in any alias."""
P = 0x1FFFFFFF
RAM, RAM_END = 0x0C000000, 0x0D000000
EXEC = 0x0C010000                      # KUI_RETAIL_EXEC_ADDRESS
IP = (0x0C008100, 0x0C00F400)          # KUI_VMU_NATIVE_OWNER_STACK_LOW/HIGH
TOP = (0x0CFF0100, 0x0D000000)         # KUI_VMU_NATIVE_TOP_STACK_LOW/HIGH
POOL_END = 0x0CFF0000                  # KUI_NATIVE_TOP_STACK_POOL_END, the relay stack's top
STAGE = 0x0CE00000                     # KUI_RETAIL_STAGE_ADDRESS
MARGIN = 0x100                         # the hook's 4-byte and 52-byte saves stay above the bound
NONE = (0xFFFFFFFF, 0x00000000)        # a pair no stack pointer satisfies


def stack_in(sp, window):
    p = sp & P
    return not sp & 3 and window[0] <= p <= window[1]


def top_pool_rule(begin, size):
    b = begin & P
    return b <= POOL_END and size <= POOL_END - b


def today(sp, begin, size):
    """(hook, installer) of the accepted reader: the hook holds both windows as constants; the installer adds
    the pool-end rule to the top window. The hook does not test alignment."""
    p = sp & P
    hook = IP[0] <= p <= IP[1] or TOP[0] <= p <= TOP[1]
    installer = stack_in(sp, IP) or (stack_in(sp, TOP) and top_pool_rule(begin, size))
    return hook, installer


def launch_window(image_end, begin, size):
    """image_end: the physical address where the loaded program file ends (the leftover clear's start).
    begin, size: the pool as K-UI's record names it and the hook then finds it in R4 and R5."""
    e, b = image_end & P, begin & P
    if top_pool_rule(begin, size):
        return TOP, 'top'
    if not (RAM <= b < RAM_END and size <= RAM_END - b):
        return NONE, 'none'
    high = min(b, STAGE)
    low = (e + MARGIN + 3) & ~3
    if EXEC < e and low <= high:
        return (low, high), 'game'
    return NONE, 'none'


def designed(sp, image_end, begin, size):
    """(hook, installer) of the designed reader. Both use the IP window or the launch's window."""
    window, _ = launch_window(image_end, begin, size)
    p = sp & P
    hook = IP[0] <= p <= IP[1] or window[0] <= p <= window[1]
    installer = stack_in(sp, IP) or stack_in(sp, window)
    return hook, installer


CASES = [
    # name, image end, pool begin, pool bytes
    ('MagForce E (697)', 0x0C093320, 0x8C600000, 0x00A00000),
    ('MagForce U (698)', 0x0C092D48, 0x8C600000, 0x00A00000),
    ('Unreal Tournament E (pool ends 8CFDD000)', EXEC + 0x303760, 0x8C313760, 0x00CC98A0),
    ('a pool that ends at the relay stack top', 0x0C100000, 0x8C200000, POOL_END - 0x0C200000),
    ('the same pool 32 bytes longer', 0x0C100000, 0x8C200000, POOL_END - 0x0C200000 + 32),
    ('a pool that begins above the stage', 0x0C100000, 0x8CE80000, 0x00180000),
    ('a pool that begins 0x100 above the image', 0x0C100000, 0x8C100100, 0x00EFFF00),
    ('a pool that begins 0xFC above the image', 0x0C100000, 0x8C1000FC, 0x00EFFF04),
    ('a pool that begins inside the image', 0x0C33D944, 0x8C31D960, 0x00CE26A0),
    ('a pool past the end of RAM', 0x0C100000, 0x8C200000, 0x00F00000),
    ('a pool outside RAM', 0x0C100000, 0x8D000000, 0x00100000),
]

if __name__ == '__main__':
    print('the launch\'s second window (physical):')
    for name, e, b, n in CASES:
        (low, high), kind = launch_window(e, b, n)
        print(f'  {name}: image end {e:08X}, pool {b & P:08X}+{n:08X} -> {kind} {low:08X}..{high:08X}')
    e, b, n = CASES[0][1:]
    (low, high), _ = launch_window(e, b, n)
    print('MagForce E, a stack pointer at each edge (hook, installer):')
    for label, sp in (('low end', low), ('4 below', low - 4), ('high end', high), ('4 above', high + 4),
                      ('the call 8C15BD48', 0x8C15BD48), ('unaligned 8C15BD4A', 0x8C15BD4A),
                      ('IP 8C00F3D4', 0x8C00F3D4), ('the top of RAM 8CFFFE6C', 0x8CFFFE6C),
                      ('the stage 8CE10000', 0x8CE10000), ('the lease 8C600040', 0x8C600040)):
        print(f'  {label}: {sp:08X} -> {designed(sp, e, b, n)}')
