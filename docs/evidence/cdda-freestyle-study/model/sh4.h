/* SPDX-License-Identifier: GPL-3.0-only
 * A plain SH-4 interpreter for host models of a Dreamcast program. One
 * instruction at a time, delay slots inside the branch, no cache, no TLB.
 * The user supplies rd8/rd16/rd32/wr8/wr16/wr32 (the bus). */
#ifndef FS_SH4_H
#define FS_SH4_H
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct cpu {
    uint32_t r[16], bank[8], pc, pr, gbr, vbr, sr, ssr, spc, sgr, dbr, mach, macl, fpul, fpscr;
    union { float f[16]; uint32_t u[16]; } fr, xf;
    uint32_t tra, expevt, intevt;
    uint64_t n; /* instructions run */
    int sleeping;
};
extern struct cpu C;
uint32_t rd8(uint32_t a); uint32_t rd16(uint32_t a); uint32_t rd32(uint32_t a);
void wr8(uint32_t a, uint32_t v); void wr16(uint32_t a, uint32_t v); void wr32(uint32_t a, uint32_t v);
uint32_t fetch16(uint32_t a);
void sq_pref(uint32_t a);
void bad_op(uint32_t pc, uint32_t op);
#define SR_T 1u
#define SR_S 2u
#define SR_Q 0x100u
#define SR_M 0x200u
#define SR_BL 0x10000000u
#define SR_RB 0x20000000u
#define SR_MD 0x40000000u
static inline void set_sr(uint32_t v) {
    uint32_t o = (C.sr & (SR_MD | SR_RB)) == (SR_MD | SR_RB), n;
    v &= 0x700083F3u;
    n = (v & (SR_MD | SR_RB)) == (SR_MD | SR_RB);
    if(o != n) for(int i = 0; i < 8; i++) { uint32_t t = C.r[i]; C.r[i] = C.bank[i]; C.bank[i] = t; }
    C.sr = v;
}
static inline void set_fpscr(uint32_t v) {
    v &= 0x003FFFFFu;
    if((v ^ C.fpscr) & 0x200000u) { uint32_t t[16]; memcpy(t, C.fr.u, 64); memcpy(C.fr.u, C.xf.u, 64); memcpy(C.xf.u, t, 64); }
    C.fpscr = v;
}
static inline void raise_at(uint32_t vector) {
    C.ssr = C.sr; C.sgr = C.r[15];
    set_sr(C.sr | SR_BL | SR_MD | SR_RB);
    C.pc = C.vbr + vector;
}
static void step(void);
static inline double getd(int n) { union { double d; uint32_t u[2]; } x; x.u[1] = C.fr.u[n & 14]; x.u[0] = C.fr.u[(n & 14) + 1]; return x.d; }
static inline void putd(int n, double d) { union { double d; uint32_t u[2]; } x; x.d = d; C.fr.u[n & 14] = x.u[1]; C.fr.u[(n & 14) + 1] = x.u[0]; }
static inline uint32_t *drp(int n) { return (n & 1) ? &C.xf.u[n & 14] : &C.fr.u[n]; }
static inline int32_t ftrc(double d) { if(isnan(d)) return (int32_t)0x80000000; if(d >= 2147483647.0) return 0x7FFFFFFF; if(d <= -2147483648.0) return (int32_t)0x80000000; return (int32_t)d; }
static void slot(void) { /* the delay slot at pc+2 of the branch now executing */ step(); }
#define T (C.sr & 1u)
#define SETT(c) (C.sr = (C.sr & ~1u) | ((c) ? 1u : 0u))
#define BRANCH(target) do { uint32_t to_ = (target); C.pc = pc + 2; slot(); C.pc = to_; } while(0)
static void fpu(uint32_t pc, uint32_t op) {
    int n = (op >> 8) & 15, m = (op >> 4) & 15;
    uint32_t *r = C.r;
    int pr = !!(C.fpscr & 0x80000u), sz = !!(C.fpscr & 0x100000u);
    switch(op & 15) {
    case 0: if(pr) putd(n, getd(n) + getd(m)); else C.fr.f[n] += C.fr.f[m]; break;
    case 1: if(pr) putd(n, getd(n) - getd(m)); else C.fr.f[n] -= C.fr.f[m]; break;
    case 2: if(pr) putd(n, getd(n) * getd(m)); else C.fr.f[n] *= C.fr.f[m]; break;
    case 3: if(pr) putd(n, getd(n) / getd(m)); else C.fr.f[n] /= C.fr.f[m]; break;
    case 4: if(pr) SETT(getd(n) == getd(m)); else SETT(C.fr.f[n] == C.fr.f[m]); break;
    case 5: if(pr) SETT(getd(n) > getd(m)); else SETT(C.fr.f[n] > C.fr.f[m]); break;
    case 6: if(sz) { uint32_t *d = drp(n), a = r[0] + r[m]; d[0] = rd32(a); d[1] = rd32(a + 4); } else C.fr.u[n] = rd32(r[0] + r[m]); break;
    case 7: if(sz) { uint32_t *d = drp(m), a = r[0] + r[n]; wr32(a, d[0]); wr32(a + 4, d[1]); } else wr32(r[0] + r[n], C.fr.u[m]); break;
    case 8: if(sz) { uint32_t *d = drp(n), a = r[m]; d[0] = rd32(a); d[1] = rd32(a + 4); } else C.fr.u[n] = rd32(r[m]); break;
    case 9: if(sz) { uint32_t *d = drp(n), a = r[m]; d[0] = rd32(a); d[1] = rd32(a + 4); r[m] += 8; } else { C.fr.u[n] = rd32(r[m]); r[m] += 4; } break;
    case 10: if(sz) { uint32_t *d = drp(m); wr32(r[n], d[0]); wr32(r[n] + 4, d[1]); } else wr32(r[n], C.fr.u[m]); break;
    case 11: if(sz) { uint32_t *d = drp(m); r[n] -= 8; wr32(r[n], d[0]); wr32(r[n] + 4, d[1]); } else { r[n] -= 4; wr32(r[n], C.fr.u[m]); } break;
    case 12: if(sz) { uint32_t *s = drp(m), *d = drp(n), a = s[0], b = s[1]; d[0] = a; d[1] = b; } else C.fr.u[n] = C.fr.u[m]; break;
    case 14: C.fr.f[n] += C.fr.f[0] * C.fr.f[m]; break;
    case 13:
        switch(m) {
        case 0: C.fr.u[n] = C.fpul; break;
        case 1: C.fpul = C.fr.u[n]; break;
        case 2: if(pr) putd(n, (double)(int32_t)C.fpul); else C.fr.f[n] = (float)(int32_t)C.fpul; break;
        case 3: C.fpul = (uint32_t)(pr ? ftrc(getd(n)) : ftrc(C.fr.f[n])); break;
        case 4: C.fr.u[n] ^= 0x80000000u; break;
        case 5: C.fr.u[n] &= 0x7FFFFFFFu; break;
        case 6: if(pr) putd(n, sqrt(getd(n))); else C.fr.f[n] = sqrtf(C.fr.f[n]); break;
        case 7: C.fr.f[n] = 1.0f / sqrtf(C.fr.f[n]); break;
        case 8: C.fr.u[n] = 0; break;
        case 9: C.fr.f[n] = 1.0f; break;
        case 10: { float f; memcpy(&f, &C.fpul, 4); putd(n, (double)f); break; }
        case 11: { float f = (float)getd(n); memcpy(&C.fpul, &f, 4); break; }
        case 14: { int a = n & 12, b = (n & 3) << 2; float s = 0; for(int i = 0; i < 4; i++) s += C.fr.f[a + i] * C.fr.f[b + i]; C.fr.f[a + 3] = s; break; }
        case 15:
            if(op == 0xFBFD) set_fpscr(C.fpscr ^ 0x200000u);
            else if(op == 0xF3FD) set_fpscr(C.fpscr ^ 0x100000u);
            else if((n & 3) == 1) { int v = n & 12; float o[4]; for(int i = 0; i < 4; i++) { o[i] = 0; for(int j = 0; j < 4; j++) o[i] += C.xf.f[i + 4 * j] * C.fr.f[v + j]; } memcpy(&C.fr.f[v], o, 16); }
            else if(!(n & 1)) { double a = (C.fpul & 0xFFFF) * (2.0 * M_PI / 65536.0); C.fr.f[n] = (float)sin(a); C.fr.f[n + 1] = (float)cos(a); }
            else bad_op(pc, op);
            break;
        default: bad_op(pc, op);
        }
        break;
    default: bad_op(pc, op);
    }
    C.pc = pc + 2;
}
static void step(void) {
    uint32_t pc = C.pc, op = fetch16(pc), *r = C.r;
    int n = (op >> 8) & 15, m = (op >> 4) & 15;
    uint32_t t, a;
    C.n++;
    switch(op >> 12) {
    case 0:
        switch(op & 15) {
        case 2: switch(m) { case 0: r[n] = C.sr; break; case 1: r[n] = C.gbr; break; case 2: r[n] = C.vbr; break; case 3: r[n] = C.ssr; break; case 4: r[n] = C.spc; break;
                case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: r[n] = C.bank[m - 8]; break; default: bad_op(pc, op); } break;
        case 3: switch(m) { case 0: a = pc + 4 + r[n]; C.pr = pc + 4; BRANCH(a); return; case 2: a = pc + 4 + r[n]; BRANCH(a); return;
                case 8: sq_pref(r[n]); break; case 9: case 10: case 11: break; case 12: wr32(r[n], r[0]); break; default: bad_op(pc, op); } break;
        case 4: wr8(r[0] + r[n], r[m]); break;
        case 5: wr16(r[0] + r[n], r[m]); break;
        case 6: wr32(r[0] + r[n], r[m]); break;
        case 7: C.macl = r[n] * r[m]; break;
        case 8: if(n) { bad_op(pc, op); break; }
            switch(m) { case 0: C.sr &= ~SR_T; break; case 1: C.sr |= SR_T; break; case 2: C.mach = C.macl = 0; break; case 3: break; case 4: C.sr &= ~SR_S; break; case 5: C.sr |= SR_S; break; default: bad_op(pc, op); } break;
        case 9: if(op == 0x0009) break; if(op == 0x0019) { C.sr &= ~(SR_Q | SR_M | SR_T); break; } if(m == 2) { r[n] = T; break; } bad_op(pc, op); break;
        case 10: switch(m) { case 0: r[n] = C.mach; break; case 1: r[n] = C.macl; break; case 2: r[n] = C.pr; break; case 3: r[n] = C.sgr; break; case 5: r[n] = C.fpul; break; case 6: r[n] = C.fpscr; break; case 15: r[n] = C.dbr; break; default: bad_op(pc, op); } break;
        case 11: if(op == 0x000B) { a = C.pr; BRANCH(a); return; } if(op == 0x001B) { C.sleeping = 1; break; }
            if(op == 0x002B) { uint32_t s = C.ssr, to = C.spc; C.pc = pc + 2; slot(); set_sr(s); C.pc = to; return; } bad_op(pc, op); break;
        case 12: r[n] = (uint32_t)(int32_t)(int8_t)rd8(r[0] + r[m]); break;
        case 13: r[n] = (uint32_t)(int32_t)(int16_t)rd16(r[0] + r[m]); break;
        case 14: r[n] = rd32(r[0] + r[m]); break;
        case 15: { int64_t p = (int64_t)(int32_t)rd32(r[n]); r[n] += 4; p *= (int64_t)(int32_t)rd32(r[m]); r[m] += 4; int64_t c = (int64_t)(((uint64_t)C.mach << 32) | C.macl); c += p;
            if(C.sr & SR_S) { if(c > 0x7FFFFFFFFFFFLL) c = 0x7FFFFFFFFFFFLL; if(c < -0x800000000000LL) c = -0x800000000000LL; }
            C.mach = (uint32_t)((uint64_t)c >> 32); C.macl = (uint32_t)c; break; }
        default: bad_op(pc, op);
        }
        break;
    case 1: wr32(r[n] + (op & 15) * 4, r[m]); break;
    case 2:
        switch(op & 15) {
        case 0: wr8(r[n], r[m]); break; case 1: wr16(r[n], r[m]); break; case 2: wr32(r[n], r[m]); break;
        case 4: t = r[m]; r[n] -= 1; wr8(r[n], t); break; case 5: t = r[m]; r[n] -= 2; wr16(r[n], t); break; case 6: t = r[m]; r[n] -= 4; wr32(r[n], t); break;
        case 7: { uint32_t q = r[n] >> 31, mm = r[m] >> 31; C.sr &= ~(SR_Q | SR_M | SR_T); if(q) C.sr |= SR_Q; if(mm) C.sr |= SR_M; if(q != mm) C.sr |= SR_T; break; }
        case 8: SETT(!(r[n] & r[m])); break; case 9: r[n] &= r[m]; break; case 10: r[n] ^= r[m]; break; case 11: r[n] |= r[m]; break;
        case 12: t = r[n] ^ r[m]; SETT(!(t & 0xFF) || !(t & 0xFF00) || !(t & 0xFF0000) || !(t & 0xFF000000u)); break;
        case 13: r[n] = (r[m] << 16) | (r[n] >> 16); break;
        case 14: C.macl = (r[n] & 0xFFFF) * (r[m] & 0xFFFF); break;
        case 15: C.macl = (uint32_t)((int32_t)(int16_t)r[n] * (int32_t)(int16_t)r[m]); break;
        default: bad_op(pc, op);
        }
        break;
    case 3:
        switch(op & 15) {
        case 0: SETT(r[n] == r[m]); break; case 2: SETT(r[n] >= r[m]); break; case 3: SETT((int32_t)r[n] >= (int32_t)r[m]); break;
        case 4: { uint32_t q0 = !!(C.sr & SR_Q), M = !!(C.sr & SR_M), q = r[n] >> 31, o; r[n] = (r[n] << 1) | T; o = r[n];
            uint32_t c; if(q0 == M) { r[n] -= r[m]; c = r[n] > o; } else { r[n] += r[m]; c = r[n] < o; }
            q = q ^ M ^ c; C.sr = (C.sr & ~(SR_Q | SR_T)) | (q ? SR_Q : 0) | (q == M ? 1u : 0); break; }
        case 5: { uint64_t p = (uint64_t)r[n] * r[m]; C.mach = (uint32_t)(p >> 32); C.macl = (uint32_t)p; break; }
        case 6: SETT(r[n] > r[m]); break; case 7: SETT((int32_t)r[n] > (int32_t)r[m]); break;
        case 8: r[n] -= r[m]; break;
        case 10: { uint32_t x = r[n] - r[m], y = x - T; uint32_t c = r[n] < x || x < y; r[n] = y; SETT(c); break; }
        case 11: { int64_t x = (int64_t)(int32_t)r[n] - (int32_t)r[m]; r[n] -= r[m]; SETT(x != (int32_t)x); break; }
        case 12: r[n] += r[m]; break;
        case 13: { int64_t p = (int64_t)(int32_t)r[n] * (int32_t)r[m]; C.mach = (uint32_t)((uint64_t)p >> 32); C.macl = (uint32_t)p; break; }
        case 14: { uint32_t x = r[n] + r[m], y = x + T; uint32_t c = x < r[n] || y < x; r[n] = y; SETT(c); break; }
        case 15: { int64_t x = (int64_t)(int32_t)r[n] + (int32_t)r[m]; r[n] += r[m]; SETT(x != (int32_t)x); break; }
        default: bad_op(pc, op);
        }
        break;
    case 4:
        switch(op & 0xFF) {
        case 0x00: case 0x20: SETT(r[n] >> 31); r[n] <<= 1; break;
        case 0x01: SETT(r[n] & 1); r[n] >>= 1; break;
        case 0x21: SETT(r[n] & 1); r[n] = (uint32_t)((int32_t)r[n] >> 1); break;
        case 0x04: SETT(r[n] >> 31); r[n] = (r[n] << 1) | (r[n] >> 31); break;
        case 0x05: SETT(r[n] & 1); r[n] = (r[n] >> 1) | (r[n] << 31); break;
        case 0x24: t = r[n] >> 31; r[n] = (r[n] << 1) | T; SETT(t); break;
        case 0x25: t = r[n] & 1; r[n] = (r[n] >> 1) | (T << 31); SETT(t); break;
        case 0x08: r[n] <<= 2; break; case 0x18: r[n] <<= 8; break; case 0x28: r[n] <<= 16; break;
        case 0x09: r[n] >>= 2; break; case 0x19: r[n] >>= 8; break; case 0x29: r[n] >>= 16; break;
        case 0x10: r[n]--; SETT(!r[n]); break; case 0x11: SETT((int32_t)r[n] >= 0); break; case 0x15: SETT((int32_t)r[n] > 0); break;
        case 0x0B: a = r[n]; C.pr = pc + 4; BRANCH(a); return;
        case 0x2B: a = r[n]; BRANCH(a); return;
        case 0x1B: t = rd8(r[n]); SETT(!t); wr8(r[n], t | 0x80); break;
        case 0x0A: C.mach = r[n]; break; case 0x1A: C.macl = r[n]; break; case 0x2A: C.pr = r[n]; break;
        case 0x5A: C.fpul = r[n]; break; case 0x6A: set_fpscr(r[n]); break; case 0xFA: C.dbr = r[n]; break;
        case 0x0E: set_sr(r[n]); break; case 0x1E: C.gbr = r[n]; break; case 0x2E: C.vbr = r[n]; break; case 0x3E: C.ssr = r[n]; break; case 0x4E: C.spc = r[n]; break;
        case 0x8E: case 0x9E: case 0xAE: case 0xBE: case 0xCE: case 0xDE: case 0xEE: case 0xFE: C.bank[m - 8] = r[n]; break;
        case 0x02: r[n] -= 4; wr32(r[n], C.mach); break; case 0x12: r[n] -= 4; wr32(r[n], C.macl); break; case 0x22: r[n] -= 4; wr32(r[n], C.pr); break;
        case 0x32: r[n] -= 4; wr32(r[n], C.sgr); break; case 0x52: r[n] -= 4; wr32(r[n], C.fpul); break; case 0x62: r[n] -= 4; wr32(r[n], C.fpscr); break; case 0xF2: r[n] -= 4; wr32(r[n], C.dbr); break;
        case 0x03: r[n] -= 4; wr32(r[n], C.sr); break; case 0x13: r[n] -= 4; wr32(r[n], C.gbr); break; case 0x23: r[n] -= 4; wr32(r[n], C.vbr); break; case 0x33: r[n] -= 4; wr32(r[n], C.ssr); break; case 0x43: r[n] -= 4; wr32(r[n], C.spc); break;
        case 0x83: case 0x93: case 0xA3: case 0xB3: case 0xC3: case 0xD3: case 0xE3: case 0xF3: r[n] -= 4; wr32(r[n], C.bank[m - 8]); break;
        case 0x06: C.mach = rd32(r[n]); r[n] += 4; break; case 0x16: C.macl = rd32(r[n]); r[n] += 4; break; case 0x26: C.pr = rd32(r[n]); r[n] += 4; break;
        case 0x56: C.fpul = rd32(r[n]); r[n] += 4; break; case 0x66: t = rd32(r[n]); r[n] += 4; set_fpscr(t); break; case 0xF6: C.dbr = rd32(r[n]); r[n] += 4; break;
        case 0x07: t = rd32(r[n]); r[n] += 4; set_sr(t); break; case 0x17: C.gbr = rd32(r[n]); r[n] += 4; break; case 0x27: C.vbr = rd32(r[n]); r[n] += 4; break; case 0x37: C.ssr = rd32(r[n]); r[n] += 4; break; case 0x47: C.spc = rd32(r[n]); r[n] += 4; break;
        case 0x87: case 0x97: case 0xA7: case 0xB7: case 0xC7: case 0xD7: case 0xE7: case 0xF7: C.bank[m - 8] = rd32(r[n]); r[n] += 4; break;
        default:
            if((op & 15) == 12) { int s = (int32_t)r[m]; if(s >= 0) r[n] <<= (s & 31); else if(!(s & 31)) r[n] = (uint32_t)((int32_t)r[n] >> 31); else r[n] = (uint32_t)((int32_t)r[n] >> ((~s & 31) + 1)); }
            else if((op & 15) == 13) { int s = (int32_t)r[m]; if(s >= 0) r[n] <<= (s & 31); else if(!(s & 31)) r[n] = 0; else r[n] >>= ((~s & 31) + 1); }
            else if((op & 15) == 15) { int32_t x = (int16_t)rd16(r[n]); r[n] += 2; x *= (int16_t)rd16(r[m]); r[m] += 2;
                if(C.sr & SR_S) { int64_t c = (int64_t)(int32_t)C.macl + x; if(c > 0x7FFFFFFF) { c = 0x7FFFFFFF; C.mach |= 1; } if(c < -0x80000000LL) { c = -0x80000000LL; C.mach |= 1; } C.macl = (uint32_t)c; }
                else { int64_t c = (int64_t)(((uint64_t)C.mach << 32) | C.macl) + x; C.mach = (uint32_t)((uint64_t)c >> 32); C.macl = (uint32_t)c; } }
            else bad_op(pc, op);
        }
        break;
    case 5: r[n] = rd32(r[m] + (op & 15) * 4); break;
    case 6:
        switch(op & 15) {
        case 0: r[n] = (uint32_t)(int32_t)(int8_t)rd8(r[m]); break; case 1: r[n] = (uint32_t)(int32_t)(int16_t)rd16(r[m]); break; case 2: r[n] = rd32(r[m]); break; case 3: r[n] = r[m]; break;
        case 4: t = (uint32_t)(int32_t)(int8_t)rd8(r[m]); r[m] += 1; r[n] = t; break; case 5: t = (uint32_t)(int32_t)(int16_t)rd16(r[m]); r[m] += 2; r[n] = t; break; case 6: t = rd32(r[m]); r[m] += 4; r[n] = t; break;
        case 7: r[n] = ~r[m]; break; case 8: t = r[m]; r[n] = (t & 0xFFFF0000u) | ((t & 0xFF) << 8) | ((t >> 8) & 0xFF); break; case 9: r[n] = (r[m] << 16) | (r[m] >> 16); break;
        case 10: t = 0u - r[m]; a = t - T; { uint32_t c = 0 < t || t < a; r[n] = a; SETT(c); } break;
        case 11: r[n] = 0u - r[m]; break; case 12: r[n] = r[m] & 0xFF; break; case 13: r[n] = r[m] & 0xFFFF; break; case 14: r[n] = (uint32_t)(int32_t)(int8_t)r[m]; break; case 15: r[n] = (uint32_t)(int32_t)(int16_t)r[m]; break;
        }
        break;
    case 7: r[n] += (uint32_t)(int32_t)(int8_t)op; break;
    case 8: {
        uint32_t d = op & 15; int32_t s = (int8_t)op;
        switch(n) {
        case 0: wr8(r[m] + d, r[0]); break; case 1: wr16(r[m] + d * 2, r[0]); break; case 4: r[0] = (uint32_t)(int32_t)(int8_t)rd8(r[m] + d); break; case 5: r[0] = (uint32_t)(int32_t)(int16_t)rd16(r[m] + d * 2); break;
        case 8: SETT(r[0] == (uint32_t)s); break;
        case 9: if(T) { C.pc = pc + 4 + (uint32_t)(s * 2); return; } break;
        case 11: if(!T) { C.pc = pc + 4 + (uint32_t)(s * 2); return; } break;
        case 13: t = T; C.pc = pc + 2; slot(); C.pc = t ? pc + 4 + (uint32_t)(s * 2) : pc + 4; return;
        case 15: t = T; C.pc = pc + 2; slot(); C.pc = !t ? pc + 4 + (uint32_t)(s * 2) : pc + 4; return;
        default: bad_op(pc, op);
        }
        break; }
    case 9: r[n] = (uint32_t)(int32_t)(int16_t)rd16(pc + 4 + (op & 0xFF) * 2); break;
    case 10: a = pc + 4 + (uint32_t)(((int32_t)(op << 20)) >> 19); BRANCH(a); return;
    case 11: a = pc + 4 + (uint32_t)(((int32_t)(op << 20)) >> 19); C.pr = pc + 4; BRANCH(a); return;
    case 12: {
        uint32_t i = op & 0xFF;
        switch(n) {
        case 0: wr8(C.gbr + i, r[0]); break; case 1: wr16(C.gbr + i * 2, r[0]); break; case 2: wr32(C.gbr + i * 4, r[0]); break;
        case 3: C.tra = i << 2; C.expevt = 0x160; C.spc = pc + 2; raise_at(0x100); return;
        case 4: r[0] = (uint32_t)(int32_t)(int8_t)rd8(C.gbr + i); break; case 5: r[0] = (uint32_t)(int32_t)(int16_t)rd16(C.gbr + i * 2); break; case 6: r[0] = rd32(C.gbr + i * 4); break;
        case 7: r[0] = (pc & ~3u) + 4 + i * 4; break;
        case 8: SETT(!(r[0] & i)); break; case 9: r[0] &= i; break; case 10: r[0] ^= i; break; case 11: r[0] |= i; break;
        case 12: SETT(!(rd8(C.gbr + r[0]) & i)); break; case 13: wr8(C.gbr + r[0], rd8(C.gbr + r[0]) & i); break; case 14: wr8(C.gbr + r[0], rd8(C.gbr + r[0]) ^ i); break; case 15: wr8(C.gbr + r[0], rd8(C.gbr + r[0]) | i); break;
        }
        break; }
    case 13: r[n] = rd32((pc & ~3u) + 4 + (op & 0xFF) * 4); break;
    case 14: r[n] = (uint32_t)(int32_t)(int8_t)op; break;
    case 15: fpu(pc, op); return;
    }
    C.pc = pc + 2;
}
#endif
