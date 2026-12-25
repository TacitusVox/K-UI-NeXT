#ifndef SIM_H
#define SIM_H
#include "cpu.h"
struct dev { u8 smr,brr,scr,tdr,tsr,ssr,rdr,scmr,sptr,stbcr; bool shifting,tdr_full,rxrun,dma_pending; u64 shift_end,rx_end,dma_at,hold_until;
    u32 pctra; u16 pdtra; u32 sar,dar,tcr,chcr,dmaor; u16 ipra,iprb,iprc; u8 tstr; u32 tcor[3],tcnt[3]; u16 tcrr[3]; u64 tbase[3]; u32 intevt;
    bool vbl_on; u64 vbl_at; u32 frames;
    u64 dma_bytes; u32 programmed,rx_bytes,overruns,cut_midbyte,rx_starts,odd_format,module_resets,iprb_writes,lost,underflows[3],timer_irqs; };
extern struct dev d;
struct card { bool streaming,start_after,dead,bad; u32 lba,frame,gap,blocks,blocks_sent,long_gaps,cmd12,cmd18,protocol_errors; u8 cmd[6],queue[4096]; unsigned cmd_len,qhead,qlen; u64 clocks; u8 block[512]; u16 crc; };
extern struct card card;
struct opts { u32 gap_max,gap_long,gap_long_every,first_gap,busy,corrupt_every,corrupt_lba,corrupt_count,corrupt_always,bad_token_lba,bad_token_count,dead_after; bool dead_mute; u32 dma_lat,lose_every; };
extern struct opts o;
u32 rnd(void); u32 rndn(u32 n); void rnd_seed(u32 s);
void card_block(u32 lba,u8 out[512]);
void dma_write_check(u32 phys,u8 v);
void sim_irq(u32 event,u32 level);
u32 ext_mem(u32 p,int n,u32 v,bool write);
void dev_reset(void); void dev_touch(void); void dma_kick(void); void sci_stop_mstp(void); void sci_scr0(void);
void dma_store(void);
#endif
