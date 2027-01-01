/* SPDX-License-Identifier: GPL-3.0-only */
/* KUI_CE_REPORT_SAVE: the controller's half (include/kui/armada_ce_stream_report.h).
 *
 * The hold. The music's worker looks at the Maple command list the hardware
 * was last given, finds port A's condition request and reads the controller's
 * answer where that request had it sent. Reads only, through P2, every
 * address inside main memory (as probe_maple, wce_probe_reader.inc).
 *
 * The save. On the terminal path only, with interrupts masked and the game
 * over: the entry unit's call for the frozen underrun reaches the wrapper
 * below, so the audited entry keeps its bytes. */
#include "kui/target.h"
#include "kui/armada_ce_stream_report.h"
#include "kui/armada_ce_excerpt_entry.h"
#include "kui/armada_ce_stream_transport.h"
#include "kui/retail_image.h"
#include "retail_async.h"
#include "sci_sd_bus.h"
#include "../dreamcast/sci_sd_storage.h"
#include <string.h>

#if !KUI_ARMADA_CE_STREAM_REPORT || !KUI_ARMADA_CE_STREAM_RUNS || KUI_ARMADA_CE_CDDA_VMU || KUI_ARMADA_CE_MOVIE_TIMING_HIGH
#error "The saved report belongs to the CD music modules with the music by runs"
#endif

#ifdef KUI_CE_REPORT_HOST_TEST
extern uint32_t kui_ce_report_test_read(uint32_t address,unsigned width);
extern void kui_ce_report_test_write(uint32_t address,uint32_t value,unsigned width);
extern void kui_ce_report_test_delay(unsigned count);
extern const struct kui_ce_report_seed *kui_ce_report_test_seed(void);
extern void kui_ce_report_test_end(uint32_t vector);
#define rd8(a) ((uint8_t)kui_ce_report_test_read((a),1u))
#define rd16(a) ((uint16_t)kui_ce_report_test_read((a),2u))
#define rd32(a) kui_ce_report_test_read((a),4u)
#define wr8(a,v) kui_ce_report_test_write((a),(uint8_t)(v),1u)
#define wr16(a,v) kui_ce_report_test_write((a),(uint16_t)(v),2u)
#define wr32(a,v) kui_ce_report_test_write((a),(v),4u)
#define settle kui_ce_report_test_delay
#define seed_address() kui_ce_report_test_seed()
#else
#define rd8(a) (*(volatile uint8_t *)(uintptr_t)(a))
#define rd16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define rd32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define wr8(a,v) (rd8(a)=(uint8_t)(v))
#define wr16(a,v) (rd16(a)=(uint16_t)(v))
#define wr32(a,v) (rd32(a)=(uint32_t)(v))
static void settle(unsigned count) {
    __asm__ __volatile__("1: dt %0\n\tbf 1b" : "+r"(count) : : "t","memory");
}
#define seed_address() ((const struct kui_ce_report_seed *)(uintptr_t)KUI_CE_REPORT_SEED_ADDRESS)
#endif

/* ---- the hold ---- */
#define MAPLE_LIST UINT32_C(0xa05f6c04) /* MDSTAR */
#define MAIN_BEGIN UINT32_C(0x0c000000)
#define MAIN_END UINT32_C(0x0d000000)
#define P2 UINT32_C(0xa0000000)
#define CONTROLLER UINT32_C(0x01000000)
#define HOLD_MS 3000u
#define UNSEEN_MS 500u  /* a hold not seen for this long starts again */
#define LOOK_MS 8u
#define READ_WAIT_MS 1000u
#define MENU_VECTOR UINT32_C(0xac0000e0)

