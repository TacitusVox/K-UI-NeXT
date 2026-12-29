/* SPDX-License-Identifier: GPL-3.0-only */
/* A small console around the model: screen interrupts, the drawing hardware's list transfers and render
 * end, timer 2 as a clock, controllers that do not answer, and a disc whose files hold zeros except the
 * ones given. Not a console: time is counted in instructions. */
static int hw_on;static uint32_t istnrm,iml2,iml4,iml6,intevt,c2dstat,c2dlen,sar2,dmatcr2,mdstar;
static uint64_t ev_at[32],ints[3],nextv=0;static uint32_t frame_steps=1600000u;static uint32_t vcount;
static uint32_t port_mem[0x1000];            /* A05F8000-A05F8FFF as last written */
static uint32_t sys_mem[0x1000];             /* A05F6000-A05F7FFF as last written */
static uint64_t ta_dma,ta_dma_bytes,ta_eol,ta_bad,renders,ta_direct;static uint32_t ta_open=0xffffffffu;
static FILE *talog;static uint32_t ta_first_src,ta_seen[8];
static uint8_t ta_acc[32];static unsigned ta_nacc;
static uint32_t ta_after;static unsigned ta_vert64;static uint64_t ta_words,ta_verts;
static void ev(unsigned bit,uint64_t d){ev_at[bit]=steps+d+1u;}
static void ta_block(const uint8_t *b){             /* 32 bytes of list data */
    uint32_t w;memcpy(&w,b,4);unsigned type=w>>29;++ta_words;
    if(ta_after){--ta_after;return;}
    static const unsigned eolbit[8]={7,8,9,10,21,31,31,31};
    switch(type){
    case 0: ++ta_eol;if(ta_open<5u){ev(eolbit[ta_open],400);}ta_open=0xffffffffu;break;
    case 1: case 2: break;                           /* clip rectangle, object list */
    case 4: case 5:
        if(ta_open==0xffffffffu)ta_open=w>>24&7u;
        {unsigned col=w>>4&3u,vol=w>>6&1u,tex=w>>3&1u,mod=(ta_open==1u||ta_open==3u);
         ta_vert64=mod||(tex&&(col==1u||vol));
         if(!mod&&type==4u&&((col==2u&&(w>>2&1u))||(col==2u&&vol)))ta_after=1;  /* 64-byte headers */
         if(type==5u&&!mod){}}
        break;
    case 7: ++ta_verts;if(ta_vert64)ta_after=1;break;
    default: ++ta_bad;break;}
}
static void ta_feed(const uint8_t *p,uint32_t n){while(n--){ta_acc[ta_nacc++]=*p++;if(ta_nacc==32u){ta_block(ta_acc);ta_nacc=0;}}}
static void c2_start(void){
    uint32_t src=sar2&0x1fffffffu,len=c2dlen?c2dlen:0x1000000u,dst=c2dstat;
    uint64_t v0=ta_verts,e0=ta_eol,b0=ta_bad;uint32_t open0=ta_open;
    if((dst&0x1f800000u)==0x10000000u&&src>=0x0c000000u&&src+len<=0x0d000000u){
        /* EMU_SPOIL=lo,hi: a list that starts in this range arrives as other data (never an end of list) */
        static uint32_t lo,hi;static int got;if(!got){char *e=getenv("EMU_SPOIL");got=1;if(e){lo=(uint32_t)strtoul(e,&e,16);if(*e==',')++e;hi=(uint32_t)strtoul(e,0,16);}}
        if(hi&&src>=lo&&src<hi){for(uint32_t i=0;i<len;i+=32u){uint8_t b[32];memset(b,0xe5,32);ta_feed(b,32);}}
        else ta_feed(ram+(src-0x0c000000u),len);}
    ++ta_dma;ta_dma_bytes+=len;
    {static uint32_t kept;const char *q=getenv("EMU_TADUMP");if(q&&len>kept&&len<0x200000u&&src>=0x0c000000u){kept=len;FILE *z=fopen(q,"wb");if(z){fwrite(ram+(src-0x0c000000u),1,len,z);fclose(z);}}}
    if(talog)fprintf(talog,"{\"list_transfer\":\"%08x\",\"bytes\":%u,\"to\":\"%08x\",\"list_before\":%d,\"vertices\":%llu,\"ends\":%llu,\"bad\":%llu,\"list_after\":%d,\"step\":%llu,\"screen\":%u}\n",
        src|0x80000000u,len,dst,(int)open0,(unsigned long long)(ta_verts-v0),(unsigned long long)(ta_eol-e0),(unsigned long long)(ta_bad-b0),(int)ta_open,(unsigned long long)steps,vcount);
    ev(19,300);
}
static int hw_read(uint32_t a,unsigned n,uint32_t *v){
    uint32_t p=a&0x1fffffffu;
    if(!hw_on)return 0;
    if(a==0xff000028u){*v=intevt;return 1;}
    if(a==0xff000024u){*v=0;return 1;}
    if(a==0xffd80024u){*v=0xffffffffu-(uint32_t)(steps/256u);return 1;}
    if(a==0xffd80004u){*v=4u;return 1;}
    if(a==0xffd80028u){*v=0x0002u;return 1;}
    if(a==0xff800030u){*v=0;return 1;}                 /* VGA cable */
    if(a==0xffa0002cu){*v=2u;return 1;}                /* transfer end */
    if(a==0xffa00020u){*v=sar2;return 1;}
    if(a==0xffa00028u){*v=0;return 1;}
    if(p==0x005f6900u){*v=istnrm;return 1;}
    if(p==0x005f6904u){*v=0;return 1;}
    if(p==0x005f6908u){*v=0;return 1;}
    if(p==0x005f6910u){*v=iml2;return 1;} if(p==0x005f6920u){*v=iml4;return 1;} if(p==0x005f6930u){*v=iml6;return 1;}
    if(p==0x005f6808u||p==0x005f6c18u){*v=0;return 1;}
    if(p==0x005f688cu){*v=0;return 1;}
    if(p==0x005f8000u){*v=0x17fd11dbu;return 1;} if(p==0x005f8004u){*v=0x11u;return 1;}
    if(p==0x005f810cu){uint32_t line=(uint32_t)((steps%frame_steps)*525u/frame_steps);*v=line|(line>=480u?0x2000u:0u);return 1;}
    if(p>=0x005f8000u&&p<0x005f9000u){*v=port_mem[(p-0x005f8000u)>>2];return 1;}
    if(p>=0x005f6000u&&p<0x005f8000u){*v=sys_mem[(p-0x005f6000u)>>2];return 1;}
    if(p>=0x00700000u&&p<0x00710000u){*v=0;return 1;}
    if(p>=0x00710000u&&p<0x00710010u){*v=0;return 1;}
    return 0;
}
static uint32_t rd(uint32_t a,unsigned n,uint8_t *mark);
static void wr(uint32_t a,uint32_t v,unsigned n,uint8_t mark);
static uint64_t maple_n;
static void maple_run(void){uint32_t q=mdstar&0x1fffffffu;uint8_t k;++maple_n;
    for(unsigned i=0;i<64;i++){uint32_t c=rd(0x80000000u|q,4,&k),dst;
        if((c>>8&7u)==0u){dst=rd(0x80000000u|(q+4u),4,&k);wr(0x80000000u|(dst&0x1fffffffu),0xffffffffu,4,0);q+=8u+4u*((c&0xffu)+1u);}
        else q+=4u;
        if(c>>31)break;}
    ev(12,2000);}
