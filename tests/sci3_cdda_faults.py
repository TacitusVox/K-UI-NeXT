#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deliberate faults in SCI3's CD music form (docs/cdda-sci3-port-spec.md 6.4).

Usage: sci3_cdda_faults.py <sci3.c> <output directory>
Each must make tests/run_sci3_cdda.sh fail in a check. Writes one copy of
the driver per fault and prints their names, with the spec's fault number
and the scenario it names. A fault replaces exact texts and refuses to run
when one does not occur exactly once: a fault that no longer applies is
replaced by one that plants the same mistake, never dropped.
"""
import sys
from pathlib import Path

START_ENTRY = "        s->state = START_WAIT;\n        s->position = lba;\n        s->token_used = 0;"
POLLED = "    if(!pending) s->token_polled = polled;\n    else polled = s->token_polled;"
FAILED_START = "    if(ready != KUI_SCI_STREAM_OK) {\n        select(false);\n        if(ready != KUI_SCI_STREAM_PENDING) s->state = CLOSED;\n        return ready;"
# Named by the comment above it: the Windows CE form has a copy of this call.
SLICE_CALL = (" * sets and restores the same two fields itself. */\n"
              "void kui_sci_stream_token_budget(bool bounded) {\n"
              "    struct kui_sci_stream_state *s = state_base();\n")
SLICE_API = SLICE_CALL + "    s->token_bounded = bounded;\n    s->token_budget = KUI_SCI_STREAM_TOKEN_SLICE;"
YIELD = "    if(value == 0xffu && n < remaining && kui_sci_sd_healthy()) return yield(s);"
STOP_CLEARS = ("    s->token_bounded = 0;\n"
               "    s->toy_suite_active &= (uint8_t)~(KUI_TOY_SUITE_RESUME_ACTIVE | KUI_TOY_SUITE_RESUME_FOREGROUND);")

FAULTS = [
    ("f01-position-after-token", "1: position set only after the token (SCI3's form); scenario 9",
     [(START_ENTRY, "        s->state = START_WAIT;\n        s->token_used = 0;")]),
    ("f02-polled-kept-start", "2: polled kept for a resumed start wait; scenario 8",
     [(POLLED, "    bool keep = (s->state == TOKEN_WAIT || s->state == START_WAIT) && s->position == lba;\n"
               "    if(!keep) s->token_polled = polled;\n    else polled = s->token_polled;")]),
    ("f03-start-left-selected", "3: the card left selected on a failed start; scenario 8",
     [(FAILED_START, "    if(ready != KUI_SCI_STREAM_OK) {\n        if(ready == KUI_SCI_STREAM_PENDING) select(false);\n"
                     "        if(ready != KUI_SCI_STREAM_PENDING) s->state = CLOSED;\n        return ready;")]),
    ("f04-start-command-for-reset", "4: COMMAND for RESET on an unhealthy port at a failed start; scenario 8",
     [(FAILED_START, "    if(ready != KUI_SCI_STREAM_OK) {\n        select(false);\n"
                     "        if(ready != KUI_SCI_STREAM_PENDING) s->state = CLOSED;\n"
                     "        return ready == KUI_SCI_STREAM_RESET ? KUI_SCI_STREAM_COMMAND : ready;")]),
    ("f05-open-clears-slice", "5: open clearing token_bounded; scenario 16",
     [("    kui_sci_stream_discard();\n#if KUI_SCI3_SLICE && !TOY_SLICE",
       "    kui_sci_stream_discard();\n    s->token_bounded = 0;\n#if KUI_SCI3_SLICE && !TOY_SLICE")]),
    ("f06-budget-in-lost", "6: the budget kept in `lost` (SCI3's storage); scenario 3",
     [(SLICE_API, SLICE_CALL + "    s->token_bounded = bounded;\n    *(alias_word *)(void *)s->lost = KUI_SCI_STREAM_TOKEN_SLICE;")]),
    ("f07-flag-in-wire", "7: a flag written to wire[0]; scenario 2",
     [(YIELD, "    if(value == 0xffu && n < remaining && kui_sci_sd_healthy()) {s->wire[0] = 2u; return yield(s);}")]),
    ("f08-budget-unspent", "8: the budget not spent while bounded; scenario 2",
     [("    if(s->token_bounded) s->token_budget = (uint8_t)(s->token_budget - n);\n", "")]),
    ("f09-pending-selected", "9: PENDING with the card still selected; scenario 2",
     [("static enum kui_sci_stream_result yield(struct kui_sci_stream_state *s) {\n    select(false);",
       "static enum kui_sci_stream_result yield(struct kui_sci_stream_state *s) {")]),
    ("f10-resumed-other-block", "10: a wait resumed for another block; scenario 5",
     [("    bool pending = s->state == TOKEN_WAIT && s->position == lba;",
       "    bool pending = s->state == TOKEN_WAIT;")]),
    ("f11-stop-keeps-bounded", "11: stop not clearing token_bounded; scenario 7",
     [(STOP_CLEARS, "    s->toy_suite_active &= (uint8_t)~(KUI_TOY_SUITE_RESUME_ACTIVE | KUI_TOY_SUITE_RESUME_FOREGROUND);")]),
    ("f12-stop-keeps-bits", "12: stop not clearing bits 8 and 16; scenario 7",
     [(STOP_CLEARS, "    s->token_bounded = 0;")]),
    ("f13-unbounded-bounds", "13: token_budget(false) still bounding; scenario 17",
     [(SLICE_API, SLICE_CALL + "    s->token_bounded = 1;\n    s->token_budget = KUI_SCI_STREAM_TOKEN_SLICE;\n    (void)bounded;")]),
    ("f14-stop-failed-lost", "14: stop_failed lost across visits; scenario 6",
     [("    select(false);\n    if(result == KUI_SCI_STREAM_PENDING) return result;",
       "    select(false);\n    if(result == KUI_SCI_STREAM_PENDING) {s->stop_failed = 0; return result;}")]),
    ("f15-spent-is-token", "15: a spent budget giving TOKEN for PENDING; scenario 2",
     [(YIELD, "    if(0 && value == 0xffu && n < remaining && kui_sci_sd_healthy()) return yield(s);")]),
    ("f16-programmed-selected", "16: a programmed block that ends with the card still selected; scenario 19",
     [("        unsigned tail = raw(0xffu);\n        select(false);\n        if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;\n        ++s->stats.polled;",
       "        unsigned tail = raw(0xffu);\n        if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;\n        ++s->stats.polled;")]),
    ("f17-stop-wait-unchecked", "17: no health check at a stop wait's byte; scenario 6",
     [("        if(!kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;\n        if(value == 0xffu) return KUI_SCI_STREAM_OK;",
       "        if(limit != STOP_BUSY_BYTES && !kui_sci_sd_healthy()) return KUI_SCI_STREAM_RESET;\n"
       "        if(value == 0xffu) return KUI_SCI_STREAM_OK;")]),
    ("f18-same-byte-pending", "18: limit and budget ending on the same byte give PENDING; scenario 29",
     [(YIELD, "    if(value == 0xffu && n <= remaining && n && kui_sci_sd_healthy()) return yield(s);")]),
    ("f19-polled-from-new-call", "19: a resumed token wait takes the new call's polled flag; scenario 28",
     [(POLLED, "    (void)pending;\n    s->token_polled = polled;")]),
    ("f20-stop-sliced", "20: stop leaving card work for a later visit; scenario 21",
     [("    return s->state == CLOSED ? KUI_SCI_STREAM_OK : SETTLED(s, stop_card(s));",
       "    s->token_bounded = 1u;\n    return s->state == CLOSED ? KUI_SCI_STREAM_OK : SETTLED(s, stop_card(s));")]),
    ("f21a-start-limit", "21: the start's limit one byte off; scenario 29",
     [("ready_wait(s, START_IDLE_BYTES)", "ready_wait(s, START_IDLE_BYTES + 1u)")]),
    ("f21b-stop-limit", "21: the stop's limit one byte off; scenario 29",
     [("ready_wait(s, STOP_BUSY_BYTES)", "ready_wait(s, STOP_BUSY_BYTES - 1u)")]),
    ("f21c-token-limit", "21: the token's limit one byte off; scenario 29",
     [("    uint32_t remaining = s->token_used < limit ? limit - s->token_used : 0, run = remaining, n = 0;",
       "    uint32_t remaining = s->token_used < limit + 1u ? limit + 1u - s->token_used : 0, run = remaining, n = 0;")]),
]

def main():
    source = Path(sys.argv[1]).read_text()
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    for name, what, edits in FAULTS:
        text = source
        for old, new in edits:
            if text.count(old) != 1:
                sys.exit(f"{name}: the text to change occurs {text.count(old)} times")
            text = text.replace(old, new)
        (out / f"{name}.c").write_text(text)
        print(f"{name}\t{what}")

if __name__ == "__main__":
    main()
