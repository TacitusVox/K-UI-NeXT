/* SPDX-License-Identifier: GPL-3.0-only */
/* The renderer's fast paths against the plain loops they replaced. The
 * production file is included so that its private helpers can be called with
 * positions, sizes and clips no menu page uses today. */
#include <stdlib.h>
/* The renderer's one allocation, the unpacked artwork, can be made to fail. */
static unsigned allocations,refusals;
static void *test_malloc(size_t bytes) {
    ++allocations;
    if(refusals) {--refusals;return NULL;}
    return malloc(bytes);
}
#define malloc test_malloc
#include "../src/dreamcast/shell_draw.c"
#undef malloc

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
static void plain_art(struct paint *p,unsigned x,unsigned y,unsigned w,unsigned h,const uint16_t *pixels) {
    for(unsigned row=0;row<h;row++) for(unsigned col=0;col<w;col++)
        if(y+row<480 && x+col<640 && pixels[row*w+col]!=KUI_ART_TRANSPARENT) p->fb[(y+row)*640+x+col]=pixels[row*w+col];
}
/* Every image of the pack by its own drawing call, then made-up images with
 * empty rows, single pixels and gaps, at places that also cross the edges. */
static void artwork(void) {
    static const unsigned places[][2]={{44,117},{45,118},{560,0},{639,479},{600,420},{640,10},{10,480}};
    const uint16_t *pack=art_pack();
    require(pack!=NULL,"artwork pack",0);
    unsigned step=0;
    for(unsigned offset=0;offset<2;offset++) {
        struct paint fast={.fb=fast_store+GUARD+offset},plain={.fb=plain_store+GUARD+offset};
        noise();
        for(unsigned i=0;i<sizeof(places)/sizeof(places[0]);i++) {
            unsigned x=places[i][0],y=places[i][1];
            for(unsigned icon=0;icon<KUI_ART_ICON_COUNT;icon++,step++) {
                art_icon(&fast,x,y,icon);plain_art(&plain,x,y,128,128,pack+KUI_ART_ICONS_OFFSET+icon*128u*128u);
                art_small_icon(&fast,x+1,y,icon);plain_art(&plain,x+1,y,24,24,pack+KUI_ART_SMALL_ICONS_OFFSET+icon*24u*24u);
                require(same(),"icon",step);
            }
            original_brand(&fast,x,y);plain_art(&plain,x,y,KUI_ART_BRAND_WIDTH,KUI_ART_BRAND_HEIGHT,pack);
            require(same(),"brand",step);
        }
        for(unsigned k=0;k<2000;k++,step++) {
            uint16_t pixels[21*8];struct art_span spans[8];
            unsigned w=1+below(21),solid=below(5);
            for(unsigned i=0;i<w*8;i++) pixels[i]=below(4)<solid?(uint16_t)(next()&0x7fffu):KUI_ART_TRANSPARENT;
            for(unsigned row=0;row<8;row+=2) { /* Half the rows are one run, as in the real icons. */
                unsigned from=below(w+1),to=from+below(w+1-from);
                for(unsigned col=0;col<w;col++) pixels[row*w+col]=col>=from && col<to?(uint16_t)(next()&0x7fffu):KUI_ART_TRANSPARENT;
            }
            memset(spans,ART_UNMEASURED,sizeof(spans));
            unsigned x=k%3u?below(620):600+below(45),y=k%5u?below(470):470+below(14);
            art_copy(&fast,x,y,w,8,pixels,spans);plain_art(&plain,x,y,w,8,pixels);
            require(same(),"artwork",step);
            /* Measured rows, first drawn over an edge, are drawn whole later. */
            art_copy(&fast,50,50,w,8,pixels,spans);plain_art(&plain,50,50,w,8,pixels);
            require(same(),"measured artwork",step);
        }
    }
    puts("PASS shell primitives: icons, brand and artwork with gaps are copied exactly");
}
/* The measuring loops the text helpers had before: shorten, measure again. */
static size_t plain_fitting_bytes(const struct paint *p,const char *value,unsigned room) {
    char text[160];snprintf(text,sizeof(text),"%s",value);
    size_t take=strlen(text);
    while(take && word_width(p,text,false)>room) text[--take]=0;
    return take;
}
static const char *plain_fitting_end(const char *start,unsigned room) {
    while(*start && kui_shell_font_width(start,false)>room) {
        ++start;
        while(((unsigned char)*start&0xc0u)==0x80u) ++start;
    }
    return start;
}
static void plain_gd_message(struct paint *p,const char *text,uint16_t color) {
    size_t remaining=127u;
    for(unsigned row=0;row<4u && remaining && *text;row++) {
        while(remaining && *text==' ') {++text;--remaining;}
        char line[128];size_t n=0,space=0;
        while(n<remaining && text[n] && n+1u<sizeof(line)) {
            unsigned char c=(unsigned char)text[n];
            line[n++]=c>=32u && c<=126u?(char)c:'?';line[n]=0;
            if(word_width(p,line,false)>544u) {--n;break;}
            if(c==' ') space=n-1u;
        }
        if(n<remaining && text[n] && space>=32u) n=space;
        if(!n) break;
        line[n]=0;words(p,48,260u+18u*row,592,color,line,false);text+=n;remaining-=n;
    }
}
static void random_text(char *out,size_t capacity) {
    static const char *const pieces[]={" ","  ","i","W","m",".","?","word ","COMMANDER","\x7f","\n",
        "\xc3\xa9","\xe3\x81\x82","\xe4\xb8\x80","\xef\xbd\xbb","\xf0\x9f\x8e\xae",
        "\xe3","\xe3\x81","\x81","\x81\x82","\xc0\xaf","\xff"};
    unsigned kinds=next()&1u?11u:sizeof(pieces)/sizeof(pieces[0]),length=below((unsigned)capacity);
    size_t used=0;
    for(;;) {
        const char *piece=pieces[below(kinds)];
        size_t bytes=strlen(piece);
        if(used+bytes>length) break;
        memcpy(out+used,piece,bytes);used+=bytes;
    }
    out[used]=0;
}
static void messages(void) {
    struct paint fast={.fb=fast_store+GUARD},plain={.fb=plain_store+GUARD};
    noise();
    for(unsigned k=0;k<20000;k++) {
        char text[160];
        random_text(text,sizeof(text));
        unsigned room=k%4u?below(600):568u;
        fast.crisp=plain.crisp=k%8u==7u;
        require(fitting_bytes(&fast,text,room)==plain_fitting_bytes(&plain,text,room),"text that fits",k);
        require(fitting_end(text,room)==plain_fitting_end(text,room),"end of text that fits",k);
        if(k%20u) continue;
        gd_message(&fast,text,0xffff);plain_gd_message(&plain,text,0xffff);
        require(same(),"GD message",k);
    }
    puts("PASS shell primitives: messages are cut and wrapped at the same bytes as by measuring every prefix");
}
/* The footer names the buttons of a page, so none may be cut off. First what
 * each page shows, then every text the footer can choose, read from its
 * source: from media_controls() to the end of footer(). */
