/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/splash.h"
#include <stdlib.h>
#include <string.h>
#if KUI_BOOT_V4 || KUI_BOOT_V5
#include <kos/rtc.h>
#include <kos/timer.h>
#if KUI_BOOT_V5
/* Boot disc 5: the owner's four pictures. The smallest is the fallback. */
#include "../../build/boot5/v5/Lighthouse.inc"
#include "../../build/boot5/v5/CoastRoad.inc"
#include "../../build/boot5/v5/RedUmbrella.inc"
#include "../../build/boot5/v5/NightDesk.inc"

static const struct { const uint8_t *data; size_t size; } scenes[]={
    {kui_lighthouse,sizeof(kui_lighthouse)},
    {kui_coast_road,sizeof(kui_coast_road)},
    {kui_red_umbrella,sizeof(kui_red_umbrella)},
    {kui_night_desk,sizeof(kui_night_desk)}
};
#else
#include "../../build/boot5/v4/LastTrain.inc"
#include "../../build/boot5/v4/Afterglow.inc"
#include "../../build/boot5/v4/NightShift.inc"

static const struct { const uint8_t *data; size_t size; } scenes[]={
    {kui_last_train,sizeof(kui_last_train)},
    {kui_afterglow,sizeof(kui_afterglow)},
    {kui_night_shift,sizeof(kui_night_shift)}
};
#endif

/* Mix the cached RTC at KOS startup with elapsed microseconds. The latter
 * also varies if the RTC battery is flat. No global PRNG or saved state. */
static unsigned scene_index(uint32_t seconds,uint32_t elapsed_us) {
    uint32_t x=seconds ^ (elapsed_us * 0x9e3779b9u);
    x^=x>>16;
    x*=0x7feb352du;
    x^=x>>15;
    x*=0x846ca68bu;
    x^=x>>16;
    return x % (sizeof(scenes)/sizeof(scenes[0]));
}
#else
#include "../../build/boot_splash_art.inc"
#endif

/* The bootstrap keeps its backdrop for its whole life, so the compressed
 * art is inflated once into RAM on first use. Pixels and dimming are as for
 * the former raw array; without RAM for it the backdrop is black. */
static uint16_t *boot_art;
static bool boot_art_tried;
static const uint16_t *art(void) {
    if(!boot_art && !boot_art_tried) {
        boot_art_tried=true;
#if KUI_BOOT_V4 || KUI_BOOT_V5
        /* This cache survives both countdown initializations and all menu
         * redraws. Only one scene is inflated. The first is the fallback. */
        unsigned i=scene_index((uint32_t)rtc_boot_time(),(uint32_t)timer_us_gettime64());
        boot_art=kui_splash_art_decode(scenes[i].data,scenes[i].size);
        if(!boot_art && i!=0)
            boot_art=kui_splash_art_decode(scenes[0].data,scenes[0].size);
#else
        boot_art=kui_splash_art_decode(kui_boot_splash_art,sizeof(kui_boot_splash_art));
#endif
    }
    return boot_art;
}
void kui_boot_splash_draw(uint16_t *frame) {
    if(!frame) return;
    const uint16_t *pixels=art();
    if(pixels) memcpy(frame,pixels,KUI_SPLASH_FRAME_BYTES);
    else for(unsigned i=0;i<640u*480u;i++) frame[i]=0;
}
/* Every menu frame needs the same dimmed backdrop. It is built once from
 * the RAM copy and then copied, so a status repaint no longer recomputes
 * 307,200 pixels; without RAM for it, dimming is computed per frame. */
static uint16_t *boot_dimmed;
static bool boot_dimmed_tried;
void kui_boot_splash_draw_dimmed(uint16_t *frame) {
    if(!frame) return;
    const uint16_t *pixels=art();
    if(pixels && !boot_dimmed && !boot_dimmed_tried) {
        boot_dimmed_tried=true;
        if((boot_dimmed=malloc(KUI_SPLASH_FRAME_BYTES)))
            for(unsigned i=0;i<640u*480u;i++) boot_dimmed[i]=(uint16_t)((pixels[i]&0xe79cu)>>2);
    }
    if(boot_dimmed) {memcpy(frame,boot_dimmed,KUI_SPLASH_FRAME_BYTES);return;}
    /* Read the RAM copy, not the uncached framebuffer: the original RGB565
     * dimming without a VRAM readback pass. */
    for(unsigned i=0;i<640u*480u;i++)
        frame[i]=pixels?(uint16_t)((pixels[i]&0xe79cu)>>2):0;
}
#if KUI_MEASURE_PROGRAM
#include "../bootmeasure/boot_measure.h"
const uint8_t *kui_boot_splash_scene(unsigned index,size_t *bytes) {
    if(index>=sizeof(scenes)/sizeof(scenes[0])) return NULL;
    *bytes=scenes[index].size;
    return scenes[index].data;
}
#endif
