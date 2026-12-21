#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Validate retail low resident, high staging/relay, embedded bytes and stacks."""
import argparse
import json
from pathlib import Path
import struct

from check_loader_layout import EH,SH,SYM,inspect_elf, padded, region
import check_retail_stack
import retail_package as layout

FORBIDDEN_PREFIXES = (
    "_kos_", "_arch_", "_thd_", "_fs_", "_mutex_", "_sem_", "_sd_",
    "_timer_", "_irq_", "_maple_", "_pvr_", "_snd_", "_dcload_", "___cxa_",
)
FORBIDDEN_SYMBOLS = {
    "_malloc", "_calloc", "_realloc", "_free", "_printf", "_snprintf",
    "_fprintf", "_puts", "_f_open", "_f_read", "_f_write", "_f_lseek",
    "_f_mount", "_f_close", "_kui_loader_sd_init", "_native_begin",
    "_native_ticks", "_native_end",  # standalone probe's timer-owning bus
}
# These initialize before game execution, using the high stage's separate
# 64 KiB stack. All remaining retained C functions are conservatively summed,
# even though most cannot appear together on a real call chain. No recursion
# is part of the supported resident graph. Assembly frames/dispatch allowance
# is counted separately; the guard and top alignment gap are unavailable.
INIT_ONLY = {
    "kui_retail_resident_init", "kui_retail_manifest_decode",
    "kui_retail_image_init", "kui_retail_gd_init", "kui_retail_gd_init_validated", "kui_retail_sd_init",
    "kui_loader_sd_init_bus", "capacity",
    "kui_retail_sd_adopt",  # Called only by resident_init on the high stage stack.
    "kui_retail_storage_adopt",  # Rebinds the prepared transport before game entry.
}
ASSEMBLY_STACK_BYTES = 256
STACK_GUARD_BYTES = 16
STACK_ALIGNMENT_GAP = 32
TRANSPORTS = ("scif", "sci", "ide")
# The background SCI reader's resident (manifest reader 1).
ASYNC = "scia"
RESIDENTS = TRANSPORTS + (ASYNC,)
CE_VMU_RUNTIME_STACK_BOTTOM=0x8c00dc00
# The WinCE data probe's test reader (include/kui/wce_probe.h).
CE_PROBE_STACK_BOTTOM=0x8c00ddc0
# The generic module's read-ahead reader (KUI_RETAIL_CE_READAHEAD): 1 KiB stack.
CE_READAHEAD_STACK_BOTTOM=0x8c00dc00
# A CD music module's background reader with more data than d800
# (KUI_ARMADA_CE_STREAM_SMALL_STACK): 1 KiB stack, code still below d800.
CE_CDDA_SMALL_STACK_BOTTOM=0x8c00dc00
CDDA_SMALL_STACK_MARKER='__kui_ce_cdda_small_stack_resident'
# SCI3 (src/experimental/sci3/sci3.c) in the ordinary SCI resident, and its
# speed step SCI4 (docs/sci3-spec.md 13.2, docs/sci4-off-spec.md 8.3).
SCI3_MARKER='__kui_sci3_resident'
SCI4_MARKER='__kui_sci4_resident'
SCI4_CAPTURE='_capture'
SCI4_CAPTURE_MAX_BYTES=1024
SCI_RECEIVE_SOURCE=0x1fe00014
UNCACHED_ALIAS=0xa0000000
SAVE_RETURN_ADDRESS=0x4f22 # sts.l pr,@-r15


def local_function(data,name,base,payload):
    """The bytes of the one function symbol called name, which may be local."""
    h=EH.unpack(region(data,0,EH.size,'ELF header'))
    sections=[SH.unpack(region(data,h[6]+i*SH.size,SH.size,'ELF section')) for i in range(h[12])]
    tables=[s for s in sections if s[1]==2]
    if len(tables)!=1:raise ValueError('Requires one static symbol table')
    table=tables[0];strings=sections[table[6]]
    names=region(data,strings[4],strings[5],'symbol strings');found=[]
    for at in range(table[4],table[4]+table[5],SYM.size):
        start,value,size,info,_,index=SYM.unpack(region(data,at,SYM.size,'symbol'))
        if not start:continue
        end=names.find(b'\0',start)
        if not 0<=start<len(names) or end<0:raise ValueError('Invalid symbol name')
        if names[start:end].decode('ascii')==name and info&15==2:found.append((value,size))
    if len(found)!=1:raise ValueError(f'Requires exactly one function {name}')
    value,size=found[0]
    if value%2 or not base<=value<value+size<=base+len(payload):raise ValueError(f'{name} is outside the reader')
    return payload[value-base:value-base+size]


