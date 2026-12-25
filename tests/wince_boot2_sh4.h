/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef WINCE_BOOT2_SH4_H
#define WINCE_BOOT2_SH4_H
/* A small SH-4 interpreter that runs a disc's own bootstrap 2 (IP.BIN+0x6000)
 * from the state the stage enters it with (kui_retail_bootstrap_enter in
 * src/loader/retail_stage.S) until it reaches the game entry. Host evidence
 * only. The integer instructions are complete enough for the bootstraps at
 * hand and anything else stops the run with an error. Floating point has no
 * result here (only its memory pointers move), caches are not modelled, a
 * hardware register reads as changing values so that every wait ends, and the
 * BIOS calls are models: the flash is 128 KiB with the console's partitions.
 * The BIOS routines' own stack is not modelled. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct boot2 {
    uint8_t *ram;            /* 16 MiB, physical 0x0c000000 */
    uint8_t *written;        /* one byte for each RAM byte */
    uint8_t flash[0x20000];
    uint32_t r[16], bank[8], pc, pr, sr, gbr, vbr, ssr, spc, mach, macl, fpul, fpscr, sgr, dbr;
    uint32_t regs[1024][2]; unsigned nregs;
    uint64_t steps; uint32_t reads;
    unsigned flash_calls, flash_writes, info_calls, gd_calls, other_calls;
    char error[128];
};
#define B2_FAIL(...) do { snprintf(m->error, sizeof(m->error), __VA_ARGS__); return 0; } while(0)
static int b2_ram(uint32_t a, uint32_t *at) {
    uint32_t p = a & 0x1fffffffu;
    if(a >= 0xe0000000u || (p >> 26) != 3u) return 0;
    *at = p & 0xffffffu; return 1;
}
static uint32_t b2_noise(struct boot2 *m) {
    uint32_t n = m->reads++;
    if((n & 3u) == 0) return 0; if((n & 3u) == 1u) return 0xffffffffu;
    n = n * 2654435761u; return n ^ (n >> 15);
}
static uint32_t b2_read(struct boot2 *m, uint32_t a, unsigned n) {
    uint32_t at, v = 0;
    if(b2_ram(a, &at)) { memcpy(&v, m->ram + at, n); return v; }
    uint32_t p = a & 0x1fffffffu;
    if(a >= 0xff000000u) { /* on-chip registers keep what is written; timers count */
        if(p >= 0x1fd80000u && p < 0x1fd80030u) return 0xffffffffu - ++m->reads * 64u;
        for(unsigned i = 0; i < m->nregs; ++i) if(m->regs[i][0] == a) return m->regs[i][1];
        return 0;
    }
    if(p >= 0x00200000u && p < 0x00220000u) { memcpy(&v, m->flash + (p & 0x1ffffu), n); return v; }
    if(p == 0x005f8000u) return 0x17fd11dbu; if(p == 0x005f8004u) return 0x11u; if(p == 0x005f689cu) return 0x0bu;
    return b2_noise(m) & (n == 4u ? 0xffffffffu : (1u << (8u * n)) - 1u);
}
static void b2_write(struct boot2 *m, uint32_t a, unsigned n, uint32_t v) {
    uint32_t at;
    if(b2_ram(a, &at)) { memcpy(m->ram + at, &v, n); memset(m->written + at, 1, n); return; }
    if(a >= 0xff000000u) {
        for(unsigned i = 0; i < m->nregs; ++i) if(m->regs[i][0] == a) { m->regs[i][1] = v; return; }
        if(m->nregs < 1024u) { m->regs[m->nregs][0] = a; m->regs[m->nregs++][1] = v; }
    }
}
static void b2_sr(struct boot2 *m, uint32_t v) {
    int was = (m->sr >> 29 & 3u) == 3u, now = (v >> 29 & 3u) == 3u;
    if(was != now) for(unsigned i = 0; i < 8u; ++i) { uint32_t t = m->r[i]; m->r[i] = m->bank[i]; m->bank[i] = t; }
    m->sr = v & 0x700083f3u;
}
static const uint32_t b2_part[5][2] = {{0x1a000, 0x2000}, {0x18000, 0x2000}, {0x1c000, 0x4000}, {0x10000, 0x8000}, {0, 0x10000}};
/* The BIOS entries bootstrap 2 can call; every other jump stays in RAM. */
#define B2_SYSINFO 0x8c003c00u
#define B2_FONT 0x8c003b80u
#define B2_FLASH 0x8c003d00u
#define B2_GD 0x8c001000u
#define B2_MISC 0x8c000800u
static void b2_call(struct boot2 *m, uint32_t at) {
    uint32_t r0 = 0, *r = m->r;
    if(at == B2_SYSINFO) { ++m->info_calls; if(r[7] == 3u) r0 = 0x8c000068u; }
    else if(at == B2_FONT) { ++m->other_calls; if(!r[1]) r0 = 0xa0100020u; }
    else if(at == B2_GD) ++m->gd_calls;
    else if(at == B2_MISC) ++m->other_calls;
    else {
        ++m->flash_calls;
        if(r[7] == 0) { if(r[4] < 5u) { b2_write(m, r[5], 4, b2_part[r[4]][0]); b2_write(m, r[5] + 4u, 4, b2_part[r[4]][1]); } else r0 = 0xffffffffu; }
        else if(r[7] == 1u) { for(uint32_t i = 0; i < r[6] && r[4] + i < sizeof(m->flash); ++i) b2_write(m, r[5] + i, 1, m->flash[r[4] + i]); }
        else if(r[7] == 2u) { ++m->flash_writes; for(uint32_t i = 0; i < r[6] && r[4] + i < sizeof(m->flash); ++i) m->flash[r[4] + i] &= (uint8_t)b2_read(m, r[5] + i, 1); r0 = r[6]; }
        else if(r[7] == 3u) { for(unsigned i = 0; i < 5u; ++i) if(b2_part[i][0] == r[4]) memset(m->flash + r[4], 0xff, b2_part[i][1]); }
        else r0 = 0xffffffffu;
    }
    m->r[0] = r0; m->pc = m->pr;
}
#define N ((op >> 8) & 15u)
#define M ((op >> 4) & 15u)
#define T(v) (m->sr = (m->sr & ~1u) | ((v) ? 1u : 0u))
#define S8(v) ((uint32_t)(int32_t)(int8_t)(v))
#define S16(v) ((uint32_t)(int32_t)(int16_t)(v))
static int b2_step(struct boot2 *m, int slot);
static int b2_jump(struct boot2 *m, uint32_t to) { /* a delayed branch: PC is the branch's own */
    m->pc += 2u; if(!b2_step(m, 1)) return 0;
    m->pc = to; return 1;
}
static int b2_step(struct boot2 *m, int slot) {
    uint32_t at, pc = m->pc, *r = m->r;
    if(!b2_ram(pc, &at)) B2_FAIL("left RAM at %08x", pc);
    unsigned op = m->ram[at] | (unsigned)m->ram[at + 1u] << 8;
    ++m->steps;
    uint32_t v, w; uint64_t q; uint32_t next = pc + 2u;
    switch(op >> 12) {
    case 0:
        if((op & 0xfu) == 2u) { /* STC */
            switch(M) { case 0: r[N] = m->sr; break; case 1: r[N] = m->gbr; break; case 2: r[N] = m->vbr; break;
            case 3: r[N] = m->ssr; break; case 4: r[N] = m->spc; break;
            default: if(M < 8u) B2_FAIL("STC %04x at %08x", op, pc); r[N] = m->bank[M & 7u]; } break; }
        switch(op & 0xffu) {
        case 0x03: case 0x23: { if(slot) B2_FAIL("branch in a slot at %08x", pc); uint32_t to = pc + 4u + r[N], link = pc + 4u; int bs = !(op & 0x20u);
            m->pc = pc; if(!b2_jump(m, to)) return 0; if(bs) m->pr = link; return 1; }
        case 0x83: case 0x93: case 0xa3: case 0xb3: goto done;
        case 0xc3: b2_write(m, r[N], 4, r[0]); goto done;
        case 0x0a: r[N] = m->mach; goto done; case 0x1a: r[N] = m->macl; goto done; case 0x2a: r[N] = m->pr; goto done;
        case 0x3a: r[N] = m->sgr; goto done; case 0x5a: r[N] = m->fpul; goto done; case 0x6a: r[N] = m->fpscr; goto done; case 0xfa: r[N] = m->dbr; goto done;
        case 0x29: r[N] = m->sr & 1u; goto done;
        }
        switch(op) {
        case 0x0009: goto done; case 0x0008: T(0); goto done; case 0x0018: T(1); goto done; case 0x0028: m->mach = m->macl = 0; goto done;
        case 0x0048: m->sr &= ~2u; goto done; case 0x0058: m->sr |= 2u; goto done; case 0x0019: m->sr &= ~0x301u; goto done;
        case 0x0038: case 0x001b: goto done;
        case 0x000b: if(slot) B2_FAIL("branch in a slot at %08x", pc); return b2_jump(m, m->pr);
        case 0x002b: { if(slot) B2_FAIL("branch in a slot at %08x", pc); uint32_t to = m->spc, s = m->ssr; if(!b2_jump(m, to)) return 0; b2_sr(m, s); return 1; }
        }
        switch(op & 0xfu) {
        case 4: b2_write(m, r[0] + r[N], 1, r[M]); break; case 5: b2_write(m, r[0] + r[N], 2, r[M]); break; case 6: b2_write(m, r[0] + r[N], 4, r[M]); break;
        case 7: m->macl = r[N] * r[M]; break;
        case 0xc: r[N] = S8(b2_read(m, r[0] + r[M], 1)); break; case 0xd: r[N] = S16(b2_read(m, r[0] + r[M], 2)); break; case 0xe: r[N] = b2_read(m, r[0] + r[M], 4); break;
        case 0xf: { v = b2_read(m, r[N], 4); r[N] += 4u; w = b2_read(m, r[M], 4); r[M] += 4u;
            q = ((uint64_t)m->mach << 32 | m->macl) + (uint64_t)((int64_t)(int32_t)v * (int32_t)w); m->mach = (uint32_t)(q >> 32); m->macl = (uint32_t)q; break; }
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 1: b2_write(m, r[N] + (op & 15u) * 4u, 4, r[M]); break;
    case 2: switch(op & 15u) {
        case 0: b2_write(m, r[N], 1, r[M]); break; case 1: b2_write(m, r[N], 2, r[M]); break; case 2: b2_write(m, r[N], 4, r[M]); break;
        case 4: v = r[M]; r[N] -= 1u; b2_write(m, r[N], 1, v); break; case 5: v = r[M]; r[N] -= 2u; b2_write(m, r[N], 2, v); break; case 6: v = r[M]; r[N] -= 4u; b2_write(m, r[N], 4, v); break;
        case 7: v = r[N] >> 31; w = r[M] >> 31; m->sr = (m->sr & ~0x301u) | v << 8 | w << 9 | (v ^ w); break;
        case 8: T(!(r[N] & r[M])); break; case 9: r[N] &= r[M]; break; case 10: r[N] ^= r[M]; break; case 11: r[N] |= r[M]; break;
        case 12: v = r[N] ^ r[M]; T(!(v & 0xffu) || !(v & 0xff00u) || !(v & 0xff0000u) || !(v & 0xff000000u)); break;
        case 13: r[N] = r[N] >> 16 | r[M] << 16; break;
        case 14: m->macl = (r[N] & 0xffffu) * (r[M] & 0xffffu); break; case 15: m->macl = (uint32_t)((int32_t)(int16_t)r[N] * (int32_t)(int16_t)r[M]); break;
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 3: switch(op & 15u) {
        case 0: T(r[N] == r[M]); break; case 2: T(r[N] >= r[M]); break; case 3: T((int32_t)r[N] >= (int32_t)r[M]); break;
        case 6: T(r[N] > r[M]); break; case 7: T((int32_t)r[N] > (int32_t)r[M]); break;
        case 4: { uint32_t oq = m->sr >> 8 & 1u, mm = m->sr >> 9 & 1u, qn = r[N] >> 31, t0;
            r[N] = r[N] << 1 | (m->sr & 1u); t0 = r[N];
            if(oq == mm) { r[N] -= r[M]; v = r[N] > t0; } else { r[N] += r[M]; v = r[N] < t0; }
            qn = qn ^ v ^ mm; m->sr = (m->sr & ~0x101u) | qn << 8 | (qn == mm); break; }
        case 5: q = (uint64_t)r[N] * r[M]; m->mach = (uint32_t)(q >> 32); m->macl = (uint32_t)q; break;
        case 13: q = (uint64_t)((int64_t)(int32_t)r[N] * (int32_t)r[M]); m->mach = (uint32_t)(q >> 32); m->macl = (uint32_t)q; break;
        case 8: r[N] -= r[M]; break; case 12: r[N] += r[M]; break;
        case 10: q = (uint64_t)r[N] - r[M] - (m->sr & 1u); r[N] = (uint32_t)q; T(q >> 32); break;
        case 14: q = (uint64_t)r[N] + r[M] + (m->sr & 1u); r[N] = (uint32_t)q; T(q >> 32); break;
        case 11: v = r[N] - r[M]; T(((r[N] ^ r[M]) & (r[N] ^ v)) >> 31); r[N] = v; break;
        case 15: v = r[N] + r[M]; T((~(r[N] ^ r[M]) & (r[N] ^ v)) >> 31); r[N] = v; break;
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 4:
        if((op & 15u) == 12u) { v = r[M]; r[N] = !(v >> 31) ? r[N] << (v & 31u) : (v & 31u) ? (uint32_t)((int32_t)r[N] >> (32u - (v & 31u))) : (uint32_t)((int32_t)r[N] >> 31); break; }
        if((op & 15u) == 13u) { v = r[M]; r[N] = !(v >> 31) ? r[N] << (v & 31u) : (v & 31u) ? r[N] >> (32u - (v & 31u)) : 0; break; }
        if((op & 15u) == 14u || (op & 15u) == 7u) { /* LDC, LDC.L */
            if((op & 15u) == 7u) { v = b2_read(m, r[N], 4); r[N] += 4u; } else v = r[N];
            switch(M) { case 0: b2_sr(m, v); break; case 1: m->gbr = v; break; case 2: m->vbr = v; break; case 3: m->ssr = v; break; case 4: m->spc = v; break;
            default: if(M < 8u) B2_FAIL("LDC %04x at %08x", op, pc); m->bank[M & 7u] = v; } break; }
        if((op & 15u) == 3u) { switch(M) { case 0: v = m->sr; break; case 1: v = m->gbr; break; case 2: v = m->vbr; break; case 3: v = m->ssr; break; case 4: v = m->spc; break;
            default: if(M < 8u) B2_FAIL("STC.L %04x at %08x", op, pc); v = m->bank[M & 7u]; } r[N] -= 4u; b2_write(m, r[N], 4, v); break; }
        switch(op & 0xffu) {
        case 0x00: case 0x20: T(r[N] >> 31); r[N] <<= 1; break; case 0x01: T(r[N] & 1u); r[N] >>= 1; break; case 0x21: T(r[N] & 1u); r[N] = (uint32_t)((int32_t)r[N] >> 1); break;
        case 0x04: T(r[N] >> 31); r[N] = r[N] << 1 | r[N] >> 31; break; case 0x05: T(r[N] & 1u); r[N] = r[N] >> 1 | r[N] << 31; break;
        case 0x24: v = r[N] >> 31; r[N] = r[N] << 1 | (m->sr & 1u); T(v); break; case 0x25: v = r[N] & 1u; r[N] = r[N] >> 1 | (m->sr & 1u) << 31; T(v); break;
        case 0x08: r[N] <<= 2; break; case 0x18: r[N] <<= 8; break; case 0x28: r[N] <<= 16; break; case 0x09: r[N] >>= 2; break; case 0x19: r[N] >>= 8; break; case 0x29: r[N] >>= 16; break;
        case 0x10: T(!--r[N]); break; case 0x11: T((int32_t)r[N] >= 0); break; case 0x15: T((int32_t)r[N] > 0); break;
        case 0x0b: case 0x2b: { if(slot) B2_FAIL("branch in a slot at %08x", pc); uint32_t to = r[N], link = pc + 4u; int j = op & 0x20u;
            if(!j) m->pr = link;
            return b2_jump(m, to); }
        case 0x1b: v = b2_read(m, r[N], 1); T(!v); b2_write(m, r[N], 1, v | 0x80u); break;
        case 0x0a: m->mach = r[N]; break; case 0x1a: m->macl = r[N]; break; case 0x2a: m->pr = r[N]; break; case 0x5a: m->fpul = r[N]; break; case 0x6a: m->fpscr = r[N]; break; case 0xfa: m->dbr = r[N]; break;
        case 0x06: m->mach = b2_read(m, r[N], 4); r[N] += 4u; break; case 0x16: m->macl = b2_read(m, r[N], 4); r[N] += 4u; break; case 0x26: m->pr = b2_read(m, r[N], 4); r[N] += 4u; break;
        case 0x56: m->fpul = b2_read(m, r[N], 4); r[N] += 4u; break; case 0x66: m->fpscr = b2_read(m, r[N], 4); r[N] += 4u; break;
        case 0x02: r[N] -= 4u; b2_write(m, r[N], 4, m->mach); break; case 0x12: r[N] -= 4u; b2_write(m, r[N], 4, m->macl); break; case 0x22: r[N] -= 4u; b2_write(m, r[N], 4, m->pr); break;
        case 0x52: r[N] -= 4u; b2_write(m, r[N], 4, m->fpul); break; case 0x62: r[N] -= 4u; b2_write(m, r[N], 4, m->fpscr); break;
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 5: r[N] = b2_read(m, r[M] + (op & 15u) * 4u, 4); break;
    case 6: v = r[M]; switch(op & 15u) {
        case 0: r[N] = S8(b2_read(m, v, 1)); break; case 1: r[N] = S16(b2_read(m, v, 2)); break; case 2: r[N] = b2_read(m, v, 4); break; case 3: r[N] = v; break;
        case 4: w = S8(b2_read(m, v, 1)); r[M] += 1u; r[N] = w; break; case 5: w = S16(b2_read(m, v, 2)); r[M] += 2u; r[N] = w; break; case 6: w = b2_read(m, v, 4); r[M] += 4u; r[N] = w; break;
        case 7: r[N] = ~v; break; case 8: r[N] = (v & 0xffff0000u) | (v & 0xffu) << 8 | (v >> 8 & 0xffu); break; case 9: r[N] = v << 16 | v >> 16; break;
        case 10: q = (uint64_t)0 - v - (m->sr & 1u); r[N] = (uint32_t)q; T(q >> 32); break; case 11: r[N] = 0u - v; break;
        case 12: r[N] = v & 0xffu; break; case 13: r[N] = v & 0xffffu; break; case 14: r[N] = S8(v); break; default: r[N] = S16(v); } break;
    case 7: r[N] += S8(op); break;
    case 8: switch(N) {
        case 0: b2_write(m, r[M] + (op & 15u), 1, r[0]); break; case 1: b2_write(m, r[M] + (op & 15u) * 2u, 2, r[0]); break;
        case 4: r[0] = S8(b2_read(m, r[M] + (op & 15u), 1)); break; case 5: r[0] = S16(b2_read(m, r[M] + (op & 15u) * 2u, 2)); break;
        case 8: T(r[0] == S8(op)); break;
        case 9: if(slot) B2_FAIL("branch in a slot at %08x", pc); if(m->sr & 1u) next = pc + 4u + S8(op) * 2u; break;
        case 11: if(slot) B2_FAIL("branch in a slot at %08x", pc); if(!(m->sr & 1u)) next = pc + 4u + S8(op) * 2u; break;
        case 13: if(slot) B2_FAIL("branch in a slot at %08x", pc); if(m->sr & 1u) return b2_jump(m, pc + 4u + S8(op) * 2u); break;
        case 15: if(slot) B2_FAIL("branch in a slot at %08x", pc); if(!(m->sr & 1u)) return b2_jump(m, pc + 4u + S8(op) * 2u); break;
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 9: r[N] = S16(b2_read(m, pc + 4u + (op & 0xffu) * 2u, 2)); break;
    case 10: case 11: if(slot) B2_FAIL("branch in a slot at %08x", pc); v = op & 0xfffu; if(v & 0x800u) v |= 0xfffff000u;
        if(op >> 12 == 11u) m->pr = pc + 4u;
        return b2_jump(m, pc + 4u + v * 2u);
    case 12: switch(N) {
        case 0: b2_write(m, m->gbr + (op & 0xffu), 1, r[0]); break; case 1: b2_write(m, m->gbr + (op & 0xffu) * 2u, 2, r[0]); break; case 2: b2_write(m, m->gbr + (op & 0xffu) * 4u, 4, r[0]); break;
        case 4: r[0] = S8(b2_read(m, m->gbr + (op & 0xffu), 1)); break; case 5: r[0] = S16(b2_read(m, m->gbr + (op & 0xffu) * 2u, 2)); break; case 6: r[0] = b2_read(m, m->gbr + (op & 0xffu) * 4u, 4); break;
        case 7: r[0] = (pc & ~3u) + 4u + (op & 0xffu) * 4u; break; case 8: T(!(r[0] & (op & 0xffu))); break; case 9: r[0] &= op & 0xffu; break; case 10: r[0] ^= op & 0xffu; break; case 11: r[0] |= op & 0xffu; break;
        default: B2_FAIL("instruction %04x at %08x", op, pc);
        } break;
    case 13: r[N] = b2_read(m, (pc & ~3u) + 4u + (op & 0xffu) * 4u, 4); break;
    case 14: r[N] = S8(op); break;
    default: { unsigned size = (m->fpscr >> 20 & 1u) ? 8u : 4u; /* FPU: only pointers move */
        switch(op & 15u) {
        case 7: for(v = 0; v < size; v += 4u) b2_write(m, r[0] + r[N] + v, 4, 0); break; case 9: r[M] += size; break;
        case 10: for(v = 0; v < size; v += 4u) b2_write(m, r[N] + v, 4, 0); break; case 11: r[N] -= size; for(v = 0; v < size; v += 4u) b2_write(m, r[N] + v, 4, 0); break;
        case 4: case 5: T(0); break; default: if(op == 0xf3fdu) m->fpscr ^= 1u << 20; if(op == 0xfbfdu) m->fpscr ^= 1u << 21; } } break;
    }
done:
    m->pc = next; return 1;
}
#undef N
#undef M
#undef T
#undef S8
#undef S16
/* 1: the game entry was reached. The caller has loaded RAM. */
static int b2_run(struct boot2 *m, uint32_t vbr, uint64_t limit) {
    static const struct { uint32_t at, to; } vectors[] = {{0x8c0000b0u, B2_SYSINFO}, {0x8c0000b4u, B2_FONT}, {0x8c0000b8u, B2_FLASH}, {0x8c0000bcu, B2_GD}, {0x8c0000c0u, B2_GD}, {0x8c0000e0u, B2_MISC}};
    for(unsigned i = 0; i < sizeof(vectors) / sizeof(*vectors); ++i) { uint32_t at; b2_ram(vectors[i].at, &at); memcpy(m->ram + at, &vectors[i].to, 4); }
    m->sr = 0x600000f0u; m->ssr = m->sr; m->gbr = 0x8c000000u; m->vbr = vbr; m->r[15] = 0x8c00f400u; m->fpscr = 0x00040001u;
    m->pc = m->spc = 0xac00e000u; m->pr = 0x8ffffff0u;
    while(m->steps < limit) {
        uint32_t p1 = (m->pc & 0x1fffffffu) | 0x80000000u;
        if(p1 == 0x8c010000u) return 1;
        if(p1 == B2_SYSINFO || p1 == B2_FONT || p1 == B2_FLASH || p1 == B2_GD || p1 == B2_MISC) { b2_call(m, p1); continue; }
        if(p1 == 0x8ffffff0u) B2_FAIL("bootstrap 2 returned");
        if(!b2_step(m, 0)) return 0;
    }
    B2_FAIL("no game entry after %llu instructions, at %08x", (unsigned long long)m->steps, m->pc);
}
#endif
