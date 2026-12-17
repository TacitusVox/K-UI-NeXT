/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GAMES_SCAN_STORAGE_H
#define KUI_GAMES_SCAN_STORAGE_H
#include "kui/probe.h"
#include "kui/games_storage.h"
#if KUI_SCI2_STORAGE_GUI
enum kui_games_storage_result kui_games_storage_open_report(kui_log_fn log);
#else
#define kui_games_storage_open_report kui_games_storage_open
#endif
#include <stdbool.h>
#include <stdint.h>

/* Exact first-fault label emitted by the existing SCI2 session. Keep the
 * allowlist narrow. New or more specific controller faults stop the job. */
#define KUI_SCAN_READ_TIMEOUT "SCI2 read / timeout"

/* Sole GUI worker. Call end even if begin refuses the handoff. Ineligible
 * jobs use the original storage functions, with no early card connection. */
bool kui_games_scan_begin(kui_log_fn log);
bool kui_games_scan_active(void);
bool kui_games_scan_faulted(void);
/* Internet scan only. No files or sockets open. The caller may try once,
 * after a local lookup, with the mutation epoch from before that lookup. */
bool kui_games_scan_read_retry(kui_log_fn log,uint64_t before);
#if KUI_SCI2_SPECIAL_GUI
/* Final internet scan publication only, after all sockets and files close.
 * A false result forbids publishing. Always call scan_end afterwards. */
bool kui_games_scan_prepare_report(void);
#endif
/* After closing all files and network activity. A non-null error overrides
 * the scan result, including cancellation. No report writes on failure. */
const char *kui_games_scan_end(void);

#endif
