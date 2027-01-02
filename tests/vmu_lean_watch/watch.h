/* SPDX-License-Identifier: GPL-3.0-only */
/* Console test for the tiny virtual VMU: watches the Maple chip's registers
 * with the processor's debug unit and counts. Answers for no card and has no
 * SD code. Spec: docs/vmu-lean-console-test-spec.md. TEST ONLY: never part of
 * an everyday reader. */
#ifndef KUI_VMU_LEAN_WATCH_H
#define KUI_VMU_LEAN_WATCH_H
#include <stdbool.h>
#include <stdint.h>
#include "retail_display.h"

#define WATCH_MAGIC UINT32_C(0x57415443)
#define WATCH_HOME UINT32_C(0x8c002000)
#define WATCH_DEAD_START UINT32_C(0x8c0010fc)
#define WATCH_LIMIT UINT32_C(0x8c003b80)
#define WATCH_PATTERN(at) ((at)^UINT32_C(0xa5c35a3c))
#define UNCACHED(at) ((at)|UINT32_C(0x20000000))

/* First words of the code, read by the launch stage. */
struct watch_header {
    uint32_t magic,gd_entry,menu_entry,launch,code_end,end;
};
/* Filled by the launch stage through uncached memory. */
struct watch_launch {
    uint32_t next_gd,next_menu,game_crc,rom_differs,lowest,references,copy,code_sum;
    struct retail_display_state display;
};
/* What the interrupted code had in its registers: watch_entry.S. */
struct watch_frame {
    uint32_t bank[8];           /* the other bank's R0 to R7 */
    uint32_t ssr,spc,gbr,macl,mach,pr;
    uint32_t r[16];             /* R0 to R7 of the handler's bank, R8 to R15 */
};
/* Every row of the page. */
struct watch_counts {
    uint32_t stops,starts,handed,lost,no_address,late,unsure,masked,most,odd,changed,moved;
    uint32_t empty,announced,nobody,asked,readdressed,back,real,writes,flood,in_use,again;
    uint16_t time[3][2];
    uint32_t stop_at[3];
    uint16_t order[16];
    uint8_t menu[4];
};
extern struct watch_launch watch_launch;
extern struct watch_counts watch;
extern uint32_t watch_since;
uint32_t watch_seconds(void);

/* 0: go on with the game. 1: start-up ROM reached, channel B is off. */
uint32_t watch_stop(struct watch_frame *);
void watch_gd(void);
void watch_menu(uint32_t function);
void watch_page(uint32_t from_rom) __attribute__((noreturn));
void watch_page_entry(uint32_t from_rom) __attribute__((noreturn));
void watch_to_rom(void) __attribute__((noreturn));
void watch_data_off(void);
void watch_set_dbr(void);
#endif
