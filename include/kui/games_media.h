/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAMES_MEDIA_H
#define KUI_GAMES_MEDIA_H
#include "kui/games.h"
#include "kui/internet.h"
#include "kui/media_theme_jobs.h"

#define KUI_GAMES_MEDIA_ART 1u
#define KUI_GAMES_MEDIA_MANUAL 2u
#define KUI_GAMES_MEDIA_PREVIEW 4u

/* These labels describe the catalogue offering, never an owner-supplied file. */
#define KUI_SAMPLE_DORIMAGA_1 "Online sample: Sengoku Turb (retail)"
#define KUI_SAMPLE_BURRRN_TRIAL "Online sample: Rippin' Riders (US retail)"

struct kui_games_media_job {
    struct kui_games_entry selected;
    char selected_root[KUI_DEST_ROOT_CAP];
    unsigned kinds;
    bool all,retry_failed,offline,unscanned; /* offline: read the discs, never connect. */
    enum kui_artwork_mode artwork_mode;
    enum kui_internet_route route;
};
/* The exclusive storage worker owns the network session. Returns whether
 * this selected-game scan found or installed a locally readable manual. */
bool kui_games_media_run(const struct kui_games_media_job *job,struct kui_app_status *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress);
#endif
