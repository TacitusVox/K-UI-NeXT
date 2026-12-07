/* SPDX-License-Identifier: GPL-3.0-only */
/* Execute the linked RAM-map fill (stage) and report (resident) on a model of
 * main RAM with a write-back data cache that the P2 alias bypasses. A small
 * integer SH-4 interpreter runs only the instructions these functions use and
 * stops on anything else. A LOW build (it links _ram_map_row) runs the whole
 * linked stop page, native_reader_report, with display registers and the
 * frame as write-only sinks, and checks both rows and the stack it uses.
 * Usage: test-ram-map STAGE.elf RESIDENT.elf */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RAM_BASE UINT32_C(0x0c000000)
#define RAM_BYTES UINT32_C(0x01000000)
#define LINE 32u
#define KEY UINT32_C(0x4b55494e)
#define PAGE UINT32_C(0x20000)
#define LOW_BEGIN UINT32_C(0x8c370000)
#define LOW_PAGE UINT32_C(0x2000)
#define PAGES (RAM_BYTES/PAGE)
#define STAGE UINT32_C(0x8ce00000)
#define STACK_PAGE UINT32_C(0x8cfe0000)
#define RETURN UINT32_C(0x8c00f000) /* Never executed: the call's sentinel PR. */
#define STEP_LIMIT 100000000ul /* Per call: a 16 MiB scan is about 50M. */

static uint8_t ram[RAM_BYTES],copy[RAM_BYTES],cache[RAM_BYTES];
static uint8_t state[RAM_BYTES/LINE]; /* 0 invalid, 1 clean, 2 dirty */
static bool cache_on,ocbp_is_nop,low;
static unsigned long checks,steps,purges;
static uint32_t lowest_sp;

static void fail(const char *what,uint32_t value) {
    fprintf(stderr,"RAM map model: %s (0x%08x)\n",what,(unsigned)value);exit(1);
}
#define CHECK(x) do {++checks;if(!(x)) fail("check failed: " #x,__LINE__);} while(0)

static uint32_t at(uint32_t address,unsigned bytes) {
    uint32_t area=address>>29,physical=address&UINT32_C(0x1fffffff);
    if((area!=0u && area!=4u && area!=5u) || physical<RAM_BASE ||
       physical-RAM_BASE>RAM_BYTES-bytes || (address&(bytes-1u))) fail("access outside main RAM",address);
    return physical-RAM_BASE;
}
static bool cached(uint32_t address) {return cache_on && address>>29!=5u;}
/* The stop page's display registers and frame: P2 stores only. */
static bool sink(uint32_t address) {
    uint32_t physical=address&UINT32_C(0x1fffffff);
    return address>>29==5u && ((physical>=UINT32_C(0x005f8000) && physical<UINT32_C(0x005fa000)) ||
                               (physical>=UINT32_C(0x05000000) && physical<UINT32_C(0x05800000)));
}
static void allocate(uint32_t offset) {
    uint32_t line=offset/LINE;
    if(!state[line]) {memcpy(cache+line*LINE,ram+line*LINE,LINE);state[line]=1u;}
}
static uint32_t rd(uint32_t address,unsigned bytes) {
    uint32_t offset=at(address,bytes),value=0;const uint8_t *from=ram;
    if(cached(address)) {allocate(offset);from=cache;}
    for(unsigned i=0;i<bytes;i++) value|=(uint32_t)from[offset+i]<<(8u*i);
    return value;
}
static void wr(uint32_t address,uint32_t value,unsigned bytes) {
    if(low && sink(address)) return;
    uint32_t offset=at(address,bytes);uint8_t *to=ram;
    if(cached(address)) {allocate(offset);state[offset/LINE]=2u;to=cache;}
    for(unsigned i=0;i<bytes;i++) to[offset+i]=(uint8_t)(value>>(8u*i));
}
static void purge(uint32_t address) {
    uint32_t line=at(address&~(LINE-1u),1u)/LINE;++purges;
    if(ocbp_is_nop) return;
    if(state[line]==2u) memcpy(ram+line*LINE,cache+line*LINE,LINE);
    state[line]=0u;
}
static uint16_t fetch(uint32_t pc) {uint32_t o=at(pc,2u);return (uint16_t)(ram[o]|ram[o+1u]<<8);}

