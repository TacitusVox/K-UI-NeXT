# SPDX-License-Identifier: GPL-3.0-only
"""What was read in each of the eight programs
(docs/cdda-stream-ports-study.md): addresses and constants, keyed by the
program's SHA-256. No game bytes. The other scripts here import it.

Every address is the program's own, loaded at 0x8C010000.

site       the first instruction of the game's call of the library's split
           routine (mov.l routine,r2); the row's three edits there are at
           site+2, site+4 and site+8
split      the library's split routine (sdSysSetSlotMax by its checks)
lib_init   the library's initializer, as the game calls it
open       the library's one-shot port open
table      the game's table of 64 port handles (8 in Jet Coaster Dream)
sound_init the game's own sound initializer
sound_call its one call (the jsr)
heap_init  the SDK's heap initializer
label      the name its row would have in the stage's catalog
"""
import hashlib
import struct

BASE = 0x8C010000

PROGRAMS = {
    "22463e951e824e90cadc9462cdf9e3c7b2ecbc557882ee8bee588116465fa140": dict(
        id="063", label="bangaioh_jp", name="063 Bakuretsu Muteki Bangaioh (J) T38702M", bytes=559616, engine="treasure",
        site=0x8C05055A, split=0x8C05F3D0, lib_init=0x8C05F2EC, open=0x8C05ED24, table=0x8C4C9A50,
        sound_init=0x8C0504F0, limit=0x8C050652, base=0x8C0506D4, modulo=0x8C05081C,
        heap_init=0x8C061DE0, sound_call=0x8C0100F0),
    "299282200c2558beb95a03a6ebf0834cc9f9229881f8568d2affe2ff3402a715": dict(
        id="066", label="bangai_o_pal", name="066 Bangai-O (E) T7011D-50", bytes=564160, engine="treasure",
        site=0x8C0515EE, split=0x8C060510, lib_init=0x8C06042C, open=0x8C05FE64, table=0x8C4CACE8,
        sound_init=0x8C051584, limit=0x8C0516E6, base=0x8C051768, modulo=0x8C0518B0,
        heap_init=0x8C062F20, sound_call=0x8C010162),
    "8e0dbca43f5e68c28f77572b4c0ba9abe8717e15e1952174bb7e68bb83701459": dict(
        id="067", label="bangai_o_us", name="067 Bangai-O (US) T40217N", bytes=564160, engine="treasure",
        site=0x8C05142E, split=0x8C060510, lib_init=0x8C06042C, open=0x8C05FE64, table=0x8C4CACEC,
        sound_init=0x8C0513C4, limit=0x8C051526, base=0x8C0515A8, modulo=0x8C0516F0,
        heap_init=0x8C062F20, sound_call=0x8C01016C),
    "a029c1281c55d11cd176c3a93e64037f0769bcb43d46bc946d3151b50127ba08": dict(
        id="095", label="boku_no_tennis_jp", name="095 Boku no Tennis Jinsei (J) T41202M", bytes=1492928, engine="bimboosoft",
        site=0x8C013EA0, split=0x8C108A98, lib_init=0x8C10898C, open=0x8C10830C, table=0x8C1DB98C,
        sound_init=0x8C013E76, play=0x8C013F04, status=0x8C013F70, stop=0x8C013F92,
        stop_all=0x8C013FA6, volume=0x8C013FD0, pitch=0x8C014002,
        heap_init=0x8C10B448, sound_call=0x8C010292),
    "edfdc360bda334beda6786785fa1f1368b94faf369fd992676cc300ed38761ec": dict(
        id="160", label="coaster_works_pal", name="160 Coaster Works (E) T44903D-50", bytes=1135424, engine="bimboosoft",
        site=0x8C020BC4, split=0x8C08C658, lib_init=0x8C08C54C, open=0x8C08BECC, table=0x8C250E14,
        sound_init=0x8C020B9A, play=0x8C020C28, status=0x8C020C92, stop=0x8C020CB4,
        stop_all=0x8C020CC8, volume=0x8C020CF2, pitch=0x8C020D24,
        heap_init=0x8C08F06C, sound_call=0x8C010252),
    "3f88677f5add4044174ec05b83a348ada24fe4ceeec196bf84fb978584f42c09": dict(
        id="161", label="coaster_works_us", name="161 Coaster Works (US) T15128N", bytes=1028672, engine="bimboosoft",
        site=0x8C020668, split=0x8C0722B8, lib_init=0x8C0721AC, open=0x8C071B2C, table=0x8C236CD4,
        sound_init=0x8C02063E, play=0x8C0206CC, status=0x8C020736, stop=0x8C020758,
        stop_all=0x8C02076C, volume=0x8C020796, pitch=0x8C0207C8,
        heap_init=0x8C074CCC, sound_call=0x8C01029C),
    "461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad": dict(
        id="607", label="jet_coaster_dream_2_jp", name="607 Jet Coaster Dream 2 (J) T41201M", bytes=2162400, engine="bimboosoft",
        site=0x8C026860, split=0x8C1A11F8, lib_init=0x8C1A10EC, open=0x8C1A0A6C, table=0x8C3BD844,
        sound_init=0x8C026836, play=0x8C0268C4, status=0x8C02692E, stop=0x8C026950,
        stop_all=0x8C026964, volume=0x8C02698E, pitch=0x8C0269C0,
        heap_init=0x8C1A3C0C, sound_call=0x8C0101DC),
    # MANATEE 1: no split, no row. Listed for the inventory, the start order
    # and the port sweep only.
    "704d62778b385e71170d7698157bf7426dde8767b2088c9470a15272e54b9f65": dict(
        id="606", label="jet_coaster_dream_jp", name="606 Jet Coaster Dream (J) T40902M", bytes=1035136, engine="bimboosoft-1",
        open=0x8C070B9C, table=0x8C226730,
        sound_init=0x8C01FF86, play=0x8C01FFF8, status=0x8C020062, stop=0x8C020084,
        stop_all=0x8C020098, volume=0x8C0200C2, pitch=0x8C0200F4,
        heap_init=0x8C073934, sound_call=0x8C0102B6),
}
# The Treasure engine's routines, as offsets from its sound initializer.
TREASURE = dict(queue=0xD2, direct=0x188, flush=0x278, fade=0x37A)


