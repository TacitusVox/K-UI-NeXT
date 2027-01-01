#include "/home/user/work/src/loader/armada_ce_stream_report.c"
struct {uint32_t magic,done,entry,pad[5];} head __attribute__((section(".head")))={0x54494b54,0,0,{0}};
uint32_t saved,was,stk[256];
static struct kui_retail_async_region reg;
static struct kui_armada_ce_excerpt_entry_snapshot shot;
const struct kui_retail_async_region *kui_armada_ce_stream_transport_region(void){return &reg;}
void kui_armada_ce_stream_underrun_snapshot_core(struct kui_armada_ce_stream_underrun_snapshot *o){(void)o;}
bool kui_sci_sd_healthy(void){return true;}
void kui_sci_sd_release(void){}
enum kui_loader_sd_result kui_sci_sd_acquire(void){return KUI_LOADER_SD_UNSUPPORTED;}
const struct kui_loader_sd_bus *kui_sci_sd_bus(void){return 0;}
enum kui_loader_sd_result kui_sci_sd_sync(struct kui_loader_sd *s){(void)s;return KUI_LOADER_SD_UNSUPPORTED;}
enum kui_loader_sd_result kui_sci_sd_write(struct kui_loader_sd *s,uint32_t l,uint32_t n,const uint8_t *d){(void)s;(void)l;(void)n;(void)d;return KUI_LOADER_SD_UNSUPPORTED;}
enum kui_loader_sd_result kui_loader_sd_read(struct kui_loader_sd *s,uint32_t l,uint32_t n,void *d){(void)s;(void)l;(void)n;(void)d;return KUI_LOADER_SD_UNSUPPORTED;}
enum kui_loader_sd_result kui_loader_sd_init_bus(struct kui_loader_sd *s,const struct kui_loader_sd_bus *b){(void)s;(void)b;return KUI_LOADER_SD_UNSUPPORTED;}
enum kui_loader_sd_result kui_loader_sd_stream_stop(struct kui_loader_sd *s,struct kui_loader_sd_stream *b){(void)s;(void)b;return KUI_LOADER_SD_UNSUPPORTED;}
uint32_t kui_retail_crc32(uint32_t c,const void *p,size_t n){(void)p;(void)n;return c;}
void boot_c(void){was=head.entry;wr32(KERNEL_WORD(3u)+TIMER_ENTRY,was);kui_ce_report_attend();head.pad[0]=tick.installs;head.pad[1]=tick.original;}
void menu_c(void){
    compose(&shot);
#ifdef DBG
    memset(text,' ',sizeof(text));text_at=0;{uint32_t a=rd32(tick.kdata+KDATA_PROCESSES);
    for(unsigned i=0;i<12;i++){uint32_t z[6]={i,a,rd32(a+0x9c*i),rd32(a+0x9c*i+12),rd32(a+0x9c*i+16),rd32(a+0x9c*i+16)?rd32(rd32(a+0x9c*i+16)+8):0};row("Z",z,6);}}
#endif
    const uint8_t *from=text;volatile uint8_t *to=(volatile uint8_t*)0xac00d000;
    for(unsigned i=0;i<1024;i++) to[i]=from[i];
    *(volatile uint32_t*)0xac00cffc=0x454e4f44;
    for(;;);
}