/* ELF32 little-endian SH: PT_LOAD segments into RAM, and symbol lookup. */
struct image {uint8_t *data;size_t bytes;};
static uint32_t u32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|p[1]<<8);}
static struct image load_file(const char *path) {
    FILE *f=fopen(path,"rb");struct image i={0};
    if(!f) fail("cannot open ELF",0);
    fseek(f,0,SEEK_END);i.bytes=(size_t)ftell(f);fseek(f,0,SEEK_SET);
    if(!(i.data=malloc(i.bytes)) || fread(i.data,1,i.bytes,f)!=i.bytes) fail("cannot read ELF",0);
    fclose(f);
    if(i.bytes<52u || memcmp(i.data,"\177ELF\1\1",6) || u16(i.data+18)!=42u) fail("not an SH ELF32",0);
    return i;
}
static void load_segments(const struct image *e) {
    uint32_t ph=u32(e->data+28);unsigned count=u16(e->data+44),size=u16(e->data+42);
    for(unsigned k=0;k<count;k++) {
        const uint8_t *h=e->data+ph+k*size;
        if(u32(h)!=1u) continue;
        uint32_t offset=u32(h+4),vaddr=u32(h+8),filesz=u32(h+16),memsz=u32(h+20);
        if(offset>e->bytes || filesz>e->bytes-offset || filesz>memsz) fail("bad segment",vaddr);
        for(uint32_t i=0;i<memsz;i++) ram[at(vaddr+i,1u)]=i<filesz?e->data[offset+i]:0u;
    }
}
static bool find_symbol(const struct image *e,const char *name,uint32_t *value) {
    uint32_t sh=u32(e->data+32);unsigned count=u16(e->data+48),size=u16(e->data+46);
    for(unsigned k=0;k<count;k++) {
        const uint8_t *s=e->data+sh+k*size;
        if(u32(s+4)!=2u) continue; /* SHT_SYMTAB */
        const uint8_t *strings=e->data+u32(e->data+sh+u32(s+24)*size+16);
        uint32_t base=u32(s+16),bytes=u32(s+20);
        for(uint32_t i=0;i+16u<=bytes;i+=16u)
            if(!strcmp((const char *)strings+u32(e->data+base+i),name)) {*value=u32(e->data+base+i+4);return true;}
    }
    return false;
}
static uint32_t symbol(const struct image *e,const char *name) {
    uint32_t sh=u32(e->data+32);unsigned count=u16(e->data+48),size=u16(e->data+46);
    for(unsigned k=0;k<count;k++) {
        const uint8_t *s=e->data+sh+k*size;
        if(u32(s+4)!=2u) continue; /* SHT_SYMTAB */
        const uint8_t *strings=e->data+u32(e->data+sh+u32(s+24)*size+16);
        uint32_t base=u32(s+16),bytes=u32(s+20);
        for(uint32_t i=0;i+16u<=bytes;i+=16u)
            if(!strcmp((const char *)strings+u32(e->data+base+i),name)) return u32(e->data+base+i+4);
    }
    fail("missing symbol",0);
    return 0;
}