static char footer_text[160];
static void footer_seen(void *ctx,unsigned x,unsigned y,uint16_t color,const char *text,bool large) {
    (void)ctx;(void)x;(void)color;(void)large;
    if(y>416u) snprintf(footer_text,sizeof(footer_text),"%s",text);
}
static void hints(void) {
    static struct kui_shell s;
    struct kui_shell_view v={0};
    struct paint p={.fb=fast_store+GUARD,.text=footer_seen};
    kui_shell_init(&s,&(struct kui_settings){0});
    for(unsigned page=0;page<=KUI_SHELL_SCI2_CHECK;page++) {
        s.page=(enum kui_shell_page)page;footer_text[0]=0;
        footer(&p,&s,&v);
        if(!footer_text[0] || strstr(footer_text,"...")) fprintf(stderr,"footer hint: %s\n",footer_text);
        require(footer_text[0] && !strstr(footer_text,"..."),"footer hint of page",page);
    }
    static char source[512u*1024u];
    FILE *file=fopen("src/dreamcast/shell_draw.c","rb");
    require(file!=NULL,"renderer source",0);
    size_t bytes=fread(source,1,sizeof(source)-1u,file);
    require(!fclose(file) && bytes+1u<sizeof(source),"renderer source",1);
    char *at=strstr(source,"\nstatic const char *media_controls("),*end=strstr(source,"\nstatic void footer(");
    require(at && end && (end=strstr(end,"\n}\n"))!=NULL && at<end,"footer source",0);
    unsigned found=0;
    while((at=strchr(at,'"'))!=NULL && at<end) {
        char *close=strchr(++at,'"');
        require(close && close<end,"footer source",1);
        *close=0;
        if(kui_shell_font_width(at,false)>568u) fprintf(stderr,"footer hint: %s\n",at);
        require(kui_shell_font_width(at,false)<=568u,"footer hint width",found);
        ++found;at=close+1;
    }
    require(found>150u,"footer hints found",found);
    printf("PASS shell primitives: %u footer hints fit their line\n",found);
}
/* Must run first: no artwork has been unpacked yet. */
static bool home_drawn(struct kui_shell *s,const struct kui_shell_view *v,enum kui_shell_page page) {
    s->page=page;
    kui_shell_draw(fast_store+GUARD,s,v,NULL,NULL);
    if(page!=KUI_SHELL_HOME) return false;
    /* The middle of the large icon, on the panel's own color without it. */
    const uint16_t *icon=fast_store+GUARD+178*640+372;
    for(unsigned row=0;row<128;row++) for(unsigned col=0;col<128;col++)
        if(icon[row*640+col]!=kui_theme_rgb565(0x121a31)) return true;
    return false;
}
static void artwork_retry(void) {
    static struct kui_shell s;
    struct kui_shell_view idle={0},busy={.busy=true};
    kui_shell_init(&s,&(struct kui_settings){0});
    refusals=2;
    require(!home_drawn(&s,&idle,KUI_SHELL_HOME) && allocations==1u,"artwork refused",0);
    /* Repaints of one page do not ask again, nor does a page opened while a job runs. */
    require(!home_drawn(&s,&idle,KUI_SHELL_HOME) && allocations==1u,"artwork repaint",1);
    (void)home_drawn(&s,&busy,KUI_SHELL_SETTINGS);
    require(!home_drawn(&s,&busy,KUI_SHELL_HOME) && allocations==1u,"artwork while busy",2);
    (void)home_drawn(&s,&idle,KUI_SHELL_SETTINGS);
    require(allocations==2u,"artwork refused again",3);
    require(home_drawn(&s,&idle,KUI_SHELL_HOME) && allocations==3u,"artwork after a refusal",4);
    (void)home_drawn(&s,&idle,KUI_SHELL_SETTINGS);
    require(home_drawn(&s,&idle,KUI_SHELL_HOME) && allocations==3u,"artwork kept",5);
    puts("PASS shell primitives: artwork refused by a full heap is asked for again on a later page");
}
int main(void) {
    artwork_retry();
    boxes();
    hints();
    messages();
    artwork();
    panels();
    backgrounds();
    return 0;
}
