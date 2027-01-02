#define _GNU_SOURCE
#include <zlib.h>
#include "libretro.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
extern void *eglGetDisplay(void*);
extern int eglInitialize(void*,int*,int*);
extern int eglBindAPI(unsigned);
extern int eglChooseConfig(void*,int*,void**,int,int*);
extern void* eglCreatePbufferSurface(void*,void*,int*);
extern void* eglCreateContext(void*,void*,void*,int*);
extern int eglMakeCurrent(void*,void*,void*,void*);
extern retro_proc_address_t eglGetProcAddress(const char*);
extern const char* glGetString(int);
extern void glReadPixels(int,int,int,int,int,int,void*);
extern void glPixelStorei(unsigned,int);
extern void glBindFramebuffer(unsigned,unsigned);
static struct retro_hw_render_callback hw;
static char state[4096];
static int count,stop,goal,capture,interval;
static char *prefix;
static size_t samples,frames;
static uintptr_t fbo(void){return 0;}
static void lg(enum retro_log_level level,const char* fmt,...){if(level<1&&!getenv("VERBOSE"))return; va_list ap; va_start(ap,fmt);vfprintf(stderr,fmt,ap);va_end(ap);}
static bool env(unsigned c,void* p){
 switch(c){
 case RETRO_ENVIRONMENT_GET_PREFERRED_HW_RENDER:*(unsigned*)p=RETRO_HW_CONTEXT_OPENGL_CORE;return true;
 case RETRO_ENVIRONMENT_SET_HW_RENDER:{
  struct retro_hw_render_callback *h=p;
  if(h->context_type!=RETRO_HW_CONTEXT_OPENGL_CORE&&h->context_type!=RETRO_HW_CONTEXT_OPENGL)return false;
  h->get_current_framebuffer=fbo;h->get_proc_address=eglGetProcAddress;hw=*h;return true;}
 case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback*)p)->log=lg;return true;
 case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:*(char**)p=state;return true;
 case RETRO_ENVIRONMENT_GET_CAN_DUPE:*(bool*)p=true;return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE: {
  struct retro_variable *v=p;v->value=getenv(v->key);
  if(!v->value&&!strcmp(v->key,"reicast_hle_bios"))v->value="enabled";
  if(!v->value&&!strcmp(v->key,"reicast_threaded_rendering"))v->value="disabled";
  if(!v->value&&!strcmp(v->key,"reicast_vblank_pacing"))v->value="enabled";
  if(v->value)fprintf(stderr,"option %s = %s\n",v->key,v->value);
  return v->value!=NULL;}
 case RETRO_ENVIRONMENT_SET_MESSAGE:fprintf(stderr,"MSG %s\n",((struct retro_message*)p)->msg);return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:*(bool*)p=false;return true;
 case RETRO_ENVIRONMENT_SET_GEOMETRY:case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:case RETRO_ENVIRONMENT_SET_VARIABLES:case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:return true;
 case RETRO_ENVIRONMENT_SHUTDOWN:stop=1;return true;
 default:return false;
 }
}
static FILE *visual;
static unsigned char *last;
static unsigned lastw,lasth;
static void video(const void* buf,unsigned w,unsigned h,size_t pitch){
 if(!buf||!w||!h)return;
 frames++;
 static int cf=-1,ct=0;if(cf<0){cf=getenv("CAPFROM")?atoi(getenv("CAPFROM")):0;ct=getenv("CAPTO")?atoi(getenv("CAPTO")):0;}
 int save=(count>=cf&&count<ct)||(capture&&(frames<=3||count==goal||(interval&&count%interval==0)));
 if((!save&&!visual)||w>2048||h>2048)return;
 unsigned char *r=calloc(w*h,3);
 if(buf!=RETRO_HW_FRAME_BUFFER_VALID){free(r);return;}
 glBindFramebuffer(0x8d40,0); glPixelStorei(0x0d05,1);
 glReadPixels(0,0,w,h,0x1907,0x1401,r);
 if(visual) {
  unsigned different=0; unsigned long long diff=0;
  if(last&&lastw==w&&lasth==h) {
   for(unsigned i=0;i<w*h*3;i++) {int d=abs((int)last[i]-(int)r[i]);diff+=d;different+=!!d;}
  }
  fprintf(visual,"%d,%u,%u,%u,%llu,%08lx\n",count,w,h,different,diff,(unsigned long)crc32(0,r,w*h*3));
 }
 if(save){
 char name[4096];snprintf(name,sizeof(name),"%s-%05d.ppm",prefix,count);
 FILE*f=fopen(name,"wb");if(f){fprintf(f,"P6\n%d %d\n255\n",w,h);for(int i=h-1;i>=0;i--)fwrite(r+3*i*w,3,w,f);fclose(f);}
 }
 if(visual){free(last);last=r;lastw=w;lasth=h;}else free(r);
}
static uint64_t power=0,active=0;
static void audio(int16_t l,int16_t r){static FILE *pcm; if(!pcm)pcm=fopen("sound.raw","wb"); fwrite(&l,2,1,pcm);fwrite(&r,2,1,pcm);samples++;active+=!!(l||r);power+=abs((int)l)+abs((int)r);}
static size_t batch(const int16_t*buf,size_t frames){for(size_t i=0;i<frames;i++)audio(buf[i*2],buf[i*2+1]);return frames;}
static void poll(void){}
static struct {int lo,hi,id;} presses[512];
static int np;
static int16_t input(unsigned port,unsigned device,unsigned index,unsigned id){
 if(port==0 && device==RETRO_DEVICE_JOYPAD && id<16)
    for(int i=0;i<np;i++)if(presses[i].id==id && count>=presses[i].lo && count<presses[i].hi)return 1;
 return 0;
}
#define CHECK(f) do {if(!(f)){fprintf(stderr,"Failed: %s\n",#f);return 1;}}while(0)
static uint32_t phys(const unsigned char *m,uint32_t a){
 if ((a&0xff000003)!=0x8c000000)return 0;
 uint32_t v;memcpy(&v,m+(a&0xffffff),4);return v;
}
static uint32_t surfWord(const unsigned char *m,uint32_t v){
 if(v>=0x2000000 || (v&3u))return 0;
 uint32_t pages=phys(m,0x8c1e1800+0xa0+7*4),table=phys(m,pages+4*(v>>16)),desc=phys(m,table+12+4*((v>>12)&15));
 if((desc&0x1f000001)!=0xc000001)return 0;
 return phys(m,0x8c000000 | (desc&0xfff000) | (v&4095));
}
static void survey(const unsigned char* m,int step){
 static FILE *o=0;
 if(!o){
   o=fopen("survey.csv","w");
   if(!o)abort();
   fprintf(o,"step,state,clock,handler,late,clockPos,clockRate,videoPos,videoRate,inputSize,videoSize,audioSize,driver,codec,sound,rate,ticks,cap,cap2,output,ready,pending,committed,wr,rd,init,update,wrap,ds,vtable,len,byte_rate,ring,channels,capacity,write_bytes,read_bytes,engine,ordinal,ds116,ds180\n");
 }
 #define u(x) surfWord(m,(x))
 #define p(x) u(0x1ff868+(x))
 uint32_t d=p(0x33f0),a=u(d+4),s=u(d+12);
 uint32_t wrap=u(s+64),ds=u(wrap+4),ring=u(ds+80);
 uint32_t row[]={p(0x40),p(0x92c),p(0x9f0),p(0x2f2c),p(0xb70),p(0xb74),p(0xa7c),p(0xa80),p(0xbc8),p(0xbc8+0x328),p(0xbc8+2*0x328),d,a,s,u(s+12),u(d+56),u(d+72),u(a+56),u(s+48),u(s+60),u(s+68),u(s+84),u(s+52),u(s+56),u(0x94568)&0xffff,u(0xa3d70)>>16,wrap,ds,u(ds),u(ds+56),u(ds+132),ring,u(ring+40),u(ring+24),u(ring+4),u(ring+8),u(ds+312),u(0x204abc),u(ds+116),u(ds+180)};
 fprintf(o,"%d",step);for(unsigned i=0;i<sizeof row/4;i++)fprintf(o,",%u",row[i]);fputc('\n',o);
 if(!(step%30))fflush(o);
 #undef p
 #undef u
}

