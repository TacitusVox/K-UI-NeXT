/* SPDX-License-Identifier: GPL-3.0-only
 * A host model of a Dreamcast start-up with the CD music reader's own GD
 * service (src/core/retail_gd.c, linked unchanged) behind the game's disc
 * calls. It runs the owner's program in place and prints each disc call. */
#include "sh4.h"
#include "kui/retail_gd.h"
#include "kui/vmu_native_lifetime.h"
#include <stdarg.h>
struct cpu C;
static uint8_t *ram, *vram, *aram, areg[0x11000], holly[0x4000], ocram[0x4000], flash[0x20000], *ip, *boot, *drv;
static long boot_n, drv_n, ip_n;
static uint32_t p4[0x40]; /* unused */
static uint32_t sq[16], ccr, qacr0 = 0x10, qacr1 = 0x10, tocr, tstr, tcor[3], tcnt0v[3], tcr[3], ipra, iprb, iprc, icr, mmucr, tcpr2;
static uint64_t tstart[3];
static uint32_t dmac[0x44 / 4 + 4];
static const char *dir;
static int opt_lowkeep = 1, opt_verbose, opt_cable = 0 /*0 VGA 2 RGB 3 TV*/, opt_stop = 1, opt_quiet_poll = 1, opt_raw; static const char *img; static uint32_t opt_lease, dumps[16]; static int ndump;
static uint64_t opt_max = 3000000000ull, opt_spc = 400000;
static uint32_t opt_region = 3, opt_btsp; static int opt_frees;
#define VBL 3333333ull
static void die(const char *f, ...) { va_list a; va_start(a, f); vfprintf(stdout, f, a); va_end(a); putchar('\n'); fflush(stdout); exit(2); }
/* ---- symbols of interest (address -> label), printed when reached ---- */
struct mark { uint32_t a; char name[48]; int args; uint32_t seen, max; } marks[512]; static int nmarks; static struct { uint32_t pr, sp, a, r4, r5; } rets[64]; static int nret; static uint32_t rmark[32]; static char rname[32][24]; static int nrm; static uint32_t heap_live, heap_peak;
static uint8_t *markmap; /* one byte per halfword of RAM */
static uint32_t inst_ring[64]; static unsigned ringp;
void bad_op(uint32_t pc, uint32_t op) { printf("BAD OP %04X at %08X pr %08X n %llu\n", op, pc, C.pr, (unsigned long long)C.n); for(int i = 0; i < 64; i++) printf("%08X ", inst_ring[(ringp + i) & 63]); puts(""); exit(3); }
/* ---- interrupts ---- */
static uint32_t istnrm, istext, isterr; /* Holly */
static uint64_t next_vbl, vbl_n, next_vout; static uint32_t frame;
struct ev { uint64_t at; uint32_t bits; } evs[32];
static void later(uint64_t d, uint32_t bits) { for(int i = 0; i < 32; i++) if(!evs[i].bits) { evs[i].at = C.n + d; evs[i].bits = bits; return; } istnrm |= bits; }
static uint32_t hr(uint32_t o) { uint32_t v; memcpy(&v, holly + (o - 0x5F6000), 4); return v; }
static void hw(uint32_t o, uint32_t v) { memcpy(holly + (o - 0x5F6000), &v, 4); }
/* ---- low area watch ---- */
static uint32_t lo_w, lo_r; static uint32_t lo_wpc[64], lo_wad[64], lo_rpc[64], lo_rad[64]; static int nlw, nlr; static int watch_on;
static void low_note(uint32_t p, int w) {
    uint32_t pc = C.pc;
    if(w) { lo_w++; for(int i = 0; i < nlw; i++) if(lo_wpc[i] == pc) return; if(nlw < 64) { lo_wpc[nlw] = pc; lo_wad[nlw++] = p; } }
    else { lo_r++; for(int i = 0; i < nlr; i++) if(lo_rpc[i] == pc) return; if(nlr < 64) { lo_rpc[nlr] = pc; lo_rad[nlr++] = p; } }
}
static int in_dma, opt_scd, opt_codew; static uint32_t rwatch[16], wwatch[16]; static int nrw, nww; static uint32_t scd_n;
static uint32_t rw_n; static uint32_t cw_pc[256], cw_ad[256]; static int ncw;
static uint32_t ls_lo, ls_n, ls_w, ls_r; /* the reader's lease, watched from the heap start on: the game's own accesses and its transfers */
static void code_read(uint32_t p) { uint32_t pc = C.pc & 0xFFFFFF; if(pc >= 0x0B1000 && pc < 0x0B2400) pc = C.pr & 0xFFFFFF; for(int i = 0; i < ncw; i++) if(cw_pc[i] == pc) return; if(ncw < 256) { cw_pc[ncw] = pc; cw_ad[ncw++] = p; } }
static inline uint8_t *ramp(uint32_t p, int w) {
    if(watch_on && !in_dma && p - 0x0C004000u < 0x4000u) low_note(p | 0x80000000u, w);
    if(watch_on > 1 && !in_dma && p - 0x0C000000u < 0x4000u) low_note(p | 0x80000000u, w);
    if(!in_dma && nrw && !w) for(int i = 0; i < nrw; i++) if((p & 0xFFFFFC) == rwatch[i]) { rw_n++; printf("%10.2f ms  READ of watched %08X by pc %08X pr %08X\n", C.n / 200000.0, p, C.pc, C.pr); }
    if(!in_dma && nww && w) for(int i = 0; i < nww; i++) if((p & 0xFFFFFC) == wwatch[i]) printf("%10.2f ms  WRITE of watched %08X by pc %08X pr %08X\n", C.n / 200000.0, p, C.pc, C.pr);
    if(opt_codew && !in_dma && (p & 0xFFFFFF) >= 0x10000 && (p & 0xFFFFFF) < 0xB7000) { uint32_t d = (p & 0xFFFFFF) - (C.pc & 0xFFFFFF); if(w) printf("%10.2f ms  CODE WRITE %08X by pc %08X\n", C.n / 200000.0, p, C.pc); else if(d > 1100u) code_read(p); }
    if(ls_n && p - ls_lo < ls_n) { if(w) ls_w++; else ls_r++; }
    return ram + (p & 0xFFFFFF);
}
/* ---- maple ---- */
static uint32_t maple_polls; static struct { double a, b; uint32_t m; } btn[64]; static int nbtn; static double btn_every, btn_from; static uint32_t btn_mask = 0x0C;
static uint32_t buttons(void) { double ms = C.n / 200000.0; uint32_t v = 0xFFFF; for(int i = 0; i < nbtn; i++) if(ms >= btn[i].a && ms < btn[i].b) v &= ~btn[i].m; if(btn_every > 0 && ms > btn_from) { double k = (ms - btn_from) / btn_every; if(k - (long)k < 0.08) v &= ~btn_mask; } return v; }
static void maple(void) {
    uint32_t p = hr(0x5F6C04) & 0x1FFFFFFF; in_dma = 1; maple_polls++;
    for(int guard = 0; guard < 64; guard++) {
        uint32_t h; memcpy(&h, ram + (p & 0xFFFFFF), 4); uint32_t dst; memcpy(&dst, ram + ((p + 4) & 0xFFFFFF), 4);
        uint32_t len = h & 0xFF, port = (h >> 16) & 3, pat = (h >> 8) & 7;
        if(pat == 0) {
            uint32_t f; memcpy(&f, ram + ((p + 8) & 0xFFFFFF), 4); uint32_t cmd = f & 0xFF, ap = (f >> 8) & 0xFF; uint8_t *o = ram + (dst & 0xFFFFFF);
            uint32_t w = 0xFFFFFFFF;
            if(port == 0 && (ap & 0x3F) == 0x20) {
                if(cmd == 1 || cmd == 2) { memset(o, 0, 116); w = 5 | (0x00u << 8) | (ap << 16) | (28u << 24); w = 5 | ((ap & 0xC0) << 8) | (((ap & 0xC0) | 0x20) << 16) | (28u << 24); uint32_t fn = 0x01000000, fd = 0xFE060F00; memcpy(o + 4, &fn, 4); memcpy(o + 8, &fd, 4); o[20] = 0xFF; o[21] = 0; memcpy(o + 22, "Dreamcast Controller          ", 30); memcpy(o + 52, "Produced By or Under License From SEGA ENTERPRISES,LTD.     ", 60); }
                else if(cmd == 9) { memset(o, 0, 16); w = 8 | ((ap & 0xC0) << 8) | (((ap & 0xC0) | 0x20) << 16) | (3u << 24); uint32_t fn = 0x01000000; memcpy(o + 4, &fn, 4); { uint32_t bv = buttons(); o[8] = (uint8_t)bv; o[9] = (uint8_t)(bv >> 8); } o[10] = 0; o[11] = 0; o[12] = o[13] = o[14] = o[15] = 0x80; }
                else w = 7 | (ap << 16);
            }
            memcpy(o, &w, 4); p += 8 + (len + 1) * 4;
        } else p += 8;
        if(h >> 31) break;
    }
    in_dma = 0; later(20000, 1u << 12);
}
/* ---- TA ---- */
static uint32_t ta_list = 7, ta_fifo; static void ta_para(const uint32_t *w) {
    uint32_t t = w[0] >> 29;
    ta_fifo++;
    if(t == 0) { static const uint8_t b[8] = {7, 8, 9, 10, 21, 7, 7, 7}; later(2000, 1u << b[ta_list & 7]); ta_list = 7; }
    else if((t == 4 || t == 1 || t == 5) && ta_list == 7) ta_list = (w[0] >> 24) & 7;
}
/* ---- bus ---- */
static uint32_t tcnt(int i) {
    static const uint32_t dv[8] = {16, 64, 256, 1024, 4096, 16, 16, 16};
    if(!(tstr >> i & 1)) return tcnt0v[i];
    uint64_t e = (C.n - tstart[i]) / dv[tcr[i] & 7]; if(e <= tcnt0v[i]) return (uint32_t)(tcnt0v[i] - e);
    e -= (uint64_t)tcnt0v[i] + 1; tcr[i] |= 0x100; return (uint32_t)(tcor[i] - e % ((uint64_t)tcor[i] + 1));
}
static void tset(int i, uint32_t v) { tcnt0v[i] = v; tstart[i] = C.n; }
static void g2dma(int ch) { uint32_t b = 0x5F7800 + 0x20 * ch, dst = hr(b), src = hr(b + 4), len = hr(b + 8) & 0x1FFFFFF, d = hr(b + 12);
    dst &= 0x1FFFFFFF; src &= 0x1FFFFFFF; in_dma = 1;
    for(uint32_t i = 0; i < len; i += 4) { if(d & 1) wr32(src + i, rd32(dst + i)); else wr32(dst + i, rd32(src + i)); }
    in_dma = 0; hw(b + 24, 0); later(len * 8 + 1000, 1u << (15 + ch)); }
