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
 int save=capture&&(frames<=3||count==goal||(interval&&count%interval<=2));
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
 for(unsigned i=1;i<4;i++)retro_set_controller_port_device(i,RETRO_DEVICE_NONE);
 if(getenv("CHECK_VIDEO")){
    visual=fopen("visual.csv","w");CHECK(visual);
    fprintf(visual,"iteration,width,height,changed_components,absolute_diff,rgb_crc32\n");
 }
 for(count=1;count<=goal&&!stop;count++){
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
    if(mem && count%600==0){
        char name[128];snprintf(name,sizeof(name),"snap-%05d.ram",count);
        FILE*ff=fopen(name,"wb");CHECK(ff);CHECK(fwrite(mem,1,16777216,ff)==16777216);fclose(ff);
    }
    power=active=0;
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