def half(image, address):
    return struct.unpack_from("<H", image, address - BASE)[0]


def word(image, address):
    return struct.unpack_from("<I", image, address - BASE)[0]


def edits(row):
    """The row's edits: (address, halfword expected there, halfword written, meaning)."""
    site = row["site"]
    out = [(site + 2, 0xE540, 0xE53E, "mov #64,r5 -> mov #62,r5 (one-shot ports)"),
           (site + 4, 0xE600, 0xE602, "mov #0,r6 -> mov #2,r6 (stream ports)"),
           (site + 8, 0x6463, 0xE400, "mov r6,r4 -> mov #0,r4 (MIDI voices, in the delay slot)")]
    if row["engine"] == "treasure":
        out += [(row["limit"], 0xE31D, 0xE31C, "mov #29,r3 -> mov #28,r3 (new sounds a frame)"),
                (row["base"], 0x721D, 0x721C, "add #29,r2 -> add #28,r2 (first direct pair)"),
                (row["modulo"], 0xE01D, 0xE01C, "mov #29,r0 -> mov #28,r0 (rotation length)")]
    return out


def proofs(row):
    """Words of the call site that are checked here and not edited: the
    load of the split routine (its literal checked apart) and the call.
    The catalog needs no entry for them: a row's identity is the whole
    file's size and CRC-32."""
    site = row["site"]
    return [(site, 0xD200, 0xFF00, "mov.l split,r2"), (site + 6, 0x420B, 0xFFFF, "jsr @r2")]


def load(path):
    image = open(path, "rb").read()
    sha = hashlib.sha256(image).hexdigest()
    return image, sha, PROGRAMS.get(sha)
