/* SPDX-License-Identifier: GPL-3.0-only */
/* TOY_TRAP_PAGE (docs/cdda-roadsters-reboot.md): a page where the game
 * would restart the console without a word. Diagnostic; low part only.
 *
 * The SDK's default handler, for every exception and interrupt the game has
 * no handler of its own for, puts all registers back and jumps to the system
 * return at AC000010, which restarts the console. This puts a jump to the
 * page there. And the CPU's two user breaks are set on instructions fetched
 * from the start-up ROM, through address 0 (a call of an empty pointer) and
 * at A0000000 (a restart by hand): such a jump raises event 1E0 before its
 * first instruction, which takes the same way.
 *
 * Not caught: a fault while SR.BL is set. The CPU then restarts by itself.
 *
 * All of it is in the low part, which outlives the worker in the game's
 * pool. Put in place again at every disc call: the game may write there. */
#define TRAP_REG(a,t) (*(volatile t *)(uintptr_t)UINT32_C(a))
enum { TRAP_LINES=4u, TRAP_WORDS=20u };
/* R0 to R15, PR, SPC, SSR, GBR: written by kui_native_trap_entry. */
volatile uint32_t kui_native_trap_saved[20];
static uint32_t trap_calls[TRAP_LINES][4],trap_count;
static struct retail_display_state trap_display;
extern void kui_native_trap_entry(void);

static bool trap_ram(uint32_t at) {
    return !(at&3u) && (at&UINT32_C(0x1f000000))==UINT32_C(0x0c000000) && (at>>29)!=7u;
}
static uint32_t trap_word(uint32_t at) {
    return trap_ram(at)?*(volatile const uint32_t *)(uintptr_t)at:UINT32_C(0xffffffff);
}
/* At every disc call, interrupts masked. A request (R7 0) is kept with its
 * first three parameters: for a read its sector, count and address. */
static void native_trap_call(uint32_t command,uint32_t parameters,uint32_t function) {
    volatile uint32_t *const low=(void *)(uintptr_t)UINT32_C(0xac000010);
    low[0]=UINT32_C(0xd00140fa);                 /* ldc r0,dbr; mov.l low[2],r0 */
    low[1]=UINT32_C(0x0009402b);                 /* jmp @r0; nop */
    low[2]=(uint32_t)(uintptr_t)kui_native_trap_entry;
    if(!trap_count) {
        /* The region in the game's pool may be gone when the page is due. */
        trap_display=display;
        TRAP_REG(0xffc00010,uint8_t)&=(uint8_t)~1u; /* STBCR2: the breaks have a clock */
        TRAP_REG(0xff200020,uint16_t)=0u;        /* BRCR: before the instruction, by VBR */
        TRAP_REG(0xff200000,uint32_t)=0u;        /* BARA, and BAMRA: the low 20 bits, any ASID */
        TRAP_REG(0xff200004,uint8_t)=0x0du;
        TRAP_REG(0xff20000c,uint32_t)=UINT32_C(0xa0000000);
        TRAP_REG(0xff200010,uint8_t)=0x05u;      /* BAMRB: the low 10 bits, any ASID */
        TRAP_REG(0xff200008,uint16_t)=0x14u;     /* BBRA, BBRB: instruction fetch */
        TRAP_REG(0xff200014,uint16_t)=0x14u;
        trap_count=1u;
    }
    if(function==KUI_GD_REQUEST) {
        uint32_t *line=trap_calls[trap_count++%TRAP_LINES];
        line[0]=command;
        for(unsigned i=0u;i<3u;i++) line[1u+i]=trap_word(parameters+4u*i);
    }
}
/* One line of the page: sixteen of them fit under the reader's build. */
static __attribute__((noinline)) void trap_row(const uint32_t *values,unsigned count) {
    char out[46],*next=out;
    for(unsigned i=0u;i<count;i++) {
        for(unsigned shift=32u;shift;) {
            shift-=4u;
            const unsigned digit=values[i]>>shift&15u;
            *next++=(char)(digit<10u?'0'+digit:'A'-10+digit);
        }
        *next++=' ';
    }
    *next=0;
    retail_display_line(out);
}
void kui_native_trap_page(void) __attribute__((noreturn,used));
void kui_native_trap_page(void) {
    const volatile uint32_t *const r=kui_native_trap_saved;
    const uint32_t vbr=UINT32_C(0x8c00f400);
    uint32_t row[5];
    retail_display_restore(&trap_display);
    retail_display_line("GAME CRASH");
    /* The event the SDK's entry kept for its table (its address is a literal
     * of the entry at VBR+100), then the CPU's own: exception, interrupt,
     * address. */
    row[0]=trap_word(trap_word(vbr+0x128u));
    row[1]=TRAP_REG(0xff000024,uint32_t);
    row[2]=TRAP_REG(0xff000028,uint32_t);
    row[3]=TRAP_REG(0xff00000c,uint32_t);
    row[4]=trap_count;
    trap_row(row,5u);
    /* Where it was (SPC), who called (PR), the stack, SR, GBR. */
    row[0]=r[17];row[1]=r[16];row[2]=r[15];row[3]=r[18];row[4]=r[19];
    trap_row(row,5u);
    for(unsigned i=0u;i<15u;i+=5u) {
        for(unsigned j=0u;j<5u;j++) row[j]=r[i+j];
        trap_row(row,5u);
    }
    /* The reader's region, whether a disc call was under way, and the
     * worker's terminal with its first word: is the worker still there? */
    row[0]=(uint32_t)(uintptr_t)kui_retail_async_region_storage;
    row[1]=trap_word(row[0]);
    row[2]=kui_retail_hook_active;
    row[3]=trap_word((uint32_t)(uintptr_t)&kui_vmu_observe_boot_control.terminal+UINT32_C(0x20000000));
    row[4]=trap_word(row[3]&~3u);
    trap_row(row,5u);
    for(unsigned i=0u;i<TRAP_LINES;i++) /* the last request last */
        trap_row(trap_calls[(trap_count+i)%TRAP_LINES],4u);
    for(unsigned i=0u;i<TRAP_WORDS;i+=5u) {
        for(unsigned j=0u;j<5u;j++) row[j]=trap_word(r[15]+4u*(i+j));
        trap_row(row,5u);
    }
    for(;;) __asm__ volatile("nop");
}
