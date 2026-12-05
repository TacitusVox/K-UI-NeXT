#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The launch record's CLEAR line (docs/cdda-leftover-memory-clear.md).

src/core/toy_survey.c is compiled on the host with and without
KUI_STAGE_LEFTOVER_CLEAR. With it, a record carries
`CLEAR <begin> <end> VB <n>` after its SESSION line when the stage cleared
and the line fits whole; tools/toy_survey.py reads it back. The longest
title that still leaves room and the next one are both written: the first
ends its CLEAR line in the sector's last character before the line feed,
the second goes without the line and reads as an ordinary record. A record
with nothing cleared, and every record built without the switch, are the
bytes the reader wrote before."""
import os
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import toy_survey

DRIVER = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/toy_survey.h"
/* usage: driver TITLE_BYTES CLEAR_END VB LONG -> the slot 7 launch sector;
 * LONG 1 gives every other text field its longest form and counts 999. */
int main(int argc,char **argv) {
    static const char text[]="KANON TITLE LETTERS FOR THE SURVEY RECORD TEST, AND MORE OF THEM";
    if(argc!=5)return 2;
    struct kui_toy_survey_file file;
    for(unsigned i=0;i<sizeof(file.id);i++)file.id[i]=(uint8_t)(0x31u+i*7u);
    file.slots=100u;
    struct kui_toy_survey_launch l;memset(&l,0,sizeof(l));
    l.build="0123456789ab";l.product="T20105M";l.product_bytes=7u;
    l.title=text;l.title_bytes=(uint32_t)strtoul(argv[1],0,0);
    l.bootfile="1ST_READ.BIN";l.bootfile_bytes=12u;l.region="J";l.region_bytes=1u;
    l.ip_crc32=0x1234abcdu;l.gdi_crc32=0x55aa55aau;l.boot_crc32=0x0badf00du;l.boot_bytes=838372u;
    l.exec_crc32=0x0badf00du;l.exec_bytes=838372u;l.reader=2u;l.transport=1u;l.flags=0x10u;l.source=1u;
    l.tracks=24u;l.raw=2u;l.cooked=1u;l.audio=21u;l.audio_high=20u;l.audio_mapped=20u;l.extents=3u;
    l.session_lba=45000u;l.boot_lba=45150u;
    if(argv[4][0]=='1') {
        l.build="0123456789abcdef";l.product=l.bootfile=l.region=text;
        l.product_bytes=l.bootfile_bytes=16u;l.region_bytes=8u;
        l.tracks=l.raw=l.cooked=l.audio=l.audio_high=l.audio_mapped=l.other=l.extents=999u;
    }
#if KUI_STAGE_LEFTOVER_CLEAR
    l.clear_begin=0x8c0dcae4u;l.clear_end=(uint32_t)strtoul(argv[2],0,0);l.clear_vb=(uint32_t)strtoul(argv[3],0,0);
#endif
    uint8_t out[512];kui_toy_survey_launch_sector(&file,7u,&l,out);
    return fwrite(out,1,sizeof(out),stdout)==sizeof(out)?0:1;
}
'''

FILE_ID = bytes(0x31 + i * 7 for i in range(16))


def main():
    with tempfile.TemporaryDirectory(prefix="kui-survey-clear-") as scratch:
        base = Path(scratch)
        source = base / "driver.c"
        source.write_text(DRIVER)
        compiler = [*shlex.split(os.environ.get("HOST_CC", "cc")), "-std=c11", "-O1", "-Wall", "-Wextra",
                    "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-ffunction-sections", "-Wl,--gc-sections", "-I" + str(ROOT / "include")]
        shared = [str(ROOT / "src/core/toy_survey.c"), str(ROOT / "src/core/retail_image.c"),
                  str(ROOT / "src/core/hash.c"), str(ROOT / "src/core/data.c")]
        on, off = base / "on", base / "off"
        subprocess.run([*compiler, "-DKUI_STAGE_LEFTOVER_CLEAR=1", str(source), *shared, "-o", str(on)], check=True)
        subprocess.run([*compiler, str(source), *shared, "-o", str(off)], check=True)
        environment = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0"}

        def sector(binary, title, end, vb, long=0):
            data = subprocess.run([str(binary), str(title), str(end), str(vb), str(long)], check=True, env=environment,
                                  stdout=subprocess.PIPE).stdout
            assert len(data) == 512 and data[-1:] == b"\n", data
            return data

        def ordinary(record):
            assert "damaged" not in record and "clear_vb" not in record, record
            assert record["product"] == "T20105M" and record["session_lba"] == 45000, record

        # A record with the line, read back with every other field as before.
        data = sector(on, 5, 0x8CE00000, 9)
        record = toy_survey.parse_launch(FILE_ID, 7, data)
        assert b"\nBOOTLBA" not in data and b"\nCLEAR 8C0DCAE4 8CE00000 VB 09\n" in data, data
        assert data.index(b"CLEAR ") == data.index(b" BOOTLBA ") + len(b" BOOTLBA 0000B05E\n"), data
        assert record.pop("clear_begin") == 0x8C0DCAE4 and record.pop("clear_end") == 0x8CE00000, record
        assert record.pop("clear_vb") == 9, record
        assert record == toy_survey.parse_launch(FILE_ID, 7, sector(off, 5, 0, 0)), record
        listed = toy_survey.listing("STREAM.TXT", {"id": FILE_ID.hex().upper(), "slots": 100, "entries": [{"slot": 7, "state": "launched, no report saved",
                                                                "launch": toy_survey.parse_launch(FILE_ID, 7, data)}]})
        assert "; cleared 8C0DCAE4-8CE00000 in 9 VB" in "\n".join(listed), listed
        print("PASS a record with CLEAR reads back: 8C0DCAE4-8CE00000 in 9 VB")
        # More than 255 vertical blanks read as FF.
        assert b"\nCLEAR 8C0DCAE4 8CE00000 VB FF\n" in sector(on, 5, 0x8CE00000, 0x1234)
        print("PASS a clear of more than 255 VB is written as FF")
        # Nothing cleared: no line, the bytes of a reader without the switch.
        for title in (0, 5, 56):
            assert sector(on, title, 0, 3) == sector(off, title, 0x8CE00000, 3), title
        ordinary(toy_survey.parse_launch(FILE_ID, 7, sector(on, 5, 0, 3)))
        print("PASS without a clear, and without the switch, the record is the bytes written before")
        # Every other field at its longest: the longest title with room for the line, and the next one.
        fits = [title for title in range(57) if b"\nCLEAR " in sector(on, title, 0x8CE00000, 9, 1)]
        assert fits == list(range(len(fits))) and 0 < len(fits) < 57, fits
        last, first_without = sector(on, fits[-1], 0x8CE00000, 9, 1), sector(on, len(fits), 0x8CE00000, 9, 1)
        assert last.endswith(b" VB 09\n\n") and last.rstrip(b"\n").endswith(b"VB 09"), last[-40:]
        assert toy_survey.parse_launch(FILE_ID, 7, last)["clear_vb"] == 9
        assert first_without == sector(off, len(fits), 0, 0, 1), first_without[-40:]
        record = toy_survey.parse_launch(FILE_ID, 7, first_without)
        assert "damaged" not in record and "clear_vb" not in record and record["extents"] == 999, record
        assert sector(on, 56, 0x8CE00000, 9, 1) == sector(off, 56, 0, 0, 1)
        print("PASS titles up to %d bytes keep the line, ending at the sector's last character; "
              "%d bytes go without it" % (fits[-1], len(fits)))


if __name__ == "__main__":
    main()
