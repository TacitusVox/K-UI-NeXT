/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_UI_RATE_H
#define KUI_UI_RATE_H
#include "kui/options.h"
#include "kui/ui_fingerprint.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Should the UI thread redraw on this loop iteration? Pure, so the PC can test
 * it; main.c calls it once per loop.
 *
 * Idle, unthrottled (KUI_OPT_UI_FULL) and the first iteration after an
 * operation starts or ends always redraw. Otherwise it redraws when 1/hz
 * seconds have passed since the last draw; hz == 0 never does. It is keyed on
 * the time of the last draw, not on a deadline computed when that draw
 * happened, so a cap that changes mid-operation applies at once. (The bench
 * changes it between passes; a precomputed deadline would leave the screen
 * frozen for a whole pass after going from 'full' to a finite rate.) */
static inline bool kui_ui_redraw_due(bool busy, bool was_busy, unsigned hz,
                                     uint64_t now_ms, uint64_t last_draw_ms) {
    if(!busy || hz == KUI_OPT_UI_FULL || busy != was_busy) return true;
    return hz && now_ms - last_draw_ms >= 1000u / hz;
}
/* Every idle shell page polls independently of rendering. Fresh input and
 * published worker results render on this iteration; otherwise 30 Hz is
 * sufficient for clocks/music/status without repainting between every poll.
 * Busy capture/benchmark caps retain their original authority, including 0. */
static inline bool kui_ui_menu_redraw_due(bool busy, bool was_busy, unsigned hz,
        bool changed, uint64_t now_ms, uint64_t last_draw_ms) {
    if(busy) return kui_ui_redraw_due(busy,was_busy,hz,now_ms,last_draw_ms);
    return changed || was_busy || !last_draw_ms || now_ms-last_draw_ms>=33u;
}
/* Motion uses a start-to-start deadline. Painting and waiting for vblank
 * already consume part of that interval; adding an idle delay afterwards
 * made the short Flow animation advance in only a few slow frames. */
static inline bool kui_ui_menu_flow_redraw_due(bool motion,bool busy,bool was_busy,unsigned hz,
        bool changed,uint64_t now_ms,uint64_t last_draw_ms) {
    if(busy || !motion)return kui_ui_menu_redraw_due(busy,was_busy,hz,changed,now_ms,last_draw_ms);
    return changed || was_busy || !last_draw_ms || now_ms-last_draw_ms>=16u;
}
static inline uint64_t kui_ui_menu_frame_timestamp(bool busy,bool motion,
        uint64_t started_ms,uint64_t completed_ms) {
    return busy || motion?started_ms:completed_ms;
}
static inline unsigned kui_ui_menu_poll_delay(bool busy) {
    return busy?33u:8u;
}
/* A job that usually ends within a few polls (a Games page turn whose rows
 * are in RAM) is not shown as an operation at once: painting its start frame
 * and then sleeping the busy interval took longer than the job. For
 * KUI_UI_QUIET_JOB_MS after started_ms the loop paints nothing for it and
 * polls at the idle interval; a job that lasts longer is then shown as any
 * other. started_ms is zero for every job that is not of this kind. */
#define KUI_UI_QUIET_JOB_MS 120u
#define KUI_UI_QUIET_JOB_POLL_MS 8u
static inline bool kui_ui_quiet_job(bool busy,uint64_t started_ms,uint64_t now_ms) {
    return busy && started_ms && now_ms>=started_ms && now_ms-started_ms<KUI_UI_QUIET_JOB_MS;
}
/* A completed idle frame has already spent time drawing and waiting for
 * vertical blank. Yield so other threads run, then sample controls again;
 * do not add another 8 ms before observing a press that arrived during draw.
 * A non-drawing poll still sleeps, and operation pacing stays unchanged. */
static inline unsigned kui_ui_menu_wait_ms(bool busy,bool drew) {
    return !busy && drew?0u:kui_ui_menu_poll_delay(busy);
}
/* L+R+Y can span controller polls when analog triggers cross the threshold
 * separately. Delay only an isolated chord edge until the next sample.
 * Taps still fire on release. Holding never repeats. A second overlapping
 * edge can extend the grace by one sample while a third is still missing. */
