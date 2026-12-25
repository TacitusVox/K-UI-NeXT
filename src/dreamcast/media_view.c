/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/media_view.h"
#include "kui/media_container.h"
#include "kui/media_download.h"
#include "kui/music.h"
#include "kui/games.h"
#include "kui/cover_image.h"
#include "kui/cover_jpeg.h"
#include "kui/shell_font.h"
#include "platform.h"
#include "storage_session.h"
#include <arch/timer.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <dc/sq.h>
#include <dc/video.h>
#include <kos/thread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SCREEN_W=640, SCREEN_H=480, VIEW_W=576, VIEW_H=390, VIEW_TOP=22 };

static unsigned buttons(void) {
    maple_device_t *pad = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state = pad ? maple_dev_status(pad) : NULL;
    return state ? state->buttons : 0;
}

static void present(uint16_t *canvas) {
    if(canvas) {
        sq_cpy(vram_s, canvas, SCREEN_W*SCREEN_H*sizeof(*canvas));
        sq_wait();
    }
    vid_waitvbl();
    vid_flip(-1);
}

static uint16_t *clear_frame(uint16_t *canvas) {
    uint16_t *frame = canvas ? canvas : vram_s;
    /* The SH-4 framebuffer accepts 16/32-bit stores. */
    if(canvas) memset(canvas, 0, SCREEN_W*SCREEN_H*sizeof(*canvas));
    else vid_clear(0,0,0);
    return frame;
}

static bool preview_back_held(void) {
    return (buttons() & CONT_B) != 0;
}

static const char *preview(FIL *file, const struct kui_media_index *index, uint16_t *canvas) {
    uint16_t *pixels = malloc(KUI_PREVIEW_FRAME_BYTES);
    if(!pixels) return "Insufficient memory for preview";
    unsigned count = index->count;
    int16_t *audio = NULL;
    if(index->audio_rate && kui_music_preview_enabled())
        audio = kui_preview_load_audio(file, count, index->audio_rate, preview_back_held);
    size_t samples = (size_t)count*(index->audio_rate/KUI_PREVIEW_FPS);
    unsigned previous = buttons(), shown = count;
    uint64_t start = 0;
    bool playing = false, restart = true;
    const char *error = NULL;
    if(previous & CONT_B) goto done;
    for(;;) {
        unsigned held = buttons(), pressed = held & ~previous;
        previous = held;
        if(pressed & CONT_B) break;
        if(pressed & CONT_A) {
            if(playing) kui_music_preview_stop();
            playing = false;
            restart = true;
        }
        uint64_t ticks = restart ? 0 : (timer_ms_gettime64()-start)/(1000u/KUI_PREVIEW_FPS);
        unsigned wanted = ticks < count ? (unsigned)ticks : count-1u;
        if(ticks >= count && playing) {
            kui_music_preview_stop();
            playing = false;
        }
        if(restart || wanted != shown) {
            if(!kui_preview_read_frame(file, count, wanted, pixels, NULL)) {
                error = "Cannot read preview frame"; break;
            }
            uint16_t *fb = clear_frame(canvas);
            for(unsigned y=0; y<KUI_PREVIEW_HEIGHT; ++y) {
                uint16_t *row = fb+(36u+y*3u)*SCREEN_W+80u;
                const uint16_t *src = pixels+y*KUI_PREVIEW_WIDTH;
                for(unsigned x=0; x<KUI_PREVIEW_WIDTH; ++x)
                    row[3u*x] = row[3u*x+1u] = row[3u*x+2u] = src[x];
                memcpy(row+SCREEN_W, row, KUI_PREVIEW_WIDTH*6u);
                memcpy(row+2u*SCREEN_W, row, KUI_PREVIEW_WIDTH*6u);
            }
            kui_shell_font_draw(fb,32,422,0xffff,
                count==1 && !index->audio_rate ? "Screenshot     B Back" :
                wanted+1u==count ? "Preview finished     A Replay     B Back" : "Game preview     A Replay     B Back",false);
            present(canvas);
            if(restart) {
                if(audio) playing = kui_music_preview_play(audio, samples, index->audio_rate, NULL);
                start = timer_ms_gettime64();
                restart = false;
            }
            shown = wanted;
        }
        thd_sleep(12);
    }
done:
    if(playing) kui_music_preview_stop();
    free(audio);
    free(pixels);
    return error;
}

struct page {
    uint8_t *rgb;
    unsigned w, h, channels;
};

