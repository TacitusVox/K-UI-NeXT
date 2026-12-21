#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deliberate faults against the SCI4 sketch (a host test, not a console result).

Each fault is one small change to src/experimental/sci3/sci3.c with
docs/evidence/sci4-spec/sketch.patch applied. The changed source goes through
docs/evidence/sci4-spec/host.sh. A fault is caught when the host model stops
the run, when the wire record differs from the delivered driver's, or when an
own check fails.

    python3 docs/evidence/sci4-spec/faults.py [output directory]
"""
from pathlib import Path
import subprocess
import sys

REPO = Path(__file__).resolve().parents[3]
HOST = Path(__file__).resolve().parent / "host.sh"

FAULTS = [
    ("credit-not-awaited", "the feed clocks the next byte without waiting for the channel",
     "            if(!delta) break;\n            if(delta != 1u || !--polls) return 0;",
     "            break;\n            if(delta != 1u || !--polls) return 0;"),
    ("check-ahead", "the CRC step takes the byte being clocked, which has no credit yet",
     "        if(expected != 512u) crc = crc16(crc, *bytes++);",
     "        crc = crc16(crc, *bytes++);"),
    ("last-byte-unchecked", "the last byte is left out of the check",
     "    return crc16(crc, *bytes) | UINT32_C(0x10000);",
     "    return crc | UINT32_C(0x10000);"),
    ("one-short", "the feed clocks one byte too few",
     "    uint32_t crc = 0, expected = 512u;\n    SCI_W(sci, tdr, 0xffu);",
     "    uint32_t crc = 0, expected = 511u;\n    SCI_W(sci, tdr, 0xffu);"),
    ("flag-wait-dropped", "the feed does not look at the port's flags while a byte is on the wire",
     "        if(!wait_flag(TDRE)) return 0; /* seen set again, and no error */\n", ""),
    ("order-left-set", "the bit-order request is left standing after a capture",
     "        SCI_W(sci, scmr, 0); /* the port's own order again, before any other byte */\n", ""),
    ("order-while-running", "the capture changes the bit order without stopping the port",
     "        SCI_W(sci, scr, 0);\n        SCI_W(sci, scmr, SDIR);", "        SCI_W(sci, scmr, SDIR);"),
    ("order-just-before-start", "the capture changes the bit order right before the start, with no bit interval between",
     "        SCI_W(sci, scr, 0);\n        SCI_W(sci, scmr, SDIR);\n#endif\n"
     "        DMA_W(dmac, chcr, 0);\n        DMA_W(dmac, sar, RDR_PHYSICAL);\n        DMA_W(dmac, dar, address);\n"
     "        DMA_W(dmac, tcr, 512u);\n        DMA_W(dmac, chcr, RX_CHANNEL);\n",
     "#endif\n"
     "        DMA_W(dmac, chcr, 0);\n        DMA_W(dmac, sar, RDR_PHYSICAL);\n        DMA_W(dmac, dar, address);\n"
     "        DMA_W(dmac, tcr, 512u);\n        DMA_W(dmac, chcr, RX_CHANNEL);\n"
     "#if KUI_SCI4\n        SCI_W(sci, scr, 0);\n        SCI_W(sci, scmr, SDIR);\n#endif\n"),
    ("ask-without-bit-interval", "the question starts the port again with no bit interval after the change",
     "    settle(64); /* more than one bit time at 12.5 MHz */\n    SCI_W(sci, scr, DUPLEX);\n    (void)SCI_R(sci, ssr); /* TDRE read set for the next byte */",
     "    SCI_W(sci, scr, DUPLEX);\n    (void)SCI_R(sci, ssr); /* TDRE read set for the next byte */"),
    ("capture-unasked", "the channel is used although no token has said yes",
     "    uint32_t address = programmed || !AS_SENT ? 0 : eligible(out), crc = 0;",
     "    uint32_t address = programmed ? 0 : eligible(out), crc = 0;"),
    ("any-token-is-yes", "a token in the old order is taken for a yes",
     "        if(value == TOKEN_SENT) {\n            AS_SENT = true;",
     "        if(value == TOKEN_SENT || value == WIRE_TOKEN) {\n            AS_SENT = true;"),
    ("yes-token-refused", "the token that says yes is not taken as the block's token",
     "            AS_SENT = true;\n            value = WIRE_TOKEN;", "            AS_SENT = true;"),
    ("answer-not-withdrawn", "a failed check leaves the answer standing",
     "    if(crc != sent) AS_SENT = false;\n", ""),
    ("question-left-standing", "the request made for the token is not taken back",
     "    if(asking) {\n        ask(0);", "    if(asking) {"),
    ("no-read-before-first-clear", "the feed clears TDRE without having read it since the port was started",
     "    (void)SCI_R(sci, ssr); /* TDRE, set since the port was stopped: read before the first clear */\n", ""),
    ("no-read-after-capture", "TDRE is not read again after the capture has turned the transmitter on",
     "        (void)SCI_R(sci, ssr); /* TDRE read again in the setting the next byte is sent in */\n", ""),
    ("no-read-after-ask", "TDRE is not read again after the question has turned the transmitter on",
     "    SCI_W(sci, scr, DUPLEX);\n    (void)SCI_R(sci, ssr); /* TDRE read set for the next byte */",
     "    SCI_W(sci, scr, DUPLEX);"),
    ("ask-on-faulted-port", "a faulted port is turned on again by the question",
     "    if(port.fault) return;\n    struct sci_registers *sci = sci_base();\n    SCI_W(sci, scr, 0);\n    SCI_W(sci, scmr, bits);",
     "    struct sci_registers *sci = sci_base();\n    SCI_W(sci, scr, 0);\n    SCI_W(sci, scmr, bits);"),
    ("ask-leaves-port-off", "the question does not start the port again",
     "    settle(64); /* more than one bit time at 12.5 MHz */\n    SCI_W(sci, scr, DUPLEX);\n", "    settle(64); /* more than one bit time at 12.5 MHz */\n"),
]


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else REPO / "build" / "sci4-sketch-faults"
    out.mkdir(parents=True, exist_ok=True)
    source = (REPO / "src/experimental/sci3/sci3.c").read_text()
    caught = 0
    for name, what, old, new in FAULTS:
        if source.count(old) != 1:
            print(f"NOT APPLIED  {name}: the sketch's text was found {source.count(old)} times")
            continue
        changed = out / f"{name}.c"
        changed.write_text(source.replace(old, new))
        run = subprocess.run([str(HOST), str(out / name), str(changed)], capture_output=True, text=True)
        lines = (run.stdout + run.stderr).splitlines()
        unbuilt = [line for line in lines if "error:" in line]
        stopped = [line for line in lines if line.startswith("STOP")]
        differs = [line for line in lines if line.startswith("delivered driver against") and ": 0 differing" not in line]
        failed = [line for line in lines if line.startswith("FAIL")]
        if unbuilt:
            verdict = "UNBUILT"
        elif stopped or differs or failed:
            verdict = "caught"
            caught += 1
        else:
            verdict = "MISSED"
        print(f"{verdict:8} {name:28} {what}\n         "
              f"{len(stopped)} runs stopped by the model, {len(differs)} wire records differ, "
              f"{len(failed)} builds fail their own checks")
    print(f"{caught} of {len(FAULTS)} deliberate faults caught by a check")
    return 0 if caught == len(FAULTS) else 1


if __name__ == "__main__":
    sys.exit(main())
