/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_INTERNET_EXTRA_H
#define KUI_INTERNET_EXTRA_H
#include "kui/media_download.h"

/* Keys are assigned only to catalogue releases, never paths or custom titles. */
static inline uint32_t kui_media_release_key(const char *name) {
    if(!name) return 0;
    uint32_t hash = UINT32_C(2166136261);
    for(const unsigned char *p = (const unsigned char *)name; *p; ++p)
        hash = (hash ^ *p) * UINT32_C(16777619);
    return hash;
}

/* One whole-file source with a verified, extractable JPEG layout. */
#define KUI_MONACO_ONLINE_PDF "https://dreamcastlive.net/files/manuals/monaco_online_manual.pdf"

/* Archive item page indices start at zero. Counts and asset names come from
 * public catalogue metadata. No Internet, filesystem, or heap use in lookup. */
/* Exact static Archive item used by the page URL builder, NULL for PDF only. */
const char *kui_internet_manual_item(const struct kui_games_disc_identity *id);
unsigned kui_internet_manual_pages(const struct kui_games_disc_identity *id);
/* True only when the selected catalogue source is a verified US English
 * substitute for another market. This does not inspect cached files. */
bool kui_internet_manual_is_us_fallback(const struct kui_games_disc_identity *id);
bool kui_internet_manual_page_url(const struct kui_games_disc_identity *id, unsigned page,
                                  char *url, size_t cap);
/* An alternate English-language PDF, or the Ogg Theora gameplay source. */
bool kui_internet_extra_url(const struct kui_games_disc_identity *id, enum kui_media_kind kind,
                            char *url, size_t cap);
/* Start attempt at zero. Try USA, PAL, then matched footage of unspecified region.
 * On success, start_seconds identifies the playback window in the returned source. */
bool kui_internet_preview_fallback_url(const struct kui_games_disc_identity *id, unsigned *attempt,
                                      char *url, size_t cap, unsigned *start_seconds);
/* Describes only the online sample offered for this exact release. */
const char *kui_internet_preview_sample(const char *release);
/* One-based index of the exact release in preview.kav. Zero means no match. */
unsigned kui_internet_avc_index(const struct kui_games_disc_identity *id);
#endif