static const char *load_page(FIL *file, struct kui_media_index *index, unsigned number,
                             struct page *page) {
    unsigned len = index->offsets[number+1u]-index->offsets[number];
    uint8_t *encoded = malloc(len);
    if(!encoded) return "Insufficient memory for manual page";
    UINT got;
    const char *problem = NULL;
    if(f_lseek(file, index->offsets[number])!=FR_OK ||
       f_read(file, encoded, len, &got)!=FR_OK || got!=len)
        problem = "Cannot read manual page";
    else {
        enum kui_cover_image_status s = kui_manual_jpeg_decode(encoded,len,&page->rgb,&page->w,
                                                               &page->h,&page->channels);
        if(s!=KUI_COVER_IMAGE_OK) problem = kui_cover_image_status_text(s);
        else if(!kui_manual_dimensions(page->w,page->h))
            problem = "Manual page dimensions too large";
    }
    free(encoded);
    return problem;
}

static unsigned minimum(unsigned a,unsigned b) { return a<b ? a : b; }
static unsigned clamp_pan(int n, unsigned limit) { return n<0 ? 0 : minimum((unsigned)n,limit); }

/* Fit the complete page or show source pixels 1:1 with a movable viewport.
 * Precompute source columns; the SH-4 then needs no division per pixel. */
static void page_draw(struct page *page, unsigned number, unsigned total, bool zoomed,
                      unsigned sx, unsigned sy, uint16_t *canvas) {
    unsigned src_w = zoomed ? minimum(page->w, VIEW_W) : page->w;
    unsigned src_h = zoomed ? minimum(page->h, VIEW_H) : page->h;
    unsigned w = src_w, h = src_h;
    if(!zoomed) {
        if(src_w*VIEW_H > src_h*VIEW_W) {
            w = VIEW_W; h = src_h*w/src_w;
        } else {
            h = VIEW_H; w = src_w*h/src_h;
        }
        if(!w) w=1;
        if(!h) h=1;
    }
    unsigned columns[VIEW_W];
    for(unsigned x=0; x<w; ++x) columns[x]=(sx+x*src_w/w)*page->channels;
    uint16_t *fb = clear_frame(canvas);
    for(unsigned y=0; y<h; ++y) {
        const uint8_t *row = page->rgb+((size_t)(sy+y*src_h/h)*page->w*page->channels);
        uint16_t *out = fb+(VIEW_TOP+(VIEW_H-h)/2u+y)*SCREEN_W+(SCREEN_W-w)/2u;
        for(unsigned x=0; x<w; ++x) {
            const uint8_t *rgb = row+columns[x];
            out[x]=page->channels==2 ? *(const uint16_t *)rgb :
                (uint16_t)((rgb[0]&0xf8u)<<8 | (rgb[1]&0xfcu)<<3 | rgb[2]>>3);
        }
    }
    char hint[100];
    snprintf(hint,sizeof(hint),"Page %u/%u    %s",number+1u,total,
        zoomed ? "D-pad Pan    X/Y Page    A Fit    B Back" : "Left/Right Page    A Zoom    B Back");
    kui_shell_font_draw(fb,32,422,0xffff,hint,false);
    present(canvas);
}

/* A page takes seconds to read and decode, and the pad is not read meanwhile.
 * Say so first. The page being left stays above the line; without a canvas
 * the hidden frame holds something older, so it starts black. */
static void page_loading(unsigned number, unsigned total, bool turning, uint16_t *canvas) {
    uint16_t *fb = canvas;
    if(canvas && turning)
        memset(canvas+(VIEW_TOP+VIEW_H)*SCREEN_W, 0,
               (SCREEN_H-VIEW_TOP-VIEW_H)*SCREEN_W*sizeof(*canvas));
    else fb = clear_frame(canvas);
    char hint[40];
    snprintf(hint,sizeof(hint),"Loading page %u/%u",number+1u,total);
    kui_shell_font_draw(fb,32,422,0xffff,hint,false);
    present(canvas);
}