/* The interpreter: every instruction the two functions compile to. */
struct cpu {uint32_t r[16],pc,pr;bool t;};
static uint32_t hook_line,hook_values,hook_resident_line;
static char shown[64];
/* Every line the resident's stop page drew, in order. */
static char lines[24][64];
static unsigned line_count;
static uint32_t shown_values[8];
static unsigned shown_count;
static int32_t s8(uint32_t v) {return (int32_t)(int8_t)(uint8_t)v;}
static int32_t s12(uint32_t v) {return v&0x800u?(int32_t)v-0x1000:(int32_t)v;}
static void plain(struct cpu *c,uint16_t op,uint32_t pc) {
    unsigned n=(op>>8)&15u,m=(op>>4)&15u;uint32_t *r=c->r;
    switch(op>>12) {
    case 0x0:
        if(op==0x0009u) return;
        if((op&0xf0ffu)==0x00a3u) {purge(r[n]);return;}
        if((op&0xf0ffu)==0x0029u) {r[n]=c->t;return;}
        switch(op&15u) {
        case 4: wr(r[0]+r[n],r[m],1u);return;
        case 5: wr(r[0]+r[n],r[m],2u);return;
        case 6: wr(r[0]+r[n],r[m],4u);return;
        case 12: r[n]=(uint32_t)s8(rd(r[0]+r[m],1u));return;
        case 13: r[n]=(uint32_t)(int32_t)(int16_t)rd(r[0]+r[m],2u);return;
        case 14: r[n]=rd(r[0]+r[m],4u);return;
        }
        break;
    case 0x1: wr(r[n]+4u*(op&15u),r[m],4u);return;
    case 0x2:
        switch(op&15u) {
        case 0: wr(r[n],r[m],1u);return;
        case 1: wr(r[n],r[m],2u);return;
        case 2: wr(r[n],r[m],4u);return;
        case 4: r[n]-=1u;wr(r[n],r[m],1u);return;
        case 5: r[n]-=2u;wr(r[n],r[m],2u);return;
        case 6: r[n]-=4u;wr(r[n],r[m],4u);return;
        case 8: c->t=!(r[n]&r[m]);return;
        case 9: r[n]&=r[m];return;
        case 10: r[n]^=r[m];return;
        case 11: r[n]|=r[m];return;
        }
        break;
    case 0x3:
        switch(op&15u) {
        case 0: c->t=r[n]==r[m];return;
        case 2: c->t=r[n]>=r[m];return;
        case 3: c->t=(int32_t)r[n]>=(int32_t)r[m];return;
        case 6: c->t=r[n]>r[m];return;
        case 7: c->t=(int32_t)r[n]>(int32_t)r[m];return;
        case 8: r[n]-=r[m];return;
        case 12: r[n]+=r[m];return;
        }
        break;
    case 0x4:
        switch(op&0xffu) {
        case 0x00: c->t=r[n]>>31;r[n]<<=1;return;
        case 0x11: c->t=(int32_t)r[n]>=0;return;
        case 0x15: c->t=(int32_t)r[n]>0;return;
        case 0x01: c->t=r[n]&1u;r[n]>>=1;return;
        case 0x08: r[n]<<=2;return;
        case 0x09: r[n]>>=2;return;
        case 0x10: --r[n];c->t=!r[n];return;
        case 0x18: r[n]<<=8;return;
        case 0x19: r[n]>>=8;return;
        case 0x22: r[n]-=4u;wr(r[n],c->pr,4u);return;
        case 0x26: c->pr=rd(r[n],4u);r[n]+=4u;return;
        case 0x28: r[n]<<=16;return;
        case 0x29: r[n]>>=16;return;
        }
        if((op&15u)==13u) { /* SHLD */
            int32_t sh=(int32_t)r[m];
            r[n]=sh>=0?r[n]<<(sh&31):((sh&31)?r[n]>>(32-(sh&31)):0u);return;
        }
        break;
    case 0x5: r[n]=rd(r[m]+4u*(op&15u),4u);return;
    case 0x6:
        switch(op&15u) {
        case 0: r[n]=(uint32_t)s8(rd(r[m],1u));return;
        case 1: r[n]=(uint32_t)(int32_t)(int16_t)rd(r[m],2u);return;
        case 2: r[n]=rd(r[m],4u);return;
        case 3: r[n]=r[m];return;
        case 4: r[n]=(uint32_t)s8(rd(r[m],1u));if(n!=m) r[m]+=1u;return;
        case 5: r[n]=(uint32_t)(int32_t)(int16_t)rd(r[m],2u);if(n!=m) r[m]+=2u;return;
        case 6: r[n]=rd(r[m],4u);if(n!=m) r[m]+=4u;return;
        case 7: r[n]=~r[m];return;
        case 11: r[n]=0u-r[m];return;
        case 14: r[n]=(uint32_t)s8(r[m]);return;
        case 15: r[n]=(uint32_t)(int32_t)(int16_t)r[m];return;
        case 12: r[n]=r[m]&0xffu;return;
        case 13: r[n]=r[m]&0xffffu;return;
        }
        break;
    case 0x7: r[n]+=(uint32_t)s8(op);return;
    case 0x8:
        if(n==8u) {c->t=r[0]==(uint32_t)s8(op);return;}
        if(n==0u) {wr(r[m]+(op&15u),r[0],1u);return;}
        if(n==1u) {wr(r[m]+2u*(op&15u),r[0],2u);return;}
        if(n==4u) {r[0]=(uint32_t)s8(rd(r[m]+(op&15u),1u));return;}
        if(n==5u) {r[0]=(uint32_t)(int32_t)(int16_t)rd(r[m]+2u*(op&15u),2u);return;}
        break;
    case 0x9: r[n]=(uint32_t)(int32_t)(int16_t)rd(pc+4u+2u*(op&255u),2u);return;
    case 0xc:
        switch(n) {
        case 7: r[0]=((pc+4u)&~3u)+4u*(op&255u);return;
        case 8: c->t=!(r[0]&(op&255u));return;
        case 9: r[0]&=op&255u;return;
        case 11: r[0]|=op&255u;return;
        }
        break;
    case 0xd: r[n]=rd(((pc+4u)&~3u)+4u*(op&255u),4u);return;
    case 0xe: r[n]=(uint32_t)s8(op);return;
    }
    fail("instruction outside the modelled set",op);
}
static bool pc_relative(uint16_t op) {return op>>12==0x9u || op>>12==0xdu || op>>8==0xc7u;}
/* Returns 0 for a plain instruction, 1 for a branch taken now, 2 for a branch
 * taken after its delay slot, 3 for a delayed branch not taken. */