def check_sci4_capture(data,resident,base):
    """SCI4's unpaced capture takes the block's check between two clocks, from
    words the channel has counted. The one function that does it holds the
    channel's source (the receive register) and the uncached alias its reads
    go through, and calls nothing: it never saves its return address."""
    symbols=resident['symbols']
    if '__kui_native_vmu_sci_rx_paced_bus' in symbols or '__kui_sci4_credit_max_polls' in symbols:
        raise ValueError('The ordinary SCI resident carries the paced capture')
    body=local_function(data,SCI4_CAPTURE,base,resident['payload'])
    if not 0<len(body)<=SCI4_CAPTURE_MAX_BYTES:
        raise ValueError('SCI4 capture is not one bounded function')
    words={struct.unpack_from('<H',body,at)[0] for at in range(0,len(body)-1,2)}
    literals={struct.unpack_from('<I',body,at)[0] for at in range(0,len(body)-3,2)}
    if not {SCI_RECEIVE_SOURCE,UNCACHED_ALIAS}<=literals:
        raise ValueError('SCI4 capture lacks its receive source or its uncached alias')
    if SAVE_RETURN_ADDRESS in words:
        raise ValueError('SCI4 capture makes a call between two clocks')
    return {'function':SCI4_CAPTURE,'bytes':len(body),'leaf':True}


def exact_profile_marker(data,name):
    """Read an optional exact ABS-one source profile without widening bounds."""
    h=EH.unpack(region(data,0,EH.size,'profile ELF header'))
    if h[11]!=SH.size or not h[12]:raise ValueError('Invalid profile ELF section table')
    sections=[SH.unpack(region(data,h[6]+i*SH.size,SH.size,'profile ELF section')) for i in range(h[12])]
    tables=[s for s in sections if s[1]==2]
    if len(tables)!=1:raise ValueError('Profile requires one static symbol table')
    table=tables[0]
    if table[9]!=SYM.size or table[5]%SYM.size or not 0<=table[6]<len(sections):
        raise ValueError('Invalid profile symbol table')
    strings=sections[table[6]]
    if strings[1]!=3:raise ValueError('Invalid profile symbol strings')
    names=region(data,strings[4],strings[5],'profile symbol strings');found=[]
    for at in range(table[4],table[4]+table[5],SYM.size):
        start,value,size,info,_,index=SYM.unpack(region(data,at,SYM.size,'profile symbol'))
        if not start:continue
        end=names.find(b'\0',start)
        if not 0<=start<len(names) or end<0:raise ValueError('Invalid profile symbol name')
        if names[start:end].decode('ascii')==name:found.append((value,size,info&15,index))
    if found and found!=[(1,0,0,0xfff1)]:raise ValueError('Runtime source profile marker must be one untyped ABS-one: '+name)
    return bool(found)


def resident_limit(transport, ce=False, low=False, runtime=False, probe=False, readahead=False,
                   small_stack=False):
    if runtime and ce and transport==ASYNC:return CE_VMU_RUNTIME_STACK_BOTTOM
    if probe and ce and transport==ASYNC:return CE_PROBE_STACK_BOTTOM
    if readahead and ce and transport==ASYNC:return CE_READAHEAD_STACK_BOTTOM
    if small_stack and ce and transport==ASYNC:return CE_CDDA_SMALL_STACK_BOTTOM
    if ce and transport == "sci":
        return layout.CE_RESIDENT_LIMIT
    if ce and transport == ASYNC:
        return layout.CE_ASYNC_RESIDENT_LIMIT
    if low:
        return layout.LOW_ASYNC_RESIDENT_LIMIT if transport == ASYNC else layout.LOW_RESIDENT_LIMIT
    return layout.ASYNC_RESIDENT_LIMIT if transport == ASYNC else layout.RESIDENT_LIMIT


