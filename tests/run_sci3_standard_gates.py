#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Standard reader's driver gates for SCI3 (docs/sci3-spec.md 13.2, 14).

Runs the parts of the Standard reader's audits that read the SD driver, on a
build of Makefile.vmu-native-vmu-lite-paced-sci3-test:

  * check_native_vmu_only.sci_rx_policy: the paced capture's markers and its
    two named functions (with the audit's self-test mutations);
  * check_native_vmu_only.callgraph_stacks: the whole worker and resident
    stack walk, with SCI3 as the lent callbacks' provider;
  * package_vmu_maple_observe.check_sd_stacks: the resident's frame sum and
    the save worker's private stack. Its frame list names the old engine's
    entry point; for SCI3 that name is dropped and nothing replaces it,
    because SCI3's run reader is not kept out of line (the recipe says why);
  * the resident's code, bss and free room, measured as the spec's sketch
    measured them (docs/evidence/sci3-spec/sizes.sh).

The whole check_native_vmu_only audit is not run here: on this branch it
refuses the switch-off control too, at the stage's resume publication,
before it reaches the stack walk.

    run_sci3_standard_gates.py <build directory> [--output <json>]
"""
import argparse
import inspect
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import check_native_vmu_only as vmu_only  # noqa: E402
import check_vmu_native_persistent as persistent  # noqa: E402
import package_vmu_maple_observe as package  # noqa: E402
from check_loader_layout import inspect_elf  # noqa: E402
from check_vmu_native_worker_gateway import read_elf  # noqa: E402

OLD_ENTRY = ', "kui_loader_sd_stream_next"'


def sizes(elf):
    symbols = {}
    for line in subprocess.check_output(["sh-elf-nm", str(elf)], text=True).splitlines():
        parts = line.split()
        if len(parts) == 3:
            symbols[parts[2]] = int(parts[0], 16)
    end = symbols["__retail_resident_binary_end"]
    return {"code": end - 0x8c004000,
            "bss": symbols["__retail_resident_bss_end"] - ((end + 31) & ~31),
            "free": symbols["__retail_hook_stack_bottom"] - symbols["__retail_resident_bss_end"]}


def sd_stacks(directory, resident, worker, sci3):
    check = package.check_sd_stacks
    if sci3:
        source = inspect.getsource(package.check_sd_stacks)
        if source.count(OLD_ENTRY) != 1:
            raise ValueError("The package audit's frame list changed")
        scope = dict(vars(package))
        exec(source.replace(OLD_ENTRY, ""), scope)
        check = scope["check_sd_stacks"]
    low, private = check(directory, resident, worker, None)
    low.pop("gateway_exclusion_proof", None)
    return {"resident": low, "worker": private}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    d = args.build
    stage, low, native = (read_elf(d / name) for name in
                          ("stage.elf", "resident-sci.elf", "native-worker.elf"))
    resident = inspect_elf((d / "resident-sci.elf").read_bytes(), 0x8c004000, 0x8c007800)
    sci3 = resident["symbols"].get("__kui_sci3_resident") == 1
    sci4 = resident["symbols"].get("__kui_sci4_resident") == 1  # docs/sci4-spec.md 9
    policy = vmu_only.sci_rx_policy(stage, low, 1, True)
    if policy["policy"] != "paced" or policy.get("sci3") != sci3 or policy.get("sci4") != sci4:
        raise ValueError("Not the paced Standard reader this gate is for")
    coherence = persistent.sdk_coherence_admission(native, False)
    walk = vmu_only.callgraph_stacks(d, native, resident, 1, coherence)
    save_worker = inspect_elf((d / "worker.elf").read_bytes(), 0x8cfd0000, 0x8cfe0000,
                              private_p2=True, entry_symbol="_kui_vmu_maple_observer_init",
                              entry_at_base=False)
    report = {
        "build": str(d), "sci3": sci3, "sci4": sci4, "sizes": sizes(d / "resident-sci.elf"),
        "rx_policy": {k: policy[k] for k in ("policy", "sci3", "sci4", "receive_helper_bytes",
                                              "tdre_wait_helper_bytes", "mutation_rejections")},
        "stack_walk": {
            "worst_worker_bytes": walk["worst_worker_bytes"],
            "worker_available_bytes": walk["worker_available_bytes"],
            "ordinary_low_conservative_bytes": walk["ordinary_low_conservative_bytes"],
            "ordinary_low_available_bytes": walk["ordinary_low_available_bytes"],
            "low_worst_paths": {root: [node.rsplit(":", 1)[-1] for node in path["worst_path"]]
                                for root, path in walk["ordinary_low_paths"].items()}},
        "sd_stacks": sd_stacks(d, resident, save_worker, sci3),
    }
    text = json.dumps(report, indent=1) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text)
    sys.stdout.write(text)


if __name__ == "__main__":
    main()
