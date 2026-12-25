/* SPDX-License-Identifier: GPL-3.0-only */
/* The method table that the game's own threads use (KUI_CE_CDDA_SOUND_RESTART,
 * kui_armada_ce_stream_native_table): its words, its publication and refusals,
 * and its two bridges run on a small model of the SH-4 in user mode, where a
 * load, a store or a jump at 0x80000000 or above is an address error. */
#define KUI_WINCE_CDDA_WORMS 1
#define main worms_unused_native_fixture_main
#include "test_armada_ce_stream_native.c"
#undef main

#define TABLE_AT KUI_ARMADA_CE_STREAM_TABLE_AT
#define BRIDGE_AT(i) (KUI_ARMADA_CE_STREAM_BRIDGE_AT+(i)*KUI_ARMADA_CE_STREAM_VENEER_PUBLISH_BYTES)
#define ADD_REF UINT32_C(0x8ced0488)
#define RELEASE UINT32_C(0x8ced0458)
#define STACK UINT32_C(0x0c07ff00)
#define RETURN UINT32_C(0x0c011234)

static unsigned stores,publications,flushes,store_fails;
static bool publication_ok,flush_ok,leaves;
static bool page_read(void *context,uint32_t address,uint32_t *value) {
    if(address==api.owner_process+8u) {*value=model.owner_handle;return true;}
    if(address==api.owner_process+12u) {*value=model.owner_slot;return true;}
    return read32(context,address,value);
}
static bool page_write(void *context,uint32_t address,uint32_t value) {
    CHECK(context==&model && model.created && !publications);
    CHECK(address>=BACKING+BRIDGE_AT(0u) && address<BACKING+TABLE_AT+64u && !(address&3u));
    if(++stores==store_fails) return false;
    model.memory[(address-BACKING)/4u]=value;return true;
}
static bool page_publish(void *context,uint32_t address,uint32_t bytes) {
    CHECK(context==&model && stores==52u && !publications && !flushes);
    CHECK(address==BACKING+128u && bytes==256u);++publications;return publication_ok;
}
static uint32_t page_call(void *context,uint32_t target,const uint32_t args[8]) {
    CHECK(context==&model && target==IFLUSH && publications==1u);
    CHECK(args[0]==api.owner_handle && args[1]==ALLOCATION+128u && args[2]==256u);
    ++flushes;if(leaves) model.process=PROCESS_BASE;
    return flush_ok?1u:0u;
}
static const struct kui_armada_ce_stream_native_ops page_ops={
    &model,page_call,page_read,page_write,page_publish,context_ttb,context_ccr,context_sr
};
static uint32_t methods[KUI_ARMADA_CE_STREAM_TABLE_METHODS+1u];
static void ready(void) {
    reset();api.owner_process=KUI_ARMADA_CE_LIVE_PROCESS_BASE+5u*KUI_ARMADA_CE_LIVE_PROCESS_STRIDE;
    model.process=api.owner_process;ops.read32=page_read;CHECK(start());
    stores=publications=flushes=store_fails=0u;publication_ok=flush_ok=true;leaves=false;
    for(unsigned i=0;i<sizeof(methods)/sizeof(*methods);i++) methods[i]=0x01d41800u+0x40u*i;
    methods[1]=ADD_REF;methods[2]=RELEASE;
}
static bool table(uint32_t count,uint32_t *out) {
    return kui_armada_ce_stream_native_table(&state,&page_ops,methods,count,out);
}

