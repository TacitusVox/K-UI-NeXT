#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Link a self-contained SH-4 preview decoder, with a digest for the GUI."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess as sp


def command(*args):
    sp.run(args, check=True)


def pack_pages(build, source):
    # The on-card directory binds each release to one URL, prefix digest
    # and decoder page. Keep packet tables out of the executable entirely.
    writer = build / "pack-pages"
    command("cc", "-std=c11", "-O1", "-I", source, "tools/pack_avc_pages.c", "-o", writer)
    raw = sp.check_output([writer.resolve()])
    from index_avc_packets import CATALOG as entries, route_table, source_url
    if (source/"avc_routes.h").read_text() != route_table(entries):
        raise ValueError("stale AVC release mappings")
    directory, data = bytearray(), bytearray()
    pos = 0
    largest = 0
    for entry in entries:
        size, = struct.unpack_from("<I", raw, pos)
        pos += 4
        block = raw[pos:pos+size]
        pos += size
        if len(block) != size or not block.endswith(source_url(entry).encode("ascii") + bytes(1)):
            raise ValueError("stale AVC table for " + entry["key"])
        directory += struct.pack("<II", len(data), size) + hashlib.sha256(block).digest()
        data += block
        largest = max(largest, size)
    if pos != len(raw) or not 0 < len(entries) <= 255:
        raise ValueError("AVC sources and packet tables disagree")
    return bytes(directory), bytes(data), largest


def link(build, libs):
    source = Path("src/preview_avc")
    build.mkdir(parents=True, exist_ok=True)
    objs = []
    for unit in ('module', 'decode'):
        obj = build / (unit + '.o')
        command('kos-cc', '-g0', '-Os', '-fno-builtin' if unit=='module' else '-fno-strict-aliasing',
                '-Wall', '-DKUI_AVC_PAGED=1', '-std=gnu11', '-I'+str(libs/'sh4'), '-I'+str(libs/'ffmpeg-7.1.4'),
                '-c', source / (unit+'.c'), '-o', obj)
        objs.append(obj)

    def at(base):
        elf = build / f'link-{base:x}.elf'
        binary = elf.with_suffix('.bin')
        command('sh-elf-gcc','-ml','-m4-single','-nostdlib',
                f'-Wl,-T,src/preview_avc/module.ld,--gc-sections,--defsym,base={base},--no-warn-rwx-segments',
                '-o',elf,*objs, libs/'sh4/libavcodec/libavcodec.a', libs/'sh4/libavutil/libavutil.a',
                '-Wl,--start-group','-lm','-lc','-lgcc','-Wl,--end-group')
        syms = {line.split()[-1]:int(line.split()[0],16) for line in
                sp.check_output(['sh-elf-nm',elf],text=True).splitlines() if len(line.split())==3}
        command('sh-elf-objcopy','-O','binary',elf,binary)
        data = binary.read_bytes()
        assert syms['_kui_avc_run']==base and len(data)==syms['end_data']-base
        return data, syms['end_module']-base

    # Only aligned absolute addresses may vary. Verify relocation against a
    # third link with a non-zero low half, including all the constant tables.
    a, mem = at(0x10000000)
    b, mem2 = at(0x20000000)
    c, mem3 = at(0x8c814560)
    assert mem==mem2==mem3 and len(a)==len(b)==len(c) and len(a)%4==0
    rel = []
    data = bytearray(a)
    for i in range(0,len(a),4):
        x,y,z = (struct.unpack_from('<I',t,i)[0] for t in (a,b,c))
        if x==y==z:
            continue
        if y-x!=0x10000000 or z-x!=0x7c814560 or not 0<=x-0x10000000<=mem:
            raise ValueError(f'unsupported relocation {i:x}: {x:x}, {y:x}, {z:x}')
        rel.append(i)
        struct.pack_into('<I',data,i,x-0x10000000)
    header = struct.pack('<4I',0x3141564b,len(data),mem,len(rel))
    blob = header + data + struct.pack(f'<{len(rel)}I',*rel)
    directory, pages, largest = pack_pages(build, source)
    package = blob + directory + pages
    pins = verified_header(package, directory, pages, largest)
    print(f'AVC module {len(blob)} bytes, {len(rel)} relocations, {mem} resident bytes')
    print(f'{len(directory)//40} pages, largest {largest}, directory {len(directory)}, total {len(package)}')
    print('SHA-256', hashlib.sha256(package).hexdigest())
    (build/'preview.kav').write_bytes(package)
    (build/'avc_verified.h').write_text(pins)


def verified_header(package, directory, pages, largest, gui=None):
    """Use the same memory checks and digest pins for fresh and reviewed modules."""
    if len(package) < 16:
        raise ValueError("truncated AVC module")
    magic, size, mem, count = struct.unpack_from('<4I', package)
    end = 16 + size + 4 * count
    if magic != 0x3141564b or not size or size % 4 or package[end:] != directory + pages:
        raise ValueError("AVC module differs from the current packet tables")
    if max(end, len(directory)) > mem or mem + largest > 1536 * 1024:
        raise ValueError("decoder and largest page exceed scratch space")
    blob = package[:end]

    def pin(label, data):
        digest = hashlib.sha256(data).digest()
        if gui is not None and digest not in gui:
            raise ValueError("linked GUI lacks the reviewed digest for " + label)
        numbers = ','.join(f'0x{x:02x}' for x in digest)
        return f'static const unsigned char {label}[32] = {{{numbers}}};\n'

    return (
        '/* Generated by tools/link_avc_module.py. */\n'
        f'#define KUI_AVC_IMAGE_BYTES {len(package)}u\n'
        f'#define KUI_AVC_CODE_BYTES {len(blob)}u\n'
        f'#define KUI_AVC_DIRECTORY_BYTES {len(directory)}u\n'
        f'#define KUI_AVC_PAGE_MAX {largest}u\n'
        f'#define KUI_AVC_MEMORY_BYTES {mem}u\n'
        + pin("kui_avc_digest", blob) + pin("kui_avc_directory_digest", directory))


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('libs',type=Path)
    p.add_argument('build',type=Path,default=Path('build/avc'),nargs='?')
    args = p.parse_args()
    link(args.build,args.libs)
