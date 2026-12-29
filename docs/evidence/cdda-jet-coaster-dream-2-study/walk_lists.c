/* SPDX-License-Identifier: GPL-3.0-only */
/* The second reader's check of docs/cdda-jet-coaster-dream-2-study.md, section 5: how far the game's 3D library can
 * fill its vertex table. vertex_table.py reads the library's code; this runs it. The three list walkers (8C1B1060, 64
 * bytes a point; 8C1C93D6, 32; 8C1B0AA4, 16) run here on made-up lists: every list type from 20 to 32 (hex), from the
 * last start the format can hold, with its longest list. Every byte they write or touch in the cache is noted.
 * usage: cc -std=c11 -O2 walk_lists.c -o SCRATCH/walk_lists
 *        SCRATCH/walk_lists 1ST_READ.BIN > walk-lists.txt     (the owner's program, read in place; two seconds)
 * A small SH-4 interpreter: integers, addresses and branches are exact. Floating-point values are not worked out: only
 * the addresses of their loads and stores count here, and both answers of a compare are tried. It stops at an
 * instruction it does not know and at an address outside RAM, the list and the processor's own area. A list's size is
 * an unsigned halfword that counts words of 4 bytes, with the start and the count as one of them: at most 65,534 words
 * of points. A negative start or number is not tried (section 5). Nothing of the program is printed. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define TABLE 0x8CCA6800u  /* where the game puts it with the lease and the fix (model.txt) */
