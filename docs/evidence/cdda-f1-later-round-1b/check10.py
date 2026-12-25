# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds round 1b, check 10 (docs/cdda-f1-later-round-1b-spec.md 5): tests/test_native_deferred_maple_startup.py
on MDK2 US's original, with the switch off (the test as it is) and on (its host library compiled with
-DKUI_NATIVE_EARLY_P2_FORM2=1). Run with python3 -I from outside the games' folder:
  python3 -I check10.py REPO off|on 682-T12502N-MDK2/1ST_READ.BIN"""
import subprocess, sys
repo, state, program = sys.argv[1:4]
sys.path.insert(0, repo + '/tests')
import test_native_deferred_maple_startup as t
if state == 'on':
    plain = subprocess.run
    def run(command, *a, **k):
        if command and command[0] == 'cc':
            command = command[:1] + ['-DKUI_NATIVE_EARLY_P2_FORM2=1'] + command[1:]
        print('compile:', ' '.join(c for c in command if c.startswith('-D')) or '(no -D)')
        return plain(command, *a, **k)
    t.subprocess.run = run
elif state != 'off':
    sys.exit('state is off or on')
sys.argv = [t.__file__, program]
t.main()
print('PASS', state)