static int branch(struct cpu *c,uint16_t op,uint32_t pc,uint32_t *target) {
    switch(op>>8) {
    case 0x89: if(c->t) {*target=pc+4u+2u*(uint32_t)s8(op);return 1;} *target=pc+2u;return 1;
    case 0x8b: if(!c->t) {*target=pc+4u+2u*(uint32_t)s8(op);return 1;} *target=pc+2u;return 1;
    case 0x8d: if(c->t) {*target=pc+4u+2u*(uint32_t)s8(op);return 2;} return 3;
    case 0x8f: if(!c->t) {*target=pc+4u+2u*(uint32_t)s8(op);return 2;} return 3;
    }
    if(op>>12==0xau) {*target=pc+4u+2u*(uint32_t)s12(op&0xfffu);return 2;}
    if(op>>12==0xbu) {c->pr=pc+4u;*target=pc+4u+2u*(uint32_t)s12(op&0xfffu);return 2;}
    if(op==0x000bu) {*target=c->pr;return 2;}
    if((op&0xf0ffu)==0x402bu) {*target=c->r[(op>>8)&15u];return 2;}
    if((op&0xf0ffu)==0x400bu) {*target=c->r[(op>>8)&15u];c->pr=pc+4u;return 2;}
    return 0;
}
static bool hook(struct cpu *c) {
    if(c->pc==hook_line || (hook_values && c->pc==hook_values) || (hook_resident_line && c->pc==hook_resident_line)) {
        unsigned i=0;
        for(;i+1u<sizeof(shown) && (shown[i]=(char)rd(c->r[4]+i,1u));i++) {}
        shown[i]=0;shown_count=0;
        if(c->pc==hook_resident_line) {
            CHECK(line_count<sizeof(lines)/sizeof(lines[0]));
            memcpy(lines[line_count++],shown,sizeof(shown));
        }
        if(hook_values && c->pc==hook_values) {
            CHECK(c->r[6]<=8u);shown_count=c->r[6];
            for(unsigned k=0;k<shown_count;k++) shown_values[k]=rd(c->r[5]+4u*k,4u);
        }
        c->pc=c->pr;return true;
    }
    return false;
}
static void run(uint32_t entry,uint32_t stack,uint32_t r4) {
    struct cpu c;memset(&c,0,sizeof(c));
    for(unsigned i=0;i<16u;i++) c.r[i]=UINT32_C(0x5a5a0000)+i;
    c.r[4]=r4;c.r[15]=stack;c.pr=RETURN;c.pc=entry;lowest_sp=stack;
    uint32_t saved[16];memcpy(saved,c.r,sizeof(saved));
    for(unsigned long count=0;c.pc!=RETURN;++steps) {
        if(++count>STEP_LIMIT) fail("step limit",c.pc);
        if(c.r[15]<lowest_sp) lowest_sp=c.r[15];
        if(hook(&c)) continue;
        uint32_t pc=c.pc,target=0;uint16_t op=fetch(pc);
        switch(branch(&c,op,pc,&target)) {
        case 0: plain(&c,op,pc);c.pc=pc+2u;break;
        case 1: c.pc=target;break;
        case 3: c.pc=pc+2u;break;
        default: {
            uint16_t slot=fetch(pc+2u);uint32_t ignored;
            if(pc_relative(slot) || branch(&c,slot,pc+2u,&ignored)) fail("unmodelled delay slot",slot);
            plain(&c,slot,pc+2u);c.pc=target;
        }
        }
    }
    /* The SH C ABI: R8..R15 survive the call. */
    for(unsigned i=8u;i<16u;i++) CHECK(c.r[i]==saved[i]);
}

