#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read physical CE page accounting and process mappings from private 16 MiB RAM snapshots.
For the supplied Evo USA and Taxi 2 France images only. Outputs counts, no raw game bytes.
"""
import argparse, hashlib, json, struct
from pathlib import Path

GAMES = {
    0x8c1b1800: ('evo', 'dc.exe', 0x8c1af5a4, 0xaf1000),
    0x8c1c5800: ('taxi', 'taxi_dreamcast.exe', 0x8c1c288c, 0x5f000),
}


def need(condition, message):
    if not condition:
        raise ValueError(message)


def count(buf):
    need(len(buf) == 16 << 20, 'Expected 16 MiB Dreamcast main RAM')
    def w(p):
        need((p >> 24) == 0x8c and not p & 3, 'Invalid P1 word address')
        return struct.unpack_from('<I',buf,p & 0xffffff)[0]
    kd = w(0x8c0174c8)
    need(kd in GAMES, 'No supported live NK address')
    key, game, rom, image_end = GAMES[kd]
    def k(offset):
        return w(kd+offset)
    need(k(0x334) == kd and k(0x330) == rom and w(0x8c010044) == rom, 'KData/pTOC mismatch')
    need(k(0x304) == 4096 and k(0x300) == kd+0x8ee0, 'Page size or process array mismatch')
    for start,end,expected in [
        (0xe1d6c,0xe1d82,'79c0d2ad90be975a66d26b0ddcc155e9882df2ec6b251b4b1cab765a2e47b751'),
        (0x394d2,0x39506,'badfc8f747c8f30383f239ad86d685470e54f56de2682207b18b10ed77397762'),
        (0x28a14,0x28b0a,'396ec581cb3236e217029ddfb1a78a6d1b4dccc0e5aeeda9862e5276ffb56268'),
        (0x28fe0,0x29100,'621070ffaa256469e26bf60864c69ec89fb25e358681a61525051653f7070727')]:
        need(hashlib.sha256(buf[start:end]).hexdigest()==expected,'Unreviewed CE page-accounting code')
    need(w(0x8c03956c) & 0xffff == 0x5b10 and w(0x8c039570) & 0xffff == 0x5b2c, 'CE counter literals')
    need(w(0x8c028b44)==kd and w(0x8c029134)==kd and w(0x8c02913c)&0xffff==0x310,'Kernel counter base')
    need(w(0x8c029110)==kd+0x7214 and w(0x8c029114)==kd+0x7228, 'Kernel threshold locations')
    # KData+0x31c names the page directory. The shared low page in the
    # NK slot maps COREDLL's own 0x5b04/10/2c offsets to this KData.
    need(k(0x31c)==kd+0xa0, 'Bad CE section array pointer')
    user_page=w(w(k(0xa4))+12+4*5)
    need(user_page&1 and (user_page & 0xfffff000) | 0x80000800 == kd, 'Bad KData user alias')
    total, free = k(0x32c), k(0x310)
    need(0 <= free <= total <= 4096 and total > 0, 'Page counts out of bounds')
    desc = k(0x320)
    need(desc == kd+0x7c30 and w(desc+8) == 1, 'Expected one physical memory region')
    table = w(desc+12)
    need(table == kd+0x7c00, 'Unexpected physical region descriptor')
    begin, end, start, refs, stop = (w(table+i*4) for i in range(5))
    need(begin == start and 0x0c000000 <= begin < end <= 0x0cfd0000, 'Invalid physical bounds')
    hi = end | 0x80000000
    lo = begin | 0x80000000
    need(hi == w(rom+28) == w(desc+4), 'Physical end, RAM limit or heap mismatch')
    need(lo == w(rom+24)+4096, 'Unexpected first usable page')
    need(hi-stop == 4096 and stop <= refs and refs+total == hi, 'Bad reference-table placement')
    need(stop-lo == 4096*total, 'Reference-table and physical page counts differ')
    rc = buf[refs & 0xffffff:hi & 0xffffff]
    unreferenced = rc.count(0)
    taken = total-unreferenced
    # NK excludes ten pages on initialization. An allocation in progress may also
    # debit free before publishing all physical references. Keep both counts.
    result = dict(game=key, ram_end=hex(hi), total_pages=total,
                  free_pages=free, used_or_held_pages=total-free,
                  free_KiB=free*4, used_or_held_KiB=(total-free)*4,
                  referenced_pages=taken, zero_ref_pages=unreferenced,
                  zero_ref_less_free=unreferenced-free, minimum_field=k(0x364),
                  fast_path_floor=k(0x7214), second_floor=k(0x7228))
    # CE section table starts at KData+0xa0. Each slot spans 32 MiB. Ignore
    # slot 0, an alias for the currently selected process. Count each valid PPN once.
    def pages(base):
        sec = k(0xa0+4*(base >> 25))
        need(sec >> 24 == 0x8c and not sec & 3, 'Bad section directory')
        for b in range(512):
            block = w(sec+b*4)
            if block >> 24 != 0x8c or block & 3:
                continue
            for i in range(16):
                pte = w(block + 12 + i*4)
                if pte & 1 and 0x0c000000 <= (pte & 0xfffff000) < 0x0d000000:
                    yield (b<<16)+(i<<12), (pte & 0xfffff000) | 0x80000000
    def text(p, mapping):
        s=''
        for i in range(32):
            a=p+i
            if a < 0x80000000:
                a=mapping.get(a & 0x1fff000,0)+(a & 4095)
            if a>>24 != 0x8c: return ''
            v=buf[a & 0xffffff]
            if v==0:return s.lower()
            if v<32 or v>126:return ''
            s+=chr(v)
        return ''
    processes={}
    movie=set()
    all_mapped=set()
    game_pages=None
    game_map={}
    for i in range(32):
        p=k(0x300)+i*0x9c
        base=w(p+12)
        if not base:continue
        need(base == (i+1)<<25 and (w(p)&255)==i, 'Slot mismatch')
        mp=dict(pages(base))
        app=text(w(p+0x20),mp)
        owned={pa for pa in mp.values() if lo<=pa<stop}
        all_mapped.update(owned)
        processes[i]=owned
        if app in ('dcmovie','dcmovie.exe'):
            movie.add(i)
        if app == game:
            game_pages=i
            game_map=mp
    result['mapped_union_pages']=len(all_mapped)
    if key=='evo' and 0 in processes:
        kernel=processes[0]
        player=set().union(*(processes[i] for i in movie))
        others=set().union(*(p for i,p in processes.items() if i and i not in movie))
        result.update(nk_mapped_pages=len(kernel),movie_mapped_pages=len(player),
                      movie_nk_shared_pages=len(player & kernel),
                      movie_nk_only_pages=len((player | kernel)-others),
                      other_slots_union_pages=len(others))
    result['game_present']=game_pages is not None
    if game_pages is not None:
        out=processes.pop(game_pages)
        shared=out & set().union(*processes.values())
        result.update(slot=game_pages, game_mapped_pages=len(out),
                      game_shared_pages=len(shared),game_only_among_process_slots=len(out)-len(shared),
                      game_mapped_unref=sum(rc[(pa-lo)//4096]==0 for pa in out),
                      image_pages=len({game_map.get(a) for a in range(0x11000,image_end,4096)} & out))
        def appword(v):
            return w(game_map[v & ~4095]+(v&4095))
        # DDHAL malloc(0x40000). Confirm the vtable and the derived value
        # stored immediately after the result before interpreting a null.
        base=0x1c50000 if key=='evo' else 0x1c20000
        indirect=w(0x8c0e1ee8)
        global_obj=w(0x8c0e1d54)
        vtable=w(0x8c0e1d5c)
        need(indirect==base+0x25010 and global_obj==base+0x252c8 and vtable==base+0x21f4c,
             'Unexpected DDHAL layout')
        need(w(0x8c0e1ed0)==0x40000 and w(0x8c0e1ecc)==0x307d0, 'Unexpected DDHAL allocation')
        result['ddhal_buffer']='not_observed'
        if indirect & ~4095 in game_map and appword(indirect)==base+0x11db80:
            obj=appword(global_obj)
            if obj and obj%4==0 and all((obj+n)&~4095 in game_map for n in [8,32,36]):
                ptr,derived=appword(obj+32),appword(obj+36)
                if appword(obj+8)==vtable and derived==(ptr+0x307d0)&~31:
                    if ptr and ptr+0x40000<=0x2000000:
                        mapped={game_map.get(v) for v in range(ptr&~4095,ptr+0x40000,4096)} & out
                        result['ddhal_buffer']='mapped' if len(mapped)>=64 else 'partial'
                        result['ddhal_pages']=len(mapped)
                    elif not ptr:
                        result.update(ddhal_buffer='null_malloc', ddhal_pages=0)
        if key=='taxi' and 0x56000 in game_map and 0x57000 in game_map:
            length,first,last = map(appword,(0x56740,0x5764c,0x575f4))
            if length==0x800000 and last-first==length and first and last<=0x2000000:
                physical={game_map.get(v) for v in range(first & ~4095,last,4096)} & out
                result['taxi_arena_pages']=len(physical)
    return result


if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('images',nargs='+',type=Path)
    ns=ap.parse_args()
    print(json.dumps([dict(name=f.name,**count(f.read_bytes())) for f in ns.images],indent=2))
