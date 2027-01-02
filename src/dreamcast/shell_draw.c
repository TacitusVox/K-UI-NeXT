/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/shell.h"
#include "kui/version.h"
#include "kui/shell_font.h"
#include "kui/japanese_text.h"
#include "kui/retail_image.h"
#include "kui/storage.h"
#include "kui/media_container.h"
#include "shell_art.inc"
#include "kui/splash.h"
#include "kui/theme_filter.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

/* Original K-UI palette and split-pane launcher, drawn independently of the
 * legacy UI framework. Artwork and font masks are embedded: no device I/O,
 * decoding or allocation while the capture worker is active. */
struct paint { uint16_t *fb; kui_shell_text_fn text; void *ctx; bool crisp,clip;
    unsigned clip_top,clip_bottom;uint16_t colors[KUI_THEME_COLOR_COUNT];
    bool custom_ink;
    struct { unsigned left,top,right,bottom; } focus;
    struct ink_mix { uint16_t ink,under,value[15];bool set; } mix[4];
    unsigned mix_next;
};
/* Keep every drawing helper on the same published palette, without mutable
 * global state or repeated color conversion at each text/panel operation. */
#define NAVY (p->colors[KUI_THEME_BACKGROUND])
#define PANEL (p->colors[KUI_THEME_PANEL])
/* A panel role outside RGB565. A theme may give selected and ordinary
 * panels the very same fill, so testing the converted color is ambiguous. */
#define SELECTED 0x10000u
#define EDGE (p->colors[KUI_THEME_EDGE])
#define WHITE (p->colors[KUI_THEME_TEXT])
#define MUTED (p->colors[KUI_THEME_MUTED])
#define CYAN (p->colors[KUI_THEME_ACCENT])
#define PINK (p->colors[KUI_THEME_ACCENT2])
#define GREEN (p->colors[KUI_THEME_SUCCESS])
#define AMBER (p->colors[KUI_THEME_WARNING])
#define SELECTION_TEXT (p->colors[KUI_THEME_SELECTION_TEXT])
static void paint_palette(struct paint *p,const struct kui_shell_view *v) {
    struct kui_theme_palette fallback;
    kui_theme_palette_default(&fallback);
    const struct kui_theme_palette *palette=v->theme_palette?v->theme_palette:&fallback;
    for(unsigned i=0;i<KUI_THEME_COLOR_COUNT;i++)p->colors[i]=kui_theme_rgb565(palette->colors[i]);
    /* Preserve the original and factory palettes' existing accent/detail ink. */
    if(memcmp(palette,&fallback,sizeof(fallback))) {
        struct kui_theme_settings factory;
        kui_theme_settings_default(&factory);
        p->custom_ink=memcmp(palette,&factory.palette,sizeof(factory.palette))!=0;
    }
}
static void path_words(struct paint *,unsigned,unsigned,unsigned,uint16_t,const char *);
static void centred(struct paint *,unsigned,unsigned,unsigned,uint16_t,const char *);
static unsigned word_width(const struct paint *p,const char *text,bool large) {
    return p->crisp?kui_shell_font_width_crisp(text,large):kui_shell_font_width(text,large);
}
/* The advance of the small glyph at text, measured as word_width() does, and
 * how many bytes it takes. */
static unsigned glyph_advance(const char *text,size_t *bytes) {
    uint32_t scalar;
    *bytes=kui_utf8_next(text,&scalar);
    unsigned advance=kui_shell_font_advance(scalar,false);
    return advance?advance:kui_shell_font_advance('?',false);
}
/* The most leading bytes of text no wider than room in the small font. A cut
 * inside a character counts too: each byte before the cut is then a '?'. */
static size_t fitting_bytes(const struct paint *p,const char *text,unsigned room) {
    unsigned gap=p->crisp?0u:KUI_SHELL_FONT_LETTER_SPACING,width=0;
    unsigned unknown=kui_shell_font_advance('?',false);
    size_t fits=0,bytes;
    for(size_t at=0;text[at];at+=bytes) {
        unsigned step=glyph_advance(text+at,&bytes),before=at?width+gap:0u;
        for(size_t cut=1;cut<bytes && before+cut*unknown+(cut-1u)*gap<=room;cut++) fits=at+cut;
        width=before+step;
        if(width>room) break;
        fits=at+bytes;
    }
    return fits;
}
/* The longest end of text no wider than room, never starting inside a character. */
static const char *fitting_end(const char *text,unsigned room) {
    unsigned width=kui_shell_font_width(text,false);
    while(*text && width>room) {
        const char *next=text+1;
        while(((unsigned char)*next&0xc0u)==0x80u) ++next;
        for(size_t bytes;text<next;text+=bytes)
            width-=glyph_advance(text,&bytes)+KUI_SHELL_FONT_LETTER_SPACING;
    }
    return text;
}
/* Paint count pixels in one color: one 16-bit store to reach a four-byte
 * boundary, 32-bit pairs, then the odd pixel. The pairs run downwards, eight
 * a turn, because the SH-4 has a pre-decrement store: 11 instructions for 16
 * pixels where a store a pixel took 64. may_alias permits packed stores into
 * uint16_t pixels under strict aliasing. */
typedef uint32_t pixel_pair __attribute__((__may_alias__));
static inline void fill_span(uint16_t *d,unsigned count,uint16_t color) {
    if(!count) return;
    if((uintptr_t)d&2u) {*d++=color;--count;}
    if(count&1u) d[count-1u]=color;
    uint32_t pair=(uint32_t)color|((uint32_t)color<<16);
    unsigned pairs=count>>1;
    pixel_pair *q=(pixel_pair *)(void *)d+pairs;
    for(unsigned i=pairs>>3;i;--i) {
        *--q=pair;*--q=pair;*--q=pair;*--q=pair;
        *--q=pair;*--q=pair;*--q=pair;*--q=pair;
    }
    for(unsigned i=pairs&7u;i;--i) *--q=pair;
}
static void box(struct paint *p, unsigned x, unsigned y,
        unsigned w, unsigned h, uint16_t color) {
    if(x >= 640 || y >= 480) return;
    if(w > 640-x) w = 640-x;
    if(h > 480-y) h = 480-y;
    if(p->clip) {
        if(y>=p->clip_bottom || y+h<=p->clip_top)return;
        if(y<p->clip_top) {h-=p->clip_top-y;y=p->clip_top;}
        if(h>p->clip_bottom-y)h=p->clip_bottom-y;
    }
    for(uint16_t *line=p->fb+y*640+x;h;--h,line+=640) fill_span(line,w,color);
}
/* The thumb covers the visible fraction and reaches the bottom on the last page. */
static void list_scrollbar(struct paint *p,unsigned x,unsigned y,unsigned height,
        unsigned first,unsigned visible,unsigned total) {
    if(!height || !visible || total<=visible) return;
    unsigned thumb=(unsigned)((uint64_t)height*visible/total);
    if(thumb<12u) thumb=height<12u?height:12u;
    unsigned last=total-visible;
    if(first>last) first=last;
    unsigned offset=(unsigned)((uint64_t)first*(height-thumb)/last);
    box(p,x,y,6,height,EDGE);
    box(p,x,y+offset,6,thumb,CYAN);
}
/* The small face's masks, as the shared font holds them. Small printable
 * ASCII is most of the text on a page and is drawn here; large text and
 * every other character stay with the shared font. The large face is named
 * once below so that it is left out of the program without a warning. */
struct glyph { uint16_t offset;uint8_t width,height,stride,advance,y; };
#include "shell_font_data.inc"
/* The shared font's blend, to the letter: both must give the same pixel. */
static uint16_t ink_blend(uint16_t background,uint16_t color,unsigned alpha) {
    unsigned inverse=15-alpha;
    unsigned r=(((color>>11)&31u)*alpha+((background>>11)&31u)*inverse+7u)/15u;
    unsigned g=(((color>>5)&63u)*alpha+((background>>5)&63u)*inverse+7u)/15u;
    unsigned b=((color&31u)*alpha+(background&31u)*inverse+7u)/15u;
    return (uint16_t)((r<<11)|(g<<5)|b);
}
/* What each partial coverage of this ink gives over this one color. A frame
 * remembers the last four pairs: a list alternates a few inks on one panel. */
static const uint16_t *ink_mix(struct paint *p,uint16_t ink,uint16_t under) {
    const unsigned slots=sizeof(p->mix)/sizeof(p->mix[0]);
    for(unsigned i=0;i<slots;i++)
        if(p->mix[i].set && p->mix[i].ink==ink && p->mix[i].under==under) return p->mix[i].value;
    struct ink_mix *m=&p->mix[p->mix_next++%slots];
    m->ink=ink;m->under=under;m->set=true;
    for(unsigned alpha=1;alpha<15u;alpha++) m->value[alpha]=ink_blend(under,ink,alpha);
    return m->value;
}
static bool small_ascii(const char *text) {
    for(;*text;text++) if((unsigned char)*text-32u>94u) return false;
    return true;
}
/* kui_shell_font_draw_clipped() for small printable ASCII, pixel for pixel:
 * the same masks, rows, columns and blend. It takes a mask byte, two pixels,
 * at a time and skips an empty one. A partly covered pixel that still has
 * the color met under the line's first such pixel is looked up; any other
 * color (artwork, a cover, text already drawn there) is blended in full. */
static void small_words(struct paint *p,unsigned x,unsigned y,uint16_t ink,const char *text) {
    int top=0,bottom=480;
    if(p->clip) {top=(int)p->clip_top;bottom=(int)p->clip_bottom;}
    if(top<0) top=0;
    if(top>480) top=480;
    if(bottom<0) bottom=0;
    if(bottom>480) bottom=480;
    (void)large_glyphs;(void)large_pixels;
    const uint16_t *mix=NULL;
    uint16_t under=0;
    unsigned pen=x;
    for(const unsigned char *c=(const unsigned char *)text;*c && pen<640u;c++) {
        const struct glyph *g=&small_glyphs[*c-32u];
        unsigned last=pen+g->width>640u?640u-pen:g->width;
        for(unsigned row=0;row<g->height;row++) {
            int dy=(int)(y+g->y+row);
            if(dy<top || dy>=bottom) continue;
            const uint8_t *mask=small_pixels+g->offset+row*g->stride;
            uint16_t *target=p->fb+(size_t)dy*640u+pen;
            for(unsigned col=0,pair=0,alpha;col<last;col++,target++) {
                if(col&1u) alpha=pair&15u;
                else {
                    pair=mask[col>>1];
                    if(!pair) {col++;target++;continue;}
                    alpha=pair>>4;
                }
                if(!alpha) continue;
                if(alpha==15u) {*target=ink;continue;}
                uint16_t seen=*target;
                if(!mix) {under=seen;mix=ink_mix(p,ink,under);}
                *target=seen==under?mix[alpha]:ink_blend(seen,ink,alpha);
            }
        }
        pen+=g->advance+KUI_SHELL_FONT_LETTER_SPACING;
    }
}
static void words(struct paint *p, unsigned x, unsigned y,
        unsigned right, uint16_t color, const char *value, bool large) {
    if(!value || x<32 || x>=608 || y<24 || y>(large?424u:432u)) return;
    if(p->clip && (y>=p->clip_bottom || y+(large?KUI_SHELL_FONT_LARGE_HEIGHT:KUI_SHELL_FONT_SMALL_HEIGHT)<=p->clip_top))return;
    if(right>608) right=608;
    if(right<=x) return;
    char clipped[160];
    size_t n=0,ellipsis_at=0;
    unsigned width=0,room=right-x,spacing=p->crisp?0u:KUI_SHELL_FONT_LETTER_SPACING;
    unsigned dots=word_width(p,"...",large);
    const char *at=value;
    while(*at && *at!='\n' && *at!='\r') {
        uint32_t scalar;
        size_t len=kui_utf8_next(at,&scalar);
        unsigned advance=kui_shell_font_advance(scalar,large);
        const char *glyph=at;
        size_t bytes=len;
        if(!advance) {glyph="?";bytes=1;advance=kui_shell_font_advance('?',large);}
        unsigned next=width+(n?spacing:0)+advance;
        if(next>room || n+bytes>=sizeof(clipped))break;
        memcpy(clipped+n,glyph,bytes);n+=bytes;at+=len;width=next;
        if(width+spacing+dots<=room && n+4<=sizeof(clipped))ellipsis_at=n;
    }
    if(*at && *at!='\n' && *at!='\r' && dots<=room) {
        n=ellipsis_at;memcpy(clipped+n,"...",3);n+=3;
    }
    clipped[n]=0;
    /* Row panels precede their labels and values. In Flow the highlight
     * moves separately from the cursor, so follow the actual painted row. */
    unsigned mid=y+(large?KUI_SHELL_FONT_LARGE_HEIGHT:KUI_SHELL_FONT_SMALL_HEIGHT)/2;
    if(x<p->focus.right && x>=p->focus.left && mid>=p->focus.top && mid<p->focus.bottom)
        color=SELECTION_TEXT;
    if(!large && !p->crisp && small_ascii(clipped)) small_words(p,x,y,color,clipped);
    else if(p->crisp) kui_shell_font_draw_crisp(p->fb,(int)x,(int)y,color,clipped,large);
    else if(p->clip)kui_shell_font_draw_clipped(p->fb,(int)x,(int)y,color,clipped,large,(int)p->clip_top,(int)p->clip_bottom);
    else kui_shell_font_draw(p->fb,(int)x,(int)y,color,clipped,large);
    if(p->text) p->text(p->ctx,x,y,color,clipped,large);
}
static void label(struct paint *p, unsigned x, unsigned y,
        uint16_t color, const char *value) {
    words(p,x,y,608,color,value,false);
}
static void title(struct paint *p, unsigned x, unsigned y, const char *value) {
    words(p,x,y,608,WHITE,value,true);
}
static void rule(struct paint *p, unsigned y) {
    box(p,32,y,576,2,EDGE);
}
static void panel(struct paint *p, unsigned x, unsigned y,
        unsigned w, unsigned h, unsigned fill) {
    uint16_t color=fill==SELECTED?p->colors[KUI_THEME_SELECTION]:(uint16_t)fill;
    if(fill==SELECTED && p->custom_ink) {
        p->focus.left=x;p->focus.top=y;p->focus.right=x+w;p->focus.bottom=y+h;
    }
    if(w<8u || h<10u) {box(p,x,y,w,h,color);return;} /* No room for the corners. */
    /* Six-pixel corners remain legible on the console's interlaced output. */
    box(p,x+4,y,w-8,1,color); box(p,x+2,y+1,w-4,2,color);
    box(p,x+1,y+3,w-2,2,color); box(p,x,y+5,w,h-10,color);
    box(p,x+1,y+h-5,w-2,2,color); box(p,x+2,y+h-3,w-4,2,color);
    box(p,x+4,y+h-1,w-8,1,color);
}
/* Per artwork row: its first pixel that is not transparent and how many follow
 * without a gap; an empty row counts zero. ART_HOLES marks a row with a gap,
 * which is copied pixel by pixel. A row is measured when it is first drawn,
 * so the first menu frame pays only for the icons it shows. */
struct art_span {uint8_t first,count;};
#define ART_UNMEASURED 0xffu
#define ART_HOLES 0xffu
_Static_assert(KUI_ART_BRAND_WIDTH<ART_HOLES && KUI_ART_ICON_WIDTH<ART_HOLES,"an artwork row fits its span");
#define ART_ROWS (KUI_ART_BRAND_HEIGHT+KUI_ART_ICON_COUNT*(KUI_ART_ICON_HEIGHT+KUI_ART_SMALL_ICON_HEIGHT))
static void art_measure(struct art_span *span,const uint16_t *row,unsigned w) {
    unsigned first=0,end=w;
    while(first<w && row[first]==KUI_ART_TRANSPARENT) ++first;
    while(end>first && row[end-1u]==KUI_ART_TRANSPARENT) --end;
    unsigned solid=first;
    while(solid<end && row[solid]!=KUI_ART_TRANSPARENT) ++solid;
    span->first=first<w?(uint8_t)first:0u;
    span->count=solid<end?ART_HOLES:(uint8_t)(end-first);
}
/* The launcher artwork ships deflate-compressed (tools/generate_shell_art.py)
 * and is inflated into RAM once, by the first frame that draws it, after the
 * startup splash; its row spans follow the pixels in the same allocation, in
 * pack order. Without RAM for it the artwork is not drawn, and art_retry()
 * says when to ask again. */
static bool art_failed;
static uint16_t *art_pack(void) {
    static uint16_t *pixels;
    if(!pixels && !art_failed) {
        pixels=malloc(KUI_ART_PACK_PIXELS*sizeof(*pixels)+ART_ROWS*sizeof(struct art_span));
        if(pixels && !kui_art_inflate(kui_art_pack,sizeof(kui_art_pack),pixels,KUI_ART_PACK_PIXELS*sizeof(*pixels))) {
            free(pixels);pixels=NULL;
        }
        if(pixels) memset(pixels+KUI_ART_PACK_PIXELS,ART_UNMEASURED,ART_ROWS*sizeof(struct art_span));
        else art_failed=true;
    }
    return pixels;
}
/* After a failure, ask once more on each change of page while no job runs:
 * not on every repaint, and never in the middle of a copy. */
static void art_retry(const struct kui_shell *s,const struct kui_shell_view *v) {
    static enum kui_shell_page last;
    if(s->page==last) return;
    last=s->page;
    if(!v->busy && !v->saving) art_failed=false;
}
static void art_copy(struct paint *p,unsigned x,unsigned y,unsigned w,unsigned h,
        const uint16_t *pixels,struct art_span *span) {
    if(x>=640 || y>=480) return;
    unsigned rows=h<480-y?h:480-y, cols=w<640-x?w:640-x;
    uint16_t *line=p->fb+y*640+x;
    for(;rows;--rows,line+=640,pixels+=w,++span) {
        if(span->first==ART_UNMEASURED) art_measure(span,pixels,w);
        if(span->count==ART_HOLES) {
            for(unsigned col=0;col<cols;col++) if(pixels[col]!=KUI_ART_TRANSPARENT) line[col]=pixels[col];
        } else if(span->first<cols) {
            unsigned count=span->count<cols-span->first?span->count:cols-span->first;
            memcpy(line+span->first,pixels+span->first,count*sizeof(*line));
        }
    }
}
/* Draw the image at that pixel offset of the pack; first counts the rows of
 * all images before it. */
static void art(struct paint *p, unsigned x, unsigned y,
        unsigned w, unsigned h, size_t offset, unsigned first) {
    uint16_t *pack=art_pack();
    if(pack) art_copy(p,x,y,w,h,pack+offset,(struct art_span *)(void *)(pack+KUI_ART_PACK_PIXELS)+first);
}
static void art_icon(struct paint *p,unsigned x,unsigned y,unsigned icon) {
    art(p,x,y,KUI_ART_ICON_WIDTH,KUI_ART_ICON_HEIGHT,
        KUI_ART_ICONS_OFFSET+(size_t)icon*KUI_ART_ICON_WIDTH*KUI_ART_ICON_HEIGHT,
        KUI_ART_BRAND_HEIGHT+icon*KUI_ART_ICON_HEIGHT);
}
static void art_small_icon(struct paint *p,unsigned x,unsigned y,unsigned icon) {
    art(p,x,y,KUI_ART_SMALL_ICON_WIDTH,KUI_ART_SMALL_ICON_HEIGHT,
        KUI_ART_SMALL_ICONS_OFFSET+(size_t)icon*KUI_ART_SMALL_ICON_WIDTH*KUI_ART_SMALL_ICON_HEIGHT,
        KUI_ART_BRAND_HEIGHT+KUI_ART_ICON_COUNT*KUI_ART_ICON_HEIGHT+icon*KUI_ART_SMALL_ICON_HEIGHT);
}
static void original_brand(struct paint *p,unsigned x,unsigned y) {
    art(p,x,y,KUI_ART_BRAND_WIDTH,KUI_ART_BRAND_HEIGHT,KUI_ART_BRAND_OFFSET,0);
}
static const char *state(const struct kui_shell_view *v) {
    if(v->saving) return v->cancel_requested ? "CANCELLING SAVE" : "SAVING REPORT";
    if(v->busy) return v->cancel_requested ? "STOP REQUESTED" : "WORKING";
    return "READY";
}
/* A banner image that covers the top rows of the screen from edge to edge.
 * The background fill skips those rows, so both must ask the same question. */
static bool full_banner(const struct kui_shell_view *v) {
    const struct kui_theme_image *header=v->theme_images?&v->theme_images[KUI_THEME_HEADER]:NULL;
    return header && header->pixels && header->width==640u && header->height==KUI_THEME_HEADER_HEIGHT;
}
static const char *song_line(const struct kui_shell_view *v) {
    if(v->music_notice && v->music_notice[0]) return v->music_notice;
    return v->music_title && v->music_title[0]?v->music_title:"No song selected";
}
static void heading(struct paint *p, const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_theme_image *header=v->theme_images?&v->theme_images[KUI_THEME_HEADER]:NULL;
    if(full_banner(v))
        memcpy(p->fb,header->pixels,640u*KUI_THEME_HEADER_HEIGHT*sizeof(*p->fb));
    else if(!v->theme_asset_status || v->theme_asset_status[KUI_THEME_HEADER]!=KUI_THEME_ASSET_DISABLED)
        original_brand(p,32,20);
    const char *credit=v->busy || v->saving?state(v):"by TacitusVox / READY";
    char music[48];
    const char *prefix=s->page==KUI_SHELL_HOME&&!v->busy?"Y Music":"Music";
    if(v->music_adpcm && v->music_playing) prefix=s->page==KUI_SHELL_HOME&&!v->busy?"Y ADPCM":"ADPCM";
    if(v->music_change_pending) snprintf(music,sizeof(music),"Music change queued");
    else if(!v->music_enabled) snprintf(music,sizeof(music),"%s off",prefix);
    else if(v->music_paused) snprintf(music,sizeof(music),"%s paused",prefix);
    else snprintf(music,sizeof(music),"%s %u%%",prefix,v->music_volume);
    const char *song=song_line(v);
    const char *url="github.com/TacitusVox/K-UI-NeXT";
    char build[40]; snprintf(build,sizeof(build),"Build %.12s",v->build?v->build:"local");
    if(v->branded_banner && header && header->pixels) {
        /* The converter keeps the original wide logo in the left 320 pixels. */
        words(p,328,24,442,WHITE,KUI_RELEASE_SHORT,false);
        words(p,446,24,608,MUTED,build,false);
        words(p,328,42,495,MUTED,credit,false);
        words(p,499,42,608,v->music_playing?CYAN:MUTED,music,false);
        words(p,328,60,608,v->music_enabled?WHITE:MUTED,song,false);
        words(p,328,78,608,CYAN,url,false);
    } else {
        words(p,176,26,396,WHITE,KUI_RELEASE_SHORT,true);
        words(p,176,52,396,MUTED,credit,false);
        words(p,32,78,396,CYAN,url,false);
        words(p,412,26,608,v->music_playing?CYAN:MUTED,music,false);
        words(p,412,48,608,v->music_enabled?WHITE:MUTED,song,false);
        label(p,416,74,MUTED,build);
    }
    rule(p,98);
}
static const char *media_controls(const struct kui_shell *s,bool busy) {
    const struct kui_shell_media_details *d=&s->games_media_details;
    if(d->open) {
        if(d->loading)return "B Back";
        if(d->result!=KUI_MEDIA_REPORT_OK)return "A Retry   B Back";
        if(d->item)return "UP/DOWN Scroll   B Findings";
        return d->page && d->page->count?"UP/DOWN Select   LEFT/RIGHT Page   A Details   B Back":"B Back";
    }
    if(busy)return "B Stop";
    if(!s->games_media_report)return "D-pad Select   A Choose   Y Last scan   B Options";
    if(s->games_media_saved)return s->games_media_readable?
        "Y Scan details   X Read manual/guide   A/B Back":"Y Scan details   A/B Back";
    return s->games_media_readable?"X Read manual/guide   A/B Back":"A/B Back";
}
static bool system_opens(unsigned row) {
    return row==6 || row==7 || row==9 || row>=11;
}
static const char *system_hint(const struct kui_shell *s) {
    bool dirty=kui_shell_system_dirty(s);
    if(s->system_selected==7)return dirty?"A Review defaults   B Discard changes":"A Review defaults   B Back";
    if(system_opens(s->system_selected))return dirty?"A Open   B Discard changes":"A Open   B Back";
    if(s->system_draft.video_mode!=s->system_saved.video_mode)return "A Preview video   B Discard changes";
    return dirty?"A Save   B Discard changes":"A Save   B Back";
}
static const struct kui_vmu_backup_entry *selected_backup(const struct kui_shell *s) {
    if(s->backup_selected>=s->backups.count || s->backup_selected>=KUI_VMU_ROWS) return NULL;
    const struct kui_vmu_backup_entry *e=&s->backups.entries[s->backup_selected];
    return e->path[0]?e:NULL;
}
static bool backup_image(const char *path) {
    const char *suffix=strrchr(path,'.');
    return suffix && !strcasecmp(suffix,".vmd");
}
static const char *restore_hint(const struct kui_shell *s) {
    const struct kui_vmu_backup_entry *e=selected_backup(s);
    if(!e)return "B Back   LEFT/RIGHT Target";
    return backup_image(e->path)?"A Browse saves   B Back   LEFT/RIGHT Target":
        "A Open / check   B Back   LEFT/RIGHT Target";
}
static void footer(struct paint *p, const struct kui_shell *s,
        const struct kui_shell_view *v) {
    rule(p,416);
    bool song_page=s->page==KUI_SHELL_HOME || s->page==KUI_SHELL_RIPPER;
    const char *controls=v->video_trial ? "A Keep mode   B Revert" :
        s->theme_loading ? "Loading appearance; please wait" :
        s->page==KUI_SHELL_THEME_MENU_PREVIEW ? "Preview   B Back to edit   START Apply" :
        s->page==KUI_SHELL_THEME_PICKER ? "UP/DOWN Browse   A Choose   B Cancel" :
        s->page==KUI_SHELL_APPEARANCE && s->theme_selected<4u ? "A Browse   X Rescan   Y Preview   START Apply   B Cancel" :
        s->page==KUI_SHELL_APPEARANCE ? "A Choose   X Rescan   Y Preview   START Apply   B Cancel" :
        s->page==KUI_SHELL_THEME_COLORS ? "A Done   X Reset color   Y Preview   START Apply   B Back" :
        v->busy ? (s->page==KUI_SHELL_SALVAGE && !s->salvage_trial_result?
            (s->salvage_details?"Y Overview   B Stop safely":"Y Details   B Stop safely"):
            s->page==KUI_SHELL_WIFI && s->wifi.firmware_committing?"Finishing update; keep the console powered on":
            song_page?"B Stop safely   L/R Songs":s->page==KUI_SHELL_FTP || s->page==KUI_SHELL_BROWSER?"B Stop the server":"B Stop safely") :
        s->confirm_gd_boot ? "A Exit to BIOS   B Cancel" :
        s->confirm_recent ? "A Verify this folder   B Cancel" :
        s->confirm_quick_resume ? "A Quick resume   B Cancel" :
        s->confirm_new ? "A Start capture   B Cancel" :
        s->confirm_clock ? "A Set clock   B Cancel" :
        s->confirm_defaults ? "A Use defaults   B Cancel" :
        s->confirm_vmu_wizard_reset ? "A Start over   B Keep this session" :
        s->confirm_vmu_restore ? "A Restore save   B Cancel" :
        s->confirm_vmu_virtual_delete ? "D-pad Choose   A Confirm choice   B Cancel" :
        s->confirm_vmu_delete ? "A Delete after backup   B Cancel" :
        s->confirm_vmu_copy ? "A Copy save   B Cancel" :
        s->confirm_vmu_history_restore ? "A Restore to new card   B Cancel" :
        s->confirm_games_identity ? "A Verify image identity   B Cancel" :
        s->confirm_vmu_copy_all ? "A Copy all saves   B Cancel" :
        s->confirm_music_clear ? "A Clear music cache   B Cancel" :
        s->confirm_restart ? (s->update_restart?"A Restart K-UI   B Cancel":"A Restart console   B Cancel") :
        s->confirm_repair_in_place ? "A Repair in place   B Cancel" :
        s->confirm_salvage_check ? "A Start full check   B Cancel" :
        s->confirm_salvage ? (s->confirm_salvage_defer?"A Resume past range   B Cancel":"A Start recovery   B Cancel") :
        s->confirm_storage_test ? "A Start test   B Cancel" :
        s->confirm_wifi_forget ? "A Forget the network   B Cancel" :
        s->confirm_wifi_update ? "A Update firmware   B Cancel" :
        s->page==KUI_SHELL_GD_PLAY ? "A K-UI   X Stock retail   Y Options   START Cards   B Back" :
        s->page==KUI_SHELL_UPDATES ? (s->update_loading?"B Request safe stop":
            s->update_online?(s->update_transfer_settings?"Up/down Row   Left/right Change   A Save   B Sources":
                "Up/down Choose   A List builds   X Transfer settings   B Back"):
            s->update.stage==KUI_SHELL_UPDATE_NIGHTLIES?(s->update_nightlies.count?
                "D-pad Browse   A Download/review   X Refresh   B Sources":"A Retry   B Sources"):
            s->update.stage==KUI_SHELL_UPDATE_REVIEW?(s->update_details?"D-pad Page   X/B Review":
                s->update.already_installed && s->update.restart_required?
                "START Restart K-UI   X Changes   B Packages":s->update.ready?
                s->update.restore?"A Restore this version   B Cancel":"A Install   X Changes   B Cancel":s->update.restore?"B Packages":"X Changes   B Packages"):
            s->update.stage==KUI_SHELL_UPDATE_RESULT?
                "START Restart K-UI   X Folder   Y Previous   B Back":
                strcmp(s->update.directory,KUI_UPDATE_BROWSER_ROOT)?
                "D-pad Browse   A Open/check   START Restart K-UI   B Parent":
                "D-pad Browse   A Open/check   START Restart K-UI   B Settings") :
        s->page==KUI_SHELL_DISC_CARDS ? (s->disc_cards_loading?"B Stop safely":
            s->disc_cards_confirming?"A Confirm   B Cancel":
            !s->disc_cards.identified || !s->disc_cards.status.passed || !s->disc_cards.count?
                "X Refresh   B GD Play":
            s->disc_cards.stage==KUI_DISC_CARDS_IMPORTS_STAGE?
                "D-pad Select/page   A Review link   X Refresh   B Back":
                "D-pad Select/page   A Default   X Refresh   B GD Play") :
        s->page==KUI_SHELL_GD_OPTIONS ? "D-pad Select   A Change   X Reload   B GD Play" :
        s->page==KUI_SHELL_HOME ? (s->games_last.name[0]?"D-pad Select   A Open   X Continue   Y Volume   L/R Songs":
            "D-pad Select   A Open   Y Volume   L/R Songs") :
        s->page==KUI_SHELL_DISC_TOOLS ? "D-pad Select   A Open   B Home" :
        s->page==KUI_SHELL_CONTROLS ? (s->system_draft.video_mode!=s->system_saved.video_mode?
            "A Preview video   B Settings":"A Save   B Settings") :
        s->page==KUI_SHELL_GAMES_QUERY ? "D-pad Choose/change   A Edit/apply   B Library options" :
        s->page==KUI_SHELL_GAMES_EDIT ? "A Edit/Save   X Reload   B Library options" :
        s->page==KUI_SHELL_VMU_HISTORY ? (s->vmu_history.known?"A Restore   X Export   Y Refresh   START Checkpoint   B Back":
            "Y Refresh   B Back") :
        s->page==KUI_SHELL_REPORT ? "A Export   X Screenshot   Y SD browser   B Diagnostics" :
        s->page==KUI_SHELL_BROWSER ? (s->browser_from_report?"A Start server   B Report":"A Start server   B Network") :
        s->page==KUI_SHELL_NETWORK && s->network_selected>=5u ? "A Run again   X Test network   B Network menu" :
        s->page==KUI_SHELL_SETTINGS ? system_hint(s) :
        s->page==KUI_SHELL_RIPPER_SETTINGS ? "A Save   B Back / discard" :
        s->page==KUI_SHELL_CLOCK ? "A Set clock   X Reload   B Settings" :
        s->page==KUI_SHELL_CRC_SCAN && s->scan_return==KUI_SHELL_DISC_TOOLS ? "A Verify saved dump   B Disc tools" :
        s->page==KUI_SHELL_CRC_SCAN ? (s->recovery_operation==KUI_PICK_NEW_COPY?"A Start new copy   B Advanced":s->recovery_operation==KUI_PICK_RESUME_COPY || s->recovery_operation==KUI_PICK_IN_PLACE?
            "A Repair / Resume   B Advanced":s->recovery_operation==KUI_PICK_REREAD?
            "A Reread again   B Advanced":"A Scan again   B Advanced") :
        s->page==KUI_SHELL_VMU_TOOLS ? "A Open / Toggle   B Home   X Reload" :
        s->page==KUI_SHELL_GAMES_VMU_CARD ? (s->games_vmu_disc?
            (s->games_vmu_loading?"B Stop":!s->games_vmu_info.known?"B Back":
             s->games_vmu_info.candidates_sequence?"A Boot   X Set default   Y Always ask   B Back":"A Boot   B Back"):
            s->games_vmu_info.candidates_sequence?"A Use   X Set default   Y Ask   R Card actions   B Back":"A Use card   R Card actions   B Back") :
        s->page==KUI_SHELL_VMU_WIZARD ? (s->vmu_wizard.view_only?
            "UP/DOWN Scroll   LEFT/RIGHT Page   B Card":s->vmu_wizard.stage==KUI_VMU_WIZARD_DETAILS?
            "UP/DOWN File   LEFT/RIGHT Page   B Back":s->vmu_wizard.missing_card_confirmation?
            "A Use imported saves   B Cancel":s->vmu_wizard.stage==KUI_VMU_WIZARD_GROUPS?
            "A Choose game   X Backup only   Y Details   START Review":s->vmu_wizard.stage==KUI_VMU_WIZARD_GROUP_GAME?
            "A Assign game   X Backup only   Y Details   B Questions":s->vmu_wizard.stage==KUI_VMU_WIZARD_SAVES?
            "A Pick   Y Details   L/R Source   START Keep   B Games":s->vmu_wizard.stage==KUI_VMU_WIZARD_GAMES_STAGE?
            (s->vmu_wizard.publication_started?"L/R Card   LEFT/RIGHT Page   START Retry   B Saves":
             s->vmu_wizard.existing_card?"A Select   L/R Card   LEFT/RIGHT Page   START Review   B Saves":
             "A Saves   X Blank   Left/Right Page   START Review   B Back"):
            s->vmu_wizard.stage==KUI_VMU_WIZARD_REVIEW?(s->vmu_wizard.publication_started?
            "A Retry saving these choices   B View games":s->vmu_wizard.automatic?
             (s->vmu_wizard.unresolved_groups?"A Answer questions   X Change matches   B Questions":
              "A Import saves   LEFT/RIGHT Page   X Change matches   B Back"):
             "A Create and assign cards   LEFT/RIGHT Page   B Games"):
            s->vmu_wizard.stage==KUI_VMU_WIZARD_DONE?"A VMU tools   X Start over":
            s->vmu_wizard.publication_started?"Y Card   START View games   X Start over   B Tools":
            "A Import   L/R Slot   Y Card   START Match saves   X Reset   B Tools") :
        s->page==KUI_SHELL_VMU_ACTIONS ? "A Open   B VMU   LEFT/RIGHT Copy target" :
        s->page==KUI_SHELL_VMU_IMAGE ? (s->vmu_image_collection?"UP/DOWN Scroll   B Card   START Page":"UP/DOWN Scroll   B SD backups   START Page") :
        s->page==KUI_SHELL_VMU_COLLECTION ? "A Open   B Back   START Page" :
        s->page==KUI_SHELL_VMU_CARD ? (s->vmu_card_details?"B Card":s->vmu_card_return==KUI_SHELL_GAMES_VMU_CARD?
            "D-pad Select   A Open   Y Details   B Matching cards":"D-pad Select   A Open   Y Details   B Virtual VMUs") :
        s->page==KUI_SHELL_VMU_IMPORT ? (s->confirm_vmu_import?"A Stage SD backup   B SD backups":
            s->vmu_import_staged?"B SD backups":"A Check again   B SD backups") :
        s->page==KUI_SHELL_SALVAGE ? (s->salvage_trial_result?
            (s->salvage_result_return==KUI_SHELL_SALVAGE?"A Recovery   B Recovery":"A Diagnostics   B Diagnostics"):
            "D-pad Select   A Start / Open   B Disc tools") :
        s->page==KUI_SHELL_SALVAGE_OPTIONS ? "UP/DOWN Select   A Change / Open   B Recovery" :
        s->page==KUI_SHELL_SALVAGE_DRIVE ? "D-pad Select   A Run / Open   B Recovery" :
        s->page==KUI_SHELL_SYSTEM_TOOLS ? (s->system_detail_page?"UP/DOWN Scroll   B System tools":
            "D-pad Select   A Open   B Settings") :
        s->page==KUI_SHELL_VMU_RESTORE ? restore_hint(s) :
        s->page==KUI_SHELL_DESTINATION ? "B Parent   START Cancel   LEFT/RIGHT Page" :
        s->page==KUI_SHELL_KEYBOARD ? "A Key   X Backspace   Y Shift   B Cancel" :
        s->page==KUI_SHELL_ADVANCED ? (s->capture_network && s->advanced_selected==KUI_SHELL_RIPPER_TOOL_JOB?
            "D-pad Select   B Ripper":"D-pad Select   A Open   B Ripper") :
        s->page==KUI_SHELL_RIPPER ? (kui_shell_capture_job(s)[0]?"LEFT Automatic job   START Advanced   L/R Songs   B Disc tools":
            "B Disc tools   START Advanced   L/R Songs") :
        s->page==KUI_SHELL_VMU ? (s->vmu.present && s->vmu.count?
            "A Open   B Tools   X Actions   R Backups   LEFT/RIGHT VMU":
            "A Refresh   B Tools   R Backups   LEFT/RIGHT VMU") :
        s->page==KUI_SHELL_GAMES ? (s->games_selected<s->games_listing.count &&
            s->games_listing.entries[s->games_selected].favorite?
            "A Open   B Back   X Unfavorite   Y Tabs   L/R Letter   START Options":
            "A Open   B Back   X Favorite   Y Tabs   L/R Letter   START Options") :
        s->page==KUI_SHELL_GAMES_VARIANTS ? "D-pad Select   A Inspect   B Games" :
        s->page==KUI_SHELL_GAMES_DETAIL ? (kui_shell_games_retail_ready(s)?
            (s->games_from_files?"A Launch   Y Options   B Files":kui_shell_games_variant_label(s)?
                "A Launch   Y Options   B Versions":"A Launch   Y Options   B Games"):
            kui_shell_games_ce_probe_ready(s)?
            (s->games_from_files?"A Launch   Y Options   B Files":kui_shell_games_variant_label(s)?
                "A Launch   Y Options   B Versions":"A Launch   Y Options   B Games"):
            kui_shell_games_image_ready(s)?
            (s->games_from_files?"Y Options   X Inspect   B Files":kui_shell_games_variant_label(s)?
                "Y Options   X Inspect   B Versions":"Y Options   X Inspect   B Games"):
            kui_shell_games_zso_selected(s)?"Y ZSO codec   X Inspect again   B Back":
            s->games_from_files?"X Inspect again   B Files":kui_shell_games_variant_label(s)?
                "X Inspect again   B Versions":"X Inspect again   B Games") :
        s->page==KUI_SHELL_FILES ? (s->files_screenshots?"B Back   START Home   D-pad Rows and pages":
            "B Up   START Home   UP/DOWN Row   LEFT/RIGHT Page") :
        s->page==KUI_SHELL_FILES_ACTIONS ? "D-pad Select   A Choose   B Files" :
        s->page==KUI_SHELL_FILES_SPACE ? (s->space_review?"A Delete   B Cancel   UP/DOWN Row   LEFT/RIGHT Page":
            "B Back   UP/DOWN Row   LEFT/RIGHT Page") :
        s->page==KUI_SHELL_FILES_PICK ? "B Up   START Cancel   UP/DOWN Scroll" :
        s->page==KUI_SHELL_FILES_CONFIRM ? (s->files_game_done?"A or B: back to Games":s->files_saves_asked?"A Keep it   B Cancel":kui_shell_files_ready(s)?(s->files_job.op==KUI_FILES_OP_COPY?
            "A Copy   B Cancel":s->files_job.op==KUI_FILES_OP_MOVE?"A Move   B Cancel":"A Delete   B Cancel"):"B Back") :
        s->page==KUI_SHELL_FILES_INFO || s->page==KUI_SHELL_FILES_VIEW ? "B Files" :
        s->page==KUI_SHELL_FTP ? (v->ftp && v->ftp->power_off ? "B Network" : "A Start again   B Network") :
        s->page==KUI_SHELL_STORAGE_TESTS ? (s->storage_test_show_result?
            (s->storage_test_result.saved && s->storage_test_result.outcome==KUI_STORAGE_TEST_PASSED?
                (s->storage_test_details?"X Summary   Y Baseline   B Back":"X Details   Y Baseline   B Back"):
                (s->storage_test_details?"X Summary   B Back":"X Details   B Back")):
            "D-pad Select/change   A Open   B Diagnostics") :
        s->page==KUI_SHELL_SCI_ASYNC_PROBE ? "A Quick   X 60s stress   Y With screen   R Speed   B Back" :
        s->page==KUI_SHELL_SCI2_CHECK ? "A Run check   B Storage tests" :
        s->page==KUI_SHELL_STORAGE_TEST_HISTORY ? "A View   Y Baseline   X Refresh   B Back" :
        s->page==KUI_SHELL_WIFI ? (s->wifi.found?"A Join   B Network   X Scan   Y Forget   START Update":"X Look again   B Network") :
        s->page==KUI_SHELL_GAMES_MEDIA ? media_controls(s,v->busy) :
        s->page==KUI_SHELL_GAMES_ADVANCED ? (s->games_advanced_selected==KUI_GAMES_OPTION_LAYOUT?
            "LEFT/RIGHT Layout   A Next and open   B Games":s->games_advanced_selected==KUI_GAMES_OPTION_ART_SOURCE?
            "LEFT/RIGHT or A Change source   B Games":"D-pad Select   A Open   B Games") :
        s->page==KUI_SHELL_GAMES_PROBE_CONFIRM ? "A Start test   B Tests" :
        s->page==KUI_SHELL_GAMES_IMAGE_PROBE_CONFIRM ? (kui_shell_games_image_ready(s)?
            "A Start test   B Tests":"B Tests") :
        s->page==KUI_SHELL_GAMES_RETAIL_CONFIRM ? (kui_shell_games_launch_ready(s)?
            "A Launch   X Manual   Y Options   B Details":"B Image details") :
        s->page==KUI_SHELL_GAMES_LAUNCH_OPTIONS ? (kui_shell_games_launch_ready(s)?
            "D-pad Select/change   A Toggle/open   START Launch   B Back":
            "D-pad Select/change   A Toggle/open   B Back") :
        s->page==KUI_SHELL_GAME_PROFILE ? "A Apply recommended   B Advanced options" :
        s->page==KUI_SHELL_GAMES_EXTRA_OPTIONS ? "D-pad Select/change   A Open   B Options" :
        s->page==KUI_SHELL_GAMES_PATCHES ? (s->games_patch_editing?"LEFT/RIGHT Digit   UP/DOWN Change   A Save   B Cancel":"D-pad Select   A Toggle/edit   B Advanced") :
        s->page==KUI_SHELL_GAMES_TESTS ? "D-pad Select   A Open test   B Back" :
        s->page==KUI_SHELL_GAMES_INFO ? "B Advanced" :
        s->page==KUI_SHELL_GAMES_CHECK ? "A Check again   B Advanced" :
        s->page==KUI_SHELL_GAMES_CODEC ? "D-pad Select   A Save and inspect   B Details" :
        s->page==KUI_SHELL_CD_AUDIO ? "B SD music   START Home   R Refresh" :
        s->page==KUI_SHELL_MUSIC ? "B Parent   START Home   L Audio CD   LEFT/RIGHT Page" : "B Home";
    words(p,40,430,608,MUTED,controls,false);
}
/* Each Home app by page, so its row can move without touching this table.
 * All icons are embedded RGB565 assets with separate list-sized artwork. */
struct home_app {enum kui_shell_page page;const char *name,*category,*details[3];unsigned art;};
static const struct home_app home_apps[KUI_SHELL_HOME_APPS]={
    {KUI_SHELL_DISC_TOOLS,"Disc tools","Copy, recover or play",
        {"Copy discs or recover damaged reads.","Resume and verify saved dumps.","Or boot the disc through the BIOS."},KUI_ART_ICON_DISC_RIPPER},
    {KUI_SHELL_VMU_TOOLS,"VMU tools","Save files",
        {"Browse virtual and physical cards.","Import saves and assign game cards.","Back up or restore your saves."},KUI_ART_ICON_VMU_MANAGER},
    {KUI_SHELL_NETWORK,"Network","Connectivity",
        {"Inspect your network adapter,","set up Wi-Fi and test it. Share","the SD card by FTP."},KUI_ART_ICON_NETWORK},
    {KUI_SHELL_SETTINGS,"Settings","System preferences",
        {"Choose video, memory display","and background music.","Save preferences to SD."},KUI_ART_ICON_SETTINGS},
    {KUI_SHELL_DIAGNOSTICS,"Diagnostics","Diagnostics",
        {"Inspect the disc, SD card and RAM.","Run tests and review messages.","Save a diagnostic report."},KUI_ART_ICON_DIAGNOSTICS},
    {KUI_SHELL_MUSIC,"Music Player","Music",
        {"Play WAV or Ogg music from SD.","Listen to audio CD tracks","or keep music in the background."},KUI_ART_ICON_MUSIC_PLAYER},
    {KUI_SHELL_GAMES,"Games","SD game library",
        {"Launch native GD images from SD.","Browse your game library.","V" KUI_VERSION ": compatibility varies."},KUI_ART_ICON_GAMES},
    {KUI_SHELL_FILES,"File Manager","SD card files",
        {"Browse every folder and file on SD.","Open games, music and pictures.","Copy, move, rename or delete."},KUI_ART_ICON_FILE_MANAGER}};
static const struct home_app *home_app(unsigned row) {
    enum kui_shell_page page=kui_shell_home_pages[row<KUI_SHELL_HOME_APPS?row:0];
    for(unsigned i=0;i<KUI_SHELL_HOME_APPS;i++) if(home_apps[i].page==page) return &home_apps[i];
    return &home_apps[0];
}
static void home(struct paint *p, const struct kui_shell *s,const struct kui_shell_view *v) {
    unsigned selected=s->home_selected<KUI_SHELL_HOME_APPS?s->home_selected:0;
    panel(p,32,112,208,296,PANEL);
    for(unsigned i=0;i<KUI_SHELL_HOME_APPS;i++) {
        const struct home_app *app=home_app(i);
        unsigned y=116+i*33;
        if(selected==i) {
            panel(p,32,y,208,26,SELECTED);
            box(p,32,y+4,3,18,PINK);
        }
        art_small_icon(p,44,y+1,app->art);
        words(p,80,y+4,230,selected==i?WHITE:MUTED,app->name,false);
    }
    if(s->system_saved.show_memory && v->memory_valid) {
        char ram[48];snprintf(ram,sizeof(ram),"RAM %lu / %lu KiB",
            (unsigned long)(v->memory_used/1024),(unsigned long)(v->memory_physical/1024));
        words(p,44,391,230,MUTED,ram,false);
    } else {
        char count[24];snprintf(count,sizeof(count),"%u applications",KUI_SHELL_HOME_APPS);
        words(p,44,391,230,MUTED,count,false);
    }
    const struct home_app *chosen=home_app(selected);
    title(p,264,112,chosen->name);
    if(chosen->page==KUI_SHELL_DISC_TOOLS) {
        char inserted[160];
        snprintf(inserted,sizeof(inserted),"Inserted: %s",
            v->inserted_title&&v->inserted_title[0]?v->inserted_title:"No disc detected");
        label(p,264,144,CYAN,inserted);
    } else label(p,264,144,CYAN,chosen->category);
    panel(p,264,172,344,140,PANEL);
    art_icon(p,372,178,chosen->art);
    const char *detail[3]={chosen->details[0],chosen->details[1],chosen->details[2]};
    char outcome[48];
    if(chosen->page==KUI_SHELL_GAMES && s->games_last.name[0]) {
        /* The remembered row, known from boot on. Its title is known only
         * while its own list is loaded; until then show the file name. */
        const struct kui_games_page *l=&s->games_listing;
        const struct kui_games_entry *row=s->games_selected<l->count && s->games_selected<KUI_GAMES_ROWS?
            &l->entries[s->games_selected]:NULL;
        detail[1]="Last highlighted";
        detail[2]=row && row->title[0] && !row->disabled && !l->group[0] &&
            !strcmp(l->root,s->games_last.root) && !strcmp(row->name,s->games_last.name)?row->title:s->games_last.name;
    } else if(chosen->page==KUI_SHELL_DISC_TOOLS && v->outcome!=KUI_SHELL_OUTCOME_NONE) {
        const char *job=v->capture_mode==KUI_CAPTURE_VERIFY?"Verify":v->capture_mode==KUI_CAPTURE_RESUME?"Resume":"Copy";
        const char *state=v->outcome==KUI_SHELL_OUTCOME_COMPLETE?"complete":
            v->outcome==KUI_SHELL_OUTCOME_STOPPED?"stopped":"failed";
        snprintf(outcome,sizeof(outcome),"Last job   %s %s",job,state);
        detail[2]=outcome;
    } else if(chosen->page==KUI_SHELL_NETWORK && v->network.adapter[0]) {
        detail[0]="Last known network";
        detail[1]=v->network.adapter;detail[2]=v->network.link;
    }
    for(unsigned i=0;i<3;i++) words(p,264,326+i*19,605,MUTED,detail[i],false);
    panel(p,264,382,344,28,CYAN);
    label(p,382,388,NAVY,"A  Open app");
}
static void disc_tools(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    if(s->confirm_recent) {
        title(p,40,108,"Verify last local dump");
        label(p,40,146,MUTED,"Saved title");
        words(p,40,170,600,WHITE,s->recent_title[0]?s->recent_title:"Untitled disc",false);
        label(p,40,208,MUTED,"Exact folder");
        path_words(p,40,232,600,CYAN,s->recent_job);
        label(p,40,274,s->recent_verify==KUI_SHELL_OUTCOME_COMPLETE?GREEN:AMBER,
            s->recent_verify==KUI_SHELL_OUTCOME_COMPLETE?"Last verification passed":
            s->recent_verify==KUI_SHELL_OUTCOME_STOPPED?"Last verification stopped":
            s->recent_verify==KUI_SHELL_OUTCOME_FAILED?"Last verification failed":
            "No full readback yet");
        label(p,40,324,WHITE,s->recent_receipt.cd?"Insert the matching single-session CD.":"Insert the matching GD-ROM.");
        label(p,40,352,MUTED,"Checks the card and checkpoint before reading tracks.");
        label(p,40,380,MUTED,"The dump and normal job selection stay unchanged.");
        return;
    }
    title(p,40,108,"Disc tools");
    char inserted[160];snprintf(inserted,sizeof(inserted),"Inserted: %s",
        v->inserted_title&&v->inserted_title[0]?v->inserted_title:"No disc detected");
    label(p,40,140,CYAN,inserted);
    const char *names[]={"Copy a disc","Recover a damaged disc","Verify a saved dump","Play inserted disc","Verify last local dump"};
    const char *details[]={"Make a normal copy, or resume one already started.",
        "Keep readable data and work on damaged sectors.",
        "Check an existing dump saved on the SD card.",
        "Leave K-UI and boot the disc through the console BIOS.",
        s->recent_title[0]?s->recent_title:"Review this session's last completed dump."};
    bool recent=kui_shell_can_verify_recent(s);
    for(unsigned i=0;i<(recent?5u:4u);i++) {
        unsigned y=164+i*(recent?50:58);panel(p,32,y,576,recent?47:52,i==s->disc_tools_selected?SELECTED:PANEL);
        label(p,48,y+7,i==s->disc_tools_selected?WHITE:CYAN,names[i]);
        words(p,48,y+(recent?26:29),600,MUTED,details[i],false);
    }
    if(!recent) label(p,40,396,MUTED,"Choose what you want to do with the disc or saved copy.");
}
static void memory(struct paint *p, unsigned y, const struct kui_shell_view *v) {
    char text[73];
    if(v->memory_valid)
        snprintf(text,sizeof(text),"RAM %lu / %lu KiB   PEAK %lu KiB",
            (unsigned long)(v->memory_used/1024),(unsigned long)(v->memory_physical/1024),
            (unsigned long)(v->memory_peak/1024));
    else snprintf(text,sizeof(text),"RAM snapshot unavailable.");
    label(p,40,y,MUTED,text);
}
struct ripper_stop {const char *title,*hint;};
static struct ripper_stop ripper_stopped(const struct kui_shell_view *v) {
    /* Standalone Verify is read-only, including when it checks an exported file. */
    if(v->capture_mode==KUI_CAPTURE_VERIFY)
        return (struct ripper_stop){"Verification stopped","Dump unchanged. Run Verify again."};
    if(!v->job_dir || !v->job_dir[0])
        return (struct ripper_stop){"Stopped","Stopped before a dump job was opened."};
    if(v->phase==KUI_PREFIX_CHECK)
        return (struct ripper_stop){"Prefix check stopped","Saved job kept. Resume to repeat the check."};
    if(v->phase==KUI_EXPORTING || (v->phase==KUI_VERIFYING && !v->track))
        return (struct ripper_stop){"Export stopped","Raw rip kept. Resume to finish the export."};
    if(v->phase==KUI_VERIFYING)
        return (struct ripper_stop){"Readback stopped","Saved tracks kept. Resume to finish the dump."};
    return (struct ripper_stop){"Stopped - partial dump kept","Stopped safely. The committed partial dump is kept."};
}
static void ripper_panel(struct paint *p,const struct kui_shell_view *v) {
    static const char *phases[]={"Identifying disc","Checking saved prefix",
        "Capturing disc","Verifying saved files","Creating export","Completed"};
    char title_line[160];
    panel(p,32,KUI_RIPPER_PANEL_TOP,576,KUI_RIPPER_PANEL_HEIGHT,PANEL);
    const char *phase=v->saving ? "Saving diagnostic report" :
        v->cancel_requested && v->busy ? "Stopping safely..." :
        v->drive_reset_required && !v->busy ? "Drive stopped - restart required" :
        v->outcome==KUI_SHELL_OUTCOME_STOPPED && !v->busy ? ripper_stopped(v).title :
#if KUI_SCI2_RIPPER
        v->outcome==KUI_SHELL_OUTCOME_FAILED && !v->busy ? "Operation failed - details below" :
#else
        v->outcome==KUI_SHELL_OUTCOME_FAILED && !v->busy ? "Operation failed - see diagnostics" :
#endif
        v->outcome==KUI_SHELL_OUTCOME_COMPLETE && !v->busy ? "Completed" :
        !v->busy && v->outcome==KUI_SHELL_OUTCOME_NONE ? "Ready for a disc" :
        v->phase<sizeof(phases)/sizeof(phases[0]) ? phases[v->phase] : "Working";
    if(v->outcome==KUI_SHELL_OUTCOME_COMPLETE && !v->busy && !v->drive_reset_required &&
       v->disc_title && v->disc_title[0]) {
        snprintf(title_line,sizeof(title_line),"Completed: %.128s",v->disc_title);
        phase=title_line;
    }
    label(p,48,192,(v->outcome==KUI_SHELL_OUTCOME_FAILED||v->drive_reset_required)&&!v->busy?AMBER:CYAN,phase);
    char line[112];
    snprintf(line,sizeof(line),"TRACK %u / %u   TOTAL RETRIES %u",v->track,v->tracks,v->retries);
    label(p,48,214,WHITE,line);
    if(!v->busy && v->outcome==KUI_SHELL_OUTCOME_COMPLETE) {
        if(v->rip_avg_kib) {
            snprintf(line,sizeof(line),"Rip avg %u KiB/s",v->rip_avg_kib);
            label(p,392,214,CYAN,line);
        }
        if(v->verify_avg_kib) {
            snprintf(line,sizeof(line),"Verify avg %u KiB/s",v->verify_avg_kib);
            label(p,392,280,CYAN,line);
        }
    } else if(v->busy && !v->saving) {
        snprintf(line,sizeof(line),"%u KiB/s",v->rate_kib);
        label(p,440,214,WHITE,line);
    }
    box(p,48,238,544,12,EDGE);
    /* Clamp malformed snapshots without overflowing done*width. Progress values
     * are bytes, and whole-MiB scaling is too coarse for small audio tracks. */
    unsigned width=0;
    if(v->total) width=v->done>=v->total?544u:
        (unsigned)((double)v->done/(double)v->total*544.0);
    if(width) box(p,48,238,width,12,CYAN);
    unsigned percent=kui_shell_progress_tenths(v->done,v->total);
    snprintf(line,sizeof(line),"%u.%u%%   %lu / %lu MiB   SAVED %lu MiB",percent/10,percent%10,
        (unsigned long)(v->done/1048576),(unsigned long)(v->total/1048576),
        (unsigned long)(v->committed/1048576));
    label(p,48,258,WHITE,line);
    snprintf(line,sizeof(line),"ELAPSED %lu:%02lu",
        (unsigned long)(v->elapsed_ms/60000),
        (unsigned long)(v->elapsed_ms/1000%60));
    label(p,48,280,MUTED,line);
    if(v->busy && !v->saving && v->phase>=1 && v->phase<=4) {
        uint64_t eta;
        if(kui_shell_phase_eta(v,&eta)) {
            if(eta>=360000) snprintf(line,sizeof(line),"PHASE ETA >99h");
            else if(eta>=3600) snprintf(line,sizeof(line),"PHASE ETA %lu:%02lu:%02lu",
                (unsigned long)(eta/3600),(unsigned long)(eta/60%60),(unsigned long)(eta%60));
            else snprintf(line,sizeof(line),"PHASE ETA %lu:%02lu",
                (unsigned long)(eta/60),(unsigned long)(eta%60));
        } else snprintf(line,sizeof(line),"PHASE ETA %s",v->progress_age_ms>3000 ||
            v->cancel_requested?"waiting":"calculating");
        label(p,336,280,MUTED,line);
    }
}
#if KUI_SCI2_RIPPER
void kui_shell_redraw_ripper_panel(uint16_t *frame,const struct kui_shell_view *v) {
    struct paint p={.fb=frame};
    paint_palette(&p,v);
    ripper_panel(&p,v);
}
#endif
static void ripper(struct paint *p, const struct kui_shell *s,
        const struct kui_shell_view *v) {
    title(p,40,108,"Disc Ripper");
    char title_line[160];
    snprintf(title_line,sizeof(title_line),"%s: %s",v->busy?"Disc":"Inserted",
        v->busy?(v->disc_title&&v->disc_title[0]?v->disc_title:
            v->inserted_title&&v->inserted_title[0]?v->inserted_title:"Identifying..."):
        (v->inserted_title&&v->inserted_title[0]?v->inserted_title:"No disc detected"));
    label(p,40,136,CYAN,title_line);
    char destination[160];
    if(v->verifying_recent) {
        label(p,40,158,MUTED,"Verifying folder:");path_words(p,200,158,608,CYAN,s->recent_job);
    } else if(kui_shell_capture_job(s)[0]) {
        label(p,40,158,MUTED,"Resume/Verify job:");path_words(p,200,158,608,CYAN,s->capture_job);
    } else {
        snprintf(destination,sizeof(destination),"Destination: %s%s",s->capture_network?"PC ":"",s->destination);
        label(p,40,158,MUTED,destination);
    }
    ripper_panel(p,v);
    char line[112];
    if(v->retry_attempt) {
        snprintf(line,sizeof(line),"Read retry %u/%u at FAD %lu",v->retry_attempt,v->retry_limit,(unsigned long)v->retry_fad);
        label(p,40,312,AMBER,line);
    } else if(v->busy && v->retry_fad && !v->drive_reset_required) {
        snprintf(line,sizeof(line),"Drive is working on a hard spot at FAD %lu",(unsigned long)v->retry_fad);
        label(p,40,312,AMBER,line);
    } else label(p,40,312,v->drive_reset_required||v->dma_degraded?AMBER:v->busy?MUTED:WHITE,
        v->drive_reset_required?"Restart the console before another disc operation.":
        v->dma_degraded?"Drive errors: PIO active. Reboot to restore DMA.":
        kui_shell_capture_job(s)[0]?"A New dump   X Resume selected   Y Verify selected":
        "A New dump   X Resume latest   Y Verify latest");
    if(!v->busy && v->outcome==KUI_SHELL_OUTCOME_COMPLETE) {
        uint16_t color=MUTED;
        const char *result="Reference not checked";
        if(v->reference_checked) switch(v->reference.result) {
        case KUI_KNOWN_FULL_MATCH: color=GREEN; result="FULL TRACK MATCH"; break;
        case KUI_KNOWN_DATA_MATCH: color=AMBER; result="Data tracks match; audio not confirmed"; break;
        case KUI_KNOWN_IDENTIFIED: color=AMBER; result="Listed data matches; incomplete reference"; break;
        case KUI_KNOWN_PARTIAL: color=AMBER; result="Partial match; not a full reference match"; break;
        case KUI_KNOWN_NO_DATABASE: result="No reference database on SD"; break;
        case KUI_KNOWN_NO_MATCH: result="No reference match; inconclusive"; break;
        case KUI_KNOWN_CANCELLED: result="Reference check cancelled"; break;
        case KUI_KNOWN_ERROR: result="Reference check unavailable"; break;
        default: break;
        }
        panel(p,32,336,576,28,PANEL); box(p,32,341,3,18,color);
        char badge[128]; snprintf(badge,sizeof(badge),"STREAM CRC: %s",result);
        label(p,44,342,color,badge);
        label(p,40,368,v->saved_verified?CYAN:MUTED,v->saved_verified?
            (v->verify_sd_recovered?"Saved bytes verified after one SD read retry.":
             "Saved bytes reread and verified."):"Saved bytes not fully reread. Verify later if needed.");
    } else if(!v->busy && v->outcome==KUI_SHELL_OUTCOME_NONE) {
        label(p,40,342,MUTED,v->message && v->message[0]?v->message:s->capture_network?
            "PC Resume and Verify use Automatic.":kui_shell_capture_job(s)[0]?
            "Resume/Verify: selected job. LEFT restores Automatic latest.":"Resume/Verify: Automatic latest matching job.");
        char folder[160];snprintf(folder,sizeof(folder),"New folder label: %s",
            s->capture_folder_label[0]?s->capture_folder_label:"Auto (disc title)");
        label(p,40,368,MUTED,folder);
    } else {
        label(p,40,342,MUTED,v->message && v->message[0]?v->message:
            !v->busy && v->outcome==KUI_SHELL_OUTCOME_STOPPED?ripper_stopped(v).hint:
            "A new dump always uses a separate folder.");
        if(v->gdi_name && v->gdi_name[0]) label(p,40,368,MUTED,v->gdi_name);
        else if(v->job_dir && v->job_dir[0]) label(p,40,368,MUTED,v->job_dir);
    }
    memory(p,392,v);
}
static void destination(struct paint *p,const struct kui_shell *s,
        const struct kui_shell_view *v) {
    /* Y acts on the open folder. Only the saved-job picker uses the highlighted row. */
    const struct kui_shell_picker_info *mode=&kui_shell_pickers[
        (unsigned)s->recovery_operation<KUI_PICK_COUNT?s->recovery_operation:KUI_PICK_SCAN];
    title(p,40,108,s->browse_for_capture_job?"Choose saved job":s->browse_for_scan?mode->title:"Choose destination");
    if(s->browse_for_scan) path_words(p,40,138,478,CYAN,s->browse_path);
    else words(p,40,138,478,CYAN,s->browse_path,false);
    char page[32]; snprintf(page,sizeof(page),"PAGE %u%s",s->browser_page+1,
        s->listing.has_more?" +":"");
    label(p,492,138,MUTED,page);
    panel(p,32,166,576,204,PANEL);
    unsigned count=s->listing.count<KUI_DEST_PAGE_SIZE?s->listing.count:KUI_DEST_PAGE_SIZE;
    if(!count) label(p,48,188,MUTED,v->busy?"Loading folders...":
        s->browse_for_capture_job?"No subfolders. X selects this saved-job folder.":
        s->browse_for_scan?"No subfolders. Y uses this folder.":
        "No subfolders. Y selects the current folder.");
    for(unsigned i=0;i<count;i++) {
        const struct kui_destination_entry *entry=&s->listing.entries[i];
        unsigned y=174+i*23;
        if(i==s->browser_selected) {
            panel(p,40,y,560,23,SELECTED);
            box(p,40,y+4,3,15,PINK);
        }
        uint16_t color=(s->browse_for_capture_job?!entry->job_selectable:entry->disabled)?AMBER:i==s->browser_selected?WHITE:MUTED;
        if(s->browse_for_capture_job) path_words(p,52,y+2,608,color,entry->name);
        else label(p,52,y+2,color,entry->name);
    }
    label(p,40,376,v->busy?MUTED:WHITE,s->browse_for_capture_job?
        "A Open   Y Select highlighted job   X Select this folder":s->browse_for_scan?
        mode->controls:"A Open folder   Y Use folder   X Type path");
    label(p,40,396,s->destination_notice[0]?AMBER:MUTED,
        s->destination_notice[0]?s->destination_notice:
        s->browse_for_capture_job?"Resume/Verify only; disc and checkpoint checks still apply.":
        s->browse_for_scan?mode->detail:
        "The selected destination is saved to SD.");
}
static void keyboard(struct paint *p,const struct kui_shell *s) {
    bool naming=s->files_keyboard,wifi=s->wifi_keyboard;
    char heading[80];
    if(wifi && s->wifi_typing_name) snprintf(heading,sizeof(heading),"Wi-Fi network name");
    else if(wifi) snprintf(heading,sizeof(heading),"Password for %.32s",s->wifi_request.ssid);
    title(p,40,108,s->vmu_name_keyboard?"Name this virtual VMU":s->capture_label_keyboard?"New dump folder label":s->storage_test_keyboard?"Card nickname":s->games_keyboard==1u?"Search game titles":s->games_keyboard==2u?"Game display name":s->games_keyboard==3u?"Cover image path":wifi?heading:!naming?"Type destination":s->files_job.op==KUI_FILES_OP_RENAME?"Rename":"New folder");
    label(p,40,136,MUTED,s->games_keyboard?"START or DONE applies this draft. Empty clears it.":s->vmu_name_keyboard?"START or DONE saves its display name.":s->capture_label_keyboard?"START or DONE applies it. Empty uses Auto (disc title).":s->storage_test_keyboard?"Label for test reports; START or DONE applies it.":wifi?(s->wifi_typing_name?"As the router shows it; START or DONE goes on to its password.":
        "START or DONE joins; the board keeps the network for next time."):naming?
        "Name on the SD card; START or DONE applies it.":
        "Folder path on SD; START or DONE saves your choice.");
    panel(p,32,160,576,32,PANEL);
    char input[sizeof(s->keyboard)+8];
    const char *start=fitting_end(s->keyboard,510u);
    snprintf(input,sizeof(input),"%s%s_",start!=s->keyboard?"...":"",start);
    label(p,44,167,WHITE,input);
    for(unsigned key=0;key<KUI_SHELL_KEY_COUNT;key++) {
        unsigned x,y,w;
        if(key<40) { x=40+(key%10)*56; y=204+(key/10)*34; w=52; }
        else { x=40+(key-40)*188; y=340; w=180; }
        bool selected=s->keyboard_selected==key;
        panel(p,x,y,w,28,selected?SELECTED:PANEL);
        const char *name=kui_shell_key_label(key,s->keyboard_layer);
        unsigned width=kui_shell_font_width(name,false);
        words(p,x+(w-width)/2,y+5,x+w-4,selected?WHITE:MUTED,name,false);
        if(selected) box(p,x+6,y+25,w-12,2,PINK);
    }
    label(p,40,378,CYAN,s->keyboard_layer==KUI_SHELL_KEYS_UPPER?"Y Shift: UPPERCASE":
        s->keyboard_layer==KUI_SHELL_KEYS_SYMBOLS?"Y Shift: symbols":"Y Shift: lowercase");
    label(p,40,398,s->destination_notice[0]?AMBER:MUTED,
        s->destination_notice[0]?s->destination_notice:s->vmu_name_keyboard?"Up to 48 characters. Saves and game assignments stay intact.":s->capture_label_keyboard?"New folders only; disc identity and saved job names stay unchanged.":s->storage_test_keyboard?"Up to 23 characters, e.g. Samsung 128GB. Optional.":wifi?(s->wifi_typing_name?
        "Leave the password empty on the next screen for an open network.":
        "Letters, digits and symbols (Y); 8 to 63 characters."):naming?
        "A name cannot contain / or end with a space or dot.":
        "Example: /Games   New folders are created when used.");
}
static void advanced(struct paint *p,const struct kui_shell *s) {
    static const char *names[]={"Verify saved files","Resume interrupted dump","Capture settings",
        "Quick resume (sizes only)","Destination folder","Advanced CRC scan","Damaged disc salvage",
        "Saved job for Resume/Verify","New dump folder label","Repair / resume a separate copy",
        "Suspect-sector reread evidence","Rip destination: local / PC","Single-session CD source",
        "Repair / resume in place","Start a new repair copy"};
    static const char *details[KUI_SHELL_RIPPER_TOOL_COUNT][3]={
        {"Reread saved tracks and check their recorded hashes.",
         "This checks the card; the stream CRC badge compares",
         "captured tracks with an independent reference."},
        {"Resume the latest job matching the inserted disc.",
         "Checks the checkpoint before capture continues.",
         "Read failures use the reader's bounded retries."},
        {"Choose CRC32 or SHA-256 and optional full readback.",
         "New dumps use your saved choices.",
         "Existing jobs keep their recorded hash mode."},
        {"Check saved file sizes, then continue the dump.",
         "Raw jobs can skip hashes of previously saved bytes.",
         "Direct 2048 and repaired jobs retain full verification."},
        {"Browse folders on SD or enter a destination path.",
         "A new dump uses a game-named folder there.",
         "Existing dumps are kept; new names get a number."},
        {"Scan a saved dump: track hashes and Mode1 sector checks.",
         "Writes a report. No disc reads or track modifications.",
         "Audio needs recorded hashes to be verified."},
        {"Read damaged media into a separate salvage job.",
         "Skips bad sectors and records their missing addresses.",
         "Automatically retries holes after collecting good data."},
        {"Choose an exact saved job instead of the latest match.",
         "Resume and Verify check it against the inserted disc.",
         "LEFT on Disc Ripper restores Automatic latest."},
        {"Choose the folder label for new dumps only.",
         "Auto uses the disc title; existing jobs keep their names.",
         "The label stays in memory until this launcher restarts."},
        {"Choose a raw saved dump and insert its matching disc.",
         "Repair supported bad sectors; continue a matching copy.",
         "Originals stay intact; stopped work resumes next time."},
        {"Reopen suspect saved sectors and compare repeat reads.",
         "Save byte differences and raw samples for diagnosis.",
         "No optical reads; original dump files stay intact."},
        {"A switches between local storage and a PC volume.",
         "PC needs /KUI/network-rip.cfg and the receiver tool.",
         "Resume and Verify use the same selected destination."},
        {"Enable only for a known single-session CD or audio CD.",
         "Captures firmware TOC INDEX01 intervals as BIN/CUE.",
         "Session count, INDEX00 and subchannels are not measured."},
        {"Repair the selected dump without copying every track.",
         "Retains original sectors and checked repair candidates.",
         "Matching disc required; confirm before changing files."},
        {"Create a separate repair transaction from this source.",
         "Use after the source changes or for a fresh attempt.",
         "Keeps previous repair jobs; later use Resume copy."}};
    unsigned selected=s->advanced_selected<KUI_SHELL_RIPPER_TOOL_COUNT?s->advanced_selected:0;
    title(p,40,108,"Advanced disc tools");
    label(p,40,138,MUTED,"Choose an operation for your disc or saved dump.");
    char position[16];snprintf(position,sizeof(position),"%u/%u",selected+1u,KUI_SHELL_RIPPER_TOOL_COUNT);
    label(p,552,138,CYAN,position);
    unsigned first=selected>=8u?selected-7u:0u;
    for(unsigned i=first;i<KUI_SHELL_RIPPER_TOOL_COUNT && i<first+8u;i++) {
        unsigned y=156+(i-first)*22;
        panel(p,32,y,576,20,selected==i?SELECTED:PANEL);
        if(selected==i) box(p,32,y+3,3,14,PINK);
        label(p,48,y+2,selected==i?WHITE:MUTED,names[i]);
    }
    list_scrollbar(p,600,156,174,first,8,KUI_SHELL_RIPPER_TOOL_COUNT);
    if(s->capture_network && selected==KUI_SHELL_RIPPER_TOOL_JOB) {
        label(p,40,336,AMBER,"PC Resume and Verify use Automatic.");
        label(p,40,354,MUTED,"Switch to local storage to select a saved job.");
        path_words(p,40,393,608,CYAN,s->destination);
        return;
    }
    for(unsigned i=0;i<3;i++) label(p,40,336+i*18,MUTED,details[selected][i]);
    if(selected==KUI_SHELL_RIPPER_TOOL_JOB) {
        panel(p,32,389,576,22,PANEL);
        path_words(p,40,393,608,CYAN,kui_shell_capture_job(s)[0]?s->capture_job:"Automatic latest matching job");
    } else if(selected==KUI_SHELL_RIPPER_TOOL_LABEL) {
        panel(p,32,389,576,22,PANEL);
        label(p,40,393,CYAN,s->capture_folder_label[0]?s->capture_folder_label:"Auto (disc title)");
    } else if(selected==KUI_SHELL_RIPPER_TOOL_NETWORK) {
        label(p,40,393,CYAN,s->capture_network?"Selected: PC volume":"Selected: local storage");
    } else if(selected==KUI_SHELL_RIPPER_TOOL_CD_SOURCE) {
        label(p,40,393,CYAN,s->capture_cd_toc?"CD capture/recovery: enabled (single session)":"CD source: disabled");
    }
}
static void ripper_settings(struct paint *p, const struct kui_shell *s,
        const struct kui_shell_view *v) {
    title(p,40,108,"Ripper settings");
    label(p,40,134,MUTED,"UP/DOWN Choose   LEFT/RIGHT Change");
    const char *names[]={"Capture hashes","Read back saved files","Output format","Read retries","Strict sector checks"};
    char retries[16];snprintf(retries,sizeof(retries),"%u",s->draft.retry_limit?s->draft.retry_limit:10u);
    const char *values[]={s->draft.crc_only?"CRC32":"CRC32 + SHA-256",
        s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI_DIRECT_2048?"ON (cooked required)":
        s->draft.capture_format>=KUI_CAPTURE_FORMAT_CSO?"ON (export required)":
        !s->draft.crc_only?"ON (SHA required)":s->draft.end_readback?"ON":"OFF",
        kui_capture_format_name(s->draft.capture_format),retries,s->draft.strict_sectors?"ON":"OFF"};
    for(unsigned i=0;i<5;i++) {
        unsigned y=164+i*30;
        panel(p,32,y,576,27,i==s->setting_selected?SELECTED:PANEL);
        box(p,32,y,4,27,i==s->setting_selected?CYAN:EDGE);
        label(p,48,y+6,WHITE,names[i]);
        label(p,416,y+6,i==s->setting_selected?CYAN:MUTED,values[i]);
    }
    const char *first,*second;
    if(s->setting_selected==0) {
        first="CRC32 is the faster capture option.";
        second="SHA-256 jobs always get a full readback.";
    } else if(s->setting_selected==1) {
        first=s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI_DIRECT_2048?
            "Direct 2048 jobs always check every saved byte.":s->draft.capture_format>=KUI_CAPTURE_FORMAT_CSO?
            "Compressed exports require a full raw readback.":"Full readback checks every saved byte; it takes time.";
        second=s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI_DIRECT_2048?
            "Payload hashes cannot match raw-track catalogues.":s->draft.capture_format>=KUI_CAPTURE_FORMAT_CSO?
            "Raw files are verified before the export starts.":"With it off, use Verify later or check on a PC.";
    } else if(s->setting_selected==3) {
        first="Additional attempts after an unreadable sector.";
        second="Choose 1, 5, 10, 20 or 50; default is 10.";
    } else if(s->setting_selected==4) {
        first="Check Mode1 address, EDC and P/Q during capture.";
        second="Strict mode refuses unsupported sector layouts.";
    } else if(s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI_DIRECT_2048) {
        first="Save data as 2048-byte sectors while reading the disc.";
        second="Keeps raw audio; no full raw data tracks are stored.";
    } else if(s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI_2048) {
        first="Create verified 2048-byte data tracks and a GDI.";
        second="Original raw data and audio tracks are retained.";
    } else {
        first=s->draft.capture_format>=KUI_CAPTURE_FORMAT_CSO?"Verify raw rip, then create the compressed export.":
            "Both keep raw tracks; only the descriptor changes.";
        second=s->draft.capture_format==KUI_CAPTURE_FORMAT_CHD?"CHD includes captured data and audio tracks.":
            s->draft.capture_format>=KUI_CAPTURE_FORMAT_CSO?"CSO/ZSO store data; raw audio tracks are kept.":
            "Resume keeps the format chosen for that job.";
    }
    label(p,40,330,MUTED,first); label(p,40,350,MUTED,second);
    bool dirty=kui_shell_settings_dirty(s);
    const char *notice=v->settings_notice && v->settings_notice[0]?v->settings_notice:NULL;
    label(p,40,376,dirty?AMBER:CYAN,dirty?
        "Unsaved changes. A saves; B discards.":notice?notice:"Ready to edit. A saves to SD.");
    label(p,40,396,MUTED,dirty && notice?notice:
        "New dumps use these choices. Resume keeps job hash mode.");
}
static void system_feedback_lines(struct paint *p,const struct kui_shell *s,
        const struct kui_shell_view *v,const char *detail) {
    bool dirty=kui_shell_system_dirty(s);
    bool failed=v->system_feedback==KUI_SYSTEM_SAVE_FAILED || v->system_feedback==KUI_SYSTEM_LOAD_FAILED;
    /* Only a previous success goes stale when the user starts editing again. */
    bool show=v->settings_notice && v->settings_notice[0] && !(dirty && v->system_feedback==KUI_SYSTEM_CONFIRMED);
    if(v->system_feedback==KUI_SYSTEM_SAVE_FAILED)
        detail=s->page==KUI_SHELL_CONTROLS?"Draft kept. A retries saving. B returns to Settings.":
            "Draft kept. A retries on a preference row. B discards.";
    if(dirty)label(p,512,112,AMBER,"Edited");
    label(p,40,366,MUTED,detail);
    label(p,40,390,failed || (dirty && !show)?AMBER:CYAN,show?v->settings_notice:
        dirty?"Unsaved changes":"No unsaved changes");
}
static void system_settings(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    /* Keep the existing navigation order. Repeat the group heading when
     * scrolling its first row off screen, or when a group resumes. */
    enum {DISPLAY,SOUND,STARTUP,CONTROLS,SYSTEM};
    static const char *const groups[]={"Display","Sound","Startup","Controls","System"};
    static const uint8_t group[KUI_SHELL_SYSTEM_ROWS]={
        DISPLAY,DISPLAY,SOUND,SOUND,STARTUP,STARTUP,SYSTEM,SYSTEM,
        DISPLAY,SYSTEM,SOUND,CONTROLS,SYSTEM,DISPLAY
    };
    title(p,40,108,"System settings");
    label(p,40,136,MUTED,system_opens(s->system_selected)?"UP/DOWN Choose":"UP/DOWN Choose   LEFT/RIGHT Change");
    const char *names[]={"Video mode","Home memory display","Background music","Music volume",
        "Startup chime","Start in","Console clock","Restore defaults","Safe area","System tools","Menu sounds","Repeat and deadzone","Updates","Appearance"};
    char volume[16];snprintf(volume,sizeof(volume),"%u%%",s->system_draft.music_volume);
    const char *values[]={kui_system_video_name(s->system_draft.video_mode),
        s->system_draft.show_memory?"ON":"OFF",s->system_draft.music_enabled?"ON":"OFF",volume,
        s->system_draft.startup_chime?"ON":"OFF",kui_system_startup_name(s->system_draft.startup_app),
        "A Edit local time","A Review",s->system_draft.screen_inset==2?"32 px sides":
        s->system_draft.screen_inset==1?"16 px sides":"Full width","A Open",s->system_draft.menu_sounds?"ON":"OFF","A Open","A Open","Themes and music"};
    char position[16];
    snprintf(position,sizeof(position),"%u/%u",s->system_selected+1u,KUI_SHELL_SYSTEM_ROWS);
    label(p,552,136,CYAN,position);
    unsigned first=s->system_selected>=8u?s->system_selected-7u:0u;
    for(unsigned i=first;i<first+8 && i<KUI_SHELL_SYSTEM_ROWS;i++) {
        unsigned y=158+(i-first)*25;
        panel(p,32,y,576,23,i==s->system_selected?SELECTED:PANEL);
        if(i==s->system_selected) box(p,32,y+3,3,17,PINK);
        if(i==first || group[i]!=group[i-1])
            words(p,48,y+3,142,i==s->system_selected?SELECTION_TEXT:CYAN,groups[group[i]],false);
        words(p,154,y+3,394,i==s->system_selected?SELECTION_TEXT:WHITE,names[i],false);
        words(p,400,y+3,596,i==s->system_selected?SELECTION_TEXT:MUTED,values[i],false);
    }
    list_scrollbar(p,600,158,198,first,8,KUI_SHELL_SYSTEM_ROWS);
    const char *detail=s->system_selected==0?"640x480 output. VGA follows the connected cable.":
        s->system_selected==1?"Ripper RAM and peak usage are always displayed.":
        s->system_selected<=3?"X Next song. Music continues when you leave this page.":
        s->system_selected==4?"Play the short K-UI sound when the next session starts.":
        s->system_selected==5?"Open this app after the splash; no operation starts.":
        s->system_selected==6?"Read or set the console's local date and time.":
        s->system_selected==7?"Resets the draft. Save to apply; B keeps your saved settings.":
        s->system_selected==8?"Inset the display for TVs that crop the picture at its sides.":
        s->system_selected==9?"Inspect hardware, save verified backups, or restart K-UI.":
        s->system_selected==10?"Play a short sound for menu movement and selection.":
        s->system_selected==11?"Adjust menu repeat speed and the analog stick deadzone.":
        s->system_selected==12?"Check offline release packages, install or restore a version.":
        "Choose a theme, images, colors and a menu soundtrack.";
    system_feedback_lines(p,s,v,detail);
}
static const char *theme_name(const struct kui_shell *s,const char *id) {
    if(!id[0])return "Follow theme";
    if(!strcmp(id,"none"))return "None";
    if(!strcmp(id,"default"))return "K-UI Original";
    if(s->theme_catalog)for(unsigned i=0;i<s->theme_catalog->count && i<KUI_THEME_CATALOG_MAX;i++)
        if(!strcmp(s->theme_catalog->themes[i].id,id))return s->theme_catalog->themes[i].name;
    return id;
}
static const char *collection_name(unsigned value) {
    return value==1u?"Classic":value==2u?"All":"NeXT";
}
static const char *playback_name(unsigned value) {
    return value==1u?"Shuffle":value==2u?"Repeat one":"Sequential";
}
static void appearance_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Appearance");
    bool audio=s->theme_selected==KUI_APPEAR_SOUNDTRACK || s->theme_selected==KUI_APPEAR_PLAYBACK;
    label(p,40,133,MUTED,s->theme_selected<4u || audio?"UP/DOWN Select   LEFT/RIGHT Cycle":"UP/DOWN Select");
    const char *names[]={"Theme","Splash","Banner","Background","Colors","Soundtrack","Playback",
        "Preview","Apply","Restore defaults"};
    const char *values[]={theme_name(s,s->theme_draft.theme_id),theme_name(s,s->theme_draft.splash_id),
        theme_name(s,s->theme_draft.header_id),theme_name(s,s->theme_draft.background_id),
        s->theme_draft.override_mask?"Custom colors":"Theme palette",
        collection_name(s->theme_draft.music_collection),playback_name(s->theme_draft.music_mode),
        "Try visuals","Save to SD","Reset draft"};
    _Static_assert(sizeof(names)/sizeof(*names)==KUI_APPEAR_ROWS &&
                   sizeof(values)/sizeof(*values)==KUI_APPEAR_ROWS,"Appearance rows");
    for(unsigned i=0;i<KUI_APPEAR_ROWS;i++) {
        unsigned y=154+i*21;bool selected=i==s->theme_selected;
        panel(p,32,y,576,20,selected?SELECTED:PANEL);
        if(selected)box(p,32,y+2,3,16,PINK);
        words(p,48,y+1,276,selected?SELECTION_TEXT:WHITE,names[i],false);
        words(p,284,y+1,596,selected?SELECTION_TEXT:MUTED,values[i],false);
    }
    const char *notice=s->theme_notice[0]?s->theme_notice:s->theme_preview_active?
        (s->theme_preview_stale?"Draft changed. Preview again to see the new choices.":"Preview active. Apply saves your changes."):
        kui_shell_theme_dirty(s)?"Unsaved changes. START saves to SD.":"Saved appearance. All choices are reversible.";
    label(p,40,366,s->theme_failed?AMBER:s->theme_loading?CYAN:MUTED,notice);
    label(p,40,390,MUTED,s->theme_selected==0?"Choosing a theme resets image overrides and custom colors.":
        s->theme_selected==2?"Choose the banner across the top of menus. Y previews it.":
        s->theme_selected<4?"Follow theme, K-UI Original, None, or an installed theme.":
        s->theme_selected==KUI_APPEAR_SOUNDTRACK?"NeXT has 8 songs. Classic has 6. All plays both sets.":
        s->theme_selected==KUI_APPEAR_PLAYBACK?"Apply to change playback. Y previews visuals only.":
        s->theme_catalog && s->theme_catalog->truncated?"Theme list is full. Remove unused folders, then X Rescan.":
        "Themes live in /KUI/themes. X rescans the card.");
}
static void theme_picker_preview(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const bool banner=s->theme_selected==2u,background=s->theme_selected==3u;
    const unsigned width=KUI_THEME_THUMB_WIDTH;
    const struct kui_theme_image *image=v->theme_picker_image;
    enum kui_theme_asset_status status=v->theme_picker_status;
    unsigned height=banner?KUI_THEME_THUMB_HEADER_HEIGHT:KUI_THEME_THUMB_HEIGHT;
    /* Wide logo packs reserve half the console header for the HUD. The
     * asset loader can supply their left artwork region at native size. */
    if(banner && (status==KUI_THEME_ASSET_DEFAULT ||
       (status==KUI_THEME_ASSET_READY && image && image->height==KUI_THEME_THUMB_BRANDED_HEIGHT)))
        height=KUI_THEME_THUMB_BRANDED_HEIGHT;
    const unsigned x=284u,y=158u+(KUI_THEME_THUMB_HEIGHT-height)/2u;
    panel(p,x-4u,154u,width+8u,KUI_THEME_THUMB_HEIGHT+8u,PANEL);
    if(status==KUI_THEME_ASSET_READY && image && image->pixels &&
       image->width==width && image->height==height) {
        for(unsigned row=0;row<height;row++)
            memcpy(p->fb+(y+row)*640+x,image->pixels+row*width,width*sizeof(*image->pixels));
        return;
    }
    if((background && (status==KUI_THEME_ASSET_DISABLED || status==KUI_THEME_ASSET_DEFAULT)) ||
       (banner && status==KUI_THEME_ASSET_DEFAULT)) {
        struct kui_theme_palette palette;
        kui_shell_theme_draft_palette(s,&palette);
        box(p,x-1,y-1,width+2,height+2,EDGE);
        uint16_t fill=kui_theme_rgb565(palette.colors[KUI_THEME_BACKGROUND]);
        box(p,x,y,width,height,fill);
        if(banner)
            original_brand(p,x+(width-KUI_ART_BRAND_WIDTH)/2u,y+(height-KUI_ART_BRAND_HEIGHT)/2u);
        return;
    }
    const char *message=status==KUI_THEME_ASSET_CANCELLED?"Loading preview...":
        status==KUI_THEME_ASSET_DISABLED?(banner?"No banner":background?"No background image":"No splash"):
        "Preview unavailable";
    centred(p,x,269,width,status==KUI_THEME_ASSET_FAILED?AMBER:MUTED,message);
}
static void theme_picker_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    static const char *const titles[]={"Choose a theme","Choose a splash","Choose a banner","Choose a background"};
    unsigned row=s->theme_selected<4u?s->theme_selected:0u;
    const char *current=row==0u?s->theme_draft.theme_id:row==1u?s->theme_draft.splash_id:
        row==2u?s->theme_draft.header_id:s->theme_draft.background_id;
    unsigned count=kui_shell_theme_choice_count(s);
    title(p,40,108,titles[row]);
    char position[32];snprintf(position,sizeof(position),"%u of %u",count?s->theme_picker_index+1u:0u,count);
    label(p,40,136,MUTED,position);
    const char *preview_label="Preview";
    if(row==3u && v->theme_picker_status==KUI_THEME_ASSET_DEFAULT)preview_label="Uses menu background color";
    if(row==3u && v->theme_picker_status==KUI_THEME_ASSET_DISABLED)preview_label="No background image";
    label(p,284,136,MUTED,preview_label);
    panel(p,32,154,236,248,PANEL);
    for(unsigned i=0;i<KUI_THEME_PICKER_ROWS && s->theme_picker_first+i<count;i++) {
        unsigned index=s->theme_picker_first+i,y=154+i*31;
        const char *id=kui_shell_theme_choice_id(s,index);
        if(!id)continue;
        bool focused=index==s->theme_picker_index,chosen=!strcmp(id,current);
        if(focused) {
            panel(p,32,y,226,29,SELECTED);
            box(p,32,y+4,3,21,PINK);
        }
        if(chosen) {
            uint16_t ink=focused?SELECTION_TEXT:CYAN;
            for(unsigned j=0;j<4;j++)box(p,40+j,y+13+j,2,3,ink);
            for(unsigned j=0;j<7;j++)box(p,44+j,y+16-j,2,3,ink);
        }
        words(p,56,y+5,255,focused?SELECTION_TEXT:WHITE,theme_name(s,id),false);
    }
    list_scrollbar(p,262,154,248,s->theme_picker_first,KUI_THEME_PICKER_ROWS,count);
    theme_picker_preview(p,s,v);
}
static void theme_colors_page(struct paint *p,const struct kui_shell *s) {
    static const char *presets[]={"Theme","Neon","Ember","Mono","Custom"};
    struct kui_theme_palette palette;kui_shell_theme_draft_palette(s,&palette);
    unsigned role=s->theme_color_role<KUI_THEME_COLOR_COUNT?s->theme_color_role:0u;
    uint32_t rgb=palette.colors[role];
    title(p,40,108,"Appearance / colors");label(p,40,136,MUTED,"UP/DOWN Choose   LEFT/RIGHT Change");
    const char *names[]={"Preset","Color","Red","Green","Blue"};
    char red[8],green[8],blue[8];snprintf(red,sizeof(red),"%u",(unsigned)((rgb>>16)&255u));
    snprintf(green,sizeof(green),"%u",(unsigned)((rgb>>8)&255u));snprintf(blue,sizeof(blue),"%u",(unsigned)(rgb&255u));
    const char *values[]={presets[s->theme_color_preset<5u?s->theme_color_preset:4u],kui_theme_color_name(role),red,green,blue};
    for(unsigned i=0;i<5u;i++) {
        unsigned y=168+i*34;bool selected=i==s->theme_color_selected;
        panel(p,32,y,310,30,selected?SELECTED:PANEL);
        words(p,44,y+6,116,selected?SELECTION_TEXT:WHITE,names[i],false);
        words(p,122,y+6,330,selected?SELECTION_TEXT:MUTED,values[i],false);
    }
    /* Only this sample uses the draft palette until Preview publishes it. */
    box(p,360,168,248,166,kui_theme_rgb565(palette.colors[KUI_THEME_BACKGROUND]));
    panel(p,372,180,224,58,kui_theme_rgb565(palette.colors[KUI_THEME_PANEL]));
    words(p,384,190,584,kui_theme_rgb565(palette.colors[KUI_THEME_TEXT]),"Panel text",false);
    words(p,384,212,584,kui_theme_rgb565(palette.colors[KUI_THEME_MUTED]),"Secondary text",false);
    panel(p,372,250,224,32,kui_theme_rgb565(palette.colors[KUI_THEME_SELECTION]));
    words(p,384,258,584,kui_theme_rgb565(palette.colors[KUI_THEME_SELECTION_TEXT]),"Selected item",false);
    for(unsigned i=0;i<5u;i++)box(p,372+i*45,298,36,20,kui_theme_rgb565(palette.colors[KUI_THEME_ACCENT+i]));
    char line[96];snprintf(line,sizeof(line),"#%06lX  /  %s",(unsigned long)rgb,
        (s->theme_draft.override_mask&(1u<<role))?"Custom color":"Theme color");
    label(p,40,354,CYAN,line);
    label(p,40,378,MUTED,s->theme_failed?"Draft kept. Y retries preview. START retries saving.":
        "RGB: 0-255. Hold a direction to repeat; sample updates here.");
    label(p,40,398,s->theme_failed?AMBER:s->theme_loading?CYAN:MUTED,s->theme_notice[0]?
        s->theme_notice:"Y previews this palette on the menu. START saves.");
}
static void theme_menu_preview(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    bool component=s->theme_preview_return==KUI_SHELL_APPEARANCE &&
        (s->theme_selected==2u || s->theme_selected==3u);
    if(!component)home(p,s,v);
    if(component || s->theme_loading || s->theme_failed) {
        panel(p,32,366,576,36,PANEL);
        const char *text=s->theme_loading || s->theme_failed?s->theme_notice:
            s->theme_selected==2u?"Banner preview":"Background preview";
        label(p,48,374,s->theme_failed?AMBER:WHITE,text);
    }
}
static void theme_splash_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_theme_image *splash=v->theme_images?&v->theme_images[KUI_THEME_SPLASH]:NULL;
    bool pixels=splash && splash->pixels && splash->width==640u && splash->height==480u;
    if(pixels)memcpy(p->fb,splash->pixels,640u*480u*sizeof(*p->fb));
    else {
        box(p,0,0,640,480,NAVY);title(p,40,180,"Startup splash preview");
        label(p,40,222,MUTED,v->theme_asset_status && v->theme_asset_status[KUI_THEME_SPLASH]==KUI_THEME_ASSET_DISABLED?
            "Splash disabled. Startup goes straight to the launcher.":"Built-in splash preview is unavailable.");
    }
    panel(p,32,414,576,30,PANEL);
    label(p,48,420,WHITE,s->theme_loading || s->theme_failed?s->theme_notice:
        "Temporary splash preview   B Back to edit   START Apply");
}
static void controls_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Menu controls");label(p,40,140,MUTED,"UP/DOWN Choose   LEFT/RIGHT Change");
    const char *repeat[]={"Normal","Slow","Fast"},*deadzone[]={"Normal","Small","Large"};
    for(unsigned i=0;i<2;i++) {
        unsigned y=180+i*44;panel(p,32,y,576,36,s->controls_selected==i?SELECTED:PANEL);
        label(p,48,y+9,WHITE,i?"Analog stick deadzone":"Navigation repeat");
        label(p,448,y+9,CYAN,i?deadzone[s->system_draft.stick_deadzone%3u]:repeat[s->system_draft.menu_repeat%3u]);
    }
    char line[128];snprintf(line,sizeof(line),"Repeat: %u ms delay / %u ms between steps",kui_system_repeat_delay_ms(&s->system_draft),kui_system_repeat_interval_ms(&s->system_draft));
    label(p,40,294,MUTED,line);label(p,40,320,MUTED,"Only menu navigation repeats. Action buttons remain single presses.");
    system_feedback_lines(p,s,v,"X Normal controls");
}
static void clock_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Console clock");
    label(p,40,136,MUTED,"UP/DOWN Choose field   LEFT/RIGHT Change");
    const char *names[]={"Year","Month","Day","Hour","Minute","Second"};
    const struct kui_datetime *d=&s->clock_draft;
    unsigned values[]={d->year,d->month,d->day,d->hour,d->minute,d->second};
    for(unsigned i=0;i<6;i++) {
        unsigned y=162+i*31;
        panel(p,32,y,576,27,i==s->clock_selected?SELECTED:PANEL);
        label(p,48,y+5,WHITE,names[i]);
        char number[16];snprintf(number,sizeof(number),s->clock_valid?"%02u":"--",values[i]);
        words(p,472,y+5,596,i==s->clock_selected?CYAN:MUTED,number,false);
    }
    label(p,40,366,s->clock_valid?MUTED:AMBER,s->clock_notice[0]?s->clock_notice:
        "Local wall time. A reviews before changing the hardware clock.");
    label(p,40,390,MUTED,"Future files use the console clock. Existing dates stay intact.");
}
static void app_status(struct paint *p,const struct kui_app_status *status,bool busy,unsigned y) {
    if(!status) return;
    uint16_t color=status->complete?(status->passed?CYAN:AMBER):CYAN;
    if(status->stopped) color=MUTED;
    label(p,40,y,color,status->message);
    if(status->total) {
        box(p,40,y+24,560,8,EDGE);
        unsigned width=status->done>=status->total?560:
            (unsigned)((double)status->done/(double)status->total*560);
        if(width) box(p,40,y+24,width,8,busy?CYAN:color);
    }
}
static const char *internet_route_name(enum kui_internet_route route) {
    static const char *const routes[KUI_INTERNET_ROUTE_COUNT]={
        [KUI_INTERNET_AUTO]="Automatic",[KUI_INTERNET_BBA]="Broadband Adapter",
        [KUI_INTERNET_W5500]="W5500",[KUI_INTERNET_WIFI]="Wi-Fi",
        [KUI_INTERNET_DREAMPI]="Dial DreamPi"
    };
    return routes[(unsigned)route<KUI_INTERNET_ROUTE_COUNT?route:KUI_INTERNET_AUTO];
}
/* Update paths and published change subjects are bounded ASCII. Wrap them
 * without ellipses so a similar filename or the end of a change stays legible. */
static void update_wrapped(struct paint *p,unsigned x,unsigned y,uint16_t color,const char *text) {
    for(unsigned row=0;row<3u && y+row*19u<=398u && *text;row++) {
        char part[96];size_t n=0,split=0;
        unsigned width=0,spacing=p->crisp?0u:KUI_SHELL_FONT_LETTER_SPACING;
        while(text[n] && n+1u<sizeof(part)) {
            width+=kui_shell_font_advance((unsigned char)text[n],false)+(n?spacing:0u);
            if(width>592u-x)break;
            if(text[n]==' ' || text[n]=='/')split=n+1u;
            ++n;
        }
        /* At least 32 glyphs fit in 544px. Avoid breaking at a short prefix
         * that could otherwise hide the tail of an 88-character path row. */
        if(text[n] && split>=32u)n=split;
        if(!n)return;
        memcpy(part,text,n);part[n]=0;words(p,x,y+row*19u,592u,color,part,false);
        text+=n;
        while(*text==' ')++text;
    }
}

static void update_details_page(struct paint *p,const struct kui_shell *s) {
    const struct kui_shell_update_view *v=&s->update;
    unsigned page=s->update_detail_page,pages=kui_shell_update_detail_pages(v);
    unsigned note_pages=(v->online_info.note_count+KUI_UPDATE_DETAIL_NOTES_PER_PAGE-1u)/
        KUI_UPDATE_DETAIL_NOTES_PER_PAGE;
    char line[120];
    title(p,40,108,page<note_pages?"Published changes":"File changes");
    snprintf(line,sizeof(line),"Page %u/%u",page+1u,pages);
    words(p,476,114,604,MUTED,line,false);
    panel(p,32,162,576,244,PANEL);
    if(page<note_pages) {
        label(p,48,177,CYAN,"From the publisher");
        unsigned first=page*KUI_UPDATE_DETAIL_NOTES_PER_PAGE;
        for(unsigned i=0;i<KUI_UPDATE_DETAIL_NOTES_PER_PAGE && first+i<v->online_info.note_count;i++)
            update_wrapped(p,48,215u+i*84u,WHITE,v->online_info.notes[first+i]);
        return;
    }
    label(p,48,177,CYAN,"Compared with the selected installation");
    const struct kui_update_changes *c=v->changes;
    if(!c || !c->known) {
        label(p,48,220,WHITE,v->already_installed?"No file changes.":"File comparison unavailable.");
        return;
    }
    unsigned first=(page-note_pages)*KUI_UPDATE_DETAIL_FILES_PER_PAGE;
    if(!c->count)label(p,48,220,WHITE,"No file changes.");
    for(unsigned i=0;i<KUI_UPDATE_DETAIL_FILES_PER_PAGE && first+i<c->count;i++) {
        const struct kui_update_change *change=&c->rows[first+i];
        const char *action=change->kind==KUI_UPDATE_CHANGE_ADD?"Add":
            change->kind==KUI_UPDATE_CHANGE_REMOVE?"Remove":"Replace";
        /* Put the action on the same line so the full panel width is
         * available for long software paths. */
        snprintf(line,sizeof(line),"%s   %.*s",action,(int)(KUI_UPDATE_PATH_BYTES-1u),change->path);
        update_wrapped(p,48,213u+i*60u,WHITE,line);
    }
    unsigned total=c->added+c->replaced+c->removed;
    if(total>c->count) {
        snprintf(line,sizeof(line),"Showing %u of %u changed paths",c->count,total);
        label(p,40,140,MUTED,line);
    }
}
static const char *update_choice_scope(const struct kui_update_choice *c) {
    if(c->scope==KUI_UPDATE_SCOPE_FULL)return "Full software snapshot";
    if(c->scope!=KUI_UPDATE_SCOPE_PARTIAL)return "Scope checked after download";
    if(c->components==KUI_UPDATE_COMPONENT_GUI && (!c->described ||
       (c->replace==1u && !c->remove && !c->keep)))return "GUI only (runtime.kui)";
    switch(c->components) {
    case KUI_UPDATE_COMPONENT_GUI:return "GUI changes";
    case KUI_UPDATE_COMPONENT_READERS:return "Game/disc modules";
    case KUI_UPDATE_COMPONENT_GUI|KUI_UPDATE_COMPONENT_READERS:return "GUI and game/disc modules";
    case KUI_UPDATE_COMPONENT_OTHER:return "Other managed software";
    case KUI_UPDATE_COMPONENT_GUI|KUI_UPDATE_COMPONENT_OTHER:return "GUI and other software";
    case KUI_UPDATE_COMPONENT_READERS|KUI_UPDATE_COMPONENT_OTHER:return "Game/disc modules and other software";
    case KUI_UPDATE_COMPONENT_GUI|KUI_UPDATE_COMPONENT_READERS|KUI_UPDATE_COMPONENT_OTHER:return "GUI, game/disc modules and other software";
    default:return "Partial software update";
    }
}

static void update_choices_page(struct paint *p,const struct kui_shell *s) {
    unsigned count=s->update_nightlies.count,index=s->update_nightly_selected;
    bool stable=s->update_picker_channel==KUI_UPDATE_RELEASES;
    title(p,40,108,stable?"Main releases":"Nightly builds");
    char line[128];
    snprintf(line,sizeof(line),"* Running GUI   %.12s",s->update.running[0]?s->update.running:"unknown");
    words(p,313,140,605,CYAN,line,false);
    if(count) {
        unsigned first=index/KUI_SHELL_NIGHTLY_ROWS*KUI_SHELL_NIGHTLY_ROWS;
        unsigned end=first+KUI_SHELL_NIGHTLY_ROWS;
        if(end>count)end=count;
        snprintf(line,sizeof(line),"Newest first   %u-%u of %u",first+1u,end,count);
        words(p,40,140,302,CYAN,line,false);
        label(p,48,165,MUTED,"Published (UTC)");label(p,290,165,MUTED,"Build");label(p,495,165,MUTED,"Size");
        for(unsigned i=first;i<end;i++) {
            const struct kui_update_choice *row=&s->update_nightlies.items[i];
            unsigned y=186u+43u*(i-first);
            panel(p,32,y,576,40,i==index?SELECTED:PANEL);
            if(row->published[0])snprintf(line,sizeof(line),"%.10s  %.5s",row->published,row->published+11);
            else strcpy(line,"Date unavailable");
            uint16_t color=i==index?SELECTION_TEXT:WHITE;
            words(p,48,y+1u,284,color,line,false);
            bool has_gui=(row->components&KUI_UPDATE_COMPONENT_GUI) || row->scope==KUI_UPDATE_SCOPE_FULL;
            bool matches=has_gui && s->update.running[0] && !strncmp(row->commit,s->update.running,12u);
            snprintf(line,sizeof(line),"%.12s%s",row->commit,matches?" *":"");
            words(p,290,y+1u,486,color,line,false);
            snprintf(line,sizeof(line),"%lu KiB",(unsigned long)(row->size/1024u+(row->size%1024u!=0)));
            words(p,495,y+1u,602,color,line,false);
            if(stable && row->tag[0]) {
                words(p,48,y+20u,287,color,row->tag,false);
                words(p,290,y+20u,602,color,update_choice_scope(row),false);
            } else words(p,48,y+20u,602,color,update_choice_scope(row),false);
        }
        const struct kui_update_choice *selected=&s->update_nightlies.items[index];
        bool notice=s->update.status.message[0] && (!s->update.status.passed ||
            s->update_request.op==KUI_SHELL_UPDATE_NIGHTLY);
        if(notice)update_wrapped(p,40,367,s->update.status.errors?AMBER:MUTED,s->update.status.message);
        else {
            if(selected->described) {
                snprintf(line,sizeof(line),"Package entries   %u replace   %u remove   %u keep",
                    (unsigned)selected->replace,(unsigned)selected->remove,(unsigned)selected->keep);
                label(p,40,360,MUTED,line);
            } else if(selected->scope==KUI_UPDATE_SCOPE_FULL)
                label(p,40,360,MUTED,"Omitted software is removed from a full installation.");
            else label(p,40,360,MUTED,"Review the exact file changes after download.");
            snprintf(line,sizeof(line),"A downloads %s for review.",selected->asset[0]?selected->asset:"this package");
            update_wrapped(p,40,380,CYAN,line);
        }
    } else {
        panel(p,32,174,576,116,PANEL);
        label(p,48,195,WHITE,s->update.status.passed?(stable?"No installable releases yet.":"No published nightly builds."):"Build list unavailable.");
        if(stable && s->update.status.passed)label(p,48,232,MUTED,"Older release ZIPs use manual SD installation.");
        if(s->update.status.message[0] && !s->update.status.passed)
            update_wrapped(p,40,314,s->update.status.errors?AMBER:MUTED,s->update.status.message);
    }
}
static void updates_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_shell_update_view *u=&s->update;
    const struct kui_app_status *status=s->update_loading && v->app_status?v->app_status:&u->status;
    bool package_review=!s->update_loading && !s->update_online && u->stage==KUI_SHELL_UPDATE_REVIEW && !u->restore;
    if(package_review && s->update_details) {update_details_page(p,s);return;}
    if(!s->update_loading && !s->update_online && u->stage==KUI_SHELL_UPDATE_NIGHTLIES) {
        update_choices_page(p,s);return;
    }
    title(p,40,108,s->update_loading?"Updates / working":s->update_online?(s->update_transfer_settings?"Transfer settings":"GitHub updates"):package_review?
        (u->already_installed?(u->restart_required?"Installed / restart needed":"Already installed"):"Install this package?"):
        u->stage==KUI_SHELL_UPDATE_REVIEW?"Restore this version?":"K-UI updates");
    char line[192];
    if(package_review) {
        snprintf(line,sizeof(line),"Running GUI   %s",u->running[0]?u->running:"unknown");
        label(p,40,138,CYAN,line);
        bool newer=u->online_info.newer && u->gui_build[0] && u->running[0] && strcmp(u->gui_build,u->running);
        if(u->gui_build[0]) {
            const char *comparison=newer?"   Newer than running":!u->running[0]?"":!strcmp(u->running,u->gui_build)?
                "   Same GUI build ID":"   Different GUI build ID";
            snprintf(line,sizeof(line),"%s GUI   %.12s%s",u->already_installed?"Selected":"Package",u->gui_build,comparison);
        } else if(s->update_request.nightly.size) {
            snprintf(line,sizeof(line),"Package build   %.12s   No GUI payload",s->update_request.nightly.commit);
        } else strcpy(line,"This package contains no GUI payload.");
        label(p,40,160,newer?GREEN:WHITE,line);
    } else {
        snprintf(line,sizeof(line),"Running GUI %.12s / restart target: %s",u->running[0]?u->running:"unknown",
            !u->selection_known?"unchecked":u->selected[0]?u->selected:"physical card files");
        label(p,40,138,CYAN,line);
    }
    if(s->update_online) {
        if(!s->update_transfer_settings) {
            const char *names[]={"Nightly builds","Main releases"};
            for(unsigned i=0;i<2u;i++) {
                bool nightly=i==0u,selected=nightly==(s->update_channel==KUI_UPDATE_NIGHTLIES);
                unsigned y=188u+80u*i;
                panel(p,32,y,576,68,selected?SELECTED:PANEL);
                label(p,48,y+8u,selected?SELECTION_TEXT:WHITE,names[i]);
                label(p,48,y+36u,selected?SELECTION_TEXT:MUTED,nightly?
                    "Browse recent development builds.":"Browse compatible published stable packages.");
            }
            label(p,40,372,CYAN,"A opens the build list. Choose a package there.");
        } else {
            panel(p,32,190,576,44,s->update_online_row==0?SELECTED:PANEL);
            label(p,48,201,WHITE,"Connection");label(p,320,201,CYAN,internet_route_name(s->update_route));
            panel(p,32,244,576,44,s->update_online_row==1?SELECTED:PANEL);
            label(p,48,255,WHITE,"Downloads to keep");
            if(s->update_keep)snprintf(line,sizeof(line),"%u",s->update_keep);else strcpy(line,"Unlimited");
            label(p,320,255,CYAN,line);
            if(s->update_online_row)label(p,40,309,MUTED,"The limit applies to automatic downloads on this card.");
            else label(p,40,309,MUTED,s->update_route==KUI_INTERNET_DREAMPI?"Dial through DreamPi.":"Choose the connection for GitHub downloads.");
            if(s->update_test_feed_available)label(p,40,344,CYAN,"Y Download hardware test for review");
            if(s->update.status.message[0])
                update_wrapped(p,40,377,s->update.status.errors?AMBER:MUTED,s->update.status.message);
        }
        return;
    }
    if(!s->update_loading && u->stage!=KUI_SHELL_UPDATE_REVIEW)label(p,40,160,CYAN,"L GitHub updates");
    if(s->update_loading) {
        panel(p,32,192,576,192,PANEL);
        bool listing=s->update_request.op==KUI_SHELL_UPDATE_NIGHTLY_LIST;
        if(!s->update_stopping && s->update_request.op==KUI_SHELL_UPDATE_NIGHTLY && s->update_request.nightly.size) {
            const struct kui_update_choice *row=&s->update_request.nightly;
            snprintf(line,sizeof(line),"Getting %s",row->asset[0]?row->asset:"selected package");
            words(p,48,201,592,WHITE,line,false);
            snprintf(line,sizeof(line),"Build   %.12s   %lu KiB",row->commit,
                (unsigned long)(row->size/1024u+(row->size%1024u!=0)));
            label(p,48,223,CYAN,line);
        } else label(p,48,208,WHITE,s->update_stopping?"Stop requested; finishing a safe boundary.":
            listing?"Checking published builds...":"Keep the console powered on while writing.");
        words(p,48,244,592,CYAN,status->message[0]?status->message:"Opening the selected storage...",false);
        if(status->total) {
            box(p,48,276,544,10,EDGE);unsigned width=status->done>=status->total?544u:
                (unsigned)((double)status->done/(double)status->total*544u);
            if(width)box(p,48,276,width,10,CYAN);
            snprintf(line,sizeof(line),"%llu / %llu KiB checked or written",
                (unsigned long long)(status->done/1024u),(unsigned long long)(status->total/1024u));
            label(p,48,300,MUTED,line);
        }
        if(listing)label(p,48,340,MUTED,"Choose a package after the list opens.");
        else if(s->update_request.op==KUI_SHELL_UPDATE_NIGHTLY)
            words(p,48,340,592,MUTED,"After download, review the package before installing.",false);
        else label(p,48,340,MUTED,"Activation finishes before Stop can return.");
        return;
    }
    if(package_review) {
        panel(p,32,184,576,196,PANEL);
        const char *name=strrchr(u->reviewed.path,'/');
        snprintf(line,sizeof(line),"File: %.160s",name?name+1u:u->reviewed.path);
        label(p,48,196,WHITE,line);
        snprintf(line,sizeof(line),"Package ID: %.12s    Channel: %s",u->reviewed.target,
            u->reviewed.package.channel==1u?"testing":"stable");
        label(p,48,220,MUTED,line);
        if(u->already_installed) {
            label(p,48,256,CYAN,"Package verified against the selected installation.");
            label(p,48,282,WHITE,"Files to change: 0");
            if(u->selected[0]) {
                snprintf(line,sizeof(line),"Selected bank: %.12s",u->selected);
                label(p,48,308,MUTED,line);
            }
            if(u->restart_required) {
                label(p,48,335,WHITE,"START restarts into the selected installation.");
                label(p,48,357,MUTED,"Cold CD boot loads the physical card GUI.");
            } else label(p,48,338,MUTED,"The selected installation is running.");
        } else {
            const struct kui_update_changes *c=u->changes;
            if(c && c->known) {
                snprintf(line,sizeof(line),"Files to change: %u add, %u replace, %u remove",c->added,c->replaced,c->removed);
            } else {
                snprintf(line,sizeof(line),"Package entries: replace %u, remove %u",u->replacement_count,u->removed_count);
            }
            label(p,48,250,CYAN,line);
            if(u->inherited_count) {
                snprintf(line,sizeof(line),"Retained entries: %u",u->inherited_count);
                label(p,48,298,MUTED,line);
            } else if(u->reviewed.package.version==2u)
                label(p,48,298,MUTED,u->reviewed.package.flags & KUI_UPDATE_FULL?
                    "Full snapshot: omitted software will be removed.":
                    "Other installed files are kept.");
            if(u->space_known) {
                if(u->required_bytes<1048576u)
                    snprintf(line,sizeof(line),"%llu KiB needed / %llu.%llu MiB free",
                        (unsigned long long)((u->required_bytes+1023u)/1024u),
                        (unsigned long long)(u->free_bytes/1048576u),(unsigned long long)((u->free_bytes%1048576u)*10u/1048576u));
                else snprintf(line,sizeof(line),"%llu.%llu MiB needed / %llu.%llu MiB free",
                    (unsigned long long)(u->required_bytes/1048576u),(unsigned long long)((u->required_bytes%1048576u)*10u/1048576u),
                    (unsigned long long)(u->free_bytes/1048576u),(unsigned long long)((u->free_bytes%1048576u)*10u/1048576u));
                label(p,48,274,MUTED,line);
            }
            if(s->update_request.op==KUI_SHELL_UPDATE_NIGHTLY && s->update_request.nightly.size)
                label(p,48,322,WHITE,update_choice_scope(&s->update_request.nightly));
            else if(c && c->known && c->count==1u && !strcmp(c->rows[0].path,"runtime.kui") &&
               c->rows[0].kind!=KUI_UPDATE_CHANGE_REMOVE)
                label(p,48,322,WHITE,"K-UI interface (runtime.kui)");
            else if(u->selection_known && !u->selected[0])
                label(p,48,322,MUTED,"Install to create a verified bank for Restart K-UI.");
            else label(p,48,322,MUTED,"Restart K-UI after installation to use the selected bank.");
        }
        words(p,40,394,608,(u->ready || u->already_installed)?CYAN:AMBER,status->message,false);
        return;
    }
    if(u->stage==KUI_SHELL_UPDATE_REVIEW) {
        panel(p,32,184,576,196,PANEL);
        snprintf(line,sizeof(line),"Restore target: %s",
            u->baseline?"current SD files":u->reviewed.target);
        label(p,48,196,WHITE,line);
        if(u->baseline)snprintf(line,sizeof(line),"Physical GUI   %.12s",u->gui_build[0]?u->gui_build:"unknown");
        else snprintf(line,sizeof(line),"Channel: %s",u->reviewed.package.channel==1u?"testing":"stable");
        label(p,48,220,CYAN,line);
        label(p,48,244,MUTED,u->baseline?
            "Current SD files are checked again before selection.":
            "The complete target version was checked before this review.");
        label(p,48,294,MUTED,"Cards, saves and preferences stay outside the software bank.");
        label(p,48,320,MUTED,"Saves are kept. Restart K-UI to use the selected version.");
        label(p,48,346,u->ready?WHITE:AMBER,u->ready?"A confirms this exact target. B returns without selecting it.":
            "This target cannot be installed or selected.");
        words(p,40,394,608,u->ready?CYAN:AMBER,status->message,false);return;
    }
    if(u->stage==KUI_SHELL_UPDATE_RESULT) {
        panel(p,32,188,576,146,PANEL);
        words(p,48,206,592,status->passed?CYAN:status->stopped?MUTED:AMBER,status->message,false);
        for(unsigned i=0;i<status->line_count && i<3u;i++)words(p,48,234+i*24u,592,MUTED,status->lines[i],false);
        if(u->restart_required && u->selection_known && status->passed && u->gui_build[0]) {
            snprintf(line,sizeof(line),"Selected GUI   %.12s",u->gui_build);
            label(p,40,350,WHITE,line);
        } else label(p,40,350,MUTED,"A hung application is not detected or rolled back automatically.");
        label(p,40,376,MUTED,"Cold CD boot loads the physical card GUI.");
        label(p,40,398,CYAN,"START reviews Restart K-UI. X returns to this folder.");return;
    }
    snprintf(line,sizeof(line),"Folder: %.180s",u->directory[0]?u->directory+2u:"/KUI/updates");
    words(p,40,184,470,MUTED,line,false);
    snprintf(line,sizeof(line),"Page %u/%u",u->page+1u,u->total?(u->total+KUI_SHELL_UPDATE_ROWS-1u)/KUI_SHELL_UPDATE_ROWS:1u);
    label(p,480,184,MUTED,line);
    unsigned count=u->count>KUI_SHELL_UPDATE_ROWS?KUI_SHELL_UPDATE_ROWS:u->count;
    for(unsigned i=0;i<count;i++) {
        unsigned y=208+i*21u;if(i==s->update_selected)panel(p,32,y-2u,576,20,SELECTED);
        words(p,48,y,468,i==s->update_selected?WHITE:MUTED,u->rows[i].name,false);
        if(u->rows[i].is_directory)snprintf(line,sizeof(line),"Folder >");
        else snprintf(line,sizeof(line),"%s%llu.%llu MiB",u->rows[i].is_zip?"ZIP ":"",(unsigned long long)(u->rows[i].bytes/1048576u),
            (unsigned long long)((u->rows[i].bytes%1048576u)*10u/1048576u));
        label(p,480,y,CYAN,line);
    }
    if(!count) {
        label(p,48,230,WHITE,"No update packages or folders here.");
        label(p,48,258,MUTED,"Copy a .kup or update ZIP here, then X Refresh.");
        label(p,48,306,MUTED,"Stable and testing packages are reviewed before installation.");
    }
    label(p,40,376,MUTED,"X Refresh   Y Restore previous   R Use current SD files");
    words(p,40,400,608,status->errors?AMBER:MUTED,status->message,false);
}
static void utility_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    bool memory_test=s->page==KUI_SHELL_MEMORY;
    if(!memory_test && s->network_selected<5u) {
        title(p,40,108,"Network");
        const char *names[]={"Inspect adapter","Test network","FTP server","Wi-Fi","SD card in browser"};
        for(unsigned i=0;i<5u;i++) {
            unsigned y=148+i*29;panel(p,32,y,576,25,s->network_selected==i?SELECTED:PANEL);
            label(p,48,y+4,WHITE,names[i]);
        }
        label(p,40,310,MUTED,"UP/DOWN Choose   A Open   B Home");
        app_status(p,v->app_status,v->busy,344);return;
    }
    title(p,40,108,memory_test?"Memory Test":"Network");
    label(p,40,138,MUTED,memory_test?"Tests an allocated RAM region using data patterns.":
        "BBA, LAN adapter, or a W5500 or the Wi-Fi board on the SCI port.");
    label(p,40,160,v->busy?MUTED:WHITE,memory_test?"A Run memory test":
        "A Run again   X Test network   B Network menu");
    const struct kui_app_status *status=v->app_status;
    panel(p,32,194,576,214,PANEL);
    app_status(p,status,v->busy,202);
    if(status) {
        unsigned count=status->line_count<KUI_APP_LINES?status->line_count:KUI_APP_LINES;
        /* Reserve the title/progress rows; show the most recent eight lines. */
        unsigned first=count>8?count-8:0;
        for(unsigned i=first;i<count;i++) label(p,40,250+(i-first)*18,MUTED,status->lines[i]);
    } else label(p,40,210,MUTED,"Ready. Press A to begin.");
}
static void vmu_range(char *line,size_t cap,const char *noun,unsigned page,unsigned count,unsigned total) {
    uint64_t start=(uint64_t)page*KUI_VMU_ROWS;
    if(!count || start>=total) snprintf(line,cap,"%s 0 of %u",noun,total);
    else {
        uint64_t end=start+count;
        if(end>total) end=total;
        snprintf(line,cap,"%s %u-%u of %u",noun,(unsigned)start+1,(unsigned)end,total);
    }
}
static void vmu_scrollbar(struct paint *p,unsigned page,unsigned selected,unsigned total) {
    const unsigned y=196,height=168;
    box(p,592,y,6,height,EDGE);
    if(!total) return;
    unsigned visible=total<KUI_VMU_ROWS?total:KUI_VMU_ROWS;
    unsigned thumb=(unsigned)((uint64_t)height*visible/total);
    if(thumb<12) thumb=12;
    uint64_t index=(uint64_t)page*KUI_VMU_ROWS+selected;
    if(index>=total) index=total-1;
    unsigned offset=total>1?(unsigned)(index*(height-thumb)/(total-1)):0;
    box(p,592,y+offset,6,thumb,CYAN);
}
static void vmu_save_rows(struct paint *p,const struct kui_vmu_view *view,unsigned page,unsigned selected) {
    unsigned count=view->count<KUI_VMU_ROWS?view->count:KUI_VMU_ROWS;
    for(unsigned i=0;i<count;i++) {
        const struct kui_vmu_entry *entry=&view->entries[i];
        unsigned y=196+i*21;
        if(i==selected) panel(p,40,y,544,21,SELECTED);
        const char *file=entry->display_name[0]?entry->display_name:entry->name;
        const char *name=entry->description[0]?entry->description:entry->app_id[0]?entry->app_id:file;
        words(p,52,y+1,486,i==selected?WHITE:MUTED,name,false);
        unsigned long used=entry->bytes/512u+(entry->bytes%512u!=0);
        char blocks[32];snprintf(blocks,sizeof(blocks),"%lu %s",used,used==1?"block":"blocks");
        words(p,492,y+1,584,MUTED,blocks,false);
    }
    vmu_scrollbar(p,page,selected,view->total);
    if(selected<count) {
        const struct kui_vmu_entry *entry=&view->entries[selected];
        char detail[144];
        const char *file=entry->display_name[0]?entry->display_name:entry->name;
        snprintf(detail,sizeof(detail),"File: %s   %lu bytes%s%s",file,(unsigned long)entry->bytes,
            entry->app_id[0]?"   App: ":"",entry->app_id);
        label(p,40,378,MUTED,detail);
    }
}
static void vmu_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Physical VMUs");
    char line[112],range[48];
    vmu_range(range,sizeof(range),"Saves",s->vmu_page,s->vmu.count,s->vmu.total);
    snprintf(line,sizeof(line),"VMU %c%u   %s   %u free blocks",
        'A'+s->vmu_slot/2,s->vmu_slot%2+1,range,s->vmu.free_blocks);
    label(p,40,138,CYAN,line);
    label(p,40,160,v->busy?MUTED:WHITE,s->vmu.present && s->vmu.total?
        "UP/DOWN Scroll   START Page / refresh   Y Back up all":"START Refresh   L Card actions");
    panel(p,32,190,576,178,PANEL);
    unsigned count=s->vmu.count<KUI_VMU_ROWS?s->vmu.count:KUI_VMU_ROWS;
    if(!count) label(p,48,206,MUTED,v->busy?"Reading VMU...":
        s->vmu.present?"No saves on this page.":"No readable VMU in this slot.");
    vmu_save_rows(p,&s->vmu,s->vmu_page,s->vmu_selected);
    const struct kui_app_status *status=v->app_status?v->app_status:&s->vmu.status;
    label(p,40,396,status->complete&&!status->passed?AMBER:CYAN,status->message[0]?status->message:
        "UP/DOWN Scroll all saves   L Save / card actions");
}
static void vmu_tools(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"VMU tools");
    label(p,40,138,MUTED,"Cards, save backups and virtual VMU settings.");
    const char *names[]={"Virtual VMUs","Physical VMUs","Import saves","Backups & restore",
        "Use virtual VMU","Disc virtual slot"};
    const char *preference=s->vmu_emulation_known?(s->vmu_emulation_enabled?"On":"Off"):
        s->vmu_emulation_loading?"Reading...":s->vmu_emulation_notice[0]?"Unavailable":"Not loaded";
    const char *slot=s->vmu_emulation_known?(s->vmu_emulation_slot==KUI_GAME_VMU_SLOT_A1?"A1":"A2"):
        s->vmu_emulation_loading?"Reading...":s->vmu_emulation_notice[0]?"Unavailable":"Not loaded";
    for(unsigned i=0;i<6;i++) {
        unsigned y=164+i*28;
        panel(p,32,y,576,24,i==s->vmu_tools_selected?SELECTED:PANEL);
        label(p,48,y+3,i==s->vmu_tools_selected?WHITE:CYAN,names[i]);
        if(i>=4u) {
            const char *value=i==4u?preference:slot;
            unsigned width=word_width(p,value,false);
            label(p,592u-width,y+3,s->vmu_emulation_known?CYAN:s->vmu_emulation_loading?MUTED:AMBER,value);
        }
    }
    static const char *const help[][2]={
        {"Cards, saves, free blocks and assigned games.","Browse, rename or choose which games use each card."},
        {"Connected cards in controller ports A to D.","Back up saves, copy between cards or import them to SD."},
        {"Combine physical saves and choose their game cards.","Creates virtual cards on SD; your physical cards are kept."},
        {"Browse saved backups and restore individual saves.","Open a VMD image to view or extract its saves."},
        {"Only for games tested with it; others use a real VMU.","Applies on next launch; cards are kept."},
        {"Physical discs; image games keep their saved slot.","Use A1 when the game requires it; otherwise A2."}
    };
    unsigned selected=s->vmu_tools_selected<6u?s->vmu_tools_selected:0u;
    label(p,40,350,CYAN,help[selected][0]);
    label(p,40,372,MUTED,help[selected][1]);
    /* A routine load echoes both values already shown in the settings rows.
     * Keep the notice space for progress, stopped operations and errors. */
    char confirmed[96];
    snprintf(confirmed,sizeof(confirmed),"Virtual VMU %s; disc slot %s. Applies on next launch.",
        s->vmu_emulation_enabled?"On":"Off",s->vmu_emulation_slot==KUI_GAME_VMU_SLOT_A1?"A1":"A2");
    if(s->vmu_emulation_notice[0] && (s->vmu_emulation_loading || !s->vmu_emulation_known ||
       strcmp(s->vmu_emulation_notice,confirmed)))
        words(p,40,396,608,s->vmu_emulation_known?CYAN:AMBER,s->vmu_emulation_notice,false);
}
static void wizard_message(struct paint *p,const char *message,uint16_t color) {
    unsigned row=0;
    while(message && *message && row<2u) {
        while(*message==' ') ++message;
        char text[160];snprintf(text,sizeof(text),"%s",message);
        size_t count=strlen(text),take=fitting_bytes(p,text,568u);
        if(take<count) {
            size_t space=take;while(space && text[space-1u]!=' ') --space;
            if(space) take=space-1u;
            text[take]=0;
        }
        if(!take) break;
        label(p,40,374+row*22u,color,text);message+=take;++row;
    }
}
static void vmu_auto_wizard(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_vmu_wizard_view *w=&s->vmu_wizard;
    bool question=w->stage==KUI_VMU_WIZARD_GROUP_GAME,groups=w->stage==KUI_VMU_WIZARD_GROUPS;
    bool done=w->stage==KUI_VMU_WIZARD_DONE;char line[160];
    title(p,40,108,question?"Which game uses these saves?":groups?"Saves that need your help":
        done?"VMU import complete":"Ready to import saves");
    if(question) {
        words(p,40,140,608,CYAN,w->group_label,false);
        snprintf(line,sizeof(line),"VMU %c%u | %u file%s | %u blocks | Choose the game below",
            'A'+w->group_source_slot/2u,w->group_source_slot%2u+1u,w->group_files,
            w->group_files==1u?"":"s",w->group_blocks);
        label(p,40,162,MUTED,line);
    } else {
        snprintf(line,sizeof(line),"%u game%s ready | %u separate card%s | %u question%s",
            w->selected_games,w->selected_games==1?"":"s",w->variants,w->variants==1?"":"s",
            w->unresolved_groups,w->unresolved_groups==1?"":"s");label(p,40,140,CYAN,line);
        label(p,40,162,MUTED,groups?"The other saves were matched automatically.":"Each game and save version gets its own 200-block VMU.");
    }
    panel(p,32,188,576,177,PANEL);
    unsigned count=groups?w->groups_count:w->count;
    for(unsigned i=0;i<count && i<KUI_VMU_WIZARD_ROWS;i++) {
        unsigned y=193+i*21u;
        if((groups || question) && i==s->vmu_wizard_selected) panel(p,40,y,544,21,SELECTED);
        if(groups) {
            const struct kui_vmu_wizard_group *g=&w->groups[i];
            words(p,48,y+1,434,i==s->vmu_wizard_selected?WHITE:MUTED,g->label,false);
            snprintf(line,sizeof(line),"%c%u: %u file%s",'A'+g->source_slot/2u,g->source_slot%2u+1u,g->files,g->files==1?"":"s");
            words(p,442,y+1,592,CYAN,line,false);
        } else {
            const struct kui_vmu_wizard_game *g=&w->games[i];
            words(p,48,y+1,410,question?(g->supported?WHITE:MUTED):WHITE,g->title,false);
            if(question) snprintf(line,sizeof(line),"%s",g->supported?"Choose":"Unavailable");
            else if(g->variants>1u && g->free_min!=g->free_max)
                snprintf(line,sizeof(line),"%u cards:%u-%u free",g->variants,g->free_min,g->free_max);
            else if(g->variants>1u) snprintf(line,sizeof(line),"%u cards: %u free",g->variants,g->free_min);
            else snprintf(line,sizeof(line),"%u / 200 free",g->free_min);
            words(p,418,y+1,592,question?MUTED:CYAN,line,false);
        }
    }
    if(!count) label(p,48,210,MUTED,groups?"All save matches are ready. Press START to review.":
        question?"No games found in /Games; keep these saves as a backup.":"No game cards selected. Your sources will be backed up.");
    unsigned total=groups?w->groups_total:w->total,page=groups?w->groups_page:w->page;
    vmu_scrollbar(p,page,s->vmu_wizard_selected,total);
    if(groups && s->vmu_wizard_selected<count) {
        words(p,40,374,608,MUTED,w->groups[s->vmu_wizard_selected].reason,false);
        label(p,40,396,CYAN,"Choose its game, or keep it only in the full source backup.");
    } else if(question) {
        label(p,40,374,MUTED,"Related files stay together on this game's own card.");
        label(p,40,396,CYAN,"X keeps these saves in the source backup without assigning.");
    } else {
        bool off=done && s->vmu_emulation_known && !s->vmu_emulation_enabled;
        label(p,40,374,WHITE,off?"Cards saved; Virtual VMU remains Off.":done?"Separate game cards and full source backups saved.":
            w->unresolved_groups?"Answer the remaining questions before importing.":"A Import saves. Your physical VMUs are read only.");
        snprintf(line,sizeof(line),"%u source VMU%s preserved%s",w->sources,w->sources==1?"":"s",
            w->skipped_groups?"; backup-only saves are kept.":" in full backups.");
        label(p,40,396,MUTED,off?"Enable Virtual VMU in VMU tools to use these cards.":line);
    }
    if(v->busy || s->vmu_wizard_loading || (w->status.complete && !w->status.passed)) {
        box(p,32,368,576,48,NAVY);
        wizard_message(p,w->status.message[0]?w->status.message:"Working...",w->status.complete&&!w->status.passed?AMBER:CYAN);
    }
    if(w->missing_card_confirmation) {
        box(p,32,174,576,222,NAVY);panel(p,48,182,544,206,PANEL);
        title(p,64,198,"An old card is missing");
        snprintf(line,sizeof(line),"%u game choice%s %s to removed virtual cards.",w->missing_cards,w->missing_cards==1?"":"s",
            w->missing_cards==1?"refers":"refer");
        label(p,64,238,MUTED,line);
        label(p,64,264,WHITE,"Use your imported saves for these games instead?");
        label(p,64,290,MUTED,"Physical VMUs and all other cards are kept.");
        label(p,64,336,CYAN,"A Use imported saves   B Cancel");
    }
    if(s->confirm_vmu_wizard_reset) {
        box(p,32,166,576,218,NAVY);panel(p,48,174,544,177,PANEL);
        title(p,64,196,"Start a new import?");
        label(p,64,234,MUTED,"Leave this session and read your VMUs again.");
        label(p,64,259,MUTED,"Previously created cards and physical VMUs stay intact.");
        label(p,64,309,WHITE,"A Start over   B Keep this session");
    }
}
static void vmu_save_details(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_vmu_wizard_view *w=&s->vmu_wizard;
    title(p,40,108,"Save details");
    label(p,40,138,MUTED,"Descriptions stored with this save; UP/DOWN browses its files.");
    unsigned count=w->saves_count<KUI_VMU_WIZARD_ROWS?w->saves_count:KUI_VMU_WIZARD_ROWS;
    const struct kui_vmu_wizard_save *row=s->vmu_wizard_selected<count?&w->saves[s->vmu_wizard_selected]:NULL;
    char line[160];
    snprintf(line,sizeof(line),"File %u of %u%s",row?w->saves_page*KUI_VMU_WIZARD_ROWS+s->vmu_wizard_selected+1u:0u,
        w->saves_total,w->details_return_stage==KUI_VMU_WIZARD_SAVES?" on this source":" in this save group");
    panel(p,32,163,576,27,SELECTED);label(p,48,168,WHITE,line);
    if(row) {
        snprintf(line,sizeof(line),"Filename: %s",row->name);label(p,40,196,CYAN,line);
        snprintf(line,sizeof(line),"Short label: %s",row->short_description[0]?row->short_description:"(empty)");label(p,40,224,WHITE,line);
        snprintf(line,sizeof(line),"Long description: %s",row->long_description[0]?row->long_description:"(empty)");label(p,40,250,WHITE,line);
        snprintf(line,sizeof(line),"Application ID: %s",row->application[0]?row->application:"(empty)");label(p,40,276,WHITE,line);
        if(row->slot<8u) snprintf(line,sizeof(line),"Source VMU %c%u   %u blocks / %u bytes",
            'A'+row->slot/2u,row->slot%2u+1u,row->blocks,row->blocks*512u);
        else snprintf(line,sizeof(line),"Captured source   %u blocks / %u bytes",row->blocks,row->blocks*512u);
        label(p,40,304,MUTED,line);
        snprintf(line,sizeof(line),"Type: %s (0x%02x)",row->type==0xccu?"VMU mini-game":row->type==0x33u?"Data save":"Unknown",row->type);
        label(p,40,332,MUTED,line);
        snprintf(line,sizeof(line),"Header offset: %u blocks / %u bytes into this file",row->header_offset,row->header_offset*512u);
        label(p,40,360,MUTED,line);
    } else label(p,40,224,MUTED,"No captured save metadata is available on this page.");
    label(p,40,396,MUTED,"Browse only. Your import choices stay as they are.");
    if(v->busy || s->vmu_wizard_loading || (w->status.complete && !w->status.passed)) {
        box(p,32,390,576,26,NAVY);
        words(p,40,396,608,w->status.complete&&!w->status.passed?AMBER:CYAN,
            w->status.message[0]?w->status.message:"Loading save details...",false);
    }
}
static void vmu_wizard(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_vmu_wizard_view *w=&s->vmu_wizard;
    if(w->stage==KUI_VMU_WIZARD_DETAILS) {vmu_save_details(p,s,v);return;}
    if(w->automatic && (w->stage==KUI_VMU_WIZARD_GROUPS || w->stage==KUI_VMU_WIZARD_GROUP_GAME ||
       w->stage==KUI_VMU_WIZARD_REVIEW || w->stage==KUI_VMU_WIZARD_DONE)) {
        vmu_auto_wizard(p,s,v);return;
    }
    bool working=v->busy || s->vmu_wizard_loading;
    char line[160];
    title(p,40,108,w->view_only?"Games using this card":w->stage==KUI_VMU_WIZARD_SAVES?"Choose saves for this game":
        w->stage==KUI_VMU_WIZARD_GAMES_STAGE?(w->existing_card?"Choose games for this card":"Set up game cards"):
        w->stage==KUI_VMU_WIZARD_REVIEW?"Review VMU import":
        w->stage==KUI_VMU_WIZARD_DONE?"VMU import complete":"Import VMU saves");
    label(p,440,111,s->vmu_emulation_known && s->vmu_emulation_enabled?CYAN:AMBER,
        s->vmu_emulation_known?(s->vmu_emulation_enabled?"Virtual VMU On":"Virtual VMU Off"):"Virtual VMU ?");
    if(w->stage==KUI_VMU_WIZARD_SOURCES) {
        label(p,40,140,MUTED,"1 Read VMUs   /   2 Match saves   /   3 Import");
        panel(p,32,173,576,68,PANEL);
        snprintf(line,sizeof(line),"Source VMU %c%u",'A'+s->vmu_wizard_slot/2u,s->vmu_wizard_slot%2u+1u);
        label(p,48,184,CYAN,line);
        label(p,48,211,working?MUTED:WHITE,working?"Reading and checking the source...":w->publication_started?
            "Import started; source capture is locked for this session.":"A Import all saves from this VMU");
        snprintf(line,sizeof(line),"%u source VMU%s added  |  %u source card%s captured",
            w->sources,w->sources==1?"":"s",w->cards,w->cards==1?"":"s");
        label(p,40,260,WHITE,line);
        if(w->cards && w->card<w->cards) {
            const struct kui_vmu_wizard_card *c=&w->summary[w->card];
            snprintf(line,sizeof(line),"Current card %u: %u saves  |  %u / 200 blocks",w->card+1u,c->files,c->blocks);
            label(p,40,286,CYAN,line);
        }
        label(p,40,318,MUTED,w->publication_started?"Resume the same import from its review, or start over.":"Each game gets its own 200-block virtual VMU.");
        label(p,40,340,MUTED,s->vmu_emulation_known && !s->vmu_emulation_enabled?
            "Virtual VMU is Off; enable it later in VMU tools.":w->publication_started?
            "Prepared cards and published choices stay intact.":"Source cards stay separate; duplicate versions are kept.");
        label(p,40,370,w->cards?WHITE:MUTED,w->cards?
            "START Match saves and set up each game's own card.":"Add a VMU to begin. Nothing is saved until the final review.");
    } else if(w->stage==KUI_VMU_WIZARD_SAVES) {
        words(p,40,138,608,CYAN,w->game_title,false);
        snprintf(line,sizeof(line),"Source %u / %u  |  %u picked saves  |  %u / 200 blocks",
            w->card+1u,w->cards,w->saves_selected_files,w->saves_selected_blocks);
        label(p,40,160,MUTED,line);
        panel(p,32,188,576,177,PANEL);
        unsigned count=w->saves_count<KUI_VMU_WIZARD_ROWS?w->saves_count:KUI_VMU_WIZARD_ROWS;
        for(unsigned i=0;i<count;i++) {
            const struct kui_vmu_wizard_save *row=&w->saves[i];unsigned y=193+i*21;
            if(i==s->vmu_wizard_selected) panel(p,40,y,544,21,SELECTED);
            const char *description=row->long_description[0]?row->long_description:
                row->short_description[0]?row->short_description:row->name;
            snprintf(line,sizeof(line),"[%c] %s",row->picked?'x':' ',description);
            words(p,48,y+1,518,i==s->vmu_wizard_selected?WHITE:MUTED,line,false);
            snprintf(line,sizeof(line),"%u blk",row->blocks);words(p,522,y+1,592,row->picked?GREEN:MUTED,line,false);
        }
        if(!count) label(p,48,206,MUTED,"No saves on this source card.");
        vmu_scrollbar(p,w->saves_page,s->vmu_wizard_selected,w->saves_total);
        if(s->vmu_wizard_selected<count) {
            const struct kui_vmu_wizard_save *row=&w->saves[s->vmu_wizard_selected];
            snprintf(line,sizeof(line),"File: %s%s",row->name,row->suggested?"   Possible text match":"");
            words(p,40,374,608,row->suggested?CYAN:MUTED,line,false);
        } else label(p,40,374,MUTED,"Pick related files together; START keeps these choices.");
    } else if(w->stage==KUI_VMU_WIZARD_GAMES_STAGE) {
        if(w->view_only) {
            snprintf(line,sizeof(line),"%u game%s in this library use this card",w->total,w->total==1?"":"s");
            label(p,40,138,CYAN,line);
        } else if(!w->existing_card) {
            snprintf(line,sizeof(line),"%u selected games  |  %u game cards  |  200 blocks each",w->selected_games,w->variants);
            label(p,40,138,CYAN,line);
        } else if(w->card<w->cards) {
            const struct kui_vmu_wizard_card *c=&w->summary[w->card];
            snprintf(line,sizeof(line),"Card %u / %u  |  %u saves  |  %u blocks  |  %u games selected",
                w->card+1u,w->cards,c->files,c->blocks,c->games);
            label(p,40,138,CYAN,line);
        }
        unsigned start=w->count?w->page*KUI_VMU_WIZARD_ROWS+1u:0;
        unsigned end=start?w->page*KUI_VMU_WIZARD_ROWS+w->count:0;
        snprintf(line,sizeof(line),"Games %u-%u of %u  |  %s",start,end,w->total,w->view_only?
            "Read-only":w->publication_started?
            "Choices locked while this import is saved":w->existing_card?
            "Other game assignments stay unchanged":"Choose imported saves, or start with a blank game card");
        label(p,40,160,MUTED,w->copy_on_commit && !w->view_only?
            "Creates a new shared card; the original is kept.":line);
        panel(p,32,188,576,177,PANEL);
        unsigned count=w->count<KUI_VMU_WIZARD_ROWS?w->count:KUI_VMU_WIZARD_ROWS;
        for(unsigned i=0;i<count;i++) {
            const struct kui_vmu_wizard_game *g=&w->games[i];unsigned y=193+i*21;
            if(i==s->vmu_wizard_selected) panel(p,40,y,544,21,SELECTED);
            if(w->view_only) snprintf(line,sizeof(line),"%s",g->title[0]?g->title:"Game title unavailable");
            else snprintf(line,sizeof(line),"[%c] %s",g->selected?'x':g->supported?' ':'-',g->title[0]?g->title:g->product);
            words(p,48,y+1,w->view_only?584u:493u,i==s->vmu_wizard_selected?WHITE:MUTED,line,false);
            if(!w->view_only) {
                if(g->selected && !w->existing_card) snprintf(line,sizeof(line),g->blank?"Blank":"%u card%s",g->variants,g->variants==1?"":"s");
                else snprintf(line,sizeof(line),"%s",g->selected?"Selected":g->supported?"":"No VMU");
                words(p,499,y+1,592,g->selected?GREEN:MUTED,line,false);
            }
        }
        if(!count) label(p,48,206,MUTED,working?"Reading the game library...":w->view_only?
            "No matching games were found in this library.":"No game products found in /Games.");
        vmu_scrollbar(p,w->page,s->vmu_wizard_selected,w->total);
        if(w->view_only) label(p,40,374,MUTED,"Read-only. Game assignments stay unchanged.");
        else if(s->vmu_wizard_selected<count) {
            const struct kui_vmu_wizard_game *g=&w->games[s->vmu_wizard_selected];
            snprintf(line,sizeof(line),"%s  |  %s",g->product,w->publication_started?
                "START Return to review and retry":g->supported?
                (w->existing_card?"A Select; compatibility checked at launch":"A Choose saves; X Blank / remove"):
                "This loader cannot use this virtual card");
            label(p,40,374,g->supported?MUTED:AMBER,line);
        }
    } else {
        snprintf(line,sizeof(line),"%u source VMU%s  |  %u card%s  |  %u %s game%s",
            w->sources,w->sources==1?"":"s",w->cards,w->cards==1?"":"s",
            w->selected_games,w->stage==KUI_VMU_WIZARD_DONE?"assigned":"selected",w->selected_games==1?"":"s");
        if(!w->existing_card) snprintf(line,sizeof(line),"%u sources | %u game cards | %u %s games | %u/%u",w->sources,w->variants,w->selected_games,
            w->stage==KUI_VMU_WIZARD_DONE?"assigned":"selected",w->page+1u,
            w->total?(w->total-1u)/KUI_VMU_WIZARD_ROWS+1u:1u);
        label(p,40,140,CYAN,line);
        panel(p,32,166,576,174,PANEL);
        if(!w->existing_card) for(unsigned i=0;i<w->count;i++) {
            const struct kui_vmu_wizard_game *g=&w->games[i];
            snprintf(line,sizeof(line),"%s",g->title);words(p,48,174+i*20,425,g->selected?WHITE:MUTED,line,false);
            if(g->selected) snprintf(line,sizeof(line),g->blank?"Blank: 200 free":"%u card%s, %u save%s",g->variants,g->variants==1?"":"s",g->saves,g->saves==1?"":"s");
            else snprintf(line,sizeof(line),"Unchanged");
            words(p,433,174+i*20,596,g->selected?CYAN:MUTED,line,false);
        }
        else for(unsigned i=0;i<w->cards && i<KUI_VMU_WIZARD_CARDS;i++) {
            const struct kui_vmu_wizard_card *c=&w->summary[i];
            if(w->stage==KUI_VMU_WIZARD_DONE && c->pair)
                snprintf(line,sizeof(line),"Card %u: %u saves, %u blocks, %u assigned game%s",i+1u,c->files,c->blocks,c->games,c->games==1?"":"s");
            else snprintf(line,sizeof(line),"Card %u: %u saves, %u blocks, %u selected game%s",i+1u,c->files,c->blocks,c->games,c->games==1?"":"s");
            label(p,48,174+i*20,c->games?WHITE:MUTED,line);
        }
        label(p,40,352,WHITE,w->stage==KUI_VMU_WIZARD_DONE?
            (!s->vmu_emulation_known?"Cards saved; check virtual VMU status in VMU tools.":
             !s->vmu_emulation_enabled?"Cards saved; virtual VMU remains Off.":
             "Card choices saved; compatibility checked at game launch."):w->publication_started?
            "Retry saving the same cards and game choices.":w->copy_on_commit?
            "Creates a new shared card; the original is kept.":
            w->existing_card?"Save game choices; the existing card stays intact.":
            "Game cards get only chosen saves; source copies are kept.");
        label(p,40,374,MUTED,w->stage==KUI_VMU_WIZARD_DONE?
            (s->vmu_emulation_known && s->vmu_emulation_enabled?
             (s->vmu_wizard_return==KUI_SHELL_VMU_CARD?"A Virtual VMUs   X Begin another import":"A VMU tools   X Begin another import"):
             "Enable virtual VMU in VMU tools to use these cards."):w->publication_started?
            "View the frozen choices with B, or retry with A.":
            !s->vmu_emulation_known?"Check virtual VMU status in VMU tools before launching.":
            !s->vmu_emulation_enabled?
            "Cards and game choices are kept while virtual VMU is Off.":
            "Compatibility is checked when each selected game launches.");
    }
    const char *notice=w->status.message[0]?w->status.message:working?"Working...":"";
    if(w->stage==KUI_VMU_WIZARD_DONE && w->status.complete && w->status.passed &&
       (!s->vmu_emulation_known || !s->vmu_emulation_enabled))
        notice="Cards and game assignments saved.";
    label(p,40,396,w->status.complete&&!w->status.passed?AMBER:CYAN,
        notice);
    if(s->confirm_vmu_wizard_reset) {
        box(p,32,166,576,218,NAVY);
        panel(p,48,174,544,177,PANEL);box(p,52,178,536,4,PINK);
        title(p,64,196,"Start a new import?");
        label(p,64,234,MUTED,w->publication_started?"Leave this import and begin a fresh session.":
            "Discard the saves and game choices staged in this session.");
        label(p,64,259,MUTED,"Previously created cards and physical VMUs stay intact.");
        label(p,64,309,WHITE,"A Start over   B Keep this session");
    }
}
static void vmu_actions(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"VMU actions");
    const struct kui_vmu_entry *entry=s->vmu_selected<s->vmu.count?&s->vmu.entries[s->vmu_selected]:NULL;
    char line[120];snprintf(line,sizeof(line),"Source VMU %c%u: %s",'A'+s->vmu_slot/2,
        s->vmu_slot%2+1,entry?entry->name:"No selected save");
    label(p,40,138,CYAN,line);
    bool virtual_target=s->vmu_copy_slot==8;
    for(unsigned i=0;i<7;i++) {
        unsigned y=162+i*23;panel(p,32,y,576,21,i==s->vmu_action_selected?SELECTED:PANEL);
        if(i==1 || i==3) {
            if(virtual_target) snprintf(line,sizeof(line),"%s: Virtual VMU (new card)",i==3?"Copy all saves":"Copy selected");
            else snprintf(line,sizeof(line),i==3?"Copy all saves to VMU %c%u":"Copy to VMU %c%u",
                'A'+s->vmu_copy_slot/2,s->vmu_copy_slot%2+1);
        } else snprintf(line,sizeof(line),"%s",i==6?"Back up exact raw image":i==5?"Back up selected save":
            i==4?"Virtual VMUs":i==2?"Back up saves to one file":"Delete selected save");
        label(p,48,y+4,i==s->vmu_action_selected?WHITE:MUTED,line);
    }
    if(s->vmu_action_selected==3) {
        const struct kui_vmu_view *bulk=virtual_target?&s->vmu_collection_copy:&s->vmu_copy_all;
        snprintf(line,sizeof(line),"Total %u   Verified %u   Remaining %u",bulk->bulk_total,
            bulk->bulk_completed,bulk->bulk_remaining);
        label(p,40,334,CYAN,line);
        label(p,40,356,bulk->bulk_unverified?AMBER:MUTED,virtual_target?
            "All saves keep companion files together on a new card.":bulk->bulk_unverified?
            "Destination save unverified; inspect it before retry.":
            "Completed copies stay. A starts a fresh check before retry.");
        label(p,40,378,MUTED,virtual_target?"New backup card; assign games from Virtual VMUs.":
            "All names and space are checked; existing saves are refused.");
    } else if((s->vmu_action_selected==1 && virtual_target) || s->vmu_action_selected==4) {
        label(p,40,334,MUTED,"Virtual cards are stored on SD; browse and extract saves.");
        label(p,40,356,MUTED,s->vmu_action_selected==1?
            "Selected copy keeps this file only; companions are not inferred.":
            "A opens the managed virtual card collection.");
        label(p,40,378,MUTED,"Use Virtual VMUs > Assign games when ready.");
    } else if(s->vmu_action_selected==2) {
        label(p,40,334,MUTED,"All saves in one VMD; uses the import wizard's recovery.");
        label(p,40,356,MUTED,"Rebuilds the card layout and skips unused flash.");
        label(p,40,378,MUTED,"Save bytes are checked; the physical VMU is read only.");
    } else if(s->vmu_action_selected==6) {
        label(p,40,334,MUTED,"Exact 128 KiB copy of all 256 blocks, including free flash.");
        label(p,40,356,MUTED,"Two full reads must agree; unstable free blocks refuse.");
        label(p,40,378,MUTED,"Use saves to one file when only your saves are needed.");
    } else {
        label(p,40,334,MUTED,"Back up saves to one file keeps every save together.");
        label(p,40,356,MUTED,"Delete / copy checks the save and asks before writing.");
        label(p,40,378,MUTED,"Copy refuses existing names on the destination VMU.");
    }
    const struct kui_app_status *status=v->app_status?v->app_status:&s->vmu.status;
    if(virtual_target && (s->vmu_action_selected==1 || s->vmu_action_selected==3)) {
        if(!v->app_status) status=&s->vmu_collection_copy.status;
        label(p,40,400,status->complete&&!status->passed?AMBER:CYAN,s->vmu_collection_copy_stored?
            "Backup card saved; assign games from Virtual VMUs.":status->message);
    } else label(p,40,400,status->complete&&!status->passed?AMBER:CYAN,status->message);
}
/* Keep complete operation messages visible without crowding the dashboard.
 * Three short lines fit above the footer, including a full 127-byte error. */
static unsigned recovery_outcome(struct paint *p,const char *message,uint16_t color) {
    unsigned lines=0;
    while(message && *message && lines<3) {
        while(*message==' ')++message;
        char text[160];snprintf(text,sizeof(text),"%s",message);
        size_t count=strlen(text),take=fitting_bytes(p,text,568u);
        if(take<count) {
            size_t space=take;while(space && text[space-1]!=' ')--space;
            if(space)take=space-1;
            text[take]=0;
        }
        if(!take)break;
        label(p,40,370+lines*15,color,text);++lines;message+=take;
    }
    return lines;
}
static void salvage(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_app_status *status=v->app_status;
    bool diagnostic=v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_SAVED_READS ||
        v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_G1_MODE ||
        v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_REVALIDATE;
    bool trial_result=(v->salvage_control_trial || v->salvage_read_trial || v->salvage_speed_probe || diagnostic) &&
        s->salvage_trial_result && status && status->complete;
    bool showing=v->busy || trial_result;
    title(p,40,108,showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_SAVED_READS?
        "Saved repair read comparison":showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_G1_MODE?
        "Direct G1 drive settings":showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_REVALIDATE?
        "Saved salvage revalidation":showing && v->salvage_speed_probe?
        "Drive speed support probe":showing && v->salvage_read_trial?
        "Recovery read comparison":showing?"Disc recovery":"Recover a damaged disc");
    if(showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_SAVED_READS) {
        label(p,40,138,MUTED,"Read-only SD test; saved repairs remain blocked");
    } else if(showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_G1_MODE) {
        label(p,40,138,MUTED,"Bypass BIOS; verify mode requests and restoration");
    } else if(showing && v->salvage_diagnostic==KUI_SALVAGE_DIAGNOSTIC_REVALIDATE) {
        label(p,40,138,MUTED,"Full saved-data check; recovery starts separately");
    } else if(showing && v->salvage_speed_probe) {
        label(p,40,138,MUTED,"Read-only disc test; saved recovery jobs unchanged");
    } else if(showing && v->salvage_read_trial) {
        label(p,40,138,MUTED,"Up to 16 sectors; four approaches; current drive settings");
    } else if((v->busy || trial_result) && v->salvage_control_trial) {
        label(p,40,138,MUTED,"Bounded trial: up to 8 sectors; fixed comparison profiles");
    } else if(v->busy && s->salvage_details && (s->salvage_drive_options.speed || s->salvage_drive_options.retries)) {
        char requested[96];
        snprintf(requested,sizeof(requested),"Requested speed: %s; drive retries: %s",
            kui_drive_speed_name(s->salvage_drive_options.speed),
            kui_drive_retry_name(s->salvage_drive_options.retries));
        label(p,40,138,MUTED,requested);
    } else if(showing) label(p,40,138,MUTED,v->disc_title && v->disc_title[0]?v->disc_title:
        v->inserted_title && v->inserted_title[0]?v->inserted_title:"Recovery keeps checked data and retries missing sectors.");
    if((v->busy || trial_result) && status) {
        panel(p,32,160,576,240,PANEL);
        if(diagnostic || v->salvage_read_trial || v->salvage_speed_probe || v->salvage_control_trial || s->salvage_details) {
            app_status(p,status,v->busy,170);
            unsigned count=status->line_count<KUI_APP_LINES?status->line_count:KUI_APP_LINES;
            bool compact=v->salvage_read_trial || v->salvage_speed_probe || diagnostic;
            unsigned limit=compact?9u:7u,spacing=compact?19u:23u;
            for(unsigned i=0;i<count && i<limit;i++) label(p,40,224+i*spacing,MUTED,status->lines[i]);
        } else {
            label(p,40,170,MUTED,"Collection / saved-data check progress");
            app_status(p,status,v->busy,194);
            const struct kui_salvage_dashboard *saved=&s->salvage_dashboard;
            char text[96];
            if(saved->known && saved->counts_known) {
                snprintf(text,sizeof(text),"Repairs saved: %lu",(unsigned long)saved->recovered);
                label(p,40,258,WHITE,text);
                snprintf(text,sizeof(text),"Sectors still unresolved: %lu",(unsigned long)saved->remaining);
                label(p,40,288,WHITE,text);
            } else {
                label(p,40,258,WHITE,"Checking the matching disc and saved recovery job.");
                label(p,40,288,MUTED,"Repair counts appear after saved progress is checked.");
            }
            label(p,40,336,MUTED,"Copied data and checked repairs are counted separately.");
            label(p,40,364,CYAN,"B stops safely and keeps saved progress.");
            label(p,40,384,MUTED,"Y shows sector addresses and detailed read results.");
        }
        return;
    }
    const struct kui_salvage_dashboard *saved=&s->salvage_dashboard;
    const char *disc=saved->known && saved->title[0]?saved->title:
        v->inserted_title && v->inserted_title[0]?v->inserted_title:"Insert the disc you want to recover";
    label(p,40,140,CYAN,disc);
    panel(p,32,160,576,66,PANEL);
    char summary[112];
    if(saved->known && saved->counts_known) {
        snprintf(summary,sizeof(summary),"Repairs saved: %lu     Sectors remaining: %lu",
            (unsigned long)saved->recovered,(unsigned long)saved->remaining);
        label(p,48,170,WHITE,summary);
    } else label(p,48,170,WHITE,saved->known?"Saved job found; its data is checked when work starts.":
        "Saved progress is checked when you continue.");
    label(p,48,198,v->drive_reset_required || (saved->known && saved->blocked) || (status && status->errors)?AMBER:MUTED,
        v->drive_reset_required?"The drive needs a restart before recovery can continue.":
        status && status->errors?"The last recovery attempt ended with an error; see below.":
        saved->known && saved->blocked?"Check saved progress before continuing recovery.":
        status && status->stopped?"Stopped safely; saved progress is kept.":
        saved->known?"Last checked progress; the disc and job are checked again on start.":
        "Continue finds the matching job and keeps its saved progress.");
    const char *names[]={saved->known && saved->blocked?"Check saved progress":"Continue recovery",
        "Start a new recovery","Recovery options","Diagnostics"};
    for(unsigned i=0;i<KUI_SHELL_RECOVERY_COUNT;i++) {
        unsigned y=240+i*32;panel(p,32,y,576,27,i==s->salvage_selected?SELECTED:PANEL);
        label(p,48,y+6,i==s->salvage_selected?WHITE:MUTED,names[i]);
    }
    static const char *const help[][2]={
        {"Continue collecting data, then retry the remaining sectors.","Your saved repairs and existing recovery job are kept."},
        {"Start a separate recovery job for the inserted disc.","Existing recovery jobs are kept; confirmation follows."},
        {"Set drive retries, recovery passes and final verification.","Advanced recovery actions are here too."},
        {"Check saved progress or investigate drive and SD problems.","Tests explain their scope before they start."}
    };
    unsigned selected=s->salvage_selected<KUI_SHELL_RECOVERY_COUNT?s->salvage_selected:0;
    if(v->drive_reset_required) {
        recovery_outcome(p,"Restart the console before continuing recovery. Your saved progress is kept.",AMBER);
    } else if(status && (status->complete || status->stopped || status->errors) && status->message[0]) {
        unsigned lines=recovery_outcome(p,status->message,status->stopped?MUTED:status->errors?AMBER:status->passed?CYAN:AMBER);
        if(status->passed && !status->errors && !status->stopped && status->line_count>4 && lines<3)
            label(p,40,370+lines*15,CYAN,status->lines[4]);
    } else if(selected==KUI_SHELL_RECOVERY_CONTINUE && saved->known && saved->blocked) {
        label(p,40,380,CYAN,"Saved progress needs verification before recovery.");
        label(p,40,398,MUTED,"Review the estimated duration before starting the check.");
    } else {
        label(p,40,380,CYAN,help[selected][0]);label(p,40,398,MUTED,help[selected][1]);
    }

}
static void salvage_options(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Recovery options");
    label(p,40,138,MUTED,"Settings apply when recovery starts; changing them starts no reads.");
    const char *names[]={"Firmware retries","Recovery pass limit","Verify completed files","Read speed",
        "Skip next unread range","Return to recovery"};
    for(unsigned i=0;i<KUI_SHELL_RECOVERY_OPTIONS_COUNT;++i) {
        unsigned y=164+i*27;panel(p,32,y,576,24,i==s->salvage_options_selected?SELECTED:PANEL);
        label(p,48,y+4,i==s->salvage_options_selected?WHITE:MUTED,names[i]);
        if(i==KUI_SHELL_RECOVERY_RETRIES)label(p,460,y+4,CYAN,kui_drive_retry_name(s->salvage_drive_options.retries));
        if(i==KUI_SHELL_RECOVERY_SPEED)label(p,460,y+4,CYAN,kui_drive_speed_name(s->salvage_drive_options.speed));
        if(i==KUI_SHELL_RECOVERY_VERIFY)label(p,548,y+4,CYAN,s->salvage_verify_files?"On":"Off");
        if(i==KUI_SHELL_RECOVERY_PASSES) {
            char value[24];if(s->salvage_passes)snprintf(value,sizeof(value),"%u",s->salvage_passes);
            else snprintf(value,sizeof(value),"Until stopped");
            label(p,460,y+4,CYAN,value);
        }
    }
    static const char *const help[][3]={
        {"The drive's own decoding retries for each read command.","Recovery passes retry the remaining sectors separately.","Requested settings are checked when recovery starts."},
        {"How many sweeps to make through unresolved sectors.","Until stopped keeps trying until complete or you press B.","Each sweep retains repairs that pass their checks."},
        {"After all sectors recover, read back every saved track.","This takes extra time and checks the stored files.","Catalogue comparisons remain separate from saved-byte checks."},
        {"Optional: some drives ignore requested speed changes.","A requested speed is not a measured physical speed.","Leave this unchanged unless testing your drive."},
        {"Advanced: continue past up to 32 uncommitted sectors.","They remain unresolved and need later disc recovery.","Requires confirmation; restart first if the drive requires it."},
        {"Return with these choices ready for recovery.","Choices reset when the console restarts.","Drive settings are restored when recovery stops safely."}
    };
    unsigned selected=s->salvage_options_selected<KUI_SHELL_RECOVERY_OPTIONS_COUNT?s->salvage_options_selected:0;
    for(unsigned i=0;i<3;++i)label(p,40,342+i*24,i?MUTED:CYAN,help[selected][i]);
}
static void salvage_drive(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Recovery diagnostics");
    label(p,40,138,MUTED,"Saved-data checks and optional drive tests.");
    const char *names[]={"Recovery read comparison","Full saved progress check","Saved read comparison","Drive settings trial",
        "Speed support test","Direct G1 probe","Return to recovery"};
    for(unsigned i=0;i<KUI_SHELL_RECOVERY_DIAGNOSTICS_COUNT;++i) {
        unsigned y=164+i*24;panel(p,32,y,576,22,i==s->salvage_drive_selected?SELECTED:PANEL);
        label(p,48,y+4,i==s->salvage_drive_selected?WHITE:MUTED,names[i]);
    }
    static const char *const help[][3]={
        {"Try four read approaches on up to 16 unresolved sectors.","Checked repairs are saved; B stops safely.","Current drive settings; ten-minute soft limit after checks."},
        {"Check the journal, repair records and every saved track byte.","A full pass can unblock consistent saved progress.","May take 40-50 minutes for a GD-ROM; confirmation follows."},
        {"Compare saved repair reads using four SD transfer profiles.","Saved job files are read-only; this cannot unblock recovery.","Send the saved diagnostic report when it finishes."},
        {"Compare recovery settings on up to 8 unresolved sectors.","Checked repairs are saved; active reads finish before Stop.","Fixed profiles and a five-minute soft limit."},
        {"Test speed settings through the BIOS and restore them.","No saved job is needed or changed; no sectors are repaired.","Read times alone do not establish physical drive speed."},
        {"Test mode commands directly over G1, bypassing the BIOS.","Checks accepted settings and original restoration.","No sector repairs or saved recovery job changes."},
        {"Return to the recovery dashboard.","Starting recovery remains a separate action.","Keep reports when investigating an error."}
    };
    unsigned selected=s->salvage_drive_selected<KUI_SHELL_RECOVERY_DIAGNOSTICS_COUNT?s->salvage_drive_selected:0;
    for(unsigned i=0;i<3;++i)label(p,40,342+i*24,i?MUTED:CYAN,help[selected][i]);
}

static void system_tools(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_app_status *status=v->app_status;
    unsigned n=status?status->line_count:0;
    if(n>KUI_APP_LINES) n=KUI_APP_LINES;
    if(s->system_detail_page) {
        const unsigned rows=8;
        unsigned first=s->system_detail_page==2 && n>rows?n-rows:0;
        title(p,40,108,s->system_compare_path[0]?
            (s->system_compare_bios?"BIOS comparison":"Flash comparison"):"System hardware");
        words(p,40,138,608,MUTED,s->system_compare_path[0]?s->system_compare_path:"Read-only inspection",false);
        if(status && status->errors) label(p,40,162,AMBER,status->message);
        else app_status(p,status,v->busy,162);
        panel(p,32,202,576,204,PANEL);
        for(unsigned i=first;i<n && i<first+rows;i++)
            words(p,40,212+(i-first)*24,594,i<2?WHITE:MUTED,status->lines[i],false);
        list_scrollbar(p,600,206,196,first,rows,n);
        return;
    }
    title(p,40,108,"System tools");
    words(p,40,138,608,MUTED,s->system_compare_path[0]?s->system_compare_path:
        "Inspect hardware, save backups or compare with SD images.",false);
    const char *names[]={"Inspect system hardware","Back up settings flash","Back up visible BIOS bank",
        "Restart console","Compare settings flash with SD image","Compare visible BIOS with SD image"};
    for(unsigned i=0;i<6;i++) {
        unsigned y=160+i*27;panel(p,32,y,576,24,i==s->tools_selected?SELECTED:PANEL);
        label(p,48,y+3,i==s->tools_selected?WHITE:MUTED,names[i]);
    }
    app_status(p,status,v->busy,330);
    if(n) {
        for(unsigned i=n>2?n-2:0;i<n;i++) label(p,40,374+(i-(n>2?n-2:0))*18,MUTED,status->lines[i]);
    }
}
static void vmu_restore(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"VMU backups on SD");
    label(p,360,112,MUTED,"A-Z   Newest copy first");
    const struct kui_vmu_backup_entry *selected=selected_backup(s);
    char line[112],range[48];vmu_range(range,sizeof(range),"Backups",s->backup_page,s->backups.count,s->backups.total);
    snprintf(line,sizeof(line),"Target VMU %c%u   %s",'A'+s->restore_slot/2,s->restore_slot%2+1,range);
    label(p,40,134,CYAN,line);
    if(selected && selected->games[0]) {
        const char *group=selected->games;
        unsigned width=word_width(p,group,false);
        if(40+word_width(p,line,false)+12+width<=600) label(p,600-width,134,MUTED,group);
    }
    label(p,40,154,v->busy?MUTED:WHITE,"X Refresh   Y Import save   START Page");
    label(p,48,175,MUTED,"Game or VMU image");
    label(p,298,175,MUTED,"Folder");
    label(p,386,175,MUTED,"SD backup time");
    panel(p,32,190,576,178,PANEL);
    unsigned count=s->backups.count<KUI_VMU_ROWS?s->backups.count:KUI_VMU_ROWS;
    if(!count) label(p,48,206,MUTED,v->busy?"Reading backups...":"No compatible backups on this page.");
    for(unsigned i=0;i<count;i++) {
        unsigned y=196+i*21;
        const struct kui_vmu_backup_entry *e=&s->backups.entries[i];
        if(i==s->backup_selected) panel(p,40,y,544,21,SELECTED);
        uint16_t ink=i==s->backup_selected?WHITE:MUTED;
        words(p,48,y+1,290,ink,e->titles[0]?e->titles:e->name,false);
        words(p,298,y+1,378,ink,e->folder,false);
        bool dated=e->label[0] && strcmp(e->label,"Time unknown");
        words(p,386,y+1,584,dated?ink:AMBER,dated?e->label:"Time unknown",false);
    }
    vmu_scrollbar(p,s->backup_page,s->backup_selected,s->backups.total);
    const struct kui_app_status *status=v->busy && v->app_status?v->app_status:&s->backups.status;
    if(selected) {
        const char *leaf=strrchr(selected->path,'/');
        snprintf(line,sizeof(line),"%s   %.15s/%.80s",backup_image(selected->path)?"VMU image":"Save file",
            selected->folder,leaf?leaf+1:selected->name);
        label(p,40,378,MUTED,line);
    } else label(p,40,378,MUTED,"VMD: browse / extract. Existing names are refused on restore.");
    bool failed=status->errors || status->stopped || (status->complete && !status->passed);
    if(!v->busy && !failed && selected && selected->contents[0])
        label(p,40,398,AMBER,selected->contents);
    else label(p,40,398,failed?AMBER:CYAN,status->message);
}
static void vmu_collection(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Virtual VMUs");
    char line[112],range[48];
    vmu_range(range,sizeof(range),"Cards",s->vmu_collection_page,s->vmu_collection.count,s->vmu_collection.total);
    snprintf(line,sizeof(line),"%s   Select a card to see games and saves",range);
    label(p,40,138,CYAN,line);
    label(p,40,160,v->busy?MUTED:WHITE,"A Open card   X Card actions   Y Refresh");
    panel(p,32,190,576,178,PANEL);
    unsigned count=s->vmu_collection.count<KUI_VMU_ROWS?s->vmu_collection.count:KUI_VMU_ROWS;
    if(!count) label(p,48,206,MUTED,v->busy?"Reading virtual cards...":"No virtual VMUs yet. Import saves to begin.");
    for(unsigned i=0;i<count;i++) {
        unsigned y=196+i*21;
        const struct kui_vmu_backup_entry *e=&s->vmu_collection.entries[i];
        if(i==s->vmu_collection_selected) panel(p,40,y,544,21,SELECTED);
        char card_name[160];
        if(e->custom_label && e->titles[0]) snprintf(card_name,sizeof(card_name),"%s - %.100s",e->label,e->titles);
        else snprintf(card_name,sizeof(card_name),"%s",e->label[0]?e->label:e->name);
        words(p,52,y+1,424,i==s->vmu_collection_selected?WHITE:MUTED,card_name,false);
        if(!e->readable) snprintf(line,sizeof(line),"Unavailable");
        else snprintf(line,sizeof(line),"%s | %u free",e->folder,e->free_blocks);
        words(p,432,y+1,584,e->readable?MUTED:AMBER,line,false);
    }
    vmu_scrollbar(p,s->vmu_collection_page,s->vmu_collection_selected,s->vmu_collection.total);
    const struct kui_app_status *status=v->app_status?v->app_status:&s->vmu_collection.status;
    if(!v->busy && s->vmu_virtual_delete_status.passed && s->vmu_virtual_delete_status.message[0] &&
       s->vmu_collection.status.passed) {
        label(p,40,378,CYAN,s->vmu_virtual_delete_status.message);
        label(p,40,396,MUTED,"Open a card to continue.");
    } else if(count && s->vmu_collection_selected<count) {
        const struct kui_vmu_backup_entry *e=&s->vmu_collection.entries[s->vmu_collection_selected];
        if(!e->readable) {label(p,40,378,AMBER,e->games);label(p,40,396,MUTED,"X Card actions / Details shows the storage path.");}
        else {
            char context[224];
            snprintf(context,sizeof(context),e->users?"Used by: %s":"%s",e->users?e->titles:
                e->active?"No game assignments":"Backup snapshot; assign games to create an active copy");
            label(p,40,378,CYAN,context);
            if(e->contents[0]) snprintf(context,sizeof(context),"Contains: %s",e->contents);
            else snprintf(context,sizeof(context),"%s",e->free_blocks==200u?"Contains: Empty card":"Contains: Save files; open the card for filenames");
            label(p,40,396,MUTED,context);
        }
    } else {
        label(p,40,378,status->complete&&!status->passed?AMBER:CYAN,status->message);
        label(p,40,396,MUTED,"Open a card to view saves, rename it or choose games.");
    }
}
static void vmu_card(struct paint *p,const struct kui_shell *s) {
    const struct kui_vmu_backup_entry *card=&s->vmu_card;
    title(p,40,108,s->vmu_card_details?"Virtual VMU / Details":"Virtual VMU");
    label(p,40,140,CYAN,card->label[0]?card->label:card->name);
    char line[224];
    if(s->vmu_card_details) {
        label(p,40,178,MUTED,"Storage path");
        path_words(p,40,200,608,WHITE,card->path);
        snprintf(line,sizeof(line),"Storage ID: %s   Type: %s",card->folder,
            card->active?"Active game card":"Saved backup card");
        label(p,40,232,MUTED,line);
        char identity[33];for(unsigned i=0;i<16;i++) snprintf(identity+2*i,3,"%02x",card->identity[i]);
        snprintf(line,sizeof(line),"Card identity: %s",identity);label(p,40,256,MUTED,line);
        label(p,40,286,MUTED,"Assigned game product numbers");
        for(unsigned i=0;i<3;i++) {
            size_t offset=i*64u,n=strlen(card->games);
            if(offset>=n) break;
            snprintf(line,sizeof(line),"%.64s",card->games+offset);label(p,40,310+i*20,MUTED,line);
        }
        label(p,40,390,MUTED,"These identifiers describe the card; browsing never changes saves.");
        return;
    }
    if(s->vmu_card_loading) {
        label(p,40,180,MUTED,"Checking this card and its game assignments...");
    } else if(!card->readable) {
        label(p,40,180,AMBER,"This card is unavailable.");
        label(p,40,208,MUTED,card->games[0]?card->games:"Refresh Virtual VMUs to check it again.");
    } else {
        snprintf(line,sizeof(line),"%u free blocks   |   %s",card->free_blocks,
            card->active?"Game card":"Backup card");
        label(p,40,172,WHITE,line);
        if(card->users) snprintf(line,sizeof(line),"Used by %u game%s",card->users,card->users==1?"":"s");
        else snprintf(line,sizeof(line),"%s",card->active?"No game assignments yet.":
            "Assign games to create a shared card from this backup.");
        label(p,40,198,MUTED,line);
    }
    const char *names[]={"View saves","Games using this card","Rename card","Assign games","Details","Delete card"};
    for(unsigned i=0;i<KUI_SHELL_VMU_CARD_ACTIONS;i++) {
        unsigned y=226+i*26;bool available=!s->vmu_card_loading && (card->readable || i==KUI_SHELL_VMU_CARD_DETAILS);
        panel(p,32,y,576,25,s->vmu_card_selected==i?SELECTED:PANEL);
        label(p,48,y+5,available?(s->vmu_card_selected==i?WHITE:CYAN):MUTED,names[i]);
    }
    const struct kui_app_status *delete_status=&s->vmu_virtual_delete_status;
    label(p,40,396,delete_status->errors?AMBER:MUTED,delete_status->message[0]?delete_status->message:
        !card->active?"Backup snapshot: assign a game to edit individual saves.":s->vmu_emulation_known && !s->vmu_emulation_enabled?
        "Virtual VMU is Off; browsing, renaming and imports remain available.":
        "Game compatibility is checked when the game launches.");
}
static void vmu_image(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,s->vmu_image_collection?"Virtual VMU / Saves":"VMU backup / Saves");
    char range[48];vmu_range(range,sizeof(range),"Saves",s->vmu_image_page,s->vmu_image.count,s->vmu_image.total);
    words(p,40,138,258,CYAN,range,false);
    words(p,270,138,608,MUTED,s->vmu_image_collection?
        (s->vmu_card.label[0]?s->vmu_card.label:s->vmu_card.name):s->vmu_image_path,false);
    const struct kui_vmu_view *image=&s->vmu_image;
    bool browse_only=image->present && !image->copy_ready;
    label(p,40,160,v->busy?MUTED:WHITE,browse_only?"A Refresh   Browse only":s->vmu_image_collection && s->vmu_card.active?
        "A Refresh   X Extract selected   Y Extract all   R Delete save":
        "A Refresh   X Extract selected   Y Extract all");
    panel(p,32,190,576,178,PANEL);
    unsigned count=image->count<KUI_VMU_ROWS?image->count:KUI_VMU_ROWS;
    if(!count) label(p,48,206,MUTED,v->busy?"Reading card image...":
        image->present?"No saves on this page.":"Image not loaded. Press A to check again.");
    vmu_save_rows(p,image,s->vmu_image_page,s->vmu_image_selected);
    const struct kui_app_status *status=v->app_status?v->app_status:&image->status;
    const struct kui_app_status *deleted=&s->vmu_virtual_delete_status;
    if(deleted->complete && deleted->message[0] && (!deleted->passed || (!v->busy &&
       image->status.passed && !image->status.errors))) status=deleted;
    /* The list owns y378 for the filename and size. Give results their own line. */
    const char *hint=browse_only?"Extraction and deletion disabled.":!s->vmu_image_collection || !image->present?
        "Extracts verified SD backups only.":s->vmu_card.active?
        "R checks the selected save before asking for confirmation.":
        "Backup snapshot: assign a game to edit individual saves.";
    label(p,40,398,status->errors || (status->complete && !status->passed)?AMBER:CYAN,
        status->message[0]?status->message:hint);
}
static void vmu_import(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Import save to SD");
    words(p,40,138,608,CYAN,s->vmu_import_path,false);
    const struct kui_vmu_view *imported=&s->vmu_import;
    char line[120];
    if(imported->count) snprintf(line,sizeof(line),"%s   %lu bytes / %lu blocks",imported->entries[0].name,
        (unsigned long)imported->entries[0].bytes,(unsigned long)((imported->entries[0].bytes+511u)/512u));
    else snprintf(line,sizeof(line),"Checking the external save and original metadata...");
    label(p,40,160,MUTED,line);
    panel(p,32,184,576,184,PANEL);
    if(s->vmu_import_staged) {
        label(p,48,198,CYAN,"Verified SD backup:");
        words(p,48,224,592,WHITE,imported->backup_path,false);
        label(p,48,256,MUTED,"No VMU was written.");
        label(p,48,282,MUTED,"Restore separately from the SD backups list.");
        label(p,48,316,MUTED,"B opens the refreshed backup list.");
    } else {
        unsigned count=imported->status.line_count<KUI_APP_LINES?imported->status.line_count:KUI_APP_LINES;
        for(unsigned i=0;i<count && i<8;i++) label(p,48,194+i*21,MUTED,imported->status.lines[i]);
        if(!count) label(p,48,202,MUTED,v->busy?"Reading external save...":"Check the save before importing.");
    }
    const struct kui_app_status *status=v->app_status?v->app_status:&imported->status;
    label(p,40,378,status->errors || (status->complete&&!status->passed)?AMBER:CYAN,status->message);
    label(p,40,396,MUTED,"Creates an SD backup only; restore separately from backups.");
}
static void crc_scan(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,s->scan_return==KUI_SHELL_DISC_TOOLS && s->recovery_operation==KUI_PICK_SCAN?"Verify a saved dump":s->recovery_operation==KUI_PICK_NEW_COPY?"Start a new repair copy":s->recovery_operation==KUI_PICK_IN_PLACE?"Repair / resume in place":s->recovery_operation==KUI_PICK_RESUME_COPY?"Repair / resume a separate copy":s->recovery_operation==KUI_PICK_REREAD?
        "Suspect-sector reread evidence":"Advanced CRC scan");
    if(s->repair_copy_review) {
        label(p,40,138,MUTED,"Source");
        path_words(p,110,138,608,CYAN,s->browse_path);
    } else words(p,40,138,608,CYAN,s->browse_path,false);
    label(p,40,160,MUTED,s->recovery_operation==KUI_PICK_NEW_COPY?"The source and previous repair jobs stay intact.":s->recovery_operation==KUI_PICK_IN_PLACE?"Targeted original-track changes; durable backups retained.":s->recovery_operation==KUI_PICK_RESUME_COPY?"Matching disc required; original dump files are read-only.":
        s->recovery_operation==KUI_PICK_REREAD?"Repeat saved-sector reads; no optical reads or dump changes.":
        "Mode1 EDC/parity + saved hashes + catalogue; no disc reads.");
    bool repair_controls=(s->recovery_operation==KUI_PICK_RESUME_COPY || s->recovery_operation==KUI_PICK_IN_PLACE || s->recovery_operation==KUI_PICK_NEW_COPY) && !v->busy && !s->confirm_repair_in_place;
    panel(p,32,repair_controls?216:190,576,repair_controls?198:214,PANEL);
    const struct kui_app_status *status=v->app_status;
    if(s->repair_copy_review) {
        label(p,48,236,WHITE,"Destination");
        label(p,48,262,CYAN,"New numbered folder under /KUI/repair/");
        label(p,48,304,WHITE,"Insert the matching disc before starting.");
        label(p,48,330,MUTED,"K-UI checks the disc before creating the copy.");
        label(p,48,366,MUTED,"B returns to Advanced without creating a job.");
    } else if(status) {
        app_status(p,status,v->busy,repair_controls?226:200);
        unsigned count=status->line_count<KUI_APP_LINES?status->line_count:KUI_APP_LINES;
        unsigned first=count>7?count-7:0;
        for(unsigned i=first;i<count;i++) label(p,40,(repair_controls?276:250)+(i-first)*20,MUTED,status->lines[i]);
    } else label(p,40,repair_controls?230:204,MUTED,repair_controls?
        "A begins repair; B returns to Advanced.":"Ready to scan this dump; missing hashes are not a match.");
    if(repair_controls) {
        char passes[96];
        if(s->salvage_passes)snprintf(passes,sizeof(passes),"Recovery passes: %u   LEFT/RIGHT changes",s->salvage_passes);
        else snprintf(passes,sizeof(passes),"Recovery passes: Until stopped   LEFT/RIGHT changes");
        label(p,40,180,CYAN,passes);
        label(p,40,198,s->recovery_operation!=KUI_PICK_IN_PLACE && s->repair_saved_identity?AMBER:MUTED,s->recovery_operation==KUI_PICK_IN_PLACE?
            "Original identity required; use Copy for saved anchors":s->repair_saved_identity?
            "Identity fallback: saved anchors enabled   X disables":
            "Identity: original samples   X allows saved anchors");
    }
}
static void app_confirmation(struct paint *p,const struct kui_shell *s) {
    box(p,32,154,576,262,NAVY);panel(p,48,160,544,228,PANEL);box(p,52,164,536,4,PINK);
    if(s->confirm_repair_in_place) {
        label(p,72,188,WHITE,"REPAIR THIS DUMP IN PLACE?");
        path_words(p,72,220,560,CYAN,s->browse_path);
        label(p,72,250,MUTED,"Changes only recorded damaged sectors in this dump.");
        label(p,72,276,MUTED,"Original sectors and repair evidence are retained.");
        label(p,72,302,AMBER,"B stops and keeps checked progress for Resume.");
        label(p,72,334,CYAN,"A Repair in place");
    } else if(s->confirm_salvage_check) {
        label(p,72,188,WHITE,"CHECK ALL SAVED RECOVERY DATA?");
        label(p,72,222,MUTED,"Checks the journal, repair records and saved tracks.");
        label(p,72,248,MUTED,"Every saved track byte is read twice and compared.");
        label(p,72,276,AMBER,"Allow roughly 40-50 minutes for a full GD-ROM.");
        label(p,72,302,MUTED,"B stops safely. An incomplete check keeps recovery blocked.");
        label(p,72,328,MUTED,"After a pass, continue recovery as a separate action.");
        label(p,72,356,CYAN,"A Start full check");
    } else if(s->confirm_salvage) {
        char line[96];
        if(s->confirm_salvage_defer) {
            label(p,72,188,WHITE,"RESUME PAST THE NEXT RANGE?");
            label(p,72,222,MUTED,"Keeps the committed prefix of the latest matching job.");
            label(p,72,248,MUTED,"Marks its next range (up to 32 uncommitted sectors)");
            label(p,72,274,MUTED,"as unresolved zeros, then continues collection.");
            label(p,72,300,AMBER,"Missing sectors need later optical repair.");
            label(p,72,328,MUTED,"If drive reset is required, restart the console first.");
            label(p,72,356,CYAN,"A Resume past range");
        } else {
            label(p,72,188,WHITE,"START A NEW DISC RECOVERY?");
            label(p,72,222,MUTED,"Collects readable data and keeps existing recovery jobs.");
            label(p,72,248,MUTED,"Records missing sectors so they can be retried later.");
            if(s->salvage_passes) snprintf(line,sizeof(line),"Then retries holes for up to %u recovery passes.",s->salvage_passes);
            else snprintf(line,sizeof(line),"Then retries holes until resolved or you press B.");
            label(p,72,276,CYAN,line);
            label(p,72,302,AMBER,"Unresolved holes stay incomplete; B stops safely.");
            label(p,72,328,MUTED,s->salvage_verify_files?
                "After recovery: full readback and catalogue check.":
                "After recovery: catalogue check; saved readback off.");
            label(p,72,356,CYAN,"A Start recovery");
        }
    } else if(s->confirm_wifi_update) {
        char line[96],bytes[16];
        const struct kui_wifi_firmware *f=&s->wifi.firmware;
        kui_files_size_text(bytes,f->bytes);
        label(p,72,188,WHITE,"UPDATE WI-FI FIRMWARE?");
        snprintf(line,sizeof(line),"%s firmware %.32s (%s)",kui_wifi_chip_text(f->chip),f->version,bytes);
        label(p,72,218,CYAN,line);
        words(p,72,244,568,MUTED,f->path,false);
        label(p,72,270,MUTED,"The checked image will be installed on the Wi-Fi board.");
        label(p,72,294,MUTED,"Keep the console powered on while it finishes.");
        label(p,72,318,MUTED,"Saved Wi-Fi settings are kept. The board will restart.");
        label(p,72,350,CYAN,"A Update firmware");
    } else if(s->confirm_wifi_forget) {
        char line[96];
        label(p,72,188,WHITE,"FORGET THIS WI-FI NETWORK?");
        snprintf(line,sizeof(line),"%.32s",s->wifi.wifi.ssid[0]?s->wifi.wifi.ssid:"The saved network");
        label(p,72,222,CYAN,line);
        label(p,72,248,MUTED,"The board disconnects and drops its saved password.");
        label(p,72,276,MUTED,"Wi-Fi stays off until you join a network again.");
        label(p,72,334,CYAN,"A Forget");
    } else if(s->confirm_music_clear) {
        label(p,72,188,WHITE,"CLEAR CACHED MUSIC?");
        label(p,72,226,MUTED,"Playback stops and loaded audio is released from RAM.");
        label(p,72,252,MUTED,"Your music files remain on the SD card.");
        label(p,72,278,MUTED,"Choosing a song loads it again when storage is free.");
        label(p,72,334,CYAN,"A Clear cache");
    } else if(s->confirm_vmu_history_restore) {
        label(p,72,188,WHITE,"RESTORE THIS CHECKPOINT?");
        label(p,72,226,MUTED,"Creates a new verified playable virtual card.");
        label(p,72,252,MUTED,"The current card and checkpoint stay available.");
        label(p,72,278,MUTED,"The new card becomes this game's selected version.");
        label(p,72,334,CYAN,"A Restore to new card");
    } else if(s->confirm_games_identity) {
        label(p,72,188,WHITE,"VERIFY CONTENT IDENTITY?");
        label(p,72,226,MUTED,"Reads the complete image and can take several minutes.");
        label(p,72,252,MUTED,"Matching content can retain choices after a file move.");
        label(p,72,278,MUTED,"B stops the read. Game files remain unchanged.");
        label(p,72,334,CYAN,"A Verify image");
    } else if(s->confirm_restart) {
        if(s->update_restart) {
            label(p,72,188,WHITE,"RESTART K-UI?");
            label(p,72,226,MUTED,"Loads the selected K-UI version from this SD card.");
            label(p,72,252,MUTED,"Your game readers, cards and settings stay installed.");
            label(p,72,278,MUTED,"Returns to K-UI without rebooting through the BIOS.");
            label(p,72,334,CYAN,"A Restart K-UI");
        } else {
            label(p,72,188,WHITE,"RESTART THE CONSOLE?");
            label(p,72,226,MUTED,"Closes K-UI and returns to the console BIOS.");
            label(p,72,252,MUTED,"Save any preference changes before restarting.");
            label(p,72,278,MUTED,"The inserted boot disc can start K-UI again.");
            label(p,72,334,CYAN,"A Restart");
        }
    } else if(s->confirm_vmu_virtual_delete) {
        const struct kui_shell_vmu_delete_request *r=&s->vmu_virtual_delete_request;
        char line[112];label(p,72,188,WHITE,r->whole_card?"DELETE THIS VIRTUAL CARD?":"DELETE THIS SAVE?");
        words(p,72,220,568,CYAN,r->whole_card?
            (s->vmu_card.label[0]?s->vmu_card.label:s->vmu_card.name):r->save_name,false);
        if(!r->whole_card) {
            snprintf(line,sizeof(line),"From %.48s",s->vmu_card.label[0]?s->vmu_card.label:s->vmu_card.name);
            label(p,72,246,MUTED,line);
        } else label(p,72,246,MUTED,"Removes this card and its game assignments.");
        if(s->vmu_virtual_delete_users) snprintf(line,sizeof(line),"Affects all %u assigned game%s.",
            s->vmu_virtual_delete_users,s->vmu_virtual_delete_users==1?"":"s");
        else snprintf(line,sizeof(line),"No games are assigned to this card.");
        label(p,72,274,s->vmu_virtual_delete_users>1?AMBER:MUTED,line);
        label(p,72,302,MUTED,r->whole_card?"Nonempty cards are saved to SD backups first.":
            "A full card copy goes to SD backups first.");
        panel(p,68,330,180,28,s->vmu_virtual_delete_selected==0?SELECTED:PANEL);
        panel(p,284,330,180,28,s->vmu_virtual_delete_selected==1?SELECTED:PANEL);
        label(p,80,336,s->vmu_virtual_delete_selected==0?WHITE:MUTED,"Cancel");
        label(p,296,336,s->vmu_virtual_delete_selected==1?PINK:MUTED,r->whole_card?"Delete card":"Delete save");
    } else if(s->confirm_vmu_delete || s->confirm_vmu_copy) {
        bool copy=s->confirm_vmu_copy;
        const struct kui_vmu_entry *e=s->vmu_selected<s->vmu.count?&s->vmu.entries[s->vmu_selected]:NULL;
        bool virtual_target=copy && s->vmu_copy_slot==8;
        if(virtual_target && s->vmu_collection_copy.count) e=&s->vmu_collection_copy.entries[0];
        label(p,72,188,WHITE,virtual_target?"COPY THIS SAVE TO A VIRTUAL VMU?":
            copy?"COPY THIS SAVE TO ANOTHER VMU?":"DELETE THIS SAVE FROM THE VMU?");
        char line[112];snprintf(line,sizeof(line),"%s from VMU %c%u",e?e->name:"Selected save",
            'A'+s->vmu_slot/2,s->vmu_slot%2+1);label(p,72,222,CYAN,line);
        if(virtual_target) snprintf(line,sizeof(line),"Destination Virtual VMU (new card).");
        else if(copy) snprintf(line,sizeof(line),"Destination VMU %c%u; existing names are refused.",
            'A'+s->vmu_copy_slot/2,s->vmu_copy_slot%2+1);
        else snprintf(line,sizeof(line),"The selected VMU entry will be removed after backup.");
        label(p,72,248,MUTED,line);
        label(p,72,276,MUTED,virtual_target?"Only this file is copied; assign games from Virtual VMUs.":
            "A verified SD backup is required before any write.");
        label(p,72,302,MUTED,virtual_target?"Keep the source VMU and SD connected.":copy?"Keep both VMUs connected until the result appears.":
            "Keep the VMU connected until the result appears.");
        label(p,72,334,CYAN,copy?"A Copy save":"A Delete save");
    } else if(s->confirm_vmu_copy_all) {
        bool virtual_target=s->vmu_copy_slot==8;
        label(p,72,188,WHITE,virtual_target?"COPY ALL SAVES TO A VIRTUAL VMU?":"COPY ALL SAVES TO ANOTHER VMU?");
        char line[112];
        if(virtual_target) snprintf(line,sizeof(line),"%u saves from VMU %c%u to Virtual VMU (new card)",
            s->vmu_collection_copy.bulk_total,'A'+s->vmu_slot/2,s->vmu_slot%2+1);
        else snprintf(line,sizeof(line),"%u saves from VMU %c%u to VMU %c%u",s->vmu_copy_all.bulk_total,
                'A'+s->vmu_slot/2,s->vmu_slot%2+1,'A'+s->vmu_copy_slot/2,s->vmu_copy_slot%2+1);
        label(p,72,222,CYAN,line);
        label(p,72,248,MUTED,virtual_target?"All saves and companion files stay together.":"Existing destination names are refused.");
        label(p,72,276,MUTED,virtual_target?"New backup card; assign games from Virtual VMUs.":
            "Each save needs a verified SD backup before writing.");
        label(p,72,302,MUTED,virtual_target?"Keep the source VMU and SD connected.":"Keep both VMUs connected until the result appears.");
        label(p,72,334,CYAN,"A Copy all saves");
    } else if(s->confirm_defaults) {
        label(p,72,188,WHITE,"USE DEFAULT SYSTEM PREFERENCES?");
        label(p,72,222,MUTED,"This replaces your draft with the default values.");
        label(p,72,248,MUTED,"Press A Save afterwards to apply and store them.");
        label(p,72,274,MUTED,"The console clock and ripper settings stay intact.");
        label(p,72,334,CYAN,"A Use defaults");
    } else if(s->confirm_clock) {
        const struct kui_datetime *d=&s->clock_draft;
        char line[100];snprintf(line,sizeof(line),"%04u-%02u-%02u  %02u:%02u:%02u",
            d->year,d->month,d->day,d->hour,d->minute,d->second);
        label(p,72,188,WHITE,"SET THE CONSOLE CLOCK?");
        label(p,72,222,CYAN,line);
        label(p,72,258,MUTED,"This writes the console's local hardware clock.");
        label(p,72,284,MUTED,"Previously created file dates are unchanged.");
        label(p,72,334,CYAN,"A Set clock");
    } else {
        char line[100];snprintf(line,sizeof(line),"Restore %s to VMU %c%u?",s->restore_name,
            'A'+s->restore_slot/2,s->restore_slot%2+1);
        const struct kui_app_status *preview=&s->backups.status;
        label(p,72,180,WHITE,"WRITE THIS SAVE TO THE VMU?");
        if(preview->line_count==2) {
            words(p,72,204,568,CYAN,preview->lines[0],false);
            words(p,72,226,568,MUTED,preview->lines[1],false);
        }
        words(p,72,248,568,CYAN,line,false);
        snprintf(line,sizeof(line),"SD verified   %lu blocks needed   %u free",
            (unsigned long)s->restore_bytes/512u,(unsigned)s->restore_free_blocks);
        label(p,72,270,MUTED,line);
        label(p,72,292,MUTED,"Keep the VMU inserted until verification finishes.");
        label(p,72,314,MUTED,"Existing saves are never overwritten.");
        label(p,72,346,CYAN,"A Restore save");
    }
    if(!s->confirm_vmu_virtual_delete)
        label(p,384,(s->confirm_salvage || s->confirm_salvage_check)?356:s->confirm_vmu_restore?346:334,WHITE,"B Cancel");
}
static void video_trial(struct paint *p,const struct kui_shell_view *v) {
    box(p,32,132,576,284,NAVY);
    panel(p,48,158,544,214,PANEL);box(p,52,162,536,4,PINK);
    title(p,72,180,"Keep this video mode?");
    label(p,72,220,MUTED,"A keeps it and saves preferences. B restores the old mode.");
    char line[96];snprintf(line,sizeof(line),"Restoring previous mode in %u seconds",v->video_seconds);
    label(p,72,256,AMBER,line);
    label(p,72,302,CYAN,"A Keep mode");label(p,384,302,WHITE,"B Revert");
}
static void diagnostics(struct paint *p, const struct kui_shell *s,
        const struct kui_shell_view *v) {
    title(p,40,108,"Diagnostics");
#if KUI_SCI2_RIPPER
    if(v->saving) label(p,40,138,MUTED,"Saving diagnostic report...");
    else if(v->message && v->message[0]) label(p,40,138,WHITE,v->message);
    else
#endif
    label(p,40,138,v->busy?MUTED:WHITE,"A Disc probe   X SD test   Y Save log");
    label(p,40,160,MUTED,"L Memory   R Storage tests   START Report   UP/DOWN Scroll");
    panel(p,32,190,576,190,PANEL);
    unsigned count=v->log_count<KUI_SHELL_LOG_ROWS?v->log_count:KUI_SHELL_LOG_ROWS;
    if(!count) label(p,40,204,MUTED,"Diagnostic messages appear here.");
    else for(unsigned i=0;i<count;i++)
        label(p,40,200+i*17,MUTED,v->log_lines?v->log_lines[i]:NULL);
    char line[112];
    snprintf(line,sizeof(line),"%u lines  %s%s",v->total_log_lines,
        s->scroll?"SCROLLED":"LATEST",v->log_truncated?"  Earlier lines truncated":"");
    label(p,40,392,CYAN,line);
}
static void test_recipe(char *line,size_t cap,const struct kui_storage_test_request *r) {
    if(r->preset==KUI_STORAGE_TEST_SOAK)
        snprintf(line,cap,"Soak: 16 MiB, 64 KiB chunks, %u minutes",r->soak_minutes);
    else snprintf(line,cap,"%s: %u MiB, %s KiB chunks, %u repeat%s",
        kui_storage_test_preset_name(r->preset),r->preset==KUI_STORAGE_TEST_QUICK?4:16,
        r->preset==KUI_STORAGE_TEST_QUICK?"64":"16/64/256",r->repeats,r->repeats==1?"":"s");
}
static void storage_test_confirmation(struct paint *p,const struct kui_shell *s,
        const struct kui_shell_view *v) {
    box(p,32,132,576,284,NAVY);panel(p,48,154,544,240,PANEL);
    box(p,52,158,536,4,PINK);
    label(p,64,177,WHITE,"RUN STORAGE TESTS?");
    char line[144];test_recipe(line,sizeof(line),&s->storage_test_request);
    label(p,64,207,CYAN,line);
    snprintf(line,sizeof(line),"Target: %s",v->storage_test_target?v->storage_test_target:"active storage device");
    label(p,64,232,WHITE,line);
    label(p,64,258,MUTED,"Writes a dedicated temporary test file, then rereads it.");
    label(p,64,282,MUTED,"Existing files stay intact. Music pauses during the test.");
    label(p,64,306,MUTED,"The result is saved; the temporary file is removed.");
    label(p,64,330,MUTED,"B stops safely. Keep the card connected until finished.");
    label(p,64,365,CYAN,"A Start test");label(p,384,365,WHITE,"B Cancel");
}
static void storage_test_progress(struct paint *p,const struct kui_shell_view *v) {
    const struct kui_storage_test_progress *r=v->storage_test_progress;
    title(p,40,108,"Storage tests");
    char line[144];snprintf(line,sizeof(line),"Target: %s",
        v->storage_test_target?v->storage_test_target:"active storage device");
    label(p,40,140,CYAN,line);
    panel(p,32,173,576,212,PANEL);
    title(p,48,190,v->cancel_requested?"Stopping safely...":r&&r->phase[0]?r->phase:"Preparing tests...");
    if(r) {
        unsigned pct=kui_shell_progress_tenths(r->done,r->total);
        snprintf(line,sizeof(line),"%llu / %llu KiB  (%u.%u%%)",
            (unsigned long long)(r->done/1024),(unsigned long long)(r->total/1024),pct/10,pct%10);
        label(p,48,227,WHITE,line);
        box(p,48,252,544,13,EDGE);box(p,48,252,544*pct/1000,13,CYAN);
        if(r->preset==KUI_STORAGE_TEST_SOAK)
            snprintf(line,sizeof(line),"Cycle %u  |  Elapsed %llu:%02llu  /  %llu min target",
                r->repeat,(unsigned long long)(r->elapsed_us/60000000),
                (unsigned long long)(r->elapsed_us/1000000%60),(unsigned long long)(r->target_us/60000000));
        else snprintf(line,sizeof(line),"Repeat %u / %u  |  Step %u / %u  |  Elapsed %llu:%02llu",
            r->repeat,r->repeats,r->step,r->steps,(unsigned long long)(r->elapsed_us/60000000),
            (unsigned long long)(r->elapsed_us/1000000%60));
        label(p,48,286,MUTED,line);
    }
    label(p,48,322,MUTED,"Write, flush, remount, then verify every saved byte.");
    label(p,48,348,v->cancel_requested?AMBER:MUTED,v->cancel_requested?
        "Finishing the current operation and removing the test file.":"B stops this run. Other storage actions are locked.");
    label(p,40,396,MUTED,"Read/write speeds and verification time are saved separately.");
}
static void test_rate_range(const struct kui_storage_test_result *r,uint32_t chunk,bool write,
        uint32_t *low,uint32_t *high,unsigned *count) {
    *low=UINT32_MAX;*high=0;*count=0;
    for(unsigned i=0;i<r->sample_count && i<KUI_STORAGE_TEST_SAMPLES;i++) {
        const struct kui_storage_test_sample *s=&r->samples[i];
        uint64_t us=write?s->write_us:s->read_us;
        if(s->chunk_bytes!=chunk || !s->verified || !s->bytes || !us || s->bytes>UINT64_MAX/1000000) continue;
        uint64_t value=s->bytes*1000000/us/1024;
        uint32_t rate=value>UINT32_MAX?UINT32_MAX:(uint32_t)value;
        if(rate<*low) *low=rate;
        if(rate>*high) *high=rate;
        ++*count;
    }
}
static void test_delta(char *line,size_t cap,const char *name,uint32_t rate,uint32_t baseline) {
    if(!rate || !baseline) {snprintf(line,cap,"%s n/a",name);return;}
    int64_t delta=((int64_t)rate-baseline)*1000/baseline;
    uint64_t magnitude=(uint64_t)(delta<0?-delta:delta);
    snprintf(line,cap,"%s %c%llu.%llu%%",name,delta<0?'-':'+',
        (unsigned long long)(magnitude/10),(unsigned long long)(magnitude%10));
}
static void storage_test_result(struct paint *p,const struct kui_shell *s) {
    const struct kui_storage_test_result *r=&s->storage_test_result;
    const struct kui_storage_test_result *b=&s->storage_test_history.baseline;
    char line[160];snprintf(line,sizeof(line),"Storage test #%lu  -  %s",(unsigned long)r->id,
        kui_storage_test_outcome_name(r->outcome));title(p,40,108,line);
    test_recipe(line,sizeof(line),&r->request);label(p,40,138,CYAN,line);
    if(s->storage_test_details) {
        snprintf(line,sizeof(line),"Build %.12s   Card: %.23s",r->metadata.build,
            r->request.card_label[0]?r->request.card_label:"unlabelled");label(p,40,162,WHITE,line);
        snprintf(line,sizeof(line),"%s   %.7s   Cluster %lu KiB   UI %u Hz   Music %s",
            kui_storage_test_driver_name(&r->metadata),r->metadata.filesystem,
            (unsigned long)(r->metadata.cluster_bytes/1024),r->metadata.ui_hz,
            r->metadata.music_playing?"on":"off");label(p,40,184,MUTED,line);
        snprintf(line,sizeof(line),"Elapsed %llu:%02llu   Cycles %llu   Verified %llu MiB",
            (unsigned long long)(r->elapsed_us/60000000),(unsigned long long)(r->elapsed_us/1000000%60),
            (unsigned long long)r->cycles,(unsigned long long)(r->verified_bytes/1048576));label(p,40,206,MUTED,line);
        snprintf(line,sizeof(line),"Errors %lu: CRC %lu  Timeout %lu  Rejected %lu  I/O %lu",
            (unsigned long)r->errors.total,(unsigned long)r->errors.crc_errors,
            (unsigned long)r->errors.timeout_errors,(unsigned long)r->errors.rejected_errors,
            (unsigned long)r->errors.io_errors);label(p,40,232,r->errors.total?AMBER:MUTED,line);
        snprintf(line,sizeof(line),"Last: %s / %s   Sector %lu +%lu",
            kui_storage_error_operation_name(r->errors.last_operation),
            kui_storage_error_result_name(r->errors.last_result),(unsigned long)r->errors.last_lba,
            (unsigned long)r->errors.last_count);label(p,40,254,MUTED,line);
        if(r->errors.sd_detail_valid) snprintf(line,sizeof(line),"SD CMD%u  Response 0x%02X   Filesystem error %u",
            r->errors.sd_command,r->errors.sd_response,r->fatfs_error);
        else snprintf(line,sizeof(line),"Filesystem error %u",r->fatfs_error);
        label(p,40,276,MUTED,line);
        snprintf(line,sizeof(line),"Phase %.23s   Byte offset %llu",r->failure_phase[0]?r->failure_phase:"none",
            (unsigned long long)r->failure_offset);label(p,40,298,MUTED,line);
        label(p,40,322,r->outcome==KUI_STORAGE_TEST_FAILED?AMBER:WHITE,r->message);
        label(p,40,348,MUTED,r->saved?"Saved report:":"Result could not be saved:");
        label(p,40,370,r->saved?CYAN:AMBER,r->path[0]?r->path:"No saved path");
        label(p,40,394,r->cleanup_failed?AMBER:MUTED,r->cleanup_failed?
            "Temporary file cleanup failed; see the report.":"X Summary   LEFT/RIGHT Select chunk on summary");
        return;
    }
    static const uint32_t chunks[]={16384,65536,262144};
    uint32_t chunk=r->request.preset==KUI_STORAGE_TEST_COMPARE?chunks[s->storage_test_chunk%3]:65536;
    uint32_t write=kui_storage_test_rate(r,chunk,true),read=kui_storage_test_rate(r,chunk,false);
    bool soak=r->request.preset==KUI_STORAGE_TEST_SOAK;
    uint32_t wl,wh,rl,rh;unsigned wn,rn;
    test_rate_range(r,chunk,true,&wl,&wh,&wn);test_rate_range(r,chunk,false,&rl,&rh,&rn);
    if(wn && rn) snprintf(line,sizeof(line),"%lu KiB  |  %s write %lu / read %lu KiB/s",
        (unsigned long)(chunk/1024),soak?"Aggregate":"Median",(unsigned long)write,(unsigned long)read);
    else snprintf(line,sizeof(line),"%lu KiB  |  Write n/a / read n/a",(unsigned long)(chunk/1024));
    label(p,40,166,WHITE,line);
    if(!wn || !rn) snprintf(line,sizeof(line),"No verified samples for this chunk size.");
    else if(soak) snprintf(line,sizeof(line),"Verified cycles: %llu",(unsigned long long)r->cycles);
    else if(wn>1 && rn>1) snprintf(line,sizeof(line),"n=%u   Range: write %lu-%lu / read %lu-%lu KiB/s",
        wn,(unsigned long)wl,(unsigned long)wh,(unsigned long)rl,(unsigned long)rh);
    else snprintf(line,sizeof(line),"n=1   Repeat to measure variation.");
    label(p,40,188,MUTED,line);
    snprintf(line,sizeof(line),"Verification: %s  |  Errors %lu  |  Cycles %llu",
        r->outcome==KUI_STORAGE_TEST_PASSED?"PASSED":r->outcome==KUI_STORAGE_TEST_STOPPED?"STOPPED / partial":"FAILED / incomplete",
        (unsigned long)r->errors.total,(unsigned long long)r->cycles);
    label(p,40,214,r->outcome==KUI_STORAGE_TEST_PASSED?GREEN:AMBER,line);
    snprintf(line,sizeof(line),"Run worst pause: write %lu.%lu / read %lu.%lu ms",
        (unsigned long)(r->write_latency.max_us/1000),(unsigned long)(r->write_latency.max_us%1000/100),
        (unsigned long)(r->read_latency.max_us/1000),(unsigned long)(r->read_latency.max_us%1000/100));
    label(p,40,238,MUTED,line);
    snprintf(line,sizeof(line),"Run p95 upper bound: write %lu / read %lu ms",
        (unsigned long)(((uint64_t)r->write_latency.p95_upper_us+999)/1000),
        (unsigned long)(((uint64_t)r->read_latency.p95_upper_us+999)/1000));label(p,40,260,MUTED,line);
    if(!s->storage_test_history.baseline_valid) {
        label(p,40,286,CYAN,r->saved && r->outcome==KUI_STORAGE_TEST_PASSED?
            "No baseline. Y saves this passing result as the baseline.":
            "No baseline. Choose a saved passing result in History.");
        line[0]=0;
    } else {
        snprintf(line,sizeof(line),"Baseline #%lu: %.12s / %s / %.23s",(unsigned long)b->id,
            b->metadata.build,kui_storage_test_driver_name(&b->metadata),
            b->request.card_label[0]?b->request.card_label:"unlabelled");label(p,40,286,CYAN,line);
        if(r->id==b->id) snprintf(line,sizeof(line),"This result is the saved baseline.");
        else if(!kui_storage_test_comparable(r,b)) snprintf(line,sizeof(line),
            "No comparison: recipe, filesystem/settings or outcome differ.");
        else {
            char write_delta[48],read_delta[48];
            test_delta(write_delta,sizeof(write_delta),"Write",write,kui_storage_test_rate(b,chunk,true));
            test_delta(read_delta,sizeof(read_delta),"Read",read,kui_storage_test_rate(b,chunk,false));
            snprintf(line,sizeof(line),"%s  /  %s  (matching measurement settings)",write_delta,read_delta);
        }
    }
    label(p,40,308,MUTED,line);
    snprintf(line,sizeof(line),"This run: %.12s / %s / %.23s",r->metadata.build,
        kui_storage_test_driver_name(&r->metadata),r->request.card_label[0]?r->request.card_label:"unlabelled");
    label(p,40,332,MUTED,line);
    label(p,40,356,r->saved?MUTED:AMBER,r->saved?"Saved report:":"Not saved: keep a photo of these results.");
    label(p,40,376,r->saved?CYAN:AMBER,r->path[0]?r->path:r->message);
    label(p,40,398,r->cleanup_failed?AMBER:MUTED,r->cleanup_failed?
        "Temporary file cleanup failed; see X Details.":r->request.preset==KUI_STORAGE_TEST_COMPARE?
        "LEFT/RIGHT Select chunk   X Details":"X Details shows timing, metadata and error information.");
}
static void storage_tests(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    if(v->busy && v->storage_test_progress) {storage_test_progress(p,v);return;}
    if(s->storage_test_show_result) {storage_test_result(p,s);return;}
    title(p,40,108,"Storage tests");
    bool card=s->sci2_check_available && kui_shell_storage_test_item(s,s->storage_test_selected)==9;
    const char *target=card?(s->sci2_native_check?"SCI2 SD":"SCI SD"):v->storage_test_target;
    char line[144];snprintf(line,sizeof(line),"Target: %s",target?target:"active storage device");
    label(p,40,137,CYAN,line);
    const char *names[]={"Preset","Repeats","Soak duration","Card nickname","Start test","Repeat last test","History and baseline","Advanced benchmarks","SCI async probe","SCI2 card check"};
    unsigned rows=kui_shell_storage_test_rows(s),pitch=rows==10u?22u:24u;
    for(unsigned i=0;i<rows;i++) {
        unsigned item=kui_shell_storage_test_item(s,i);
        unsigned y=156+i*pitch,top=y+(pitch-2u-KUI_SHELL_FONT_SMALL_HEIGHT)/2u;
        bool selected=i==s->storage_test_selected;
        panel(p,32,y,576,pitch-2u,selected?SELECTED:PANEL);
        if(selected) box(p,32,y+3,3,pitch-8u,PINK);
        label(p,48,top,selected?WHITE:MUTED,names[item]);
        switch(item) {
        case 0: snprintf(line,sizeof(line),"< %s >",kui_storage_test_preset_name(s->storage_test_request.preset));break;
        case 1: snprintf(line,sizeof(line),s->storage_test_request.preset==KUI_STORAGE_TEST_SOAK?"Until time target":"< %u >",s->storage_test_request.repeats);break;
        case 2: snprintf(line,sizeof(line),s->storage_test_request.preset==KUI_STORAGE_TEST_SOAK?"< %u minutes >":"Soak only",s->storage_test_request.soak_minutes);break;
        case 3: snprintf(line,sizeof(line),"%.23s",s->storage_test_request.card_label[0]?s->storage_test_request.card_label:"A Edit (optional)");break;
        case 5: snprintf(line,sizeof(line),"%s",s->storage_test_last_valid?"A Review":"No previous test");break;
        case 7: snprintf(line,sizeof(line),"bench.cfg");break;
        case 8: snprintf(line,sizeof(line),"Experimental read test");break;
        case 9: snprintf(line,sizeof(line),"Read-only comparison");break;
        default: snprintf(line,sizeof(line),"A Open");break;
        }
        words(p,350,top,594,selected?CYAN:MUTED,line,false);
    }
    if(card) label(p,40,378,WHITE,s->sci2_native_check?
        "Compare two independent SCI2 reads of the same card.":"Compare SCI and SCI2 reads on the same SD card.");
    else {
        test_recipe(line,sizeof(line),&s->storage_test_request);label(p,40,378,WHITE,line);
    }
    label(p,40,399,MUTED,v->busy?"Working... B stops safely.":card?
          "Power off before removing or swapping cards.":"Runs on the active device. Existing files are kept.");
}
static void sci2_card_check(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_app_status *r=v->app_status;
    bool done=!v->busy && r && r->complete;
    title(p,40,108,"SCI2 card check");
    label(p,40,138,CYAN,s->sci2_native_check?"Read-only check of two SCI2 sessions":"Read-only comparison of SCI and SCI2");
    panel(p,32,168,576,208,PANEL);
    if(done) {
        uint16_t ink=r->stopped?CYAN:r->passed && !r->errors?GREEN:AMBER;
        update_wrapped(p,48,176,ink,r->message);
        for(unsigned i=0;i<r->line_count && i<6u;i++)
            words(p,48,238+i*22,598,WHITE,r->lines[i],false);
    } else if(v->busy) {
        label(p,48,190,WHITE,v->cancel_requested?"Stopping safely...":
              s->sci2_native_check?"Checking the card with SCI2...":"Checking the SCI card...");
        label(p,48,222,MUTED,s->sci2_native_check?"Wait for SCI2 to release the card.":"Wait for both drivers to release the card.");
    } else {
        label(p,48,190,WHITE,"Check how SCI2 identifies your SD card.");
        label(p,48,229,MUTED,s->sci2_native_check?"SCI2 reopens the card and rereads 64 sectors.":"Each driver reads the card separately.");
        label(p,48,255,MUTED,"K-UI compares the ID, capacity, volume and data.");
        label(p,48,294,MUTED,"This check writes no files and launches no games.");
        label(p,48,336,CYAN,"Press A to begin.");
    }
    label(p,40,390,AMBER,"Power off before removing or swapping cards.");
}
static void sci_async_probe(struct paint *p,const struct kui_shell_view *v) {
    title(p,40,108,"SCI async probe");
    label(p,40,138,CYAN,"Tests whether the CPU can work during an SCI read.");
    const struct kui_app_status *r=v->app_status;
    bool result=r && r->complete;
    if(!result && !v->busy) {
        panel(p,32,174,576,225,PANEL);
        label(p,48,190,WHITE,"Read-only tests of existing sectors on the SCI card");
        label(p,48,216,MUTED,"A Quick: the same sector at slow and fast speeds.");
        label(p,48,238,MUTED,"X 60-second stress: 16 sectors spread across the card.");
        label(p,48,260,MUTED,"Y The same stress with the screen updating.");
        label(p,48,282,MUTED,"R Speed: ordinary vs async readers, and the CMD18 stream.");
        label(p,48,304,MUTED,"X and R pause screen updates; hold B to stop safely.");
        label(p,48,326,MUTED,"Only the final JSON report writes to /KUI/tests.");
        label(p,48,348,MUTED,"Normal game reads are unchanged by this experiment.");
        label(p,48,376,CYAN,"A Quick   X 60s stress   Y With screen   R Speed");
        return;
    }
    words(p,40,172,604,r && r->errors?AMBER:WHITE,v->cancel_requested?
        "Stopping safely, then checking normal read recovery...":
        r && r->message[0]?r->message:"Preparing probe...",false);
    if(result) {
        unsigned count=r->line_count<8?r->line_count:8;
        for(unsigned i=0;i<count;i++) label(p,40,220+i*23,i==6?CYAN:MUTED,r->lines[i]);
    } else if(v->sci_video_quiet) {
        label(p,40,246,MUTED,"This screen stays still until the read test finishes.");
        label(p,40,278,MUTED,"Reads, timer interrupts and controller input stay active.");
        label(p,40,310,MUTED,"Hold B to stop safely. Wait for the result screen.");
    } else {
        label(p,40,246,MUTED,"Reading baselines, then checking autonomous transfers.");
        label(p,40,278,MUTED,"Hold B to stop safely between reads and check recovery.");
        label(p,40,310,MUTED,"Keep the card connected until the result appears.");
    }
}
static void storage_test_history(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_storage_test_history *h=&s->storage_test_history;
    title(p,40,108,"Storage test history");
    label(p,40,137,MUTED,v->busy?"Reading saved results...":"Newest eight results on this storage device");
    unsigned count=h->count<KUI_STORAGE_TEST_HISTORY?h->count:KUI_STORAGE_TEST_HISTORY;
    char line[160];
    for(unsigned i=0;i<count;i++) {
        const struct kui_storage_test_result *r=&h->rows[i];
        unsigned y=158+i*24;bool selected=i==s->storage_history_selected;
        panel(p,32,y,576,22,selected?SELECTED:PANEL);
        snprintf(line,sizeof(line),"%c #%lu  %-7s  %-7s  %s  %.23s",
            h->baseline_valid && h->baseline.id==r->id?'*':' ',(unsigned long)r->id,
            kui_storage_test_preset_name(r->request.preset),kui_storage_test_outcome_name(r->outcome),
            kui_storage_test_driver_name(&r->metadata),r->request.card_label[0]?r->request.card_label:"unlabelled");
        label(p,40,y+3,selected?WHITE:MUTED,line);
    }
    if(!count && !v->busy) label(p,40,178,MUTED,"No saved test results yet. B returns to test setup.");
    if(h->baseline_valid) snprintf(line,sizeof(line),"* Baseline #%lu   %.12s / %s / %.23s",
        (unsigned long)h->baseline.id,h->baseline.metadata.build,kui_storage_test_driver_name(&h->baseline.metadata),
        h->baseline.request.card_label[0]?h->baseline.request.card_label:"unlabelled");
    else snprintf(line,sizeof(line),"Y selects a saved passing result as the baseline.");
    label(p,40,360,CYAN,line);
    if(count) {
        const struct kui_storage_test_result *r=&h->rows[s->storage_history_selected<count?s->storage_history_selected:0];
        snprintf(line,sizeof(line),"%.12s   %.7s   Cluster %lu KiB   Music %s",r->metadata.build,
            r->metadata.filesystem,(unsigned long)(r->metadata.cluster_bytes/1024),r->metadata.music_playing?"on":"off");
        label(p,40,380,MUTED,line);
    }
    label(p,40,400,MUTED,h->message[0]?h->message:"A opens rates, comparison, metadata and error details.");
}
static void confirmation(struct paint *p,const struct kui_shell *s,bool quick) {
    box(p,32,154,576,262,NAVY);
    box(p,48,160,544,180,EDGE); box(p,52,164,536,172,PANEL);
    box(p,52,164,536,4,PINK);
    label(p,72,188,WHITE,quick?"USE QUICK RESUME?":"START A NEW DUMP?");
#if KUI_SCI2_RIPPER
    if(!quick && !s->capture_network && !s->capture_cd_toc && s->draft.capture_format==KUI_CAPTURE_FORMAT_GDI) {
        label(p,72,222,AMBER,"SCI SD only: SCI2 raw GDI test");
        label(p,72,244,MUTED,"Includes scratch write and full readback.");
    } else
#endif
    {
        label(p,72,222,MUTED,quick?"Raw jobs can skip saved-prefix hash checks.":
            s->capture_cd_toc?"Single-session CD source enabled.":
            "Insert the retail GD-ROM and close the lid.");
        label(p,72,244,MUTED,quick?"Direct 2048 and repaired jobs verify saved bytes.":
            "A new folder keeps existing dumps intact.");
    }
    if(quick) label(p,72,266,AMBER,"Use Verify to detect same-size raw-job damage.");
    else {
        char label[128];snprintf(label,sizeof(label),"New folder label: %s",
            s->capture_folder_label[0]?s->capture_folder_label:"Auto (disc title)");
        words(p,72,266,568,MUTED,label,false);
    }
    if(quick) path_words(p,72,282,568,MUTED,s->capture_network?"PC volume: Automatic latest matching job":
        kui_shell_capture_job(s)[0]?s->capture_job:"Automatic latest matching job");
    label(p,72,304,CYAN,quick?"A Quick resume":"A Start capture"); label(p,368,304,WHITE,"B Cancel");
}
static void gd_message(struct paint *p,const char *text,uint16_t color) {
    /* A retained failure must fit in full, not lose its cause to ellipsis.
     * The model caps messages at127 bytes; four measured rows cover that
     * even when an unbroken word must be split. */
    size_t remaining=127u;
    for(unsigned row=0;row<4u && remaining && *text;row++) {
        while(remaining && *text==' ') {++text;--remaining;}
        char line[128];size_t n=0,space=0;
        unsigned width=0,gap=p->crisp?0u:KUI_SHELL_FONT_LETTER_SPACING;
        while(n<remaining && text[n] && n+1u<sizeof(line)) {
            unsigned char c=(unsigned char)text[n];
            line[n]=c>=32u && c<=126u?(char)c:'?';
            width+=(n?gap:0u)+kui_shell_font_advance((unsigned char)line[n],false);
            if(width>544u) break;
            if(c==' ') space=n;
            ++n;
        }
        /* Keep enough progress for all127 bytes even if a very long word
         * follows a short one. Four rows each admit at least32 glyphs. */
        if(n<remaining && text[n] && space>=32u) n=space;
        if(!n) break;
        line[n]=0;words(p,48,260u+18u*row,592,color,line,false);text+=n;remaining-=n;
    }
}
static void gd_play(struct paint *p,const struct kui_shell_view *v) {
    title(p,40,108,"GD Play");
    char line[160];snprintf(line,sizeof(line),"Inserted: %s",
        v->inserted_title&&v->inserted_title[0]?v->inserted_title:"No disc detected");
    label(p,40,138,CYAN,line);
    panel(p,32,174,576,224,PANEL);
    label(p,48,190,WHITE,"A K-UI boot");
    label(p,48,214,CYAN,"X Stock retail boot");
    label(p,48,238,CYAN,"Y Options");
    label(p,352,238,CYAN,"START Save cards");
    const struct kui_app_status *status=v->app_status;
    gd_message(p,status && status->message[0]?status->message:
        "Boot the inserted disc with your K-UI save and region options.",
        status && status->errors?AMBER:MUTED);
    if(v->busy && status && status->done) {
        snprintf(line,sizeof(line),"Read %llu KiB from disc",(unsigned long long)(status->done/1024u));
        label(p,48,328,CYAN,line);
    }
    if(status) for(unsigned i=0;i<status->line_count && i<3u;i++)
        label(p,48,346+(int)i*18,MUTED,status->lines[i]);
}
static void disc_cards(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_disc_cards_view *d=&s->disc_cards;
    bool imports=d->stage==KUI_DISC_CARDS_IMPORTS_STAGE;
    const struct kui_disc_cards_request *review=&s->disc_cards_confirm_request;
    const struct kui_disc_cards_row *chosen=&s->disc_cards_confirm_row;
    title(p,40,108,s->disc_cards_confirming?
        (review->op==KUI_DISC_CARDS_LINK?"Link this save card?":review->op==KUI_DISC_CARDS_CREATE?
         "Create a blank save card?":review->op==KUI_DISC_CARDS_DEFAULT?"Use this card by default?":"Clear the saved default?"):
        imports?"Disc / link imported card":"Disc / linked save cards");
    label(p,40,138,CYAN,d->identified && d->metadata.title[0]?kui_game_metadata_display_title(&d->metadata):
        s->disc_cards_loading?"Identifying the inserted disc...":"No identified disc");
    char line[240];
    if(d->identified) {
        snprintf(line,sizeof(line),"%s / Region %s / Version %s",d->product,
            d->metadata.region[0]?d->metadata.region:"?",d->metadata.version[0]?d->metadata.version:"?");
        words(p,40,160,s->disc_cards_confirming?608u:478u,MUTED,line,false);
        if(!s->disc_cards_confirming) {
            snprintf(line,sizeof(line),"Page %u/%u",d->page+1u,d->total?(d->total-1u)/KUI_DISC_CARDS_ROWS+1u:1u);
            label(p,486,160,MUTED,line);
        }
    }
    if(s->disc_cards_confirming) {
        panel(p,32,188,576,194,PANEL);
        bool has_card=review->op==KUI_DISC_CARDS_LINK || review->op==KUI_DISC_CARDS_DEFAULT;
        if(has_card) {
            snprintf(line,sizeof(line),"Card: %s",chosen->label[0]?chosen->label:"Unnamed save card");label(p,48,200,WHITE,line);
            char id[33];for(unsigned i=0;i<16u;i++) snprintf(id+2u*i,3,"%02X",review->identity[i]);
            snprintf(line,sizeof(line),"Card ID %s",id);label(p,48,224,MUTED,line);
            snprintf(line,sizeof(line),"%u saves / %u free blocks. %s",chosen->files,chosen->free_blocks,chosen->contents);
            words(p,48,250,592,MUTED,line,false);
        }
        if(review->op==KUI_DISC_CARDS_LINK) {
            label(p,48,282,WHITE,!chosen->link_copies?"Uses the same active card; save changes are shared.":
                chosen->active?"Creates a separate playable copy; the source is kept.":
                    "Creates a playable copy; the imported backup is kept.");
            label(p,48,306,MUTED,!chosen->link_copies?"Other games linked to this card see the same saves.":
                "Future game saves use the new copy.");
            words(p,48,350,592,MUTED,review->path,false);
        } else if(review->op==KUI_DISC_CARDS_CREATE) {
            label(p,48,206,WHITE,"Create an empty 200-block VMU for this disc.");
            label(p,48,238,MUTED,"Links to the exact disc release shown above.");
            label(p,48,270,MUTED,"Existing cards and the launch default are kept.");
            label(p,48,314,CYAN,"No game image or SD rip is required.");
        } else if(review->op==KUI_DISC_CARDS_DEFAULT) {
            label(p,48,288,WHITE,"Use this card automatically for this disc.");
            label(p,48,320,MUTED,"Other linked save versions remain available.");
        } else {
            label(p,48,206,WHITE,"Show the card picker when this disc has a choice.");
            label(p,48,238,MUTED,"Clears the saved default; all linked cards are kept.");
        }
        return;
    }
    if(d->identified && d->status.passed && !s->disc_cards_loading) {
        if(imports) label(p,40,184,MUTED,"Suggested = save text hint; review the contents before linking.");
        else label(p,40,184,CYAN,"Y Link imported card   START New blank   R Clear default");
    }
    unsigned count=d->count>KUI_DISC_CARDS_ROWS?KUI_DISC_CARDS_ROWS:d->count;
    for(unsigned i=0;i<count;i++) {
        const struct kui_disc_cards_row *row=&d->rows[i];unsigned y=207u+i*20u;
        if(i==s->disc_cards_selected) panel(p,40,y,544,20,SELECTED);
        words(p,48,y+1,462,i==s->disc_cards_selected?WHITE:MUTED,
            row->label[0]?row->label:"Unnamed save card",false);
        words(p,466,y+1,584,!row->readable?AMBER:CYAN,!row->readable?"Unavailable":
            row->is_default?"Default":row->linked?"Linked":row->suggested?"Suggested":row->active?"Active":"Backup",false);
    }
    if(!count) {
        label(p,48,230,MUTED,s->disc_cards_loading?"Reading save cards...":!d->identified?
            "X identifies the inserted disc and reads its save links.":imports?"No imported or active cards are available.":
            "No save cards are linked to this disc yet.");
        if(d->identified && !imports) label(p,48,262,MUTED,"Link an imported card or create a new blank card above.");
    }
    if(s->disc_cards_selected<count) {
        const struct kui_disc_cards_row *row=&d->rows[s->disc_cards_selected];
        snprintf(line,sizeof(line),"%u saves / %u free blocks. %s",row->files,row->free_blocks,row->contents);
        words(p,40,374,608,MUTED,line,false);
    }
    const struct kui_app_status *status=(v->busy && v->app_status)?v->app_status:&d->status;
    if(status->message[0]) words(p,40,396,608,status->errors?AMBER:MUTED,status->message,false);
    else if(d->identified) {
        snprintf(line,sizeof(line),"%u linked cards. Virtual VMU Off does not block management.",d->linked_count);
        words(p,40,396,608,MUTED,line,false);
    }
}
static void gd_options(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"GD Play / Options");
    label(p,40,140,MUTED,"Changes apply to K-UI boot.");
    const char *names[3]={"Virtual VMU","Region-free","Virtual VMU slot"};
    bool loading[3]={s->vmu_emulation_loading,s->gd_region_loading,s->vmu_emulation_loading};
    bool known[3]={s->vmu_emulation_known,s->gd_region_known,s->vmu_emulation_known};
    bool enabled[3]={s->vmu_emulation_enabled,s->gd_region_enabled,s->vmu_emulation_enabled};
    for(unsigned i=0;i<3u;i++) {
        unsigned y=174u+i*58u;panel(p,32,y,576,52,s->gd_options_selected==i?SELECTED:PANEL);
        label(p,48,y+10,WHITE,names[i]);
        label(p,480,y+10,loading[i]?MUTED:known[i]?(enabled[i]?CYAN:WHITE):AMBER,
            loading[i]?"Reading...":!known[i]?"Unknown":i==2u?
                (s->vmu_emulation_slot==KUI_GAME_VMU_SLOT_A1?"A1":"A2"):enabled[i]?"On":"Off");
        label(p,48,y+30,MUTED,i==2u?"A2 by default. Choose A1 when the game requires it.":
            i?"Allow discs from other regions.":"Use this game's save card on the SD card.");
    }
    label(p,40,350,MUTED,"Stock retail boot uses the console BIOS settings.");
    const char *notice=s->gd_options_selected==1u?s->gd_region_notice:s->vmu_emulation_notice;
    words(p,40,378,608,MUTED,notice,false);
}
static void gd_direct_confirmation(struct paint *p) {
    box(p,32,154,576,262,NAVY);
    panel(p,48,160,544,220,PANEL);box(p,52,164,536,4,PINK);
    label(p,72,188,WHITE,"TEST DIRECT PHYSICAL-DISC BOOT?");
    label(p,72,222,MUTED,"Native GD-ROM only. This closes K-UI.");
    label(p,72,246,MUTED,"Starts the disc using our new boot path.");
    label(p,72,276,AMBER,"Virtual VMU is disabled in this first boot test.");
    label(p,72,302,MUTED,"Use a physical VMU for saves. No BIOS flashing.");
    label(p,72,344,CYAN,"A Direct boot");label(p,368,344,WHITE,"B Cancel");
}
static void gd_boot_confirmation(struct paint *p) {
    box(p,32,154,576,262,NAVY);
    panel(p,48,160,544,202,PANEL);box(p,52,164,536,4,PINK);
    label(p,72,188,WHITE,"BOOT THROUGH THE CONSOLE BIOS?");
    label(p,72,224,MUTED,"Console region and autostart settings apply.");
    label(p,72,248,MUTED,"Select Play in the BIOS if the disc does not start.");
    label(p,72,282,MUTED,"This closes the current K-UI session.");
    label(p,72,322,CYAN,"A Exit to BIOS");label(p,368,322,WHITE,"B Cancel");
}
static void cd_audio(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Audio CD player");
    const struct kui_cd_audio_status *cd=&s->cd_audio;
    char line[112];snprintf(line,sizeof(line),"%u audio tracks   %s",cd->count,
        cd->paused?"PAUSED":cd->playing?"PLAYING":"STOPPED");
    label(p,40,136,CYAN,line);
    label(p,40,160,v->busy?MUTED:WHITE,"A Play track   Y Pause / resume   X Stop");
    panel(p,32,190,576,178,PANEL);
    const unsigned visible=8;
    unsigned count=cd->count<99?cd->count:99;
    unsigned first=s->cd_selected>=visible?s->cd_selected-visible+1:0;
    if(!count) label(p,48,206,MUTED,v->busy?"Reading audio CD...":"Insert an audio CD, then press R Refresh.");
    for(unsigned i=first;i<count && i<first+visible;i++) {
        unsigned y=196+(i-first)*21;
        if(i==s->cd_selected) panel(p,40,y,560,21,SELECTED);
        snprintf(line,sizeof(line),"Track %02u%s",cd->tracks[i].number,
            cd->current==cd->tracks[i].number && (cd->playing||cd->paused)?"  <":"");
        label(p,52,y+1,i==s->cd_selected?WHITE:MUTED,line);
        snprintf(line,sizeof(line),"%u:%02u",cd->tracks[i].seconds/60,cd->tracks[i].seconds%60);
        label(p,500,y+1,MUTED,line);
    }
    list_scrollbar(p,600,196,visible*21,first,visible,count);
    label(p,40,378,cd->poisoned?AMBER:CYAN,cd->message);
    label(p,40,396,MUTED,"CD playback stops before a rip or another disc operation.");
}
static void music_player(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Music Player");
    char line[160];
    snprintf(line,sizeof(line),"%s  /  %s",collection_name(v->music_collection),playback_name(v->music_mode));
    label(p,346,112,CYAN,line);
    const char *song=song_line(v);
    label(p,40,135,MUTED,v->music_playing?"Now playing":v->music_paused?"Paused":
        v->music_change_pending?"Loading":"Stopped");
    words(p,166,135,449,WHITE,song,false);
    label(p,40,155,MUTED,"Next");
    words(p,166,155,449,CYAN,v->music_next_title[0]?v->music_next_title:"-",false);
    if(v->music_duration_seconds) {
        unsigned total=v->music_duration_seconds;
        unsigned now=v->music_elapsed_seconds<total?v->music_elapsed_seconds:total;
        snprintf(line,sizeof(line),"%u:%02u / %u:%02u",now/60u,now%60u,total/60u,total%60u);
        label(p,458,135,WHITE,line);
        box(p,458,161,142,5,EDGE);
        box(p,458,161,(unsigned)((uint64_t)now*142u/total),5,CYAN);
    }
    snprintf(line,sizeof(line),"SD: %s",s->music_path);
    label(p,40,176,CYAN,line);
    panel(p,32,197,576,162,PANEL);
    unsigned count=s->music_listing.count<KUI_MUSIC_PLAYER_ROWS?s->music_listing.count:KUI_MUSIC_PLAYER_ROWS;
    if(!count) label(p,48,206,MUTED,v->busy?"Opening card...":"No folders, WAV or Ogg files on this page.");
    for(unsigned i=0;i<count;i++) {
        unsigned y=198+i*20;
        const struct kui_music_player_entry *entry=&s->music_listing.entries[i];
        const char *suffix=strrchr(entry->name,'.');
        if(i==s->music_selected) panel(p,40,y,560,20,SELECTED);
        label(p,50,y+1,entry->disabled?AMBER:MUTED,entry->directory?"DIR":suffix&&!strcasecmp(suffix,".ogg")?"OGG":"WAV");
        words(p,94,y+1,590,i==s->music_selected?WHITE:MUTED,entry->name,false);
    }
    label(p,40,359,v->busy?MUTED:WHITE,"A Play / Open   X Clear cache   Y Stop   R Refresh");
    const struct kui_app_status *status=v->app_status;
    label(p,40,378,status&&status->complete&&!status->passed?AMBER:CYAN,
        status&&status->message[0]?status->message:s->music_listing.message);
    snprintf(line,sizeof(line),"PAGE %u%s   Cached %lu.%lu MiB / 8 MiB",
        s->music_page+1,s->music_listing.has_more?" +":"",
        (unsigned long)(v->music_cache_bytes/1048576u),
        (unsigned long)((v->music_cache_bytes%1048576u)*10u/1048576u));
    label(p,40,396,MUTED,line);
}
/* Box art is already scaled to its cell; only whole rows are copied. */
static void cover_image(struct paint *p,unsigned x,unsigned y,unsigned edge,const uint16_t *pixels) {
    if(x>=640 || y>=480) return;
    unsigned rows=edge<480-y?edge:480-y,cols=edge<640-x?edge:640-x;
    for(unsigned row=0;row<rows;row++) memcpy(p->fb+(y+row)*640+x,pixels+row*edge,cols*2u);
}
static unsigned root_of(unsigned v) {
    unsigned r=0;
    while((r+1)*(r+1)<=v) ++r;
    return r;
}
static void round_spot(struct paint *p,unsigned cx,unsigned cy,unsigned radius,uint16_t color) {
    for(unsigned dy=0;dy<=2*radius;dy++) {
        unsigned off=dy>radius?dy-radius:radius-dy,dx=root_of(radius*radius-off*off);
        box(p,cx-dx,cy-radius+dy,2*dx+1,1,color);
    }
}
/* Drawn where a game has no box art yet: a disc; a folder for folders. */
static void placeholder(struct paint *p,unsigned x,unsigned y,unsigned edge,bool folder) {
    panel(p,x,y,edge,edge,PANEL);
    if(folder) {
        box(p,x+edge/5,y+edge*3/10,edge/4,edge/10,EDGE);
        box(p,x+edge/5,y+edge*2/5,edge*3/5,edge*7/20,EDGE);
        return;
    }
    round_spot(p,x+edge/2,y+edge/2,edge*3/10,EDGE);
    round_spot(p,x+edge/2,y+edge/2,edge/10,PANEL);
    round_spot(p,x+edge/2,y+edge/2,edge/30+1,EDGE);
}
/* During a page turn the page being left stays on screen unchanged. */
static unsigned shown_page(const struct kui_shell *s) {
    return s->games_turning?s->games_shown_page:s->games_page;
}
static unsigned shown_selected(const struct kui_shell *s) {
    return s->games_turning?s->games_shown_selected:s->games_selected;
}
static const char *entry_text(const struct kui_games_entry *e) {
    return e->title[0]?e->title:e->name;
}
static const uint16_t *entry_cover(const struct kui_shell *s,const struct kui_shell_view *v,unsigned i) {
    const struct kui_games_page *l=&s->games_listing;
    if(i>=l->count || i>=KUI_GAMES_ROWS || l->view!=kui_shell_games_view(s)) return NULL;
    if(i==shown_selected(s) && l->entries[i].cover)
        return v->game_selected_cover?v->game_selected_cover:v->game_covers?v->game_covers[i]:NULL;
    /* Every Compact and Gallery tile shows its own published cover. */
    if(l->view==KUI_GAMES_VIEW_COMPACT || l->view==KUI_GAMES_VIEW_GALLERY) return v->game_tile_covers[i];
    return NULL;
}
/* Letterbox a local movie in the cover's square. The 160-pixel list and flow
 * panels copy native rows. Smaller tiles reuse one nearest-neighbor column map. */
static void preview_image(struct paint *p,unsigned x,unsigned y,unsigned edge,const uint16_t *frame) {
    if(!edge || edge>KUI_COVER_LARGE || x>640-edge || y>480-edge)return;
    unsigned height=edge*KUI_PREVIEW_HEIGHT/KUI_PREVIEW_WIDTH;
    unsigned margin=(edge-height)/2;
    box(p,x,y,edge,margin,0);
    box(p,x,y+margin+height,edge,edge-margin-height,0);
    uint16_t *dest=p->fb+(y+margin)*640+x;
    if(edge==KUI_PREVIEW_WIDTH) {
        for(unsigned row=0;row<height;row++,dest+=640)
            memcpy(dest,frame+row*KUI_PREVIEW_WIDTH,KUI_PREVIEW_WIDTH*sizeof(*dest));
        return;
    }
    unsigned columns[KUI_COVER_LARGE];
    for(unsigned col=0;col<edge;col++)columns[col]=col*KUI_PREVIEW_WIDTH/edge;
    for(unsigned row=0;row<height;row++,dest+=640) {
        const uint16_t *source=frame+(row*KUI_PREVIEW_HEIGHT/height)*KUI_PREVIEW_WIDTH;
        for(unsigned col=0;col<edge;col++)dest[col]=source[columns[col]];
    }
}
static bool entry_art(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v,
        unsigned i,unsigned x,unsigned y,unsigned edge) {
    const struct kui_games_entry *entry=&s->games_listing.entries[i];
    if(v->game_preview_frame && !s->games_loading && !s->games_turning && i==s->games_selected &&
       s->games_listing.view==kui_shell_games_view(s) && !entry->directory && !entry->disabled) {
        preview_image(p,x,y,edge,v->game_preview_frame);
        return true;
    }
    const uint16_t *pixels=entry_cover(s,v,i);
    if(pixels)cover_image(p,x,y,edge,pixels);
    else placeholder(p,x,y,edge,entry->directory);
    return pixels!=NULL;
}
/* Text centred in a cell, shortened with an ellipsis when it cannot fit. */
static void centred(struct paint *p,unsigned x,unsigned y,unsigned width,uint16_t color,const char *text) {
    unsigned w=kui_shell_font_width(text,false);
    words(p,w<width?x+(width-w)/2:x,y,x+width,color,text,false);
}
/* Reserve the territory first so words() clips only the title, even on
 * narrow gallery tiles. Keep explicit tags intact when the title fits. */
static void game_row_title(struct paint *p,unsigned x,unsigned y,unsigned right,
        uint16_t ink,const struct kui_games_entry *e,bool center) {
    const char *s=entry_text(e);
    const char *tag=e->display_region==KUI_GAMES_REGION_USA?"(NTSC-U)":
        e->display_region==KUI_GAMES_REGION_JAPAN?"(NTSC-J)":
        e->display_region==KUI_GAMES_REGION_EUROPE?"(PAL)":NULL;
    if(!tag || (e->region_in_title && word_width(p,s,false)<=right-x)) {
        if(center)centred(p,x,y,right-x,ink,s);
        else words(p,x,y,right,ink,s,false);
        return;
    }
    unsigned suffix=word_width(p,tag,false),title=word_width(p,s,false);
    if(suffix+6u>=right-x) {words(p,x,y,right,ink,tag,false);return;}
    unsigned room=right-x-suffix-6u;
    if(title<room) {
        if(center)x+=(room-title)/2u;
        room=title;
    }
    words(p,x,y,x+room,ink,s,false);
    words(p,x+room+6u,y,right,ink,tag,false);
}
/* The list and Flow reserve 40 pixels after the title. A count belongs
 * only to group rows. In a member row "disc" is the disc number. */
static void disc_set_badge(struct paint *p,unsigned y,const struct kui_games_entry *entry) {
    char badge[6]="SET";
    if(entry->disc && entry->disc<=99u)snprintf(badge,sizeof(badge),"%ux",entry->disc);
    words(p,372,y,412,MUTED,badge,false);
}
static const char set_controls[]="A Choose a disc   X Favorite or unfavorite the set";
/* Short visits only swap rows. On slower media the destination appears
 * below the outgoing page, without replacing its breadcrumb or artwork. */
static bool games_folder_status(struct paint *p,const struct kui_shell *s) {
    if(!s->games_folder_turn)return false;
    if(kui_shell_games_folder_turn_shown(s)) {
        char line[KUI_DEST_ROOT_CAP+12];
        snprintf(line,sizeof(line),"Opening %s",s->games_group[0]?"disc set":s->games_path);
        words(p,40,398,608,CYAN,line,false);
    }
    return true;
}
static void games_flow(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const unsigned top=158u,bottom=382u,height=bottom-top;
    const int64_t row_bytes=(int64_t)KUI_SHELL_GAMES_FLOW_ROW_HEIGHT*256u;
    int64_t scroll=s->games_flow_scroll;
    uint64_t first=(uint64_t)(scroll/row_bytes);
    p->clip=true;p->clip_top=top;p->clip_bottom=bottom;
    int64_t highlight=(int64_t)top+(s->games_flow_highlight-scroll)/256u;
    if(s->games_listing.count && highlight>=0 && highlight<480)panel(p,32,(unsigned)highlight+1u,388,26,SELECTED);
    for(unsigned i=0;i<KUI_GAMES_ROWS+1u;i++) {
        uint64_t absolute=first+i;if(absolute>UINT32_MAX)break;
        const struct kui_games_entry *e=kui_shell_games_flow_entry(s,(unsigned)absolute);
        if(!e)continue;
        int64_t y=(int64_t)top+((int64_t)absolute*row_bytes-scroll)/256u;
        if(y<0 || y>=480)continue;
        unsigned at=(unsigned)y+5u;bool selected=absolute==s->games_flow_selected;
        uint16_t ink=e->disabled?AMBER:selected?WHITE:MUTED;
        if(e->favorite)label(p,34,at,AMBER,"*");
        game_row_title(p,44,at,e->directory || e->group[0]?368:412,ink,e,false);
        if(e->directory)words(p,378,at,412,MUTED,"DIR",false);
        else if(e->group[0])disc_set_badge(p,at,e);
    }
    p->clip=false;
    if(s->games_listing.total>KUI_GAMES_ROWS) {
        unsigned total=s->games_listing.total;
        unsigned thumb=(unsigned)((uint64_t)height*KUI_GAMES_ROWS/total);if(thumb<10u)thumb=10u;
        uint64_t maximum=(uint64_t)(total-KUI_GAMES_ROWS)*row_bytes;
        unsigned position=(unsigned)((uint64_t)scroll*(height-thumb)/maximum);
        if(position>height-thumb)position=height-thumb;
        box(p,416,top,4,height,EDGE);box(p,416,top+position,4,thumb,CYAN);
    }
    unsigned selected=s->games_loading?s->games_flow_selected%KUI_GAMES_ROWS:s->games_selected;
    if(selected>=s->games_listing.count)selected=0u;
    if(s->games_listing.count) {
        const struct kui_games_entry *e=&s->games_listing.entries[selected];
        bool art=entry_art(p,s,v,selected,436,166,KUI_COVER_LARGE);
        centred(p,436,336,KUI_COVER_LARGE,MUTED,e->directory?"Folder":art?"":
            s->games_art_loading?"Loading box art...":"No box art yet");
    } else if(!v->busy || s->games_folder_turn)label(p,40,210,MUTED,"No games match this view.");
    if(games_folder_status(p,s))return;
    label(p,40,398,s->games_loading?CYAN:s->games_listing.activity_notice?AMBER:MUTED,
        s->games_loading?"Loading more games...":s->games_listing.activity_notice?s->games_listing.message:
        s->games_listing.count && s->games_listing.entries[selected].group[0]?set_controls:
        "UP/DOWN Scroll continuously   LEFT/RIGHT Move one window");
}

static void games(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_games_page *l=&s->games_listing;
    unsigned view=kui_shell_games_view(s),count=l->count<KUI_GAMES_ROWS?l->count:KUI_GAMES_ROWS;
    static const char *const tabs[]={"All games","Favorites","Recently played"};
    for(unsigned i=0;i<KUI_GAMES_FILTER_COUNT;i++) {
        unsigned x=32u+i*194u;
        panel(p,x,104,188,28,s->games_filter==i?SELECTED:PANEL);
        if(s->games_filter==i)box(p,x+8u,130,172,2,CYAN);
        centred(p,x+6u,109,176,s->games_filter==i?WHITE:MUTED,tabs[i]);
    }
    bool group=s->games_folder_turn?l->group[0]!=0:s->games_group[0]!=0;
    char line[180];snprintf(line,sizeof(line),"%s%s",group?"Discs: ":"",
        group?l->group_name:s->games_folder_turn?l->root:s->games_path);
    if(s->games_query.text[0] || s->games_query.region || s->games_query.disc) {
        const char *regions[]={"Any region","Japan","USA","Europe","Unknown"};
        char disc[16]="";if(s->games_query.disc)snprintf(disc,sizeof(disc)," D%u",s->games_query.disc);
        snprintf(line,sizeof(line),"Filter: %.20s / %s%s",s->games_query.text[0]?s->games_query.text:"Any title",
            regions[s->games_query.region<KUI_GAMES_REGION_COUNT?s->games_query.region:0],disc);
    }
    words(p,40,138,392,CYAN,line,false);
    unsigned pages=l->total?(l->total+KUI_GAMES_ROWS-1)/KUI_GAMES_ROWS:0;
    unsigned page=shown_page(s);
    if(view==KUI_GAMES_VIEW_FLOW) {
        if(l->total)snprintf(line,sizeof(line),"%u of %u   Flow",s->games_flow_selected+1u,l->total);
        else snprintf(line,sizeof(line),"Flow   %u games",l->count);
    } else if(pages) snprintf(line,sizeof(line),"Page %u/%u   %u items",page+1,
        pages>page?pages:page+1,l->total);
    else snprintf(line,sizeof(line),"Page %u%s",page+1,l->has_more?" +":"");
    unsigned width=kui_shell_font_width(line,false);
    words(p,width<196?600-width:404,138,608,MUTED,line,false);
    if(view==KUI_GAMES_VIEW_FLOW) {games_flow(p,s,v);return;}
    unsigned chosen=shown_selected(s)<count?shown_selected(s):0;
    for(unsigned i=0;i<count;i++) {
        const struct kui_games_entry *e=&l->entries[i];
        uint16_t ink=e->disabled?AMBER:i==chosen?WHITE:MUTED;
        if(view==KUI_GAMES_VIEW_COMPACT) {
            unsigned x=32+(i/4)*292,y=158+(i%4)*58;
            if(i==chosen) panel(p,x,y,284,58,SELECTED);
            if(e->favorite)label(p,x+270,y+2,AMBER,"*");
            entry_art(p,s,v,i,x+4,y+1,KUI_COVER_SMALL);
            game_row_title(p,x+70,y+10,x+280,ink,e,false);
            words(p,x+70,y+32,x+280,MUTED,e->group[0]?"Choose a disc":e->directory?"Folder":e->variant_2048_path[0]?
                "Original / 2048-byte copy":strcmp(entry_text(e),e->name)?e->name:"Disc image",false);
        } else if(view==KUI_GAMES_VIEW_GALLERY) {
            unsigned x=32+(i%4)*144,y=158+(i/4)*118;
            if(i==chosen) panel(p,x+10,y-3,124,118,SELECTED);
            if(e->favorite)label(p,x+120,y+2,AMBER,"*");
            entry_art(p,s,v,i,x+20,y+2,KUI_COVER_MEDIUM);
            game_row_title(p,x+12,y+100,x+132,ink,e,true);
        } else {
            unsigned y=166+i*28;
            if(i==chosen) panel(p,32,y-5,388,28,SELECTED);
            if(e->favorite)label(p,34,y,AMBER,"*");
            game_row_title(p,44,y,e->directory || e->group[0]?368:412,ink,e,false);
            if(e->directory) words(p,378,y,412,MUTED,"DIR",false);
            else if(e->group[0]) disc_set_badge(p,y,e);
        }
    }
    if(view==KUI_GAMES_VIEW_LIST && count) {
        const struct kui_games_entry *e=&l->entries[chosen];
        bool art=entry_art(p,s,v,chosen,436,166,KUI_COVER_LARGE);
        centred(p,436,336,KUI_COVER_LARGE,MUTED,e->directory?"Folder":art?(strcmp(entry_text(e),e->name)?e->name:""):
            s->games_art_loading?"Loading box art...":l->artwork?"No box art found":"No box art yet");
    }
    if(!count && (!v->busy || s->games_folder_turn)) {
        label(p,40,210,MUTED,s->games_filter==KUI_GAMES_FILTER_FAVORITES?
            "Y changes tabs. In All games, press X to add a favorite.":
            s->games_filter==KUI_GAMES_FILTER_RECENT?"Your recently launched games will appear here.":
            "No selectable disc images or folders in this view.");
    }
    if(games_folder_status(p,s))return;
    label(p,40,398,v->busy?CYAN:AMBER,l->activity_notice?l->message:!v->busy && count && l->entries[chosen].group[0]?
        set_controls:!v->busy && count && l->entries[chosen].variant_2048_path[0]?
        "A chooses Original or 2048-byte copy.":!v->busy && count && !l->artwork?
        "No box art yet: press START, then Get game art and info.":l->message);
}
static void games_variants(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Choose version");
    if(s->games_selected<s->games_listing.count)
        words(p,40,140,608,CYAN,entry_text(&s->games_listing.entries[s->games_selected]),false);
    static const char *const names[]={"Original","2048-byte copy"};
    const char *paths[]={s->games_original_path,s->games_2048_path};
    for(unsigned i=0;i<2;i++) {
        unsigned y=178+i*96;
        panel(p,32,y,576,82,s->games_variant_selected==i?SELECTED:PANEL);
        label(p,48,y+12,s->games_variant_selected==i?WHITE:MUTED,names[i]);
        words(p,48,y+44,592,MUTED,paths[i],false);
    }
    label(p,40,398,MUTED,"Select a version to inspect, then choose its reader.");
}
static void games_variant_line(struct paint *p,const struct kui_shell *s,unsigned y) {
    const char *version=kui_shell_games_variant_label(s);
    if(version) {
        char line[64];snprintf(line,sizeof(line),"Version: %s",version);
        label(p,40,y,CYAN,line);
    }
}
static const char *game_background(const struct kui_shell *s) {
    if(s->games_detail.format==KUI_GAME_IMAGE_ZSO) return "Off";
    if(kui_shell_games_ce_probe_ready(s)) return "On (required)";
    if(s->games_launch_reader==KUI_GAME_READER_STANDARD) return "Off";
    if(kui_shell_games_retail_ready(s) &&
       (!s->games_launch_cdda || s->games_launch_reader==KUI_GAME_READER_BACKGROUND))
        return s->games_launch_reader==KUI_GAME_READER_EAGER?"On - Legacy (Y)":"On - New (X)";
    return "On";
}
static void game_detail(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_games_detail *d=&s->games_detail;
    title(p,40,108,kui_shell_games_launch_ready(s)?"Games / Ready to play":"Games / Selected image");
    words(p,40,140,608,d->valid?CYAN:AMBER,d->valid?(d->title[0]?d->title:"Untitled image"):
        v->busy?"Inspecting image...":d->stopped?"Inspection stopped":"Could not inspect image",false);
    words(p,40,158,608,MUTED,s->games_selected_path,false);
    games_variant_line(p,s,176);
    panel(p,32,200,576,204,PANEL);
    bool cover=d->cover && v->game_detail_cover;
    unsigned right=cover?428:592;
    if(cover) cover_image(p,440,214,KUI_COVER_LARGE,v->game_detail_cover);
    if(kui_shell_games_launch_ready(s)) {
        char line[128];
        const char *ready=d->format==KUI_GAME_IMAGE_ZSO?"ZSO launch test; compatibility untested":"Ready to launch";
        if(d->profile.matched) {
            struct kui_game_launch_settings settings;
            bool valid=kui_shell_game_launch_settings(s,&settings);
            snprintf(line,sizeof(line),"%s | %s",ready,kui_game_profile_status_name(
                kui_game_profile_settings_status(&d->profile,valid?&settings:NULL,s->games_settings_saved)));
            words(p,48,218,right,WHITE,line,false);
        } else words(p,48,218,right,WHITE,ready,false);
        snprintf(line,sizeof(line),"Background loading: %s",game_background(s));
        words(p,48,256,right,MUTED,line,false);
        words(p,48,282,right,MUTED,s->games_launch_cdda?"CD music: On":"CD music: Off",false);
        if(kui_shell_games_cdda_ready(s))
            words(p,48,304,right,AMBER,kui_shell_games_cdda_status(s),false);
        words(p,48,328,right,CYAN,"A Launch game   Y Options",false);
        words(p,48,350,right,MUTED,s->games_baseline?"Temporary baseline: options are not saved.":"Options are saved for this image.",false);
        words(p,48,378,right,MUTED,"Keep the SD card inserted while playing.",false);
    } else {
        words(p,48,218,right,AMBER,d->message[0]?d->message:
            "This image cannot be launched yet.",false);
        words(p,48,256,right,MUTED,v->busy?"Reading image information from SD.":
            d->valid && d->format==KUI_GAME_IMAGE_ZSO?"Image information remains available in Options.":
            "Check the image files and inspect again.",false);
        words(p,48,294,right,MUTED,kui_shell_games_image_ready(s)?
            "Y Options   X Inspect again":kui_shell_games_zso_selected(s)?"Y Select ZSO codec   X Inspect again":"X Inspect again",false);
    }
}
static void games_information(struct paint *p,const struct kui_shell *s) {
    const struct kui_games_detail *d=&s->games_detail;
    title(p,40,108,"Games / Image information");
    words(p,40,140,608,CYAN,s->games_selected_path,false);
    games_variant_line(p,s,160);
    panel(p,32,188,576,214,PANEL);
    if(!d->valid) {label(p,48,208,AMBER,"Inspect the image to see its information.");return;}
    char line[160];snprintf(line,sizeof(line),"Product: %s   Region: %s",d->product,d->region);
    label(p,48,202,WHITE,line);
    snprintf(line,sizeof(line),"Boot file: %s   %lu bytes",d->boot_file,(unsigned long)d->boot_bytes);
    label(p,48,230,WHITE,line);
    if(d->format==KUI_GAME_IMAGE_ZSO)
        snprintf(line,sizeof(line),"Tracks: %u   Data: %u   Audio: unknown",d->tracks,d->data_tracks);
    else snprintf(line,sizeof(line),"Tracks: %u   Data: %u   Audio: %u",d->tracks,d->data_tracks,d->audio_tracks);
    label(p,48,258,WHITE,line);
    static const char *const formats[]={"GDI","ISO","CUE/BIN","CDI","BIN/IMG","ZSO"};
    const char *format=(unsigned)d->format<sizeof(formats)/sizeof(formats[0])?formats[d->format]:"Unknown";
    if(d->format==KUI_GAME_IMAGE_ZSO)format=d->zso_codec==KUI_ZSO_LZO1X?"ZSO (LZO1X)":"ZSO (standard LZ4)";
    snprintf(line,sizeof(line),"Format: %s   %llu bytes",format,(unsigned long long)d->bytes);
    label(p,48,286,MUTED,line);
    snprintf(line,sizeof(line),"Boot file starts at LBA %lu",(unsigned long)d->boot_lba);
    label(p,48,314,MUTED,line);
    label(p,48,342,MUTED,d->windows_ce?"Windows CE image":d->native_cd?"Native CD image":"Native GD image");
    /* The first Dorimaga disc reports 6107140 in IP.BIN, 6107164 on the box.
     * Include the terminator to exclude 610716402 and later volumes. */
    if(!memcmp(d->product,"6107140",8) || !memcmp(d->product,"6107164",8))
        words(p,204,342,596,CYAN,KUI_SAMPLE_DORIMAGA_1,false);
    if(!memcmp(d->product,"6107174",8))
        words(p,204,342,596,CYAN,KUI_SAMPLE_BURRRN_TRIAL,false);
    label(p,48,376,MUTED,"Metadata checks do not verify every saved sector.");
}
static void games_query_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Search and filters");
    const char *names[]={"Search titles","Region","Disc number","Apply filters","Jump to letter"};
    const char *regions[]={"Any","Japan","USA","Europe","Unknown"};
    char disc[16],jump[2]={s->games_jump?s->games_jump:'A',0};
    snprintf(disc,sizeof(disc),s->games_query_draft.disc?"%u":"Any",s->games_query_draft.disc);
    const char *values[]={s->games_query_draft.text[0]?s->games_query_draft.text:"Any title",regions[s->games_query_draft.region<KUI_GAMES_REGION_COUNT?s->games_query_draft.region:0],disc,"A Show games",jump};
    for(unsigned i=0;i<5;i++) {unsigned y=162+i*34;panel(p,32,y,576,29,s->games_query_selected==i?SELECTED:PANEL);
        label(p,48,y+6,WHITE,names[i]);words(p,312,y+6,592,CYAN,values[i],false);}
    label(p,40,356,MUTED,"A edits search or applies. LEFT/RIGHT changes filters and letter.");
    label(p,40,390,WHITE,"X Clear filters   B Library options");
}
static void games_edit_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Display choices");words(p,40,140,608,CYAN,s->games_edit_path,false);
    const char *names[]={"Display name","Cover image path","Reset display choices","Save display choices"};
    const char *values[]={s->games_edit.alias[0]?s->games_edit.alias:"Original title",s->games_edit.cover_path[0]?s->games_edit.cover_path:"Automatic cover","A Reset","A Save"};
    for(unsigned i=0;i<4;i++) {unsigned y=180+i*38;panel(p,32,y,576,31,s->games_edit_selected==i?SELECTED:PANEL);
        label(p,48,y+7,WHITE,names[i]);words(p,300,y+7,592,CYAN,values[i],false);}
    words(p,40,354,608,s->games_edit_loading?CYAN:MUTED,s->games_edit_notice,false);
    label(p,40,390,MUTED,"A Edit / Save   X Reload   B Library options");
}
static void history_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Virtual VMU / Save history");
    char line[160];snprintf(line,sizeof(line),"%s   Card p%04u",s->vmu_history.card.product,(unsigned)s->vmu_history.card.pair);
    label(p,40,140,CYAN,line);
    for(unsigned i=0;i<s->vmu_history.count && i<KUI_VMU_HISTORY_KEEP;i++) {
        const struct kui_vmu_history_entry *e=&s->vmu_history.entries[i];unsigned y=170+i*22;
        panel(p,32,y,576,21,s->vmu_history_selected==i?SELECTED:PANEL);
        struct kui_datetime date;char when[40]="Date unknown";
        if(e->timestamp_seconds && e->timestamp_seconds<=INT64_MAX && kui_clock_from_seconds((int64_t)e->timestamp_seconds,&date))
            snprintf(when,sizeof(when),"%04u-%02u-%02u %02u:%02u",date.year,date.month,date.day,date.hour,date.minute);
        snprintf(line,sizeof(line),"#%llu  %s",(unsigned long long)e->sequence,when);label(p,48,y+3,WHITE,line);
        words(p,340,y+3,592,MUTED,e->label,false);
    }
    if(!s->vmu_history.count)label(p,48,182,MUTED,s->vmu_history_loading?"Reading history...":
        !s->vmu_history.known?"History unavailable. Refresh before writing.":"No checkpoints yet. START creates one.");
    words(p,40,354,608,s->vmu_history_loading?CYAN:s->vmu_history.known?MUTED:AMBER,s->vmu_history.notice,false);
    if(s->vmu_history.exported)words(p,40,375,608,CYAN,s->vmu_history.export_path,false);
}
/* The exporter publishes one REPORT-nnnnnn directory only after readback.
 * Keep that receipt separate from the next export's screenshot choice. */
static const char *saved_report(const struct kui_shell *s) {
    const struct kui_problem_report_view *r=&s->problem_report;
    if(!r->status.complete || !r->status.passed || r->status.stopped || !r->path[0])return NULL;
    return kui_files_leaf(r->path);
}
static void report_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_problem_report_view *r=&s->problem_report;
    title(p,40,108,"Create problem report");
    label(p,40,140,MUTED,"Session log, launch reports and package details in one folder.");
    panel(p,32,170,576,58,PANEL);label(p,48,178,WHITE,"Include latest screenshot");
    label(p,492,178,CYAN,s->problem_report_options.include_latest_screenshot?"ON":"OFF");
    label(p,48,202,MUTED,"X changes the next export only.");
    const char *saved=saved_report(s);
    app_status(p,&r->status,v->busy,242);
    if(saved) {
        char path[KUI_PROBLEM_REPORT_PATH_CAP+16];
        snprintf(path,sizeof(path),"%s/manifest.json",r->path);
        panel(p,32,286,576,28,SELECTED);
        path_words(p,44,292,592,SELECTION_TEXT,path);
        label(p,40,328,WHITE,r->screenshot_included?"Screenshot included: screenshot.bmp":
            r->screenshot_requested?"No screenshot available.":"Screenshot not requested.");
        if(r->status.line_count>=2)label(p,40,352,MUTED,r->status.lines[1]);
    }
    label(p,40,392,MUTED,"Y opens the SD browser. Sharing stays off until you press A.");
}
static void profile_page(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Recommended setup");
    const struct kui_game_profile_match *profile=&s->games_detail.profile;
    if(!profile->matched) {label(p,40,154,MUTED,"No exact recommendation for this image.");label(p,40,184,MUTED,"Your saved launch choices remain available.");return;}
    struct kui_game_launch_settings settings;bool ready=kui_shell_game_launch_settings(s,&settings);
    enum kui_game_profile_status status=kui_game_profile_settings_status(profile,ready?&settings:NULL,s->games_settings_saved);
    label(p,40,148,CYAN,kui_game_profile_status_name(status));words(p,40,178,608,WHITE,profile->name,false);
    words(p,40,216,608,MUTED,profile->note,false);
    char line[160];snprintf(line,sizeof(line),"Evidence build: %s",profile->tested_build[0]?profile->tested_build:profile->automatic?"Historical reference":"Experimental import");
    label(p,40,272,MUTED,line);words(p,40,302,608,MUTED,profile->evidence,false);
    label(p,40,354,MUTED,"A applies and saves the recommendation for this exact image.");
    words(p,40,380,608,strncmp(s->games_launch_notice,"Not saved",9u)==0?AMBER:CYAN,s->games_launch_notice,false);
}

static void games_advanced(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Library options");label(p,508,112,MUTED,"12 options");
    const struct kui_games_entry *entry=s->games_selected<s->games_listing.count?&s->games_listing.entries[s->games_selected]:NULL;
    words(p,40,138,608,CYAN,entry?entry_text(entry):"Source: SD card",false);
    const char *names[]={"Game library","Browse SD folders","Refresh library","Get game art and info",
        "Change layout","Search and filters","Card space","Edit display choices","Verify stable identity","Artwork source","Delete this game","Developer tests"};
    const char *details[]={"Open every game in /Games","Find a disc image elsewhere on the card",
        "Rebuild the saved list and keep your game settings",
        "Scans the discs, then the internet, for game content.",
        "LEFT/RIGHT changes layout here; keeps this tab and selection",
        "Search titles, filter region/disc, or jump to a letter",
        "The largest folders here; mark several and delete them",
        "Set a display name and cover without renaming files",
        "Read the complete image to verify its content identity",
        "Uses the other source when the first has no cover.",
        "Remove this game's folder from the card; saves and box art stay",
        "Image and loader read tests"};
    _Static_assert(sizeof(names)/sizeof(*names)==KUI_GAMES_OPTION_COUNT,"Library options");
    _Static_assert(sizeof(details)/sizeof(*details)==KUI_GAMES_OPTION_COUNT,"Library hints");
    unsigned first=s->games_advanced_selected>=7u?s->games_advanced_selected-6u:0u;
    for(unsigned i=first;i<first+7u && i<KUI_GAMES_OPTION_COUNT;i++) {
        unsigned y=164+(i-first)*31;
        panel(p,32,y,576,28,s->games_advanced_selected==i?SELECTED:PANEL);
        label(p,48,y+5,WHITE,names[i]);
        if(i==KUI_GAMES_OPTION_LAYOUT)words(p,440,y+5,596,CYAN,kui_shell_games_view(s)==KUI_GAMES_VIEW_COMPACT?"< Compact >":
            kui_shell_games_view(s)==KUI_GAMES_VIEW_GALLERY?"< Gallery >":kui_shell_games_view(s)==KUI_GAMES_VIEW_FLOW?"< Flow >":"< List >",false);
        if(i==KUI_GAMES_OPTION_ART_SOURCE && s->games_art_preference_known)
            label(p,360,y+5,CYAN,s->games_art_preference==KUI_GAMES_ART_DISC_FIRST?"< Disc first >":"< Downloaded first >");
    }
    list_scrollbar(p,600,164,214,first,7,KUI_GAMES_OPTION_COUNT);
    unsigned row=s->games_advanced_selected<KUI_GAMES_OPTION_COUNT?s->games_advanced_selected:0;
    const char *notice=details[row];
    if(row==KUI_GAMES_OPTION_ART_SOURCE) {
        if(s->games_art_preference_failed)notice=s->games_art_preference_known?
            "Could not save artwork source. Press A to retry.":"Could not read artwork source. Press A to retry.";
    } else if(row==KUI_GAMES_OPTION_LAYOUT && s->games_layout_notice[0])notice=s->games_layout_notice;
    else if(s->games_activity_notice[0])notice=s->games_activity_notice;
    words(p,40,396,608,MUTED,notice,false);
}
static void media_report_details(struct paint *p,const struct kui_shell_media_details *d) {
    title(p,40,108,d->item?"Games / Finding details":"Games / Last scan");
    if(d->loading || d->result!=KUI_MEDIA_REPORT_OK) {
        words(p,40,181,604,CYAN,d->loading?"Reading scan details from the card...":
            d->result==KUI_MEDIA_REPORT_NONE?"No scan report saved on this card.":
            "Could not read the scan report from this card.",false);
        if(!d->loading)label(p,40,215,MUTED,KUI_MEDIA_REPORT_PATH+2);
        return;
    }
    const struct kui_media_report_page *page=d->page;
    if(!page)return;
    char line[128];
    if(d->item) {
        const struct kui_media_report_entry *e=&page->entries[d->selected];
        snprintf(line,sizeof(line),"%u of %u    %s    %s",page->first+d->selected+1,page->total,e->category,e->asset);
        words(p,40,142,604,AMBER,line,false);
        char body[KUI_MEDIA_DETAIL_LINES][KUI_MEDIA_DETAIL_COLUMNS+1];
        unsigned total=kui_shell_media_detail_lines(e,d->line,body);
        panel(p,32,171,576,207,PANEL);
        for(unsigned i=0;i<KUI_MEDIA_DETAIL_LINES && d->line+i<total;i++)
            words(p,46,178+i*22,594,i==0 && !d->line?WHITE:MUTED,body[i],false);
        list_scrollbar(p,600,175,197,d->line,KUI_MEDIA_DETAIL_LINES,total);
        return;
    }
    snprintf(line,sizeof(line),"%s   %s   %s",page->status,page->scope,page->kinds);
    words(p,40,138,604,CYAN,line,false);
    if(page->count) {
        for(unsigned i=0;i<page->count;i++) {
            const struct kui_media_report_entry *e=&page->entries[i];
            unsigned y=168+i*52;
            panel(p,32,y,576,48,i==d->selected?SELECTED:PANEL);
            words(p,46,y+4,590,WHITE,e->title,false);
            /* Show why each item is absent without opening every finding.
             * The detail view retains the full category, reason and ID. */
            if(e->reason[0] && !strcmp(e->category,"Unavailable"))
                snprintf(line,sizeof(line),"%s   %.88s",e->asset,e->reason);
            else snprintf(line,sizeof(line),"%s   %s",e->category,e->asset);
            words(p,46,y+25,590,AMBER,line,false);
        }
        list_scrollbar(p,600,171,197,page->first,page->count,page->total);
        snprintf(line,sizeof(line),"Findings %u-%u of %u",page->first+1,page->first+page->count,page->total);
        label(p,40,384,MUTED,line);
    } else words(p,40,194,600,WHITE,"No findings recorded for this scan.",false);
}
static void games_media(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    if(s->games_media_details.open) {media_report_details(p,&s->games_media_details);return;}
    title(p,40,108,"Games / Get game art and info");
    const struct kui_app_status *st=v->app_status;
    if(s->games_media_report) {
        panel(p,32,152,576,236,PANEL);
        label(p,48,170,WHITE,!v->busy?"Scan results":
            s->games_media_row==KUI_GAMES_MEDIA_ROW_RETRY?"Retrying failed downloads":"Checking game media");
        if(st) {
            words(p,48,210,592,st->errors?AMBER:CYAN,st->message,false);
            if(v->busy && (st->done || st->total)) {
                char bytes[64];
                if(st->total) {
                    unsigned width=st->done>=st->total?544u:(unsigned)(544u*st->done/st->total);
                    box(p,48,242,544,8,EDGE);
                    if(width)box(p,48,242,width,8,CYAN);
                    uint64_t total_kib=(st->total+1023u)/1024u;
                    uint64_t done_kib=st->done>=st->total?total_kib:st->done/1024u;
                    snprintf(bytes,sizeof(bytes),"%llu / %llu KiB",(unsigned long long)done_kib,
                        (unsigned long long)total_kib);
                } else snprintf(bytes,sizeof(bytes),"%llu KiB received",(unsigned long long)(st->done/1024u));
                label(p,48,262,CYAN,bytes);
            }
            unsigned first_y=v->busy?296:236;
            for(unsigned i=0;i<st->line_count && i<(v->busy?4u:8u);i++)
                words(p,48,first_y+(v->busy?24u:19u)*i,592,MUTED,st->lines[i],false);
            if(st->complete && !v->busy && !s->games_media_saved)
                words(p,40,392,604,AMBER,"This scan has no saved details.",false);
        }
        return;
    }
    const struct kui_games_entry *e=s->games_selected<s->games_listing.count?&s->games_listing.entries[s->games_selected]:NULL;
    bool retry=s->games_media_row==KUI_GAMES_MEDIA_ROW_RETRY;
    words(p,40,137,606,CYAN,retry?"Connection failures from the last scan":
          e && !e->directory && !e->disabled?entry_text(e):"No game selected",false);
    const char *labels[]={"Start scan","Last scan results","Retry failed downloads","Scan for","Box art","Manuals","Previews","Connection",
        "Open manual or quick guide","Play selected game's preview","Artwork mode"};
    static const char *const modes[KUI_ART_MODE_COUNT]={"Missing only","Check for updates","Redownload all"};
    bool artwork=(s->games_media_kinds & KUI_GAMES_MEDIA_ART)!=0;
    bool fixed=s->games_media_all && s->games_media_new; /* Missing only, whatever is set. */
    for(unsigned i=0;i<KUI_GAMES_MEDIA_ROW_COUNT;i++) {
        unsigned y=159+i*21;
        panel(p,32,y,576,20,s->games_media_row==i?SELECTED:PANEL);
        label(p,46,y+2,WHITE,labels[i]);
        const char *value="";
        if(i==KUI_GAMES_MEDIA_ROW_SCOPE)value=!s->games_media_all?"Selected game":fixed?"New or unfinished":"All of /Games";
        else if(i>=KUI_GAMES_MEDIA_ROW_ART && i<=KUI_GAMES_MEDIA_ROW_PREVIEW)value=(s->games_media_kinds&(1u<<(i-KUI_GAMES_MEDIA_ROW_ART)))?"On":"Off";
        else if(i==KUI_GAMES_MEDIA_ROW_CONNECTION)value=s->games_media_offline?"Off":internet_route_name(s->games_media_route);
        else if(i==KUI_GAMES_MEDIA_ROW_ARTWORK_MODE && (unsigned)s->games_media_artwork_mode<KUI_ART_MODE_COUNT)
            value=modes[fixed?KUI_ART_MISSING:s->games_media_artwork_mode];
        label(p,400,y+2,i==KUI_GAMES_MEDIA_ROW_ARTWORK_MODE && (!artwork || fixed)?MUTED:CYAN,value);
    }
    const char *art_hint="Downloads covers missing from the card.";
    if(s->games_media_artwork_mode==KUI_ART_CHECK)art_hint="Checks the provider for updated box art.";
    if(s->games_media_artwork_mode==KUI_ART_REDOWNLOAD)art_hint="Downloads each provider cover again.";
    const char *hint=artwork && !fixed && s->games_media_artwork_mode!=KUI_ART_MISSING?art_hint:"Reads each disc, then downloads what is missing.";
    if(s->games_media_route==KUI_INTERNET_DREAMPI && !s->games_media_offline)hint="Start scan dials the modem. Connect it to your DreamPi.";
    if(s->games_media_offline)hint="Reads the discs only. Nothing is downloaded.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_RESULTS)hint="See missing media in /KUI/media/last-scan.txt";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_SCOPE)hint=!s->games_media_all?"Only the game highlighted in the Games list.":
        fixed?"Skips games an earlier scan finished. Goes on after a stop.":"Checks every game in /Games again.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_ART)hint="Cover and title from the disc; a box cover from the internet.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_MANUAL)hint="Find scanned pages on Internet Archive or a PDF from Digital Press.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_PREVIEW)hint="Downloads missing previews and upgrades older clips for sound.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_OPEN_MANUAL)hint="Read offline. A zooms and the D-pad turns pages.";
    if(s->games_media_row==KUI_GAMES_MEDIA_ROW_ARTWORK_MODE)hint=fixed?"New or unfinished always uses Missing only.":
        artwork?art_hint:"Turn Box art on to change the artwork mode.";
    if(retry)hint=s->games_media_offline?"Retry needs a connection. Change Connection first.":
        s->games_media_route==KUI_INTERNET_DREAMPI?
        "Dials DreamPi to retry missing files.":"Keeps completed files. Skips the library scan.";
    words(p,40,392,603,s->games_media_notice[0]?AMBER:MUTED,
        s->games_media_notice[0]?s->games_media_notice:hint,false);
}
static void games_probe_confirmation(struct paint *p,const struct kui_shell_view *v) {
    title(p,40,108,"Games / Loader read test");
    panel(p,32,152,576,250,PANEL);
    label(p,48,168,CYAN,v->busy?"Preparing the handoff...":"Run our test program?");
    label(p,48,204,WHITE,"Exits this menu and starts our test program.");
    label(p,48,230,WHITE,"Reads original SD test data after shutdown.");
    label(p,48,256,MUTED,"This does not launch a retail game.");
    label(p,48,294,WHITE,"Keep the SD card inserted throughout the test.");
    label(p,48,320,WHITE,"Photograph the final result, then power cycle.");
    if(v->busy && v->app_status && v->app_status->message[0])
        label(p,48,364,CYAN,v->app_status->message);
    else label(p,48,364,AMBER,"Power cycle to return to the launcher.");
}
static void games_image_probe_confirmation(struct paint *p,const struct kui_shell *s,
        const struct kui_shell_view *v) {
    title(p,40,108,"Games / Test image reads");
    words(p,40,140,608,CYAN,s->games_selected_path,false);
    games_variant_line(p,s,154);
    panel(p,32,168,576,234,PANEL);
    if(!kui_shell_games_image_ready(s)) {
        label(p,48,186,AMBER,"Image details changed; inspect the image again.");
        label(p,48,220,WHITE,"Return to game details and inspect again.");
        return;
    }
    label(p,48,186,CYAN,v->busy?"Preparing the handoff...":"Run the selected-image test?");
    label(p,48,218,WHITE,"Exits this menu and reads samples from this GDI.");
    label(p,48,244,WHITE,"Tests the GD requests used by retail games.");
    label(p,48,270,MUTED,"The game itself will not start.");
    label(p,48,302,WHITE,"Keep the SD card inserted throughout the test.");
    label(p,48,328,WHITE,"Photograph the final result, then power cycle.");
    label(p,48,354,MUTED,"Sample checks are not a full image verification.");
    if(v->busy && v->app_status && v->app_status->message[0])
        label(p,48,380,CYAN,v->app_status->message);
}
static void games_retail_confirmation(struct paint *p,const struct kui_shell *s,
        const struct kui_shell_view *v) {
    title(p,40,108,"Games / Launch game");
    words(p,40,140,608,CYAN,s->games_selected_path,false);
    games_variant_line(p,s,154);
    panel(p,32,168,576,234,PANEL);
    if(!kui_shell_games_launch_ready(s)) {
        label(p,48,186,AMBER,"Image details changed; launch is unavailable.");
        label(p,48,220,WHITE,"Press B, then X to inspect the image again.");
        return;
    }
    const char *manual=kui_shell_launch_manual_notice(s);
    label(p,48,186,CYAN,v->busy && !s->games_launch_manual?"Preparing the launch...":
        v->busy && !s->games_media_notice[0]?"Opening the manual...":
        s->games_detail.title[0]?s->games_detail.title:"Launch selected game?");
    char line[128];
    snprintf(line,sizeof(line),"Background loading: %s",game_background(s));
    label(p,48,220,WHITE,line);
    label(p,48,246,WHITE,s->games_launch_cdda?"CD music: On":"CD music: Off");
    if(kui_shell_games_cdda_ready(s))
        label(p,48,268,AMBER,kui_shell_games_cdda_status(s));
    label(p,48,292,kui_game_ram_patches_enabled(&s->games_launch_patches)?AMBER:MUTED,
        kui_game_ram_patches_enabled(&s->games_launch_patches)?"RAM patches: On (one-time boot writes)":"RAM patches: Off");
    label(p,48,316,s->games_baseline?CYAN:WHITE,s->games_baseline?"Temporary baseline: options are not saved.":"Keep the SD card inserted while playing.");
    label(p,48,342,AMBER,"Power cycle to return to the launcher.");
    if(manual)words(p,48,380,592,AMBER,manual,false);
    else if(v->busy && !s->games_launch_manual && v->app_status && v->app_status->message[0])
        label(p,48,380,CYAN,v->app_status->message);
    else {
        const char *hold=kui_shell_games_launch_hold(s);
        words(p,48,380,592,!hold?MUTED:s->games_vmu_loading?CYAN:AMBER,hold?hold:"Y opens saved game options.",false);
    }
}
static void game_options_notice(struct paint *p,const struct kui_shell *s) {
    const char *notice=s->games_baseline?"Temporary baseline: these choices are not saved.":s->games_launch_notice;
    bool failed=strncmp(notice,"Not saved",9)==0 || strstr(notice,"could not")!=NULL;
    words(p,40,398,608,failed?AMBER:CYAN,notice,false);
}
static void games_launch_options(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Options");
    words(p,40,140,608,CYAN,s->games_detail.title[0]?s->games_detail.title:s->games_selected_path,false);
    games_variant_line(p,s,160);
    const char *names[]={"Background loading","CD music","Advanced","Virtual VMU card","ZSO codec"};
    const char *values[]={game_background(s),
        kui_shell_games_cdda_ready(s)?(s->games_launch_cdda?"On":"Off"):"Unavailable","Open","Choose",s->games_launch_codec==KUI_ZSO_LZO1X?"LZO1X":"Standard LZ4"};
    for(unsigned i=0;i<(kui_shell_games_zso_selected(s)?KUI_SHELL_GAME_OPTION_COUNT:KUI_SHELL_GAME_OPTION_COUNT-1u);i++) {
        unsigned y=170+i*30;bool ready=kui_shell_games_option_ready(s,i);
        panel(p,32,y,576,28,s->games_launch_selected==i?SELECTED:PANEL);
        label(p,48,y+6,ready?WHITE:MUTED,names[i]);
        words(p,350,y+6,592,ready?CYAN:MUTED,values[i],false);
    }
    char saving[100];
    const char *card=s->games_vmu_loading?"Checking card...":s->games_vmu_label[0]?
        s->games_vmu_label:"Checked at launch";
    if(s->vmu_emulation_known && !s->vmu_emulation_enabled && !s->games_detail.windows_ce)
        card="Physical VMU (virtual VMU Off)";
    snprintf(saving,sizeof(saving),"Saving: %s",card);label(p,40,328,CYAN,saving);
    if(kui_shell_games_cdda_ready(s))
        label(p,40,350,AMBER,kui_shell_games_cdda_status(s));
    else label(p,40,350,MUTED,s->games_vmu_notice[0]?s->games_vmu_notice:
        "Virtual VMU compatibility is checked at game launch.");
    const char *hint="Extra settings, image information and developer tests.";
    if(s->games_launch_selected==KUI_SHELL_GAME_OPTION_READER)
        hint=s->games_detail.format==KUI_GAME_IMAGE_ZSO?"ZSO uses the Standard reader; background loading is unavailable.":
            kui_shell_games_ce_probe_ready(s)?"This Windows CE game requires background loading.":
            s->games_launch_cdda?"Changing background loading turns CD music off.":
            "Load from SD while the game continues working.";
    else if(s->games_launch_selected==KUI_SHELL_GAME_OPTION_CODEC)
        hint="Explicit codec selection. ZSO headers do not identify LZ4 versus LZO1X.";
    else if(s->games_launch_selected==KUI_SHELL_GAME_OPTION_VMU_CARD)
        hint="Choose a save version, set a default, or ask on each launch.";
    else if(s->games_launch_selected==KUI_SHELL_GAME_OPTION_CDDA)
        hint=kui_shell_games_cdda_ready(s)?(s->games_detail.windows_ce?
            "Play music from this game's audio tracks; runtime checks apply.":
            s->games_launch_reader==KUI_GAME_READER_BACKGROUND?
            (s->games_vmu_info.known && s->games_vmu_info.enabled?
            "The CD music reader needs Virtual VMU Off (VMU tools).":
            "Runtime checks pick the player; New (X) has the CD music reader."):
            s->games_launch_reader==KUI_GAME_READER_STANDARD?
            "Set Background loading New (X) first to use the CD music reader.":
            "Runtime checks apply. Turning On sets background loading Off."):
            "No playable audio tracks are represented by this image.";
    words(p,40,374,608,MUTED,hint,false);
    game_options_notice(p,s);
}
static void games_vmu_card_picker(struct paint *p,const struct kui_shell *s) {
    const struct kui_vmu_game_info *info=&s->games_vmu_info;
    title(p,40,108,s->games_vmu_disc?"Disc / virtual VMU boot":"Choose virtual VMU card");
    words(p,40,140,608,CYAN,s->games_vmu_disc?
        (info->product[0]?info->product:"Inserted physical disc"):s->games_detail.title,false);
    char line[160];
    if(s->games_vmu_disc && s->games_vmu_loading)
        snprintf(line,sizeof(line),"Preparing the inserted disc's save options");
    else if(s->games_vmu_disc && !info->known)
        snprintf(line,sizeof(line),"Disc or card information unavailable");
    else if(s->games_vmu_disc && !info->enabled)
        snprintf(line,sizeof(line),"Physical VMUs / Virtual VMU Off");
    else snprintf(line,sizeof(line),"%u card%s  |  %s",(unsigned)info->count,info->count==1?"":"s",
        info->default_pair?"Default saved":"Ask when multiple cards are available");
    label(p,40,164,MUTED,line);panel(p,32,188,576,177,PANEL);
    unsigned selected=s->games_vmu_card_selected;
    unsigned start=selected/KUI_VMU_WIZARD_ROWS*KUI_VMU_WIZARD_ROWS;
    for(unsigned row=0;row<KUI_VMU_WIZARD_ROWS && start+row<info->count && start+row<KUI_VMU_GAME_INFO_CARDS_MAX;row++) {
        unsigned i=start+row,y=193+row*21;const struct kui_vmu_game_info_card *card=&info->cards[i];
        if(i==selected) panel(p,40,y,544,21,SELECTED);
        snprintf(line,sizeof(line),"%s",card->label);words(p,48,y+1,460,i==selected?WHITE:MUTED,line,false);
        snprintf(line,sizeof(line),"p%04u%s",(unsigned)card->pair,card->pair==info->default_pair?" Default":"");
        words(p,468,y+1,592,card->pair==info->default_pair?GREEN:MUTED,line,false);
    }
    if(!info->count) words(p,48,208,592,MUTED,s->games_vmu_loading?
        (s->games_vmu_disc?"Reading launch settings...":"Checking game cards..."):
        s->games_vmu_disc && !info->known?"Check the disc and SD card, then press A to retry.":
        info->enabled?"No imported versions; a game card is selected at launch.":"Physical cards are used for this game.",false);
    vmu_scrollbar(p,start/KUI_VMU_WIZARD_ROWS,selected%KUI_VMU_WIZARD_ROWS,info->count);
    const struct kui_app_status *deleted=&s->vmu_virtual_delete_status;
    if(!s->games_vmu_loading && deleted->passed && deleted->message[0])
        label(p,40,374,CYAN,deleted->message);
    else label(p,40,374,MUTED,s->games_vmu_disc?
        (s->games_vmu_loading?"Checking disc and virtual VMU preference...":!info->known?"A Retry   B Back to GD Play":
         !info->enabled?"A Boot with physical VMUs   B Back":info->count?
         "A Boot with this card   X Default   Y Always ask":"A Create game card and boot   B Back"):
        info->candidates_sequence?"A Use  X Default  Y Ask  R Card actions  START History":
        info->count?"R Card actions   START History":"A single existing card is selected automatically.");
    words(p,40,398,608,info->known?CYAN:AMBER,s->games_vmu_notice[0]?s->games_vmu_notice:info->notice,false);
}
static void games_check(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"Games / Check executable");
    words(p,40,140,608,CYAN,s->games_selected_path,false);
    panel(p,32,182,576,220,PANEL);
    const struct kui_app_status *status=v->app_status;
    words(p,48,204,592,status && status->passed?CYAN:AMBER,status && status->message[0]?status->message:
        "Check the selected executable without starting the game.",false);
    label(p,48,264,WHITE,"Uses your current options, including temporary baseline.");
    label(p,48,308,MUTED,"Checks layout, exact boot bytes, package and mapping.");
    label(p,48,332,MUTED,"Does not verify every sector or prove compatibility.");
    label(p,48,372,MUTED,"Preparation details are logged in Diagnostics.");
}
static void games_codec(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / ZSO codec");
    words(p,40,140,608,CYAN,s->games_selected_path,false);
    const char *names[]={"Standard LZ4","Historical LZO1X"};
    const char *details[]={"Standard ZSO files, including maxcso ZSO output.",
        "Legacy LZO1X ZSO files, including older GD ripper output."};
    for(unsigned i=0;i<2;i++) {
        unsigned y=184+i*78;panel(p,32,y,576,66,s->games_codec_selected==i?SELECTED:PANEL);
        label(p,48,y+10,WHITE,names[i]);words(p,48,y+34,592,MUTED,details[i],false);
    }
    label(p,40,354,MUTED,"Both dialects share the ZISO header. Select the known codec.");
    label(p,40,376,MUTED,"Failed data is never retried with another decoder.");
    game_options_notice(p,s);
}
static void games_extra_options(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Advanced");
    words(p,40,140,608,CYAN,s->games_detail.title[0]?s->games_detail.title:s->games_selected_path,false);
    games_variant_line(p,s,158);
    bool native_reader=kui_shell_games_retail_ready(s) && !s->games_launch_cdda &&
        s->games_detail.format!=KUI_GAME_IMAGE_ZSO;
    const char *names[]={"Boot encoding",native_reader?"Background reader":"Background speed","Image information","Developer tests","RAM patches","Restore defaults","Check executable","Temporary baseline","Virtual card slot","Recommended setup"};
    const char *encodings[]={"Automatic","Plain","Scrambled"};
    bool encoding=kui_shell_games_encoding_ready(s);
    bool speed=kui_shell_games_background_ready(s) && !s->games_launch_cdda;
    const char *values[]={encoding?encodings[s->games_launch_encoding<KUI_GAME_ENCODING_COUNT?s->games_launch_encoding:0]:"Automatic",
        speed?(native_reader?(s->games_launch_reader==KUI_GAME_READER_STANDARD?"Off":kui_shell_games_reader_label(s)):
            s->games_launch_reader==KUI_GAME_READER_EAGER?"Aggressive":"Normal"):"Unavailable","Open","Open",
        kui_shell_games_patches_ready(s)?(kui_game_ram_patches_enabled(&s->games_launch_patches)?"On":"Off"):"Unavailable","Apply",kui_shell_games_launch_ready(s)?"Run":"Unavailable",s->games_baseline?"On (unsaved)":"Off",
        kui_shell_games_vmu_slot_ready(s)?(s->games_launch_vmu_slot==KUI_GAME_VMU_SLOT_A1?"A1":"A2"):"Unavailable",s->games_detail.profile.matched?"Review":"No exact match"};
    _Static_assert(sizeof(names)/sizeof(names[0])==KUI_SHELL_GAME_TOOL_COUNT &&
                   sizeof(values)/sizeof(values[0])==KUI_SHELL_GAME_TOOL_COUNT,"one name and value per Advanced row");
    unsigned first=s->game_tools_selected>=8u?s->game_tools_selected-7u:0u;
    for(unsigned i=first;i<first+8u && i<KUI_SHELL_GAME_TOOL_COUNT;i++) {
        unsigned y=174+(i-first)*22;bool ready=i==KUI_SHELL_GAME_TOOL_ENCODING?encoding:i==KUI_SHELL_GAME_TOOL_SPEED?speed:
            i==KUI_SHELL_GAME_TOOL_PATCHES?kui_shell_games_patches_ready(s):
            (i==KUI_SHELL_GAME_TOOL_CHECK || i==KUI_SHELL_GAME_TOOL_BASELINE)?kui_shell_games_launch_ready(s):
            i==KUI_SHELL_GAME_TOOL_VMU_SLOT?kui_shell_games_vmu_slot_ready(s):true;
        panel(p,32,y,576,20,s->game_tools_selected==i?SELECTED:PANEL);
        label(p,48,y+4,ready?WHITE:MUTED,names[i]);
        words(p,350,y+4,592,ready?CYAN:MUTED,values[i],false);
    }
    list_scrollbar(p,600,174,174,first,8,KUI_SHELL_GAME_TOOL_COUNT);
    const char *hints[]={"Automatic uses the inspected CD boot encoding.",
        native_reader?"Choose New (X), Legacy (Y), or Off with A or left/right.":
            "Aggressive gives the background reader more work per step.",
        "Disc tracks, image format and boot file details.","Read tests run separately from normal game launches.",
        "Two one-time boot patches. Native games with CD music Off only.",
        "Save detected defaults for this image, including turning RAM patches Off.",
        "Check the executable and launch package without starting the game.",
        "Use defaults without saving. Select again to restore choices.",
        "Background loading's virtual card: A1 for games that only save there. Keep it empty.",
        "Review exact-image evidence and explicitly apply its recommended choices."};
    _Static_assert(sizeof(hints)/sizeof(hints[0])==KUI_SHELL_GAME_TOOL_COUNT,"one hint per Advanced row");
    const char *hint=hints[s->game_tools_selected<KUI_SHELL_GAME_TOOL_COUNT?s->game_tools_selected:0];
    if(s->games_detail.format==KUI_GAME_IMAGE_ZSO) {
        if(s->game_tools_selected==KUI_SHELL_GAME_TOOL_SPEED)
            hint="ZSO uses the Standard reader; background loading is unavailable.";
        else if(s->game_tools_selected==KUI_SHELL_GAME_TOOL_PATCHES)
            hint="RAM patches are unavailable for ZSO images.";
    }
    words(p,40,374,608,MUTED,hint,false);
    game_options_notice(p,s);
}
static void games_patches(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / RAM patches");
    words(p,40,140,608,CYAN,s->games_detail.title[0]?s->games_detail.title:s->games_selected_path,false);
    label(p,40,160,MUTED,"One-time 32-bit writes after the original boot file is checked.");
    for(unsigned row=0;row<KUI_GAME_RAM_PATCHES_COUNT*3u;row++) {
        unsigned slot=row/3u,field=row%3u,y=186+row*29u;
        const struct kui_game_ram_patch *patch=&s->games_launch_patches.entries[slot];
        bool selected=row==s->games_patch_selected;
        panel(p,32,y,576,25,selected?SELECTED:PANEL);
        char name[32],value[16];
        snprintf(name,sizeof(name),"Patch %u / %s",slot+1u,field==0?"Enabled":field==1?"Address":"Value");
        label(p,48,y+4,WHITE,name);
        if(!field) label(p,400,y+4,patch->enabled?AMBER:CYAN,patch->enabled?"On":"Off");
        else {
            uint32_t word=selected && s->games_patch_editing?s->games_patch_draft:field==1?patch->address:patch->value;
            snprintf(value,sizeof(value),"%08lX",(unsigned long)word);
            label(p,400,y+4,CYAN,value);
            if(selected && s->games_patch_editing) {
                unsigned digit=s->games_patch_digit<8?s->games_patch_digit:0;
                char prefix[9];memcpy(prefix,value,digit);prefix[digit]=0;
                char glyph[2]={value[digit],0};
                box(p,400+word_width(p,prefix,false),y+21,word_width(p,glyph,false),2,AMBER);
            }
        }
    }
    char range[100];
    uint32_t last=s->games_detail.boot_bytes>=4?KUI_GAME_RAM_PATCH_EXEC_ADDRESS+s->games_detail.boot_bytes-4u:KUI_GAME_RAM_PATCH_EXEC_ADDRESS;
    snprintf(range,sizeof(range),"Boot range: %08lX - %08lX (4-byte aligned)",
        (unsigned long)KUI_GAME_RAM_PATCH_EXEC_ADDRESS,(unsigned long)(last&~UINT32_C(3)));
    label(p,40,370,MUTED,range);
    game_options_notice(p,s);
}
static void games_tests(struct paint *p,const struct kui_shell *s) {
    title(p,40,108,"Games / Developer tests");
    words(p,40,140,608,CYAN,s->games_tests_from_options?s->games_selected_path:"SD loader diagnostics",false);
    bool smash=kui_shell_games_smash_native_ready(s);
    const char *names[]={"Image read test","Loader read test","Phantasy Star II VMU","Shining Force VMU"};
    const char *hints[]={"Read samples from the selected GDI.","Run the standalone SD loader test program.",
        "Start with VC2's shared test card in A1.","Start with VC2's shared test card in A1."};
    for(unsigned i=0;i<(smash?4u:2u);i++) {
        unsigned y=smash?164+i*52:186+i*72;bool ready=i || (kui_shell_games_image_ready(s) &&
            s->games_detail.format==KUI_GAME_IMAGE_GDI);
        panel(p,32,y,576,smash?46:62,s->game_tests_selected==i?SELECTED:PANEL);
        label(p,48,y+(smash?4u:8u),ready?WHITE:MUTED,names[i]);
        label(p,48,y+(smash?25u:34u),MUTED,ready?hints[i]:"Requires an inspected GDI image.");
    }
    if(smash) {
        label(p,40,376,MUTED,"VMU entries start the selected game directly.");
        label(p,40,394,MUTED,"Normal Smash Pack launch still opens its menu.");
    } else {
        label(p,40,360,MUTED,"These tests do not start a game.");
        label(p,40,392,MUTED,"Each test has a separate confirmation before it runs.");
    }
}
/* ---- File Manager ---- */
/* Long paths keep their end, the folder you are in, behind "...". */
static void path_words(struct paint *p,unsigned x,unsigned y,unsigned right,uint16_t color,const char *path) {
    const char *start=path?path:"";
    unsigned width=kui_shell_font_width(start,false),room=right>x?right-x:0;
    bool clipped=false;
    if(width>room) {
        unsigned dots=kui_shell_font_width("...",false)+KUI_SHELL_FONT_LETTER_SPACING;
        room=room>dots?room-dots:0;
        while(*start && width>room) {
            uint32_t scalar;
            size_t bytes=kui_utf8_next(start,&scalar);
            unsigned advance=kui_shell_font_advance(scalar,false);
            if(!advance)advance=kui_shell_font_advance('?',false);
            unsigned step=advance+KUI_SHELL_FONT_LETTER_SPACING;
            width=width>step?width-step:0;
            start+=bytes;
        }
        clipped=true;
    }
    char shown[KUI_FILES_PATH_CAP+4];
    snprintf(shown,sizeof(shown),"%s%.*s",clipped?"...":"",(int)(KUI_FILES_PATH_CAP-1),start);
    words(p,x,y,right,color,shown,false);
}
/* DIR, or the extension in capitals (four letters at most), or FILE. */
static void files_tag(char out[8],const struct kui_files_entry *e) {
    const char *dot=e->directory?NULL:strrchr(e->name,'.');
    if(e->directory) {snprintf(out,8,"DIR");return;}
    if(!dot || dot==e->name || !dot[1] || strlen(dot+1)>4) {snprintf(out,8,"FILE");return;}
    unsigned n=0;
    for(const char *c=dot+1;*c && n<4;c++) out[n++]=(char)(*c>='a' && *c<='z'?*c-32:*c);
    out[n]=0;
}
static void files_progress(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v,unsigned top) {
    const struct kui_app_status *st=v->app_status;
    enum kui_files_op op=s->files_job.op;
    bool deleting=op==KUI_FILES_OP_DELETE || op==KUI_FILES_OP_DELETE_MARKED;
    panel(p,32,top,576,392-top,PANEL);
    label(p,48,top+12,CYAN,op==KUI_FILES_OP_COPY?"Copying":op==KUI_FILES_OP_MOVE?"Moving":
        deleting?"Deleting":op==KUI_FILES_OP_RENAME?"Renaming":op==KUI_FILES_OP_MKDIR?
        "Creating folder":"Checking");
    words(p,48,top+36,592,WHITE,st && st->message[0]?st->message:s->files_notice,false);
    box(p,48,top+62,544,10,EDGE);
    if(st && st->total) box(p,48,top+62,(unsigned)(544u*(st->done<st->total?st->done:st->total)/st->total),10,CYAN);
    if(st && st->total && op==KUI_FILES_OP_COPY) {
        unsigned tenths=kui_shell_progress_tenths(st->done,st->total);
        /* Both passes over every file count, so the total is twice its size. */
        unsigned shift=st->total>>20?20u:10u;
        unsigned did=(unsigned)((st->done<st->total?st->done:st->total)*10u>>shift),all=(unsigned)(st->total*10u>>shift);
        char amount[32],line[96];
        if(all<1000u) snprintf(amount,sizeof(amount),"%u.%u of %u.%u",did/10u,did%10u,all/10u,all%10u);
        else snprintf(amount,sizeof(amount),"%u of %u",did/10u,all/10u);
        snprintf(line,sizeof(line),"%u.%u%%   %s %s: each file is copied, then read back",tenths/10u,tenths%10u,
            amount,shift==20u?"MiB":"KiB");
        label(p,48,top+82,MUTED,line);
    }
    label(p,48,368,MUTED,op==KUI_FILES_OP_COPY?"B stops safely; the partial copy is removed.":
        deleting?"B stops; items already deleted stay deleted.":"B stops safely.");
}
static void files(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_files_page *l=kui_shell_files_page(s,false);
    unsigned first=s->files_scroll.first,count=0;
    title(p,40,108,s->files_screenshots?"Screenshot gallery":"File Manager");
    if(s->files_free_known) {
        char spare[16],all[16],line[48];
        kui_files_size_text(spare,s->files_free_bytes);kui_files_size_text(all,s->files_total_bytes);
        snprintf(line,sizeof(line),"%s free of %s",spare,all);
        words(p,608-kui_shell_font_width(line,false),112,608,MUTED,line,false);
    }
    path_words(p,40,136,608,CYAN,s->files_path);
    label(p,40,160,v->busy?MUTED:WHITE,"A Open   X Actions   Y New folder   R Refresh");
    if(v->busy && s->files_running) {files_progress(p,s,v,190);return;}
    panel(p,32,190,576,178,PANEL);
    if(!l->count) label(p,48,206,MUTED,v->busy?"Reading folder...":l->message[0]?l->message:"This folder is empty.");
    for(;count<KUI_FILES_ROWS;count++) {
        const struct kui_files_entry *e=kui_shell_files_row(s,false,first+count);
        if(!e)break;
        unsigned y=196+count*21;
        bool chosen=first+count==l->before+s->files_selected;
        if(chosen) panel(p,40,y,548,21,SELECTED);
        char tag[8],size[16];
        files_tag(tag,e);
        uint16_t ink=e->disabled?AMBER:chosen?WHITE:MUTED;
        label(p,50,y+1,e->disabled?AMBER:e->directory?CYAN:MUTED,tag);
        words(p,100,y+1,e->directory?584:500,ink,e->name,false);
        if(!e->directory) {
            kui_files_size_text(size,e->bytes);
            unsigned width=kui_shell_font_width(size,false);
            words(p,584-width,y+1,584,chosen?WHITE:MUTED,size,false);
        }
    }
    list_scrollbar(p,592,196,168,first,count,l->total);
    const char *notice=s->files_notice[0]?s->files_notice:count?l->message:"";
    label(p,40,378,s->files_notice[0]&&s->files_notice_error?AMBER:CYAN,notice);
    char line[160];
    if(s->files_notice_detail[0]) snprintf(line,sizeof(line),"%s",s->files_notice_detail);
    else if(count) {
        const struct kui_files_entry *e=s->files_selected<l->count?&l->entries[s->files_selected]:&l->entries[0];
        char when[20];
        kui_files_date_text(when,e->date,e->time);
        snprintf(line,sizeof(line),"Items %u-%u of %u   Modified %s%s%s",first+1,first+count,l->total,when,
            e->attributes&AM_RDO?"   Read-only":"",e->attributes&AM_HID?"   Hidden":"");
    } else line[0]=0;
    label(p,40,396,MUTED,line);
}
static void files_actions(struct paint *p,const struct kui_shell *s) {
    static const char *const names[]={"Open","Copy to another folder","Move to another folder","Rename",
        "Delete","Details","New folder here","Screenshot gallery","Card space"};
    static const char *const notes[]={"Open the folder, game, song or picture.",
        "Choose a folder; the copy is read back and checked.",
        "Choose a folder; moving on the same card is instant.",
        "Type a new name with the on-screen keyboard.",
        "Review what will be deleted, then confirm.",
        "Size, date, and what a folder holds.",
        "Create a folder in this folder.","Browse saved K-UI captures and open their BMP images.",
        "Measure this folder, largest first; mark items and delete them."};
    const struct kui_files_page *page=kui_shell_files_page(s,false);
    const struct kui_files_entry *e=s->files_selected<page->count?&page->entries[s->files_selected]:NULL;
    char path[KUI_FILES_PATH_CAP];
    bool usable=e && !e->disabled && kui_files_join(path,s->files_path,e->name);
    bool locked=usable && kui_files_protected(path);
    unsigned selected=s->files_action_selected<9?s->files_action_selected:0;
    title(p,40,108,"File actions");
    words(p,40,138,608,CYAN,e?e->name:"No item selected",false);
    for(unsigned i=0;i<9;i++) {
        unsigned y=156+i*22;
        bool off=i<6 && (!usable || (locked && i>=2 && i<=4));
        panel(p,32,y,576,21,selected==i?SELECTED:PANEL);
        if(selected==i) box(p,32,y+3,3,15,PINK);
        label(p,48,y+2,off?AMBER:selected==i?WHITE:MUTED,names[i]);
    }
    label(p,40,366,MUTED,notes[selected]);
    label(p,40,390,s->files_notice[0]?AMBER:locked?PINK:MUTED,s->files_notice[0]?s->files_notice:
        locked?"K-UI needs this to start: move, rename and delete are off.":!usable?
        "K-UI cannot use this name; rename it on a computer.":"");
}
/* Card space: the largest items of one folder, eight rows at a time. */
static void files_space(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_files_sizes_view *l=&s->space;
    const struct kui_app_status *st=v->app_status;
    char line[160];
    title(p,40,108,"Card space");
    if(s->files_free_known) {
        char spare[16],all[16];
        kui_files_size_text(spare,s->files_free_bytes);kui_files_size_text(all,s->files_total_bytes);
        snprintf(line,sizeof(line),"%s free of %s",spare,all);
        words(p,608-kui_shell_font_width(line,false),112,608,MUTED,line,false);
    }
    path_words(p,40,136,608,CYAN,s->files_path);
    if(v->busy && s->files_running) {files_progress(p,s,v,190);return;}
    char size[16];
    kui_files_size_text(size,s->space_marked_bytes);
    if(s->space_review) {
        if(s->space_marked==1u) snprintf(line,sizeof(line),"DELETE THIS ITEM? %s",size);
        else snprintf(line,sizeof(line),"DELETE THESE %u ITEMS? %s",s->space_marked,size);
        label(p,40,160,AMBER,line);
    } else label(p,40,160,v->busy?MUTED:WHITE,"A Mark   X Delete marked   R Measure again");
    bool measuring=!l->count && !s->files_preview.status.complete;
    panel(p,32,190,576,measuring?206:178,PANEL);
    if(measuring) {
        words(p,48,206,592,WHITE,st && st->message[0]?st->message:"Measuring...",false);
        label(p,48,368,MUTED,"B stops the measuring.");
        return;
    }
    if(!l->count) words(p,48,206,592,MUTED,l->present?(l->items?"Press R to measure this folder again.":
            l->unknown?"The items here could not be measured.":"This folder is empty."):
        !s->space_ready && s->files_preview.status.message[0]?s->files_preview.status.message:
        "Press R to measure this folder again.",false);
    for(unsigned i=0;i<l->count;i++) {
        const struct kui_files_sized *e=&l->rows[i];
        unsigned y=196+i*21;
        bool chosen=l->first+i==s->space_selected;
        if(chosen) panel(p,40,y,548,21,SELECTED);
        unsigned at=l->first+i;
        bool marked=s->space_review || (at<KUI_FILES_SIZES_MAX && (s->space_marks[at/32u]>>(at%32u)&1u));
        label(p,50,y+1,marked?AMBER:e->keep?PINK:e->directory?CYAN:MUTED,
            marked?"DEL":e->keep?"KEEP":e->directory?"DIR":"FILE");
        words(p,100,y+1,500,chosen?WHITE:MUTED,e->name,false);
        kui_files_size_text(size,e->bytes);
        words(p,584-kui_shell_font_width(size,false),y+1,584,chosen?WHITE:MUTED,size,false);
    }
    list_scrollbar(p,592,196,168,l->first,l->count,l->total);
    if(s->space_review) label(p,40,378,AMBER,"This cannot be undone.   A Delete   B Cancel");
    else if(!s->files_notice[0] && s->space_marked) {
        kui_files_size_text(size,s->space_marked_bytes);
        snprintf(line,sizeof(line),"%u marked, %s",s->space_marked,size);
        label(p,40,378,CYAN,line);
    }
    else if(s->files_notice[0]) words(p,40,378,608,s->files_notice_error?AMBER:CYAN,s->files_notice,false);
    if(s->files_notice_detail[0]) snprintf(line,sizeof(line),"%s",s->files_notice_detail);
    else if(!l->count) line[0]=0;
    else {
        unsigned n=(unsigned)snprintf(line,sizeof(line),"Items %u-%u of %u",l->first+1u,l->first+l->count,l->total);
        if(l->items>l->listed) n+=(unsigned)snprintf(line+n,sizeof(line)-n,"   Largest %u of %u",l->listed,l->items);
        if(l->unknown) snprintf(line+n,sizeof(line)-n,"   %u not measured",l->unknown);
    }
    words(p,40,396,608,MUTED,line,false);
}
static void files_pick(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_files_page *l=kui_shell_files_page(s,true);
    bool copy=s->files_job.op==KUI_FILES_OP_COPY;
    unsigned first=s->files_pick_scroll.first,count=0;
    title(p,40,108,s->files_pick_import?"Choose an external save":
        s->files_pick_compare?(s->system_compare_bios?"Choose a BIOS image":"Choose a settings-flash image"):
        copy?"Copy to a folder":"Move to a folder");
    path_words(p,40,138,608,CYAN,s->files_pick_path);
    panel(p,32,166,576,204,PANEL);
    if(!l->count) label(p,48,188,MUTED,v->busy?"Reading folder...":l->message[0]?l->message:(s->files_pick_compare || s->files_pick_import)?"No files here.":"No folders here.");
    for(;count<KUI_FILES_ROWS;count++) {
        const struct kui_files_entry *e=kui_shell_files_row(s,true,first+count);
        if(!e)break;
        unsigned y=174+count*23;
        bool chosen=first+count==l->before+s->files_pick_selected;
        if(chosen) {panel(p,40,y,548,23,SELECTED);box(p,40,y+4,3,15,PINK);}
        bool wrong_size=s->files_pick_compare && !e->directory &&
            e->bytes!=(s->system_compare_bios?2097152u:131072u);
        words(p,52,y+2,(s->files_pick_compare || s->files_pick_import)?492:584,e->disabled || wrong_size?AMBER:
            chosen?WHITE:MUTED,e->name,false);
        if(s->files_pick_compare || s->files_pick_import) {
            char size[16];kui_files_size_text(size,e->bytes);
            label(p,504,y+2,MUTED,e->directory?"Folder":size);
        }
    }
    list_scrollbar(p,592,174,184,first,count,l->total);
    label(p,40,376,v->busy?MUTED:WHITE,s->files_pick_import?"A Open folder / check save":
        s->files_pick_compare?"A Open folder / compare file":
        copy?"A Open folder   Y Copy here":"A Open folder   Y Move here");
    char line[180];
    if(count && l->message[0]) snprintf(line,sizeof(line),"%s",l->message);
    else if(s->files_pick_import) snprintf(line,sizeof(line),"Choose VMS, VMI or DCI. Import creates an SD backup only.");
    else if(s->files_pick_compare) snprintf(line,sizeof(line),"%s",s->system_compare_bios?
        "Exact 2 MiB image required. Comparison is read-only.":
        "Exact 128 KiB image required. Comparison is read-only.");
    else snprintf(line,sizeof(line),"%s %s",copy?"Copying":"Moving",kui_files_leaf(s->files_job.source));
    label(p,40,396,count && l->message[0]?AMBER:MUTED,line);
}
static void files_summary(char out[96],const struct kui_files_preview *pv) {
    char size[16];
    kui_files_size_text(size,pv->bytes);
    if(pv->directory) snprintf(out,96,"Holds %u file%s and %u folder%s, %s",pv->files,pv->files==1?"":"s",
        pv->folders,pv->folders==1?"":"s",size);
    else snprintf(out,96,"%s (%llu bytes)",size,(unsigned long long)pv->bytes);
}
/* The second question before saves are deleted, moved or renamed. */
static void files_saves_question(struct paint *p,const struct kui_shell *s) {
    static const char *const holds[]={"saves","every virtual memory card and its game saves",
        "stored memory cards and their save history","memory card and system backups"};
    static const char *const part[]={"saves","the virtual memory cards games save to",
        "the stored memory cards and save history","the memory card and system backups"};
    enum kui_files_op op=s->files_job.op;
    const char *path=s->files_job.source,*what=op==KUI_FILES_OP_MOVE?"Move":op==KUI_FILES_OP_RENAME?"Rename":"Delete";
    unsigned kind=(unsigned)kui_shell_files_saves(s),depth=0;
    if(kind>=sizeof(holds)/sizeof(holds[0])) kind=0;
    for(const char *c=path;*c;c++) depth+=*c=='/';
    char line[160];
    title(p,40,108,what);
    box(p,32,136,576,272,NAVY);panel(p,48,142,544,258,PANEL);box(p,52,146,536,4,AMBER);
    label(p,72,166,AMBER,"THIS HOLDS SAVES. ARE YOU SURE?");
    words(p,72,196,568,CYAN,kui_files_leaf(path),false);
    label(p,72,224,WHITE,depth==2?"This folder holds":"This is part of");
    snprintf(line,sizeof(line),"%s.",depth==2?holds[kind]:part[kind]);
    label(p,72,244,WHITE,line);
    label(p,72,274,AMBER,op==KUI_FILES_OP_DELETE?"Deleting it loses them for good.":"K-UI looks for them only here.");
    label(p,72,294,AMBER,op==KUI_FILES_OP_DELETE?"There is no way to get them back.":
        op==KUI_FILES_OP_MOVE?"After a move it no longer finds them.":"After a rename it no longer finds them.");
    label(p,72,352,CYAN,"A Keep it");
    snprintf(line,sizeof(line),"X %s it anyway",what);
    label(p,384,352,AMBER,line);
}
static void files_confirm(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    if(s->files_saves_asked) {files_saves_question(p,s);return;}
    bool game=s->files_from_games;
    if(game && v->busy && s->files_running) {
        title(p,40,108,"Delete");files_progress(p,s,v,136);return;
    }
    if(game && s->files_game_done) {
        title(p,40,108,"Delete");
        box(p,32,136,576,272,NAVY);panel(p,48,142,544,258,PANEL);box(p,52,146,536,4,PINK);
        words(p,72,166,568,s->files_notice_error?AMBER:WHITE,s->files_notice,false);
        words(p,72,196,568,MUTED,s->files_notice_detail,false);
        if(s->files_free_known) {
            char spare[16],all[16],room[48];
            kui_files_size_text(spare,s->files_free_bytes);kui_files_size_text(all,s->files_total_bytes);
            snprintf(room,sizeof(room),"%s free of %s",spare,all);
            label(p,72,250,MUTED,room);
        }
        label(p,72,352,CYAN,"A or B: back to Games");
        return;
    }
    const struct kui_files_preview *pv=&s->files_preview;
    enum kui_files_op op=s->files_job.op;
    const char *verb=op==KUI_FILES_OP_COPY?"COPY":op==KUI_FILES_OP_MOVE?"MOVE":"DELETE";
    char line[200],summary[96];
    title(p,40,108,op==KUI_FILES_OP_COPY?"Copy":op==KUI_FILES_OP_MOVE?"Move":"Delete");
    box(p,32,136,576,272,NAVY);panel(p,48,142,544,258,PANEL);box(p,52,146,536,4,PINK);
    words(p,72,196,568,CYAN,kui_files_leaf(s->files_job.source),false);
    if(v->busy) {
        label(p,72,166,WHITE,"CHECKING...");
        words(p,72,222,568,MUTED,v->app_status && v->app_status->message[0]?v->app_status->message:pv->status.message,false);
        label(p,72,352,MUTED,"B stops the check");
        return;
    }
    if(!kui_shell_files_ready(s)) {
        snprintf(line,sizeof(line),"CANNOT %s THIS ITEM",verb);
        label(p,72,166,AMBER,line);
        words(p,72,230,568,AMBER,pv->status.message[0]?pv->status.message:"The check did not finish.",false);
        label(p,384,352,WHITE,"B Back");
        return;
    }
    snprintf(line,sizeof(line),"%s THIS %s?",verb,game?"GAME":pv->directory?"FOLDER":"FILE");
    label(p,72,166,WHITE,line);
    if(op==KUI_FILES_OP_MOVE && pv->directory) snprintf(summary,sizeof(summary),"The folder and everything in it");
    else files_summary(summary,pv);
    label(p,72,222,MUTED,summary);
    if(op==KUI_FILES_OP_DELETE) {
        label(p,72,250,AMBER,"This cannot be undone.");
        if(game) label(p,72,274,MUTED,"Its saves, box art and settings stay on the card.");
        if(pv->read_only) {
            bool folder_read_only=pv->directory && (pv->attributes&AM_RDO);
            unsigned inside=pv->read_only-(folder_read_only?1u:0u);
            if(!pv->directory) snprintf(line,sizeof(line),"This file is read-only.");
            else if(!inside) snprintf(line,sizeof(line),"This folder is read-only.");
            else snprintf(line,sizeof(line),"%s%u read-only item%s inside.",
                folder_read_only?"Read-only folder. ":"",inside,inside==1?"":"s");
            label(p,72,game?295:274,AMBER,line);
            if(!game) label(p,72,295,MUTED,"Deleting may clear read-only flags.");
        }
        label(p,72,318,MUTED,"B stops part way. Items already deleted stay deleted.");
        label(p,72,352,CYAN,"A Delete");
    } else {
        char where[KUI_FILES_PATH_CAP+8];
        unsigned y=276;
        snprintf(where,sizeof(where),"To: %s",s->files_job.target);
        path_words(p,72,250,568,MUTED,where);
        if(pv->renamed) {
            snprintf(line,sizeof(line),"That name is taken there; it will be %s",s->files_job.name);
            words(p,72,y,568,AMBER,line,false);
            y+=24;
        }
        if(op==KUI_FILES_OP_COPY && pv->free_known) {
            char free_text[16];
            kui_files_size_text(free_text,pv->free_bytes);
            snprintf(line,sizeof(line),"%s free on the card.",free_text);
            label(p,72,y,MUTED,line);
            y+=24;
        }
        label(p,72,y,MUTED,op==KUI_FILES_OP_COPY?"The copy is read back and checked; B stops safely.":
            "Moving on the same card is instant.");
        label(p,72,352,CYAN,op==KUI_FILES_OP_COPY?"A Copy":"A Move");
    }
    label(p,384,352,WHITE,"B Cancel");
}
static void files_info(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_files_preview *pv=&s->files_preview;
    const char *path=s->files_job.source,*name=kui_files_leaf(path);
    char line[200],size[16],when[20];
    title(p,40,108,"Details");
    words(p,40,140,608,CYAN,name,false);
    panel(p,32,168,576,232,PANEL);
    if(v->busy || !pv->status.complete) {
        label(p,48,184,CYAN,"Reading details...");
        if(v->app_status && v->app_status->message[0]) words(p,48,210,592,MUTED,v->app_status->message,false);
        return;
    }
    if(!pv->status.passed) {
        words(p,48,184,592,AMBER,pv->status.message,false);
        return;
    }
    enum kui_files_kind kind=kui_files_kind(name,pv->directory);
    const char *dot=strrchr(name,'.');
    snprintf(line,sizeof(line),"Type: %s",kind==KUI_FILES_KIND_FOLDER?"Folder":kind==KUI_FILES_KIND_GDI?"GDI game image":
        kind==KUI_FILES_KIND_AUDIO?"Music (WAV or Ogg)":kind==KUI_FILES_KIND_PICTURE?"Picture":
        dot && dot!=name && dot[1]?"File":"File without an extension");
    label(p,48,180,WHITE,line);
    kui_files_size_text(size,pv->bytes);
    if(pv->directory) snprintf(line,sizeof(line),"Holds %u file%s and %u folder%s, %s in all",pv->files,pv->files==1?"":"s",
        pv->folders,pv->folders==1?"":"s",size);
    else snprintf(line,sizeof(line),"Size: %s (%llu bytes)",size,(unsigned long long)pv->bytes);
    words(p,48,206,592,WHITE,line,false);
    kui_files_date_text(when,pv->date,pv->time);
    snprintf(line,sizeof(line),"Modified: %s",when);
    label(p,48,232,WHITE,line);
    snprintf(line,sizeof(line),"Attributes: %s%s%s%s",pv->attributes&(AM_RDO|AM_HID|AM_SYS)?"":"None",
        pv->attributes&AM_RDO?"Read-only ":"",pv->attributes&AM_HID?"Hidden ":"",pv->attributes&AM_SYS?"System":"");
    label(p,48,258,WHITE,line);
    char parent[KUI_FILES_PATH_CAP],where[KUI_FILES_PATH_CAP+8];
    if(!kui_files_parent(parent,path)) parent[0]=0;
    snprintf(where,sizeof(where),"In: %s",parent);
    path_words(p,48,284,592,MUTED,where);
    if(kui_files_protected(path)) label(p,48,318,PINK,"K-UI needs this to start; it cannot be moved, renamed or deleted.");
    else if(kui_files_part_name(name)) label(p,48,318,AMBER,"A copy K-UI did not finish; it can be deleted.");
    if(pv->directory && pv->read_only) {
        snprintf(line,sizeof(line),"%u read-only item%s inside.",pv->read_only,pv->read_only==1?"":"s");
        label(p,48,344,MUTED,line);
    }
}
static void files_view(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_files_picture *pic=&s->files_picture;
    title(p,40,108,kui_files_leaf(pic->path));
    if(!pic->ok && !v->busy) {
        panel(p,32,136,576,120,PANEL);
        words(p,48,152,592,AMBER,pic->message[0]?pic->message:"This picture could not be shown.",false);
        label(p,48,180,MUTED,"PNG, JPEG, BMP and 16-bit PVR pictures up to 3 MB can be shown.");
        label(p,48,206,MUTED,"B returns to the File Manager.");
        return;
    }
    box(p,38,134,KUI_FILES_PICTURE_EDGE+4,KUI_FILES_PICTURE_EDGE+4,EDGE);
    if(pic->ok && v->files_picture) cover_image(p,40,136,KUI_FILES_PICTURE_EDGE,v->files_picture);
    else box(p,40,136,KUI_FILES_PICTURE_EDGE,KUI_FILES_PICTURE_EDGE,PANEL);
    if(!pic->ok) {label(p,336,140,CYAN,"Loading picture...");return;}
    char line[160],size[16];
    label(p,336,140,CYAN,pic->format && pic->format[0]?pic->format:"Picture");
    snprintf(line,sizeof(line),"%u x %u pixels",pic->width,pic->height);
    label(p,336,166,WHITE,line);
    kui_files_size_text(size,pic->bytes);
    snprintf(line,sizeof(line),"File: %s",size);
    label(p,336,192,WHITE,line);
    char parent[KUI_FILES_PATH_CAP];
    if(kui_files_parent(parent,pic->path)) path_words(p,336,218,608,MUTED,parent);
    label(p,336,258,MUTED,"Shown fitted to this square.");
}
/* FTP server: the address and password large, then each client's
 * transfer, the session's totals and its latest event. */
static void browser_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    title(p,40,108,"SD card in browser");
    label(p,40,142,MUTED,"Download screenshots, support reports and exported saves.");
    panel(p,32,174,576,178,PANEL);
    /* Ready can outlive a link and its address. Never echo the old Ready message. */
    const struct kui_browser_status *b=&s->browser;
    if(b->state==KUI_BROWSER_READY) {
        if(b->link && b->url[0]) {
            label(p,48,192,CYAN,"Open this address on your local network");
            const char *folder=s->browser_from_report?saved_report(s):NULL;
            const char *url=b->url;
            char direct[KUI_BROWSER_URL_CAP+24];
            if(folder && !strncmp(folder,"REPORT-",7u) && strlen(folder)==13u &&
               strspn(folder+7,"0123456789")==6u) {
                snprintf(direct,sizeof(direct),"%sreports/%.13s/",b->url,folder);
                url=direct;
            }
            words(p,48,230,592,CYAN,url,word_width(p,url,true)<=544u);
            words(p,48,274,592,MUTED,b->adapter,false);
        } else {
            label(p,48,192,AMBER,b->wifi?"Reconnecting to Wi-Fi...":"Waiting for network link...");
            label(p,48,242,MUTED,"The current address will appear when connected.");
        }
    } else {
        words(p,48,192,592,b->state==KUI_BROWSER_FAILED?AMBER:CYAN,b->message[0]?b->message:"Ready to start",false);
        if(!v->busy)label(p,48,242,MUTED,"A starts the server on your local network.");
    }
    char line[160];snprintf(line,sizeof(line),"Requests %u   Downloads %u   Errors %u",b->requests,b->downloads,b->failures);
    label(p,48,316,MUTED,line);
}
static void ftp_client(struct paint *p,const struct kui_ftp_client *c,unsigned y) {
    char line[160],done[16],total[16],rate[16];
    snprintf(line,sizeof(line),"%u.%u.%u.%u",c->ip[0],c->ip[1],c->ip[2],c->ip[3]);
    label(p,48,y,WHITE,line);
    if(!c->sending && !c->receiving) {
        words(p,184,y,592,MUTED,c->logged_in?"Logged in, waiting":"Connected, not logged in",false);
        return;
    }
    snprintf(line,sizeof(line),"%s %s",c->sending?"Sending":"Receiving",c->name);
    words(p,184,y,480,CYAN,line,false);
    kui_files_size_text(rate,c->rate);
    snprintf(line,sizeof(line),"%s/s",rate);
    words(p,488,y,592,MUTED,line,false);
    kui_files_size_text(done,c->done);
    if(c->total) {
        kui_files_size_text(total,c->total);
        unsigned tenths=kui_shell_progress_tenths(c->done,c->total);
        box(p,48,y+26,296,6,EDGE);
        box(p,48,y+26,(unsigned)(296u*(c->done<c->total?c->done:c->total)/c->total),6,CYAN);
        snprintf(line,sizeof(line),"%u%%  %s of %s",tenths/10u,done,total);
        words(p,356,y+19,592,MUTED,line,false);
    } else {
        snprintf(line,sizeof(line),"%s received so far",done);
        words(p,48,y+19,592,MUTED,line,false);
    }
}
/* Both the BBA and SCI summaries lead with a rate. Leave their full
 * diagnostics intact in the log and make space for a retained failure. */
static int ftp_rate_length(const char *line) {
    const char *end=strstr(line,"KiB/s");
    return end?(int)(end-line)+5:(int)strlen(line);
}
static void ftp_page(struct paint *p,const struct kui_shell_view *v) {
    const struct kui_ftp_status *f=v->ftp;
    char line[160];
    title(p,40,108,"FTP Server");
    if(!f || f->state==KUI_FTP_STARTING) {
        panel(p,32,140,576,112,PANEL);
        label(p,48,152,CYAN,f && f->message[0]?f->message:"Starting");
        label(p,48,180,MUTED,"Connect the Broadband Adapter to your router, or use a W5500");
        label(p,48,200,MUTED,"or Wi-Fi board on SCI. B stops the server.");
        return;
    }
    bool ready=f->state==KUI_FTP_READY;
    panel(p,32,136,576,80,PANEL);
    if(ready) {
        if(f->port==KUI_FTP_PORT) snprintf(line,sizeof(line),"ftp://%u.%u.%u.%u",f->ip[0],f->ip[1],f->ip[2],f->ip[3]);
        else snprintf(line,sizeof(line),"ftp://%u.%u.%u.%u:%u",f->ip[0],f->ip[1],f->ip[2],f->ip[3],f->port);
        words(p,48,141,592,CYAN,line,true);
        snprintf(line,sizeof(line),"User: kui   Password: %s",f->password);
        words(p,48,167,592,WHITE,line,true);
        label(p,48,194,f->link?MUTED:AMBER,f->link?f->adapter:f->wifi?"Wi-Fi connection lost; the board is reconnecting":
            "No cable link: check the network cable");
    } else {
        bool failed=f->state==KUI_FTP_FAILED;
        words(p,48,141,592,failed?AMBER:CYAN,failed?"The FTP server stopped":"The FTP server is off",true);
        label(p,48,170,failed?AMBER:MUTED,f->message);
        label(p,48,192,MUTED,f->power_off ? "Power cycle before using the SD card again." :
              "A starts it again. B returns to Network.");
    }
    panel(p,32,222,576,124,PANEL);
    unsigned rows=0;
    for(unsigned i=0;i<KUI_FTP_SESSIONS;i++) {
        if(!f->clients[i].active) continue;
        ftp_client(p,&f->clients[i],228+rows*40);
        ++rows;
    }
    if(!rows) {
        label(p,48,232,MUTED,!ready?"No clients connected.":f->connections?
            "Waiting for the next client.":"No client connected yet.");
        if(ready) {
            label(p,48,252,MUTED,"Connect to the address above in passive mode.");
            label(p,48,284,MUTED,"Plain FTP is not encrypted: use it on your home network.");
        }
    }
    char in[16],out[16];
    kui_files_size_text(in,f->bytes_in);
    kui_files_size_text(out,f->bytes_out);
    snprintf(line,sizeof(line),"Received %u file%s (%s), sent %u (%s)",f->files_in,f->files_in==1?"":"s",in,
        f->files_out,out);
    words(p,200,114,608,MUTED,line,false);
    if(f->failures) {
        snprintf(line,sizeof(line),"%.*s%s%.*s",ftp_rate_length(f->last_in),f->last_in,
            f->last_in[0] && f->last_out[0]?"   ":"",ftp_rate_length(f->last_out),f->last_out);
        words(p,40,352,438,CYAN,line,false);
        snprintf(line,sizeof(line),"%u failed",f->failures);
        label(p,450,352,AMBER,line);
        words(p,40,373,348,AMBER,f->failed_transfer,false);
        if(f->event_count && !strstr(f->events[0]," stopped: ")) label(p,358,373,MUTED,f->events[0]);
        label(p,40,394,AMBER,f->failure_reason);
        return;
    }
    /* The last upload's and download's speeds stay until the next one the
     * same way ends; recent events, newest first, fill the rest. */
    const char *lines[3];
    uint16_t colors[3];
    unsigned count=0;
    if(f->last_in[0]) {lines[count]=f->last_in;colors[count++]=CYAN;}
    if(f->last_out[0]) {lines[count]=f->last_out;colors[count++]=CYAN;}
    for(unsigned i=0;i<f->event_count && count<3;i++) {lines[count]=f->events[i];colors[count++]=i?MUTED:WHITE;}
    for(unsigned i=0;i<count;i++) label(p,40,352+i*21,colors[i],lines[i]);
}
/* Four bars for a network's signal. */
static void signal_bars(struct paint *p,unsigned x,unsigned y,int8_t rssi,bool selected) {
    unsigned bars=rssi>=-55?4u:rssi>=-67?3u:rssi>=-75?2u:1u;
    for(unsigned i=0;i<4;i++) box(p,x+i*6,y+13-(i+1)*3,4,(i+1)*3,i<bars?(selected?WHITE:CYAN):EDGE);
}
#define WIFI_ROWS 8u
static void wifi_page(struct paint *p,const struct kui_shell *s,const struct kui_shell_view *v) {
    const struct kui_wifi_view *w=&s->wifi;
    const struct kwh_wifi *st=&w->wifi;
    char line[128];
    title(p,40,108,"Wi-Fi");
    if(!w->found) {
        label(p,40,138,MUTED,"The Wi-Fi board on the SCI port (XIAO ESP32-C5 with K-UI's firmware).");
        panel(p,32,164,576,200,PANEL);
        label(p,48,176,w->failed?AMBER:CYAN,w->message[0]?w->message:"Looking for the Wi-Fi board");
        if(!w->working && w->failed) {
            label(p,48,210,MUTED,"Its select goes to GPIO6 (or GPIO7), READY to GPIO5, and it takes");
            label(p,48,230,MUTED,"5 V. Load its firmware first: see firmware/kui-wifi on GitHub.");
            label(p,48,264,MUTED,"X looks again. A W5500 on the port is not affected.");
        }
        return;
    }
    label(p,40,136,MUTED,w->board);
    if(w->firmware_updating) {
        panel(p,32,174,576,190,PANEL);
        label(p,48,190,CYAN,"Updating the Wi-Fi board");
        label(p,48,222,w->failed?AMBER:WHITE,w->message);
        char done[16],total[16];
        kui_files_size_text(done,w->firmware_done);
        kui_files_size_text(total,w->firmware_total);
        snprintf(line,sizeof(line),"%s / %s",done,total);
        label(p,48,258,MUTED,line);
        unsigned filled=w->firmware_total?(unsigned)((uint64_t)w->firmware_done*536u/w->firmware_total):0;
        if(filled>536u) filled=536u;
        box(p,48,284,536,12,EDGE);
        if(filled) box(p,48,284,filled,12,CYAN);
        label(p,48,320,MUTED,w->firmware_committing?"Finishing and checking the restarted board...":
            "B stops before the new firmware is activated.");
        return;
    }
    uint16_t color=st->state==KWM_WIFI_ONLINE?CYAN:st->state==KWM_WIFI_BAD_PASSWORD||st->state==KWM_WIFI_NOT_FOUND?AMBER:WHITE;
    if(st->state==KWM_WIFI_ONLINE) snprintf(line,sizeof(line),"Online on %.32s as %u.%u.%u.%u (%s GHz, %d dBm)",st->ssid,
        st->ip[0],st->ip[1],st->ip[2],st->ip[3],st->band==5?"5":"2.4",st->rssi);
    else if(st->state==KWM_WIFI_IDLE) snprintf(line,sizeof(line),"%s",st->saved?"Wi-Fi is off: choose a network below":
        "No network set up: choose one below");
    else snprintf(line,sizeof(line),"%.32s: %s",st->ssid,kui_wifi_state_text(st->state));
    label(p,40,158,color,line);
    unsigned rows=kui_shell_wifi_rows(s),selected=s->wifi_selected<rows?s->wifi_selected:0;
    unsigned first=selected>=WIFI_ROWS?selected-WIFI_ROWS+1:0;
    panel(p,32,182,576,190,PANEL);
    for(unsigned r=first;r<rows && r<first+WIFI_ROWS;r++) {
        unsigned y=188+(r-first)*22;
        bool chosen=r==selected;
        uint16_t text=chosen?WHITE:MUTED;
        if(chosen) panel(p,40,y,560,22,SELECTED);
        if(!r) {
            snprintf(line,sizeof(line),"Bands: %s",kui_wifi_band_text(st->band_mode));
            words(p,52,y+2,400,text,line,false);
            words(p,452,y+2,592,chosen?CYAN:MUTED,"LEFT/RIGHT",false);
        } else if(r==rows-1) {
            words(p,52,y+2,592,text,"Other network (type its name)",false);
        } else {
            const struct kui_wifi_network *n=&w->networks[r-1];
            bool here=st->state==KWM_WIFI_ONLINE && !strcmp(n->ssid,st->ssid);
            words(p,52,y+2,316,here?CYAN:text,n->ssid,false);
            snprintf(line,sizeof(line),"%s GHz ch %u",n->five?"5":"2.4",n->channel);
            words(p,324,y+2,440,text,line,false);
            signal_bars(p,448,y+4,n->rssi,chosen);
            words(p,482,y+2,592,text,here?"Joined":kui_wifi_security_text(n->security),false);
        }
    }
    list_scrollbar(p,600,188,22u*WIFI_ROWS,first,WIFI_ROWS,rows);
    if(!w->count) label(p,52,188+2*22+2,MUTED,v->busy?"Looking for networks...":"No networks listed yet: X scans.");
    words(p,40,380,rows>WIFI_ROWS?488:608,w->failed?AMBER:v->busy?CYAN:MUTED,w->message,false);
    if(rows>WIFI_ROWS) {
        snprintf(line,sizeof(line),"%u networks",w->count);
        label(p,500,380,MUTED,line);
    }
}
void kui_shell_draw_content(uint16_t *frame, const struct kui_shell *s,
        const struct kui_shell_view *v, kui_shell_text_fn text, void *ctx) {
    if(!frame || !s || !v) return;
    struct paint p={.fb=frame,.text=text,.ctx=ctx,.crisp=false};
    paint_palette(&p,v);
    art_retry(s,v);
    if(s->page==KUI_SHELL_THEME_SPLASH_PREVIEW) {theme_splash_page(&p,s,v);return;}
    heading(&p,s,v);
    switch(s->page) {
    case KUI_SHELL_HOME: home(&p,s,v); break;
    case KUI_SHELL_DISC_TOOLS: disc_tools(&p,s,v); break;
    case KUI_SHELL_RIPPER: ripper(&p,s,v); break;
    case KUI_SHELL_SETTINGS: system_settings(&p,s,v); break;
    case KUI_SHELL_APPEARANCE: appearance_page(&p,s);break;
    case KUI_SHELL_THEME_PICKER: theme_picker_page(&p,s,v);break;
    case KUI_SHELL_THEME_COLORS: theme_colors_page(&p,s);break;
    case KUI_SHELL_THEME_MENU_PREVIEW: theme_menu_preview(&p,s,v);break;
    case KUI_SHELL_THEME_SPLASH_PREVIEW: break;
    case KUI_SHELL_CONTROLS: controls_page(&p,s,v); break;
    case KUI_SHELL_RIPPER_SETTINGS: ripper_settings(&p,s,v); break;
    case KUI_SHELL_DIAGNOSTICS: diagnostics(&p,s,v); break;
    case KUI_SHELL_STORAGE_TESTS: storage_tests(&p,s,v); break;
    case KUI_SHELL_STORAGE_TEST_HISTORY: storage_test_history(&p,s,v); break;
    case KUI_SHELL_SCI_ASYNC_PROBE: sci_async_probe(&p,v); break;
    case KUI_SHELL_SCI2_CHECK: sci2_card_check(&p,s,v); break;
    case KUI_SHELL_DESTINATION: destination(&p,s,v); break;
    case KUI_SHELL_KEYBOARD: keyboard(&p,s); break;
    case KUI_SHELL_ADVANCED: advanced(&p,s); break;
    case KUI_SHELL_VMU: vmu_page(&p,s,v); break;
    case KUI_SHELL_VMU_TOOLS: vmu_tools(&p,s); break;
    case KUI_SHELL_VMU_WIZARD: vmu_wizard(&p,s,v); break;
    case KUI_SHELL_GAMES_VMU_CARD: games_vmu_card_picker(&p,s); break;
    case KUI_SHELL_VMU_ACTIONS: vmu_actions(&p,s,v); break;
    case KUI_SHELL_SALVAGE: salvage(&p,s,v); break;
    case KUI_SHELL_SALVAGE_DRIVE: salvage_drive(&p,s); break;
    case KUI_SHELL_SALVAGE_OPTIONS: salvage_options(&p,s); break;
    case KUI_SHELL_SYSTEM_TOOLS: system_tools(&p,s,v); break;
    case KUI_SHELL_VMU_RESTORE: vmu_restore(&p,s,v); break;
    case KUI_SHELL_VMU_COLLECTION: vmu_collection(&p,s,v); break;
    case KUI_SHELL_VMU_CARD: vmu_card(&p,s); break;
    case KUI_SHELL_VMU_IMAGE: vmu_image(&p,s,v); break;
    case KUI_SHELL_VMU_IMPORT: vmu_import(&p,s,v); break;
    case KUI_SHELL_CLOCK: clock_page(&p,s); break;
    case KUI_SHELL_CRC_SCAN: crc_scan(&p,s,v); break;
    case KUI_SHELL_GD_PLAY: gd_play(&p,v); break;
    case KUI_SHELL_DISC_CARDS: disc_cards(&p,s,v); break;
    case KUI_SHELL_UPDATES: updates_page(&p,s,v); break;
    case KUI_SHELL_GD_OPTIONS: gd_options(&p,s); break;
    case KUI_SHELL_CD_AUDIO: cd_audio(&p,s,v); break;
    case KUI_SHELL_MUSIC: music_player(&p,s,v); break;
    case KUI_SHELL_GAMES: games(&p,s,v); break;
    case KUI_SHELL_GAMES_DETAIL: game_detail(&p,s,v); break;
    case KUI_SHELL_GAMES_VARIANTS: games_variants(&p,s); break;
    case KUI_SHELL_GAMES_ADVANCED: games_advanced(&p,s); break;
    case KUI_SHELL_GAMES_MEDIA: games_media(&p,s,v); break;
    case KUI_SHELL_GAMES_QUERY: games_query_page(&p,s); break;
    case KUI_SHELL_GAMES_EDIT: games_edit_page(&p,s); break;
    case KUI_SHELL_VMU_HISTORY: history_page(&p,s); break;
    case KUI_SHELL_REPORT: report_page(&p,s,v); break;
    case KUI_SHELL_GAME_PROFILE: profile_page(&p,s); break;
    case KUI_SHELL_GAMES_PROBE_CONFIRM: games_probe_confirmation(&p,v); break;
    case KUI_SHELL_GAMES_IMAGE_PROBE_CONFIRM: games_image_probe_confirmation(&p,s,v); break;
    case KUI_SHELL_GAMES_RETAIL_CONFIRM: games_retail_confirmation(&p,s,v); break;
    case KUI_SHELL_GAMES_LAUNCH_OPTIONS: games_launch_options(&p,s); break;
    case KUI_SHELL_GAMES_EXTRA_OPTIONS: games_extra_options(&p,s); break;
    case KUI_SHELL_GAMES_CHECK: games_check(&p,s,v); break;
    case KUI_SHELL_GAMES_CODEC: games_codec(&p,s); break;
    case KUI_SHELL_GAMES_PATCHES: games_patches(&p,s); break;
    case KUI_SHELL_GAMES_TESTS: games_tests(&p,s); break;
    case KUI_SHELL_GAMES_INFO: games_information(&p,s); break;
    case KUI_SHELL_MEMORY: case KUI_SHELL_NETWORK: utility_page(&p,s,v); break;
    case KUI_SHELL_FILES: files(&p,s,v); break;
    case KUI_SHELL_FILES_ACTIONS: files_actions(&p,s); break;
    case KUI_SHELL_FILES_PICK: files_pick(&p,s,v); break;
    case KUI_SHELL_FILES_SPACE: files_space(&p,s,v); break;
    case KUI_SHELL_FILES_CONFIRM: files_confirm(&p,s,v); break;
    case KUI_SHELL_FILES_INFO: files_info(&p,s,v); break;
    case KUI_SHELL_FILES_VIEW: files_view(&p,s,v); break;
    case KUI_SHELL_BROWSER: browser_page(&p,s,v); break;
    case KUI_SHELL_FTP: ftp_page(&p,v); break;
    case KUI_SHELL_WIFI: wifi_page(&p,s,v); break;
    }
    p.focus.right=0; /* New layer. Dialogs have their own selection. */
    footer(&p,s,v);
    if(s->confirm_new || s->confirm_quick_resume) confirmation(&p,s,s->confirm_quick_resume);
    if(s->confirm_gd_boot) gd_boot_confirmation(&p);
    if(s->confirm_gd_direct) gd_direct_confirmation(&p);
    if(s->confirm_storage_test) storage_test_confirmation(&p,s,v);
    if(s->confirm_clock || s->confirm_defaults || s->confirm_vmu_restore || s->confirm_vmu_delete || s->confirm_vmu_virtual_delete ||
       s->confirm_vmu_copy || s->confirm_vmu_copy_all || s->confirm_music_clear || s->confirm_restart || s->confirm_salvage || s->confirm_salvage_check || s->confirm_repair_in_place ||
       s->confirm_wifi_forget || s->confirm_wifi_update || s->confirm_vmu_history_restore || s->confirm_games_identity) app_confirmation(&p,s);
    if(v->video_trial) video_trial(&p,v);
}

void kui_shell_draw_background(uint16_t *frame,const struct kui_shell *s,const struct kui_shell_view *v) {
    if(!frame || !s || !v) return;
    /* The splash preview page paints the whole screen itself. */
    if(s->page==KUI_SHELL_THEME_SPLASH_PREVIEW) return;
    /* On every other page heading() copies a full banner over the top rows. */
    unsigned first=full_banner(v)?640u*KUI_THEME_HEADER_HEIGHT:0u;
    const struct kui_theme_image *background=v->theme_images?&v->theme_images[KUI_THEME_BACKDROP]:NULL;
    if(background && background->pixels && background->width==640u && background->height==480u) {
        memcpy(frame+first,background->pixels+first,(640u*480u-first)*sizeof(*frame));return;
    }
    uint16_t color=v->theme_palette?kui_theme_rgb565(v->theme_palette->colors[KUI_THEME_BACKGROUND]):0x0864;
    fill_span(frame+first,640u*480u-first,color);
}
void kui_shell_draw(uint16_t *frame, const struct kui_shell *s,
        const struct kui_shell_view *v, kui_shell_text_fn text, void *ctx) {
    if(!frame || !s || !v) return;
    kui_shell_draw_background(frame,s,v);
    kui_shell_draw_content(frame,s,v,text,ctx);
}