static uint32_t exec_bytes_symbol,stage_end,fill,report,stack_top,stack_bottom;
/* Whether the fill marks this word. A LOW build marks from the executable's
 * end rounded to 8 KiB, so a page is wholly marked exactly when its first
 * word is, for 8 KiB and 128 KiB pages alike. */
static bool filled(uint32_t address,uint32_t exec_bytes) {
    uint32_t align=low?LOW_PAGE:PAGE;
    uint32_t first=(UINT32_C(0x8c010000)+exec_bytes+align-1u)&~(align-1u);
    uint32_t stage_top=(stage_end+PAGE-1u)&~(PAGE-1u);
    return address>=first && !(address>=STAGE && address<stage_top) && address<STACK_PAGE;
}
static void seed(void) {
    uint32_t x=UINT32_C(0x2545f491);
    for(uint32_t i=0;i<RAM_BYTES;i++) {x^=x<<13;x^=x>>17;x^=x<<5;ram[i]=(uint8_t)x;}
    /* Random RAM never matches the pattern by accident. */
    for(uint32_t i=0;i<RAM_BYTES;i+=4u) if(u32(ram+i)==((UINT32_C(0x8c000000)+i)^KEY)) ram[i]^=1u;
    memset(state,0,sizeof(state));
}
/* The stage's last step: caches off, exactly as the relay runs it. */
static void run_fill(uint32_t exec_bytes) {
    cache_on=false;
    wr(exec_bytes_symbol,exec_bytes,4u);
    memcpy(copy,ram,RAM_BYTES);
    shown[0]=0;
    run(fill,UINT32_C(0x8cfeffe0),0u);
    CHECK(!strcmp(shown,"RAM MAP TEST - FREE PAGES MARKED"));
    for(uint32_t o=0;o<RAM_BYTES;o+=4u) {
        uint32_t a=UINT32_C(0x8c000000)+o;
        if(filled(a,exec_bytes)) {if(u32(ram+o)!=(a^KEY)) fail("fill missed a word",a);}
        else if(u32(ram+o)!=u32(copy+o)) fail("fill wrote outside its pages",a);
    }
    ++checks;
}
/* A row's four words as the stop page prints them: eight hex digits each,
 * separated by single spaces. */
static void parse_row(const char *text,uint32_t out[4]) {
    for(unsigned k=0;k<4u;k++) {
        uint32_t v=0;
        for(unsigned d=0;d<8u;d++) {
            char ch=text[9u*k+d];
            CHECK((ch>='0' && ch<='9') || (ch>='A' && ch<='F'));
            v=v<<4|(uint32_t)(ch<='9'?ch-'0':ch-'A'+10);
        }
        CHECK(k==3u || text[9u*k+8u]==' ');
        out[k]=v;
    }
}
/* Where a LOW build's stop label lives for the call: below IP.BIN's end,
 * outside every page the fill or the rows cover. */