struct kui_ui_screenshot {
    unsigned pending,page;
    bool busy,held;
};
static inline bool kui_ui_screenshot_poll(struct kui_ui_screenshot *state,
        unsigned buttons,unsigned *pressed,unsigned *navigation,
        unsigned shoulders,unsigned y,unsigned back,unsigned page,bool busy) {
    unsigned previous=state->page==page && state->busy==busy?state->pending:0;
    state->pending=0;state->page=page;state->busy=busy;
    bool both=(buttons&shoulders)==shoulders;
    bool chord=both && (buttons&y);
    bool capture=chord && !state->held && !(buttons&back);
    state->held=chord;
    if(both) {
        *pressed&=back;
        *navigation=0;
        return capture;
    }
    /* An unrelated new command owns this poll. Never replay an earlier
     * trigger over Back, a newly selected row or an active confirmation. */
    if((buttons&back) || (*pressed&~(shoulders|y)))return false;
    state->pending=*pressed;
    if(*pressed && previous && (buttons&previous)==previous) {
        state->pending|=previous;
        previous=0;
    }
    *pressed=previous;
    return false;
}
/* The analog stick is one direction at a time: its larger axis, or up/down
 * when both are equal, once that axis is past the dead zone. `previous` is
 * the direction returned last time. Its axis is kept while it is past the
 * dead zone and the other is not clearly larger, so a thumb resting on the
 * diagonal does not press a new direction at every poll. */
enum kui_ui_stick { KUI_UI_STICK_NONE, KUI_UI_STICK_LEFT, KUI_UI_STICK_RIGHT,
    KUI_UI_STICK_UP, KUI_UI_STICK_DOWN };
#define KUI_UI_STICK_MARGIN 16
static inline enum kui_ui_stick kui_ui_stick_direction(enum kui_ui_stick previous,int x,int y,int deadzone) {
    int across=x<0?-x:x,along=y<0?-y:y;
    bool sideways=across>along;
    if(previous==KUI_UI_STICK_LEFT || previous==KUI_UI_STICK_RIGHT) {
        if(across>deadzone) sideways=along-across<=KUI_UI_STICK_MARGIN;
    } else if(previous!=KUI_UI_STICK_NONE && along>deadzone) sideways=across-along>KUI_UI_STICK_MARGIN;
    if((sideways?across:along)<=deadzone) return KUI_UI_STICK_NONE;
    return sideways?(x<0?KUI_UI_STICK_LEFT:KUI_UI_STICK_RIGHT):(y<0?KUI_UI_STICK_UP:KUI_UI_STICK_DOWN);
}
/* held contains only navigation bits; action buttons are never repeated.
 * An initial edge is already in pressed. Direction changes reset the hold
 * timer, while a late loop emits one step rather than a burst of catch-up. */
static inline unsigned kui_ui_navigation_repeat_configured(unsigned held,unsigned pressed,
        unsigned *previous_held,uint64_t *repeat_at,uint64_t now_ms,unsigned delay_ms,unsigned interval_ms) {
    if(held!=*previous_held) {
        *previous_held=held;*repeat_at=now_ms+delay_ms;
    } else if(held && now_ms>=*repeat_at) {
        pressed|=held;*repeat_at=now_ms+interval_ms;
    }
    return pressed;
}
static inline unsigned kui_ui_navigation_repeat(unsigned held,unsigned pressed,
        unsigned *previous_held,uint64_t *repeat_at,uint64_t now_ms) {
    return kui_ui_navigation_repeat_configured(held,pressed,previous_held,repeat_at,now_ms,250u,80u);
}
/* Back/Stop goes with every real new press while it is held, so it wins even
 * over an A pressed later. `edges` are this poll's new presses, taken before
 * the repeat helper: a repeated direction is not a new press, and must not
 * send Back again. */
