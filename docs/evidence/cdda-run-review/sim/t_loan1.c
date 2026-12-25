#include "harness.h"
static void loan_setup(void){u32 a=(LEASE+0x10120u)&0xffffffu;ram[a]=0x0b;ram[a+1]=0;ram[a+2]=0;ram[a+3]=0xe0;u32 b=(R_kui_vmu_observe_boot_control+52u)&0xffffffu,v=LEASE+0x10120u;for(int i=0;i<4;i++)ram[b+(u32)i]=(u8)(v>>8*i);}
static s32 loan(void){extern bool in_reader_code;c.sr=SR_MD|0xf0u;in_reader_code=true;s32 r=(s32)call_sh(R_kui_vmu_observe_sd_lease,LEASE+0x10120u,0x8c011100u,0,0,LEASE+0x11000u-64u);in_reader_code=false;return r;}
static void show(const char*w,s32 r){printf("%-26s r %d | loan state %u hook %u pending %u active %u opened %u acquired %u fault %u stream %u | scr %02x smr %02x brr %02x ssr %02x scmr %02x sptr %02x stbcr %02x pctra %x pdtra %x chcr %x dmaor %x iprb %x\n",w,r,E(E_LOAN),peek32(R_kui_retail_hook_active),E(S_PENDING),E(E_ACTIVE),E(E_OPENED),peek8(REGION+P_ACQUIRED),peek8(REGION+P_FAULT),E(T_STATE),d.scr,d.smr,d.brr,d.ssr,d.scmr,d.sptr,d.stbcr,d.pctra,d.pdtra,d.chcr,d.dmaor,d.iprb);}
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc; if(setjmp(stop_env)){printf("STOP %s\n",stop_text);show("stop",0);return 1;}
    boot(3); loan_setup(); gd(3,0,0); show("start",0); show("loan first",loan());
    for(int k=0;k<4;k++){ s32 t=gd_request(16u,45100u+(u32)k*300u,20,0x8c500000u); show(" requested",t); show(" loan beside",loan()); s32 st; u32 p=0; while((st=gd_check((u32)t))==1&&p++<3000){game_idle(400000);gd(2,0,0);} show(" read",st); if(st==2)check_data(); q.live=false; for(int i=0;i<3;i++){show("  loan after",loan());game_idle(300000);} }
    return 0; }