def stack_bottom(transport, ce=False, low=False, runtime=False, probe=False, readahead=False,
                 small_stack=False):
    return resident_limit(transport, ce, low, runtime, probe, readahead, small_stack)


def stack_top(transport, ce=False, low=False):
    """The Windows CE package's SCI readers have their own, larger stacks."""
    if ce and transport == "sci":
        return layout.CE_HOOK_STACK
    if ce and transport == ASYNC:
        return layout.CE_ASYNC_HOOK_STACK
    return layout.LOW_HOOK_STACK if low else layout.HOOK_STACK


def check_async_stack(directory, ce=False, low=False, runtime=False, probe=False, readahead=False,
                      small_stack=False):
    available = (stack_top(ASYNC, ce, low) - stack_bottom(ASYNC, ce, low, runtime, probe, readahead,
                                                          small_stack) -
                 STACK_GUARD_BYTES - STACK_ALIGNMENT_GAP)
    result = check_retail_stack.check(Path(directory), available, ce)
    return {"worst_bytes": result["worst_bytes"], "available_bytes": available,
            "margin": result["margin"], "call_graph": True}


def code_symbol(image, name, base):
    value = image["symbols"].get(name, 0)
    if value % 2 or not base <= value < base + len(image["payload"]):
        raise ValueError(f"Missing retail executable symbol: {name}")
    return value


def check_bss(image, base, prefix):
    symbols = image["symbols"]
    start = symbols.get(prefix + "_bss_begin", 0)
    end = symbols.get(prefix + "_bss_end", 0)
    binary_end = symbols.get(prefix + "_binary_end", 0)
    file_end = base + len(image["payload"])
    if (start % 4 or end % 4 or start < file_end or start > end or
            end != image["memory_end"] or not file_end <= binary_end <= file_end + 3 or
            binary_end > start):
        raise ValueError(f"Invalid {prefix} BSS bounds")


def check_stack_usage(directory, symbols, transport="scif", ce=False, low=False):
    # LTO may rename clones differently in .su and ELF, and distinct local
    # functions can share a name. Count every emitted row, including init,
    # instead of filtering by symbols or collapsing names. Only these final
    # reports describe the linked SCI code; pre-LTO reports are not a fallback.
    lto = transport == "sci"
    reports = list((Path(directory) / "lto").glob("*.ltrans*.su")) if lto else list(Path(directory).rglob("*.su"))
    if not reports:
        raise ValueError("Missing compiler stack-usage reports")
    frames = {}
    emitted_frames = []
    for report in reports:
        for line in report.read_text().splitlines():
            fields = line.split("\t")
            if len(fields) != 3:
                raise ValueError(f"Malformed stack-usage report: {report.name}")
            name = fields[0].rsplit(":", 1)[-1]
            if not lto and ("_" + name not in symbols or name in INIT_ONLY):
                continue
            if fields[2] != "static":
                raise ValueError(f"Unbounded/dynamic resident stack frame: {name}")
            frame = int(fields[1])
            if frame < 0:
                raise ValueError(f"Invalid resident stack frame: {name}")
            frames[name] = max(frames.get(name, 0), frame)
            emitted_frames.append(frame)
    # SCI3 has no old engine: its run reader is part of the image reader. The
    # frame asked for in its place is its claim, which the link always keeps.
    # symbols may be a set of names (tools/report_retail_sizes.py); the gate
    # has checked the marker's exact form before it gets here.
    sci3 = transport == "sci" and SCI3_MARKER in symbols
    for name in ("kui_retail_resident_dispatch", "kui_retail_gd_dispatch",
                 "kui_retail_image_read",
                 "kui_ata_read_run" if transport == "ide" else
                 "kui_sci_sd_acquire" if sci3 else "kui_loader_sd_stream_next"):
        if name not in frames or "_" + name not in symbols:
            raise ValueError(f"Missing runtime stack-usage frame: {name}")
    available = (stack_top(transport, ce, low) - stack_bottom(transport, ce, low) -
                 STACK_GUARD_BYTES - STACK_ALIGNMENT_GAP)
    maximum = sum(emitted_frames if lto else frames.values()) + ASSEMBLY_STACK_BYTES
    if maximum > available:
        raise ValueError(f"Resident conservative stack sum {maximum} exceeds {available}")
    return {"conservative_bytes": maximum, "available_bytes": available,
            "assembly_allowance": ASSEMBLY_STACK_BYTES,
            "retained_c_frames": len(emitted_frames) if lto else len(frames)}