enum pad {PAD_UNKNOWN,PAD_OPEN,PAD_HELD};
#if KUI_CE_REPORT_TICK
#define PAD_OUT uint32_t *from,uint32_t *now
static enum pad pad_answer(uint32_t answer,uint32_t *now) {
    if(answer<MAIN_BEGIN || answer>MAIN_END-32u) return PAD_UNKNOWN;
    uint32_t reply=rd32(answer|P2);
    if((reply&0xffu)!=8u || reply>>24<2u || rd32((answer+4u)|P2)!=CONTROLLER) return PAD_UNKNOWN;
    uint32_t controls=*now=rd32((answer+8u)|P2);
    return !(controls&0x0606u) && (controls>>16&0xffu)>=200u && controls>>24>=200u?PAD_HELD:PAD_OPEN;
}
#else
#define PAD_OUT void
#endif
static enum pad pad_look(PAD_OUT) {
    uint32_t at=rd32(MAPLE_LIST)&UINT32_C(0x1fffffe0);
    for(unsigned n=0;n<32u;n++) {
        if(at<MAIN_BEGIN || at>MAIN_END-16u) return PAD_UNKNOWN;
        uint32_t instruction=rd32(at|P2),header=rd32((at+8u)|P2);
        uint32_t length=instruction&0xffu,port=instruction>>16&3u;
        /* A normal transfer whose frame names the same port and length. */
        if((instruction>>8&7u) || header>>24!=length || (header>>14&3u)!=port)
            return PAD_UNKNOWN;
        if(!port && length==1u && (header&0x20ffu)==0x2009u && rd32((at+12u)|P2)==CONTROLLER) {
            uint32_t answer=rd32((at+4u)|P2)&UINT32_C(0x1fffffe0);
#if KUI_CE_REPORT_TICK
            enum pad found=pad_answer(answer,now);
            *from=found==PAD_UNKNOWN?0u:answer;
            return found;
#else
            if(answer<MAIN_BEGIN || answer>MAIN_END-32u) return PAD_UNKNOWN;
            uint32_t reply=rd32(answer|P2);
            /* Not yet answered, or no controller: nothing is known. */
            if((reply&0xffu)!=8u || reply>>24<2u || rd32((answer+4u)|P2)!=CONTROLLER)
                return PAD_UNKNOWN;
            uint32_t controls=rd32((answer+8u)|P2);
            /* The regular readers' test: A, B, X and Y down, both triggers. */
            return !(controls&0x0606u) && (controls>>16&0xffu)>=200u && controls>>24>=200u?
                PAD_HELD:PAD_OPEN;
#endif
        }
        if(instruction&UINT32_C(0x80000000)) return PAD_UNKNOWN;
        at+=12u+4u*length;
    }
    return PAD_UNKNOWN;
}

static struct {uint32_t looked,since,seen,ending;uint8_t started,holding,done;} hold;

/* The low reader's own menu entry (retail_resident.S), and nothing put in
 * its place: MOV R4,R0 and CMP/EQ #1,R0 inside the reader. */
static uint32_t menu_entry(void) {
    uint32_t vector=rd32(MENU_VECTOR);
    if((vector&1u) || vector<UINT32_C(0x8c008300) || vector>UINT32_C(0x8c00d7fc) ||
       rd16(vector)!=0x6043u || rd16(vector+2u)!=0x8801u) return 0u;
    return vector;
}
static void end_game(void) {
    uint32_t vector=menu_entry();
    if(!vector) return;
#ifdef KUI_CE_REPORT_HOST_TEST
    kui_ce_report_test_end(vector);
#else
#if KUI_CE_REPORT_TICK
    /* Perhaps inside an interrupt: to the other registers, the FPU on and
     * interrupts masked, as a game's own call arrives. */
    __asm__ __volatile__("mov %0,r8\n\tldc %1,sr\n\tmov #1,r4\n\tjmp @r8\n\tnop"
        : : "r"(vector),"r"(UINT32_C(0x400000f0)) : "r8","r4","memory");
    __builtin_unreachable();
#else
    uint32_t sr;
    __asm__ __volatile__("stc sr,%0" : "=r"(sr));
    __asm__ __volatile__("ldc %0,sr" : : "r"(sr|0xf0u) : "memory");
    ((void (*)(uint32_t))(uintptr_t)vector)(1u); /* takes its own stack; no return */
#endif
#endif
}
#if KUI_CE_REPORT_TICK
static enum pad pad_now(uint32_t now);
#define PAD_LOOK() pad_now(now)
#define VISIT static void visit(uint32_t now)
#else
#define PAD_LOOK() pad_look()
#define VISIT void kui_ce_report_visit(uint32_t now)
#endif
VISIT {
    if(hold.done) {
        /* Up to a second for a read of the game's that is under way. */
        const struct kui_retail_async_region *region=kui_armada_ce_stream_transport_region();
        if(region && region->shared.service.pending && now-hold.ending<READ_WAIT_MS) return;
        hold.done=0u;hold.holding=0u;
        end_game();
        return;
    }
    if(hold.started && now-hold.looked<LOOK_MS) return;
    hold.started=1u;hold.looked=now;
    switch(PAD_LOOK()) {
    case PAD_HELD:
        if(!hold.holding || now-hold.seen>UNSEEN_MS) {hold.holding=1u;hold.since=now;}
        hold.seen=now;
        if(now-hold.since>=HOLD_MS) {hold.done=1u;hold.ending=now;}
        break;
    case PAD_OPEN: hold.holding=0u;break;
    default: break;
    }
}

