#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Execute the CD music reader's zero-tail cache scope (fix S1).

docs/cdda-s1-zero-tail-cache-spec.md 3.2, 3.3 and 6. The linked scope must be
the extent scope's 54 halfwords with its proof literal naming the zero-tail
proof; it is executed with ExtentGateway (24 seeds x 16 SR masks x 8 CCR
profiles x both results) and, with --self-test, the extent scope's unsafe
mutations must be rejected. native_zero_tail_select must call the scope, and
no literal outside it may name the proof. With --old-elf (the switch-off
build) the scope is absent and the select calls the proof directly. The proof
itself is a typed API boundary here: no cache timing or console speed is
modeled.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from check_vmu_native_worker_gateway import read_elf
from check_vmu_native_cache_gateway import (check_extent_scope, check_zero_tail_scope,
                                            check_zero_tail_select, require)


def audit(elf, old_elf=None, *, self_test=True):
    stage = read_elf(elf)
    scope = check_zero_tail_scope(stage, self_test)
    require(scope['enabled'], 'the stage has no zero-tail cache scope')
    require(scope['actual_instruction_model_cases'] == 6144 and
            scope['mutation_rejections'] == (20 if self_test else 0),
            'incomplete zero-tail cache scope execution')
    extent = check_extent_scope(stage, self_test)
    require(extent['enabled'] and extent['actual_instruction_model_cases'] == 6144 and
            extent['mutation_rejections'] == (20 if self_test else 0),
            'the extent scope lost its baseline')
    report = dict(status='PASS', elf_sha256=hashlib.sha256(Path(elf).read_bytes()).hexdigest(),
                  zero_tail_scope=scope, extent_scope=dict(entry=extent['entry'], bytes=extent['bytes'],
                  actual_instruction_model_cases=extent['actual_instruction_model_cases'],
                  mutation_rejections=extent['mutation_rejections']),
                  select=check_zero_tail_select(stage, True))
    if old_elf is not None:
        old = read_elf(old_elf)
        require(not check_zero_tail_scope(old)['enabled'], 'the switch-off stage holds the zero-tail scope')
        report['old'] = dict(elf_sha256=hashlib.sha256(Path(old_elf).read_bytes()).hexdigest(),
                             marker_absent=True, select=check_zero_tail_select(old, False))
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--elf', required=True, type=Path)
    parser.add_argument('--old-elf', type=Path)
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    text = json.dumps(audit(args.elf, args.old_elf), indent=2, sort_keys=True) + '\n'
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(text)
    print(text, end='')
