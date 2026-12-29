# SPDX-License-Identifier: GPL-3.0-only
"""Names for the addresses in the freeze rows (A, B and S) of a new reader M report, for the four programs. The places are
Star Gladiator 2 (Japan)'s, read in its program; the other three programs' come from the same instructions in them.
usage: B2_CORPUS=DIR python3 -I -B places.py                 the table
       B2_CORPUS=DIR python3 -I -B places.py KEY WORD...     KEY is T, J, U or E; each word of a report, named
A word that is in none of the places gets the start of the function it is in. An S word is a return address: the call it
names is the one just before it. Prints addresses and names, no program bytes."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nine import DISCS, Program, named, same  # noqa: E402

OVERLAY = (0x8C020000, 0x8C020000 + 5660)
LOW = (0x8C004000, 0x8C008000)      # the reader's low part
LEASE = 0x47000                     # the reader's lease, from 32 bytes above the pool's bottom
# (J address, J end, kind, name). Kind W: a wait with no time limit. L: a wait with a limit. P: a place on the way.
PLACES = [
    (0x8C806AB0, 0x8C806AEC, 'W', 'the wait for a free, ready drive'),
    (0x8C8A15C8, 0x8C8A15F6, 'W', 'the wait for free picture memory'),
    (0x8C8DA0EC, 0x8C8DA2FC, 'W', 'the picture loader: its transfer to picture memory'),
    (0x8C8DA39C, 0x8C8DA3F8, 'W', 'the picture transfer and the wait for its end'),
    (0x8C8DD880, 0x8C8DD8A4, 'W', 'the test for the end of a picture transfer'),
    (0x8C8C19B8, 0x8C8C1A00, 'W', 'the wait for room on the sound bus (interrupts are off here)'),
    (0x8C8C1818, 0x8C8C1840, 'W', 'the wait for the sound bus itself (interrupts are off here)'),
    (0x8C8C531E, 0x8C8C53AC, 'L', "the game's file read: up to 20,000 tries, then an error"),
    (0x8C8C50FC, 0x8C8C5176, 'L', "the game's file read: the wait for the data, 20 seconds without growth"),
    (0x8C8C57D2, 0x8C8C58E0, 'L', 'the stop of a disc read'),
    (0x8C8C8D42, 0x8C8C8F00, 'L', 'the end of a frame'),
    (0x8C806BC0, 0x8C806CC0, 'P', "the main program's own loop"),
    (0x8C866C00, 0x8C866E00, 'P', 'the start-up screens (card check, health screen)'),
    (0x8C866280, 0x8C8663A0, 'P', 'the work done every frame'),
    (0x8C8AD5C6, 0x8C8AD900, 'P', 'the memory card check'),
    (0x8C8A2280, 0x8C8A2400, 'P', 'the health screen and its load'),
    (0x8C861A20, 0x8C861C00, 'P', 'the Capcom logo'),
    (0x8C861D76, 0x8C861E40, 'P', 'the sub-screen after the logo'),
    (0x8C85F8E0, 0x8C85FF98, 'P', 'the 5.5 MB load after the logo'),
    (0x8C85CF20, 0x8C85D1C0, 'P', 'the load of a sound bank'),
    (0x8C8B36C0, 0x8C8B3740, 'P', 'the load of one file to memory'),
    (0x8C8B360E, 0x8C8B36C0, 'P', 'the load of pictures from memory'),
    (0x8C8B6558, 0x8C8B6640, 'P', 'the controller server'),
    (0x8C8C3DD2, 0x8C8C4048, 'P', "the disc library's server"),
    (0x8C8C40BC, 0x8C8C4160, 'P', "the disc library's work every frame"),
    (0x8C8C7D78, 0x8C8C7E00, 'P', "the logo tune's work every frame"),
]
# Two places whose first instructions differ from Star Gladiator 2 (Japan)'s, read in the program itself.
READ = {('T', 0x8C866C00): 0x8C866C20, ('U', 0x8C866C00): 0x8C866BE0, ('E', 0x8C866C00): 0x8C867500,
        ('T', 0x8C861D76): 0x8C861D72}
KINDS = {'W': 'NO TIME LIMIT', 'L': 'has a limit', 'P': ''}


def table(program, japan):
    out = []
    for start, end, kind, name in PLACES:
        at = start if program.key == 'J' else READ.get((program.key, start)) or same(japan, program, start)
        if at is None:
            continue
        out.append((at, at + end - start, kind, name))
    return out


def name_of(program, places, word):
    word = word & 0x1FFFFFFF | 0x80000000
    if OVERLAY[0] <= word < OVERLAY[1]:
        return 'the logo program CAP_LOGO.BIN, which is not on hand: NO TIME LIMIT known'
    lease = (program.end + 31 & ~31) + 32
    if LOW[0] <= word < LOW[1] or lease <= word < lease + LEASE:
        return "the reader's own code: the game was in or just out of a disc call; go by the next words"
    for start, end, kind, name in places:
        if start <= word < end:
            return f'{name}, {start:08X}' + (f' ({KINDS[kind]})' if KINDS[kind] else '')
    if program.code <= word < program.end and (at := program.start_of(word)):
        return f'in the function that starts at {at:08X}'
    return 'not in the program'


def main():
    japan = Program('J')
    if len(sys.argv) < 3:
        programs = {k: Program(k) if k != 'J' else japan for k in DISCS}
        found = {k: {name: f'{at:08X}' + ('  ' if named(p, at) else '* ') for at, _, _, name in table(p, japan)}
                 for k, p in programs.items()}
        print('kind  ' + ''.join(f'{k:<10}' for k in DISCS) + 'place')
        for start, _, kind, name in PLACES:
            print(f'{kind:<6}' + ''.join(found[k].get(name, '-         ') for k in DISCS) + name)
        print('W: no time limit. L: a limit. P: a place on the way. -: no such function in that program.')
        print('*: the function is in the program, but nothing in it leads to it: no branch and no pointer.')
        print(f'The logo program CAP_LOGO.BIN is at {OVERLAY[0]:08X}-{OVERLAY[1]:08X} in all four.')
        return
    program = Program(sys.argv[1])
    places = table(program, japan)
    for word in sys.argv[2:]:
        print(f'{int(word, 16):08X}  {name_of(program, places, int(word, 16))}')


main()