def inspect_entry(directory):
    return inspect_elf((Path(directory) / "entry.elf").read_bytes(),
                       layout.EXEC_ADDRESS,
                       layout.EXEC_ADDRESS + layout.STAGE_BLOB_OFFSET + layout.STAGE_MAX_BYTES)


def entry_placement(entry, ce=False):
    header = region(entry["payload"], layout.HEADER_OFFSET, layout.HEADER_BYTES, "header")
    try:
        return layout.resident_layout(header, ce)
    except ValueError as error:
        raise ValueError("Retail relocation header mismatch") from error


def check_directory(directory, ce=False):
    """ce: the Windows CE probe package, whose stage is linked higher."""
    directory = Path(directory)
    stage_address = layout.stage_address(ce)
    entry = inspect_entry(directory)
    placement = entry_placement(entry, ce)
    low, resident_address = placement["low"], placement["address"]
    stage_data=(directory/'stage.elf').read_bytes()
    runtime=exact_profile_marker(stage_data,'__kui_maple_write_runtime_stage')
    if runtime and (not ce or low):raise ValueError('Writable VMU runtime requires the exact CE placement')
    probe=exact_profile_marker(stage_data,'__kui_wce_probe_stage')
    if probe and (not ce or low or runtime):raise ValueError('The WinCE data probe requires the ordinary CE placement')
    readahead=exact_profile_marker(stage_data,'__kui_ce_readahead_stage')
    if readahead and (not ce or low or runtime or probe):raise ValueError('WinCE read-ahead requires the ordinary CE placement')
    # The CD music small-stack reader has no stage profile: the stage keeps
    # d800 as the bound of the image it installs, and the reader's own marker
    # selects its stack (retail_resident_ce_async_small_stack.ld).
    small_stack=exact_profile_marker((directory/'resident-scia.elf').read_bytes(),CDDA_SMALL_STACK_MARKER)
    if small_stack and (not ce or low or runtime or probe or readahead):
        raise ValueError('The CD music small-stack reader requires the ordinary CE placement')
    images = {
        "stage": inspect_elf(stage_data,
                             stage_address, layout.STAGE_MEMORY_END),
        "entry": entry,
    }
    for transport in RESIDENTS:
        name = "resident-" + transport
        data=(directory / (name + ".elf")).read_bytes()
        marker=exact_profile_marker(data,'__kui_maple_write_runtime_resident')
        if marker!=(runtime and transport==ASYNC):raise ValueError('Mixed writable runtime stage/resident profiles')
        if exact_profile_marker(data,'__kui_wce_probe_resident')!=(probe and transport==ASYNC):
            raise ValueError('Mixed WinCE data probe stage/resident profiles')
        if exact_profile_marker(data,'__kui_ce_readahead_resident')!=(readahead and transport==ASYNC):
            raise ValueError('Mixed WinCE read-ahead stage/resident profiles')
        if exact_profile_marker(data,CDDA_SMALL_STACK_MARKER)!=(small_stack and transport==ASYNC):
            raise ValueError('The CD music small-stack profile belongs to the background reader only')
        images[name] = inspect_elf(data,resident_address,
                                   resident_limit(transport,ce,low,runtime,probe,readahead,small_stack))
        if marker and images[name]['symbols'].get('__retail_resident_binary_end',0)>layout.CE_ASYNC_RESIDENT_LIMIT:
            raise ValueError('Runtime resident executable bytes leave the original service code range')
        if (small_stack and transport==ASYNC and
                images[name]['symbols'].get('__retail_resident_binary_end',0)>layout.CE_ASYNC_RESIDENT_LIMIT):
            raise ValueError('CD music small-stack reader code leaves the stream controller bounds')
    for name, image in images.items():
        forbidden = [s for s in image["symbols"] if
                     s.startswith(FORBIDDEN_PREFIXES) or s in FORBIDDEN_SYMBOLS]
        if forbidden:
            raise ValueError(f"Forbidden runtime/device symbol in {name}: {forbidden[0]}")
    stage, entry = images["stage"], images["entry"]
    if padded((directory / "stage.bin").read_bytes()) != padded(stage["payload"]):
        raise ValueError("stage.bin differs from linked ELF bytes")
    check_bss(stage, stage_address, "__retail_stage")
    ss, es = stage["symbols"], entry["symbols"]
    stacks = {}
    drivers = {}  # residents that carry SCI3, and what was read of SCI4's capture
    for transport in RESIDENTS:
        name = "resident-" + transport
        resident = images[name]
        low_blob = padded((directory / (name + ".bin")).read_bytes())
        if low_blob != padded(resident["payload"]):
            raise ValueError(f"{name}.bin differs from linked ELF bytes")
        check_bss(resident, resident_address, "__retail_resident")
        required = ["_kui_retail_resident_init", "_kui_retail_resident_hook",
                    "_kui_retail_resident_dispatch", "_kui_retail_gd_dispatch"]
        if transport == ASYNC and ce:
            # Windows CE's: reached through CE's handler table (its entry and
            # handler), and its PIO stream reads through the reader.
            required += ["_kui_retail_async_irq", "_kui_retail_ce_isr", "_kui_retail_ce_irq",
                         "_kui_retail_async_read_part"]
        elif transport == ASYNC:
            # Its SCI bus claim is inlined into the reader: the interrupt
            # entry, vectors and handler identify this resident instead.
            required += ["_kui_retail_async_irq", "_kui_retail_irq_entry",
                         "_kui_retail_vector_forward", "_kui_retail_vector_interrupt",
                         "_kui_retail_release_100", "_kui_retail_release_400",
                         "_kui_retail_release_600", "_kui_retail_rehook"]
        else:
            required += ["_kui_retail_image_read"]
        if transport == ASYNC:
            pass
        elif transport == "ide":
            required += ["_kui_ata_read_run", "_kui_ata_read_stop"]
        else:
            data = (directory / (name + ".elf")).read_bytes()
            sci3 = exact_profile_marker(data, SCI3_MARKER)
            sci4 = exact_profile_marker(data, SCI4_MARKER)
            if (sci3 or sci4) and (transport != "sci" or ce):
                raise ValueError("SCI3 belongs to the ordinary SCI resident only")
            if sci4 and not sci3:
                raise ValueError("SCI4 is SCI3 with its speed step")
            if sci3:
                if "_kui_loader_sd_stream_next" in resident["symbols"]:
                    raise ValueError("An SCI3 reader carries the old engine's entry")
                drivers[transport] = {"sci4_capture": check_sci4_capture(data, resident, resident_address)} if sci4 else {}
            else:
                required += ["_kui_loader_sd_stream_next"]
            prefix = "_kui_retail_sd_" if transport == "scif" else "_kui_sci_sd_"
            required += [prefix + "acquire", prefix + "release"]
        for symbol in required:
            code_symbol(resident, symbol, resident_address)
        rs = resident["symbols"]
        if (rs.get("__retail_hook_stack") != stack_top(transport, ce, low) or
                rs.get("__retail_hook_stack_bottom") != stack_bottom(transport, ce, low, runtime, probe, readahead,
                                                                     small_stack)):
            raise ValueError(f"{name} hook stack is outside its resident reservation")
        for symbol in ("_kui_retail_hook_active", "_kui_retail_hook_fault"):
            if not resident_address <= rs.get(symbol, 0) < resident["memory_end"]:
                raise ValueError(f"Missing resident-owned hook guard: {symbol}")
        blob = "__retail_resident_" + transport + "_blob_"
        begin, end = ss.get(blob + "start", 0), ss.get(blob + "end", 0)
        if (begin % 4 or begin < stage_address or end - begin != len(low_blob) or
                region(stage["payload"], begin - stage_address,
                       len(low_blob), "embedded low resident") != low_blob):
            raise ValueError(f"Stage contains a different/invalid low resident: {transport}")
        if transport == ASYNC and ce:
            # No vectors: its receive areas need only cache-line alignment.
            region_symbol = rs.get("_kui_retail_async_region", 0)
            if region_symbol % 32 or not (resident_address <= region_symbol and
                                          region_symbol + 0x440 <= resident["memory_end"]):
                raise ValueError("Background reader's region is misplaced")
            stacks[transport] = check_async_stack(directory / transport, ce, low, runtime, probe, readahead,
                                                  small_stack)
        elif transport == ASYNC:
            region_symbol = rs.get("_kui_retail_async_region", 0)
            if region_symbol % 32 or not (resident_address + 0x100 <= region_symbol and
                                          region_symbol + 0x760 <= resident["memory_end"]):
                raise ValueError("Background reader's vector region is misplaced")
            stacks[transport] = check_async_stack(directory / transport, low=low)
        else:
            stacks[transport] = check_stack_usage(directory / transport, rs, transport, ce, low)

    for name in ("_kui_retail_stage_main", "_kui_retail_stage_relay",
                 "_kui_retail_bootstrap_enter", "_kui_retail_game_resume"):
        code_symbol(stage, name, stage_address)
    begin, end = ss.get("__retail_trampoline_start", 0), ss.get("__retail_trampoline_end", 0)
    if begin % 4 or end - begin != layout.TRAMPOLINE_BYTES:
        raise ValueError("Invalid bounded executable-entry trampoline")
    trampoline = region(stage["payload"], begin - stage_address,
                        layout.TRAMPOLINE_BYTES, "entry trampoline")
    # The assembly relay saves CPU state before entering the C relay body.
    relay = ss["_kui_retail_game_resume"] | 0x20000000
    if struct.pack("<I", relay) not in trampoline:
        raise ValueError("Trampoline does not target the uncached high-stage relay")

    high_blob = padded((directory / "stage.bin").read_bytes())
    if not 4 <= len(high_blob) <= layout.STAGE_MAX_BYTES:
        raise ValueError("Temporary stage exceeds its relocation bound")
    base = layout.EXEC_ADDRESS
    if (es.get("__retail_map") != base + layout.MAP_OFFSET or
            es.get("__retail_stage_blob_start") != base + layout.STAGE_BLOB_OFFSET or
            es.get("__retail_stage_blob_end") != base + len(entry["payload"]) or
            entry["payload"][layout.STAGE_BLOB_OFFSET:] != high_blob or
            entry["memory_end"] != base + len(entry["payload"])):
        raise ValueError("Invalid packed retail stage/manifest layout")
    if any(region(entry["payload"], layout.MAP_OFFSET, layout.MAP_BYTES, "manifest")):
        raise ValueError("Packaged retail manifest must be blank")
    if (region(entry["payload"], layout.HEADER_OFFSET, layout.HEADER_BYTES, "header") !=
            layout.relocation_header(len(high_blob), ce, low)):
        raise ValueError("Retail relocation header mismatch")
    result = {name: {"payload_bytes": len(image["payload"]),
                     "memory_end": f"0x{image['memory_end']:08x}",
                     "unresolved_symbols": 0} for name, image in images.items()}
    result["resident_stacks"] = stacks
    if drivers:result['sci3']=drivers
    if runtime:result['write_runtime_profile']=True
    if probe:result['wce_probe']=True
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", nargs="?", type=Path,
                        default=Path(__file__).resolve().parents[1] / "build/retail")
    parser.add_argument("--ce", action="store_true",
                        help="Check the Windows CE probe package's higher stage")
    args = parser.parse_args()
    try:
        print(json.dumps(check_directory(args.directory, args.ce), sort_keys=True))
    except (ValueError, OSError, UnicodeError, struct.error) as error:
        raise SystemExit(f"Retail loader layout check failed: {error}") from error


if __name__ == "__main__":
    main()