#define SHORT 0x359800     /* the table with the row; 0x3A9800 without */
#define LIST 0x8E000000u   /* the made-up list, outside the console's RAM */
static uint8_t ram[0x1000000], list[0x80000];
static uint32_t r[16], pc, pr, gbr, macl, fpul, walker, walker_end, listtop;
static int T, pair, answer, jumped;
static long low, high;
static void stop(const char *why, uint32_t what) { fprintf(stderr, "%s %08X at %08X\n", why, what, pc); exit(1); }
/* An address in the table, as an offset; the store queues are open to RAM's own area, as the walkers set them. */
static int in_table(uint32_t a, long *at) {
    uint32_t p = a >= 0xE0000000u && a < 0xE4000000u ? 0x0C000000u | (a & 0x03FFFFFFu) : a & 0x1FFFFFFFu;
    *at = (long)p - (long)(TABLE & 0x1FFFFFFFu);
    return *at > -0x300000 && p < 0x0D400000u;
}
static void note(uint32_t a, long n) {
    long at;
    if (in_table(a, &at)) { if (at < low) low = at; if (at + n > high) high = at + n; }
}
static uint8_t *mem(uint32_t a, unsigned n) {
    static uint8_t hw[8];
    uint32_t p = a & 0x1FFFFFFFu;
    if (a >= 0xE0000000u) { memset(hw, 0, 8); return hw; }
    if (p >= 0x0C000000u && p + n <= 0x0D000000u) return ram + (p - 0x0C000000u);
    if (p >= (LIST & 0x1FFFFFFFu) && p + n <= (LIST & 0x1FFFFFFFu) + sizeof list) {
        /* the last byte of the points that a fill routine, not the walker, reads */
        if ((pc < walker || pc >= walker_end) && p + n - (LIST & 0x1FFFFFFFu) > listtop) listtop = p + n - (LIST & 0x1FFFFFFFu);
        return list + (p - (LIST & 0x1FFFFFFFu));
    }
    stop("address", a); return NULL;
}
static uint32_t rd(uint32_t a, unsigned n) {
    uint8_t *q = mem(a, n); uint32_t v = 0;
    for (unsigned i = 0; i < n; ++i) v |= (uint32_t)q[i] << 8 * i;
    return v;
}
static void wr(uint32_t a, uint32_t v, unsigned n) {
    long at;
    if (in_table(a, &at)) { note(a, n); return; }   /* the table's contents do not matter */
    uint8_t *q = mem(a, n);
    for (unsigned i = 0; i < n; ++i) q[i] = (uint8_t)(v >> 8 * i);
}
static void step(uint16_t w);
static void go(uint32_t to, int slot) {
    if (slot) { uint32_t at = pc; pc = at + 2; step((uint16_t)rd(pc, 2)); }
    pc = to; jumped = 1;
}
static void fpu(uint16_t w, unsigned n, unsigned m) {
    const unsigned k = pair ? 8 : 4;
    switch (w & 15) {
    case 4: case 5: T = answer; return;
    case 6: mem(r[0] + r[m], k); return;
    case 7: wr(r[0] + r[n], 0, k); return;
    case 8: mem(r[m], k); return;
    case 9: mem(r[m], k); r[m] += k; return;
    case 10: wr(r[n], 0, k); return;
    case 11: r[n] -= k; wr(r[n], 0, k); return;
    case 13: if (w == 0xF3FD) pair ^= 1; return;   /* the rest work on values only */
    case 0: case 1: case 2: case 3: case 12: case 14: return;
    }
    stop("instruction", w);
}
static void step(uint16_t w) {
    const unsigned n = w >> 8 & 15, m = w >> 4 & 15, d = w & 15;
    const int32_t i8 = (int8_t)w;
    uint32_t v;
    switch (w >> 12) {
    case 0: switch (d) {
        case 2: r[n] = m == 1 ? gbr : 0; return;
        case 3: if (m == 0) { v = pc + 4 + r[n]; pr = pc + 4; go(v, 1); return; }
                if (m == 2) { go(pc + 4 + r[n], 1); return; }
                if (m >= 8 && m <= 11) { note(r[n] & ~31u, 32); return; }   /* pref, ocbi, ocbp, ocbwb */
                if (m == 12) { note(r[n] & ~31u, 32); return; } break;      /* movca.l */
        case 4: wr(r[0] + r[n], r[m], 1); return; case 5: wr(r[0] + r[n], r[m], 2); return;
        case 6: wr(r[0] + r[n], r[m], 4); return; case 7: macl = r[n] * r[m]; return;
        case 8: T = m == 1; return;
        case 9: if (m == 1) T = 0; if (m == 2) r[n] = (uint32_t)T; return;
        case 10: r[n] = m == 1 ? macl : m == 2 ? pr : m == 5 ? fpul : m == 6 ? (uint32_t)pair << 20 : 0; return;
        case 11: if (w == 0x000B) { go(pr, 1); return; } break;
        case 12: r[n] = (uint32_t)(int8_t)rd(r[0] + r[m], 1); return;
        case 13: r[n] = (uint32_t)(int16_t)rd(r[0] + r[m], 2); return;
        case 14: r[n] = rd(r[0] + r[m], 4); return; } break;
    case 1: wr(r[n] + 4 * d, r[m], 4); return;
    case 2: switch (d) {
        case 0: wr(r[n], r[m], 1); return; case 1: wr(r[n], r[m], 2); return; case 2: wr(r[n], r[m], 4); return;
        case 4: v = r[m]; wr(--r[n], v, 1); return; case 5: v = r[m]; wr(r[n] -= 2, v, 2); return;
        case 6: v = r[m]; wr(r[n] -= 4, v, 4); return;
        case 8: T = !(r[n] & r[m]); return; case 9: r[n] &= r[m]; return; case 10: r[n] ^= r[m]; return;
        case 11: r[n] |= r[m]; return; case 13: r[n] = r[m] << 16 | r[n] >> 16; return; } break;
    case 3: switch (d) {
        case 0: T = r[n] == r[m]; return; case 2: T = r[n] >= r[m]; return;
        case 3: T = (int32_t)r[n] >= (int32_t)r[m]; return; case 6: T = r[n] > r[m]; return;
        case 7: T = (int32_t)r[n] > (int32_t)r[m]; return; case 8: r[n] -= r[m]; return; case 12: r[n] += r[m]; return;
        case 14: { uint64_t s = (uint64_t)r[n] + r[m] + (unsigned)T; r[n] = (uint32_t)s; T = (int)(s >> 32); return; } }
        break;
    case 4:
        if (d == 12 || d == 13) {   /* shad, shld */
            const unsigned by = r[m] & 31;
            if (!(r[m] >> 31)) r[n] <<= by;
            else if (by) r[n] = d == 12 ? (uint32_t)((int32_t)r[n] >> (32 - by)) : r[n] >> (32 - by);
            else r[n] = d == 12 && r[n] >> 31 ? ~0u : 0;
            return;
        }
        switch (w & 255) {
        case 0x00: case 0x20: T = (int)(r[n] >> 31); r[n] <<= 1; return;
        case 0x01: T = r[n] & 1; r[n] >>= 1; return; case 0x21: T = r[n] & 1; r[n] = (uint32_t)((int32_t)r[n] >> 1); return;
        case 0x08: r[n] <<= 2; return; case 0x18: r[n] <<= 8; return; case 0x28: r[n] <<= 16; return;
        case 0x09: r[n] >>= 2; return; case 0x19: r[n] >>= 8; return; case 0x29: r[n] >>= 16; return;
        case 0x10: T = --r[n] == 0; return; case 0x11: T = (int32_t)r[n] >= 0; return; case 0x15: T = (int32_t)r[n] > 0; return;
        case 0x0B: v = r[n]; pr = pc + 4; go(v, 1); return; case 0x2B: go(r[n], 1); return;
        case 0x22: wr(r[n] -= 4, pr, 4); return; case 0x26: pr = rd(r[n], 4); r[n] += 4; return;
        case 0x52: wr(r[n] -= 4, fpul, 4); return; case 0x56: fpul = rd(r[n], 4); r[n] += 4; return;
        case 0x62: wr(r[n] -= 4, (uint32_t)pair << 20, 4); return; case 0x66: pair = rd(r[n], 4) >> 20 & 1; r[n] += 4; return;
        case 0x5A: fpul = r[n]; return; case 0x6A: pair = r[n] >> 20 & 1; return; } break;
    case 5: r[n] = rd(r[m] + 4 * d, 4); return;
    case 6: switch (d) {
        case 0: r[n] = (uint32_t)(int8_t)rd(r[m], 1); return; case 1: r[n] = (uint32_t)(int16_t)rd(r[m], 2); return;
        case 2: r[n] = rd(r[m], 4); return; case 3: r[n] = r[m]; return;
        case 4: v = (uint32_t)(int8_t)rd(r[m], 1); r[m] += 1; r[n] = v; return;
        case 5: v = (uint32_t)(int16_t)rd(r[m], 2); r[m] += 2; r[n] = v; return;
        case 6: v = rd(r[m], 4); r[m] += 4; r[n] = v; return;
        case 7: r[n] = ~r[m]; return; case 11: r[n] = 0u - r[m]; return;
        case 8: v = r[m]; r[n] = (v & 0xFFFF0000u) | (v >> 8 & 255) | (v & 255) << 8; return;
        case 9: r[n] = r[m] >> 16 | r[m] << 16; return; case 12: r[n] = (uint8_t)r[m]; return; case 13: r[n] = (uint16_t)r[m]; return;
        case 14: r[n] = (uint32_t)(int8_t)r[m]; return; case 15: r[n] = (uint32_t)(int16_t)r[m]; return; } break;
    case 7: r[n] += (uint32_t)i8; return;
    case 8: switch (n) {
        case 0: wr(r[m] + d, r[0], 1); return; case 1: wr(r[m] + 2 * d, r[0], 2); return;
        case 4: r[0] = (uint32_t)(int8_t)rd(r[m] + d, 1); return; case 5: r[0] = (uint32_t)(int16_t)rd(r[m] + 2 * d, 2); return;
        case 8: T = r[0] == (uint32_t)i8; return;
        case 9: case 11: if (T == (n == 9)) go(pc + 4 + 2 * (uint32_t)i8, 0); return;
        case 13: case 15: if (T == (n == 13)) go(pc + 4 + 2 * (uint32_t)i8, 1); return; } break;
    case 9: r[n] = (uint32_t)(int16_t)rd(pc + 4 + 2 * (w & 255u), 2); return;
    case 10: case 11: v = pc + 4 + 2 * (uint32_t)((int32_t)((uint32_t)w << 20) >> 20); if (w >> 12 == 11) pr = pc + 4; go(v, 1); return;
    case 12: if (n == 7) { r[0] = (pc & ~3u) + 4 + 4 * (w & 255u); return; }
        if (n == 8) { T = !(r[0] & (w & 255u)); return; } if (n == 9) { r[0] &= w & 255u; return; }
        if (n == 11) { r[0] |= w & 255u; return; } break;
    case 13: r[n] = rd((pc & ~3u) + 4 + 4 * (w & 255u), 4); return;
    case 14: r[n] = (uint32_t)i8; return;
    case 15: fpu(w, n, m); return;
    }
    stop("instruction", w);
}
/* One list: type and flags, size in words with the start and the count, start, count, the points; then the end mark. */
static void run(unsigned type, unsigned flags, int start, unsigned count, unsigned words, unsigned index) {
    const unsigned size = 1 + count * words;
    uint16_t head[4] = {(uint16_t)(type | flags << 8), (uint16_t)size, (uint16_t)start, (uint16_t)count}, end = 0x00FF;
    if (size > 0xFFFF) stop("list too long", size);
    memset(list, 0, sizeof list);
    memcpy(list, head, 8);
    for (unsigned i = 0; i < count; ++i) memcpy(list + 8 + 4 * words * i + 4 * (words - 1), &index, 4);
    memcpy(list + 4 + 4 * size, &end, 2);
    memset(r, 0, sizeof r);
    r[4] = LIST; r[5] = TABLE; r[15] = 0x8C00F000u; pr = 0x8C000000u; pc = walker; pair = 0; T = 0; listtop = 0;
    for (uint64_t steps = 0; pc != 0x8C000000u; ++steps) {
        if (steps > 100000000u) stop("no end", 0);
        jumped = 0; step((uint16_t)rd(pc, 2));
        if (!jumped) pc += 2;
    }
}
int main(int argc, char **argv) {
    static const struct { uint32_t at, end; int bytes; } walkers[3] = {
        {0x8C1B1060u, 0x8C1B1128u, 64}, {0x8C1C93D6u, 0x8C1C94FCu, 32}, {0x8C1B0AA4u, 0x8C1B0C62u, 16}};
    static const unsigned flags[4] = {0, 1, 2, 0x80};
    long top = 0;
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    const size_t n = f ? fread(ram + 0x10000, 1, sizeof ram - 0x10000, f) : 0;
    uint32_t crc = ~0u;
    for (size_t i = 0; i < n; ++i) { crc ^= ram[0x10000 + i]; for (int k = 0; k < 8; ++k) crc = crc >> 1 ^ (0xEDB88320u & -(crc & 1)); }
    if (n != 2162400 || ~crc != 0x9CAE595Au) { fprintf(stderr, "usage: walk_lists 1ST_READ.BIN (T41201M V1.003)\n"); return 2; }
    printf("Jet Coaster Dream 2, 1ST_READ.BIN: %zu bytes, CRC-32 %08X\n", n, (unsigned)~crc);
    for (int k = 0; k < 3; ++k) {
        walker = walkers[k].at; walker_end = walkers[k].end;
        printf("walker %08X, %d bytes a point: the last start, 32767, and the longest list\n", (unsigned)walker, walkers[k].bytes);
        for (unsigned type = 0x20; type <= 0x32; ++type) {
            /* The one type with a number of its own in each point: with other values in the points, only its range moved. */
            const unsigned index = k && type == 0x2C ? 32767 : 0;
            /* Words a point: how much further into the list the routine reads for a second point. */
            uint32_t one;
            answer = 0;
            run(type, 0, 0, 1, 8, 0); one = listtop;
            run(type, 0, 0, 2, 8, 0);
            const unsigned words = (listtop - one) / 4;
            if (words < 3 || words > 8) stop("words a point", type);
            const unsigned longest = 0xFFFE / words;
            low = 1L << 30; high = -(1L << 30);
            for (int fl = 0; fl < 4; ++fl) for (answer = 0; answer < 2; ++answer)
                run(type, flags[fl], 32767, longest, words, index);
            printf("  type %02X: %u words a point, %5u points%s: bytes %lX to %lX\n", type, words, longest,
                index ? ", each with number 32767" : "", (unsigned long)low, (unsigned long)high);
            if (high > top) top = high;
        }
    }
    printf("highest end: %lX bytes into the table; the shorter table holds %X: %s\n", (unsigned long)top, SHORT,
        top <= SHORT ? "nothing reaches past it" : "REACHED PAST IT");
    return 0;
}
