/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAMES_LIBRARY_H
#define KUI_GAMES_LIBRARY_H
#include "kui/games.h"
#include "kui/games_activity.h"
#include "kui/native_session_prepare.h"
#include "kui/games_metadata.h"
#include "kui/games_identity.h"

/* Only existing catalogue entries can be retried from the latest report.
 * Look in the two possible containing catalogues without walking the card. */
bool kui_games_library_retry_entry(const char *path,struct kui_games_entry *entry,
    kui_log_fn log,kui_cancel_fn cancel);
/* Resolve a presented member's exact Disc 1 using only resident catalogue
 * records. Missing or ambiguous families fall back to per-image media. */
bool kui_games_library_media_member(const struct kui_games_entry *entry,unsigned member,char path[KUI_GAMES_FILE_CAP]);
bool kui_games_library_media_disc1(const struct kui_games_entry *entry,char path[KUI_GAMES_FILE_CAP]);

/* Storage-worker APIs. A checked, sorted catalogue survives reboot; opening
 * a valid catalogue never walks game folders or stats their images. group is
 * empty for the ordinary list, or the stable key of a row's disc chooser.
 * Returned paths always remain real card paths. Artwork loads separately. */
bool kui_games_library_rows(const char *root,const char *group,unsigned offset,
    unsigned view,struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel);
bool kui_games_library_find(const char *root,const char *group,const char *name,
    unsigned *offset,kui_log_fn log,kui_cancel_fn cancel);
bool kui_games_library_rows_filter(const char *root,const char *group,unsigned offset,
    unsigned view,unsigned filter,struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel);
bool kui_games_library_find_filter(const char *root,const char *group,const char *name,
    unsigned filter,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel);
bool kui_games_library_rows_query(const char *root,const char *group,unsigned offset,unsigned view,
    const struct kui_games_query *,struct kui_games_page *,kui_log_fn,kui_cancel_fn);
bool kui_games_library_find_query(const char *root,const char *group,const char *name,
    const struct kui_games_query *,unsigned *offset,kui_log_fn,kui_cancel_fn);
bool kui_games_library_jump_query(const char *root,const char *group,char letter,
    const struct kui_games_query *,unsigned *offset,kui_log_fn,kui_cancel_fn);
bool kui_games_library_step_query(const char *root,const char *group,const struct kui_games_query *,
    unsigned from,bool forward,unsigned *offset,kui_log_fn,kui_cancel_fn);
bool kui_games_library_get_edit(const char *root,const char *group,const char *path,
    struct kui_games_library_edit *,kui_log_fn);
bool kui_games_library_save_edit(const char *root,const char *group,const char *path,
    const struct kui_games_library_edit *,kui_log_fn,kui_cancel_fn,bool *full);
bool kui_games_library_set_edit(const char *root,const char *group,const char *path,
    const struct kui_games_library_edit *,kui_log_fn,kui_cancel_fn);
/* Expensive, explicit selected-image verification. Never called by a scan.
 * A unique prior matching identity may follow a moved image only when the
 * old path is absent. Returns its stable settings/activity anchor. */
bool kui_games_library_verify_identity(const char *root,const char *path,enum kui_zso_codec,
    char anchor[KUI_GAMES_FILE_CAP],kui_log_fn,kui_cancel_fn);
/* Mounted-worker resolver; unchanged path when no verified move is known.
 * No library scan. It can be used by the main settings load/save jobs. */
bool kui_games_library_settings_path(const char *path,char out[KUI_GAMES_FILE_CAP],kui_log_fn);
/* A group favorite uses root+group; an ordinary image uses its exact path.
 * Call from the storage worker. Failures preserve the in-memory selection. */
bool kui_games_library_favorite_toggle(const char *root,const char *group,const char *path,kui_log_fn log);
/* Resolve before launch preparation releases catalogue memory, then record
 * only after preparation succeeds. A recent entry means a prepared launch,
 * never an inspection, read test or proof of gameplay success. The returned
 * favorite flag snapshots inherited metadata-group activity for that handoff. */
bool kui_games_library_activity_key(const char *root,const char *path,
    struct kui_games_activity_entry *out,kui_log_fn log);
bool kui_games_library_record_played(const struct kui_games_activity_entry *,kui_log_fn log);
/* Snapshot up to four real members of the selected disc set before clearing
 * catalogue memory for a launch. An ordinary image becomes a one-disc set.
 * The selected Original/2048 dialect is used for other members when present.
 * Root must be canonical and each input path must fit the request unchanged.
 * Cancellation or any refusal leaves out unchanged. */
bool kui_games_library_session_request(const char *root,const char *path,
    struct kui_native_session_request *out,kui_log_fn log,kui_cancel_fn cancel);
/* Scans remount and build a complete replacement from fresh discovery.
 * Proved-empty folders are omitted only from this launcher catalogue; the
 * raw browser retains them. Checked IP multi-disc identities are persisted
 * for a chooser without collapsing distinct image paths or duplicate discs.
 * Rebuild additionally permits repair of a damaged catalogue-generation
 * ledger after removing only generated index files. Stop before commit or a
 * failed replacement preserves the previous complete RAM catalogue. Only
 * KUI/games-library is written (the existing view helper may save its view). */
bool kui_games_library_scan(const char *root,bool rebuild,kui_log_fn log,kui_cancel_fn cancel);
/* Explicit GUI refresh. Under /Games, update its catalogue before the
 * current folder so the child is saved against the new parent generation. */
bool kui_games_library_refresh(const char *root,kui_log_fn log,kui_cancel_fn cancel);
/* Drop RAM only (storage switch, launch, memory reclamation). */
void kui_games_library_clear(void);
/* RAM-only readiness check, including after a stopped replacement scan. */
bool kui_games_library_ready(const char *root);
/* Advance the checked generation before K-UI changes game files. All indexed
 * roots are invalidated, conservatively, regardless of root. A false result
 * means the caller must not assume a next-boot index has been invalidated. */
bool kui_games_library_invalidate(const char *root,kui_log_fn log);
/* Root of Games content to watch on the current writer-owned mount. */
const char *kui_games_library_watch_root_mounted(void);
/* Same durable invalidation for a writer that owns the current FatFs mount. */
bool kui_games_library_invalidate_mounted(kui_log_fn log);

#endif
