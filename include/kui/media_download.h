/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MEDIA_DOWNLOAD_H
#define KUI_MEDIA_DOWNLOAD_H
#include "kui/games.h"
#include "kui/internet.h"
#include "ff.h"
enum kui_media_kind { KUI_MEDIA_COVER, KUI_MEDIA_MANUAL, KUI_MEDIA_PREVIEW };
enum kui_media_result {
    KUI_MEDIA_INSTALLED, KUI_MEDIA_EXISTING, KUI_MEDIA_MISSING, KUI_MEDIA_UNIDENTIFIED,
    KUI_MEDIA_STOPPED, KUI_MEDIA_LIMITED, KUI_MEDIA_ERROR, KUI_MEDIA_ORIGINAL, KUI_MEDIA_ORIGINAL_EXISTING,
    KUI_MEDIA_CONNECT_FAILED, KUI_MEDIA_OWNER, KUI_MEDIA_GUIDE,
    KUI_MEDIA_NEEDS_INTERNET,
    /* Inside the downloader only. The site or the connection failed for this
     * file and no other source may be tried. Callers see CONNECT_FAILED. */
    KUI_MEDIA_TRANSFER_FAILED
};
enum kui_media_reason {
    KUI_MEDIA_REASON_NONE, KUI_MEDIA_REASON_DISC_ID, KUI_MEDIA_REASON_NO_RELEASE,
    KUI_MEDIA_REASON_NOT_LISTED, KUI_MEDIA_REASON_PROVIDER_MISSING, KUI_MEDIA_REASON_TOO_LARGE,
    KUI_MEDIA_REASON_INVALID_ASSET, KUI_MEDIA_REASON_LOCAL_PATH,
    KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW, KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW,
    KUI_MEDIA_REASON_LOOSE_BIN, KUI_MEDIA_REASON_AVC_MODULE, KUI_MEDIA_REASON_AVC_MEMORY,
    KUI_MEDIA_REASON_AVC_LIMIT, KUI_MEDIA_REASON_AVC_BUSY, KUI_MEDIA_REASON_INVALID_GUIDE,
    KUI_MEDIA_REASON_PREVIEW_MEMORY
};
static inline const char *kui_media_reason_text(enum kui_media_reason reason) {
    switch(reason) {
    case KUI_MEDIA_REASON_AVC_MODULE: return "Install the matching /KUI/preview.kav for H.264 previews";
    case KUI_MEDIA_REASON_AVC_MEMORY: return "H.264 allocation failed";
    case KUI_MEDIA_REASON_AVC_LIMIT: return "H.264 decoder limit reached";
    case KUI_MEDIA_REASON_AVC_BUSY: return "Disc drive busy or needs reset. Restart before retrying";
    case KUI_MEDIA_REASON_DISC_ID: return "Could not identify the disc image";
    case KUI_MEDIA_REASON_LOOSE_BIN:
        return "No disc ID. Possible extra BIN. Check the GDI/CUE track list and file location. File kept.";
    case KUI_MEDIA_REASON_NO_RELEASE: return "No matching release in the media catalogue";
    case KUI_MEDIA_REASON_NOT_LISTED: return "No source listed for this asset";
    case KUI_MEDIA_REASON_PROVIDER_MISSING: return "Provider reported the file missing (404/410)";
    case KUI_MEDIA_REASON_TOO_LARGE: return "Asset exceeds K-UI's size limit";
    case KUI_MEDIA_REASON_INVALID_ASSET: return "Downloaded data failed the format or integrity check";
    case KUI_MEDIA_REASON_UNPLAYABLE_PREVIEW: return "Downloaded preview is damaged or unsupported";
    case KUI_MEDIA_REASON_INVALID_LOCAL_PREVIEW: return "Installed preview is damaged or unsupported. File kept.";
    case KUI_MEDIA_REASON_INVALID_GUIDE: return "Damaged K-UI guide. Copy the guide pack again.";
    case KUI_MEDIA_REASON_PREVIEW_MEMORY: return "Not enough memory to convert this preview";
    case KUI_MEDIA_REASON_LOCAL_PATH: return "Cannot use this game's media path";
    default: return "";
    }
}
/* Viewer paths remain stable for existing downloads and locally prepared media. */
bool kui_media_file_path(const struct kui_games_entry *entry, enum kui_media_kind kind,
    char out[KUI_GAMES_FILE_CAP]);
/* Read-only, mounted lookup. An owner file overrides a one-hop reference. */
FRESULT kui_media_resolve(const char *owner,char out[KUI_GAMES_FILE_CAP]);
/* Worker only. Offers a separate offline reference on single-disc releases
 * with no local manual. The caller releases Games storage before viewing. */
bool kui_media_guide_fallback(const struct kui_games_entry *entry,const char *manual,
    char out[KUI_GAMES_FILE_CAP],kui_log_fn log,kui_cancel_fn cancel);