static uint32_t arm_last=1u;static uint64_t arm_at;
static void ar32(uint32_t o,uint32_t v){memcpy(ar+o,&v,4);}
static int hw_write(uint32_t a,uint32_t v,unsigned n){
    uint32_t p=a&0x1fffffffu;
    if(!hw_on)return 0;
    if(p==0x00702c00u){if((arm_last&1u)&&!(v&1u))arm_at=steps+2000u;arm_last=v;}   /* the sound processor starts: its driver is not run */
    if(a==0xffa00020u){sar2=v;return 1;} if(a==0xffa00028u){dmatcr2=v;return 1;}
    if(p==0x005f6900u){istnrm&=~v;return 1;}
    if(p==0x005f6910u){iml2=v;return 1;} if(p==0x005f6920u){iml4=v;return 1;} if(p==0x005f6930u){iml6=v;return 1;}
    if(p==0x005f6800u){c2dstat=v;return 1;} if(p==0x005f6804u){c2dlen=v;return 1;}
    if(p==0x005f6808u){if(v&1u)c2_start();return 1;}
    if(p==0x005f6c04u){mdstar=v;return 1;}
    if(p==0x005f6c18u){if(v&1u)maple_run();return 1;}
    if(p==0x005f8014u){++renders;ev(0,8000);ev(1,9000);ev(2,10000);
        if(talog)fprintf(talog,"{\"render\":%llu,\"step\":%llu,\"screen\":%u}\n",(unsigned long long)renders,(unsigned long long)steps,vcount);return 1;}
    if(p>=0x005f8000u&&p<0x005f9000u){port_mem[(p-0x005f8000u)>>2]=v;return 1;}
    if(p>=0x005f6000u&&p<0x005f8000u){sys_mem[(p-0x005f6000u)>>2]=v;return 1;}
    if(p>=0x10000000u&&p<0x10800000u&&n==1u){uint8_t b=(uint8_t)v;++ta_direct;ta_feed(&b,1);return 1;}
    return 0;
}
/* the disc */
static struct{char name[32];uint32_t lba,bytes;uint8_t *data;}df[32];static unsigned dfn;static uint32_t trk[100];static unsigned trk_first=99,trk_last,trk_n;
static uint64_t gd_n[8],gd_cmd[64],gd_sectors;static uint32_t gd_last_cmd,gd_play;static FILE *gdlog;
static void both(uint8_t *d,uint32_t v){for(int i=0;i<4;i++){d[i]=(uint8_t)(v>>(8*i));d[4+i]=(uint8_t)(v>>(24-8*i));}}
static void disc_sector(uint32_t lba,uint8_t *b){memset(b,0,2048);
    if(lba==45016u){b[0]=1;memcpy(b+1,"CD001",5);b[6]=1;both(b+80,503000u);both(b+158,45020u);both(b+166,2048u);b[156]=34;b[181]=2;b[188]=1;return;}
    if(lba==45020u){unsigned o=0;for(int k=0;k<2;k++){b[o]=34;both(b+o+2,45020u);both(b+o+10,2048u);b[o+25]=2;b[o+28]=1;b[o+31]=1;b[o+32]=1;b[o+33]=(uint8_t)k;o+=34;}
        for(unsigned i=0;i<dfn;i++){char nm[40];unsigned l=(unsigned)snprintf(nm,sizeof nm,"%s;1",df[i].name),z=33u+l+(l%2u==0u);b[o]=(uint8_t)z;both(b+o+2,df[i].lba);both(b+o+10,df[i].bytes);
            b[o+28]=1;b[o+31]=1;b[o+32]=(uint8_t)l;memcpy(b+o+33,nm,l);o+=z;}return;}
    for(unsigned i=0;i<dfn;i++)if(lba>=df[i].lba&&lba<df[i].lba+(df[i].bytes+2047u)/2048u){
        uint32_t at=(lba-df[i].lba)*2048u;if(df[i].data){uint32_t c=df[i].bytes-at;memcpy(b,df[i].data+at,c>2048u?2048u:c);}
        return;}
}
static void disc_load(const char *path){FILE *z=fopen(path,"r");char line[600];if(!z){perror(path);exit(2);}
    while(fgets(line,sizeof line,z)){char nm[64],fn[500];unsigned l,b;
        if(sscanf(line,"track %u %u",&l,&b)==2){trk[l]=b;if(l<trk_first)trk_first=l;if(l>trk_last)trk_last=l;++trk_n;continue;}
        fn[0]=0;if(sscanf(line,"%63s %u %u %499[^\n]",nm,&l,&b,fn)>=3&&dfn<32){snprintf(df[dfn].name,32,"%s",nm);df[dfn].lba=l;df[dfn].bytes=b;
            if(fn[0]){FILE *q=fopen(fn,"rb");if(!q){perror(fn);exit(2);}df[dfn].data=calloc(1,b+2048u);if(fread(df[dfn].data,1,b,q)!=b){}fclose(q);}++dfn;}}
    fclose(z);}
