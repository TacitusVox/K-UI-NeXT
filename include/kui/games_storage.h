/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAMES_STORAGE_H
#define KUI_GAMES_STORAGE_H
#include "kui/probe.h"
#include <stdbool.h>

/* Games browsing jobs (listing, find, inspect, box art and the remembered
 * selection) share one card connection and one mounted filesystem while the
 * storage worker holds the session. Every other job still connects and
 * mounts for itself, so the worker releases the session before any of them.
 * Without a hold, each browsing job connects and releases exactly as before.
 * Storage worker only. */
enum kui_games_storage_result {
    KUI_GAMES_STORAGE_OK, KUI_GAMES_STORAGE_NO_CARD, KUI_GAMES_STORAGE_NO_MOUNT
};
/* Connect and mount "0:", or reuse the session a held earlier job kept. A
 * session another mount or unmount invalidated is replaced by a new one. A
 * mount failure disconnects again; nothing is left open on failure. */
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log);
/* Explicit scan boundary, with no open files/directories: discard a still
 * owned warm mount and reopen. A cleared FatFs object already belonged to a
 * completed external job, so do not disconnect that stale session twice. */
enum kui_games_storage_result kui_games_storage_refresh(kui_log_fn log);
/* End one job. The session stays open when held and `keep` (the job met no
 * storage error; a stop is not an error); otherwise unmount and disconnect.
 * False only when an unmount this call performed failed. */
bool kui_games_storage_done(bool keep);
/* True only when the card answers that this path does not exist. A card
 * that cannot answer proves nothing. */
bool kui_games_storage_absent(const char *path,kui_log_fn log);
void kui_games_storage_hold(bool hold);
/* Unmount and disconnect now if a session is open. False if unmount failed. */
bool kui_games_storage_release(void);
bool kui_games_storage_active(void);
/* Identifies this live mount; zero after release or a foreign mount. */
uint64_t kui_games_storage_session(void);
/* Stable identity of the currently mounted FAT32/exFAT volume. Reads the
 * boot sector. Use only on a worker after a successful mount. */
bool kui_games_storage_identity(uint8_t out[32]);
/* Jobs finished on an open session, so the worker can time an idle one out. */
unsigned kui_games_storage_jobs(void);
/* Cover and title lookups search the flat KUI/covers folder, and resolving a
 * game folder searches the folder that lists it; FatFs rereads those
 * directory sectors from the card on every open. Between these two calls
 * the open session memoizes single-sector reads (kui_media_read_cache_*),
 * keeping them across lookups only while the card is unchanged. Call only
 * around read-only lookups: opening or statting a path, listing a folder,
 * reading a descriptor. Never keep a scope open while the tracks of an image
 * are read to inspect or verify it. Releasing the session discards and frees
 * the sectors.
 * Scopes nest: pair every begin with one end, and only the outermost end
 * stops the memo, so a helper may open a scope inside its caller's. */
void kui_games_storage_lookup_begin(void);
void kui_games_storage_lookup_end(void);
/* Release optional cached sector storage under memory pressure or before
 * discovery. This closes every open scope; their own ends then do nothing. */
void kui_games_storage_lookup_discard(void);
#endif
