#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI is built with the switches of the named games, object by object.

A game's rows, launch rule or reader route sit in several of K-UI's objects behind one switch (Makefile.dc). An object
built without it still links, the host tests of its source still pass, and the console refuses the game. This test
reads the compile line of every K-UI object from a dry run of make and compares which objects get each switch. It
compiles nothing and needs no toolchain: the SDK's rules file is an empty one, and `make -k` goes past the few files
that K-UI copies out of the SDK."""
import os
import re
import shlex
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEAP, LAYOUT, RECORD, RETAIL = ('src/core/vmu_native_heap', 'src/core/vmu_native_layout',
                                'src/core/vmu_native_resolution_cache', 'src/apps/games_retail')
EXIT, PATCH = 'src/core/vmu_native_exit', 'src/core/vmu_native_patch'
ENTRY = {HEAP, LAYOUT, RECORD, RETAIL}
SWITCHES = {
    'KUI_NATIVE_B1_ARENA': {HEAP, RECORD, RETAIL},                          # round B1's six discs
    'KUI_NATIVE_ROGUE_SPEAR': {HEAP, 'src/core/native_direct_start', RETAIL},
    'KUI_NATIVE_QUAKE3': {HEAP, 'src/core/native_direct_start', RETAIL},    # Quake III Arena (US)
    'KUI_NATIVE_VRALLY': {HEAP, RETAIL},                                    # both V-Rally discs
    'KUI_NATIVE_B2_ARENA': ENTRY | {EXIT, PATCH},                           # round B2's four discs
    'KUI_NATIVE_MK_GOLD': ENTRY | {EXIT},                                   # Mortal Kombat Gold (US)
    'KUI_NATIVE_MK_EUROPE': ENTRY | {EXIT},                                 # and Europe
    'KUI_NATIVE_HOOPZ': {HEAP, LAYOUT, RETAIL},                             # NBA Hoopz
    'KUI_NATIVE_SOCCER': {HEAP, LAYOUT, RETAIL},                            # Sega Worldwide Soccer 2000
    'KUI_NATIVE_EARLY_ROWS': {LAYOUT, RECORD, RETAIL},                      # Marionette Handler, Seventh Cross Evolution
    'KUI_NATIVE_RALLY_LOCK': {'src/core/vmu_native_discovery', LAYOUT, RECORD, RETAIL},  # South Park Rally (US)
    'KUI_NATIVE_RALLY_EUROPE': {'src/core/vmu_native_discovery', HEAP, EXIT, LAYOUT, RECORD, RETAIL},  # and Europe
    'KUI_NATIVE_DEEP_FIGHTER': {HEAP, RETAIL},                              # Deep Fighter's four versions
    'KUI_NATIVE_FISHEYES': {HEAP, LAYOUT, RETAIL},                          # Fisheyes Wild
    'KUI_NATIVE_TWIN_START': ENTRY,                                         # Shutokou Battle's trial disc
    'KUI_NATIVE_HYDRO_US': {HEAP, LAYOUT},                                  # Hydro Thunder (US)
    'KUI_NATIVE_LARGE_ROWS': {RETAIL},                                      # the reviewed launch records, Plasma Sword
                                                                            # (Europe) among them
    'KUI_NATIVE_LARGE_FIT': {'src/core/vmu_native_program', RETAIL},        # and those of both Incoming discs
    'KUI_NATIVE_DIRECT_START': {RETAIL},                                    # discs that start past their launcher
    'KUI_NATIVE_SHORT_START': {RETAIL},                                     # 4 Wheel Thunder
    'KUI_NATIVE_POOL_BUFFERS': ENTRY,                                       # 4 Wheel Thunder
    'KUI_NATIVE_SWAP_ROOT': ENTRY,                                          # Speed Devils Online
    'KUI_NATIVE_EXIT_LEFTOVER': {EXIT, RECORD},                             # Sydney 2000
}


def compile_lines():
    """Every K-UI object's KUI_NATIVE_ switches, as the build of build/kui-runtime.elf gives them."""
    environment = {k: v for k, v in os.environ.items() if not k.startswith(('GUI_', 'KUI_', 'KOS_', 'MAKE', 'CPPFLAGS'))}
    with tempfile.TemporaryDirectory(prefix='kui-switches-') as sdk:
        (Path(sdk) / 'Makefile.rules').write_text('')
        run = subprocess.run(['make', '-k', '-n', '-B', '-f', 'Makefile.dc', 'KOS_BASE=' + sdk, 'BUILD_ID=000000000000',
                              'build/kui-runtime.elf'], cwd=ROOT, env=environment, capture_output=True, text=True)
    found = {}
    for line in run.stdout.replace('\\\n', ' ').splitlines():
        source = re.search(r' -c (src/\S+)\.c -o build/dc/\S+\.o$', line)
        if source:
            assert source[1] not in found, f'{source[1]} is compiled twice'
            defines = [word[2:].partition('=') for word in shlex.split(line) if word.startswith('-DKUI_NATIVE_')]
            # The last definition of a name counts, as the compiler takes it.
            found[source[1]] = {name: value for name, _, value in defines}
    assert len(found) > 200 and RETAIL in found, f'{len(found)} objects\n{run.stderr[-2000:]}'
    return found


def main():
    found = compile_lines()
    wrong = []
    for switch, objects in SWITCHES.items():
        got = {source for source, defines in found.items() if switch in defines}
        wrong += [f'{source}.o is built without {switch}' for source in sorted(objects - got)]
        wrong += [f'{source}.o is built with {switch}, which this test does not expect' for source in sorted(got - objects)]
        wrong += [f'{source}.o has {switch}={found[source][switch]}' for source in sorted(got) if found[source][switch] != '1']
    assert not wrong, '\n' + '\n'.join(wrong)
    print(f'PASS K-UI\'s compile lines: {len(SWITCHES)} switches of named games, each on exactly its objects, '
          f'of {len(found)} objects')


if __name__ == '__main__':
    main()
