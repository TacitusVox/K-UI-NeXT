#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec (docs/cdda-magforce-stack-spec.md, section 2): the game window, as a reference model
on the host. It is the design's rule written out, not production code.

  today(sp, pool)             what the accepted reader does with a caller's stack at the first heap call
  game_window(clear, pool)    the design's window for one launch
  designed(sp, clear, pool)   what the designed reader does

Run by itself it prints the rule's edge cases, then sweeps stack pointers over all of RAM for each case and
checks the one property the design rests on: the outcome differs from today's only for a stack pointer inside
the game window, and there today's outcome is the stop at the hook. Physical addresses; a stack pointer in any
alias."""
import sys

P = 0x1FFFFFFF
RAM, RAM_END = 0x0C000000, 0x0D000000
EXEC = 0x0C010000                      # KUI_RETAIL_EXEC_ADDRESS
IP = (0x0C008100, 0x0C00F400)          # KUI_VMU_NATIVE_OWNER_STACK_LOW/HIGH
TOP = (0x0CFF0100, 0x0D000000)         # KUI_VMU_NATIVE_TOP_STACK_LOW/HIGH, the hook's two linked words
POOL_END = 0x0CFF0000                  # KUI_NATIVE_TOP_STACK_POOL_END, the relay stack's top
STAGE = 0x0CE00000                     # KUI_RETAIL_STAGE_ADDRESS, where the leftover clear ends
MARGIN = 0x100                         # the hook's 4-byte and 52-byte saves stay above the low end
NONE = (0xFFFFFFFF, 0x00000000)        # a pair no stack pointer satisfies
RUNS, PAGE5, BUILD = 'goes on to the lease', 'stage page 5', 'BUILD-only page (fault 11)'


def stack_in(sp, window):
    """kui_native_stack_in: aligned, and inside the window's two ends."""
    p = sp & P
    return not sp & 3 and window[0] <= p <= window[1]


def top_pool_rule(begin, size):
    b = begin & P
    return b <= POOL_END and size <= POOL_END - b


def outcome(hook, installer):
    return BUILD if not hook else RUNS if installer else PAGE5


def today(sp, begin, size):
    """The accepted reader: the hook holds both windows as constants and does not test alignment; both
    installers add alignment, and the pool-end rule for the top window."""
    p = sp & P
    hook = IP[0] <= p <= IP[1] or TOP[0] <= p <= TOP[1]
    installer = stack_in(sp, IP) or (stack_in(sp, TOP) and top_pool_rule(begin, size))
    return outcome(hook, installer)


def game_window(clear_begin, clear_end, begin, size):
    """clear_begin, clear_end: what this launch's leftover clear zeroed (the loaded file's end, and the
    stage's start). begin, size: the pool as K-UI's record names it, which the hook then requires in R4 and
    R5. The window runs from MARGIN above the file's end up to the pool's start or the stage's start,
    whichever is lower."""
    c, e, b = clear_begin & P, clear_end & P, begin & P
    if not EXEC < c < e or e != STAGE:
        return NONE
    if not (RAM <= b < RAM_END and size <= RAM_END - b):
        return NONE
    low, high = (c + MARGIN + 3) & ~3, min(b, e)
    return (low, high) if low <= high else NONE


def designed(sp, clear_begin, clear_end, begin, size, sci=True, plan=False):
    """The designed reader. A launch has a game window only on the SCI route and only when the hooked call is
    the game's own call of its own initializer with its own pool: not when it is bound to one of the two
    reviewed plans (plan: the fixed call into a reviewed arena, or the arena that is the whole lease). The
    stage's entry before the hook sets the hook's two words to the game window only when the caller's stack
    pointer is inside it; otherwise they stay as linked. The installer admits what it admits today, or a
    stack pointer in the game window."""
    window = game_window(clear_begin, clear_end, begin, size) if sci and not plan else NONE
    in_game = stack_in(sp, window)
    second = window if in_game else TOP
    p = sp & P
    hook = IP[0] <= p <= IP[1] or second[0] <= p <= second[1]
    installer = in_game or stack_in(sp, IP) or (stack_in(sp, TOP) and top_pool_rule(begin, size))
    return outcome(hook, installer)


CASES = [
    # name, the loaded file's end, pool begin, pool bytes
    ('MagForce E (697)', 0x0C093320, 0x8C600000, 0x00A00000),
    ('MagForce U (698)', 0x0C092D48, 0x8C600000, 0x00A00000),
    ('Unreal Tournament E (1388; pool ends 8CFDD000)', 0x0C28DA7C, 0x8C313760, 0x00CC98A0),
    ('a pool that ends at the relay stack top', 0x0C100000, 0x8C200000, POOL_END - 0x0C200000),
    ('the same pool 32 bytes longer', 0x0C100000, 0x8C200000, POOL_END - 0x0C200000 + 32),
    ('a pool that begins above the stage', 0x0C100000, 0x8CE80000, 0x00180000),
    ('a pool that begins 0x100 above the file', 0x0C100000, 0x8C100100, 0x00EFFF00),
    ('a pool that begins 0xFC above the file', 0x0C100000, 0x8C1000FC, 0x00EFFF04),
    ('a pool that begins inside the file (Centipede, 131)', 0x0C33D944, 0x8C31D960, 0x00CE26A0),
    ('a pool past the end of RAM', 0x0C100000, 0x8C200000, 0x00F00000),
    ('a pool outside RAM', 0x0C100000, 0x8D000000, 0x00100000),
    ('a file that ends 2 above a word boundary', 0x0C100002, 0x8C200000, 0x00A00000),
]