/* Older versions filed each disc separately. Only populated for a distinct member. */
bool kui_media_local_fallback(const struct kui_games_entry *entry, enum kui_media_kind kind,
    char out[KUI_GAMES_FILE_CAP]);
struct kui_media_index;
/* Open and validate the upgrade or original on mounted storage. Only FR_OK
 * leaves the file open. FR_INVALID_OBJECT means malformed preview data.
 * Each name searched can be a walk of the whole media folder, so the optional
 * cancel is asked before each of them. FR_TIMEOUT means it stopped the search:
 * the card is fine, and nothing is known about the clip. */
FRESULT kui_media_open_preview(FIL *file, const char *canonical_path, struct kui_media_index *index,
    kui_cancel_fn cancel);
/* Original PDF when the provider does not offer page images. */
bool kui_media_original_path(const struct kui_games_entry *entry, enum kui_media_kind kind,
    char out[KUI_GAMES_FILE_CAP]);
enum kui_media_phase { KUI_MEDIA_RECEIVE, KUI_MEDIA_CONVERTING, KUI_MEDIA_MANUAL_PAGE, KUI_MEDIA_COVER_SCALING,
    KUI_MEDIA_MANUAL_RETRY, KUI_MEDIA_MANUAL_PDF, KUI_MEDIA_MANUAL_COPY,
    KUI_MEDIA_PAGE_CONNECT, KUI_MEDIA_PAGE_WAIT, KUI_MEDIA_PAGE_RECEIVE, KUI_MEDIA_MANUAL_RESUME,
    KUI_MEDIA_SEARCH_CARD, KUI_MEDIA_REUSE, KUI_MEDIA_COMPARE };
/* Receive reports transfer bytes, manual-page reports the one-based page/count.
 * PAGE_* reports elapsed seconds for this attempt without changing the byte bar. */
typedef void (*kui_media_progress_fn)(void *ctx, enum kui_media_phase phase, uint32_t done, uint32_t total);
/* One game for the duration of its scan. A confirmed identity always has a
 * product code. Never carry it to the next entry or across a card remount. */
struct kui_artwork_batch {
    char group[33];
    unsigned count;
    struct {
        const char *release;
        char master[96];
    } checked[9]; /* The catalogue admits at most nine different disc ordinals. */
};
/* The last verified book installed by this run. Never reuse arbitrary
 * owner files or persist this hint across scans. Each game owns its copy. */
struct kui_manual_batch {
    const char *item;
    char path[64];
    unsigned pages;
    uint32_t bytes,crc;
};
typedef void (*kui_media_attempt_fn)(void *,const char *,unsigned,
    const struct kui_http_page_stats *,enum kui_http_result);
/* Only the scan worker owns these path hints. Drop on remount or exit.
 * No asset bytes or open files are kept here. */
struct kui_media_history {
    struct kui_prior_download *items;
    unsigned used,capacity;
    uint32_t *sizes;
    unsigned size_count;
    bool loaded,sized;
};
struct kui_media_game {
    struct kui_media_history *history;
    bool reused;
    uint64_t reclaimed_bytes;
    unsigned consolidated;
    kui_media_attempt_fn attempt; /* Optional. Uses the progress context. */
    struct kui_manual_batch *manual_batch;
    const struct kui_games_entry *entry;
    unsigned previews_removed;
    /* Bytes on decoder memory failure. Available is a pre-decode snapshot,
     * including fragmented space, or zero when no sample was available. */
    uint32_t avc_peak, avc_denied, avc_available;
    bool preview_cleanup_pending;
    /* At least one provider replied during this fetch, even if a later
     * fallback failed. A local hit leaves this false. */
    bool provider_responded;
    bool us_manual; /* An English fallback was installed for a different region. */
    unsigned failed_page; /* One-based when a manual page request failed. */
    enum kui_media_reason reason; /* Result detail for the most recent asset request. */
    struct kui_artwork_batch *artwork_batch;
    struct kui_games_disc_identity identity;
    struct kui_games_disc_identity set_identity;
    enum kui_artwork_mode artwork_mode;
    bool offline; /* Caller: do not connect. A file that needs the network returns KUI_MEDIA_NEEDS_INTERNET. */
};
/* A run shares only completed checks of an identical catalogue artwork in the
 * same verified set. The release name is owned by the static provider catalogue. */
const char *kui_artwork_batch_checked(const struct kui_media_game *game,const char *release);
void kui_artwork_batch_remember(const struct kui_media_game *game,const char *release,
    const char *verified_master);
/* Called only when the scan needs an HTTP request. The batch owns the
 * returned connection through its final asset. */
typedef struct kui_internet *(*kui_media_connect_fn)(void *ctx);
enum kui_media_result kui_media_fetch_internet(struct kui_media_game *game,
    enum kui_media_kind kind, kui_media_connect_fn connect, kui_log_fn log,
    kui_cancel_fn cancel, kui_media_progress_fn progress, void *ctx);
#endif