/* ---- the text ---- */
static uint8_t text[KUI_CE_REPORT_TEXT_BYTES] __attribute__((aligned(4)));
static uint32_t text_at;
#define TEXT_END (KUI_CE_REPORT_TEXT_BYTES-(sizeof(KUI_CE_REPORT_TAIL)-1u))

/* One line: the name, then each value in hexadecimal without leading zeros.
 * A line that does not fit is left out whole. */
static void row(const char *name,const uint32_t *values,unsigned count) {
    uint32_t at=text_at;
    for(;*name;name++) {if(at==TEXT_END) goto out;text[at++]=(uint8_t)*name;}
    for(unsigned i=0;i<count;i++) {
        unsigned digits=1u;
        while(digits<8u && values[i]>>(4u*digits)) digits++;
        if(at+digits+1u>TEXT_END) goto out;
        text[at++]=' ';
        while(digits--) text[at++]=(uint8_t)"0123456789ABCDEF"[values[i]>>(4u*digits)&15u];
    }
    if(at==TEXT_END) goto out;
    text[at++]='\n';text_at=at;
    return;
out:
    memset(text+text_at,' ',TEXT_END-text_at);
}
#if KUI_CE_REPORT_TICK
#include "armada_ce_report_tick.inc"
/* The music's worker looks only until the timer has. */
void kui_ce_report_visit(uint32_t now) {if(!tick.seen) visit(now);}
#endif
static void compose(const struct kui_armada_ce_excerpt_entry_snapshot *s) {
    static const char head[]=KUI_CE_REPORT_HEAD "CE1\n",tail[]=KUI_CE_REPORT_TAIL;
    memset(text,' ',sizeof(text));
    memcpy(text,head,sizeof(head)-1u);text_at=sizeof(head)-1u;
    /* The page's six rows, in the page's order; O is the sound driver's row
     * in a module that plays without DirectSound. */
    row("G",s->binding,5u);row("W",s->fault,5u);row("X",s->context,5u);
    row("P",s->playback,5u);
#if KUI_ARMADA_CE_STREAM_MANATEE
    row("OM",s->buffer,5u);
#else
    row("O",s->buffer,5u);
#endif
    row("C",s->cursor,5u);
    const struct kui_retail_async_region *region=kui_armada_ce_stream_transport_region();
    if(region) {
        const struct kui_retail_gd *gd=&region->shared.service;
        const uint32_t service[6]={gd->diag.read_steps,gd->diag.sectors_read,gd->diag.last_lba,
            gd->diag.last_error,(uint32_t)gd->diag.last_result,gd->pending};
        row("D",service,6u);
        /* Every word of the reader's counters, in the order of struct
         * kui_sci_stream_stats (src/loader/sci_stream.h). */
        const uint32_t *stats=(const uint32_t *)(const void *)&region->shared.stream.stats;
        const unsigned words=sizeof(region->shared.stream.stats)/sizeof(uint32_t);
        row("R",stats,words<11u?words:11u);
        if(words>11u) row("RR",stats+11u,words-11u);
    }
#if KUI_ARMADA_CE_PROGRAM_CHANGE
    uint32_t program[5];
    kui_armada_ce_stream_transport_program(program);
    row("M",program,5u);
#endif
#if KUI_CE_REPORT_TICK
    tick_rows_first();
#endif
    row("N",s->trace.counts,5u);
#if KUI_CE_REPORT_TICK
    /* The threads before the music's history: a music report has room left
     * for its newest rows. */
    row("U",s->underrun.rows[0],5u);
    tick_rows_last();
    for(unsigned i=1;i<4u;i++) row("U",s->underrun.rows[i],5u);
#else
    for(unsigned i=0;i<4u;i++) row("U",s->underrun.rows[i],5u);
#endif
    /* Newest first: the lines left out for want of room are the oldest. */
    for(unsigned i=KUI_ARMADA_CE_STREAM_TRACE_ROWS;i--;) row("E",s->trace.events[i],5u);
    for(unsigned i=KUI_ARMADA_CE_STREAM_TRACE_ROWS;i--;) row("S",s->trace.samples[i],5u);
    memcpy(text+TEXT_END,tail,sizeof(tail)-1u);
}

