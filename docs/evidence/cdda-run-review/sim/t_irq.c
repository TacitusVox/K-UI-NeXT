#include "harness.h"
#include <math.h>
/* t_irq DIR SEED SEEDS FRAMEMS COUNT MASK: large reads polled once a frame; histogram of masked time per interrupt and per call, longest ones traced */
extern u32 hist_pc[]; 
static u32 hi[40],hc[40];
int main(int argc,char**argv){ extern const char*build_dir; build_dir=argv[1]; u32 s0=(u32)atoi(argv[2]),seeds=(u32)atoi(argv[3]); double fms=atof(argv[4]); u32 count=(u32)atoi(argv[5]); (void)argc;
    static u32 s; static double wi,wc; static u64 total,reads;
    for(s=s0;s<s0+seeds;s++){ if(setjmp(stop_env)){printf("STOP seed %u: %s\n",s,stop_text);return 1;}
        boot(s); gd(3,0,0); o.gap_max=3; o.first_gap=200;
        for(int k=0;k<20;k++){ u32 lba=45000u+rndn(14000); s32 t=gd_request(17u,lba,count,0x8c500000u); u64 t0=now; s32 st; u32 p=0;
            do{ u32 before_irqs=n_.irqs; u64 wq=n_.worst_irq; n_.worst_irq=0; (void)before_irqs; game_idle((u64)(fms*200000.0)); if(n_.worst_irq){double ms=(double)n_.worst_irq/200000.0; ++hi[(int)fmin(39,ms*2)]; if(ms>wi)wi=ms;} if(wq>n_.worst_irq)n_.worst_irq=wq; 
                u64 a=now; gd(2,0,0); double ms=(double)(now-a)/200000.0; a=now; st=gd_check((u32)t); double m2=(double)(now-a)/200000.0; if(m2>ms)ms=m2; ++hc[(int)fmin(39,ms*2)]; if(ms>wc)wc=ms; if(++p>5000)die("no end"); }while(st==1);
            if(st!=2)die("st %d",st); if(check_data())die("data"); total+=now-t0; ++reads; q.live=false; game_idle(400000u+rndn(4000000)); }
    }
    printf("%s %.1f ms x %u sectors: %.2f MB/s | worst irq %.1f worst call %.1f ms\n  irq max per frame, half-ms bins:",argv[1],fms,count,(double)(reads*count*2048u)/1e6/((double)total/200e6),wi,wc); for(int i=0;i<30;i++)printf(" %u",hi[i]); printf("\n  call bins:"); for(int i=0;i<30;i++)printf(" %u",hc[i]); printf("\n"); return 0; }