def sweep(e, b, n):
    """Every 4 bytes within 64 of each edge, every 0x400 across RAM and a little beyond, with an unaligned
    neighbour of each, in the three aliases. Returns (pointers tried, changed, changed outside the rule)."""
    window = game_window(e, STAGE, b, n)
    edges = {*IP, *TOP, POOL_END, STAGE, e, b & P, (b + n) & P, RAM, RAM_END}
    if window != NONE:
        edges |= set(window)
    points = set(range(RAM - 0x1000, RAM_END + 0x1000, 0x400))
    for edge in edges:
        points |= set(range(edge - 64, edge + 68, 4))
    points |= {p + 2 for p in list(points)}
    tried = changed = wrong = 0
    for p in sorted(points):
        for alias in (0x00000000, 0x80000000, 0xA0000000):
            sp = (p & P) | alias if RAM <= p < 0x10000000 else p & 0xFFFFFFFF
            was, now = today(sp, b, n), designed(sp, e, STAGE, b, n)
            tried += 1
            if was != now:
                changed += 1
                if not (stack_in(sp, window) and was == BUILD and now == RUNS):
                    wrong += 1
            elif stack_in(sp, window):
                wrong += 1
    return tried, changed, wrong


def main():
    print('the game window (physical), from the loaded file\'s end and the pool:')
    for name, e, b, n in CASES:
        low, high = game_window(e, STAGE, b, n)
        text = 'none' if (low, high) == NONE else f'{low:08X}..{high:08X} ({(high - low) // 4 + 1:,} aligned stack pointers)'
        rule = 'holds' if top_pool_rule(b, n) else 'does not hold'
        print(f'  {name}: file end {e:08X}, pool {b & P:08X}+{n:08X} -> {text}; the top window\'s pool rule {rule}')
    print('a launch whose leftover clear did not run, or did not end at the stage: '
          f'{game_window(0, 0, 0x8C600000, 0xA00000) == NONE and game_window(0x0C093320, 0x0CD00000, 0x8C600000, 0xA00000) == NONE}'
          ' (no window)')
    e, b, n = CASES[0][1:]
    low, high = game_window(e, STAGE, b, n)
    print('MagForce E, a caller\'s stack pointer at each place: today -> designed')
    for label, sp in (('the heap call', 0x8C15BD48), ('the same in the physical alias', 0x0C15BD48),
                      ('the same in the uncached alias', 0xAC15BD48), ('with the lowest entry stack', 0x8C15A99C),
                      ('the window\'s low end', low | 0x80000000), ('4 below it', (low - 4) | 0x80000000),
                      ('the window\'s high end', high | 0x80000000), ('4 above it', (high + 4) | 0x80000000),
                      ('unaligned', 0x8C15BD4A), ('in the IP window', 0x8C00F3D4),
                      ('at the top of RAM', 0x8CFFFE6C), ('in the stage', 0x8CE10000),
                      ('in the lease', 0x8C600040), ('in the loaded file', 0x8C080000)):
        print(f'  {label}: {sp:08X}: {today(sp, b, n)} -> {designed(sp, e, STAGE, b, n)}')
    print('  the same call on the other low reader (no second window): '
          f'{today(0x8C15BD48, b, n)} -> {designed(0x8C15BD48, e, STAGE, b, n, sci=False)}')
    print('  the same call on a launch bound to a reviewed plan (a fixed call or an arena): '
          f'{today(0x8C15BD48, b, n)} -> {designed(0x8C15BD48, e, STAGE, b, n, plan=True)}')
    print('the sweep: stack pointers tried, outcomes that differ from today, differences outside the rule')
    bad = 0
    for name, e, b, n in CASES:
        tried, changed, wrong = sweep(e, b, n)
        bad += wrong
        print(f'  {name}: {tried:,} tried, {changed:,} differ, {wrong} outside the rule')
    for name, e, b, n in CASES:
        low, high = game_window(e, STAGE, b, n)
        if (low, high) != NONE:
            assert IP[1] < low and high < TOP[0] and high <= b & P and high <= STAGE and low >= (e & P) + MARGIN, name
    print('every window lies above the IP window, at or below the pool\'s start and the stage\'s start, '
          'and 0x100 or more above the file\'s end')
    print('PASS' if not bad else 'FAIL')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