static uint32_t gd_status_word=1u;static uint32_t gd_handle;
static uint32_t gd_call(uint32_t r4,uint32_t r5,uint32_t r7,uint32_t caller){uint8_t k;++gd_n[r7&7u];
    if(gdlog&&(r7==0u||r7==3u||r7>4u)){fprintf(gdlog,"{\"disc\":%u,\"command\":%u,\"caller\":\"%08x\",\"step\":%llu,\"screen\":%u",r7,r4,caller,(unsigned long long)steps,vcount);
        if(r7==0u&&r5)fprintf(gdlog,",\"p\":[\"%x\",\"%x\",\"%x\",\"%x\"]",rd(r5,4,&k),rd(r5+4,4,&k),rd(r5+8,4,&k),rd(r5+12,4,&k));fprintf(gdlog,"}\n");}
    if(r7==0u){++gd_cmd[r4&63u];gd_last_cmd=r4;
        if(r4==16u||r4==17u){uint32_t fad=rd(r5,4,&k),num=rd(r5+4,4,&k),buf=rd(r5+8,4,&k);
            for(uint32_t i=0;i<num&&i<8192u;i++){uint8_t b[2048];disc_sector((fad&0xffffffu)-150u,b);++fad;++gd_sectors;
                for(uint32_t q=0;q<2048u;q+=4u){uint32_t v;memcpy(&v,b+q,4);wr((buf&0x1fffffffu?buf:0x8c001800u)+i*2048u+q,v,4,0);}}}
        else if(r4==18u||r4==19u){uint32_t area=rd(r5,4,&k),buf=rd(r5+4,4,&k);
            for(unsigned i=0;i<102u;i++)wr(buf+4u*i,0xffffffffu,4,0);
            unsigned f=area?3u:1u,l=area?trk_last:2u;for(unsigned t_=f;t_<=l;t_++)wr(buf+4u*(t_-1u),(t_==1u||t_==3u||t_==trk_last?0x41000000u:0x01000000u)|(trk[t_]+150u),4,0);
            wr(buf+4u*99u,(area?0x41000000u:0x41000000u)|f<<16,4,0);wr(buf+4u*100u,0x41000000u|l<<16,4,0);wr(buf+4u*101u,0x41000000u|(area?549150u:45000u),4,0);}
        else if(r4==20u||r4==21u){gd_status_word=3u;++gd_play;}
        else if(r4==22u)gd_status_word=1u; else if(r4==23u)gd_status_word=3u;
        else if(r4==34u){uint32_t buf=rd(r5+8u,4,&k);(void)buf;}
        return ++gd_handle;}
    if(r7==1u){if(r5)for(unsigned i=0;i<4u;i++)wr(r5+4u*i,0,4,0);return 2u;}
    if(r7==3u||r7==9u){gd_status_word=1u;return 0;}
    if(r7==4u){wr(r4,gd_status_word,4,0);wr(r4+4u,0x80u,4,0);return 0;}
    return 0;
}
static void hw_step(void){
    if(!hw_on)return;
    if(arm_at&&steps>=arm_at){arm_at=0;ar32(0xecu,0x10000u);ar32(0xd0u,0x12000u);ar32(0xc8u,0x14000u);ar32(0xe4u,0x16000u);}
    if(steps>=nextv){nextv=steps+frame_steps;++vcount;istnrm|=1u<<3;ev(4,frame_steps/12u);}
    for(unsigned i=0;i<32;i++)if(ev_at[i]&&steps>=ev_at[i]){istnrm|=1u<<i;ev_at[i]=0;}
    if(sr&0x10000000u)return;
    unsigned level=istnrm&iml6?6u:istnrm&iml4?4u:istnrm&iml2?2u:0u;
    if(level&&level>(sr>>4&15u)){intevt=level==6u?0x320u:level==4u?0x360u:0x3a0u;++ints[level/2u-1u];
        ssr=sr;spc=pc;sgr=r[15];set_sr(sr|0x70000000u);pc=vbr+0x600u;}
}

/* the console's settings memory, blank but for its headers */
static uint8_t flash[0x20000];static int flash_ready;
static uint32_t flash_call(uint32_t r4,uint32_t r5,uint32_t r6,uint32_t r7){
    static const uint32_t part[5][2]={{0x1a000u,0x2000u},{0x18000u,0x2000u},{0x1c000u,0x4000u},{0x10000u,0x8000u},{0u,0x10000u}};
    if(!flash_ready){memset(flash,0xff,sizeof flash);flash_ready=1;
        for(unsigned i=1;i<5;i++){memcpy(flash+part[i][0],"KATANA_FLASH____",16);flash[part[i][0]+16u]=(uint8_t)i;flash[part[i][0]+17u]=0;}}
    if(r7==0u){if(r4>4u)return 0xffffffffu;wr(r5,part[r4][0],4,0);wr(r5+4u,part[r4][1],4,0);return 0;}
    if(r7==1u){if(r4+r6>0x20000u)return 0xffffffffu;for(uint32_t i=0;i<r6;i++)wr(r5+i,flash[r4+i],1,0);return r6;}
    return 0xffffffffu;
}
