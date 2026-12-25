#include "harness.h"
#define main main_music
#include "t_music.c"
#undef main
/* t_mtrace DIR SEED: music alone, then beside reads: print the mailbox state at each heartbeat */
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; u32 s=(u32)atoi(argv[2]); (void)argc;
    if(setjmp(stop_env)){printf("STOP %d %s\n",stop_code,stop_text);return 1;}
    boot(s); music_reset(); next_hb=now+3333333ull; gd(3,0,0); o.first_gap=600;
    {s32 t=gd_request(16u,45100,20,0x8c500000u);while(gd_check((u32)t)==1){game_idle(3000000);gd(2,0,0);}q.live=false;}
    for(int k=0;k<60;k++){ u64 t=now; idle_frames(3333333ull); static u32 last; u32 bl=pk(MAIL+44);
        printf("hb %d at %.1f: have %u card %u why %u ring %.0f taken %llu | blocks %u rebuilt %u rereads %u seek_blocks %u waits %u yields %u declined %u data_halts %u other %u ext %u err %x %x | dblk %u timers irq %u uf %u %u mode? visits %u\n",k,(double)t/200000.0,pk(M_HAVE),pk(M_CARD),pk(M_CARD+4),ring,(unsigned long long)taken,bl,pk(MAIL+48),pk(MAIL+52),pk(MAIL+56),pk(MAIL+60),pk(MAIL+64),pk(MAIL+68),pk(MAIL+72),pk(MAIL+76),pk(MAIL+80),pk(MAIL+92),pk(MAIL+96),bl-last,d.timer_irqs,d.underflows[1],d.underflows[2],hb_visits); last=bl; }
    return 0; }