static const char *manual_view(FIL *file, struct kui_media_index *index, uint16_t *canvas) {
    unsigned previous = buttons(), number = 0, sx = 0, sy = 0;
    bool zoomed = false, load = true, paint = true;
    struct page page = {0};
    const char *error = NULL;
    uint64_t pan_deadline = 0;
    for(;;) {
        if(load) {
            page_loading(number, index->count, page.rgb!=NULL, canvas);
            kui_cover_image_free(page.rgb);
            page.rgb = NULL;
            error = load_page(file, index, number, &page);
            if(error) break;
            zoomed = false; sx = sy = 0; load = false;
            paint = true;
        }
        if(paint) {
            page_draw(&page, number, index->count, zoomed, sx, sy, canvas);
            paint = false;
        }
        unsigned held = buttons(), pressed = held & ~previous;
        previous = held;
        if(pressed & CONT_B) break;
        if(pressed & CONT_A) {
            zoomed = !zoomed;
            sx = sy = 0;
            paint = true;
        }
        if(pressed & (CONT_X | (zoomed ? 0 : CONT_DPAD_LEFT))) {
            if(number) { --number; load = true; }
        } else if(pressed & (CONT_Y | (zoomed ? 0 : CONT_DPAD_RIGHT))) {
            if(number+1u<index->count) { ++number; load = true; }
        }
        unsigned arrows = CONT_DPAD_UP|CONT_DPAD_DOWN|CONT_DPAD_LEFT|CONT_DPAD_RIGHT;
        uint64_t now = timer_ms_gettime64();
        if(zoomed && (held & arrows) && ((pressed & arrows) || now>=pan_deadline)) {
            int dx = ((held&CONT_DPAD_RIGHT)!=0)-((held&CONT_DPAD_LEFT)!=0);
            int dy = ((held&CONT_DPAD_DOWN)!=0)-((held&CONT_DPAD_UP)!=0);
            unsigned new_x = clamp_pan((int)sx+dx*32, page.w-minimum(page.w, VIEW_W));
            unsigned new_y = clamp_pan((int)sy+dy*32, page.h-minimum(page.h, VIEW_H));
            paint |= new_x!=sx || new_y!=sy;
            sx = new_x; sy = new_y;
            pan_deadline = now+((pressed & arrows) ? 220u : 60u);
        }
        thd_sleep(12);
    }
    kui_cover_image_free(page.rgb);
    return error;
}

static FRESULT open_manual(FIL *file,const char *path) {
    char resolved[KUI_GAMES_FILE_CAP];
    FRESULT r=kui_media_resolve(path,resolved);
    return r==FR_OK?f_open(file,resolved,FA_READ):r;
}

bool kui_media_view(const char *path, const char *local_fallback, bool manual, kui_log_fn log, char *message, size_t cap,
                    uint16_t *canvas) {
    struct kui_storage_session card={0};
    const char *problem = NULL;
    if(!path || (strncmp(path,"0:/",3) && path[0]!='/') || !log)
        problem = "Invalid game media path";
    else problem=kui_storage_session_open_media(&card,false);
    if(!problem) {
        FATFS fs;
        if(!kui_mount(&fs,log)) problem = "Cannot mount game media storage";
        else {
            FIL file;
            struct kui_media_index index;
            FRESULT r = manual ? open_manual(&file,path) : kui_media_open_preview(&file, path, &index, NULL);
            if((r==FR_NO_FILE || r==FR_NO_PATH || (!manual && r==FR_INVALID_OBJECT)) &&
               local_fallback && *local_fallback) {
                FRESULT local = manual ? open_manual(&file,local_fallback) :
                                         kui_media_open_preview(&file,local_fallback,&index,NULL);
                if(local!=FR_NO_FILE && local!=FR_NO_PATH) r = local;
            }
            if(r==FR_NO_FILE || r==FR_NO_PATH) {
                problem = manual ? "Download this manual first" : "Download this preview first";
                if(manual) {
                    /* A provider may only offer an original PDF. Keep its status
                     * distinct from a missing or damaged page-format manual. */
                    const char *paths[] = {path,local_fallback};
                    char original[KUI_GAMES_FILE_CAP];
                    for(unsigned i=0;i<2 && (r==FR_NO_FILE || r==FR_NO_PATH);i++) {
                        if(!paths[i]) continue;
                        size_t n = strlen(paths[i]);
                        if(n <= 4 || n >= sizeof(original) || strcmp(paths[i]+n-4,".kdm")) continue;
                        memcpy(original,paths[i],n-4);
                        memcpy(original+n-4,".pdf",5);
                        char resolved[KUI_GAMES_FILE_CAP];
                        r=kui_media_resolve(original,resolved);
                        if(r==FR_OK) {
                            problem = "Original PDF saved in KUI/media. Page images unavailable.";
                            log("Game media: saved original %s",resolved);
                        } else if(r != FR_NO_FILE && r != FR_NO_PATH) problem = "Cannot check saved manual";
                    }
                }
            }
            else if(!manual && r==FR_INVALID_OBJECT) problem = "Damaged or unsupported game media file";
            else if(r!=FR_OK) problem = "Cannot open game media file";
            else {
                if(manual && !kui_media_container_index(&file,true,&index)) problem = "Damaged or unsupported game media file";
                else problem = manual ? manual_view(&file,&index,canvas) : preview(&file,&index,canvas);
                if(f_close(&file)!=FR_OK && !problem) problem = "Cannot close game media file";
            }
        }
        const char *error=kui_storage_session_close(&card);
        if(error) problem=error;
    }
    if(message && cap) snprintf(message,cap,"%s",problem ? problem : manual ? "Manual closed" : "Preview closed");
    if(problem && log) log("Game media: %s",problem);
    return !problem;
}
