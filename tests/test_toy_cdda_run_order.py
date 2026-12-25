#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-run-spec.md 11.4: the dispatcher's order for runs.

The auxiliary's source preprocessed with the definitions its object has in
the recipe (passed on the command line after the source), and read for:
- the player's visit (its guard) before any other work of an admitted visit:
  the audio's claim, the stream's timer visit, the idle-window visit;
- in suite_demand, HARVEST before the window, the resume path and every
  delivery of the low reader's;
- BEGIN only where the low delivery comes next, inside `if(!variant)` (no
  movie file of the verified title), right before that delivery and behind
  every other delivery of the function;
- one call of each, and a delivery visit's result 1.

A check of the preprocessed source, not of the linked program or of a
console run.

Usage: test_toy_cdda_run_order.py CC SOURCE [-D... -I...]
"""
import re
import subprocess
import sys


def body(text, head):
    at = text.find(head)
    if at < 0:
        raise SystemExit(f"FAIL: {head!r} not found")
    open_at = text.index("{", at)
    depth = 0
    for i in range(open_at, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if not depth:
                return text[open_at:i + 1]
    raise SystemExit(f"FAIL: {head!r} has no end")


def squash(text):
    return re.sub(r"\s+", "", text)


def check(cond, what):
    if not cond:
        raise SystemExit(f"FAIL: {what}")
    print(f"  ok: {what}")


def main():
    cc, source, flags = sys.argv[1], sys.argv[2], sys.argv[3:]
    text = subprocess.run([cc, "-E", "-P", *flags, "-DKUI_TOY_CDDA_RUN=1", source],
                          check=True, capture_output=True, text=True).stdout
    harvest, begin = "toy_run_call(0x102U,wait,r)", "toy_run_call(0x103U,wait,r)"
    flat = squash(text)
    check(flat.count(squash(harvest)) == 1 and flat.count(squash(begin)) == 1,
          "one HARVEST call and one BEGIN call in the auxiliary")

    demand = squash(body(text, "static void suite_demand(uint32_t wait,kui_retail_async_region_type *r)"))
    h, b = demand.find(squash(harvest)), demand.find(squash(begin))
    check(h >= 0 and b >= 0, "both calls in suite_demand")
    check(demand[h:].startswith(squash(harvest) + ";if(wait==(~0U))return;"),
          "HARVEST: a visit it serves returns at once")
    for name in ("toy_movie_ahead(", "toy_resume_deliver(", "->deliver("):
        first = demand.find(name)
        check(first > h, f"HARVEST before the first {name}")
    deliver_wait = "kui_native_readahead_aux_context.config.ops->deliver(wait);}"
    check(demand.endswith("if(!variant){wait=" + squash(begin) + ";if(wait==(~0U))return;}" + deliver_wait),
          "BEGIN inside if(!variant), right before the low reader's delivery that ends the function")
    check(demand.rfind("->deliver(", 0, b) < b and demand.count("->deliver(") == demand[:b].count("->deliver(") + 1,
          "every other delivery of suite_demand lies before BEGIN")

    dispatch = squash(body(text, "uint32_t kui_native_readahead_aux_dispatch(uint32_t event,"))
    player = "if(kui_native_readahead_aux_context.config.cdda_player)(void)kui_native_readahead_aux_context.config.cdda_player(event,arg,r,kui_native_readahead_aux_context.config.ops);"
    p = dispatch.find(player)
    check(p >= 0, "the dispatcher calls the player (its guard) with every admitted visit")
    for name in ("toy_cdda_claim(", "if(event==KUI_NATIVE_RA_WIRE_TIMER)", "toy_ahead_plain(", "suite_demand(", "quiesce(r)"):
        at = dispatch.find(name)
        check(at > p, f"the player before {name}")
    check("caseKUI_NATIVE_RA_DELIVER:suite_demand(arg,r);break;" in dispatch and
          "uint32_tresult=1u;" in dispatch and dispatch.endswith("returnresult;}"),
          "a delivery visit returns 1")
    print("PASS runs' order in the dispatcher (docs/cdda-run-spec.md 11.4)")


if __name__ == "__main__":
    main()