/* The bridge's own instructions and no other. */
static struct {uint32_t r[16],pc,pr,t,kernel,modes,entered,argument,returns;} cpu;
static uint32_t stack[64];
static uint32_t *memory(uint32_t address,bool store) {
    CHECK(!(address&3u) && (cpu.kernel || address<0x80000000u));
    if(address>=STACK-sizeof(stack) && address<STACK) return &stack[(address-(STACK-sizeof(stack)))/4u];
    CHECK(!store && address>=ALLOCATION && address<ALLOCATION+4096u);
    return &model.memory[(address-ALLOCATION)/4u];
}
static void execute(uint32_t pc);
static uint16_t fetch(uint32_t address) {
    CHECK(!(address&1u));uint32_t w=*memory(address&~3u,false);
    return (uint16_t)(address&2u?w>>16:w);
}
/* A called function returns with every register that a callee may use lost. */
static void called(uint32_t target) {
    uint32_t result;
    CHECK(cpu.r[15]>=STACK-sizeof(stack) && cpu.r[15]+16u<=STACK); /* The home area. */
    for(unsigned i=0;i<4u;i++) *memory(cpu.r[15]+4u*i,true)=0xa5a5a5a5u;
    if(target==KMODE) {
        ++cpu.modes;result=cpu.kernel;cpu.kernel=cpu.r[4];CHECK(cpu.kernel<2u);
    } else {
        CHECK(cpu.kernel && (target==ADD_REF || target==RELEASE));
        CHECK(!cpu.entered);cpu.entered=target;cpu.argument=cpu.r[4];result=cpu.returns;
    }
    for(unsigned i=1;i<8u;i++) cpu.r[i]=0xdead0000u+i;
    cpu.r[0]=result;cpu.t=1u;
}
static void execute(uint32_t pc) {
    uint16_t w=fetch(pc);unsigned n=w>>8&15u,m=w>>4&15u;
    cpu.pc=pc+2u;
    if((w&0xf00fu)==0x2006u) {uint32_t v=cpu.r[m];cpu.r[n]-=4u;*memory(cpu.r[n],true)=v;}
    else if((w&0xf0ffu)==0x4022u) {cpu.r[n]-=4u;*memory(cpu.r[n],true)=cpu.pr;}
    else if((w&0xf0ffu)==0x4026u) {cpu.pr=*memory(cpu.r[n],false);cpu.r[n]+=4u;}
    else if((w&0xf00fu)==0x6006u) {uint32_t v=*memory(cpu.r[m],false);cpu.r[m]+=4u;cpu.r[n]=v;}
    else if((w&0xf000u)==0x7000u) cpu.r[n]+=(uint32_t)(int32_t)(int8_t)w;
    else if((w&0xf000u)==0xe000u) cpu.r[n]=(uint32_t)(int32_t)(int8_t)w;
    else if((w&0xf00fu)==0x6003u) cpu.r[n]=cpu.r[m];
    else if((w&0xf000u)==0xd000u) cpu.r[n]=*memory((pc&~3u)+4u+4u*(w&255u),false);
    else if((w&0xf0ffu)==0x0002u) {CHECK(cpu.kernel);cpu.r[n]=0x40000000u;}
    else if((w&0xf0ffu)==0x4000u) {cpu.t=cpu.r[n]>>31;cpu.r[n]<<=1;}
    else if((w&0xff00u)==0x8b00u) {if(!cpu.t) cpu.pc=pc+4u+2u*(uint32_t)(int32_t)(int8_t)w;}
    else if(w==0x0009u) {}
    else if((w&0xf000u)==0xa000u || (w&0xf0ffu)==0x400bu || w==0x000bu) {
        uint32_t to=w==0x000bu?cpu.pr:(w&0xf000u)==0xa000u?pc+4u+2u*(w&0xfffu):cpu.r[n];
        bool call=(w&0xf0ffu)==0x400bu;
        if(call) cpu.pr=pc+4u;
        execute(pc+2u);
        if(call) {called(to);to=cpu.pr;}
        cpu.pc=to;
    } else {fprintf(stderr,"unexpected instruction %04x\n",w);abort();}
}
static void enter(uint32_t copy,unsigned slot,uint32_t expected,uint32_t kernel) {
    memset(&cpu,0,sizeof(cpu));memset(stack,0,sizeof(stack));
    for(unsigned i=0;i<15u;i++) cpu.r[i]=0x01000000u+i;
    cpu.kernel=kernel;cpu.returns=0x1234u+slot;cpu.r[4]=0x001c24e0u;cpu.r[15]=STACK;cpu.pr=RETURN;
    /* As the game does: the device's table, the method, the jump. */
    cpu.pc=*memory(copy+4u*slot,false);
    for(unsigned steps=0;cpu.pc!=RETURN;steps++) {CHECK(steps<64u);execute(cpu.pc);}
    CHECK(cpu.entered==expected && cpu.argument==0x001c24e0u && cpu.r[0]==0x1234u+slot);
    CHECK(cpu.kernel==kernel && cpu.modes==2u && cpu.r[15]==STACK);
    for(unsigned i=8;i<15u;i++) CHECK(cpu.r[i]==0x01000000u+i);
}
int main(void) {
    uint32_t out=0,before[KUI_ARMADA_CE_STREAM_BRIDGE_AT/4u];
    ready();memcpy(before,model.memory,sizeof(before));
    CHECK(table(11u,&out) && out==ALLOCATION+TABLE_AT && out<0x80000000u);
    CHECK(stores==52u && publications==1u && flushes==1u && !memcmp(before,model.memory,sizeof(before)));
    for(unsigned i=0;i<16u;i++)
        CHECK(model.memory[TABLE_AT/4u+i]==(i==1u?ALLOCATION+BRIDGE_AT(0u):i==2u?ALLOCATION+BRIDGE_AT(1u):
            i<11u?methods[i]:0u));
    /* Each bridge is the worker's veneer but for the function it enters. */
    for(unsigned b=0;b<2u;b++) for(unsigned i=0;i<24u;i++)
        CHECK(model.memory[BRIDGE_AT(b)/4u+i]==(i==17u?(b?RELEASE:ADD_REF):i<18u?before[i]:0u));
    CHECK(before[16]==KMODE && before[17]==WORKER);
    for(unsigned i=TABLE_AT/4u+16u;i<1024u;i++) CHECK(!model.memory[i]);
    CHECK(state.status==KUI_ARMADA_CE_STREAM_NATIVE_RUNNING && state.thread==HANDLE);
    for(uint32_t kernel=0;kernel<2u;kernel++) {enter(out,1u,ADD_REF,kernel);enter(out,2u,RELEASE,kernel);}
    /* What cannot be a table leaves the page unnamed. */
    const uint32_t bad_method[]={0u,0xffffu,0x01d41801u,0x8c000000u,0x8d000000u,0xac100000u,ADD_REF+1u,
        0xa0800000u,ADD_REF};
    for(unsigned i=0;i<sizeof(bad_method)/sizeof(*bad_method);i++) {
        ready();methods[3]=bad_method[i];out=7u;CHECK(!table(11u,&out) && out==7u && !publications);
        CHECK(state.status==KUI_ARMADA_CE_STREAM_NATIVE_ARGUMENT);
    }
    ready();out=7u;CHECK(!table(0u,&out) && !table(17u,&out) && !table(11u,NULL));
    CHECK(!kui_armada_ce_stream_native_table(NULL,&page_ops,methods,11u,&out));
    CHECK(!kui_armada_ce_stream_native_table(&state,NULL,methods,11u,&out));
    CHECK(!kui_armada_ce_stream_native_table(&state,&page_ops,NULL,11u,&out) && out==7u && !stores);
    ready();state.thread=0u;CHECK(!table(11u,&out) && !stores);
    ready();state.allocation_p1=0u;CHECK(!table(11u,&out) && !stores);
    ready();state.consumer_cs=1u;CHECK(!table(11u,&out) && !stores);
    ready();model.process=PROCESS_BASE;CHECK(!table(11u,&out) && !stores);
    ready();model.sr=0u;CHECK(!table(11u,&out) && !stores);
    for(unsigned i=1;i<=52u;i++) {ready();store_fails=i;CHECK(!table(11u,&out) && stores==i && !publications);}
    ready();publication_ok=false;CHECK(!table(11u,&out) && publications==1u && !flushes);
    ready();flush_ok=false;CHECK(!table(11u,&out) && flushes==1u);
    CHECK(state.status==KUI_ARMADA_CE_STREAM_NATIVE_PUBLICATION);
    ready();leaves=true;CHECK(!table(11u,&out) && out==7u && state.status==KUI_ARMADA_CE_STREAM_NATIVE_CONTEXT);
    printf("PASS the method table for the game's own threads: %u checks, both bridges run in user mode\n",checks);
    return 0;
}
