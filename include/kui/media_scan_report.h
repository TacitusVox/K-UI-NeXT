/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MEDIA_SCAN_REPORT_H
#define KUI_MEDIA_SCAN_REPORT_H

#include "kui/games.h"

#define KUI_MEDIA_REPORT_ROWS 4u
#define KUI_MEDIA_REPORT_PATH "0:/KUI/media/last-scan.txt"

struct kui_media_report_entry {
    char title[KUI_DEST_NAME_CAP],path[KUI_GAMES_FILE_CAP];
    char category[24],asset[32],reason[128],product[16];
};
struct kui_media_report_page {
    struct kui_media_report_entry entries[KUI_MEDIA_REPORT_ROWS];
    unsigned count,first,total,previous,next;
    char status[32],scope[32],kinds[32];
};
enum kui_media_report_result { KUI_MEDIA_REPORT_OK, KUI_MEDIA_REPORT_NONE, KUI_MEDIA_REPORT_ERROR };
struct kui_media_report_writer;
/* Only the storage worker calls these. No file handle survives an API call. */
/* Elapsed milliseconds for this scan. Subtract as unsigned across wrap. */
unsigned kui_media_scan_ms(void);
struct kui_media_report_writer *kui_media_report_begin(bool all,unsigned kinds,kui_log_fn log);
/* Bounded comment trailer. Progress never opens a file under the downloader. */
void kui_media_report_trace(struct kui_media_report_writer *,const char *line);
void kui_media_report_add(struct kui_media_report_writer *writer,const struct kui_media_report_entry *entry);
bool kui_media_report_finish(struct kui_media_report_writer *writer,const char *status,bool publish);
bool kui_media_report_saved(void);
/* 0 opens the first page. Other cursors come from that report's next/previous fields. */
enum kui_media_report_result kui_media_report_read_page(unsigned cursor,struct kui_media_report_page *out,kui_log_fn log);

/* Games that a scan of all games finished, by path. Worker only. */
#define KUI_MEDIA_MARKS_PATH "0:/KUI/media/scanned.idx"
#define KUI_MEDIA_MARKS_MAX 2048u
struct kui_media_mark { uint32_t path_crc,check; };
#define KUI_MEDIA_MARK_CHECK(crc,kinds) ((~(uint32_t)(crc)&~7u)|((uint32_t)(kinds)&7u))
/* Valid records, at most the maximum. damaged: the file is there but is not a readable list of this
 * version; the caller writes it again with restart. A missing file is an empty list. */
unsigned kui_media_marks_load(struct kui_media_mark out[KUI_MEDIA_MARKS_MAX],bool *damaged,kui_log_fn log);
/* restart writes a new file holding exactly these records. Otherwise they are added at the end; a
 * full file takes no more. */
bool kui_media_marks_append(const struct kui_media_mark *marks,unsigned count,bool restart,kui_log_fn log);
#endif
