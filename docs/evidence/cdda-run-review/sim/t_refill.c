#include "harness.h"
/* the game's SDK refills its callback table in the middle of a read, interrupts open */
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; (void)argc; static u32 seed,storm,ok,other,def,state1;
    for(seed=1;seed<=60;seed++){ if(setjmp(stop_env)){ if(strstr(stop_text,"STORM"))++storm; else {++other;printf("%s\n",stop_text);} continue; }
        boot(seed); gd(3,0,0); game_sr=SR_MD; s32 t=gd_request(17,45100u+rndn(1000),150,0x8c600000u); u32 n=1+rndn(6); for(u32 i=0;i<n;i++){gd_check((u32)t);game_idle(3000000);} game_idle(rndn(3000000));
        if(run_state().state==1)++state1;
        for(u32 e=0x25cu;e<=0x260u;e+=4)poke32(GAME_VBR+e,DEFAULT_CB);
        s32 st; u32 p=0; do{game_idle(3333333);st=gd_check((u32)t);}while(st==1&&++p<2000); if(st==2&&!check_data())++ok; else ++other; def+=n_.default_cb; }
    printf("%s: of 60 refills (%u with a run live): storms %u, reads right %u, other %u, default callbacks %u\n",argv[1],state1,storm,ok,other,def); return 0; }