/* ---- the save ---- */
#define SCR UINT32_C(0xffe00008)
#define SSR UINT32_C(0xffe00010)
#define RDR UINT32_C(0xffe00014)
#define SPTR UINT32_C(0xffe0001c)
#define STBCR UINT32_C(0xffc00004)
#define PDTRA UINT32_C(0xff800030)
#define CHCR1 UINT32_C(0xffa0001c)

static struct kui_loader_sd card;
static struct kui_loader_sd_stream stream;
static struct kui_loader_sd_bus bus;
static uint8_t sector[512] __attribute__((aligned(4)));

/* The game is over and SCI3 is never entered again: whatever its reception
 * was doing, end it. The receive channel and the port off, the card
 * deselected (which also ends a byte clocked half way), and the module's own
 * reset, which alone clears an overrun's halt (sci3.c, reset_module). That
 * reset keeps the pin register: SCI3 receives with the data output held
 * high as a port pin, and gives it back before anything is sent. */
static void quiet_port(void) {
    wr32(CHCR1,0u);
    wr8(SCR,0u);
    wr16(PDTRA,rd16(PDTRA)|0x80u);
    uint8_t status=rd8(SSR);
    if(status&0x40u) (void)rd8(RDR);
    wr8(SSR,status&(uint8_t)~0x78u);
    wr8(STBCR,rd8(STBCR)|1u);(void)rd8(STBCR);settle(64u);
    wr8(STBCR,rd8(STBCR)&(uint8_t)~1u);(void)rd8(STBCR);settle(64u);
    wr8(SPTR,0u);
}
static bool synced(void) {
    /* An error of the read stream stays for the first status, which clears
     * it: the second decides. */
    card.ready=true;
    if(kui_sci_sd_sync(&card)==KUI_LOADER_SD_OK) return true;
    card.ready=true;
    return kui_sci_sd_sync(&card)==KUI_LOADER_SD_OK;
}
/* The port is held from the one acquire to the power switch. */
static void port_held(void *context) {(void)context;}
/* First with the card as the reader left it, then once from its reset. */
static bool open_card(const struct kui_ce_report_seed *seed,bool reset) {
    bus=*kui_sci_sd_bus(); /* its byte form: no block transfer, no release */
    bus.begin=bus.end=port_held;bus.transfer_block=NULL;
    if(reset) return kui_loader_sd_init_bus(&card,&bus)==KUI_LOADER_SD_OK && synced();
    memset(&card,0,sizeof(card));
    card.bus=bus;card.blocks=seed->blocks;card.high_capacity=seed->high_capacity!=0u;card.ready=true;
    /* The card may still be sending: CMD12. An idle card calls it illegal,
     * so its status decides. */
    memset(&stream,0,sizeof(stream));stream.active=true;
    bus.select(bus.ctx,true);
    (void)kui_loader_sd_stream_stop(&card,&stream);
    return synced();
}
static bool both_blank(const struct kui_ce_report_seed *seed,bool *read) {
    *read=false;
    for(unsigned i=0;i<2u;i++) {
        if(kui_loader_sd_read(&card,seed->lba[i],1u,sector)!=KUI_LOADER_SD_OK) return false;
        if(kui_retail_crc32(0u,sector,sizeof(sector))!=seed->blank_crc[i]) {*read=true;return false;}
    }
    *read=true;return true;
}
static bool write_both(const struct kui_ce_report_seed *seed) {
    for(unsigned i=0;i<2u;i++)
        if(kui_sci_sd_write(&card,seed->lba[i],1u,text+i*512u)!=KUI_LOADER_SD_OK) return false;
    if(kui_sci_sd_sync(&card)!=KUI_LOADER_SD_OK) return false;
    for(unsigned i=0;i<2u;i++)
        if(kui_loader_sd_read(&card,seed->lba[i],1u,sector)!=KUI_LOADER_SD_OK ||
           memcmp(sector,text+i*512u,sizeof(sector))) return false;
    return true;
}
enum {SAVED,NO_FILE,FULL,BAD_FILE,CARD,LOST,CHANGED,VERDICTS};
static const char verdicts[VERDICTS][40]={
    "REPORT SAVED TO SD - POWER OFF",
    "NOT SAVED - NO KUI/SURVEY/STREAM.TXT",
    "NOT SAVED - STREAM.TXT IS FULL",
    "NOT SAVED - STREAM.TXT NOT USABLE",
    "NOT SAVED - CARD ERROR",
    "NOT SAVED - ITS PLACE WAS LOST",
    "NOT SAVED - ITS SLOT IS NOT BLANK"};