static uint32_t unk_r, unk_w; static int unk_shown;
static void unk(uint32_t a, int w, uint32_t v) { if(w) unk_w++; else unk_r++; if(opt_verbose && unk_shown < 200) { unk_shown++; printf("  [io %s %08X %08X pc %08X]\n", w ? "w" : "r", a, v, C.pc); } }
static uint32_t io_r(uint32_t p) {
    if(p >= 0x5F6000 && p < 0x5FA000) {
        switch(p & ~3u) {
        case 0x5F6900: return istnrm | (istext ? 1u << 30 : 0) | (isterr ? 1u << 31 : 0);
        case 0x5F6904: return istext; case 0x5F6908: return isterr;
        case 0x5F6C18: return 0; case 0x5F6808: return 0; case 0x5F6820: return 0;
        case 0x5F688C: return 0; /* FIFO status */
        case 0x5F689C: return 0xB; /* SBREV */
        case 0x5F7418: return 0; case 0x5F709C: return 0x50; case 0x5F7018: return 0x50;
        case 0x5F7818: case 0x5F7838: case 0x5F7858: case 0x5F7878: return 0;
        case 0x5F7C18: return 0;
        case 0x5F8000: return 0x17FD11DB; case 0x5F8004: return 0x11;
        case 0x5F810C: { uint64_t f = C.n - (next_vbl - VBL); uint32_t line = (uint32_t)(f * 525 / VBL) % 525; return line | ((frame & 1) << 10) | (line >= 480 ? 1u << 13 : 0); }
        }
        return hr(p & ~3u);
    }
    if(p >= 0x700000 && p < 0x711000) {
        if((p & ~3u) == 0x710000) return (uint32_t)((0x5A000000u + C.n / 200000000ull) >> 16);
        if((p & ~3u) == 0x710004) return (uint32_t)((0x5A000000u + C.n / 200000000ull) & 0xFFFF);
        uint32_t v; memcpy(&v, areg + ((p & ~3u) - 0x700000), 4); return v;
    }
    if(p >= 0x200000 && p < 0x220000) { uint32_t v; memcpy(&v, flash + ((p & ~3u) - 0x200000), 4); return v; }
    if(p < 0x200000) return 0;
    unk(p, 0, 0); return 0;
}
static void arm_reset_seen(void);
static void io_w(uint32_t p, uint32_t v, int sz) {
    if(p >= 0x5F6000 && p < 0x5FA000) {
        switch(p) {
        case 0x5F6900: istnrm &= ~v; return; case 0x5F6908: isterr &= ~v; return;
        case 0x5F6C18: hw(p, v); if((v & 1) && (hr(0x5F6C14) & 1)) maple(); return;
        case 0x5F6808: if(v & 1) { uint32_t src = dmac[8], len = hr(0x5F6804), dst = hr(0x5F6800) & 0x1FFFFFFF; in_dma = 1; if(!len) len = 0x1000000;
                for(uint32_t i = 0; i < len; i += 32) { uint32_t w[8]; for(int k = 0; k < 8; k++) w[k] = rd32(src + i + 4 * k); if((dst & 0x1F800000) == 0x10000000) ta_para(w); else if((dst & 0x1E000000) == 0x10000000) { for(int k = 0; k < 8; k++) wr32(0xA4000000 | ((dst + i + 4 * k) & 0x7FFFFF), w[k]); } }
                in_dma = 0; dmac[8] = src + len; dmac[11] |= 2; dmac[10] = 0; hw(0x5F6804, 0); later(len / 2 + 500, 1u << 19); } return;
        case 0x5F6820: if(v & 1) later(1000, 1u << 20); return;
        case 0x5F7818: case 0x5F7838: case 0x5F7858: case 0x5F7878: if(v & 1) g2dma((int)((p - 0x5F7818) / 0x20)); return;
        case 0x5F7C18: if(v & 1) later(1000, 1u << 11); return;
        case 0x5F8014: later(300000, 1u << 0); later(310000, 1u << 1); later(320000, 1u << 2); hw(p, v); return;
        case 0x5F8144: hw(p, v); ta_list = 7; return;
        }
        if(sz == 4) hw(p & ~3u, v); else memcpy(holly + (p - 0x5F6000), &v, (size_t)sz);
        return;
    }
    if(p >= 0x700000 && p < 0x711000) { memcpy(areg + (p - 0x700000), &v, (size_t)sz); if((p & ~3u) == 0x702C00) arm_reset_seen(); return; }
    unk(p, 1, v);
}
static uint32_t p4_r(uint32_t a) {
    a |= 0xE0000000u; 
    if(a < 0xE4000000u) return sq[(a >> 2) & 15];
    if(a < 0xFC000000u) return 0; /* cache/TLB arrays */
    switch(a & 0xFFFFFFFCu) {
    case 0xFF00001C: return ccr; case 0xFF000010: return mmucr; case 0xFF000024: return C.expevt; case 0xFF000028: return C.intevt; case 0xFF000020: return C.tra;
    case 0xFF000030: return 0x040205C1; case 0xFF000038: return qacr0; case 0xFF00003C: return qacr1; case 0xFF000044: return 0x110;
    case 0xFFD80000: return tocr; case 0xFFD80004: return tstr; case 0xFFD80008: return tcor[0]; case 0xFFD8000C: return tcnt(0); case 0xFFD80010: tcnt(0); return tcr[0];
    case 0xFFD80014: return tcor[1]; case 0xFFD80018: return tcnt(1); case 0xFFD8001C: tcnt(1); return tcr[1]; case 0xFFD80020: return tcor[2]; case 0xFFD80024: return tcnt(2); case 0xFFD80028: tcnt(2); return tcr[2];
    case 0xFFD00000: return icr; case 0xFFD00004: return ipra; case 0xFFD00008: return iprb; case 0xFFD0000C: return iprc;
    case 0xFF800030: return (uint32_t)opt_cable << 8; case 0xFF80002C: return (uint32_t)opt_cable << 8;
    case 0xFFE80010: return 0x60; case 0xFFE8001C: return 0; case 0xFFE00010: return 0x84;
    }
    if(a >= 0xFFA00000u && a < 0xFFA00044u) return dmac[(a - 0xFFA00000u) / 4];
    if((a >> 16) == 0xFFC8) return 0; /* RTC */
    if((a >> 16) == 0xFFC0 || (a >> 16) == 0xFF80 || (a >> 16) == 0xFFE8 || (a >> 16) == 0xFFE0 || (a >> 16) == 0xFF20 || (a >> 16) == 0xFF00) return 0;
    unk(a, 0, 0); return 0;
}
static uint32_t serial_w, serial_pc;
static void p4_w(uint32_t a, uint32_t v) {
    a |= 0xE0000000u;
    if((a >> 16) == 0xFFE0 || (a >> 16) == 0xFFE8 || (a & ~3u) == 0xFF80002Cu) { if(!serial_w++) serial_pc = C.pc; if(serial_w < 13) printf("%10.2f ms  serial/port write %08X = %X by pc %08X pr %08X\n", C.n / 200000.0, a, v, C.pc, C.pr); }
    if(a < 0xE4000000u) { sq[(a >> 2) & 15] = v; return; }
    if(a < 0xFC000000u) return;
    switch(a & 0xFFFFFFFCu) {
    case 0xFF00001C: ccr = v; return; case 0xFF000010: mmucr = v; if(v & 1) printf("  MMU ON at %08X\n", C.pc); return; case 0xFF000024: C.expevt = v; return; case 0xFF000028: C.intevt = v; return;
    case 0xFF000038: qacr0 = v; return; case 0xFF00003C: qacr1 = v; return;
    case 0xFFD80000: tocr = v; return;
    case 0xFFD80004: for(int i = 0; i < 3; i++) if(((tstr ^ v) >> i) & 1) { uint32_t x = tcnt(i); tcnt0v[i] = x; tstart[i] = C.n; } tstr = v; return;
    case 0xFFD80008: tcor[0] = v; return; case 0xFFD8000C: tset(0, v); return; case 0xFFD80010: { uint32_t x = tcnt(0); tset(0, x); tcr[0] = (v & 0xFF) | (tcr[0] & v & 0x100); return; }
    case 0xFFD80014: tcor[1] = v; return; case 0xFFD80018: tset(1, v); return; case 0xFFD8001C: { uint32_t x = tcnt(1); tset(1, x); tcr[1] = (v & 0xFF) | (tcr[1] & v & 0x100); return; }
    case 0xFFD80020: tcor[2] = v; return; case 0xFFD80024: tset(2, v); return; case 0xFFD80028: { uint32_t x = tcnt(2); tset(2, x); tcr[2] = (v & 0xFF) | (tcr[2] & v & 0x100); return; }
    case 0xFFD00000: icr = v; return; case 0xFFD00004: ipra = v; return; case 0xFFD00008: iprb = v; return; case 0xFFD0000C: iprc = v; return;
    }
    if(a >= 0xFFA00000u && a < 0xFFA00044u) { dmac[(a - 0xFFA00000u) / 4] = v; return; }
}
static inline int is_ram(uint32_t p) { return (p & 0x1C000000u) == 0x0C000000u; }
static inline int is_p4(uint32_t a) { return a >= 0xE0000000u || (a & 0x1F000000u) == 0x1F000000u; }
static inline uint8_t *mem(uint32_t a, int w) {
    if((a & 0xFC000000u) == 0x7C000000u) return ocram + (((a >> 12) & 0x2000) | (a & 0x1FFF));
    uint32_t p = a & 0x1FFFFFFFu;
    if(is_ram(p)) return ramp(p, w);
    if((p & 0x1C000000u) == 0x04000000u) return vram + (p & 0x7FFFFF);
    if(p >= 0x00800000u && p < 0x01000000u) return aram + (p & 0x1FFFFF);
    return NULL;
}
uint32_t fetch16(uint32_t a) { uint32_t p = a & 0x1FFFFFFFu; if(!is_ram(p)) die("FETCH outside RAM: pc %08X pr %08X n %llu", a, C.pr, (unsigned long long)C.n); uint16_t v; memcpy(&v, ram + (p & 0xFFFFFF), 2); return v; }
uint32_t rd8(uint32_t a) { if(a < 0xE0000000u) { uint8_t *m = mem(a, 0); if(m) return *m; if(!is_p4(a)) return (io_r(a & 0x1FFFFFFF) >> ((a & 3) * 8)) & 0xFF; } return (p4_r(a) >> ((a & 3) * 8)) & 0xFF; }
uint32_t rd16(uint32_t a) { if(a & 1) die("UNALIGNED r16 %08X pc %08X pr %08X", a, C.pc, C.pr); if(a < 0xE0000000u) { uint8_t *m = mem(a, 0); uint16_t v; if(m) { memcpy(&v, m, 2); return v; } if(!is_p4(a)) return (io_r(a & 0x1FFFFFFF) >> ((a & 2) * 8)) & 0xFFFF; } uint32_t v = p4_r(a); return v & 0xFFFF; }
uint32_t rd32(uint32_t a) { if(a & 3) die("UNALIGNED r32 %08X pc %08X pr %08X", a, C.pc, C.pr); if(a < 0xE0000000u) { uint8_t *m = mem(a, 0); uint32_t v; if(m) { memcpy(&v, m, 4); return v; } if(!is_p4(a)) return io_r(a & 0x1FFFFFFF); } return p4_r(a); }
void wr8(uint32_t a, uint32_t v) { if(a < 0xE0000000u) { uint8_t *m = mem(a, 1); if(m) { *m = (uint8_t)v; return; } if(!is_p4(a)) { io_w(a & 0x1FFFFFFF, v & 0xFF, 1); return; } } p4_w(a, v & 0xFF); }
void wr16(uint32_t a, uint32_t v) { if(a & 1) die("UNALIGNED w16 %08X pc %08X pr %08X", a, C.pc, C.pr); if(a < 0xE0000000u) { uint8_t *m = mem(a, 1); uint16_t x = (uint16_t)v; if(m) { memcpy(m, &x, 2); return; } if(!is_p4(a)) { io_w(a & 0x1FFFFFFF, x, 2); return; } } p4_w(a, v & 0xFFFF); }
void wr32(uint32_t a, uint32_t v) { if(a & 3) die("UNALIGNED w32 %08X pc %08X pr %08X", a, C.pc, C.pr); if(a < 0xE0000000u) { uint8_t *m = mem(a, 1); if(m) { memcpy(m, &v, 4); return; } if(!is_p4(a)) { uint32_t p = a & 0x1FFFFFFF; if((p & 0x1F800000) == 0x10000000) { static uint32_t w[8]; w[(p >> 2) & 7] = v; if(((p >> 2) & 7) == 7) ta_para(w); return; } if((p & 0x1E000000) == 0x10000000) { memcpy(vram + (p & 0x7FFFFC), &v, 4); return; } io_w(p, v, 4); return; } } p4_w(a, v); }
void sq_pref(uint32_t a) {
    if((a & 0xFC000000u) != 0xE0000000u) return;
    uint32_t q = (a & 0x20) ? qacr1 : qacr0, dst = (a & 0x03FFFFE0u) | ((q & 0x1C) << 24), *w = sq + ((a & 0x20) ? 8 : 0);
    if((dst & 0x1F800000) == 0x10000000) { ta_para(w); return; }
    for(int i = 0; i < 8; i++) wr32(0xA0000000u | (dst + 4 * i), w[i]);
}
/* ---- the disc ---- */
struct file { char name[24]; uint32_t lba, bytes; uint8_t *data; } files[64]; static int nfiles;
static union kui_retail_slot tracks[100]; static uint32_t ntracks; static uint32_t root_lba = 45020;
static uint32_t readback[64]; 
static void both16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void both32(uint8_t *p, uint32_t v) { for(int i = 0; i < 4; i++) { p[i] = (uint8_t)(v >> (8 * i)); p[7 - i] = (uint8_t)(v >> (8 * i)); } }
static uint8_t *dirent_(uint8_t *p, const char *n, int nl, uint32_t lba, uint32_t bytes, int d) { int l = 33 + nl + !(nl & 1); memset(p, 0, (size_t)l); p[0] = (uint8_t)l; both32(p + 2, lba); both32(p + 10, bytes); p[18] = 100; p[19] = 9; p[20] = 1; p[25] = d ? 2 : 0; both16(p + 28, 1); p[32] = (uint8_t)nl; memcpy(p + 33, n, (size_t)nl); return p + l; }
static void sector(uint32_t lba, uint8_t *o) {
    memset(o, 0, 2048);
    if(lba >= 45000 && lba < 45016) { memcpy(o, ip + (lba - 45000) * 2048, 2048); return; }
    if(lba == 45016) { o[0] = 1; memcpy(o + 1, "CD001", 5); o[6] = 1; memset(o + 8, ' ', 64); memcpy(o + 40, "SCOOTER", 7); both32(o + 80, 504150); both16(o + 120, 1); both16(o + 124, 1); both16(o + 128, 2048); both32(o + 132, 10); uint32_t v = 45018; memcpy(o + 140, &v, 4); o[148] = 0; o[149] = 0; o[150] = 0xAF; o[151] = 0xDB; dirent_(o + 156, "\0", 1, root_lba, 2048, 1); return; }
    if(lba == 45017) { o[0] = 255; memcpy(o + 1, "CD001", 5); o[6] = 1; return; }
    if(lba == root_lba) { uint8_t *p = o; p = dirent_(p, "\0", 1, root_lba, 2048, 1); p = dirent_(p, "\1", 1, root_lba, 2048, 1); for(int i = 0; i < nfiles; i++) { char b[32]; snprintf(b, sizeof b, "%s;1", files[i].name); p = dirent_(p, b, (int)strlen(b), files[i].lba, files[i].bytes, 0); } return; }
    for(int i = 0; i < nfiles; i++) if(lba >= files[i].lba && lba < files[i].lba + (files[i].bytes + 2047) / 2048) { if(files[i].data) { uint32_t at = (lba - files[i].lba) * 2048, n = files[i].bytes - at; memcpy(o, files[i].data + at, n > 2048 ? 2048 : n); } return; }
}
static const char *where(uint32_t lba) { static char b[64]; if(lba >= 45000 && lba < 45016) return "IP.BIN"; if(lba == 45016) return "volume descriptor"; if(lba == root_lba) return "root directory"; for(int i = 0; i < nfiles; i++) if(lba >= files[i].lba && lba < files[i].lba + (files[i].bytes + 2047) / 2048) { snprintf(b, sizeof b, "%s+%u", files[i].name, (lba - files[i].lba)); return b; } for(uint32_t i = 0; i < ntracks; i++) if(lba >= tracks[i].track.start_lba && lba < tracks[i].track.end_lba) { snprintf(b, sizeof b, "track %u%s", i + 1, tracks[i].track.control & 4 ? "" : " (audio)"); return b; } return "NO TRACK"; }
/* ---- the reader's GD service ---- */
static struct kui_retail_gd gd; static uint64_t rd_next; static uint32_t rd_done; static uint32_t requests, polls, servers; static uint32_t stops;
static int map_refused; static uint32_t map_addr, map_bytes;
static uint8_t *g_map(void *u, uint32_t a, uint32_t n, int w) {
    (void)u;
    if((unsigned)w >= 0x40u && (unsigned)w <= 0x60u && !is_ram(a & 0x1FFFFFFF)) { map_refused = 1; map_addr = a; map_bytes = n; return NULL; } /* sound map: not modelled */
    if(a < 0x8C008000u || a >= 0x8D000000u || !n || n > 0x8D000000u - a) { map_refused = 2; map_addr = a; map_bytes = n; return NULL; }
    if(a < 0x8C008000u && a + n > 0x8C004000u) { map_refused = 3; map_addr = a; map_bytes = n; return NULL; }
    return ram + (a & 0xFFFFFF);
}
static int g_check(void *u, uint32_t lba, uint32_t n, uint32_t b) { (void)u; for(uint32_t i = 0; i < ntracks; i++) if(lba >= tracks[i].track.start_lba && lba < tracks[i].track.end_lba) return (n > tracks[i].track.end_lba - lba || (b == 2048) != !!(tracks[i].track.control & 4)) ? -1 : 0; return -1; }
static int g_read(void *u, uint32_t a, uint32_t b, uint32_t c, void *d) { (void)u; (void)a; (void)b; (void)c; (void)d; return -1; }
static uint8_t *dst(uint32_t a) { return ram + (a & 0xFFFFFF); }
static void gd_tick(void) {
    if(!gd.pending || (gd.command != KUI_GD_PIOREAD && gd.command != KUI_GD_DMAREAD)) return;
    if(C.n < rd_next) return;
    rd_next = C.n + opt_spc; uint8_t b[2048]; sector(gd.lba + rd_done, b); memcpy(dst(gd.destination + rd_done * 2048), b, 2048); rd_done++;
    kui_retail_gd_progress(&gd, rd_done, 0);
}
static uint32_t peek(uint32_t a) { uint32_t v; memcpy(&v, ram + (a & 0xFFFFFC), 4); return v; }
static const char *cmdname(uint32_t c) { switch(c) { case 16: return "PIOREAD"; case 17: return "DMAREAD"; case 18: return "GETTOC"; case 19: return "GETTOC2"; case 20: return "PLAY tracks"; case 21: return "PLAY sectors"; case 22: return "PAUSE"; case 23: return "RELEASE"; case 24: return "INIT"; case 27: return "SEEK"; case 28: return "DMAREAD_STREAM (28)"; case 29: return "NOP"; case 30: return "REQ_MODE"; case 31: return "SET_MODE"; case 33: return "STOP"; case 34: return "GETSCD"; case 35: return "GETSES"; case 36: return "REQ_STAT"; case 37: return "PIOREAD_STREAM"; case 38: return "DMAREAD_STREAM_EX"; case 39: return "PIOREAD_STREAM_EX"; case 40: return "GET_VERS"; } return "?"; }
static uint32_t caller_guess(void) { /* walk the stack for return addresses into the game above the disc library */ static char dummy; (void)dummy; return 0; }
static void backtrace(void) { uint32_t s = C.r[15]; int k = 0; printf("      from"); for(uint32_t a = s; a < s + 0x400 && k < 12; a += 4) { uint32_t v = peek(a); if((v & 0xFF000001u) == 0x8C000000u && v >= 0x8C010000u && v < 0x8C0E0000u) { uint16_t c; memcpy(&c, ram + ((v - 4) & 0xFFFFFF), 2); if((c & 0xF0FF) == 0x400B || (c >> 12) == 0xB || (c & 0xF0FF) == 0x0003) { if(v >= 0x8C042000u && v < 0x8C04F000u) continue; printf(" %08X", v); k++; } } } puts(""); }
static int need_poll; static uint32_t lastpoll_tok, lastpoll_res = 99; 
static void gd_call(int c0) {
    uint32_t r4 = C.r[4], r5 = C.r[5], r6 = C.r[6], fn = C.r[7]; int32_t res; (void)c0;
    double ms = C.n / 200000.0;
    if(!c0 && r6 == 0xFFFFFFFFu) { printf("%10.2f ms  fn r6=-1 r7=%u from %08X -> 0\n", ms, fn, C.pr); C.r[0] = 0; C.pc = C.pr; return; }
    uint32_t p[4] = {0, 0, 0, 0}; if(fn == 0 && r5) for(int i = 0; i < 4; i++) p[i] = is_ram(r5 & 0x1FFFFFFF) ? peek(r5 + 4 * i) : 0xDEAD;
    map_refused = 0;
    res = kui_retail_gd_dispatch(&gd, r4, r5, 0, fn);
    int quiet = 0;
    if(fn == 0) {
        requests++; if(r4 == 34) scd_n++; if(requests == 22) printf("%10.2f ms  request 22: the game has written %u times into the low area\n", C.n / 200000.0, lo_w);
        if(r4 == 34 && !opt_scd && scd_n > 2 && res) goto after; 
        need_poll = 1;
        printf("%10.2f ms  REQ #%u cmd %u %s", ms, (unsigned)gd.token + (res ? 0 : 1), r4, cmdname(r4));
        if(r4 == 16 || r4 == 17) printf(" fad %u (lba %u, %s) n %u dest %08X w3 %u", p[0], p[0] - 150, where(p[0] - 150), p[1], p[2], p[3]);
        else if(r5) printf(" {%08X %08X %08X %08X}", p[0], p[1], p[2], p[3]);
        printf(" -> %d%s\n", res, res ? "" : "  *** REFUSED BY THE READER"); backtrace();
        if(map_refused) printf("      map refused: way %d address %08X bytes %u\n", map_refused, map_addr, map_bytes);
        after: rd_done = 0; rd_next = C.n + 200000 + opt_spc;
    } else if(fn == 1) { polls++; if(need_poll) { need_poll = 0; printf("      its first status poll: buffer %08X from %08X\n", r5, C.pr); } quiet = (r4 == lastpoll_tok && (uint32_t)res == lastpoll_res); lastpoll_tok = r4; lastpoll_res = (uint32_t)res; if(!quiet && !opt_quiet_poll) printf("%10.2f ms  poll #%u -> %d {%u %u %u %u} buf %08X from %08X\n", ms, r4, res, peek(r5), peek(r5 + 4), peek(r5 + 8), peek(r5 + 12), r5, C.pr); }
    else if(fn == 2) servers++;
    else printf("%10.2f ms  fn %u r4 %08X r5 %08X -> %d (buf %08X %08X) from %08X\n", ms, fn, r4, r5, res, is_ram(r4 & 0x1FFFFFFF) ? peek(r4) : 0, is_ram(r4 & 0x1FFFFFFF) ? peek(r4 + 4) : 0, C.pr);
    const char *why = NULL;
    if(gd.error == KUI_GD_ERROR_IO) why = "IMAGE READ FAILED"; else if(fn == 0 && !gd.command && res == 0) why = "GD REQUEST REJECTED";
    else if(res < 0 && (fn > 10 || fn == 5 || fn == 6 || fn == 7)) why = "GD FUNCTION UNSUPPORTED";
    if(why) { stops++; printf("%10.2f ms  === THE READER STOPS HERE: %s (function %u, r4 %08X, r5 %08X)\n", ms, why, fn, r4, r5); if(opt_stop) { fflush(stdout); C.sleeping = 9; } }
    C.r[0] = (uint32_t)res; C.pc = C.pr;
}
static void sys_call(uint32_t pc) {
    uint32_t r4 = C.r[4], r5 = C.r[5], r6 = C.r[6], r7 = C.r[7]; int32_t res = 0; double ms = C.n / 200000.0;
    if(pc == 0x8C003D00u) { /* flash */
        static const uint32_t pt[5][2] = {{0x1A000, 0x2000}, {0x18000, 0x2000}, {0x1C000, 0x4000}, {0x10000, 0x8000}, {0, 0x10000}};
        if(r7 == 0) { if(r4 < 5) { wr32(r5, pt[r4][0]); wr32(r5 + 4, pt[r4][1]); } else res = -1; }
        else if(r7 == 1) { for(uint32_t i = 0; i < r6; i++) wr8(r5 + i, flash[(r4 + i) & 0x1FFFF]); res = (int32_t)r6; }
        else res = r7 == 2 ? (int32_t)r6 : 0;
        if(opt_verbose) printf("%10.2f ms  flash fn %u %08X %08X %u -> %d from %08X\n", ms, r7, r4, r5, r6, res, C.pr);
    } else if(pc == 0x8C003C00u) { printf("%10.2f ms  sysinfo fn %u from %08X\n", ms, r7, C.pr); if(r7 == 3) res = 0x0C000068; if(r7 == 0) { for(int i = 0; i < 24; i++) wr8(0x8C000068 + i, flash[0x1A056 + i]); } }
    else if(pc == 0x8C003B80u) { if(C.r[1] == 0) res = (int32_t)0xA0100020; else res = 0; }
    else if(pc == 0x8C000800u) { printf("%10.2f ms  === MENU VECTOR (8C0000E0) r4 %08X from %08X\n", ms, r4, C.pr); backtrace(); C.sleeping = 9; }
    C.r[0] = (uint32_t)res; C.pc = C.pr;
}
/* ---- AICA stand-in: the ARM side is not run. ---- */
static uint32_t arm_resets; static void arm_reset_seen(void) { arm_resets++; }
/* ---- interrupts ---- */
static void poll_irq(void) {
    if(C.n >= next_vbl) { next_vbl += VBL; next_vout = C.n + 300000; frame++; istnrm |= 1u << 3; }
    if(next_vout && C.n >= next_vout) { next_vout = 0; istnrm |= 1u << 4; if((hr(0x5F6C10) & 1) && (hr(0x5F6C14) & 1)) maple(); }
    for(int i = 0; i < 32; i++) if(evs[i].bits && C.n >= evs[i].at) { istnrm |= evs[i].bits; evs[i].bits = 0; }
    gd_tick();
    if(C.sr & SR_BL) return;
    uint32_t im = (C.sr >> 4) & 15, best = 0, code = 0;
    if((istnrm & hr(0x5F6930)) && 6 > best) { best = 6; code = 0x320; }
    if((istnrm & hr(0x5F6920)) && 4 > best) { best = 4; code = 0x360; }
    if((istnrm & hr(0x5F6910)) && 2 > best) { best = 2; code = 0x3A0; }
    for(int i = 0; i < 3; i++) if(tstr >> i & 1) { tcnt(i); uint32_t pr = (ipra >> (12 - 4 * i)) & 15; if((tcr[i] & 0x120) == 0x120 && pr > best) { best = pr; code = 0x400 + 0x20 * (uint32_t)i; } }
    if(best > im) { C.sleeping = C.sleeping == 1 ? 0 : C.sleeping; C.intevt = code; C.spc = C.pc; raise_at(0x600); }
}
static uint8_t *slurp(const char *n, long *len) { char b[1024]; snprintf(b, sizeof b, "%s/%s", dir, n); FILE *f = fopen(b, "rb"); if(!f) die("no %s", b); fseek(f, 0, 2); *len = ftell(f); rewind(f); uint8_t *p = malloc((size_t)*len + 16); if(fread(p, 1, (size_t)*len, f) != (size_t)*len) die("read %s", b); fclose(f); return p; }
static void add_mark(char *s) { struct mark *m = &marks[nmarks++]; char *e; m->a = (uint32_t)strtoul(s, &e, 16); m->max = 3; if(*e == ':') { snprintf(m->name, sizeof m->name, "%s", e + 1); char *c = strchr(m->name, ','); if(c) { *c = 0; m->max = (uint32_t)atoi(c + 1); } } markmap[(m->a & 0xFFFFFF) >> 1] = 1; }
/* -frees: the reader's own test of every block that the game gives back (vmu_native_lifetime.h, unchanged), on the
 * model's memory. The pool and the reader's part of it are the ones that -lease set. Second reader, 25 December 2026. */
