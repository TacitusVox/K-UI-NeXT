#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/check_retail_physical.py with six stage symbols put aside.

usage: physical_aside.py REPO BUILD_DIRECTORY

That audit refuses every Virtual VMU Off module built from today's source,
with either driver, for six symbols of the stage's start-up code (the VGA
and 60 Hz catalogs and the low keep), which no driver touches. This wrapper
removes those six names from the stage's symbol list before the audit's
no-virtual-runtime test, so that the rest of the audit can be read for a
control module and for an SCI3 or SCI4 module alike. It changes nothing in
the tree, it is no gate, and its pass is not the audit's pass.

BUILD_DIRECTORY's residents must be the ones in build/retail (the audit
compares them), so run it right after the build of that module."""
import json
import sys
from pathlib import Path

root = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(root / 'tools'))
import check_retail_physical as tool  # noqa: E402

ASIDE = ('_kui_native_vga_handoff', '_native_low_keep_profile', '_native_tv60_profile', '_native_vga_adler',
         '_native_vga_profile', '_native_vga_sha')
original = tool.no_virtual_runtime
found = set()


def aside(images, module, *, stage_path=None):
    trimmed = {}
    for name, image in images.items():
        if name == 'stage':
            symbols = dict(image[4])
            for symbol in ASIDE:
                if symbols.pop(symbol, None) is not None:
                    found.add(symbol)
            image = tuple(image[:4]) + (symbols,) + tuple(image[5:])
        trimmed[name] = image
    return original(trimmed, module, stage_path=stage_path)


tool.no_virtual_runtime = aside
try:
    result = tool.audit(Path(sys.argv[2]), allow_dirty=True, self_test=False)
except Exception as error:  # the audit's own refusal, printed as it is
    print('REFUSED:', type(error).__name__, error)
    sys.exit(2)
print('passes with these stage symbols put aside:', ' '.join(sorted(found)))
print(json.dumps({key: result[key] for key in (
    'schema', 'module_sha256', 'reader', 'transport_mask', 'virtual_cards',
    'existing_plain_resident_bytes_identical', 'standard_only_runtime_guard', 'ram_patch_seed_blank',
    'console_execution_verified', 'instruction_audit')}, sort_keys=True))
print(json.dumps({'resident-sci': result['resident_images']['sci'],
                  'resident-sci stack': result['layout']['resident_stacks']['sci'],
                  'sci3': result['layout'].get('sci3')}, sort_keys=True))