int main(int argc,char**argv){
 if(argc<4){fprintf(stderr,"Usage: ./host FILE FRAMES OUT_PREFIX [capture interval]\n");return 2;}
 setenv("EGL_PLATFORM","surfaceless",1);setenv("LIBGL_ALWAYS_SOFTWARE","1",1);
 mkdir("state",0700);mkdir("state/dc",0700);
 CHECK(realpath("state",state));char file[4096];CHECK(realpath(argv[1],file));
 goal=atoi(argv[2]);prefix=argv[3];capture=argc>=5;interval=capture?atoi(argv[4]):0;
 if(argc>5){
    FILE *seq=fopen(argv[5],"r");CHECK(seq);
    while(np<512 && fscanf(seq,"%d%d%d",&presses[np].lo,&presses[np].hi,&presses[np].id)==3)np++;
    CHECK(feof(seq));fclose(seq);
 }
 FILE *ts=fopen("telemetry.csv","w");CHECK(ts);
 fprintf(ts,"iteration,video_callbacks,stereo_pairs,nonzero_pairs,absolute_amplitude,ce_msec,thread,previous_idle,kd,psize,pages,avail,mask\n");
 void *d=eglGetDisplay(NULL),*cfg;int n;
 CHECK(eglInitialize(d,NULL,NULL));CHECK(eglBindAPI(0x30a2));
 int config[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3025,24,0x3026,8,0x3038};
 CHECK(eglChooseConfig(d,config,&cfg,1,&n)&&n);
 int pb[]={0x3057,2048,0x3056,2048,0x3038},ctx[]={0x3098,4,0x30fb,3,0x30fd,1,0x3038};
 void*s=eglCreatePbufferSurface(d,cfg,pb),*cx=eglCreateContext(d,cfg,NULL,ctx);
 CHECK(eglMakeCurrent(d,s,s,cx));
 fprintf(stderr,"GL %s %s\n",glGetString(0x1f01),glGetString(0x1f02));
 retro_set_environment(env);retro_set_video_refresh(video);retro_set_input_poll(poll);retro_set_input_state(input);retro_set_audio_sample(audio);retro_set_audio_sample_batch(batch);
 struct retro_system_info si={0};retro_get_system_info(&si);fprintf(stderr,"%s %s\n",si.library_name,si.library_version);
 retro_init();
 struct retro_game_info game={.path=file};CHECK(retro_load_game(&game));CHECK(hw.context_reset);hw.context_reset();
 retro_set_controller_port_device(0,RETRO_DEVICE_JOYPAD);
 if(getenv("CHECK_VIDEO")){
    visual=fopen("visual.csv","w");CHECK(visual);
    fprintf(visual,"iteration,width,height,changed_components,absolute_diff,rgb_crc32\n");
 }
 int first=1;
 if(getenv("LOAD")){ retro_run(); FILE*f=fopen(getenv("LOAD"),"rb");CHECK(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);void*b=malloc(n);CHECK(fread(b,1,n,f)==(size_t)n);fclose(f);CHECK(retro_unserialize(b,n));free(b);
   first=atoi(getenv("LOADED_FRAME")?getenv("LOADED_FRAME"):"0")+1; fprintf(stderr,"state loaded, going on at %d\n",first); }
 for(count=first;count<=goal&&!stop;count++){
    if(argc>5&&count%30==1) {
        while(!access("pause",F_OK))usleep(50000);
        if(!access("stop",F_OK))break;
        FILE*seq=fopen(argv[5],"r");CHECK(seq);np=0;
        while(np<512 && fscanf(seq,"%d%d%d",&presses[np].lo,&presses[np].hi,&presses[np].id)==3)np++;
        CHECK(feof(seq));fclose(seq);
    }
    retro_run();
    const unsigned char* mem=retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    uint32_t kd=0,tick=0,tid=0,idle=0,pages=0,avail=0,psize=0;
    if(mem&&retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)==16777216){
      memcpy(&kd,mem+0x174c8,4);
      if(kd>=0x8c011000 && kd<0x8cff0000 && (kd&0x3ff)==0){
        kd&=0xffffff;
        memcpy(&avail,mem+kd+0x310,4);memcpy(&pages,mem+kd+0x32c,4);memcpy(&psize,mem+kd+0x304,4);
        memcpy(&tick,mem+kd+0x88,4);memcpy(&tid,mem+kd+8,4);memcpy(&idle,mem+kd+0x7d20,4);
      }
    }
    unsigned mask=0;for(int i=0;i<16;i++)if(input(0,RETRO_DEVICE_JOYPAD,0,i))mask|=1u<<i;
    fprintf(ts,"%d,%zu,%zu,%llu,%llu,%u,%u,%u,%08x,%u,%u,%u,%u\n",count,frames,samples,(unsigned long long)active,(unsigned long long)power,tick,tid,idle,kd,psize,pages,avail,mask);
    if(count%30==0)fflush(ts);
    if(0){
        char name[128];snprintf(name,sizeof(name),"snap-%05d.ram",count);
        FILE*ff=fopen(name,"wb");CHECK(ff);CHECK(fwrite(mem,1,16777216,ff)==16777216);fclose(ff);
    }
    power=active=0;
    if(getenv("SAVE_AT")&&count==atoi(getenv("SAVE_AT"))){ size_t n=retro_serialize_size();void*b=malloc(n);CHECK(retro_serialize(b,n));FILE*f=fopen(getenv("SAVE_TO"),"wb");CHECK(f);CHECK(fwrite(b,1,n,f)==n);fclose(f);free(b);fprintf(stderr,"state saved at %d, %zu bytes\n",count,n);}
    if(getenv("RAM_AT")){ static const char*q;if(!q)q=getenv("RAM_AT"); if(*q&&count==atoi(q)){ char nm[64];snprintf(nm,sizeof nm,"ram-%05d.ram",count);FILE*f=fopen(nm,"wb");CHECK(f);CHECK(fwrite(mem,1,16777216,f)==16777216);fclose(f);q=strchr(q,',');q=q?q+1:"";}}
    if(getenv("STOP_AFTER_FRAME") && count>=atoi(getenv("STOP_AFTER_FRAME")))break;
 }
 fclose(ts);if(visual){fclose(visual);free(last);last=NULL;visual=NULL;}
 if(getenv("KEEP_RAM")){
 size_t sz=retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
 void*ram=retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
 fprintf(stderr,"runs=%d video=%zu audio=%zu stop=%d ram=%zu\n",count-1,frames,samples,stop,sz);
 CHECK(sz&&ram);
 char name[4096];snprintf(name,sizeof(name),"%s.ram",prefix);
 FILE*f=fopen(name,"wb");CHECK(f);CHECK(fwrite(ram,1,sz,f)==sz);fclose(f);
 }
 retro_unload_game();retro_deinit();return stop?3:0;
}
