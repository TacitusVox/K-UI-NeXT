/* SPDX-License-Identifier: GPL-3.0-only */
/* The renderer's fast paths against the plain loops they replaced. The
 * production file is included so that its private helpers can be called with
 * positions, sizes and clips no menu page uses today. */
#include "../src/dreamcast/shell_draw.c"

#define PIXELS (640u*480u)
#define GUARD 640u
/* Two canvases that always receive the same work, one from the production
 * helper and one from the plain loop, compared whole after every step. Each
 * has a guard on both sides; offset 1 puts it off a four-byte boundary. */
static _Alignas(32) uint16_t fast_store[PIXELS+2u*GUARD+2u],plain_store[PIXELS+2u*GUARD+2u];
static uint32_t seed=1;
static uint32_t next(void) {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static unsigned below(unsigned limit) {return (next()>>8)%limit;}
static void require(bool ok,const char *what,unsigned step) {
    if(ok) return;
    fprintf(stderr,"FAIL shell primitives: %s at step %u\n",what,step);
    exit(1);
}
static void noise(void) {
    for(size_t i=0;i<sizeof(fast_store)/sizeof(fast_store[0]);i++) fast_store[i]=plain_store[i]=(uint16_t)(next()>>7);
}
static bool same(void) {return !memcmp(fast_store,plain_store,sizeof(fast_store));}

static void plain_box(struct paint *p,unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color) {
    for(unsigned row=0;row<480;row++) for(unsigned col=0;col<640;col++) {
        if(p->clip && (row<p->clip_top || row>=p->clip_bottom)) continue;
        if(row>=y && row-y<h && col>=x && col-x<w) p->fb[row*640+col]=color;
    }
}
static void boxes(void) {
    for(unsigned offset=0;offset<2;offset++) {
        struct paint fast={.fb=fast_store+GUARD+offset},plain={.fb=plain_store+GUARD+offset};
        unsigned step=0;
        noise();
        /* Every start alignment with every width that has a head, pairs and a tail. */
        for(unsigned x=0;x<4;x++) for(unsigned w=0;w<40;w++,step++) {
            uint16_t color=(uint16_t)next();
            unsigned y=below(470);
            box(&fast,17+x,y,w,3,color);plain_box(&plain,17+x,y,w,3,color);
            require(same(),"box alignment",step);
        }
        for(unsigned k=0;k<600;k++,step++) {
            fast.clip=plain.clip=k%3u==0;
            fast.clip_top=plain.clip_top=below(480);
            fast.clip_bottom=plain.clip_bottom=fast.clip_top+below(481-fast.clip_top);
            unsigned x=below(700),y=below(520),w=k%5u?below(700):below(12),h=k%7u?below(500):below(6);
            uint16_t color=(uint16_t)next();
            box(&fast,x,y,w,h,color);plain_box(&plain,x,y,w,h,color);
            require(same(),"box",step);
        }
    }
    puts("PASS shell primitives: filled boxes at every alignment, width, edge and clip");
}
/* A panel changes nothing outside its own rectangle, whatever its size. */
static void panels(void) {
    struct paint fast={.fb=fast_store+GUARD},plain={.fb=plain_store+GUARD};
    unsigned step=0;
    noise();
    for(unsigned w=0;w<24;w++) for(unsigned h=0;h<24;h++,step++) {
        unsigned x=100+below(200),y=100+below(200);
        uint16_t color=(uint16_t)next();
        panel(&fast,x,y,w,h,color);
        if(w>=8 && h>=10) for(unsigned row=0;row<h;row++) {
            /* The rounded corners step in by 4, 2, 2, 1 and 1 pixels. */
            static const uint8_t corner[]={4,2,2,1,1};
            unsigned edge=row<h-1u-row?row:h-1u-row,in=edge<5u?corner[edge]:0u;
            plain_box(&plain,x+in,y+row,w-2u*in,1,color);
        } else plain_box(&plain,x,y,w,h,color);
        require(same(),"panel",step);
    }
    puts("PASS shell primitives: panels of every size stay inside their rectangle");
}
/* What a page shows never depends on what the canvas held before: the
 * background may leave out only rows the content is sure to paint. Images of
 * a size the renderer refuses are drawn as if they were absent. */
static void backgrounds(void) {
    static struct kui_shell s;
    static uint16_t art[PIXELS];
    static const struct {unsigned width,height;} headers[]={{0,0},{640,100},{640,99},{639,100},{640,480}},
        fulls[]={{0,0},{640,480},{640,479},{639,480}};
    static const enum kui_shell_page pages[]={KUI_SHELL_HOME,KUI_SHELL_APPEARANCE,
        KUI_SHELL_THEME_MENU_PREVIEW,KUI_SHELL_THEME_SPLASH_PREVIEW};
    kui_shell_init(&s,&(struct kui_settings){0});
    for(unsigned i=0;i<PIXELS;i++) art[i]=(uint16_t)next();
    unsigned step=0;
    for(unsigned page=0;page<4;page++) for(unsigned h=0;h<5;h++) for(unsigned b=0;b<4;b++) for(unsigned offset=0;offset<2;offset++,step++) {
        struct kui_theme_image images[KUI_THEME_ASSET_COUNT]={0};
        if(headers[h].width) images[KUI_THEME_HEADER]=(struct kui_theme_image){art,headers[h].width,headers[h].height};
        if(fulls[b].width) images[KUI_THEME_BACKDROP]=images[KUI_THEME_SPLASH]=
            (struct kui_theme_image){art,fulls[b].width,fulls[b].height};
        struct kui_shell_view v={.theme_images=images};
        s.page=pages[page];
        noise();
        uint16_t *fast=fast_store+GUARD+offset,*plain=plain_store+GUARD+offset;
        kui_shell_draw_background(fast,&s,&v);kui_shell_draw_content(fast,&s,&v,NULL,NULL);
        for(unsigned i=0;i<PIXELS;i++) plain[i]=b==1?art[i]:0x0864;
        if(h!=1) images[KUI_THEME_HEADER]=(struct kui_theme_image){0};
        if(b!=1) images[KUI_THEME_BACKDROP]=images[KUI_THEME_SPLASH]=(struct kui_theme_image){0};
        kui_shell_draw_content(plain,&s,&v,NULL,NULL);
        require(same(),"background",step);
    }
    puts("PASS shell primitives: every row of the background is painted under any banner, backdrop or splash");
}
int main(void) {
    boxes();
    panels();
    backgrounds();
    return 0;
}