#define LABEL UINT32_C(0x8c00f100)
static const char *const stop_label="IMAGE READ FAILED";
/* Menu return or a stop: the game's cache is on and may hold dirty or stale
 * lines. expected holds the RAM row, then (LOW builds) the LOW row. */
static void run_report(const uint32_t expected[8]) {
    cache_on=true;
    unsigned long before=purges;
    shown[0]=0;line_count=0;
    if(!low) {
        run(report,UINT32_C(0x8c007cf0),0u);
        CHECK(!strcmp(shown,"RAM") && shown_count==4u);
        CHECK(purges-before==RAM_BYTES/4u);
        for(unsigned k=0;k<4u;k++) CHECK(shown_values[k]==expected[k]);
        return;
    }
    for(unsigned i=0;i<=strlen(stop_label);i++) wr((LABEL+i)|UINT32_C(0x20000000),(uint8_t)stop_label[i],1u);
    run(report,stack_top,LABEL);
    /* The guarded service stack holds the whole stop page. */
    CHECK(lowest_sp>=stack_bottom);
    CHECK(purges-before==RAM_BYTES/4u+128u*LOW_PAGE/4u);
    /* The restore's own lines, then the label and the two rows, and no
     * FN CMD or LBA COUNT DEST: this build gives their bytes to LOW. */
    CHECK(line_count>=5u);
    for(unsigned i=0;i<line_count;i++)
        CHECK(strcmp(lines[i],"FN CMD") && strcmp(lines[i],"LBA COUNT DEST"));
    if(getenv("RAM_MAP_SHOW_LINES")) for(unsigned i=0;i<line_count;i++) fprintf(stderr,"line %u: %s\n",i,lines[i]);
    char (*tail)[64]=lines+line_count-5u;
    CHECK(!strcmp(tail[0],stop_label) && !strcmp(tail[1],"RAM") && !strcmp(tail[3],"LOW"));
    uint32_t row[4];
    parse_row(tail[2],row);
    for(unsigned k=0;k<4u;k++) CHECK(row[k]==expected[k]);
    parse_row(tail[4],row);
    for(unsigned k=0;k<4u;k++) CHECK(row[k]==expected[4u+k]);
}
static void expect_row(uint32_t begin,uint32_t page_bytes,uint32_t exec_bytes,
                       const uint32_t *touched,unsigned count,uint32_t out[4]) {
    memset(out,0,4u*sizeof(*out));
    for(uint32_t page=0;page<128u;page++) {
        uint32_t base=begin+page*page_bytes;bool unused=filled(base,exec_bytes);
        for(unsigned k=0;k<count;k++) if((touched[k]&~(page_bytes-1u))==base) unused=false;
        if(unused) out[page/32u]|=UINT32_C(1)<<(page%32u);
    }
}
static void expect_map(uint32_t exec_bytes,const uint32_t *touched,unsigned count,uint32_t out[8]) {
    expect_row(UINT32_C(0x8c000000),PAGE,exec_bytes,touched,count,out);
    expect_row(LOW_BEGIN,LOW_PAGE,exec_bytes,touched,count,out+4);
}
int main(int argc,char **argv) {
    if(argc!=3) fail("usage: test-ram-map STAGE.elf RESIDENT.elf",0);
    struct image stage=load_file(argv[1]),resident=load_file(argv[2]);
    fill=symbol(&stage,"_ram_map_fill");exec_bytes_symbol=symbol(&stage,"_exec_bytes");
    hook_line=symbol(&stage,"_retail_display_line");stage_end=symbol(&stage,"__retail_stage_bss_end");
    uint32_t row_symbol;
    low=find_symbol(&resident,"_ram_map_row",&row_symbol);
    if(low) {
        /* The stop page itself: its report is inlined into it. */
        report=symbol(&resident,"_native_reader_report");
        hook_resident_line=symbol(&resident,"_retail_display_line");
        if(!find_symbol(&resident,"_retail_display_values",&hook_values)) hook_values=0u;
        stack_top=symbol(&resident,"__retail_hook_stack");
        stack_bottom=symbol(&resident,"__retail_hook_stack_bottom");
        CHECK(stack_top-stack_bottom==352u);
        CHECK(symbol(&resident,"__retail_resident_bss_end")<=stack_bottom);
    } else {
        report=symbol(&resident,"_ram_map_report");hook_values=symbol(&resident,"_retail_display_values");
    }
    CHECK(symbol(&stage,"__kui_native_ram_map_stage")==1u);
    CHECK(symbol(&resident,"__kui_native_ram_map_resident")==1u);
    CHECK(stage_end>STAGE && stage_end<UINT32_C(0x8cf00000));

    /* Crazy Taxi 2's executable size, then sizes that end on, just past and
     * just before a page boundary, and the largest the stage accepts. */
    static const uint32_t sizes[]={1452148u,0x10000u,0x10004u,0x0fffcu,0xbff000u,
                                   /* US Speed Devils: LOW's first marked page is 8C378000. */
                                   3564486u};
    for(unsigned s=0;s<sizeof(sizes)/sizeof(sizes[0]);s++) {
        seed();load_segments(&stage);load_segments(&resident);
        run_fill(sizes[s]);
        uint32_t expected[8];
        if(sizes[s]==3564486u && low) {
            expect_map(sizes[s],NULL,0u,expected);
            CHECK(expected[4]==UINT32_C(0xfffffff0) && expected[5]==UINT32_C(0xffffffff));
        }
        /* An untouched session: every filled page reads unused. */
        expect_map(sizes[s],NULL,0u,expected);
        run_report(expected);
        /* Game activity of every kind: a cached store left dirty (only
         * OCBP publishes it), an uncached store, DMA under a stale clean line
         * the CPU read first, one byte at a page's last word and a page's
         * first word. Only those pages lose their bit. */
        uint32_t touched[]={UINT32_C(0x8cd2a000),UINT32_C(0x8cd64104),UINT32_C(0x8ce81230),
                            UINT32_C(0x8cf9fffc),UINT32_C(0x8cc40000),
                            /* LOW: a 32-byte block header left dirty at the
                             * predicted US channel 1 start (one LOW page and
                             * one RAM page), LOW's last word uncached,
                             * and the word just below LOW. */
                            UINT32_C(0x8c3aa3a0),UINT32_C(0x8c46fffc),UINT32_C(0x8c36fffc)};
        cache_on=true;
        wr(touched[0],0x11111111u,4u);
        wr(touched[1]|UINT32_C(0x20000000),0x22222222u,4u);
        (void)rd(touched[2],4u);ram[at(touched[2],4u)]^=0x80u;
        wr(touched[3]|UINT32_C(0x20000000),rd(touched[3]|UINT32_C(0x20000000),4u)^0x00010000u,4u);
        wr(touched[4],0u,1u);
        /* A 32-byte block header, every word stored through the cache. */
        for(uint32_t k=0;k<32u;k+=4u) wr(touched[5]+k,0x8c3aa3c0u+k,4u);
        wr(touched[6]|UINT32_C(0x20000000),0u,4u);
        wr(touched[7],0x33333333u,4u);
        expect_map(sizes[s],touched,8u,expected);
        run_report(expected);
        /* The dirty store reached RAM through the report's own OCBP. */
        CHECK(u32(ram+at(touched[0],4u))==0x11111111u);
    }
    /* Without OCBP the dirty store escapes, while the uncached read still
     * sees DMA under a stale line: the purge is load-bearing for one case
     * only, and the model tells the two apart. */
    seed();load_segments(&stage);load_segments(&resident);run_fill(1452148u);
    cache_on=true;ocbp_is_nop=true;
    uint32_t dirty=UINT32_C(0x8cd2a000),stale=UINT32_C(0x8ce81230),expected[8];
    wr(dirty,0x11111111u,4u);(void)rd(stale,4u);ram[at(stale,4u)]^=0x80u;
    expect_map(1452148u,&stale,1u,expected);
    run_report(expected);
    ocbp_is_nop=false;
    if(low) printf("RAM map LOW: stop page used %u of 352 stack bytes\n",(unsigned)(stack_top-lowest_sp));
    printf("RAM map: %lu checks, %lu SH instructions executed from the linked fill and report\n",
        checks,steps);
    return 0;
}
