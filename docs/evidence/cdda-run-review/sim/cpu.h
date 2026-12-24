#ifndef CPU_H
#define CPU_H
/* A small SH-4 interpreter for the reader's own programs: integer
 * instructions, the operand cache (16 KB, direct mapped, copy-back), SCI,
 * DMA channel 1, TMU, port A, INTC and an SPI-mode card. Scratch, not a
 * console result. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <setjmp.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32; typedef uint64_t u64; typedef int64_t s64;
#define SR_T 1u
#define SR_S 2u
#define SR_Q 0x100u
#define SR_M 0x200u
#define SR_BL 0x10000000u
#define SR_RB 0x20000000u
#define SR_MD 0x40000000u
struct cpu { u32 r[16], bank[8], pc, pr, mach, macl, gbr, vbr, sr, ssr, spc, sgr, dbr, fpscr, fpul; };
extern struct cpu c;
extern u64 now;             /* CPU cycles, 200 MHz */
extern u8 ram[16u<<20];
extern u64 icount;
void die(const char *, ...) __attribute__((format(printf,1,2),noreturn));
u32 bus_read(u32 a, int n);
void bus_write(u32 a, u32 v, int n);
/* host access: what the CPU sees through its cache (no side effects) */
u32 peek32(u32 a); u8 peek8(u32 a); void poke32(u32 a, u32 v); void poke8(u32 a, u8 v);
void cache_flush_all(void);
u32 call_sh(u32 entry, u32 r4, u32 r5, u32 r6, u32 r7, u32 sp);
#define MAGIC_RET 0x8c0000f0u
extern bool cached_dirty(u32 p); extern bool cached_line(u32 p); extern void cache_drop_all(void);
#endif
