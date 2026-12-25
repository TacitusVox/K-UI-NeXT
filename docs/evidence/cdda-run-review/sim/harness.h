#ifndef HARNESS_H
#define HARNESS_H
#include "sim.h"
#include "offsets.h"
#include SYMS
#define LEASE 0x8c40e000u
#define REGION (LEASE+0x11880u)
#define WORKER(a) ((a)-0x8c100000u+LEASE)
#define WORKERU(a) ((a)-0xac100000u+(LEASE|0x20000000u))
#define GAME_VBR 0x8c00f400u
#define GAME_STACK 0x8cff0000u
#define IRQ_STACK 0x8cfe0000u
#define DEFAULT_CB 0x8c010100u
#define TRANS_CB 0x8c010200u
#define PARAMS 0x8c011000u
#define STATUS 0x8c011040u
#define E(off) peek32(REGION+(off))
extern jmp_buf stop_env; extern int stop_code; extern char stop_text[400];
extern u64 insn_limit; extern u32 min_sp_aux,min_sp_low; extern u32 pc_ring[64]; extern unsigned pc_ringi;
extern u32 game_sr; /* the game's own SR between calls */
struct req { bool live; u32 token,lba,count,dest,bytes,sector; u64 t0; };
extern struct req q;
struct counts { u32 dma_bad,cpu_bad,irqs,default_cb,storms,faults,calls; u64 worst_call,worst_masked,worst_irq; u32 mismatches; };
extern struct counts n_;
void boot(u32 seed);
s32 gd(u32 func,u32 r4,u32 r5);
s32 gd_request(u32 cmd,u32 lba,u32 count,u32 dest);
s32 gd_check(u32 token);
void game_idle(u64 cycles);
u32 check_data(void);
void finish_req(void);
struct trun { u32 arms,shorts,blocks,returned; u32 port[3]; u32 base,have,parsed,lba; u16 lines; u8 state,bad,still; u32 resume,token; u8 taken,short_once; };
struct trun run_state(void);
void invariants_idle(const char *where);
#endif