static bool heap_word(void *x, uint32_t at, uint32_t *v) { (void)x; *v = peek(at | 0x80000000u); return true; }
static void free_check(uint32_t payload) {
    static const uint32_t cell[3] = {0x8C11F268u, 0x8C11F26Cu, 0x8C11F270u}; /* the pool's start, size and start again */
    static struct kui_vmu_native_lifetime_plan p; memset(&p, 0, sizeof p);
    p.self = (uintptr_t)&p; p.ready = KUI_VMU_NATIVE_LIFETIME_READY; p.alias = 0x80000000u; p.sentinel = 0x8C11F244u; p.cursor = 0x8C11F264u;
    p.begin = p.lease_begin = ls_lo; p.lease_end = ls_lo + ls_n; p.end = (peek(cell[0]) & 0x1FFFFFFFu) + peek(cell[1]);
    for(int i = 0; i < 8; i++) { p.identity[i].address = cell[i % 3]; p.identity[i].value = peek(cell[i % 3]); }
    bool ok = kui_vmu_native_lifetime_release_prepared_inline(&p, heap_word, NULL, 1u, payload);
    bool own = kui_vmu_native_lifetime_release_prepared_inline(&p, heap_word, NULL, 1u, (ls_lo | 0x80000000u) + 32u);
    printf("%10.2f ms  the game gives back %08X, %u bytes, from %08X; pool %08X-%08X; the reader's test: %s; on a block of the reader's own part: %s\n", C.n / 200000.0, payload,
           payload ? peek(payload - 28u) * 32u : 0u, C.pr, p.begin | 0x80000000u, p.end | 0x80000000u, ok ? "accepted" : "REFUSED", own ? "ACCEPTED" : "refused");
}
int main(int argc, char **argv) {
    ram = calloc(1, 0x1000000); vram = calloc(1, 0x800000); aram = calloc(1, 0x200000); markmap = calloc(1, 0x800000);
    uint32_t pokes[64][2]; int npoke = 0; int hist = 0; const char *layout = NULL; uint32_t stop_at = 0;
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "-d")) dir = argv[++i]; else if(!strcmp(argv[i], "-l")) layout = argv[++i]; else if(!strcmp(argv[i], "-nokeep")) opt_lowkeep = 0; else if(!strcmp(argv[i], "-v")) opt_verbose = 1; else if(!strcmp(argv[i], "-btn")) { sscanf(argv[++i], "%lf:%lf:%x", &btn[nbtn].a, &btn[nbtn].b, &btn[nbtn].m); nbtn++; } else if(!strcmp(argv[i], "-every")) sscanf(argv[++i], "%lf:%lf:%x", &btn_from, &btn_every, &btn_mask); else if(!strcmp(argv[i], "-scd")) opt_scd = 1; else if(!strcmp(argv[i], "-rw")) rwatch[nrw++] = (uint32_t)strtoul(argv[++i], NULL, 16) & 0xFFFFFC; else if(!strcmp(argv[i], "-ww")) wwatch[nww++] = (uint32_t)strtoul(argv[++i], NULL, 16) & 0xFFFFFC; else if(!strcmp(argv[i], "-codew")) opt_codew = 1;
        else if(!strcmp(argv[i], "-ret")) { char *e; rmark[nrm] = (uint32_t)strtoul(argv[++i], &e, 16); snprintf(rname[nrm++], 24, "%s", *e == ':' ? e + 1 : ""); markmap[(rmark[nrm-1] & 0xFFFFFF) >> 1] = 1; }
        else if(!strcmp(argv[i], "-dump")) { dumps[ndump++] = (uint32_t)strtoul(argv[++i], NULL, 16); } else if(!strcmp(argv[i], "-img")) { img = argv[++i]; opt_lowkeep = 0; } else if(!strcmp(argv[i], "-lease")) opt_lease = strtoul(argv[++i], NULL, 0); else if(!strcmp(argv[i], "-frees")) opt_frees = 1; else if(!strcmp(argv[i], "-polls")) opt_quiet_poll = 0;
        else if(!strcmp(argv[i], "-go")) opt_stop = 0; else if(!strcmp(argv[i], "-ms")) opt_max = (uint64_t)(atof(argv[++i]) * 200000.0); else if(!strcmp(argv[i], "-cable")) opt_cable = atoi(argv[++i]); else if(!strcmp(argv[i], "-spc")) opt_spc = strtoull(argv[++i], NULL, 0);
        else if(!strcmp(argv[i], "-m")) add_mark(argv[++i]); else if(!strcmp(argv[i], "-poke")) { pokes[npoke][0] = (uint32_t)strtoul(argv[++i], NULL, 16); pokes[npoke++][1] = (uint32_t)strtoul(argv[++i], NULL, 16); } else if(!strcmp(argv[i], "-hist")) hist = 1; else if(!strcmp(argv[i], "-until")) stop_at = (uint32_t)strtoul(argv[++i], NULL, 16);
        else if(!strcmp(argv[i], "-mf")) { FILE *f = fopen(argv[++i], "r"); char l[128]; while(f && fgets(l, sizeof l, f)) { l[strcspn(l, "\n #")] = 0; if(l[0]) add_mark(l); } if(f) fclose(f); }
        else die("arg %s", argv[i]);
    }
    boot = slurp("1ST_READ.BIN", &boot_n); ip = slurp("IP.BIN", &ip_n); drv = slurp("AUDIO64.DRV", &drv_n);
    if(img) { FILE *f = fopen(img, "rb"); long got = f ? (long)fread(boot, 1, (size_t)boot_n, f) : -1; if(got != boot_n) die("image %s", img); fclose(f); }
    { FILE *f = fopen(layout, "r"); char l[256]; if(!f) die("layout"); while(fgets(l, sizeof l, f)) { char k; char nm[64]; uint32_t a, b, c; if(sscanf(l, "T %u %u %u %u", &a, &b, &c, (uint32_t[1]){0}) >= 3 && l[0] == 'T') { tracks[ntracks].track.start_lba = a; tracks[ntracks].track.end_lba = b; tracks[ntracks].track.control = c & 15; ntracks++; } else if(sscanf(l, "%c %63s %u %u", &k, nm, &a, &b) == 4 && k == 'F') { snprintf(files[nfiles].name, 24, "%s", nm); files[nfiles].lba = a; files[nfiles].bytes = b; files[nfiles].data = !strcmp(nm, "1ST_READ.BIN") ? boot : !strcmp(nm, "AUDIO64.DRV") ? drv : NULL; nfiles++; } } fclose(f); }
    memcpy(ram + 0x8000, ip, 0x8000); memcpy(ram + 0x10000, boot, (size_t)boot_n);
    memset(flash, 0xFF, sizeof flash); { char b[16]; snprintf(b, sizeof b, "00%u%u%u", opt_region >= 3 ? 3u : 1u, 1u, opt_region == 3 ? 3u : 0u); memcpy(flash + 0x1A000, "00311Dreamcast  ", 16); }
    if(opt_lowkeep) { if(ram[0x1476C + 0x90000] != 0x0B && 0) die("keep"); uint8_t *k = ram + 0x10000 + 0x9476C; if(k[0] != 0x0B || k[1] != 0x41) die("low-keep site %02X%02X", k[1], k[0]); k[0] = 0x09; k[1] = 0x00; }
    for(int i = 0; i < npoke; i++) { uint32_t a = pokes[i][0] & 0xFFFFFF; uint16_t v = (uint16_t)pokes[i][1]; memcpy(ram + a, &v, 2); }
    static const uint32_t vec[][2] = {{0xB0, 0x8C003C00}, {0xB4, 0x8C003B80}, {0xB8, 0x8C003D00}, {0xBC, 0x8C001000}, {0xC0, 0x8C0010F0}, {0xE0, 0x8C000800}};
    for(int i = 0; i < 6; i++) memcpy(ram + vec[i][0], &vec[i][1], 4);
    struct kui_gd_ops ops = {NULL, g_map, g_check, g_read}; if(kui_retail_gd_init(&gd, tracks, ntracks, &ops, 0x8C008000u, 0x8D000000u)) die("gd init"); kui_retail_gd_set_disc_type(&gd, 0x80, 45000);
    set_sr(0x600000F0u); C.r[15] = 0x8C00F400u; C.pc = 0x8C010000u; C.pr = 0x8C000800u; C.vbr = 0x8C00F400u; C.fpscr = 0x00040001u; next_vbl = VBL;
    uint32_t *hh = hist ? calloc(0x800000, 4) : NULL; uint64_t nextpoll = 0; watch_on = getenv("WATCH2") ? 2 : 1;
    while(C.n < opt_max && C.sleeping != 9) {
        if(C.n >= nextpoll) { poll_irq(); nextpoll = C.n + 64; }
        if(C.sleeping) { C.n += 64; continue; }
        uint32_t pc = C.pc;
        if(pc < 0x8C004000u && pc >= 0x8C000000u) { if(pc == 0x8C001000u) gd_call(0); else if(pc == 0x8C0010F0u) gd_call(1); else if(pc == 0x8C000800u || pc == 0x8C003C00u || pc == 0x8C003B80u || pc == 0x8C003D00u) sys_call(pc); else if(pc >= 0x8C000600u && C.vbr == 0x8C000000u) die("interrupt with VBR 8C000000, intevt %X", C.intevt); else die("PC in low RAM %08X pr %08X", pc, C.pr); continue; }
        if(pc - 0x8C004000u < 0x4000u || pc == 0) die("PC in the reader's area %08X pr %08X", pc, C.pr);
        uint32_t o = pc & 0xFFFFFF; inst_ring[ringp++ & 63] = pc; if(hh) hh[o >> 1]++;
        while(nret && pc == rets[nret-1].pr && C.r[15] >= rets[nret-1].sp) { printf("%10.2f ms  %s(%u=%X, %X) from %08X -> %08X\n", C.n / 200000.0, rname[rets[nret-1].a], rets[nret-1].r4, rets[nret-1].r4, rets[nret-1].r5, rets[nret-1].pr, C.r[0]); nret--; }
        if(markmap[o >> 1]) { for(int i = 0; i < nrm; i++) if((rmark[i] & 0xFFFFFF) == o && nret < 64) { rets[nret].pr = C.pr; rets[nret].sp = C.r[15]; rets[nret].a = (uint32_t)i; rets[nret].r4 = C.r[4]; rets[nret].r5 = C.r[5]; nret++; } for(int i = 0; i < nmarks; i++) if((marks[i].a & 0xFFFFFF) == o && marks[i].seen++ < marks[i].max) printf("%10.2f ms  @%08X %s r4 %08X r5 %08X r6 %08X r7 %08X r0 %08X pr %08X sp %08X\n", C.n / 200000.0, pc, marks[i].name, C.r[4], C.r[5], C.r[6], C.r[7], C.r[0], C.pr, C.r[15]); }
        if(opt_lease && pc == 0x8C0B11A0u) { printf("%10.2f ms  heap start %08X %u bytes; the reader keeps the first %u\n", C.n / 200000.0, C.r[4], C.r[5], (uint32_t)opt_lease); ls_lo = C.r[4] & 0x1FFFFFFFu; ls_n = opt_lease; C.r[4] += (uint32_t)opt_lease; C.r[5] -= (uint32_t)opt_lease; }
        if(opt_frees && pc == 0x8C0B1350u && C.pr != 0x8C0B11E2u) free_check(C.r[4]); /* not the pool's own first one */
        if(stop_at && pc == stop_at) { printf("reached %08X\n", pc); break; }
        step();
    }
    printf("END at %.2f ms: pc %08X pr %08X sp %08X vbr %08X sr %08X; requests %u polls %u server calls %u stops %u; vblanks %u maple %u TA params %u ARM reset writes %u; unknown io r %u w %u\n", C.n / 200000.0, C.pc, C.pr, C.r[15], C.vbr, C.sr, requests, polls, servers, stops, frame, maple_polls, ta_fifo, arm_resets, unk_r, unk_w);
    { uint32_t a0 = opt_btsp ? opt_btsp : C.r[15]; printf("stack from %08X:", a0); int k = 0; for(uint32_t a = a0; a < 0x8C00F400u && k < 40; a += 4) { uint32_t v = peek(a); if(v >= 0x8C010000u && v < 0x8C0B8000u && !(v & 1)) { uint16_t c; memcpy(&c, ram + ((v - 4) & 0xFFFFFF), 2); if((c & 0xF0FF) == 0x400B || (c >> 12) == 0xB || (c & 0xF0FF) == 0x0003) { printf(" %08X", v); k++; } } } puts(""); }
    printf("low area %s-8C007FFF: %u writes from %d places, %u reads from %d places\n", watch_on > 1 ? "8C000000" : "8C004000", lo_w, nlw, lo_r, nlr);
    for(int i = 0; i < nlw; i++) printf("  write pc %08X first %08X\n", lo_wpc[i], lo_wad[i]); for(int i = 0; i < nlr; i++) printf("  read  pc %08X first %08X\n", lo_rpc[i], lo_rad[i]);
    if(opt_codew) { printf("data reads of the program's code from %d places:", ncw); for(int i = 0; i < ncw; i++) printf(" %06X(%06X)", cw_pc[i], cw_ad[i] & 0xFFFFFF); puts(""); }
    for(int i = 0; i < ndump; i++) { printf("at %08X:", dumps[i]); for(int j = 0; j < 8; j++) printf(" %08X", peek(dumps[i] + 4u * (uint32_t)j)); puts(""); }
    if(nrw) printf("reads of the %d watched places: %u\n", nrw, rw_n);
    if(ls_n) printf("the reader's lease %08X-%08X: %u writes, %u reads\n", ls_lo | 0x80000000u, (ls_lo + ls_n) | 0x80000000u, ls_w, ls_r);
    printf("serial port writes %u, first from %08X\n", serial_w, serial_pc);
    printf("GETSCD requests %u\n", scd_n);
    for(int i = 0; i < nmarks; i++) printf("  mark %08X %s: %u\n", marks[i].a, marks[i].name, marks[i].seen);
    if(hh) { for(int k = 0; k < 24; k++) { uint32_t b = 0; for(uint32_t i = 1; i < 0x800000; i++) if(hh[i] > hh[b]) b = i; printf("  hot %08X %u\n", 0x8C000000u + b * 2, hh[b]); hh[b] = 0; } }
    (void)caller_guess; (void)readback; (void)p4; (void)opt_lease; (void)opt_raw; (void)nfiles;
    return 0;
}