static unsigned save(const struct kui_armada_ce_excerpt_entry_snapshot *s) {
    const struct kui_ce_report_seed *seed=seed_address();
    if(seed->magic[0]!=KUI_CE_REPORT_MAGIC0 || seed->magic[1]!=KUI_CE_REPORT_MAGIC1 ||
       kui_retail_crc32(0u,seed,offsetof(struct kui_ce_report_seed,crc32))!=seed->crc32) return LOST;
    if(seed->state) return seed->state<=KUI_CE_REPORT_CARD?seed->state:LOST;
    for(unsigned i=0;i<2u;i++)
        if(seed->lba[i]<seed->partition_start || seed->lba[i]>=seed->partition_end ||
           seed->lba[i]>=seed->blocks) return LOST;
    if(seed->lba[0]==seed->lba[1]) return LOST;
    compose(s);
    quiet_port();
    if(kui_sci_sd_acquire()!=KUI_LOADER_SD_OK) return CARD;
    bool blank=false;
    for(unsigned attempt=0;attempt<2u;attempt++) {
        /* A port that stopped answering refuses everything until it is
         * taken anew. */
        if(attempt && !kui_sci_sd_healthy()) {
            kui_sci_sd_release();
            quiet_port();
            if(kui_sci_sd_acquire()!=KUI_LOADER_SD_OK) return CARD;
        }
        if(!open_card(seed,attempt!=0u)) continue;
        if(!blank) {
            bool read;
            blank=both_blank(seed,&read);
            if(read && !blank) return CHANGED;
            if(!blank) continue;
        }
        if(write_both(seed)) return SAVED;
    }
    return CARD;
}

void kui_armada_ce_stream_underrun_snapshot_core(struct kui_armada_ce_stream_underrun_snapshot *);
static uint32_t verdict; /* 1 + the verdict; 0: not tried */
/* The page is drawn again and again until the power goes off, each time with
 * this call: the report is saved at the first. The page's last line says
 * how that went. */
__attribute__((noipa)) void kui_armada_ce_stream_underrun_snapshot(
        struct kui_armada_ce_stream_underrun_snapshot *out) {
    struct kui_armada_ce_excerpt_entry_snapshot *s=(struct kui_armada_ce_excerpt_entry_snapshot *)
        (void *)((uint8_t *)out-offsetof(struct kui_armada_ce_excerpt_entry_snapshot,underrun));
    kui_armada_ce_stream_underrun_snapshot_core(out);
    if(!verdict) {
        verdict=1u+CARD;
        __asm__ __volatile__("" : : : "memory");
        verdict=1u+save(s);
    }
    s->report_labels[10]=(uint32_t)(uintptr_t)verdicts[verdict-1u];
}