static inline unsigned kui_ui_back_priority(unsigned pressed,unsigned edges,unsigned buttons,unsigned back) {
    return edges?pressed|(buttons&back):pressed;
}
/* The menus move the row first and then act on it. An action that is a real
 * new press in the poll of a repeat step drops that step, so it acts on the
 * row on the screen. Directions really pressed in the same poll stay. */
static inline unsigned kui_ui_action_over_repeat(unsigned pressed,unsigned edges,unsigned navigation) {
    return edges&~navigation?pressed&(edges|~navigation):pressed;
}
/* Games polls controls faster while idle without repainting the whole screen
 * on every poll. Input and completed listings/details appear immediately;
 * operation caps and their start/end edges keep the shared rule above. */
static inline bool kui_ui_games_redraw_due(bool games, bool busy, bool was_busy,
        unsigned hz, bool changed, uint64_t now_ms, uint64_t last_draw_ms) {
    if(!games || busy) return kui_ui_redraw_due(busy,was_busy,hz,now_ms,last_draw_ms);
    return kui_ui_menu_redraw_due(busy,was_busy,hz,changed,now_ms,last_draw_ms);
}
static inline unsigned kui_ui_poll_delay(bool games, bool busy) {
    return games && !busy ? 8u : 33u;
}
/* Idle menus check for changes at the cadence above, but only repaint when
 * the state the renderer reads has changed (the checksum is in
 * ui_fingerprint.h). A missed change is still painted by the periodic
 * refresh below. */
#define KUI_UI_IDLE_REFRESH_MS 1000u
/* Only idle checks with a cached framebuffer are timed. Freeze counters
 * together at saturation, so rates remain meaningful on long sessions. */
struct kui_ui_idle_cost {
    uint64_t us;
    uint32_t checks,skipped;
};
static inline void kui_ui_idle_observe(struct kui_ui_idle_cost *cost,
        uint64_t start,uint64_t finish,bool skipped) {
    if(!cost || finish<start || cost->checks==UINT32_MAX || UINT64_MAX-cost->us<finish-start) return;
    ++cost->checks;cost->us+=finish-start;
    if(skipped) ++cost->skipped;
}
/* What painted frames cost: drawing the page into RAM, then copying it to
 * video memory. Elapsed time, so it includes any other thread's turn. */
struct kui_ui_paint_cost {
    uint64_t draw_us,copy_us;
    uint32_t frames,draw_worst_us,copy_worst_us;
};
static inline void kui_ui_paint_observe(struct kui_ui_paint_cost *cost,
        uint64_t started,uint64_t drawn,uint64_t copied) {
    if(drawn<started || copied<drawn || cost->frames==UINT32_MAX) return;
    uint64_t draw=drawn-started,copy=copied-drawn;
    ++cost->frames;cost->draw_us+=draw;cost->copy_us+=copy;
    if(draw>cost->draw_worst_us) cost->draw_worst_us=draw<UINT32_MAX?(uint32_t)draw:UINT32_MAX;
    if(copy>cost->copy_worst_us) cost->copy_worst_us=copy<UINT32_MAX?(uint32_t)copy:UINT32_MAX;
}
static inline void kui_ui_paint_add(struct kui_ui_paint_cost *total,const struct kui_ui_paint_cost *part) {
    total->frames+=part->frames;total->draw_us+=part->draw_us;total->copy_us+=part->copy_us;
    if(part->draw_worst_us>total->draw_worst_us) total->draw_worst_us=part->draw_worst_us;
    if(part->copy_worst_us>total->copy_worst_us) total->copy_worst_us=part->copy_worst_us;
}
/* Skip a repaint only when a complete cached frame shows the same state and
 * the periodic refresh is not yet due. Input, published results, busy edges
 * and motion force a repaint through `force`. */
static inline bool kui_ui_frame_unchanged(bool force,bool frame_ready,bool have_previous,
        uint64_t previous,uint64_t current,uint64_t now_ms,uint64_t drawn_ms) {
    return !force && frame_ready && have_previous && previous==current &&
        now_ms>=drawn_ms && now_ms-drawn_ms<KUI_UI_IDLE_REFRESH_MS;
}
#endif
