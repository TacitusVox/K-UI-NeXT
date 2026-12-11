#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study (host only). Writes a host copy of the stage's SDK coherence check
(src/loader/vmu_native_sdk_coherence_stage.inc, up to and including
native_sdk_coherence_after_image_proof) whose five reads of the game's RAM go through
host_map(), so that the unchanged checks run against the program file.
usage: make_coherence_host.py REPO OUT.inc"""
import sys
repo, out = sys.argv[1:3]
lines = open(repo + "/src/loader/vmu_native_sdk_coherence_stage.inc").read().split("\n")
end = next(i for i, l in enumerate(lines) if "native_sdk_coherence_cached_admit" in l)
# Stop before the comment block that precedes the next function.
while not lines[end - 1].startswith("}"):
    end -= 1
text = "\n".join(lines[:end]) + "\n"
swaps = [
    ("(const void *)(uintptr_t)(first|UINT32_C(0x80000000))", "(const void *)host_map(first|UINT32_C(0x80000000))"),
    ("(const uint16_t *)(uintptr_t)offset", "(const uint16_t *)host_map(offset)"),
    ("(const uint16_t *)(uintptr_t)pc", "(const uint16_t *)host_map(pc)"),
    ("(const void *)(uintptr_t)wrapper", "(const void *)host_map(wrapper)"),
    ("(const uint16_t *)(uintptr_t)mask_at", "(const uint16_t *)host_map(mask_at)"),
]
for old, new in swaps:
    if text.count(old) != 1:
        sys.exit("expected exactly one: " + old)
    text = text.replace(old, new)
if "(uintptr_t)" in text or "native_sdk_coherence_after_image_proof" not in text:
    sys.exit("the stage's check changed shape; read it again")
open(out, "w").write(text)
