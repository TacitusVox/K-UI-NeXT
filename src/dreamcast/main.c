/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.h"
#if KUI_SCI2_BOOT
#include "boot_storage.h"
#endif
#if KUI_SCI2_RIPPER || KUI_SCI2_BOOT
#include "sci2_gate.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_fault.h"
#endif
#include "sci2_session.h"
#include <kos/sem.h>
#endif
#include "kui/version.h"
#include "kui/vmu_lcd.h"
#include "kui/ui_rate.h"
#include "kui/report.h"
#include "kui/clock_platform.h"
#include "kui/worker_stack.h"
#include "kui/smash_launch_timing.h"
#ifndef KUI_SD_RUNTIME
#include "kui/boot_ui.h"
#endif
#if KUI_MEASURE_PROGRAM
#include "../bootmeasure/boot_measure.h"
#endif
#ifdef KUI_SD_RUNTIME
#include "storage_session.h"
#if KUI_SCI2_SPECIAL_GUI
#include "sci2_trial.h"
#include "sci2_native.h"
#endif
#if KUI_SCI2_STORAGE_GUI
#include "sci2_check.h"
#include "sci_audit.h"
#endif
#include "kui/update_handoff.h"
#include "kui/update.h"
#include "kui/update_nightly.h"
#include "kui/update_keep_file.h"
/* One retained marker admits this runtime to immutable update banks. A
 * volatile read in main keeps the capability in the linked payload. */
static volatile const uint8_t kui_update_bank_capability[16] __attribute__((used))={
    'K','U','I','B','A','N','K','1',1,0,0,0,0xfe,0xff,0xff,0xff};
/* Feature level is separate from the legacy bank marker. A test GUI must not
 * silently replace the updater with an older fixed-catalog implementation. */
static volatile const uint8_t kui_update_engine_capability[KUI_UPDATE_ENGINE_BYTES]
    __attribute__((used))=KUI_UPDATE_ENGINE_INITIALIZER;
/* This initialized slot is EMPTY on disk. Only a fully checked RAM chain
 * image receives a filled context, consumed before any startup storage I/O. */
static volatile uint8_t kui_update_ram_handoff[KUI_UPDATE_HANDOFF_BYTES]
    __attribute__((used,aligned(4)))=KUI_UPDATE_HANDOFF_INITIALIZER;
#include "kui/shell.h"
#include "kui/recovery_dashboard.h"
#include "kui/salvage_session_policy.h"
#include "kui/storage_error.h"
#include "kui/vmu_backing.h"
#include "kui/recovery_guard.h"
#include "kui/settings.h"
#include "kui/system_settings.h"
#include "kui/theme_runtime.h"
#include "kui/disc_identity.h"
#include "kui/disc_idle.h"
#include "kui/music.h"
#include "kui/apps.h"
#include "kui/vmu_import.h"
#include "kui/vmu_emulation_settings.h"
#include "kui/vmu_game_info.h"
#include "kui/vmu_launch_history.h"
#include "kui/vmu_library.h"
#include "kui/media.h"
#include "kui/music_player.h"
#include "kui/games.h"
#include "kui/game_launch_settings.h"
#include "kui/games_selection.h"
#include "kui/media_download.h"
#include "kui/hover_clip.h"
#include "kui/media_view.h"
#include "kui/games_probe.h"
#include "kui/games_image_probe.h"
#include "kui/games_retail_refusal.h"
#include "kui/games_retail.h"
#include "kui/smash_native_child.h"
#include "kui/games_covers.h"
#include "kui/games_storage.h"
#if KUI_SCI2_NETWORK_GUI
#include "../apps/games_scan_storage.h"
#endif
#include "kui/games_library.h"
#include "kui/games_scan_log.h"
#include "kui/native_session_prepare.h"
#include "kui/image_loader_layout.h"
#include <arch/exec.h>
#include "kui/splash.h"
#include "kui/gd_play.h"
#include "kui/disc_launcher.h"
#include "kui/disc_cards.h"
#include "kui/update.h"
#include "kui/update_browser.h"
#include "kui/update_zip.h"
#include "kui/update_boot.h"
#include "kui/startup_report.h"
#include "kui/media.h"
#include "diskio.h"
#include "kui/disc_region.h"
#include "kui/disc_launch.h"
#include "kui/recovery_scan.h"
#include "kui/repair_copy.h"
#include "kui/drive_speed_probe.h"
#include "kui/saved_read_probe.h"
#include "kui/salvage_revalidate.h"
#include "kui/g1_mode_probe.h"
#include "kui/capture_display.h"
#include "kui/salvage_display.h"
#include "kui/viewport.h"
#include "kui/network_probe.h"
#include "kui/network_bba.h"
#include "kui/ftp.h"
#include "kui/browser.h"
#include "kui/problem_report.h"
#include "kui/wifi_update.h"
#include "kui/salvage.h"
#include "kui/salvage_completion.h"
#include "kui/maintenance.h"
#include "kui/menu_sound.h"
#include "kui/screenshot.h"
#include "kui/shell_font.h"
#include "kui/cd_audio.h"
#include "kui/storage_test.h"
#include "sd.h"
#include "sci_sd_bus.h"
#include "kui/sci_video_quiet.h"
#include <dc/sq.h>
#include <kos/rtc.h>
#endif
#include <kos.h>
#include <dc/minifont.h>
#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* No KOS CD/VFS polling and no serial console competing with the SD adapter. */
#ifdef KUI_SD_RUNTIME
KOS_INIT_FLAGS(INIT_IRQ | INIT_CONTROLLER | INIT_VMU | INIT_NO_DCLOAD | INIT_QUIET);
#else
KOS_INIT_FLAGS(INIT_IRQ | INIT_CONTROLLER | INIT_NO_DCLOAD | INIT_QUIET);
#endif
#ifndef KUI_BUILD_ID
#define KUI_BUILD_ID "local-unversioned"
#endif
#define KUI_BUTTON_BENCH (1u<<29)
#ifndef KUI_SD_RUNTIME
#define KUI_BUTTON_BOOT_LEFT (1u<<30)
#endif
#ifdef KUI_SD_RUNTIME
#define KUI_BUTTON_MSTATS (1u<<30)
static struct kui_memory_stats memory_status;
static bool memory_valid;
static struct kui_shell shell;
/* Draw antialiasing and panels against cached RAM, then stream the complete
 * RGB565 frame to the existing offscreen video buffer. Reading each font
 * background pixel directly from uncached VRAM stalls controller polling.
 * This optional cache is released before game/executable preparation so its
 * 600 KiB cannot reduce the loader's available heap or in-game reservation. */
static uint16_t *shell_frame;
static bool shell_frame_ready;
/* The UI transfers its completed RAM frame to the sole I/O worker. The
 * immutable capture never reads live VRAM or competes with an SD operation. */
static uint16_t *screenshot_frame_pending;
static bool screenshot_writing;
static unsigned worker_active_action;
static char screenshot_notice[96];
static uint64_t screenshot_notice_until;
static uint16_t *shell_frame_prepare(bool working) {
    if(!shell_frame && !working) shell_frame=aligned_alloc(32u,640u*480u*sizeof(*shell_frame));
    return shell_frame;
}
static void games_tiles_free_locked(void);
static void theme_release_for_action(unsigned action);
static void shell_frame_release_for_action(unsigned action) {
    theme_release_for_action(action);
    /* Media decoding also needs the heap occupied by the optional frame and tiles. */
    if(action==19u || (action>=56u && action<=58u) || action==62u || action==79u || action==104u ||
       action==126u || action==KUI_GAMES_MEDIA_DOWNLOAD_JOB) {
        free(shell_frame);shell_frame=NULL;shell_frame_ready=false;
        games_tiles_free_locked();
    }
}
static struct kui_settings settings_current, settings_pending;
static unsigned settings_generation;
static char settings_note[96];
static char destination_current[KUI_DEST_ROOT_CAP], destination_pending[KUI_DEST_ROOT_CAP];
static char capture_destination[KUI_DEST_ROOT_CAP], destination_note[128];
static char capture_job_pending[KUI_DEST_JOB_CAP],capture_label_pending[KUI_DEST_TITLE_CAP];
static bool capture_network_pending;
static bool capture_cd_toc_pending;
static struct kui_capture_receipt receipt_pending,receipt_result;
static bool receipt_published;
static bool destination_ready;
static unsigned destination_generation, destination_result, destination_offset;
static struct kui_destination_page destination_listing;
static struct kui_capture_stats capture_summary;
#if KUI_SCI2_SPECIAL_GUI
static bool verify_sd_recovered;
#endif
static struct kui_capture_display capture_display;
static bool observing_capture;
static enum kui_shell_outcome capture_outcome;
static enum kui_capture_mode capture_mode;
static char capture_message[128];
static bool drive_reset_required, dma_degraded;
static struct kui_system_settings system_current, system_pending;
static unsigned system_generation;
static bool system_ok, system_loaded;
static char system_note[128];
static enum kui_system_feedback system_feedback;
static bool video_preview, video_awaiting_save, safe_video_boot, video_prior_safe;
static unsigned video_prior_mode;
static uint64_t video_deadline;
static unsigned applied_video = KUI_VIDEO_AUTO;
static struct kui_disc_identity disc_identity, disc_snapshot;
static struct kui_disc_idle disc_idle;
static struct kui_music_status music_snapshot;
static struct kui_cd_audio_status cd_audio_snapshot;
static unsigned cd_audio_generation,cd_track_pending;
static bool cd_drive_owned;
static struct kui_app_status memory_test_status, network_test_status,maintenance_status;
static struct kui_vmu_view vmu_snapshot;
static unsigned vmu_generation, vmu_slot_pending, vmu_page_pending, vmu_selected_pending;
static struct kui_vmu_backup_view vmu_backups;
static unsigned vmu_backups_request,vmu_backups_result;
static bool vmu_backup_paging_pending;
static char vmu_backup_focus[KUI_VMU_BACKUP_PATH_CAP];
static unsigned vmu_backups_generation,vmu_backup_page_pending,vmu_restore_generation;
static unsigned vmu_delete_generation,vmu_copy_generation,vmu_copy_slot_pending;
static char vmu_restore_path_pending[KUI_VMU_BACKUP_PATH_CAP];
static struct kui_vmu_view vmu_image_snapshot;
static unsigned vmu_image_generation,vmu_image_page_pending,vmu_image_selected_pending;
static char vmu_image_path_pending[KUI_VMU_BACKUP_PATH_CAP];
static struct kui_shell_vmu_delete_request vmu_virtual_request_pending;
static struct kui_vmu_delete_preview vmu_virtual_preview;
static struct kui_vmu_game_candidates_storage vmu_virtual_preview_storage;
static bool vmu_virtual_preview_storage_valid;
static struct kui_app_status vmu_virtual_status;
static unsigned vmu_virtual_request_generation,vmu_virtual_result_generation,vmu_virtual_generation;
static bool vmu_virtual_committed,vmu_virtual_ready;
static unsigned vmu_virtual_users;
static struct kui_vmu_backup_entry vmu_card_pending,vmu_card_result;
static unsigned vmu_card_request_generation,vmu_card_result_generation,vmu_card_generation;
static char maintenance_compare_path_pending[KUI_FILES_PATH_CAP];
static struct kui_vmu_view vmu_bulk_snapshot,vmu_import_snapshot;
static unsigned vmu_bulk_generation,vmu_bulk_source_result,vmu_bulk_destination_result;
static bool vmu_bulk_commit_result,vmu_import_commit_result;
static unsigned vmu_import_generation,vmu_import_request_pending,vmu_import_request_result;
static char vmu_import_path_pending[KUI_FILES_PATH_CAP],vmu_import_path_result[KUI_FILES_PATH_CAP];
static struct kui_vmu_backup_view vmu_collection_snapshot;
static unsigned vmu_collection_generation,vmu_collection_page_pending;
static unsigned vmu_collection_request_pending,vmu_collection_request_result;
static unsigned vmu_collection_total_pending;
static bool vmu_collection_clear_pending;
static char vmu_name_path_pending[KUI_VMU_BACKUP_PATH_CAP],vmu_name_label_pending[49];
static uint8_t vmu_name_identity_pending[16];
static struct kui_vmu_game_info vmu_game_info_snapshot,disc_vmu_info_snapshot;
static unsigned disc_vmu_info_generation,disc_vmu_info_request_pending,disc_vmu_info_request_result;
static bool disc_vmu_launch_pending;
static struct kui_disc_cards_request disc_cards_pending;
static struct kui_disc_cards_view disc_cards_snapshot;
static unsigned disc_cards_generation;
static struct kui_shell_update_request update_pending;
static struct kui_shell_update_view update_snapshot,update_reviewed;
static struct kui_update_boot_view update_boot_view;
static unsigned update_generation;
static uint64_t update_tokens;
static unsigned disc_region_request,disc_region_result,disc_region_generation;
static bool disc_region_requested,disc_region_enabled=true,disc_region_ok;
static char disc_region_note[128];
struct vmu_game_info_request {
    char product[12];
    unsigned generation;
    bool native_route;
};
static struct vmu_game_info_request vmu_game_info_requested,vmu_game_info_running;
static unsigned vmu_game_info_request_result,vmu_game_info_generation;
static bool vmu_game_info_request_valid;
static struct kui_vmu_game_selection vmu_game_default_pending,games_vmu_selection_pending;
static unsigned vmu_game_default_generation;
static bool vmu_game_default_clear_pending;
static struct kui_vmu_view vmu_collection_copy_snapshot;
static unsigned vmu_collection_copy_generation,vmu_collection_copy_request_pending,vmu_collection_copy_request_result;
static unsigned vmu_collection_copy_source_result,vmu_collection_copy_page_result,vmu_collection_copy_selected_result;
static bool vmu_collection_copy_all_pending,vmu_collection_copy_all_result,vmu_collection_copy_commit_result;
static struct kui_vmu_wizard_request vmu_wizard_pending;
static struct kui_vmu_wizard_view vmu_wizard_snapshot;
static unsigned vmu_wizard_generation;
static unsigned vmu_emulation_request,vmu_emulation_result,vmu_emulation_generation;
static bool vmu_emulation_requested,vmu_emulation_enabled=true,vmu_emulation_ok,vmu_emulation_stopped;
static unsigned vmu_emulation_slot,vmu_emulation_slot_requested;
static bool vmu_emulation_slot_change;
static char vmu_emulation_note[128];
static struct {
    unsigned generation,slot;
    bool ok,enabled;
} vmu_tools_preference;
static bool vmu_tools_warm_ready;
static struct kui_datetime clock_pending,clock_snapshot;
static bool clock_valid;
static unsigned clock_generation;
static char clock_note[128];
static struct kui_storage_test_request storage_test_pending;
static uint32_t storage_baseline_pending;
static struct kui_storage_test_result storage_test_result;
static struct kui_storage_test_history storage_test_history;
static struct kui_storage_test_progress storage_test_progress;
static unsigned storage_test_generation, storage_history_generation;
static bool storage_test_running;
static struct kui_app_status sci_async_status,sci2_check_status;
/* Only the UI thread draws. A fresh request is acknowledged by that thread
 * after its final frame and SQ drain, never merely by the worker setting a flag. */
static struct kui_sci_video_quiet sci_video_quiet;
static struct kui_app_status scan_status,salvage_status;
/* Worker-owned presentation snapshot. The UI copies this into shell under
 * lock before input; the renderer never observes worker writes to shell. */
static struct kui_salvage_dashboard recovery_dashboard;
/* Single-worker, RAM-only optimization. UI snapshots never authorize reuse. */
static struct kui_salvage_session_policy salvage_session={.epoch=1};
static void salvage_session_forget(void) {
    kui_salvage_session_policy_forget(&salvage_session);
    kui_salvage_session_invalidate();
}
static void salvage_session_observe_errors(void) {
    struct kui_storage_errors errors;kui_storage_errors_get(&errors);
    if(kui_salvage_session_policy_errors(&salvage_session,errors.total))
        salvage_session_forget();
}
static char salvage_path_pending[KUI_DEST_JOB_CAP];
static unsigned salvage_passes_pending;
static struct kui_drive_options salvage_drive_pending;
static bool salvage_trial_pending,salvage_read_trial_pending,salvage_speed_probe_pending;
static enum kui_salvage_diagnostic salvage_diagnostic_pending;
static bool salvage_verify_pending,salvage_defer_pending;
static char scan_path_pending[KUI_DEST_JOB_CAP];
static unsigned repair_attempts_pending=10u;
static unsigned repair_passes_pending;
static bool repair_in_place_pending,repair_new_copy_pending,recovery_cd_pending,repair_saved_identity_pending;
static bool repair_new_copy_created; /* Worker publishes under lock after creating a transaction. */
static unsigned active_app;
static bool splash_active,boot_ready,startup_skip,startup_finished;
static bool probe_launch_ready,probe_launch_failed,probe_launch_disc;
static struct kui_runtime_image probe_image;
static struct kui_runtime_image update_restart_image;
static bool update_restart_ready;
static unsigned update_restart_generation;
static struct kui_app_status probe_status;
static uint64_t splash_deadline;
static int music_requested=-1;
static unsigned music_request_generation;
/* Song reads that failed in a row, and when the worker may try the next one.
 * Zero again after a success, a new request, a playlist change or Clear cache. */
static unsigned music_cache_attempted;
static uint64_t music_retry_at;
/* The owner's folder whose songs play one after another. Requires lock; only
 * the worker writes the names. It lasts as long as no other song is asked for
 * and nothing stops the music: each of those moves music_request_generation. */
static struct {
    char root[KUI_DEST_ROOT_CAP],name[KUI_DEST_NAME_CAP]; /* The song now, or the one to load. */
    char next[KUI_DEST_NAME_CAP];   /* Once known; empty if there is no other. */
    uint32_t seed;                  /* Of the shuffled order. */
    unsigned generation,loops,songs,skipped;
    int step;                       /* Songs to go on, or back, before the load. */
    bool load,known,shuffled,back;
} music_folder;
static bool music_folder_on(void) {
    return music_folder.root[0] && music_folder.generation==music_request_generation;
}
static bool music_folder_waiting(void) {return music_folder_on() && (music_folder.load || music_folder.step);}
static struct kui_music_player_page music_listing;
static struct kui_app_status player_status;
static unsigned music_listing_generation,music_offset_pending;
static bool music_paging_pending;
static char music_path_pending[256];
static struct kui_games_page games_listing;
static struct kui_games_detail games_detail;
static unsigned games_listing_generation,games_detail_generation;
static struct kui_game_launch_settings games_detail_launch_settings,games_launch_settings_pending;
static struct kui_game_ram_patches games_patches_pending;
static bool games_detail_launch_loaded,games_detail_launch_found,games_launch_saved;
static char games_launch_path_pending[KUI_GAMES_FILE_CAP],games_launch_result_path[KUI_GAMES_FILE_CAP];
static unsigned games_launch_result_generation;
static unsigned games_offset_pending,games_result_offset;
static char games_seek_pending[KUI_DEST_NAME_CAP];
static bool games_seek_request;
static unsigned games_result_selected;
static bool games_result_restore;
static struct kui_games_selection games_selection_loaded,games_selection_requested;
static unsigned games_selection_generation,games_selection_request,games_selection_saved,games_selection_failed;
static uint64_t games_selection_deadline;
static unsigned games_epoch_pending,games_result_epoch,games_result_view;
static char games_path_pending[KUI_GAMES_FILE_CAP];
static char games_group_pending[33];
static unsigned games_reader_pending,games_codec_pending;
static bool games_codec_override_pending;
static unsigned games_view_pending;
static unsigned games_filter_pending;
static struct kui_games_query games_query_pending;
static char games_jump_pending;
static int games_jump_step_pending;
static unsigned games_jump_from_pending;
static struct kui_games_library_edit games_edit_pending,games_edit_result;
static char games_edit_root_pending[KUI_DEST_ROOT_CAP],games_edit_path_pending[KUI_GAMES_FILE_CAP],games_edit_group_pending[33];
static char games_edit_result_path[KUI_GAMES_FILE_CAP],games_edit_result_notice[128];
static unsigned games_edit_request_pending,games_edit_result_request,games_edit_result_generation;
static bool games_edit_result_ok;
static struct kui_vmu_history_request vmu_history_pending,vmu_history_result_request;
static struct kui_vmu_history_view vmu_history_result;
static unsigned vmu_history_request_pending,vmu_history_result_id,vmu_history_result_generation;
static bool vmu_history_resume_needed=true;
static char games_favorite_path_pending[KUI_GAMES_FILE_CAP],games_favorite_group_pending[33];
static char games_activity_root_pending[KUI_DEST_ROOT_CAP];
static bool games_refresh_pending,games_cache_clear_pending;
static bool games_warm_done;
static unsigned games_storage_observed=KUI_STORAGE_AUTO;
static struct kui_shell_games_art_key games_art_requested,games_art_running,games_art_published,games_art_done;
static bool games_art_request_valid,games_art_result_ready,games_art_done_valid;
static enum kui_games_art_preference games_art_source_active,games_art_source_pending;
static bool games_art_source_ready,games_art_source_ok;
/* Only the storage worker uses this staging page. Warmup and prefetch run
 * serially. Keep cold catalogue creation below the worker's fixed stack budget. */
static struct kui_games_page games_idle_rows;
/* Layout changes are coalesced hints, not foreground listing jobs. */
static struct {unsigned generation,view;bool valid;} games_layout_request,games_layout_running;
static unsigned games_layout_seen,games_layout_result_generation,games_layout_result_view;
static bool games_layout_result_ready,games_layout_result_ok;
/* Flow neighbors are worker-filled, then copied into shell state by main.
 * The worker never changes a list while the drawing thread can read it. */
static struct kui_games_page games_flow_rows;
static unsigned games_flow_result_page,games_flow_result_epoch;
static bool games_flow_ready;
static struct {
    char root[KUI_DEST_ROOT_CAP],group[33];
    struct kui_games_query query;
    unsigned origin,page,epoch;
    bool failed,valid;
} games_flow_request;
static struct kui_games_entry games_art_entry,games_art_running_entry;
static struct kui_games_cover_result games_art_result;
static struct kui_app_status games_media_status;
static uint64_t games_media_changed_ms;
static struct kui_games_media_job games_media_pending;
static bool games_media_manual,games_media_readable,games_media_saved;
static struct kui_media_report_page games_report_page;
static unsigned games_report_request,games_report_cursor;
static enum kui_media_report_result games_report_result;
static bool games_report_ready;
static char games_media_view_path[KUI_GAMES_FILE_CAP];
static char games_media_view_fallback[KUI_GAMES_FILE_CAP];
/* Set only after the sole storage worker has finished outstanding SD work.
 * Main owns the screen and temporarily borrows the idle SD session. */
static bool games_media_view_ready,games_media_view_active,games_media_notice_ready;

/* Main owns the visible frame through drawing. Only an unclaimed spare or
 * a private worker buffer may be written. All pointer transfers use lock. */
static struct kui_shell_preview_focus games_hover_focus;
static unsigned games_hover_served;
static bool games_hover_finished;
static atomic_bool games_hover_audio_cancel;
static uint16_t *games_hover_visible,*games_hover_ready,*games_hover_spare;

/* The worker fills staging pixels; only main publishes them to the selected
 * cover. A ready result owns staging until main accepts/discards it, so neither
 * an older visible page nor drawing can race the next artwork read. */
static uint16_t games_cover_pixels[KUI_COVER_PIXELS],games_cover_staging[KUI_COVER_PIXELS];
/* Compact and Gallery tiles, guarded by lock. The worker writes a slot only
 * while it is unpublished, then publishes it. Only main unpublishes (when the
 * slot no longer matches the row and view on screen, or after the worker asks)
 * and frees, so frames may draw published buffers without the lock. */
#define GAMES_TILE_BYTES (KUI_COVER_MEDIUM*KUI_COVER_MEDIUM*sizeof(uint16_t))
static uint16_t *games_tiles[KUI_GAMES_ROWS];
static struct {char path[KUI_GAMES_FILE_CAP],name[KUI_DEST_NAME_CAP],group[33],cover_path[KUI_GAMES_FILE_CAP];unsigned view;bool published;}
    games_tile_info[KUI_GAMES_ROWS];
static bool games_tiles_changed,games_tiles_invalid;
/* Main only, lock held. Frames never draw a freed or unpublished tile. */
static void games_tiles_free_locked(void) {
    for(unsigned row=0;row<KUI_GAMES_ROWS;row++) {
        free(games_tiles[row]);games_tiles[row]=NULL;games_tile_info[row].published=false;
    }
}
static void games_tiles_snapshot_locked(struct kui_shell_view *view) {
    const struct kui_games_page *l=&shell.games_listing;
    unsigned shown=kui_shell_games_view(&shell);
    for(unsigned row=0;row<KUI_GAMES_ROWS;row++) {
        view->game_tile_covers[row]=NULL;
        if(!games_tile_info[row].published) continue;
        bool match=!games_tiles_invalid && games_tiles[row] && row<l->count && l->view==shown &&
            games_tile_info[row].view==shown && !strcmp(games_tile_info[row].path,l->entries[row].path) &&
            !strcmp(games_tile_info[row].name,l->entries[row].name) &&
            !strncmp(games_tile_info[row].group,l->entries[row].group,sizeof(l->entries[row].group)) &&
            !strncmp(games_tile_info[row].cover_path,l->entries[row].cover_path,sizeof(l->entries[row].cover_path));
        if(match) view->game_tile_covers[row]=games_tiles[row];
        else games_tile_info[row].published=false;
    }
    games_tiles_invalid=false;
}
static uint16_t games_detail_cover[KUI_COVER_PIXELS];
/* File Manager: requests copied from the shell when a job is queued, and
 * results the main loop installs by generation. files_status is the live
 * progress; files_result a finished run's (or File Manager song's) status. */
static struct kui_files_request files_request_pending;
static struct kui_files_job files_job_pending;
static struct kui_files_preview files_totals_pending;
static char files_picture_pending[KUI_FILES_PATH_CAP];
/* Card space: the last folder measured. Only the worker changes or frees it,
 * under lock; the UI loop reads it only while it holds lock and keeps no
 * pointer. It lasts until the worker takes any other job. */
static struct kui_files_sizes *space_table;
static unsigned space_generation;
/* What the person marked, and in which table: positions, never names. */
static uint32_t space_marks_pending[2];
static unsigned space_generation_pending;
/* "Delete this game": the image Games listed, whose own folder the job
 * deletes. Empty for every other File Manager job. */
static char files_game_pending[KUI_FILES_PATH_CAP];
static struct kui_files_page files_listing_result;
static struct kui_files_preview files_preview_result;
static struct kui_app_status files_status,files_result;
static struct kui_files_picture files_picture_result;
static unsigned files_listing_generation,files_preview_generation,files_result_generation,files_picture_generation;
static bool files_music;
/* The picture view's pixels: only the worker writes them, and only while
 * the view shows none (its picture is still loading). */
static uint16_t files_picture_pixels[KUI_FILES_PICTURE_EDGE*KUI_FILES_PICTURE_EDGE];
/* FTP server: the status it publishes as it runs, drawn on its page. */
static struct kui_ftp_status ftp_status;
static bool ftp_seen;
static struct kui_browser_options browser_options_pending;
static struct kui_browser_status browser_snapshot;
static unsigned browser_generation;
static struct kui_problem_report_options problem_report_options_pending;
static struct kui_problem_report_view problem_report_snapshot;
static unsigned problem_report_generation;
static size_t problem_report_log_bytes_pending;
/* Wi-Fi page: the job copied from the shell (its password wiped once the
 * job ends) and the view the job publishes as it goes, by generation. */
static struct kui_wifi_request wifi_request_pending;
static struct kui_wifi_view wifi_view;
static unsigned wifi_generation;
static bool is_capture_action(unsigned action) {
    return (action>=4 && action<=6) || action==22;
}

#define KUI_ROLE "SD runtime"
#else
#define KUI_ROLE "CD bootstrap"
#endif

#define LOG_LINES 1500
#define LINE_BYTES 77
#define VISIBLE_LINES 19
static mutex_t lock = MUTEX_INITIALIZER;
#if KUI_SCI2_RIPPER || KUI_SCI2_BOOT
/* KOS mutex unlock wakes a waiter but permits immediate reacquisition.
 * A single semaphore permit reserves the next turn for the queued thread.
 * Never wait under the UI lock. Release before logging or waiting for VBL. */
static semaphore_t sci2_bus_window = SEM_INITIALIZER(1);
void kui_sci2_transfer_begin(void) {sem_wait(&sci2_bus_window);}
void kui_sci2_transfer_end(void) {sem_signal(&sci2_bus_window);}

#endif
#if KUI_SCI2_RIPPER
/* The storage worker publishes a durable on-screen result. A failed
 * attempt must not leave the preceding successful path on display. */
static char report_notice[96];
static bool report_blocked;
#if KUI_SCI2_SPECIAL_GUI
/* The worker publishes both lines under lock exactly once. Neither can
 * change after report_blocked, even if the user asks to save again. */
static char report_request[KUI_SCI2_REQUEST_CAP];

static void draw_storage_halt(uint16_t *frame) {
    /* Replace the ordinary READY banner, leaving results and controls
     * visible. Draw before applying the user's screen inset. */
    for(unsigned y=18;y<96;y++)
        for(unsigned x=32;x<608;x++) frame[y*640+x]=x<36?0xfc44:0x1061;
    kui_shell_font_draw(frame,46,24,0xfe2d,"Storage halted. No SD log. Power off.",false);
    kui_shell_font_draw(frame,46,47,0xff9b,report_notice,false);
    if(report_request[0]) kui_shell_font_draw(frame,46,70,0xff9b,report_request,false);
}
#endif

static void report_unavailable(void) {
    const char *reason=kui_sci2_failure();
#if KUI_SCI2_SPECIAL_GUI
    bool halted=kui_sci2_storage_faulted();
    mutex_lock(&lock);
    if(!report_blocked) {
        if(halted) {
            snprintf(report_notice,sizeof(report_notice),"%s",*reason?reason:"SCI halted");
            snprintf(report_request,sizeof(report_request),"%s",kui_sci2_failed_request());
            report_blocked=true;
        } else snprintf(report_notice,sizeof(report_notice),"Storage busy. No log saved.");
    }
    mutex_unlock(&lock);
    if(!halted) return;
#else
    mutex_lock(&lock);
    report_blocked=true;
    snprintf(report_notice,sizeof(report_notice),"No log. Power off. %.38s",*reason?reason:"SCI halted");
    mutex_unlock(&lock);
#endif
    kui_log("No SD log. Power cycle required. %s",reason);
}
#endif
#ifdef KUI_SD_RUNTIME
static void disc_launch_progress(const struct kui_app_status *status) {
    mutex_lock(&lock);probe_status=*status;mutex_unlock(&lock);
}
/* Caller holds lock. Also completes a queued query that failed before its
 * worker body, so the card page cannot stay indefinitely in Loading. */
static void disc_vmu_info_failure(unsigned generation,const char *message) {
    memset(&disc_vmu_info_snapshot,0,sizeof(disc_vmu_info_snapshot));
    snprintf(disc_vmu_info_snapshot.notice,sizeof(disc_vmu_info_snapshot.notice),"%s",message);
    snprintf(disc_vmu_info_snapshot.label,sizeof(disc_vmu_info_snapshot.label),"Unavailable");
    disc_vmu_info_request_result=generation;++disc_vmu_info_generation;
}
/* Caller holds lock; complete blocked/queued requests through the same
 * generation path as the worker so the page never retains a Loading state. */
static void disc_cards_failure(unsigned generation,bool stopped,const char *message) {
    memset(&disc_cards_snapshot,0,sizeof(disc_cards_snapshot));
    disc_cards_snapshot.generation=generation;
    disc_cards_snapshot.status=(struct kui_app_status){.complete=true,.stopped=stopped,.errors=stopped?0u:1u};
    snprintf(disc_cards_snapshot.status.message,sizeof(disc_cards_snapshot.status.message),"%s",message);
    ++disc_cards_generation;
}
static void update_failure(unsigned generation,bool stopped,const char *message) {
    memset(&update_snapshot,0,sizeof(update_snapshot));
    update_snapshot.generation=generation;update_snapshot.stage=KUI_SHELL_UPDATE_RESULT;
    update_snapshot.page=update_pending.page;
    snprintf(update_snapshot.directory,sizeof(update_snapshot.directory),"%s",update_pending.directory);
    snprintf(update_snapshot.running,sizeof(update_snapshot.running),"%s",KUI_BUILD_ID);
    update_snapshot.status=(struct kui_app_status){.complete=true,.stopped=stopped,.errors=stopped?0u:1u};
    snprintf(update_snapshot.status.message,sizeof(update_snapshot.status.message),"%s",message);
    ++update_generation;
}
/* Same runtime bounds used at initial updater dispatch and menu re-entry.
 * arch_exec copies forward to KUI_RUNTIME_ADDRESS on main's own stack. */
static const char *update_runtime_handoff_refusal(uintptr_t source,size_t bytes,uintptr_t stack) {
    if(source<KUI_RUNTIME_ADDRESS || source>=0x8d000000u || (source&3u))
        return "GUI buffer is outside aligned main RAM";
    if(!bytes || (bytes&3u) || bytes>KUI_RUNTIME_MAX_BYTES)
        return "GUI payload exceeds the runtime staging limit";
    if(bytes>0x8d000000u-source)return "GUI payload extends beyond main RAM";
    if(stack<KUI_RUNTIME_ADDRESS+KUI_RUNTIME_MAX_BYTES+65536u || stack>=0x8d000000u ||
       source+bytes>stack-65536u)return "GUI buffer overlaps the reserved main-stack margin";
    return NULL;
}
/* Keep the actual refusal available to the disc page. This only classifies
 * the existing staging guards; it never enlarges the admitted RAM ranges. */
static const char *probe_handoff_refusal(uintptr_t source,size_t length,
        uintptr_t stack,bool disc,const void *payload) {
    if(source<KUI_RUNTIME_ADDRESS || source>=0x8d000000u || (source&3u))
        return "Source buffer is outside aligned main RAM";
    if(!length || (length&3u)) return "Payload length is empty or unaligned";
    if(length>0x8d000000u-source) return "Payload extends beyond main RAM";
    if(stack<=0x8c200000u) return "Main stack is outside its safe launch range";
    if(source+length>stack-65536u) return "Source buffer overlaps the reserved main-stack margin";
    if(disc) {
        struct kui_disc_launch_plan plan;
        if(!kui_disc_launch_validate(payload,length,&plan))
            return "Disc handoff packet or boot fingerprint was refused";
    } else if(length>KUI_IMAGE_RESIDENT_BLOB_OFFSET+KUI_IMAGE_RESIDENT_MAX_BYTES)
        return "Image-loader payload exceeds its staging limit";
    return NULL;
}
static struct kui_app_status disc_handoff_refusal_status(const char *reason,bool cancelled,
        uintptr_t source,size_t length,uintptr_t stack) {
    struct kui_app_status status={.complete=true,.stopped=cancelled,
        .errors=cancelled?0u:1u,.line_count=3u};
    snprintf(status.message,sizeof(status.message),"%s%s",cancelled?
        "Direct boot stopped before game handoff.":"Direct boot refused: ",cancelled?"":reason);
    snprintf(status.lines[0],KUI_APP_LINE_CAP,"Payload %lu bytes",(unsigned long)length);
    snprintf(status.lines[1],KUI_APP_LINE_CAP,"Source %08" PRIXPTR,source);
    snprintf(status.lines[2],KUI_APP_LINE_CAP,"Main stack %08" PRIXPTR,stack);
    return status;
}
static enum kui_shell_page probe_handoff_failure_page(bool disc) {
    return disc?KUI_SHELL_GD_PLAY:KUI_SHELL_DIAGNOSTICS;
}
#endif
static char lines[LOG_LINES][LINE_BYTES];
static unsigned line_head,line_count;
static bool log_truncated, busy, cancel_requested, saving_report;
static unsigned pending;
#if !KUI_BOOT_READONLY
static char report[LOG_LINES * LINE_BYTES + 256];
#endif
#ifndef KUI_SD_RUNTIME
static struct kui_boot_ui boot_ui;
static bool boot_worker_available,boot_attempt_cancelled;
static unsigned boot_attempt_previous,boot_held_navigation;
static uint64_t boot_last_draw,boot_repeat_at;
static uint64_t boot_draw_us;
static unsigned boot_draw_count;
#if KUI_SCI2_BOOT
static char boot_notice[128]="Left/Right selects a source. Power off before swapping cards.";
#else
static char boot_notice[128]="Ready to load K-UI. Choose a source or insert your card.";
#endif
#endif
/* The UI thread is main(). It shares the one CPU with the I/O worker, and a
 * full-screen software redraw plus vid_waitvbl (a busy-wait in this KOS) is a
 * lot of CPU. The cap below lets an operation trade screen updates for speed;
 * KUI_OPT_UI_FULL is the loop exactly as it always was. */
static kthread_t *ui_thread;
static volatile unsigned ui_hz_busy = KUI_OPT_UI_FULL;
void kui_ui_set_hz(unsigned hz) { ui_hz_busy = hz; }

/* Per-thread CPU time in ms from the scheduler. A running thread's current
 * slice is not in its total until the next switch, so add it here. */
static uint64_t cpu_ms(kthread_t *t, uint64_t now_ms) {
    uint64_t ms = thd_get_cpu_time(t);
    if(t == thd_get_current()) ms += now_ms - t->cpu_time.scheduled;
    return ms;
}
void kui_cpu_census_mark(struct kui_cpu_census *out) {
    irq_mask_t irq = irq_disable();   /* one consistent snapshot: no switch mid-sum */
    uint64_t ms = timer_ms_gettime64();
    kthread_t *self = thd_get_current();
    out->wall_us = timer_us_gettime64();
    out->worker_ms = cpu_ms(self, ms);
    out->ui_ms = ui_thread ? cpu_ms(ui_thread, ms) : 0;
    out->total_ms = thd_get_total_cpu_time() + (ms - self->cpu_time.scheduled);
    irq_restore(irq);
}
#ifdef KUI_SD_RUNTIME
static struct kui_capture_progress capture_status;
#if KUI_SCI2_RIPPER
static bool sci2_progress;
static unsigned verify_eta_kib;
static uint64_t verify_start_ms,verify_start_bytes;
struct frame_stats { uint32_t last_ms, count, longest_ms; };
static struct frame_stats rip_frames[3]; /* capture, verification, resume prefix */
#endif
static uint64_t rate_at,rate_bytes;
static unsigned rate_kib;
static uint64_t phase_started_ms, progress_updated_ms;
void kui_capture_status(void *ctx,const struct kui_capture_progress *p) {
    (void)ctx;mutex_lock(&lock);
    if(capture_status.phase!=p->phase || p->elapsed_ms<rate_at || p->done<rate_bytes) {
        rate_at=p->elapsed_ms;rate_bytes=p->done;rate_kib=0;
        phase_started_ms=timer_ms_gettime64();
#if KUI_SCI2_RIPPER
        verify_start_ms=p->elapsed_ms;
        verify_start_bytes=p->done;
        verify_eta_kib=0;
#endif
    } else if(p->elapsed_ms-rate_at>=1000) {
        rate_kib=(unsigned)((p->done-rate_bytes)*1000/(p->elapsed_ms-rate_at)/1024);
        rate_at=p->elapsed_ms;rate_bytes=p->done;
#if KUI_SCI2_RIPPER
        /* Keep the live speed responsive. Pair the first completed read
         * with its timestamp so it cannot bias the phase-wide estimate. */
        if(sci2_progress && (p->phase==KUI_VERIFYING || p->phase==KUI_PREFIX_CHECK))
            verify_eta_kib=(unsigned)((p->done-verify_start_bytes)*1000/
                                      (p->elapsed_ms-verify_start_ms)/1024);
#endif
    }
#if KUI_SCI2_RIPPER
    /* Only the worker reads the session. Publish with progress. */
    sci2_progress=kui_sci2_active();
#endif
    kui_capture_display_progress(&capture_display,p);
    capture_status=*p;progress_updated_ms=timer_ms_gettime64();mutex_unlock(&lock);
}
#endif

/* The caller holds lock. Row zero is the oldest retained line. Both the
 * index and line_head are below LOG_LINES, so at most one wrap is needed. */
static char *log_row(unsigned index) {
    unsigned slot=line_head+index;
    return lines[slot<LOG_LINES?slot:slot-LOG_LINES];
}

static void append_log_locked(const char *text) {
    size_t left=strlen(text);
    do {
        if(line_count==LOG_LINES) {
            if(++line_head==LOG_LINES)line_head=0;
            log_truncated=true;
        } else ++line_count;
        char *row=log_row(line_count-1u);
        size_t bytes=left<LINE_BYTES?left:LINE_BYTES-1u;
        memcpy(row,text,bytes);
        row[bytes]=0;
        text+=bytes;
        left-=bytes;
    } while(left);
}

/* Snapshot the visible rows before either renderer releases the lock. */
static unsigned log_window_locked(unsigned *scroll,unsigned rows,char visible[][LINE_BYTES],const char *out[]) {
    unsigned count=line_count<rows?line_count:rows;
    unsigned maximum=line_count-count;
    if(*scroll>maximum)*scroll=maximum;
    unsigned first=maximum-*scroll;
    for(unsigned i=0;i<count;i++) {
        strcpy(visible[i],log_row(first+i));
        out[i]=visible[i];
    }
    return count;
}

void kui_log(const char *format, ...) {
    char text[256];
    va_list args;
    va_start(args, format); vsnprintf(text, sizeof(text), format, args); va_end(args);
    mutex_lock(&lock);
#ifdef KUI_SD_RUNTIME
    if(observing_capture) kui_capture_display_log(&capture_display,text);
    if(strstr(text,"DMA stays off until reboot")) dma_degraded=true;
    /* Presentation latch only. The drive adapter owns the actual poisoned
     * state; no UI action clears it or retries an aborted command. */
    if((!strncmp(text,"CMD ",4) && strstr(text," ABORT FAILED: RESET REQUIRED")) ||
        strstr(text," GUARD CORRUPTION: RESET REQUIRED"))
    {
        drive_reset_required=true;
        disc_snapshot.title[0]=0;
        disc_snapshot.state=KUI_DISC_IDENTITY_RESET_REQUIRED;
    }
#endif
    append_log_locked(text);
    mutex_unlock(&lock);
}
bool kui_cancelled(void) {
    mutex_lock(&lock);
    bool requested = cancel_requested;
    mutex_unlock(&lock);
    return requested;
}

#if !KUI_BOOT_READONLY
static void save_report(const char *trigger,const char *outcome,bool automatic) {
#if KUI_SCI2_RIPPER
    if(kui_sci2_storage_blocked()) {
        report_unavailable();
        return;
    }
#endif
    /* A new B press can cancel saving. The earlier capture Stop must not
     * suppress its own report. Keep busy set until all report I/O has ended. */
    mutex_lock(&lock);
#if KUI_SCI2_BOOT
    if(cancel_requested) {mutex_unlock(&lock);return;}
#else
    if(automatic) cancel_requested=false;
#endif
    saving_report=true;
    mutex_unlock(&lock);
#ifdef KUI_SD_RUNTIME
    kui_memory_log("save log");
    kui_music_log_stats("save log");
#if KUI_SCI2_STORAGE_GUI
    struct kui_sci_audit totals;
    kui_sci_audit_copy(&totals);
    kui_log("SCI since boot: opens %lu reads %lu writes %lu",
        (unsigned long)totals.opens,(unsigned long)totals.reads,(unsigned long)totals.writes);
    kui_log("SCI since boot: ID %lu sync %lu",(unsigned long)totals.identities,(unsigned long)totals.syncs);
#endif
#endif
    char path[96]={0};enum kui_report_result result=KUI_REPORT_FAILED;
#ifdef KUI_SD_RUNTIME
    struct kui_storage_session card={0};
    if(!kui_storage_session_open_media(&card,true)) {
#else
    if(kui_sd_connect()) {
#endif
        mutex_lock(&lock);
        size_t used=(size_t)snprintf(report,sizeof(report),
            KUI_RELEASE_SHORT " " KUI_ROLE " %s\nLog truncated: %s\nReport trigger: %s\nOperation result: %s\n",
            KUI_BUILD_ID,log_truncated?"YES":"no",trigger,outcome);
#ifdef KUI_SD_RUNTIME
        used+=(size_t)snprintf(report+used,sizeof(report)-used,
            "DMA failure latch: %s\n",dma_degraded?
            "SET; PIO remains usable; reboot to restore DMA":"not observed this boot");
#endif
        /* Whole rows only. A log full of full-width rows and the longest
         * header do not fit together; the length must stay in the buffer. */
        for(unsigned i=0;i<line_count;i++) {
            const char *line=log_row(i);
            size_t bytes=strlen(line);
            if(bytes+1u>=sizeof(report)-used) break;
            memcpy(report+used,line,bytes);used+=bytes;report[used++]='\n';
        }
        mutex_unlock(&lock);
        result=kui_report_save(report,used,path,kui_log,kui_cancelled);
#ifdef KUI_SD_RUNTIME
        if(kui_storage_session_close(&card)) result=KUI_REPORT_FAILED;
#else
        kui_sd_disconnect();
#if KUI_SCI2_BOOT
        if(kui_boot_storage_halted()) result=KUI_REPORT_FAILED;
        else if(result==KUI_REPORT_SAVED && !kui_boot_verify_report(path,report,used)) {
            kui_log("Report readback not verified. Check the file before relying on it.");
            result=KUI_REPORT_FAILED;
        }
#endif
#endif
    }
#if KUI_SCI2_RIPPER
    if(kui_sci2_storage_blocked()) report_unavailable();
    else {
        mutex_lock(&lock);
        if(result==KUI_REPORT_SAVED)
            snprintf(report_notice,sizeof(report_notice),"Saved %.80s",path+2);
        else snprintf(report_notice,sizeof(report_notice),"No log saved. %s",
            result==KUI_REPORT_STOPPED?"Save cancelled.":"SD save failed.");
        mutex_unlock(&lock);
    }
    if(!report_blocked)
#endif
    {
#if KUI_MEASURE_PROGRAM
        if(result==KUI_REPORT_SAVED) kui_measure_saved(path+2);
#endif
        if(result==KUI_REPORT_SAVED) kui_log("Report saved: %s",path+2);
        else {
#if KUI_SCI2_BOOT
            kui_log("Report save %s.",result==KUI_REPORT_STOPPED?"cancelled":"FAILED");
            if(automatic) kui_log("Benchmark result remains: %s",outcome);
#else
            kui_log("Report save %s; diagnostics Y can retry.",result==KUI_REPORT_STOPPED?"cancelled":"FAILED");
            if(automatic) kui_log("Capture result remains: %s",outcome);
#endif
        }
    }
#ifdef KUI_SD_RUNTIME
    if(result!=KUI_REPORT_SAVED)salvage_session_forget();
    salvage_session_observe_errors();
#endif
    mutex_lock(&lock);saving_report=false;mutex_unlock(&lock);
}
#endif
#if KUI_MEASURE_PROGRAM
/* The card part is saved before the drive is touched: a drive that does not
 * let go of a command halts the card too, and nothing could be saved then. */
static void measure_operation(void) {
    const unsigned device=kui_storage_selected();
    bool good=kui_measure_card(device);
    kui_sd_set_params(device,true);
#if KUI_PACK_TIMES
    /* src/packtime: the same way to start and save, and no disc. */
    save_report("compressed sector times",good?"complete":"incomplete",true);
#else
    save_report("boot disc measuring, first part",good?"complete":"incomplete",true);
    if(kui_cancelled() || kui_boot_storage_halted()) return;
    good&=kui_measure_disc();
    kui_sd_set_params(device,true);
    save_report("boot disc measuring",good?"complete":"incomplete",true);
#endif
}
#endif
#ifdef KUI_SD_RUNTIME
/* Only call after the failed app has released its optical buffers and SD
 * ownership. This keeps the original GD Play message/range visible while the
 * usual report writer preserves the detailed read log. A successful boot
 * must never acquire storage again after its checked drive handoff. */
static void disc_launch_failure_report(const char *trigger,const struct kui_app_status *status) {
    if(!status || !status->complete || status->passed || status->stopped || !status->errors) return;
    kui_log("GD Play failure: %s",status->message);
    for(unsigned i=0u;i<status->line_count && i<KUI_APP_LINES;i++)
        kui_log("  %s",status->lines[i]);
    kui_log("Saving GD Play failure report automatically; B cancels report save.");
    save_report(trigger,status->message,true);
}
#endif
#ifdef KUI_SD_RUNTIME
static void draw_shell(void);
static void theme_first_frame(bool mounted);
/* Before the worker starts, the UI owns this initial mount. Paint the selected
 * splash first, then finish the usual capture preferences on that same mount. */
static void settings_operation(bool save,bool first_frame) {
    struct kui_settings value;
    mutex_lock(&lock); value = settings_pending; mutex_unlock(&lock);
    if(!save) kui_settings_default(&value);
    bool ok = false, destination_ok = false;
    char root[KUI_DEST_ROOT_CAP];
    kui_destination_default(root);
    kui_sd_set_params(first_frame?kui_storage_selected():KUI_STORAGE_AUTO,true);
    FATFS fs;
    struct kui_storage_session card={0};
    bool connected=!kui_storage_session_open_media(&card,save);
    bool mounted=connected && kui_mount(&fs,kui_log);
    if(first_frame) theme_first_frame(mounted);
    if(mounted) {
        ok = !kui_cancelled() && (save ? kui_settings_save(&value, kui_log)
                                      : kui_settings_load(&value, kui_log));
        if(!save) destination_ok = !kui_cancelled() && kui_destination_load(root, kui_log);
    }
    if(kui_storage_session_close(&card)) ok=destination_ok=false;
    mutex_lock(&lock);
    if(ok) { settings_current = value; ++settings_generation; }
    if(!save) {
        destination_ready = destination_ok;
        if(destination_ok) strcpy(destination_current, root);
        destination_result = destination_ok ? 1 : 3;
        snprintf(destination_note, sizeof(destination_note), "%s",
            destination_ok ? "" : "Destination unavailable. Browse and save a folder to retry.");
        ++destination_generation;
    }
    snprintf(settings_note, sizeof(settings_note), "%s", ok ?
        (save ? "Preferences saved to storage." : "Preferences loaded; bench.cfg may override capture.") :
        (save ? "Save not confirmed; reopen Settings to check the card." :
                "Could not load preferences. See Diagnostics."));
    mutex_unlock(&lock);
    kui_log("Settings %s: %s", save ? "save" : "load", ok ? "complete" : "failed or stopped");
}
/* The codec is loaded before metadata inspection on the same storage worker.
 * Menu callbacks only publish or copy these values. */
static bool game_launch_settings_load(const char *path,
                                      struct kui_game_launch_settings *value,bool *found) {
    *found=false;
    kui_game_launch_settings_default(value);
    if(kui_cancelled()) return false;
    bool ok=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        char key[KUI_GAMES_FILE_CAP];
        if(!kui_cancelled() && kui_games_library_settings_path(path,key,kui_log))
            ok=kui_game_launch_settings_lookup(key,value,found,kui_log);
        if(!kui_games_storage_done(ok || kui_cancelled())) ok=false;
    }
    if(!ok) {kui_game_launch_settings_default(value);*found=false;}
    return ok;
}
static bool game_launch_settings_write(const char *path,const struct kui_game_launch_settings *value) {
    bool ok=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(!kui_cancelled() && kui_game_launch_settings_valid(value) &&
       kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        /* Once begun, the bounded save finishes sync, close and verify
         * before the worker admits another storage operation. */
        char key[KUI_GAMES_FILE_CAP];
        if(!kui_cancelled() && kui_games_library_settings_path(path,key,kui_log))
            ok=kui_game_launch_settings_save(key,value,kui_log);
        if(!kui_games_storage_done(ok || kui_cancelled())) ok=false;
    }
    return ok;
}
static void game_launch_settings_publish_save(const char *path,bool ok) {
    mutex_lock(&lock);
    snprintf(games_launch_result_path,sizeof(games_launch_result_path),"%s",path);
    games_launch_saved=ok;++games_launch_result_generation;
    mutex_unlock(&lock);
}
static void game_launch_settings_save(void) {
    char path[KUI_GAMES_FILE_CAP];struct kui_game_launch_settings value;
    mutex_lock(&lock);
    memcpy(path,games_launch_path_pending,sizeof(path));value=games_launch_settings_pending;
    mutex_unlock(&lock);
    game_launch_settings_publish_save(path,game_launch_settings_write(path,&value));
}
/* Independent system preferences: capture choices stay in the ripper record. */
/* Requires lock. A snapshot showing the newest song step applied by the
 * audio service ends that request; anything else leaves it to the worker. */
static void music_snapshot_store(const struct kui_music_status *status) {
    music_snapshot=*status;
    if(music_requested>=0 && status->selected_request==music_request_generation &&
       status->current_index==(unsigned)music_requested) music_requested=-1;
}
static void publish_music(void) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    mutex_lock(&lock); music_snapshot_store(&status); mutex_unlock(&lock);
}
/* Routine UI publication must not wait for Ogg decoding or a G2 stream
 * transfer. Those run under audio_lock; controls still take fresh snapshots
 * through publish_music/status_copy when their result requires one. */
static void publish_music_if_ready(void) {
    struct kui_music_status status;
    if(!kui_music_status_try_copy(&status)) return;
    mutex_lock(&lock);music_snapshot_store(&status);mutex_unlock(&lock);
}
/* Requires lock. The first words of the reason, for the place of the song's
 * title; empty unless music is on and something keeps it from playing. */
static void music_silent_reason(char *out,size_t size) {
    const struct kui_music_status *s=&music_snapshot;
    bool silent=s->problem && s->enabled && s->volume && !s->playing;
    snprintf(out,size,"%.*s",silent?(int)strcspn(s->message,";"):0,s->message);
}
/* Free the cached menu songs for a launch, and ask for the current song again
 * in case the launch is refused. A disc launch frees them before preparation.
 * An SD launch frees them only when its whole-program check finds no block
 * the size of the program: with 2.5 MB of songs held, a 4.9 MB program did
 * not fit (docs/cdda-ab-r3-port.md). */
/* Defined with the whole-program check (src/apps/games_native_cache.inc);
 * declared here, not in include/kui/games_retail.h, which is a reader input. */
void kui_games_retail_set_memory_release(void (*release)(void));
static void launch_release_menu_memory(const char *before,const char *after) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    kui_memory_log(before);
    /* The single worker has cancelled any idle preload. Clear drains the
     * audio callback before freeing cached songs/decoder allocations. */
    kui_music_clear_cache();publish_music();
    mutex_lock(&lock);
    music_cache_attempted=0;
    music_requested=status.enabled && status.loaded && status.current_index<KUI_MUSIC_TRACKS?
        (int)status.current_index:-1;
    ++music_request_generation;
    mutex_unlock(&lock);
    kui_memory_log(after);
}
static void disc_launch_release_menu_memory(void) {
    launch_release_menu_memory("physical disc preload before menu cache release",
        "physical disc preload after menu cache release");
}
static void games_launch_release_menu_memory(void) {
    launch_release_menu_memory("SD game preparation before menu cache release",
        "SD game preparation after menu cache release");
}
static void configure_music(struct kui_system_settings value,bool volume_only,bool resume) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    /* Playing a file can enable music for this session even when the next
     * boot defaults to silence. A gain edit must not change that choice. */
    if(volume_only) value.music_enabled=status.enabled;
    if(!value.music_enabled || !value.music_volume) {
        /* Y on Home passes through Off, so a folder waits for the next level. */
        mutex_lock(&lock);bool folder=music_folder_on();
        music_requested=-1;++music_request_generation;
        if(folder) music_folder.generation=music_request_generation;
        mutex_unlock(&lock);
    }
    kui_music_set_config(value.music_enabled,value.music_volume);
    if(value.music_enabled && value.music_volume && (!volume_only || !status.volume) &&
       !status.loaded && !kui_cd_audio_owns_drive()) {
        mutex_lock(&lock);
        if(music_requested<0 && !music_folder_waiting() && status.next_index<KUI_MUSIC_TRACKS) {
            music_requested=(int)status.next_index;
            ++music_request_generation;
        }
        mutex_unlock(&lock);
    }
    /* Only Home volume cycling or a real off-to-on change resumes a song. */
    if(value.music_enabled && value.music_volume && (resume || !status.enabled) && status.loaded && !kui_cd_audio_owns_drive())
        kui_music_resume();
    kui_cd_audio_set_volume(value.music_enabled?value.music_volume:0);
    publish_music();
}
/* Background cache reads still belong to this I/O worker. Yield the card as
 * soon as a foreground action arrives; audio itself only reads cached RAM. */
static bool music_preload_cancelled(void) {
    mutex_lock(&lock);
    bool stop=busy || pending || video_preview || cancel_requested;
    mutex_unlock(&lock);
    return stop;
}
/* A missing or damaged recording is passed over at once. Anything else (a
 * card error, not enough RAM) may be over in a moment: the same song is tried
 * three times, 5 and then 15 seconds apart, and then passed over. If the song
 * after it fails as well, the fault is not in one file: the worker stops
 * asking until there is a new request. Returns true to ask again. */
#define MUSIC_SONG_TRIES 3u
#define MUSIC_TRIES (MUSIC_SONG_TRIES+1u)
static bool music_retry_waiting(void) {
    return music_cache_attempted && music_cache_attempted<MUSIC_SONG_TRIES && timer_ms_gettime64()<music_retry_at;
}
static bool music_read_failed(unsigned index) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    if((status.missing_mask|status.invalid_mask)>>index&1u) return false;
    if(++music_cache_attempted<MUSIC_SONG_TRIES) {
        music_retry_at=timer_ms_gettime64()+(music_cache_attempted==1u?5000u:15000u);
        return true;
    }
    if(music_cache_attempted==MUSIC_SONG_TRIES) kui_music_skip(index);
    kui_log("Music: gave up on %s after %u failed reads in a row",kui_music_track_name(index),music_cache_attempted);
    return false;
}
static int next_after_missing(unsigned wanted) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    unsigned bad=status.missing_mask|status.invalid_mask|status.skipped_mask;
    if(!(bad>>wanted&1u)) return -1;
    unsigned next=kui_music_next_index_in(&status,wanted,1);
    return next<KUI_MUSIC_TRACKS && !(bad>>next&1u)?(int)next:-1;
}
/* Read a song through the Games storage session when it is open, so a
 * preload does not unmount the card under Games browsing; otherwise the music
 * service connects, mounts and releases the card itself, as before. */
static bool music_cache(unsigned index) {
    if(kui_games_storage_active() && kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        bool ok=kui_music_cache_menu_mounted(index,music_preload_cancelled);
        if(!ok && !music_preload_cancelled()) {
            /* Missing and rejected recordings do not imply a card fault.
             * On unexplained errors start with a fresh connection. */
            struct kui_music_status status;kui_music_status_copy(&status);
            if(!((status.missing_mask|status.invalid_mask)>>index&1u)) (void)kui_games_storage_release();
        }
        return ok;
    }
    (void)kui_games_storage_release();
    return kui_music_cache_menu(index,music_preload_cancelled);
}
/* A song that was chosen has started: its folder follows it. */
static void music_folder_begin(void) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    mutex_lock(&lock);
    memset(&music_folder,0,sizeof(music_folder));
    const char *slash=strrchr(music_path_pending,'/');
    if(status.current_index==KUI_MUSIC_CUSTOM_INDEX && music_requested<0 && slash) {
        snprintf(music_folder.root,sizeof(music_folder.root),"%.*s",
            slash==music_path_pending?1:(int)(slash-music_path_pending),music_path_pending);
        snprintf(music_folder.name,sizeof(music_folder.name),"%.*s",KUI_DEST_NAME_CAP-1,slash+1);
        music_folder.seed=(uint32_t)timer_ms_gettime64();
        music_folder.generation=music_request_generation;
    }
    mutex_unlock(&lock);
}
/* One read of the folder: a step to another song, or the name of the next. */
static bool music_folder_look(bool shuffle) {
    char found[KUI_DEST_NAME_CAP];unsigned songs;
    mutex_lock(&lock);int step=music_folder.step;mutex_unlock(&lock);
    bool ok=kui_music_folder_next(music_folder.root,music_folder.name,step<0,shuffle,music_folder.seed,
        found,&songs,music_preload_cancelled);
    mutex_lock(&lock);
    if(ok) {
        music_folder.songs=songs;
        if(!step) {strcpy(music_folder.next,found);music_folder.known=true;}
        else if(found[0]) {
            strcpy(music_folder.name,found);
            music_folder.back=step<0;music_folder.load=true;music_folder.known=false;
            music_folder.step-=step<0?-1:1;
        } else {
            music_folder.step=0;music_folder.load=false;
            music_folder.next[0]=0;music_folder.known=true;
        }
    }
    mutex_unlock(&lock);
    return ok;
}
static bool music_folder_cancelled(void) {
    mutex_lock(&lock);
    bool stop=busy || pending || video_preview || cancel_requested || !music_folder_on() || music_folder.step;
    mutex_unlock(&lock);
    return stop;
}
/* False only for a fault of the card or the RAM. */
static bool music_folder_load(void) {
    char path[KUI_DEST_ROOT_CAP];bool unplayable=false;
    bool ok=kui_destination_join(path,music_folder.root,music_folder.name) &&
        kui_music_load_alone(path,music_folder.name,music_folder_cancelled,&unplayable);
    bool stopped=!ok && music_folder_cancelled();
    struct kui_music_status status;kui_music_status_copy(&status);
    mutex_lock(&lock);
    bool on=music_folder_on();
    if(ok) {
        music_folder.load=music_folder.known=false;
        music_folder.loops=music_folder.skipped=0;music_cache_attempted=0;
    } else if(!stopped && unplayable) {
        /* Say why on the Music page and go on in the same direction. */
        player_status=(struct kui_app_status){.complete=true};
        snprintf(player_status.message,sizeof(player_status.message),"%.*s. Skipped %.60s",
            (int)strcspn(status.message,";:"),status.message,music_folder.name);
        if(++music_folder.skipped<music_folder.songs) music_folder.step=music_folder.back?-1:1;
        else {
            music_folder.root[0]=0;
            snprintf(player_status.message,sizeof(player_status.message),"No other song in this folder can be played.");
        }
    }
    mutex_unlock(&lock);
    /* Stop, or another choice, came while the last bytes were read. */
    if(ok && !on) kui_music_pause();
    return ok || stopped || unplayable;
}
/* The card did not answer, or the RAM is short. While the old song still
 * plays, the end of its next round is soon enough to ask again. With no song
 * left, the rule for K-UI's own songs holds. Three tries pass over a song. */
static void music_folder_failed(void) {
    struct kui_music_status status;kui_music_status_copy(&status);
    mutex_lock(&lock);
    bool loading=music_folder.load && !music_folder.step;
    if(loading || !status.loaded) ++music_cache_attempted;
    if(loading && !(music_cache_attempted%MUSIC_SONG_TRIES)) music_folder.step=music_folder.back?-1:1;
    else if(status.loaded) {
        strcpy(music_folder.next,loading?music_folder.name:"");
        music_folder.load=false;music_folder.step=0;music_folder.known=true;
    } else if(music_cache_attempted<MUSIC_SONG_TRIES)
        music_retry_at=timer_ms_gettime64()+(music_cache_attempted==1u?5000u:15000u);
    else music_folder.root[0]=0;
    mutex_unlock(&lock);
}
/* A song changes only as it ends. If the worker is busy just then, the song
 * plays once more and the change waits for its next end. */
#define MUSIC_FOLDER_END_MS 3000u
/* Returns true while a folder plays. */
static bool music_folder_work(const struct kui_music_status *status) {
    bool shuffle=status->mode==KUI_MUSIC_SHUFFLE;
    mutex_lock(&lock);
    if(!music_folder_on()) {mutex_unlock(&lock);return false;}
    if(music_folder.shuffled!=shuffle) {music_folder.shuffled=shuffle;music_folder.known=false;}
    if(!music_folder_waiting() && status->mode!=KUI_MUSIC_REPEAT && status->playing &&
       status->loops!=music_folder.loops && status->elapsed_ms<MUSIC_FOLDER_END_MS) {
        music_folder.loops=status->loops;music_folder.back=false;
        /* With no other song, look for one that has been added since. */
        if(music_folder.next[0]) {strcpy(music_folder.name,music_folder.next);music_folder.load=true;}
        else music_folder.known=false;
    }
    bool work=music_folder_waiting() || !music_folder.known;
    mutex_unlock(&lock);
    if(!work) return true;
    /* One card session, Games' own if it is open, for the song and the look
     * at what follows it. */
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool ok=kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK;
    while(ok && music_folder.step && !music_preload_cancelled()) ok=music_folder_look(shuffle);
    if(ok && music_folder.load) ok=music_folder_load();
    if(ok && !music_folder.known && !music_folder.load && !music_folder.step) ok=music_folder_look(shuffle);
    bool stopped=music_preload_cancelled();
    if(!kui_games_storage_done(ok || stopped)) ok=false;
    if(!ok && !stopped) music_folder_failed();
    publish_music();
    return true;
}
static void music_idle_work(void) {
    if(kui_cd_audio_owns_drive() || music_preload_cancelled()) return;
    struct kui_music_status status;
    kui_music_status_copy(&status);
    mutex_lock(&lock);
    int wanted=music_requested;
    unsigned generation=music_request_generation;
    mutex_unlock(&lock);
    if(!status.enabled || !status.volume) return;
    static unsigned seen_generation;
    if(seen_generation!=generation) {seen_generation=generation;music_cache_attempted=0;}
    if(music_retry_waiting() || music_folder_work(&status)) return;
    if(wanted>=0) {
        /* A retained custom selection is RAM-only. Never feed it into
         * the bundled filename lookup, even if the mailbox is still pending. */
        bool cached=(unsigned)wanted<=KUI_MUSIC_CUSTOM_INDEX &&
            (status.cached_mask&(1u<<(unsigned)wanted));
        bool ok=cached || ((unsigned)wanted<KUI_MUSIC_TRACKS && music_cache((unsigned)wanted));
        if(!music_preload_cancelled()) {
            bool again=!ok && (unsigned)wanted<KUI_MUSIC_TRACKS && music_read_failed((unsigned)wanted);
            int retry=ok?-1:again?wanted:music_cache_attempted<MUSIC_TRIES?next_after_missing((unsigned)wanted):-1;
            mutex_lock(&lock);
            if(generation==music_request_generation) {
                if(ok) kui_music_select_cached((unsigned)wanted);
                music_requested=retry;
                if(ok) music_cache_attempted=0;
            }
            mutex_unlock(&lock);
        }
    } else if(status.playing && status.current_index<KUI_MUSIC_TRACKS && status.next_index<KUI_MUSIC_TRACKS) {
        /* The next song has priority. Only the six short originals can
         * be kept as a whole set. Successful preloads remain eligible
         * after eviction. Failed reads never spin on a busy or bad card. */
        if(music_cache_attempted>=MUSIC_TRIES) return;
        unsigned skip=status.cached_mask|status.missing_mask|status.invalid_mask|status.skipped_mask;
        unsigned index=status.next_index;
        if(skip&(1u<<index)) {
            /* Avoid eviction churn with a large custom song or a mixed
             * library. A missing required successor is always reconsidered
             * after eviction, even if previously cached speculatively. */
            if(!status.adpcm || status.mode==KUI_MUSIC_REPEAT || status.collection==KUI_MUSIC_ALL ||
               status.cache_bytes>3u*1024u*1024u ||
               status.current_index>=KUI_MUSIC_CLASSIC || (status.cached_mask&(1u<<KUI_MUSIC_CUSTOM_INDEX))) return;
            for(index=0;index<KUI_MUSIC_CLASSIC && (skip&(1u<<index));index++) {}
            if(index==KUI_MUSIC_CLASSIC) return;
        }
        bool ok=music_cache(index);
        if(ok) music_cache_attempted=0;
        else if(!music_preload_cancelled()) (void)music_read_failed(index);
    } else return;
    publish_music();
}
/* No song has loaded yet (start-up, or after a launch freed the songs) and
 * one is asked for. */
static bool music_first_song_pending(void) {
    struct kui_music_status status;
    kui_music_status_copy(&status);
    mutex_lock(&lock);bool wanted=music_requested>=0;mutex_unlock(&lock);
    return wanted && !status.loaded && status.enabled && status.volume;
}
static void music_playlist_changed(void) {
    struct kui_music_status s;
    kui_music_status_copy(&s);
    /* Apply may change the music while a song is playing. A stopped
     * player or a custom track stays under the listener's control. */
    mutex_lock(&lock);
    music_cache_attempted=0;
    if(s.playing && s.current_index<KUI_MUSIC_TRACKS &&
       ((s.collection==KUI_MUSIC_NEXT && s.current_index<KUI_MUSIC_CLASSIC) ||
        (s.collection==KUI_MUSIC_ORIGINAL && s.current_index>=KUI_MUSIC_CLASSIC))) {
        unsigned next=kui_music_next_index_in(&s,KUI_MUSIC_CUSTOM_INDEX,1);
        if(next<KUI_MUSIC_TRACKS) {
            music_requested=(int)next;
            ++music_request_generation;
        }
    }
    mutex_unlock(&lock);
    publish_music();
}
/* Trigger controls never touch the card and never wait for the audio thread,
 * which may be decoding. A cached song is selected by the audio service at its
 * next poll; an uncached one waits for idle storage ownership. Steps continue
 * from the newest request, which newer presses replace. */
static void music_step(int direction) {
    mutex_lock(&lock);
    if(!music_snapshot.enabled || !music_snapshot.volume) {mutex_unlock(&lock);return;}
    /* A folder of the owner's songs steps in itself, unless it has only one. */
    if(music_folder_on() && (music_folder_waiting() || !music_folder.known || music_folder.next[0])) {
        if(music_folder.step*direction<99) music_folder.step+=direction;
        music_cache_attempted=0;
        mutex_unlock(&lock);
        return;
    }
    unsigned index=music_requested>=0?(unsigned)music_requested:music_snapshot.current_index;
    unsigned wanted=kui_music_next_index_in(&music_snapshot,index,direction);
    music_requested=(int)wanted;
    unsigned generation=++music_request_generation;
    if(!generation) generation=++music_request_generation;
    mutex_unlock(&lock);
    /* Even an uncached step supersedes the previous request. The audio
     * service only tries RAM. The worker still owns every file read. */
    kui_music_request_select(wanted,generation);
    publish_music_if_ready();
}
#include "theme_runtime.inc"
static void restore_menu_music(void) {
    kui_music_init(kui_log);
    kui_music_set_playlist(theme_saved_bundle.settings.music_collection,theme_saved_bundle.settings.music_mode);
    configure_music(system_current,false,false);
}
#include "theme_startup_draw.inc"

/* A Home volume command is already audible before its best-effort write.
 * Publish it to the settings editors only once the card confirms the save. */
static void system_transfer(bool save,const struct kui_system_settings *live_volume) {
    static bool scan_log_shown;
    struct kui_system_settings value;
    bool legacy_memory;
    mutex_lock(&lock);
    value=live_volume?*live_volume:system_pending;legacy_memory=settings_current.show_memory;
    mutex_unlock(&lock);
    if(!save) kui_system_settings_default(&value);
    /* The first worker read also supplies the Games cursor and VMU hub
     * preference. Both are read-only. Publish only after this same card
     * has passed the final identity check and has been released. */
    const bool startup=!save && !startup_finished;
    struct kui_games_selection last;
    bool selection_ok=false,preference_ok=false,enabled=false;
    unsigned slot=0;
    bool ok=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    if(!kui_storage_session_open_media(&card,save)) {
        FATFS fs;
        if(kui_mount(&fs,kui_log)) {
            if(!save && !scan_log_shown) {
                kui_games_scan_log_show(kui_log);scan_log_shown=true;
            }
            ok=!kui_cancelled() && (save?kui_system_settings_save(&value,kui_log):
                kui_system_settings_load(&value,legacy_memory,kui_log));
            if(startup) {
                theme_startup_load();
                selection_ok=!kui_cancelled() && kui_games_selection_load(&last,kui_log);
                if(selection_ok && !kui_cancelled() && !kui_cd_audio_owns_drive())
                    preference_ok=kui_vmu_emulation_settings_load_full(&enabled,&slot,kui_log);
            }
        }
        if(kui_storage_session_close(&card)) ok=selection_ok=preference_ok=false;
    }
    mutex_lock(&lock);
    if(startup) {
        if(!selection_ok) kui_games_selection_default(&last);
        games_selection_loaded=games_selection_requested=last;++games_selection_generation;
        games_selection_saved=games_selection_request;
        if(preference_ok && (!shell.vmu_emulation_generation ||
            (shell.vmu_emulation_background && shell.vmu_emulation_generation==1u))) {
            vmu_tools_preference.generation=shell.vmu_emulation_generation;
            vmu_tools_preference.ok=true;vmu_tools_preference.enabled=enabled;vmu_tools_preference.slot=slot;
            vmu_tools_warm_ready=!shell.vmu_emulation_generation;
        }
    }
    bool volume_only=save && value.music_enabled==system_current.music_enabled;
    bool apply_audio=!live_volume && (!volume_only || value.music_volume!=system_current.music_volume);
    if(ok) {system_current=value;system_loaded=true;}
    system_ok=ok;++system_generation;
    system_feedback=ok?KUI_SYSTEM_CONFIRMED:live_volume?KUI_SYSTEM_NOTICE:save?KUI_SYSTEM_SAVE_FAILED:KUI_SYSTEM_LOAD_FAILED;
    snprintf(system_note,sizeof(system_note),"%s",ok?
        (save?"System preferences saved.":"System preferences loaded."):
        live_volume?"Music volume applied. Preferences not saved to SD.":
        save?"Save not confirmed. See Diagnostics.":"Settings could not be loaded. See Diagnostics.");
    mutex_unlock(&lock);
    if(ok && apply_audio) configure_music(value,volume_only,false);
    kui_log("System settings %s: %s",save?"save":"load",ok?"complete":"failed or stopped");
}
static void system_operation(bool save) {system_transfer(save,NULL);}
static void app_progress(const struct kui_app_status *status) {
    mutex_lock(&lock);
    if(active_app==19) memory_test_status=*status;
    else if(active_app==20 || active_app==45) network_test_status=*status;
    else if((active_app>=41 && active_app<=43) || active_app==87 || active_app==88) maintenance_status=*status;
    else if(active_app>=84 && active_app<=86) vmu_image_snapshot.status=*status;
    else if(active_app>=123 && active_app<=125) vmu_virtual_status=*status;
    else if(active_app==89 || active_app==90) vmu_bulk_snapshot.status=*status;
    else if(active_app==91 || active_app==92) vmu_import_snapshot.status=*status;
    else if(active_app==93 || active_app==101) vmu_collection_snapshot.status=*status;
    else if(active_app==94 || active_app==95) vmu_collection_copy_snapshot.status=*status;
    else if(active_app==98) vmu_wizard_snapshot.status=*status;
    else if(active_app==119) disc_cards_snapshot.status=*status;
    else if(active_app==120) {
        /* Only the worker result confirms activation and release of storage. */
        if(!status->complete || !status->passed)update_snapshot.status=*status;
    }
    else if(active_app==24) player_status=*status;
    else if(active_app==31) vmu_backups.status=*status;
    else vmu_snapshot.status=*status;
    mutex_unlock(&lock);
}
/* Global launch preference only. A write finishes its small durable record
 * even if Stop arrives during publication, then the view reports what the
 * card actually confirms. No running game or VMU image is changed here. */
static void vmu_emulation_operation(bool save) {
    bool enabled=true,ok=false,stopped=false,write_unconfirmed=false;
    unsigned slot=KUI_GAME_VMU_SLOT_A2;
    char note[128]={0};
    snprintf(note,sizeof(note),"Cannot read the VMU emulation setting; refresh to retry.");
    if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        ok=kui_vmu_emulation_settings_load_full(&enabled,&slot,kui_log);
        if(ok && save) {
            if(kui_cancelled()) {
                stopped=true;snprintf(note,sizeof(note),"Setting change stopped; saved choice retained.");
            } else {
                ok=vmu_emulation_slot_change?
                    kui_vmu_emulation_settings_save_slot(vmu_emulation_slot_requested,kui_log):
                    kui_vmu_emulation_settings_save(vmu_emulation_requested,kui_log);
                if(ok) {
                    if(vmu_emulation_slot_change) slot=vmu_emulation_slot_requested;
                    else enabled=vmu_emulation_requested;
                }
                else {
                    write_unconfirmed=true;
                    ok=kui_vmu_emulation_settings_load_full(&enabled,&slot,kui_log);
                    snprintf(note,sizeof(note),ok?"Write was not confirmed; current saved setting reloaded.":
                        "Setting change was not confirmed; refresh before trying again.");
                }
            }
        }
        if(!kui_games_storage_release()) {
            ok=false;snprintf(note,sizeof(note),"Could not release storage; refresh to confirm the setting.");
        } else if(ok && !stopped && !write_unconfirmed)
            snprintf(note,sizeof(note),"Virtual VMU %s; disc slot %s. Applies on next launch.",enabled?"On":"Off",
                slot==KUI_GAME_VMU_SLOT_A1?"A1":"A2");
    }
    mutex_lock(&lock);
    vmu_emulation_enabled=enabled;vmu_emulation_ok=ok;vmu_emulation_stopped=stopped;
    vmu_emulation_slot=slot;
    memcpy(vmu_emulation_note,note,sizeof(vmu_emulation_note));
    vmu_emulation_result=vmu_emulation_request;++vmu_emulation_generation;
    mutex_unlock(&lock);
}
static void disc_region_operation(bool save) {
    bool enabled=true,ok=false,stopped=kui_cancelled();char note[128]={0};
    if(stopped) snprintf(note,sizeof(note),"Preference operation stopped; reload to confirm.");
    else if(save) {
        ok=kui_disc_region_save(disc_region_requested,kui_log,kui_cancelled);
        if(ok) {
            enabled=disc_region_requested;
            snprintf(note,sizeof(note),"Region-free %s. Applies to the next K-UI boot.",enabled?"On":"Off");
        } else {
            stopped=kui_cancelled();
            ok=!stopped && kui_disc_region_menu_load(&enabled,kui_log,kui_cancelled);
            snprintf(note,sizeof(note),ok?"Write not confirmed; the current saved choice was reloaded.":
                stopped?"Preference operation stopped; reload to confirm.":"Could not confirm region-free setting; X Reload to retry.");
        }
    } else {
        ok=kui_disc_region_menu_load(&enabled,kui_log,kui_cancelled);
        if(ok) snprintf(note,sizeof(note),"Region-free %s. Applies to the next K-UI boot.",enabled?"On":"Off");
        else snprintf(note,sizeof(note),"Could not read region-free setting; X Reload to retry.");
    }
    mutex_lock(&lock);disc_region_enabled=enabled;disc_region_ok=ok;
    memcpy(disc_region_note,note,sizeof(disc_region_note));
    disc_region_result=disc_region_request;++disc_region_generation;mutex_unlock(&lock);
}
static bool startup_sound_cancelled(void) {
    mutex_lock(&lock);
    bool stop=startup_skip || cancel_requested || timer_ms_gettime64()>=splash_deadline;
    mutex_unlock(&lock);
    return stop;
}
static void clock_operation(bool write) {
    bool written=!write || kui_clock_set_local(&clock_pending);
    struct kui_datetime now={0};
    bool valid=kui_clock_now(&now);
    mutex_lock(&lock);
    clock_valid=valid;clock_snapshot=now;++clock_generation;
    snprintf(clock_note,sizeof(clock_note),"%s",!written?
        "Clock update not confirmed. Set the time in the Dreamcast BIOS.":
        !valid?"Clock unavailable. Set a valid local date and time.":
        write?"Console clock and BIOS timestamp updated.":"Local console time; no timezone conversion.");
    mutex_unlock(&lock);
    if(write) kui_log("Clock edit: %s",written?"RTC, system time and BIOS timestamp confirmed":
        "not confirmed; use the Dreamcast BIOS clock editor");
    if(valid) kui_log("Clock now: %04u-%02u-%02u %02u:%02u:%02u local",
        (unsigned)now.year,(unsigned)now.month,(unsigned)now.day,
        (unsigned)now.hour,(unsigned)now.minute,(unsigned)now.second);
}
static uint64_t storage_test_now(void *ctx) {(void)ctx;return timer_us_gettime64();}
static bool storage_test_cancelled(void *ctx) {(void)ctx;return kui_cancelled();}
static void storage_test_errors(void *ctx,struct kui_storage_errors *out) {
    (void)ctx;
#if KUI_SCI2_STORAGE_GUI
    if(kui_sci2_active()) { kui_sci2_storage_errors(out); return; }
#endif
    kui_storage_errors_get(out);
}
static void storage_test_publish(void *ctx,const struct kui_storage_test_progress *progress) {
    (void)ctx;
    mutex_lock(&lock);storage_test_progress=*progress;mutex_unlock(&lock);
}
/* Only the existing filesystem worker executes tests or accesses result files.
 * Keep the larger snapshots out of the worker stack. None of these operations
 * consult bench.cfg or redirect I/O to a device other than the selected one. */
static void storage_test_operation(unsigned action) {
    static struct kui_storage_test_result result;
    static struct kui_storage_test_history history;
    struct kui_music_status music={0};
    bool resume_music=false;
    result=(struct kui_storage_test_result){0};
    history=(struct kui_storage_test_history){0};
    /* Profiling is scoped to the engine call below, never connection,
     * History/report writes, normal runtime I/O or the separate game reader. */
    kui_sci_sd_profile_timer(NULL,NULL);
    if(action==65) {
        result.request=storage_test_pending;
        snprintf(result.metadata.build,sizeof(result.metadata.build),"%.15s",KUI_BUILD_ID);
        result.metadata.transport=kui_storage_selected();
        result.metadata.ui_hz=2;
        struct kui_datetime clock;
        if(kui_clock_now(&clock)) (void)kui_clock_to_seconds(&clock,&result.metadata.local_seconds);
        kui_music_status_copy(&music);resume_music=music.playing;
        if(resume_music) kui_music_pause();
        kui_storage_errors_reset();
    }
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    const char *problem=kui_storage_session_open(&card,action!=66);
    const char *phase="connect";
    if(!problem) {
        if(action==65) {
            struct kui_storage_test_metadata metadata=result.metadata;
            metadata.transport=kui_storage_active();
            metadata.sci2=card.sci2;
            bool profile_legacy=metadata.transport==KUI_STORAGE_SCI && !metadata.sci2;
            const struct kui_storage_test_ops ops={NULL,storage_test_now,storage_test_cancelled,
                storage_test_publish,storage_test_errors,kui_log};
            struct kui_sci_sd_stats dma_before, dma_after;
            if(profile_legacy) {
                kui_sci_sd_stats_get(&dma_before);
                kui_sci_sd_profile_timer(storage_test_now,NULL);
            }
            kui_storage_test_run(&storage_test_pending,&metadata,&ops,&result);
            /* Engine returns here for Pass, Stop and every failure. Disable
             * before the final snapshot and all persistence/history I/O. */
            kui_sci_sd_profile_timer(NULL,NULL);
            if(profile_legacy) {
                kui_sci_sd_stats_get(&dma_after);
                uint32_t reads=dma_after.rx_blocks-dma_before.rx_blocks;
                uint32_t writes=dma_after.tx_blocks-dma_before.tx_blocks;
                uint32_t polled=dma_after.polled_blocks-dma_before.polled_blocks;
                uint32_t failures=dma_after.failures-dma_before.failures;
                result.sci_profile=(struct kui_storage_test_sci_profile){
                    .present=true,.rx_dma_blocks=reads,.tx_dma_blocks=writes,
                    .polled_blocks=polled,.dma_failures=failures,
                    .profiled_rx_blocks=dma_after.profiled_rx_blocks-dma_before.profiled_rx_blocks,
                    .profiled_tx_blocks=dma_after.profiled_tx_blocks-dma_before.profiled_tx_blocks,
                    .rx_setup_us=dma_after.rx_setup_us-dma_before.rx_setup_us,
                    .rx_transfer_us=dma_after.rx_transfer_us-dma_before.rx_transfer_us,
                    .rx_check_us=dma_after.rx_check_us-dma_before.rx_check_us,
                    .tx_setup_us=dma_after.tx_setup_us-dma_before.tx_setup_us,
                    .tx_transfer_us=dma_after.tx_transfer_us-dma_before.tx_transfer_us
                };
                kui_log("SCI test DMA: read=%lu write=%lu polled=%lu failures=%lu",
                    (unsigned long)reads,(unsigned long)writes,
                    (unsigned long)polled,(unsigned long)failures);
                const struct kui_storage_test_sci_profile *profile=&result.sci_profile;
                kui_log("SCI profile RX %lu blocks: setup=%llu transfer=%llu check=%llu us",
                    (unsigned long)profile->profiled_rx_blocks,
                    (unsigned long long)profile->rx_setup_us,
                    (unsigned long long)profile->rx_transfer_us,
                    (unsigned long long)profile->rx_check_us);
                kui_log("SCI profile TX %lu blocks: setup=%llu transfer=%llu us",
                    (unsigned long)profile->profiled_tx_blocks,
                    (unsigned long long)profile->tx_setup_us,
                    (unsigned long long)profile->tx_transfer_us);
                /* Reuse the versioned result's existing message field so
                 * JSON and History retain proof of DMA use without changing
                 * the binary format or hiding a failure's original cause. */
                if(result.outcome==KUI_STORAGE_TEST_PASSED)
                    snprintf(result.message,sizeof(result.message),
                        "Verified after remount; DMA R/W %lu/%lu; PIO %lu; faults %lu",
                        (unsigned long)reads,(unsigned long)writes,
                        (unsigned long)polled,(unsigned long)failures);
            }
            /* A pass is provisional until SCI2 has synced, closed and
             * handed back the very same card. Do not save on failure. */
            phase="release";
            problem=kui_storage_session_finish_test(&card);
            if(problem) goto finished;
            /* Persist a small final result even after Stop. The sample loop
             * has already finished; do not lose its outcome to a latched B. */
            if(result.id && !kui_storage_test_save(&result,kui_log))
                kui_log("Storage test result could not be saved; keep the results screen.");
        }
        bool baseline_ok=true;
        if(action==67) baseline_ok=kui_storage_test_set_baseline(storage_baseline_pending,kui_log);
        (void)kui_storage_test_load_history(&history,kui_log);
        if(action==67) snprintf(history.message,sizeof(history.message),"%s",baseline_ok?
            "Baseline saved. Matching tests show comparisons.":"Baseline save could not be confirmed. See Diagnostics log.");
        phase="release";
        problem=kui_storage_session_close(&card);
    }
finished:
    if(problem) {
        /* Even a verified history write is provisional until the card
         * releases cleanly. Never offer rows from an unconfirmed mount. */
        history=(struct kui_storage_test_history){0};
        snprintf(history.message,sizeof(history.message),"%s",problem);
        if(action==65) {
            result.saved=false;
            result.path[0]=0; /* Show the release error in place of an unconfirmed path. */
            result.outcome=KUI_STORAGE_TEST_FAILED;
            if(!result.failure_phase[0])
                snprintf(result.failure_phase,sizeof(result.failure_phase),"%s",phase);
            snprintf(result.message,sizeof(result.message),"%s",problem);
            if(!result.metadata.sci2) kui_storage_errors_get(&result.errors);
        }
    }
#if KUI_SCI2_RIPPER
    if(kui_sci2_storage_blocked()) resume_music=false;
#endif
    if(action==65) kui_log("Storage test %u: %s; result %s",(unsigned)result.id,
        kui_storage_test_outcome_name(result.outcome),result.saved?"saved":"not saved");
    if(resume_music) kui_music_resume();
    mutex_lock(&lock);
    if(action==65) {storage_test_result=result;++storage_test_generation;}
    storage_test_history=history;++storage_history_generation;
    mutex_unlock(&lock);
}
#if !KUI_SCI2_SPECIAL_GUI
/* Independent experiment report: never added to the soak history/baseline. */
static bool sci_video_quiet_begin(uint32_t *generation,const char *notice) {
    mutex_lock(&lock);
    *generation=kui_sci_video_quiet_request(&sci_video_quiet);
    snprintf(sci_async_status.message,sizeof(sci_async_status.message),"%s",notice);
    mutex_unlock(&lock);
    uint64_t started=timer_ms_gettime64();
    for(unsigned polls=0;polls<200;polls++) {
        mutex_lock(&lock);
        bool cancelled=cancel_requested;
        bool acknowledged=sci_video_quiet.requested && sci_video_quiet.generation==*generation &&
            sci_video_quiet.acknowledged;
        mutex_unlock(&lock);
        if(cancelled) break;
        if(acknowledged) return true;
        if(timer_ms_gettime64()-started>=2000u) break;
        thd_sleep(10);
    }
    mutex_lock(&lock);
    kui_sci_video_quiet_withdraw(&sci_video_quiet,*generation);
    mutex_unlock(&lock);
    return false;
}
static void sci_video_quiet_end(uint32_t generation,struct kui_sd_async_result *result) {
    mutex_lock(&lock);
    result->video_quiet_requested=true;
    if(sci_video_quiet.generation==generation) {
        result->video_quiet_acknowledged=sci_video_quiet.acknowledged;
        result->video_sq_drained=sci_video_quiet.acknowledged;
        result->video_frames_during=sci_video_quiet.acknowledged?
            sci_video_quiet.total_frames-sci_video_quiet.first_frame:0;
        result->video_redraws_skipped=sci_video_quiet.skipped;
        kui_sci_video_quiet_withdraw(&sci_video_quiet,generation);
        snprintf(sci_async_status.message,sizeof(sci_async_status.message),"Reads ended; preparing the result...");
    }
    mutex_unlock(&lock);
}
static bool sci_async_integrity(const struct kui_sd_async_result *result) {
    const struct kui_sci_async_probe_result *r=&result->probe;
    /* Speed: the async pass must reproduce the ordinary pass's CRC32. */
    if(result->speed)
        return r->crc_ok && r->guards_ok && result->speed_match && result->speed_blocks &&
            r->fast.passed==result->speed_blocks && r->fast.attempted==r->fast.passed;
    if(!r->crc_ok || !r->baseline_ok || !r->guards_ok) return false;
    if(result->sustained) {
        if(!result->baseline_verified || !r->baseline_checked || result->baseline_sectors<2 ||
           result->baseline_sectors>KUI_SD_ASYNC_STRESS_SECTORS ||
           result->distinct_lbas_verified!=result->baseline_sectors) return false;
        uint64_t reads=0;
        for(unsigned i=0;i<result->baseline_sectors;i++) {
            if(!result->baseline_reads[i]) return false;
            reads+=result->baseline_reads[i];
        }
        return result->read_cycles && reads==result->read_cycles && result->read_cycles==r->fast.passed &&
            r->fast.attempted==r->fast.passed;
    }
    return
        r->slow.passed==KUI_SCI_ASYNC_SLOW_TRIALS && r->slow.attempted==r->slow.passed &&
        r->fast.passed==KUI_SCI_ASYNC_FAST_TRIALS && r->fast.attempted==r->fast.passed;
}
static bool sci_async_completion(const struct kui_sd_async_result *result) {
    const struct kui_sci_async_probe_result *r=&result->probe;
    return sci_async_integrity(result) && r->slow.dma_irqs==r->slow.passed && r->fast.dma_irqs==r->fast.passed;
}
static bool sci_async_passed(const struct kui_sd_async_result *result) {
    const struct kui_sci_async_probe_result *r=&result->probe;
    bool common=r->status==KUI_SCI_ASYNC_OK && result->baseline_verified && result->recovery_verified &&
        r->safe_restored && r->handlers_restored && r->registers_restored &&
        sci_async_completion(result);
    /* Speed polls with no other work, so it has no CPU-overlap evidence. The
     * CMD18 measurements must run and every block they validated must equal
     * the async pass's copy; what they find about the card is reported, not
     * a failure. */
    if(result->speed) return common && result->video_quiet_acknowledged && result->video_sq_drained &&
        !result->video_frames_during && result->stream_ran && result->resume_ran &&
        result->stream_match && result->resume_match && result->speed_stream_match;
    /* With the screen left running, retried overruns are expected evidence,
     * not a failure: every read must still verify. */
    return common && r->fast.overlap_batches &&
        (!result->sustained || (result->duration_complete && !result->iteration_limit &&
            (result->screen_active || (result->video_quiet_requested && result->video_quiet_acknowledged &&
            result->video_sq_drained && !result->video_frames_during)) &&
            result->stress_elapsed_us>=result->target_us && result->target_us>=KUI_SD_ASYNC_STRESS_US &&
            result->heartbeat.installed && result->heartbeat.restored && !result->heartbeat.ownership_lost &&
            result->heartbeat.dma_ticks));
}
static uint32_t sci_async_kib_s(uint64_t blocks,uint64_t us) {
    return us?(uint32_t)(blocks*UINT64_C(500000)/us):0;
}
static bool sci_async_fault_json(char *out,size_t size,const struct kui_sci_async_fault *f) {
    int n=snprintf(out,size,
        "{\"valid\":%lu,\"event\":%lu,\"ssr\":%lu,\"scr\":%lu,\"dmaor\":%lu,"
        "\"sar\":%lu,\"dar\":%lu,\"tcr\":%lu,\"chcr\":%lu,\"lba\":%lu,"
        "\"start_address\":%lu,\"context_valid\":%lu,\"pc\":%lu,\"sr\":%lu,\"request_elapsed_us\":%llu}",
        (unsigned long)f->valid,(unsigned long)f->event,(unsigned long)f->ssr,(unsigned long)f->scr,
        (unsigned long)f->dmaor,(unsigned long)f->sar,(unsigned long)f->dar,(unsigned long)f->tcr,
        (unsigned long)f->chcr,(unsigned long)f->lba,(unsigned long)f->start_address,
        (unsigned long)f->context_valid,(unsigned long)f->pc,(unsigned long)f->sr,
        (unsigned long long)f->request_elapsed_us);
    return n>=0 && (size_t)n<size;
}
/* Per-block cycle of the resume measurement: receive, reset, check and the
 * token search after reselection. */
static uint64_t sci_async_resume_cycle_us(const struct kui_sci_async_resume *m) {
    return m->receive_us+m->reset_us+m->check_us+m->token_us;
}
static bool sci_async_stream_json(char *out,size_t size,const struct kui_sd_async_result *result) {
    const struct kui_sci_async_stream *c=&result->stream;
    char gaps[KUI_SCI_ASYNC_STREAM_GAPS*7u+4u];
    size_t used=0;gaps[used++]='[';
    unsigned listed=c->gaps<KUI_SCI_ASYNC_STREAM_GAPS?c->gaps:KUI_SCI_ASYNC_STREAM_GAPS;
    for(unsigned i=0;i<listed;i++) {
        int n=snprintf(gaps+used,sizeof(gaps)-used,"%s%u",i?",":"",(unsigned)c->gap[i]);
        if(n<0 || (size_t)n>=sizeof(gaps)-used) return false;
        used+=(size_t)n;
    }
    if(used+2>sizeof(gaps)) return false;
    gaps[used++]=']';gaps[used]=0;
    int n=snprintf(out,size,
        "{\"ran\":%s,\"status\":%u,\"status_name\":\"%s\",\"lba\":%lu,\"bytes\":%lu,\"received\":%lu,"
        "\"complete\":%lu,\"command_response\":%lu,\"first_token_bytes\":%lu,\"first_token_us\":%llu,"
        "\"blocks\":%lu,\"crc_errors\":%lu,\"token_errors\":%lu,\"last_token\":%lu,"
        "\"gaps\":%lu,\"gap_min\":%lu,\"gap_max\":%lu,\"gap_total\":%lu,\"gap_list\":%s,"
        "\"end_ssr\":%lu,\"end_count\":%lu,\"reset_state\":%lu,\"stop_response\":%lu,\"stop_busy_bytes\":%lu,"
        "\"capture_us\":%llu,\"masked_us\":%llu,\"stop_us\":%llu,\"elapsed_us\":%llu,\"match\":%s}",
        result->stream_ran?"true":"false",(unsigned)c->status,kui_sci_async_status_name(c->status),
        (unsigned long)c->lba,(unsigned long)c->bytes,(unsigned long)c->received,(unsigned long)c->complete,
        (unsigned long)c->command_response,(unsigned long)c->first_token_bytes,(unsigned long long)c->first_token_us,
        (unsigned long)c->blocks,(unsigned long)c->crc_errors,(unsigned long)c->token_errors,(unsigned long)c->last_token,
        (unsigned long)c->gaps,(unsigned long)c->gap_min,(unsigned long)c->gap_max,(unsigned long)c->gap_total,gaps,
        (unsigned long)c->end_ssr,(unsigned long)c->end_count,(unsigned long)c->reset_state,
        (unsigned long)c->stop_response,(unsigned long)c->stop_busy_bytes,
        (unsigned long long)c->capture_us,(unsigned long long)c->masked_us,(unsigned long long)c->stop_us,
        (unsigned long long)c->elapsed_us,result->stream_match?"true":"false");
    return n>=0 && (size_t)n<size;
}
static bool sci_async_resume_json(char *out,size_t size,const struct kui_sd_async_result *result) {
    const struct kui_sci_async_resume *m=&result->resume;
    int n=snprintf(out,size,
        "{\"ran\":%s,\"status\":%u,\"status_name\":\"%s\",\"lba\":%lu,\"requested\":%lu,\"blocks\":%lu,"
        "\"crc_errors\":%lu,\"token_errors\":%lu,\"guard_errors\":%lu,\"missing_tail_bytes\":%lu,"
        "\"command_response\":%lu,"
        "\"first_token_bytes\":%lu,\"first_token_us\":%llu,\"last_token\":%lu,"
        "\"token_bytes\":%lu,\"max_token_bytes\":%lu,\"token_us\":%llu,\"max_token_us\":%llu,"
        "\"receive_us\":%llu,\"reset_us\":%llu,\"check_us\":%llu,\"max_masked_us\":%llu,"
        "\"reset_state\":%lu,\"stop_response\":%lu,\"stop_busy_bytes\":%lu,\"stop_us\":%llu,"
        "\"elapsed_us\":%llu,\"cycle_kib_s\":%lu,\"match\":%s}",
        result->resume_ran?"true":"false",(unsigned)m->status,kui_sci_async_status_name(m->status),
        (unsigned long)m->lba,(unsigned long)m->requested,(unsigned long)m->blocks,
        (unsigned long)m->crc_errors,(unsigned long)m->token_errors,(unsigned long)m->guard_errors,
        (unsigned long)m->missing_tail_bytes,(unsigned long)m->command_response,(unsigned long)m->first_token_bytes,(unsigned long long)m->first_token_us,
        (unsigned long)m->last_token,(unsigned long)m->token_bytes,(unsigned long)m->max_token_bytes,
        (unsigned long long)m->token_us,(unsigned long long)m->max_token_us,
        (unsigned long long)m->receive_us,(unsigned long long)m->reset_us,(unsigned long long)m->check_us,
        (unsigned long long)m->max_masked_us,(unsigned long)m->reset_state,(unsigned long)m->stop_response,
        (unsigned long)m->stop_busy_bytes,(unsigned long long)m->stop_us,(unsigned long long)m->elapsed_us,
        (unsigned long)sci_async_kib_s(m->blocks,sci_async_resume_cycle_us(m)),
        result->resume_match?"true":"false");
    return n>=0 && (size_t)n<size;
}
static const char *sci_async_pause_site(uint32_t site) {
    static const char *const names[]={"none","lease","release","module reset","DMA start",
        "DMA poll","open","long call","between polls"};
    return site<sizeof(names)/sizeof(names[0])?names[site]:"unknown";
}
static const char *sci_async_pause_stage(uint32_t stage) {
    static const char *const names[]={"slow","CMD17","CMD18 test","stream","none"};
    return stage<sizeof(names)/sizeof(names[0])?names[stage]:"unknown";
}
static bool __attribute__((format(printf,4,5))) sci_async_append(char *out,size_t size,
        size_t *used,const char *format,...) {
    va_list args;va_start(args,format);
    int n=vsnprintf(out+*used,size-*used,format,args);
    va_end(args);
    if(n<0 || (size_t)n>=size-*used) return false;
    *used+=(size_t)n;return true;
}
static bool sci_async_reset_time_json(char *out,size_t size,size_t *used,
        const struct kui_sci_async_reset_time *t) {
    return sci_async_append(out,size,used,
        "{\"stage\":%lu,\"ns\":%lu,\"steps_ns\":[%lu,%lu,%lu,%lu,%lu,%lu]}",
        (unsigned long)t->stage,(unsigned long)t->ns,
        (unsigned long)t->steps_ns[0],(unsigned long)t->steps_ns[1],(unsigned long)t->steps_ns[2],
        (unsigned long)t->steps_ns[3],(unsigned long)t->steps_ns[4],(unsigned long)t->steps_ns[5]);
}
/* Pause log and the slowest module reset. */
static bool sci_async_pause_json(char *out,size_t size,const struct kui_sd_async_result *result) {
    const struct kui_sci_async_probe_result *r=&result->probe;
    size_t used=0;
    if(!sci_async_append(out,size,&used,"\"pause_count\":%lu,\n  \"pauses\":[",
        (unsigned long)r->pause_count)) return false;
    for(uint32_t i=0;i<r->pause_count && i<KUI_SCI_ASYNC_PAUSES;i++) {
        const struct kui_sci_async_pause *e=&r->pauses[i];
        if(!sci_async_append(out,size,&used,"%s{\"site\":%lu,\"site_name\":\"%s\",\"stage\":%lu,"
            "\"us\":%lu,\"at_us\":%llu}",i?",":"",(unsigned long)e->site,sci_async_pause_site(e->site),
            (unsigned long)e->stage,(unsigned long)e->us,(unsigned long long)e->at_us)) return false;
    }
    return sci_async_append(out,size,&used,"],\n  \"reset_worst\":") &&
        sci_async_reset_time_json(out,size,&used,&r->reset_worst);
}
static bool sci_async_save(const struct kui_sd_async_result *result,char path[96]) {
    static char stage[4][2048],json[16384],baseline[3][192],fault[640],first_overrun[640],speed[768];
    static char stream[1536],resume[1024],pauses[1024];
    const struct kui_sci_async_probe_result *r=&result->probe;
    const struct kui_sci_async_stage *stages[]={&r->slow,&r->fast,&r->cmd18,&r->streaming};
    path[0]=0;
    for(unsigned i=0;i<4;i++) {
        const struct kui_sci_async_stage *s=stages[i];
        int n=snprintf(stage[i],sizeof(stage[i]),
            "{\"clock_hz\":%lu,\"attempted\":%lu,\"passed\":%lu,"
            "\"dma_irqs\":%lu,\"sci_error_irqs\":%lu,\"unexpected_rx_irqs\":%lu,"
            "\"trailing_overruns\":%lu,\"premature_errors\":%lu,\"timeouts\":%lu,"
            "\"overlap_batches\":%lu,\"overlap_iterations\":%lu,\"work_checksum\":%lu,"
            "\"last_remaining\":%lu,\"last_chcr\":%lu,\"last_ssr\":%lu,"
            "\"last_phase\":%u,\"last_phase_name\":\"%s\",\"dma_started\":%lu,"
            "\"command_response\":%lu,\"last_token\":%lu,\"snapshot_ssr\":%lu,\"snapshot_sptr\":%lu,"
            "\"handoff_checks\":%lu,\"handoff_retries\":%lu,\"handoff_failures\":%lu,"
            "\"handoff_ssr\":%lu,\"handoff_scr\":%lu,\"handoff_sptr\":%lu,\"bus_faults\":%lu,"
            "\"module_reset_attempts\":%lu,\"module_resets\":%lu,\"module_reset_failures\":%lu,"
            "\"module_reset_state\":%lu,\"module_stb_before\":%lu,\"module_stb_stopped\":%lu,\"module_stb_after\":%lu,"
            "\"framing_step\":%u,\"framing_name\":\"%s\",\"framing_index\":%lu,"
            "\"bus_fault_valid\":%lu,\"bus_wait_flag\":%lu,\"bus_fault_ssr\":%lu,\"bus_fault_scr\":%lu,"
            "\"bus_fault_smr\":%lu,\"bus_fault_brr\":%lu,\"bus_fault_scmr\":%lu,\"bus_fault_sptr\":%lu,"
            "\"bus_fault_pdtr\":%lu,\"bus_fault_polls\":%lu,"
            "\"elapsed_us\":%llu,\"receive_us\":%llu,\"max_receive_us\":%llu,"
            "\"payload_overruns\":%lu,\"overrun_retries\":%lu,\"undrained_overruns\":%lu,"
            "\"token_bytes\":%lu,\"max_token_bytes\":%lu,\"framing_us\":%llu,\"finish_us\":%llu,"
            "\"token_us\":%llu,\"max_token_us\":%llu,\"stream_restarts\":%lu,\"missing_tail_bytes\":%lu}",
            (unsigned long)s->clock_hz,(unsigned long)s->attempted,(unsigned long)s->passed,
            (unsigned long)s->dma_irqs,(unsigned long)s->sci_error_irqs,(unsigned long)s->unexpected_rx_irqs,
            (unsigned long)s->trailing_overruns,(unsigned long)s->premature_errors,(unsigned long)s->timeouts,
            (unsigned long)s->overlap_batches,(unsigned long)s->overlap_iterations,(unsigned long)s->work_checksum,
            (unsigned long)s->last_remaining,(unsigned long)s->last_chcr,(unsigned long)s->last_ssr,
            (unsigned)s->last_phase,kui_sci_async_phase_name(s->last_phase),(unsigned long)s->dma_started,
            (unsigned long)s->command_response,(unsigned long)s->last_token,
            (unsigned long)s->snapshot_ssr,(unsigned long)s->snapshot_sptr,
            (unsigned long)s->handoff_checks,(unsigned long)s->handoff_retries,(unsigned long)s->handoff_failures,
            (unsigned long)s->handoff_ssr,(unsigned long)s->handoff_scr,(unsigned long)s->handoff_sptr,
            (unsigned long)s->bus_faults,
            (unsigned long)s->module_reset_attempts,(unsigned long)s->module_resets,
            (unsigned long)s->module_reset_failures,(unsigned long)s->module_reset_state,
            (unsigned long)s->module_stb_before,(unsigned long)s->module_stb_stopped,(unsigned long)s->module_stb_after,
            (unsigned)s->framing_step,kui_sci_async_framing_name(s->framing_step),(unsigned long)s->framing_index,
            (unsigned long)s->bus_fault_valid,(unsigned long)s->bus_wait_flag,
            (unsigned long)s->bus_fault_ssr,(unsigned long)s->bus_fault_scr,
            (unsigned long)s->bus_fault_smr,(unsigned long)s->bus_fault_brr,
            (unsigned long)s->bus_fault_scmr,(unsigned long)s->bus_fault_sptr,
            (unsigned long)s->bus_fault_pdtr,(unsigned long)s->bus_fault_polls,
            (unsigned long long)s->elapsed_us,(unsigned long long)s->receive_us,(unsigned long long)s->max_receive_us,
            (unsigned long)s->payload_overruns,(unsigned long)s->overrun_retries,(unsigned long)s->undrained_overruns,
            (unsigned long)s->token_bytes,(unsigned long)s->max_token_bytes,
            (unsigned long long)s->framing_us,(unsigned long long)s->finish_us,
            (unsigned long long)s->token_us,(unsigned long long)s->max_token_us,
            (unsigned long)s->stream_restarts,(unsigned long)s->missing_tail_bytes);
        if(n<0 || (size_t)n>=sizeof(stage[i])) return false;
    }
    const uint32_t *baseline_values[]={result->baseline_lbas,result->baseline_crcs,result->baseline_reads};
    unsigned baseline_count=result->baseline_sectors;
    if(baseline_count>KUI_SD_ASYNC_STRESS_SECTORS) return false;
    for(unsigned a=0;a<3;a++) {
        size_t used=0;
        baseline[a][used++]='[';
        for(unsigned i=0;i<baseline_count;i++) {
            int written=snprintf(baseline[a]+used,sizeof(baseline[a])-used,"%s%lu",i?",":"",
                (unsigned long)baseline_values[a][i]);
            if(written<0 || (size_t)written>=sizeof(baseline[a])-used) return false;
            used+=(size_t)written;
        }
        if(used+2>sizeof(baseline[a])) return false;
        baseline[a][used++]=']';baseline[a][used]=0;
    }
    if(!sci_async_fault_json(fault,sizeof(fault),&r->fault) ||
       !sci_async_fault_json(first_overrun,sizeof(first_overrun),&r->first_overrun)) return false;
    int speed_size=snprintf(speed,sizeof(speed),
        "{\"file_found\":%s,\"lba\":%lu,\"blocks\":%lu,\"async_blocks\":%lu,"
        "\"normal_us\":%llu,\"async_us\":%llu,\"normal_kib_s\":%lu,\"async_kib_s\":%lu,"
        "\"normal_crc32\":%lu,\"async_crc32\":%lu,\"match\":%s,"
        "\"stream_blocks\":%lu,\"stream_us\":%llu,\"stream_kib_s\":%lu,\"stream_crc32\":%lu,"
        "\"stream_match\":%s}",
        result->speed_file_found?"true":"false",(unsigned long)result->speed_lba,
        (unsigned long)result->speed_blocks,(unsigned long)result->speed_async_blocks,
        (unsigned long long)result->speed_normal_us,(unsigned long long)result->speed_async_us,
        (unsigned long)sci_async_kib_s(result->speed_blocks,result->speed_normal_us),
        (unsigned long)sci_async_kib_s(result->speed_async_blocks,result->speed_async_us),
        (unsigned long)result->speed_normal_crc,(unsigned long)result->speed_async_crc,
        result->speed_match?"true":"false",(unsigned long)result->speed_stream_blocks,
        (unsigned long long)result->speed_stream_us,
        (unsigned long)sci_async_kib_s(result->speed_stream_blocks,result->speed_stream_us),
        (unsigned long)result->speed_stream_crc,result->speed_stream_match?"true":"false");
    if(speed_size<0 || (size_t)speed_size>=sizeof(speed)) return false;
    if(!sci_async_stream_json(stream,sizeof(stream),result) ||
       !sci_async_resume_json(resume,sizeof(resume),result) ||
       !sci_async_pause_json(pauses,sizeof(pauses),result)) return false;
    struct kui_datetime clock;int64_t local_seconds=0;
    if(kui_clock_now(&clock)) (void)kui_clock_to_seconds(&clock,&local_seconds);
    int n=snprintf(json,sizeof(json),
        "{\n  \"schema\":2,\n  \"kind\":\"SCI async probe\",\n  \"build\":\"%.15s\",\n"
        "  \"mode\":\"%s\",\n  \"target_us\":%llu,\n  \"stress_elapsed_us\":%llu,\n"
        "  \"duration_complete\":%s,\n  \"iteration_limit\":%s,\n"
        "  \"video_quiet_requested\":%s,\n  \"video_quiet_acknowledged\":%s,\n  \"video_sq_drained\":%s,\n"
        "  \"video_frames_during\":%lu,\n  \"video_redraws_skipped\":%lu,\n"
        "  \"baseline_sectors\":%lu,\n  \"distinct_lbas_verified\":%lu,\n  \"distinct_payloads\":%lu,\n"
        "  \"baseline_lbas\":%s,\n  \"baseline_crcs\":%s,\n  \"baseline_reads\":%s,\n"
        "  \"read_cycles\":%lu,\n  \"poll_calls\":%lu,\n  \"worker_yields\":%lu,\n"
        "  \"read_elapsed_us\":%llu,\n  \"max_read_us\":%llu,\n"
        "  \"heartbeat_installed\":%s,\n  \"heartbeat_restored\":%s,\n  \"heartbeat_ownership_lost\":%s,\n"
        "  \"heartbeat_ticks\":%lu,\n  \"heartbeat_dma_ticks\":%lu,\n  \"heartbeat_max_gap_us\":%llu,\n"
        "  \"max_open_us\":%llu,\n  \"max_begin_us\":%llu,\n  \"max_poll_us\":%llu,\n"
        "  \"max_finish_us\":%llu,\n  \"max_cancel_us\":%llu,\n  \"max_close_us\":%llu,\n  \"max_call_us\":%llu,\n"
        "  \"local_seconds\":%lld,\n  \"transport\":\"SCI\",\n  \"lba\":%lu,\n"
        "  \"status\":%u,\n  \"status_name\":\"%s\",\n  \"started\":%s,\n"
        "  \"operation_status\":%u,\n  \"operation_status_name\":\"%s\",\n"
        "  \"dma_quarantined\":%s,\n  \"foreign_dma\":%s,\n"
        "  \"baseline_verified\":%s,\n  \"baseline_crc32\":%lu,\n"
        "  \"safe_restored\":%s,\n  \"guards_ok\":%s,\n  \"crc_ok\":%s,\n  \"baseline_ok\":%s,\n"
        "  \"baseline_checked\":%s,\n"
        "  \"handlers_restored\":%s,\n  \"registers_restored\":%s,\n"
        "  \"recovery_verified\":%s,\n  \"recovery_reinitialized\":%s,\n  \"elapsed_us\":%llu,\n"
        "  \"recovery_phase\":%u,\n  \"recovery_phase_name\":\"%s\",\n"
        "  \"recovery_result\":%u,\n  \"recovery_result_name\":\"%s\",\n"
        "  \"recovery_command_valid\":%s,\n  \"recovery_command\":%u,\n  \"recovery_response\":%u,\n"
        "  \"recovery_bus_healthy\":%s,\n  \"recovery_data_match\":%s,\n"
        "  \"timer_irq_instrumented\":%s,\n"
        "  \"max_irq_masked_us\":%llu,\n  \"max_irq_masked_site\":%lu,\n  \"max_irq_masked_stage\":%lu,\n"
        "  \"max_irq_handler_us\":%llu,\n  %s,\n"
        "  \"probe_passed\":%s,\n  \"read_integrity_verified\":%s,\n  \"completion_irq_verified\":%s,\n"
        "  \"cpu_overlap_observed\":%s,\n  \"fault\":%s,\n  \"first_overrun\":%s,\n"
        "  \"screen_redraws\":%s,\n  \"speed\":%s,\n  \"stream\":%s,\n  \"resume\":%s,\n"
        "  \"slow\":%s,\n  \"fast\":%s,\n  \"cmd18\":%s,\n  \"streaming\":%s\n}\n",
        KUI_BUILD_ID,result->speed?"speed":result->sustained?(result->screen_active?"sustained-screen":"sustained"):"quick",
        (unsigned long long)result->target_us,(unsigned long long)result->stress_elapsed_us,
        result->duration_complete?"true":"false",result->iteration_limit?"true":"false",
        result->video_quiet_requested?"true":"false",result->video_quiet_acknowledged?"true":"false",
        result->video_sq_drained?"true":"false",(unsigned long)result->video_frames_during,
        (unsigned long)result->video_redraws_skipped,
        (unsigned long)result->baseline_sectors,(unsigned long)result->distinct_lbas_verified,(unsigned long)result->distinct_payloads,
        baseline[0],baseline[1],baseline[2],
        (unsigned long)result->read_cycles,(unsigned long)result->poll_calls,(unsigned long)result->worker_yields,
        (unsigned long long)result->read_elapsed_us,(unsigned long long)result->max_read_us,
        result->heartbeat.installed?"true":"false",result->heartbeat.restored?"true":"false",
        result->heartbeat.ownership_lost?"true":"false",(unsigned long)result->heartbeat.total_ticks,
        (unsigned long)result->heartbeat.dma_ticks,(unsigned long long)result->heartbeat.max_gap_us,
        (unsigned long long)r->max_open_us,(unsigned long long)r->max_begin_us,(unsigned long long)r->max_poll_us,
        (unsigned long long)r->max_finish_us,(unsigned long long)r->max_cancel_us,
        (unsigned long long)r->max_close_us,(unsigned long long)r->max_call_us,
        (long long)local_seconds,(unsigned long)r->lba,(unsigned)r->status,
        kui_sci_async_status_name(r->status),r->started?"true":"false",
        (unsigned)r->operation_status,kui_sci_async_status_name(r->operation_status),
        r->dma_quarantined?"true":"false",r->foreign_dma?"true":"false",
        result->baseline_verified?"true":"false",(unsigned long)result->baseline_crc32,
        r->safe_restored?"true":"false",r->guards_ok?"true":"false",r->crc_ok?"true":"false",r->baseline_ok?"true":"false",
        r->baseline_checked?"true":"false",
        r->handlers_restored?"true":"false",r->registers_restored?"true":"false",
        result->recovery_verified?"true":"false",result->recovery_reinitialized?"true":"false",
        (unsigned long long)r->elapsed_us,
        (unsigned)result->recovery_phase,kui_sd_async_recovery_name(result->recovery_phase),
        (unsigned)result->recovery_result,kui_loader_sd_result_name(result->recovery_result),
        result->recovery_command_valid?"true":"false",(unsigned)result->recovery_command,(unsigned)result->recovery_response,
        result->recovery_bus_healthy?"true":"false",result->recovery_data_match?"true":"false",
        r->timer_irq_instrumented?"true":"false",
        (unsigned long long)r->max_irq_masked_us,(unsigned long)r->max_irq_masked_site,
        (unsigned long)r->max_irq_masked_stage,(unsigned long long)r->max_irq_handler_us,pauses,
        sci_async_passed(result)?"true":"false",sci_async_integrity(result)?"true":"false",sci_async_completion(result)?"true":"false",
        r->fast.overlap_batches?"true":"false",fault,first_overrun,
        result->screen_active?"true":"false",speed,stream,resume,stage[0],stage[1],stage[2],stage[3]);
    if(n<0 || (size_t)n>=sizeof(json)) return false;
    FATFS fs;bool saved=false;
    if(!kui_mount(&fs,kui_log)) return false;
    const char *parents[]={"0:/KUI","0:/KUI/tests"};
    for(unsigned i=0;i<2;i++) {
        FRESULT f=f_mkdir(parents[i]);
        if(f!=FR_OK && f!=FR_EXIST) goto done;
    }
    char dir[64],temp[96];bool created=false;
    for(unsigned id=1;id<=9999;id++) {
        snprintf(dir,sizeof(dir),"0:/KUI/tests/sci-async-%04u",id);
        FRESULT f=f_mkdir(dir);
        if(f==FR_OK) {created=true;break;}
        if(f!=FR_EXIST) goto done;
    }
    if(!created) goto done;
    snprintf(temp,sizeof(temp),"%s/report.tmp",dir);
    snprintf(path,96,"%s/sci-async-probe.json",dir);
    saved=kui_write_new_file(temp,json,(size_t)n,kui_log) && f_rename(temp,path)==FR_OK;
done:
    if(f_mount(NULL,"0:",0)!=FR_OK) saved=false;
    if(!saved) path[0]=0;
    return saved;
}
#endif
#if KUI_SCI2_STORAGE_GUI
static void sci2_check_operation(void) {
    struct kui_sci_audit before,after;
    struct kui_sci2_check r;
    kui_sci_audit_copy(&before);
    kui_sci2_check_card(&r);
    kui_sci_audit_copy(&after);
#if KUI_SCI2_SPECIAL_GUI
    if(after.opens!=before.opens || after.reads!=before.reads ||
       after.identities!=before.identities || after.syncs!=before.syncs) {
        r.passed=r.stopped=false;r.halted=true;
        r.message="Unexpected SCI access during check";
        kui_sci2_halt(r.message);
    }
#endif
    if(after.writes!=before.writes) {
        r.passed=r.stopped=false;r.halted=true;
        r.message="Unexpected SCI write during check";
        kui_sci2_halt(r.message);
    }
    if(r.halted) {
        struct kui_music_status music;
        kui_music_status_copy(&music);
        if(music.playing) kui_music_pause();
    }
    struct kui_app_status out={.complete=true,.passed=r.passed,.stopped=r.stopped,
        .errors=!r.passed && !r.stopped};
    snprintf(out.message,sizeof(out.message),"%s%s",r.halted?"Power off. ":"",r.message);
    if(r.count) {
        snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"%s, %s, %lu card sectors",
            r.exfat?"exFAT":"FAT32",r.partitioned?"MBR":"whole card",(unsigned long)r.sectors);
        snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Volume start %lu, length %lu",
            (unsigned long)r.start,(unsigned long)r.count);
    }
    if(r.passed)
        snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"%u sectors matched, CRC32 %08lX",
            KUI_SCI2_CHECK_SECTORS,(unsigned long)r.crc);
    snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Check only    Legacy SCI writes %lu",
        (unsigned long)(after.writes-before.writes));
#if KUI_SCI2_NATIVE_GUI && !KUI_SCI2_SPECIAL_GUI
    /* Repeating the comparison must not look like an ordinary menu job
     * used the old driver. Keep the unadjusted totals in the log. */
    static uint32_t check_opens,check_reads;
    check_opens+=after.opens-before.opens;
    check_reads+=after.reads-before.reads;
    snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Outside checks    SCI opens %lu",
        (unsigned long)(after.opens-check_opens));
    snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Legacy SCI reads %lu    writes %lu",
        (unsigned long)(after.reads-check_reads),(unsigned long)after.writes);
    kui_log("SCI incl. checks: opens %lu reads %lu writes %lu",
        (unsigned long)after.opens,(unsigned long)after.reads,(unsigned long)after.writes);
#else
    snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Since boot    Legacy SCI opens %lu",(unsigned long)after.opens);
    snprintf(out.lines[out.line_count++],KUI_APP_LINE_CAP,"Legacy SCI reads %lu    writes %lu",
        (unsigned long)after.reads,(unsigned long)after.writes);
#endif
    kui_log("Card check: %s",out.message);
    for(unsigned i=0;i<out.line_count;i++) kui_log("%s",out.lines[i]);
    mutex_lock(&lock);sci2_check_status=out;mutex_unlock(&lock);
}
#endif

#if !KUI_SCI2_SPECIAL_GUI
enum {SCI_ASYNC_QUICK, SCI_ASYNC_STRESS, SCI_ASYNC_SCREEN, SCI_ASYNC_SPEED};
static void sci_async_operation(unsigned mode) {
    static struct kui_sd_async_result result;
    struct kui_app_status status={.complete=true};
    struct kui_music_status music={0};char path[96]={0};
    kui_music_status_copy(&music);
    if(music.playing) kui_music_pause();
    result=(struct kui_sd_async_result){0};
    bool connected=false,saved=false;
    if(kui_storage_selected()!=KUI_STORAGE_SCI) {
        snprintf(status.message,sizeof(status.message),"Requires SCI storage. Current device was not changed.");
        status.errors=1;
    } else {
        kui_sd_set_params(KUI_STORAGE_SCI,true);
        connected=kui_sd_connect();
        if(connected) {
            /* Stress X and Speed pause shell redraws; stress Y leaves them
             * running so receive overruns under screen traffic are counted. */
            bool quiet=mode==SCI_ASYNC_STRESS || mode==SCI_ASYNC_SPEED;
            if(quiet) {
                uint32_t quiet_generation;
                if(sci_video_quiet_begin(&quiet_generation,mode==SCI_ASYNC_SPEED?
                       "Speed comparison: display updates paused.":"60-second stress: display updates paused.")) {
                    if(mode==SCI_ASYNC_SPEED) kui_sd_async_speed(&result,storage_test_cancelled,NULL);
                    else kui_sd_async_stress(&result,storage_test_cancelled,NULL);
                } else {
                    result.sustained=mode==SCI_ASYNC_STRESS;result.speed=mode==SCI_ASYNC_SPEED;
                    result.probe.status=kui_cancelled()?KUI_SCI_ASYNC_CANCELLED:KUI_SCI_ASYNC_BUSY;
                    snprintf(result.message,sizeof(result.message),"%s",result.probe.status==KUI_SCI_ASYNC_CANCELLED?
                        "Stopped before reads started.":"Display pause not acknowledged; test did not start.");
                }
                /* The wrapper zeroes result and returns only after closing the
                 * reader and attempting safe recovery. Preserve the handshake
                 * separately until then, including all early failure paths. */
                sci_video_quiet_end(quiet_generation,&result);
            }
            else if(mode==SCI_ASYNC_SCREEN) {
                kui_sd_async_stress(&result,storage_test_cancelled,NULL);
                result.screen_active=true;
            }
            else kui_sd_async_probe(&result,storage_test_cancelled,NULL);
            if(result.recovery_verified) saved=sci_async_save(&result,path);
            const struct kui_sci_async_probe_result *r=&result.probe;
            bool heartbeat_fault=result.sustained && (result.heartbeat.ownership_lost ||
                (result.heartbeat.installed && !result.heartbeat.restored));
            bool video_fault=quiet && r->status==KUI_SCI_ASYNC_OK &&
                (!result.video_quiet_acknowledged || !result.video_sq_drained || result.video_frames_during);
            status.stopped=r->status==KUI_SCI_ASYNC_CANCELLED;
            status.passed=sci_async_passed(&result);
            status.errors=result.restart_required || heartbeat_fault || video_fault || (r->status!=KUI_SCI_ASYNC_OK && !status.stopped);
            snprintf(status.message,sizeof(status.message),"%s",result.message);
            if(video_fault)
                snprintf(status.message,sizeof(status.message),"Display pause not verified; stress proof is incomplete.");
            else if(r->status==KUI_SCI_ASYNC_OK && result.recovery_verified && !heartbeat_fault)
                snprintf(status.message,sizeof(status.message),"%s",status.passed?
                    result.speed?"Speed comparison finished; both readers returned the same data.":
                    result.screen_active?"60 seconds with screen updates: every read verified.":
                    result.sustained?"60-second stress passed with timer IRQs during DMA.":
                    "Verified reads with CPU work during DMA.":
                    result.speed?"Speed comparison finished; data match not confirmed.":
                    "Read test finished; async proof is incomplete.");
            status.line_count=8;
            snprintf(status.lines[0],KUI_APP_LINE_CAP,"Slow: %lu/%lu reads verified; %lu DMA interrupts",
                (unsigned long)r->slow.passed,(unsigned long)r->slow.attempted,(unsigned long)r->slow.dma_irqs);
            snprintf(status.lines[1],KUI_APP_LINE_CAP,"Fast: %lu/%lu reads verified; %lu DMA interrupts",
                (unsigned long)r->fast.passed,(unsigned long)r->fast.attempted,(unsigned long)r->fast.dma_irqs);
            snprintf(status.lines[2],KUI_APP_LINE_CAP,"CPU overlap batches: slow %lu / fast %lu",
                (unsigned long)r->slow.overlap_batches,(unsigned long)r->fast.overlap_batches);
            snprintf(status.lines[3],KUI_APP_LINE_CAP,"CRC %s  Data %s  Buffer guards %s",
                r->crc_ok?"OK":"unconfirmed",r->baseline_ok?"OK":"unconfirmed",r->guards_ok?"OK":"unconfirmed");
            snprintf(status.lines[4],KUI_APP_LINE_CAP,"Normal read recovery: %s",result.recovery_verified?"verified":
                result.recovery_phase==KUI_SD_ASYNC_RECOVERY_NONE?
                    (result.restart_required?"not attempted; restart required":"not attempted"):
                    (result.restart_required?"FAILED - restart required":"not verified"));
            snprintf(status.lines[5],KUI_APP_LINE_CAP,"%s",saved?"Saved independent report:":"Report not saved; photograph this result.");
            snprintf(status.lines[6],KUI_APP_LINE_CAP,"%.79s",path[0]?path+2:"No saved path");
            snprintf(status.lines[7],KUI_APP_LINE_CAP,"Normal game reads are unchanged by this experiment.");
            if(result.sustained) {
                char api_line[160];
                snprintf(status.lines[0],KUI_APP_LINE_CAP,"60s stress: %lu reads; %lu/%lu sectors verified",
                    (unsigned long)result.read_cycles,(unsigned long)result.distinct_lbas_verified,
                    (unsigned long)result.baseline_sectors);
                snprintf(status.lines[1],KUI_APP_LINE_CAP,"CRC/data/guards %s; DMA interrupts %lu",
                    sci_async_integrity(&result)?"OK":"unconfirmed",(unsigned long)r->fast.dma_irqs);
                snprintf(status.lines[2],KUI_APP_LINE_CAP,"CPU batches %lu; timer during DMA %lu",
                    (unsigned long)r->fast.overlap_batches,(unsigned long)result.heartbeat.dma_ticks);
                snprintf(api_line,sizeof(api_line),"Overruns %lu, retried %lu, not idle %lu; max read %llu us",
                    (unsigned long)r->fast.payload_overruns,(unsigned long)r->fast.overrun_retries,
                    (unsigned long)r->fast.undrained_overruns,(unsigned long long)result.max_read_us);
                snprintf(status.lines[3],KUI_APP_LINE_CAP,"%.79s",api_line);
                if(result.screen_active)
                    snprintf(status.lines[7],KUI_APP_LINE_CAP,"Screen kept updating; max poll %llu us",
                        (unsigned long long)r->max_poll_us);
                else snprintf(status.lines[7],KUI_APP_LINE_CAP,"Display quiet %s; frames %lu; skipped %lu",
                    result.video_quiet_acknowledged && result.video_sq_drained?"verified":"unconfirmed",
                    (unsigned long)result.video_frames_during,(unsigned long)result.video_redraws_skipped);
            }
            if(result.speed) {
                char line[160],stream_rate[24];
                snprintf(status.lines[0],KUI_APP_LINE_CAP,"Speed: %lu blocks from LBA %lu (%s)",
                    (unsigned long)result.speed_blocks,(unsigned long)result.speed_lba,
                    result.speed_file_found?"runtime.kui":"data area");
                snprintf(status.lines[1],KUI_APP_LINE_CAP,"Ordinary reader (CMD18 runs): %lu KiB/s",
                    (unsigned long)sci_async_kib_s(result.speed_blocks,result.speed_normal_us));
                if(result.speed_stream_blocks)
                    snprintf(stream_rate,sizeof(stream_rate),"%lu KiB/s",
                        (unsigned long)sci_async_kib_s(result.speed_stream_blocks,result.speed_stream_us));
                else snprintf(stream_rate,sizeof(stream_rate),"not run");
                snprintf(status.lines[2],KUI_APP_LINE_CAP,"Async: CMD17 per block %lu KiB/s, CMD18 stream %s",
                    (unsigned long)sci_async_kib_s(result.speed_async_blocks,result.speed_async_us),stream_rate);
                const struct kui_sci_async_stage *t=&r->streaming;
                uint64_t k=t->passed?t->passed:1u;
                snprintf(line,sizeof(line),"Stream us/block: receive %lu, gap %lu, check %lu; restarts %lu",
                    (unsigned long)(t->receive_us/k),(unsigned long)(t->framing_us/k),
                    (unsigned long)(t->finish_us/k),(unsigned long)t->stream_restarts);
                snprintf(status.lines[3],KUI_APP_LINE_CAP,"%.79s",line);
                snprintf(line,sizeof(line),"Longest interrupt-masked window %llu us (%s%s%s)",
                    (unsigned long long)r->max_irq_masked_us,sci_async_pause_site(r->max_irq_masked_site),
                    r->max_irq_masked_stage<4u?", ":"",
                    r->max_irq_masked_stage<4u?sci_async_pause_stage(r->max_irq_masked_stage):"");
                snprintf(status.lines[4],KUI_APP_LINE_CAP,"%.79s",line);
                const struct kui_sci_async_pause *worst=NULL;
                for(uint32_t i=0;i<r->pause_count && i<KUI_SCI_ASYNC_PAUSES;i++)
                    if(!worst || r->pauses[i].us>worst->us) worst=&r->pauses[i];
                if(worst) snprintf(line,sizeof(line),"Pauses %lu, longest %lu us (%s, %s)",
                    (unsigned long)r->pause_count,(unsigned long)worst->us,
                    sci_async_pause_site(worst->site),sci_async_pause_stage(worst->stage));
                else snprintf(line,sizeof(line),"No pauses: no masked window over 0.5 ms, no call over 1.5 ms");
                snprintf(status.lines[5],KUI_APP_LINE_CAP,"%.79s",line);
                if(!saved) snprintf(status.lines[6],KUI_APP_LINE_CAP,"Report not saved; photograph this result.");
                snprintf(status.lines[7],KUI_APP_LINE_CAP,"Data match %s/%s/%s/%s; recovery %s",
                    result.speed_match?"yes":"NO",
                    !result.speed_stream_blocks?"-":result.speed_stream_match?"yes":"NO",
                    !result.stream_ran?"-":result.stream_match?"yes":"NO",
                    !result.resume_ran?"-":result.resume_match?"yes":"NO",
                    result.recovery_verified?"verified":"not verified");
            }
            if(!status.passed && r->status!=KUI_SCI_ASYNC_OK) {
                /* A failed stream or CMD18 measurement keeps its own counters. */
                const struct kui_sci_async_stage *stage=r->streaming.attempted>r->streaming.passed?&r->streaming:
                    r->cmd18.attempted>r->cmd18.passed?&r->cmd18:r->fast.attempted?&r->fast:&r->slow;
                if(stage->handoff_checks || stage->bus_faults || stage->bus_fault_valid) {
                    snprintf(status.lines[0],KUI_APP_LINE_CAP,"Slow %lu/%lu IRQ%lu  Fast %lu/%lu IRQ%lu",
                        (unsigned long)r->slow.passed,(unsigned long)r->slow.attempted,(unsigned long)r->slow.dma_irqs,
                        (unsigned long)r->fast.passed,(unsigned long)r->fast.attempted,(unsigned long)r->fast.dma_irqs);
                    snprintf(status.lines[1],KUI_APP_LINE_CAP,"Handoff checks %lu retries %lu failures %lu faults %lu",
                        (unsigned long)stage->handoff_checks,(unsigned long)stage->handoff_retries,
                        (unsigned long)stage->handoff_failures,(unsigned long)stage->bus_faults);
                    snprintf(status.lines[2],KUI_APP_LINE_CAP,"Handoff SSR%02lX SCR%02lX SPTR%02lX; CPU batches %lu",
                        (unsigned long)(stage->handoff_ssr&255u),(unsigned long)(stage->handoff_scr&255u),
                        (unsigned long)(stage->handoff_sptr&255u),(unsigned long)stage->overlap_batches);
                }
                if(stage->bus_faults || stage->bus_fault_valid) {
                    snprintf(status.lines[1],KUI_APP_LINE_CAP,"Framing %.18s index %lu; faults %lu",
                        kui_sci_async_framing_name(stage->framing_step),(unsigned long)stage->framing_index,
                        (unsigned long)stage->bus_faults);
                    if(stage->bus_fault_valid)
                        snprintf(status.lines[2],KUI_APP_LINE_CAP,"Before stop: wait%02lX SSR%02lX SCR%02lX SPTR%02lX",
                            (unsigned long)(stage->bus_wait_flag&255u),(unsigned long)(stage->bus_fault_ssr&255u),
                            (unsigned long)(stage->bus_fault_scr&255u),(unsigned long)(stage->bus_fault_sptr&255u));
                    else snprintf(status.lines[2],KUI_APP_LINE_CAP,"First bus fault snapshot unavailable.");
                }
                if(stage->module_reset_attempts || stage->module_reset_failures) {
                    char reset_line[160];
                    if(result.sustained)
                        snprintf(reset_line,sizeof(reset_line),"Reads%lu IRQ%lu Reset%lu/%lu F%lu S%03lX",
                            (unsigned long)result.read_cycles,(unsigned long)stage->dma_irqs,
                            (unsigned long)stage->module_resets,(unsigned long)stage->module_reset_attempts,
                            (unsigned long)stage->module_reset_failures,(unsigned long)stage->module_reset_state);
                    else snprintf(reset_line,sizeof(reset_line),"Slow%lu/%lu IRQ%lu Fast%lu/%lu IRQ%lu Reset%lu/%lu fail%lu state%03lX",
                            (unsigned long)r->slow.passed,(unsigned long)r->slow.attempted,(unsigned long)r->slow.dma_irqs,
                            (unsigned long)r->fast.passed,(unsigned long)r->fast.attempted,(unsigned long)r->fast.dma_irqs,
                            (unsigned long)stage->module_resets,(unsigned long)stage->module_reset_attempts,
                            (unsigned long)stage->module_reset_failures,(unsigned long)stage->module_reset_state);
                    snprintf(status.lines[0],KUI_APP_LINE_CAP,"%.79s",reset_line);
                    if(stage->bus_fault_valid)
                        snprintf(status.lines[2],KUI_APP_LINE_CAP,"Before stop: wait%02lX SSR%02lX SCR%02lX SPTR%02lX STB%02lX/%02lX/%02lX",
                            (unsigned long)(stage->bus_wait_flag&255u),(unsigned long)(stage->bus_fault_ssr&255u),
                            (unsigned long)(stage->bus_fault_scr&255u),(unsigned long)(stage->bus_fault_sptr&255u),
                            (unsigned long)(stage->module_stb_before&255u),(unsigned long)(stage->module_stb_stopped&255u),
                            (unsigned long)(stage->module_stb_after&255u));
                    else if(stage->bus_faults)
                        snprintf(status.lines[2],KUI_APP_LINE_CAP,"No bus snapshot; STB%02lX/%02lX/%02lX",
                            (unsigned long)(stage->module_stb_before&255u),(unsigned long)(stage->module_stb_stopped&255u),
                            (unsigned long)(stage->module_stb_after&255u));
                    else snprintf(status.lines[2],KUI_APP_LINE_CAP,"Handoff SSR%02lX SCR%02lX SPTR%02lX STB%02lX/%02lX/%02lX",
                        (unsigned long)(stage->handoff_ssr&255u),(unsigned long)(stage->handoff_scr&255u),
                        (unsigned long)(stage->handoff_sptr&255u),(unsigned long)(stage->module_stb_before&255u),
                        (unsigned long)(stage->module_stb_stopped&255u),(unsigned long)(stage->module_stb_after&255u));
                }
                if(stage->dma_started)
                    snprintf(status.lines[3],KUI_APP_LINE_CAP,"DMA left %lu CHCR%08lX ERI%lu RXI%lu",
                        (unsigned long)stage->last_remaining,(unsigned long)stage->last_chcr,
                        (unsigned long)stage->sci_error_irqs,(unsigned long)stage->unexpected_rx_irqs);
                snprintf(status.lines[7],KUI_APP_LINE_CAP,"%.9s: DMA%lu SSR%02lX SPTR%02lX R1%02lX TK%02lX",
                    kui_sci_async_phase_name(stage->last_phase),(unsigned long)stage->dma_started,
                    (unsigned long)(stage->snapshot_ssr&255u),(unsigned long)(stage->snapshot_sptr&255u),
                    (unsigned long)(stage->command_response&255u),(unsigned long)(stage->last_token&255u));
                if(!saved && result.recovery_phase!=KUI_SD_ASYNC_RECOVERY_NONE) {
                    const char *detail=result.recovery_result!=KUI_LOADER_SD_OK?
                        kui_loader_sd_result_name(result.recovery_result):!result.recovery_bus_healthy?"bus fault":
                        result.recovery_phase==KUI_SD_ASYNC_RECOVERY_READ && !result.recovery_data_match?"data mismatch":"OK";
                    if(result.recovery_command_valid)
                        snprintf(status.lines[6],KUI_APP_LINE_CAP,"Recover %s: %.24s; CMD%u R1%02X",
                            kui_sd_async_recovery_name(result.recovery_phase),detail,
                            (unsigned)result.recovery_command,(unsigned)result.recovery_response);
                    else snprintf(status.lines[6],KUI_APP_LINE_CAP,"Recover %s: %.24s; no command",
                            kui_sd_async_recovery_name(result.recovery_phase),detail);
                }
                if(result.sustained) {
                    char run_line[160];
                    uint32_t lba=r->fault.valid?r->fault.lba:r->lba;
                    snprintf(run_line,sizeof(run_line),"Elapsed %llu.%03llu s; reads %lu; LBA %lu",
                        (unsigned long long)(result.stress_elapsed_us/1000000u),
                        (unsigned long long)((result.stress_elapsed_us/1000u)%1000u),
                        (unsigned long)result.read_cycles,(unsigned long)lba);
                    snprintf(status.lines[0],KUI_APP_LINE_CAP,"%.79s",run_line);
                    /* Keep framing/reset failures intact. A pure receive/DMA
                     * failure instead needs the active-window and pre-stop
                     * evidence on screen, since quarantine prevents a file. */
                    if(r->fault.valid && !stage->bus_faults && !stage->handoff_failures && !stage->module_reset_failures) {
                        const struct kui_sci_async_fault *f=&r->fault;
                        snprintf(status.lines[1],KUI_APP_LINE_CAP,"Timer%lu DMA%lu Quiet%s SQ%s frames%lu",
                            (unsigned long)result.heartbeat.total_ticks,(unsigned long)result.heartbeat.dma_ticks,
                            result.video_quiet_acknowledged?"ACK":"NO",result.video_sq_drained?"OK":"NO",
                            (unsigned long)result.video_frames_during);
                        snprintf(status.lines[2],KUI_APP_LINE_CAP,"Pre SSR%02lX SCR%02lX OR%08lX event%03lX",
                            (unsigned long)(f->ssr&255u),(unsigned long)(f->scr&255u),
                            (unsigned long)f->dmaor,(unsigned long)f->event);
                        snprintf(status.lines[3],KUI_APP_LINE_CAP,"DMA left %lu CHCR%08lX ERI%lu RXI%lu",
                            (unsigned long)f->tcr,(unsigned long)f->chcr,
                            (unsigned long)stage->sci_error_irqs,(unsigned long)stage->unexpected_rx_irqs);
                        if(!saved && result.recovery_phase==KUI_SD_ASYNC_RECOVERY_NONE) {
                            if(f->context_valid)
                                snprintf(status.lines[6],KUI_APP_LINE_CAP,"PC%08lX SR%08lX request %llu us",
                                    (unsigned long)f->pc,(unsigned long)f->sr,(unsigned long long)f->request_elapsed_us);
                            else snprintf(status.lines[6],KUI_APP_LINE_CAP,"No IRQ context; request %llu us",
                                (unsigned long long)f->request_elapsed_us);
                        }
                    }
                }
            }
            kui_log("SCI async probe: %s; report %s",result.message,saved?path:"not saved");
            kui_sd_disconnect();
        } else {
            snprintf(status.message,sizeof(status.message),"SCI unavailable; probe did not start. See Diagnostics.");
            status.errors=1;
        }
    }
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(music.playing && !result.restart_required) kui_music_resume();
    mutex_lock(&lock);sci_async_status=status;mutex_unlock(&lock);
}

#endif
static bool scan_cancel(void *ctx) { (void)ctx;return kui_cancelled(); }
static uint64_t scan_now(void *ctx) { (void)ctx;return timer_ms_gettime64(); }
static void scan_progress(void *ctx,const struct kui_scan_status *status) {
    (void)ctx;
    struct kui_app_status view={.done=status->done,.total=status->total,
        .errors=status->bad_sectors+status->unsupported_sectors+status->crc_mismatches+status->sha_mismatches,
        .complete=status->complete,.passed=status->result==KUI_SCAN_CLEAN && status->complete,
        .stopped=status->result==KUI_SCAN_STOPPED,.line_count=5};
    snprintf(view.message,sizeof(view.message),"%s",status->message);
    snprintf(view.lines[0],KUI_APP_LINE_CAP,"Track %u / %u",status->track,status->tracks);
    snprintf(view.lines[1],KUI_APP_LINE_CAP,"Data sectors %lu  Audio sectors %lu",
        (unsigned long)status->data_sectors,(unsigned long)status->audio_sectors);
    snprintf(view.lines[2],KUI_APP_LINE_CAP,"Bad sectors %lu  Unsupported %lu",
        (unsigned long)status->bad_sectors,(unsigned long)status->unsupported_sectors);
    snprintf(view.lines[3],KUI_APP_LINE_CAP,"CRC mismatches %lu  SHA mismatches %lu",
        (unsigned long)status->crc_mismatches,(unsigned long)status->sha_mismatches);
    snprintf(view.lines[4],KUI_APP_LINE_CAP,"%s",status->reference_hashes?
        "Recorded hashes checked; track files are read-only.":
        "Structural scan only; no expected hashes/audio verification.");
    if(status->catalogue_checked) {
        view.line_count=7;
        snprintf(view.lines[4],KUI_APP_LINE_CAP,"%.16s: %.59s",
            status->catalogue.catalog,kui_known_text(status->catalogue.result));
        snprintf(view.lines[5],KUI_APP_LINE_CAP,"%.79s",status->catalogue.name[0]?
            status->catalogue.name:"No matching reference title identified.");
        snprintf(view.lines[6],KUI_APP_LINE_CAP,"%s",status->reference_hashes?
            "Manifest hashes checked too; original files are read-only.":
            "No manifest; only FULL TRACK MATCH checks all audio too.");
    }
    if(status->storage_unstable || status->sampled || status->guard_cleared) {
        unsigned line=view.line_count<KUI_APP_LINES?view.line_count++:KUI_APP_LINES-1;
        snprintf(view.lines[line],KUI_APP_LINE_CAP,"%s Repeats %lu; changed chunks %lu",
            status->storage_unstable?"Repair blocked.":status->guard_cleared?"Repair allowed.":"Samples agree.",
            (unsigned long)status->sampled,(unsigned long)status->unstable_chunks);
    }
    mutex_lock(&lock);scan_status=view;mutex_unlock(&lock);
}
static void scan_operation(void) {
    struct kui_scan_status result={.result=KUI_SCAN_FAILED};
    snprintf(result.message,sizeof(result.message),"Could not connect SD for Advanced CRC scan.");
    const struct kui_scan_ops ops={.cancelled=scan_cancel,.now_ms=scan_now,
        .progress=scan_progress,.log=kui_log};
#if KUI_SCI2_RIPPER
    kui_sci2_reset_failure();
#endif
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
#if KUI_SCI2_SPECIAL_GUI
    /* Advanced CRC can publish evidence and change recovery guards. Keep
     * the saved job pinned through the full writable capture trial. */
    struct kui_storage_session card={0};
    const char *problem=kui_storage_session_open(&card,false);
    bool capture=!problem && card.sci2 && !kui_cancelled();
    if(capture) {
        kui_music_capture_begin();
        if(!kui_sci2_native_trial(&card,true))
            problem="SCI2 checks incomplete. Scan did not start.";
    }
    if(!problem && !kui_cancelled()) kui_recovery_scan(scan_path_pending,&ops,&result);
    else if(kui_cancelled() || kui_storage_session_stopped(problem)) {
        result.result=KUI_SCAN_STOPPED;
        snprintf(result.message,sizeof(result.message),"Stopped before scan.");
    } else snprintf(result.message,sizeof(result.message),"%s",problem);
    const char *close_error=kui_storage_session_close(&card);
    bool halted=kui_sci2_storage_blocked();
    if(close_error || halted) {
        result.result=KUI_SCAN_FAILED;
        result.complete=false;
        if(halted) snprintf(result.message,sizeof(result.message),"Power off. SCI2 %.50s",kui_sci2_failure());
        else snprintf(result.message,sizeof(result.message),"%s",close_error);
    }
    if(capture) kui_music_capture_end(halted);
#else
    if(kui_sd_connect()) {
#if KUI_SCI2_RIPPER
        /* The folder verifier never writes a track, but it does sync and
         * publish evidence and can set or retire a recovery guard. Keep its
         * independent sector rereads and use the full writable preflight. */
        if(kui_storage_selected()==KUI_STORAGE_SCI && kui_storage_active()==KUI_STORAGE_SCI &&
           !kui_cd_audio_owns_drive() && !kui_disc_reset_required()) {
#if KUI_SCI2_STORAGE_GUI
            kui_music_capture_begin();
#else
            struct kui_music_status music;
            kui_music_status_copy(&music);
            if(music.playing) kui_music_pause();
#endif
            kui_log("SCI2 Advanced CRC: saved tracks, report and recovery evidence");
            if(kui_sci2_saved_open(true)) {
                kui_recovery_scan(scan_path_pending,&ops,&result);
                if(!kui_sci2_capture_close()) {
                    result.result=KUI_SCAN_FAILED;
                    result.complete=false;
                    snprintf(result.message,sizeof(result.message),"SCI2 scan close failed. Check Diagnostics.");
                }
            } else {
                result.result=kui_cancelled()?KUI_SCAN_STOPPED:KUI_SCAN_FAILED;
                snprintf(result.message,sizeof(result.message),"SCI2 checks incomplete. Scan did not start.");
            }
            if(kui_sci2_storage_blocked()) {
                result.result=KUI_SCAN_FAILED;
                result.complete=false;
                snprintf(result.message,sizeof(result.message),"Power off. SCI2 %.50s",kui_sci2_failure());
            }
#if KUI_SCI2_STORAGE_GUI
            kui_music_capture_end(kui_sci2_storage_blocked());
#else
            else if(music.playing) kui_music_resume();
#endif
        } else
#endif
        {
            kui_recovery_scan(scan_path_pending,&ops,&result);
            kui_sd_disconnect();
        }
    }
#endif
    scan_progress(NULL,&result);
    mutex_lock(&lock);
    scan_status.complete=true;
    if(result.result==KUI_SCAN_FAILED && !scan_status.errors) scan_status.errors=1;
    mutex_unlock(&lock);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    const char *outcome=result.result==KUI_SCAN_CLEAN?"clean":
        result.result==KUI_SCAN_ISSUES?"issues found":result.result==KUI_SCAN_STRUCTURAL?
        "structural checks complete; expected hashes unavailable":result.result==KUI_SCAN_STOPPED?"stopped":"failed";
    kui_log("Advanced CRC scan: %s",outcome);
    save_report("auto Advanced CRC",outcome,true);
}
static void repair_progress(void *ctx,const struct kui_repair_status *status) {
    (void)ctx;
    struct kui_app_status view={.complete=status->complete,.stopped=status->result==KUI_REPAIR_STOPPED,
        .errors=status->result==KUI_REPAIR_FAILED?1u:0u,.done=status->done,.total=status->total,.line_count=4};
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    snprintf(view.lines[0],KUI_APP_LINE_CAP,"%s track %u/%u; FAD %lu",status->resumed?"Resuming":"Repairing",
        status->track,status->tracks,(unsigned long)status->fad);
    snprintf(view.lines[1],KUI_APP_LINE_CAP,"Suspects %lu; repaired %lu; unresolved %lu",
        (unsigned long)status->suspects,(unsigned long)status->repaired,(unsigned long)status->unresolved);
    snprintf(view.lines[2],KUI_APP_LINE_CAP,"%s",status->storage_unstable?
        "Storage readbacks differ; optical repair blocked.":status->audio_unverified?
        "Audio cannot be validated from sector parity.":status->in_place?
        "Repairing original tracks; durable backups retained.":"Original saved dump is read-only.");
    snprintf(view.lines[3],KUI_APP_LINE_CAP,"%.79s",status->job);
    if(status->pass) {
        view.line_count=5;
        if(repair_passes_pending)snprintf(view.lines[4],KUI_APP_LINE_CAP,"Recovery pass %u/%u; B keeps progress",(unsigned)status->pass,repair_passes_pending);
        else snprintf(view.lines[4],KUI_APP_LINE_CAP,"Recovery pass %u; until stopped; B keeps progress",(unsigned)status->pass);
    }
    if(status->alternate_identity) {
        view.line_count=5;
        snprintf(view.lines[4],KUI_APP_LINE_CAP,"Identity: verified saved prefixes and fixed recovery anchors");
    }
    if(status->catalogue_checked) {
        view.line_count=6;
        snprintf(view.lines[4],KUI_APP_LINE_CAP,"%.12s: %.53s",status->catalogue.catalog,kui_known_text(status->catalogue.result));
        snprintf(view.lines[5],KUI_APP_LINE_CAP,"%.68s",status->catalogue.name);
        view.passed=status->complete && status->result==KUI_REPAIR_COMPLETE && status->catalogue.result==KUI_KNOWN_FULL_MATCH;
    }
    mutex_lock(&lock);scan_status=view;mutex_unlock(&lock);
}
static void forensic_progress(void *ctx,const struct kui_forensic_status *status) {
    (void)ctx;
    struct kui_app_status view={.complete=status->complete,.stopped=status->result==KUI_FORENSIC_STOPPED,
        .errors=status->result==KUI_FORENSIC_FAILED?1u:0u,.done=status->done,.total=status->total,.line_count=4};
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    snprintf(view.lines[0],KUI_APP_LINE_CAP,"Track %u/%u; suspects %lu",status->track,status->tracks,(unsigned long)status->suspects);
    snprintf(view.lines[1],KUI_APP_LINE_CAP,"Reopened %lu; differing %lu; unsupported %lu",
        (unsigned long)status->sampled,(unsigned long)status->unstable,(unsigned long)status->unsupported);
    snprintf(view.lines[2],KUI_APP_LINE_CAP,"%s",status->limit_reached?
        "Sample limit reached; remaining sectors not sampled.":"Stable samples do not establish a correct dump.");
    snprintf(view.lines[3],KUI_APP_LINE_CAP,"%.79s",status->report);
    mutex_lock(&lock);scan_status=view;mutex_unlock(&lock);
}
static enum kui_read_result recovery_read(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    enum kui_read_result result=kui_disc_read_raw(ctx,fad,sectors,out);
    mutex_lock(&lock);bool reset=drive_reset_required;mutex_unlock(&lock);
    /* The existing reader uses FATAL for a clean user cancellation too. The
     * recovery engine sees B before another read/write; genuine poisoned drive
     * failures retain priority and never become placeholders. */
    if(result==KUI_READ_FATAL && kui_cancelled() && !reset) return KUI_READ_RETRY;
    return result;
}
static enum kui_read_result salvage_read(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    enum kui_read_result result=kui_disc_read_salvage(ctx,fad,sectors,out);
    mutex_lock(&lock);bool reset=drive_reset_required;mutex_unlock(&lock);
    /* Salvage permits the drive more time for damaged media, while retaining
     * the same clean-Stop translation and genuine fatal-state priority. */
    if(result==KUI_READ_FATAL && kui_cancelled() && !reset)return KUI_READ_RETRY;
    return result;
}
static bool prepare_recovery_disc(struct kui_capture_plan *plan) {
    struct kui_toc sessions[2];bool is_cd=false;
    if(!(recovery_cd_pending?kui_disc_prepare_capture(sessions,&is_cd):kui_disc_prepare(sessions)))return false;
    if(kui_cancelled())return false;
    if(is_cd)kui_log("Recovery CD scope: user-declared single session; TOC INDEX01 intervals");
    return is_cd?kui_plan_cd_tracks(&sessions[0],plan):kui_plan_tracks(sessions,plan);
}
static void recovery_dashboard_admitted(const char *job) {
    mutex_lock(&lock);
    /* The title is an insertion label only. The caller has already admitted
     * this job through saved anchors; no title comparison selects a job. */
    kui_recovery_dashboard_admit(&recovery_dashboard,job,
        disc_snapshot.state==KUI_DISC_IDENTITY_READY?disc_snapshot.title:NULL);
    mutex_unlock(&lock);
}
static void recovery_dashboard_guard_refresh(const char *job) {
    if(!kui_recovery_dashboard_job(job))return;
    /* This small read-only check runs on the existing worker after admission,
     * while storage is connected. Browsing and drawing perform no card I/O. */
    FATFS fs;bool allowed=false;
    if(kui_mount(&fs,kui_log)) {
        allowed=kui_recovery_guard_check(job,NULL);
        if(f_mount(NULL,"0:",0)!=FR_OK)allowed=false;
    }
    mutex_lock(&lock);
    kui_recovery_dashboard_guard(&recovery_dashboard,job,!allowed);
    mutex_unlock(&lock);
    if(!allowed)salvage_session_forget();
}
static bool salvage_session_card(uint8_t digest[32]) {
    struct kui_vmu_sd_identity card;
#if KUI_SCI2_STORAGE_GUI
    if(!kui_storage_session_identity(&card))return false;
#else
    if(!kui_sd_card_identity(&card))return false;
#endif
    /* Avoid structure padding and host byte order in the card binding. */
    uint8_t geometry[9];
    for(unsigned i=0;i<8;++i)geometry[i]=(uint8_t)(card.sectors>>(i*8));
    geometry[8]=card.high_capacity?1u:0u;
    struct kui_sha256 hash;kui_sha256_init(&hash);
    kui_sha256_update(&hash,"KUI-SALVAGE-CARD1",17);
    kui_sha256_update(&hash,card.cid,sizeof(card.cid));
    kui_sha256_update(&hash,geometry,sizeof(geometry));
    kui_sha256_digest(&hash,digest);return true;
}
/* Even the read comparisons can publish evidence. Keep one writable
 * session across discovery, the engine's remounts and final guard reads.
 * A pending optical command must not fall through to an ordinary SD job. */
static const char *recovery_storage_open(struct kui_storage_session *card) {
    if(kui_disc_read_pending(NULL) || kui_disc_reset_required())
        return "Drive unavailable. Check Diagnostics before recovery.";
    return kui_storage_session_open(card,true);
}
static void repair_operation(bool forensic) {
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    const char *problem=NULL;
    if(forensic) {
        struct kui_forensic_status result={.result=KUI_FORENSIC_FAILED,.complete=true};
        snprintf(result.message,sizeof(result.message),"Could not connect storage for reread evidence.");
        const struct kui_forensic_ops ops={.cancelled=scan_cancel,.now_ms=scan_now,
            .progress=forensic_progress,.log=kui_log};
        problem=recovery_storage_open(&card);
        if(!problem) {
            kui_recovery_forensic(scan_path_pending,&ops,&result);
            problem=kui_storage_session_close(&card);
        }
        if(problem) {
            result.result=kui_storage_session_stopped(problem)?KUI_FORENSIC_STOPPED:KUI_FORENSIC_FAILED;
            snprintf(result.message,sizeof(result.message),"%s",problem);
        }
        result.complete=true;forensic_progress(NULL,&result);
        save_report("auto suspect reread",result.result==KUI_FORENSIC_STABLE?"sampled reads stable":
            result.result==KUI_FORENSIC_UNSTABLE?"sampled reads differ":result.result==KUI_FORENSIC_STOPPED?"stopped":"failed",true);
    } else {
        struct kui_repair_status result={.result=KUI_REPAIR_FAILED,.complete=true};
        snprintf(result.message,sizeof(result.message),"Could not prepare matching disc and storage.");
        struct kui_capture_plan plan;
        const struct kui_repair_options options={.attempts=repair_attempts_pending,.progress=repair_progress,
            .continuous=true,.passes=repair_passes_pending,.in_place=repair_in_place_pending,
            .new_copy=repair_new_copy_pending,
            .allow_saved_identity=repair_saved_identity_pending && !repair_in_place_pending};
        const struct kui_capture_ops ops={.read=recovery_read,.cancelled=scan_cancel,
            .now_ms=scan_now,.log=kui_log,.build=KUI_BUILD_ID,.recover=kui_disc_recover};
        if(prepare_recovery_disc(&plan) && !kui_cancelled() && !(problem=recovery_storage_open(&card))) {
            kui_repair_copy(scan_path_pending,&plan,&ops,&options,&result);
            problem=kui_storage_session_close(&card);
        }
        if(problem) {
            result.result=kui_storage_session_stopped(problem)?KUI_REPAIR_STOPPED:KUI_REPAIR_FAILED;
            snprintf(result.message,sizeof(result.message),"%s",problem);
        }
        if(repair_new_copy_pending && result.resume_ready) {
            mutex_lock(&lock);repair_new_copy_created=true;mutex_unlock(&lock);
        }
        result.complete=true;repair_progress(NULL,&result);
        save_report(repair_in_place_pending?"auto in-place repair":"auto repair copy",result.result==KUI_REPAIR_COMPLETE?"repair completed":
            result.result==KUI_REPAIR_UNRESOLVED?"unresolved copy":result.result==KUI_REPAIR_STOPPED?"stopped":"failed",true);
    }
}
static void salvage_progress(void *ctx,const struct kui_salvage_status *status) {
    (void)ctx;
    struct kui_app_status view;
    kui_salvage_display_status(&view,status);
    mutex_lock(&lock);
    if(kui_recovery_dashboard_job(status->job)) {
        /* NEW publishes its admitted folder through progress. Existing jobs
         * have already passed latest() before this callback is installed. */
        kui_recovery_dashboard_admit(&recovery_dashboard,status->job,
            disc_snapshot.state==KUI_DISC_IDENTITY_READY?disc_snapshot.title:NULL);
        /* A partial first pass cannot know how many unread sectors remain;
         * a partially replayed journal must not look like a complete count. */
        if(status->first_pass_complete && status->sd_phase!=KUI_SALVAGE_SD_JOURNAL)
            kui_recovery_dashboard_counts(&recovery_dashboard,status->job,
                status->targets,status->recovered,status->remaining);
    }
    salvage_status=view;mutex_unlock(&lock);
}
static void salvage_check_progress(void *ctx,const struct kui_salvage_check_status *status) {
    const struct kui_salvage_status *receipt=ctx;
    salvage_progress(NULL,receipt);
    mutex_lock(&lock);struct kui_app_status view=salvage_status;mutex_unlock(&lock);
    view.complete=status->complete;
    view.stopped=status->result==KUI_SALVAGE_CHECK_STOPPED;
    view.passed=status->complete && status->catalogue_checked && status->catalogue.result==KUI_KNOWN_FULL_MATCH;
    if(status->total) {view.done=status->done;view.total=status->total;}
    view.line_count=7;
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    if(status->verifying_files)
        snprintf(view.lines[0],KUI_APP_LINE_CAP,"Readback track %u/%u; recovered files retained",status->track,status->tracks);
    else
        snprintf(view.lines[0],KUI_APP_LINE_CAP,"Recovered %u tracks; all recorded holes resolved",receipt->tracks);
    snprintf(view.lines[3],KUI_APP_LINE_CAP,"%s",status->saved_verified?
        "Saved bytes: every track byte read back and verified.":status->verifying_files?
        "Saved bytes: full track readback in progress.":status->readback_requested?
        "Saved bytes: full readback did not complete.":"Saved bytes: not read back; recovery CRCs used.");
    if(status->catalogue_checked) {
        snprintf(view.lines[4],KUI_APP_LINE_CAP,"%.12s: %.53s",status->catalogue.catalog,kui_known_text(status->catalogue.result));
        snprintf(view.lines[5],KUI_APP_LINE_CAP,"%.68s",status->catalogue.name[0]?
            status->catalogue.name:"No matching reference title identified.");
    } else {
        snprintf(view.lines[4],KUI_APP_LINE_CAP,"Catalogue: comparison not complete.");
        view.lines[5][0]=0;
    }
    snprintf(view.lines[6],KUI_APP_LINE_CAP,"%.68s",status->report[0]?status->report:receipt->job);
    mutex_lock(&lock);salvage_status=view;mutex_unlock(&lock);
}
static void speed_probe_progress(void *ctx,const struct kui_drive_speed_probe_status *status) {
    (void)ctx;
    static const char *const names[]={"Original","Maximum","1x requested","2x requested","4x requested",
        "6x requested","8x requested","10x requested","12x requested"};
    struct kui_app_status view={.done=status->done,.total=status->total,.line_count=9,
        .complete=status->complete,.stopped=status->stopped,
        .passed=status->complete && !status->failed && !status->budget_expired,
        .errors=status->failed?1u:0u};
    snprintf(view.message,sizeof(view.message),"%s",status->message);
    for(unsigned p=0;p<9;++p) {
        if(!status->tried[p])snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: pending",names[p]);
        else if(!status->verified[p])snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: settings not verified; skipped",names[p]);
        else snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: matched %u/%u regions; read %" PRIu64 " ms",
            names[p],status->matched[p],status->attempted[p],status->read_ms[p]);
    }
    mutex_lock(&lock);salvage_status=view;mutex_unlock(&lock);
}
static void speed_probe_operation(void) {
    struct kui_drive_speed_probe_status result={0};struct kui_capture_plan plan;
    const struct kui_capture_ops ops={.read=salvage_read,.cancelled=scan_cancel,
        .now_ms=scan_now,.log=kui_log,.build=KUI_BUILD_ID};
    kui_disc_timing_reset();
    snprintf(result.message,sizeof(result.message),"Preparing read-only drive speed probe");
    speed_probe_progress(NULL,&result);
    bool ran=false;
    if(prepare_recovery_disc(&plan) && !kui_cancelled() && kui_disc_controls_trial_begin()) {
        kui_disc_timing_phase(NULL,true);
        ran=kui_drive_speed_probe_run(&plan,&ops,kui_disc_controls_speed_select,speed_probe_progress,&result);
        kui_disc_timing_phase(NULL,false);kui_disc_timing_report();
    } else {
        result.stopped=kui_cancelled();result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"%s",result.stopped?"Speed probe stopped":
            "Could not prepare drive controls; see Diagnostics");
    }
    bool restored=kui_disc_controls_end();
    if(!restored) {
        result.failed=true;
        snprintf(result.message,sizeof(result.message),"Drive unavailable. Restart console; recovery jobs unchanged.");
        mutex_lock(&lock);drive_reset_required=true;mutex_unlock(&lock);
    }
    speed_probe_progress(NULL,&result);
    mutex_lock(&lock);salvage_status.complete=true;mutex_unlock(&lock);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    kui_log("SPEED probe end restored=%u complete=%u stopped=%u failed=%u budget=%u; no recovery jobs opened or changed",
        restored?1u:0u,result.complete?1u:0u,result.stopped?1u:0u,result.failed?1u:0u,result.budget_expired?1u:0u);
    save_report("auto drive speed support probe",!restored?"restart required":result.stopped?"stopped":
        result.budget_expired?"soft budget reached":ran?"speed probe finished":"speed probe failed",true);
}
struct saved_read_evidence {
    unsigned captured,profile;
    bool profile_active,sci2;
    struct kui_sci_sd_stats before;
};
static void saved_read_bus_summary(struct saved_read_evidence *e) {
    if(!e->profile_active)return;
    struct kui_sci_sd_stats after;kui_sci_sd_stats_get(&after);
    kui_log("SAVED READ SCI profile=%u DMA_rx_blocks=%" PRIu32 " PIO_block_attempts=%" PRIu32 " bus_failures=%" PRIu32
        "; includes metadata and evidence I/O",e->profile,after.rx_blocks-e->before.rx_blocks,
        after.polled_blocks-e->before.polled_blocks,after.failures-e->before.failures);
    e->profile_active=false;
}
static void saved_read_observe(void *ctx,unsigned profile,uint32_t slot,const char *problem,
    const uint8_t record[KUI_SAVED_READ_RECORD_BYTES]) {
    struct saved_read_evidence *e=ctx;
    if(profile>=KUI_SAVED_READ_PROFILES || (e->captured&(1u<<profile)))return;
    e->captured|=1u<<profile;
    FRESULT r=f_mkdir("0:/KUI/probes");
    if(r!=FR_OK && r!=FR_EXIST) {kui_log("Saved-read evidence directory unavailable");return;}
    char path[128];FIL file;bool opened=false;
    for(unsigned n=0;n<10000;++n) {
        snprintf(path,sizeof(path),"0:/KUI/probes/saved-read-%04u-p%u-s%" PRIu32 ".bin",n,profile,slot);
        r=f_open(&file,path,FA_WRITE|FA_CREATE_NEW);
        if(r==FR_OK) {opened=true;break;}
        if(r!=FR_EXIST)break;
    }
    if(!opened) {kui_log("Saved-read evidence file unavailable; no source file was opened for writing");return;}
    UINT put=0;
    bool ok=f_write(&file,record,KUI_SAVED_READ_RECORD_BYTES,&put)==FR_OK &&
        put==KUI_SAVED_READ_RECORD_BYTES && f_sync(&file)==FR_OK;
    if(f_close(&file)!=FR_OK)ok=false;
    kui_log("Saved-read observation %s: %s; profile=%u slot=%" PRIu32 " problem=%s",
        ok?"saved":"save incomplete",path+2,profile,slot,problem);
}
static void saved_read_progress(void *ctx,const struct kui_saved_read_probe_status *status) {
    struct saved_read_evidence *e=ctx;
    if(e && !e->sci2 && status->profile<KUI_SAVED_READ_PROFILES && status->tried[status->profile] &&
       kui_storage_active()==KUI_STORAGE_SCI && (!e->profile_active || e->profile!=status->profile)) {
        saved_read_bus_summary(e);
        e->profile=status->profile;kui_sci_sd_stats_get(&e->before);e->profile_active=true;
    }
    struct kui_app_status view={.complete=status->complete,.stopped=status->stopped,
        .passed=status->complete && !status->failed && !status->inconsistent,
        .errors=(status->failed || status->inconsistent)?1u:0u,
        .done=status->done,.total=status->total,.line_count=8};
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    for(unsigned step=0;step<KUI_SAVED_READ_PROFILES;++step) {
        unsigned p=kui_saved_read_probe_profile_at_step(step);
        const char *name=kui_saved_read_probe_profile_name(p);
        if(!status->tried[p])snprintf(view.lines[step],KUI_APP_LINE_CAP,"%s: pending",name);
        else snprintf(view.lines[step],KUI_APP_LINE_CAP,"%s: %lu/%lu; bad %lu; %" PRIu64 " ms",
            name,(unsigned long)status->processed[p],(unsigned long)status->records,
            (unsigned long)status->invalids[p],status->read_ms[p]);
    }
    snprintf(view.lines[4],KUI_APP_LINE_CAP,"%.79s",status->job);
    if(status->first_bad_seen)snprintf(view.lines[5],KUI_APP_LINE_CAP,"First bad: profile %u slot %lu; %.38s",
        status->first_bad_profile,(unsigned long)status->first_bad_slot,status->first_problem);
    else snprintf(view.lines[5],KUI_APP_LINE_CAP,"%s",status->budget_expired?
        "Five-minute budget reached; comparison incomplete.":"Comparing saved candidate bytes; no sector repairs.");
    snprintf(view.lines[6],KUI_APP_LINE_CAP,"Bad observations, if any, saved under /KUI/probes/.");
    snprintf(view.lines[7],KUI_APP_LINE_CAP,"Quarantine remains; this test does not authorize repair.");
    mutex_lock(&lock);salvage_status=view;mutex_unlock(&lock);
}
static void saved_read_probe_operation(void) {
    struct kui_saved_read_probe_status result={0};struct saved_read_evidence evidence={0};
    struct kui_capture_plan plan;
    const struct kui_capture_ops discovery={.read=salvage_read,.cancelled=scan_cancel,
        .now_ms=scan_now,.log=kui_log,.build=KUI_BUILD_ID};
    const struct kui_saved_read_probe_ops ops={.ctx=&evidence,.cancelled=scan_cancel,
        .now_ms=scan_now,.progress=saved_read_progress,.log=kui_log,.observe=saved_read_observe};
    snprintf(result.message,sizeof(result.message),"Identifying the matching saved salvage job");
    saved_read_progress(NULL,&result);
    bool ran=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    const char *problem=NULL;
    if(prepare_recovery_disc(&plan) && !kui_cancelled() && !(problem=recovery_storage_open(&card))) {
        evidence.sci2=card.sci2;
        if(card.sci2) kui_log("SAVED READ SCI2: per-profile read times, session-wide transfer totals");
        if(kui_salvage_latest(&plan,&discovery,salvage_path_pending)) {
            recovery_dashboard_admitted(salvage_path_pending);
            ran=kui_saved_read_probe_run(salvage_path_pending,&ops,&result);
            recovery_dashboard_guard_refresh(salvage_path_pending);
        } else {
            result.stopped=kui_cancelled();result.failed=!result.stopped;
            snprintf(result.message,sizeof(result.message),"No matching saved job; see Diagnostics");
        }
        saved_read_bus_summary(&evidence);
        problem=kui_storage_session_close(&card);
    } else {
        result.stopped=kui_cancelled();result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"Could not prepare the saved-read comparison");
    }
    if(problem) {
        result.complete=ran=false;
        result.stopped=kui_storage_session_stopped(problem);result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"%s",problem);
    }
    if(!kui_disc_controls_end()) {
        result.failed=true;
        mutex_lock(&lock);drive_reset_required=true;mutex_unlock(&lock);
    }
    saved_read_progress(NULL,&result);
    mutex_lock(&lock);salvage_status.complete=true;mutex_unlock(&lock);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    kui_log("Saved-read probe end complete=%u inconsistent=%u failed=%u stopped=%u budget=%u; quarantine unchanged",
        result.complete?1u:0u,result.inconsistent?1u:0u,result.failed?1u:0u,result.stopped?1u:0u,result.budget_expired?1u:0u);
    save_report("auto saved repair read comparison",result.failed?"saved-read comparison failed":result.stopped?"stopped":
        result.budget_expired?"comparison budget reached":ran?"candidate observations agree; repair remains blocked":
        result.inconsistent?"saved candidate observations differ; repair remains blocked":"saved-read comparison failed",true);
}
static void salvage_revalidate_progress(void *ctx,const struct kui_salvage_revalidate_status *status) {
    (void)ctx;
    static const char *const phases[]={"Preparing","Header","Journal","Repair records","Track data","Final checks"};
    const char *phase=(unsigned)status->phase<sizeof(phases)/sizeof(phases[0])?phases[status->phase]:"Unknown";
    bool ended=status->complete || status->failed || status->stopped;
    struct kui_app_status view={.complete=ended,.stopped=status->stopped,
        .passed=status->complete && !status->failed && !status->stopped && status->guard_cleared,
        .errors=status->failed?1u:0u,.done=status->bytes_done,.total=status->bytes_total,.line_count=8};
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    snprintf(view.lines[0],KUI_APP_LINE_CAP,"Phase: %s; track %u/%u",phase,status->track,status->tracks);
    snprintf(view.lines[1],KUI_APP_LINE_CAP,"Read %" PRIu64 " / %" PRIu64 " MiB; repeated reads included",
        status->bytes_done>>20,status->bytes_total>>20);
    snprintf(view.lines[2],KUI_APP_LINE_CAP,"Targets %lu; saved repairs %lu; candidate records %lu",
        (unsigned long)status->targets,(unsigned long)status->recovered,(unsigned long)status->candidates);
    snprintf(view.lines[3],KUI_APP_LINE_CAP,"%.79s",status->job);
    snprintf(view.lines[4],KUI_APP_LINE_CAP,"Checks journal, repair records and every saved track byte.");
    snprintf(view.lines[5],KUI_APP_LINE_CAP,"%s",status->guard_cleared?
        "Quarantine cleared after full saved-data validation.":
        ended?"Recheck storage before continuing recovery.":
        "A full job scan can take tens of minutes; B stops safely.");
    snprintf(view.lines[6],KUI_APP_LINE_CAP,"Saved source files are not repaired or rewritten.");
    snprintf(view.lines[7],KUI_APP_LINE_CAP,"%s",status->guard_cleared?
        "Choose Continue recovery when ready.":"No optical recovery starts during this check.");
    mutex_lock(&lock);
    if(status->phase>=KUI_SALVAGE_REVALIDATE_CANDIDATES)
        kui_recovery_dashboard_counts(&recovery_dashboard,status->job,
            status->targets,status->recovered,status->targets-status->recovered);
    salvage_status=view;mutex_unlock(&lock);
}
static void salvage_revalidate_operation(void) {
    struct kui_salvage_revalidate_status result={0};struct kui_capture_plan plan;
    const struct kui_capture_ops ops={.read=salvage_read,.cancelled=scan_cancel,
        .now_ms=scan_now,.log=kui_log,.build=KUI_BUILD_ID};
    snprintf(result.message,sizeof(result.message),"Identifying the matching saved salvage job");
    salvage_revalidate_progress(NULL,&result);
    bool ran=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    const char *problem=NULL;
    if(prepare_recovery_disc(&plan) && !kui_cancelled() && !(problem=recovery_storage_open(&card))) {
        if(kui_salvage_latest(&plan,&ops,salvage_path_pending)) {
            recovery_dashboard_admitted(salvage_path_pending);
            ran=kui_salvage_revalidate(&plan,&ops,salvage_path_pending,salvage_revalidate_progress,&result);
            if(!ran)recovery_dashboard_guard_refresh(salvage_path_pending);
        } else {
            result.stopped=kui_cancelled();result.failed=!result.stopped;
            snprintf(result.message,sizeof(result.message),"No matching saved job; quarantine was not cleared");
        }
        problem=kui_storage_session_close(&card);
    } else {
        result.stopped=kui_cancelled();result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"Could not prepare full saved-data revalidation");
    }
    /* A close failure can leave the on-card guard uncertain. Withhold
     * dashboard clearance without attempting to rewrite that guard. */
    if(problem) {
        result.complete=result.guard_cleared=ran=false;
        result.stopped=kui_storage_session_stopped(problem);result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"%s",problem);
    }
    if(ran || (problem && result.failed)) {
        mutex_lock(&lock);
        kui_recovery_dashboard_guard(&recovery_dashboard,result.job,!ran);
        mutex_unlock(&lock);
    }
    bool restored=kui_disc_controls_end();
    if(!restored) {
        result.failed=true;
        snprintf(result.message,sizeof(result.message),"Drive needs restart; see saved-data result below");
        mutex_lock(&lock);drive_reset_required=true;mutex_unlock(&lock);
    }
    salvage_revalidate_progress(NULL,&result);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    kui_log("Salvage revalidation end complete=%u failed=%u stopped=%u guard_cleared=%u bytes=%" PRIu64 "/%" PRIu64
        "; no optical recovery started",result.complete?1u:0u,result.failed?1u:0u,result.stopped?1u:0u,
        result.guard_cleared?1u:0u,result.bytes_done,result.bytes_total);
    save_report("auto saved salvage revalidation",!restored?"drive restart required; see saved-data result":
        problem && result.failed?"storage error; quarantine state unconfirmed":
        result.stopped?"stopped; quarantine was not cleared":ran?"full saved-data checks passed; recovery idle":
        "saved-data revalidation failed; quarantine was not cleared",true);
}
static void g1_mode_progress(void *ctx,const struct kui_g1_mode_probe_status *status) {
    (void)ctx;
    static const char *const names[]={"Maximum","1x","2x","4x","6x","8x","10x","12x"};
    struct kui_app_status view={.complete=status->complete,.stopped=status->stopped,
        .errors=(status->failed || status->restart_required)?1u:0u,.done=status->done,.total=status->total,.line_count=9};
    snprintf(view.message,sizeof(view.message),"%.127s",status->message);
    for(unsigned p=0;p<KUI_G1_MODE_CHOICES;++p) {
        if(!status->tried[p])snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: pending",names[p]);
        else if(status->observed_valid[p])snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: returned code %u; %s; diff %03x",
            names[p],status->observed[p][2],status->verified[p]?"mode verified":"mode differs",status->difference[p]);
        else snprintf(view.lines[p],KUI_APP_LINE_CAP,"%s: %.60s",names[p],kui_g1_probe_result_name(status->attempt[p]));
    }
    snprintf(view.lines[8],KUI_APP_LINE_CAP,"%s",status->restart_required?"Restart console before further drive use.":
        status->restored?"Original settings verified; no physical-speed measurement.":"Mode requests only; no sector reads or saved-job changes.");
    mutex_lock(&lock);salvage_status=view;mutex_unlock(&lock);
}
static void g1_mode_probe_operation(void) {
    struct kui_g1_mode_probe_status result={0};struct kui_capture_plan plan;
    snprintf(result.message,sizeof(result.message),"Preparing the direct G1 mode diagnostic");
    g1_mode_progress(NULL,&result);
    bool ran=false,began=false;
    if(prepare_recovery_disc(&plan) && !kui_cancelled() && (began=kui_disc_g1_probe_begin()))
        ran=kui_g1_mode_probe_native_run(g1_mode_progress,NULL,&result);
    else {
        result.stopped=kui_cancelled();result.failed=!result.stopped;
        snprintf(result.message,sizeof(result.message),"Could not obtain safe direct G1 access; see Diagnostics");
    }
    bool usable=began?kui_disc_g1_probe_end(result.restored && !result.restart_required):kui_disc_controls_end();
    if(!usable) {
        result.failed=result.restart_required=true;
        snprintf(result.message,sizeof(result.message),"G1 mode/ownership uncertain; restart console");
        mutex_lock(&lock);drive_reset_required=true;mutex_unlock(&lock);
    }
    g1_mode_progress(NULL,&result);
    mutex_lock(&lock);salvage_status.complete=true;mutex_unlock(&lock);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    kui_log("Direct G1 probe end complete=%u failed=%u stopped=%u raw_restored=%u BIOS_verified=%u retained_lease=%u",
        result.complete?1u:0u,result.failed?1u:0u,result.stopped?1u:0u,result.restored?1u:0u,
        usable?1u:0u,result.lease_retained?1u:0u);
    save_report("auto direct G1 settings probe",!usable?"restart required":result.stopped?"stopped":
        ran?"direct mode comparison complete; physical speed unmeasured":"direct mode comparison failed",true);
}
static void salvage_operation(unsigned action) {
    if(salvage_diagnostic_pending==KUI_SALVAGE_DIAGNOSTIC_SAVED_READS) {saved_read_probe_operation();return;}
    if(salvage_diagnostic_pending==KUI_SALVAGE_DIAGNOSTIC_G1_MODE) {g1_mode_probe_operation();return;}
    if(salvage_diagnostic_pending==KUI_SALVAGE_DIAGNOSTIC_REVALIDATE) {salvage_revalidate_operation();return;}
    if(salvage_diagnostic_pending!=KUI_SALVAGE_DIAGNOSTIC_NONE) {
        mutex_lock(&lock);
        salvage_status=(struct kui_app_status){.complete=true,.errors=1};
        snprintf(salvage_status.message,sizeof(salvage_status.message),"Invalid diagnostic request; no salvage started");
        mutex_unlock(&lock);
        kui_log("Unknown salvage diagnostic request; repair was not started");
        save_report("auto salvage diagnostic","invalid diagnostic request",true);return;
    }
    if(salvage_speed_probe_pending) {speed_probe_operation();return;}
    uint64_t operation_started=scan_now(NULL);
    kui_disc_timing_reset();
    struct kui_salvage_status result={.result=KUI_SALVAGE_FAILED};
    struct kui_salvage_check_status checked={0};bool checks_started=false;
    snprintf(result.message,sizeof(result.message),"Could not prepare disc and SD for salvage.");
    struct kui_capture_plan plan;
    bool defer_next_range=salvage_defer_pending;salvage_defer_pending=false;
    uint8_t session_card[32];
    struct kui_salvage_options options={.passes=salvage_passes_pending,
        .job=salvage_path_pending,.progress=salvage_progress,.defer_next_range=defer_next_range,
        .control_trial=salvage_trial_pending,.trial_select=kui_disc_controls_trial_select,
        .read_trial=salvage_read_trial_pending};
    const struct kui_capture_ops ops={.read=salvage_read,.cancelled=scan_cancel,
        .now_ms=scan_now,.log=kui_log,.build=KUI_BUILD_ID,.recover=kui_disc_recover};
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool controls_ok=false;
    if(prepare_recovery_disc(&plan) && !kui_cancelled()) {
        controls_ok=salvage_trial_pending?kui_disc_controls_trial_begin():
            kui_disc_controls_begin(&salvage_drive_pending);
        if(!controls_ok)snprintf(result.message,sizeof(result.message),
            "Drive controls could not be verified; salvage not started. See Diagnostics.");
    }
    struct kui_storage_session card={0};
    const char *problem=NULL;
    if(controls_ok && !kui_cancelled() && !(problem=recovery_storage_open(&card))) {
        kui_disc_timing_phase(NULL,true);
        if(action==46 || kui_salvage_latest(&plan,&ops,salvage_path_pending)) {
            if(action!=46)recovery_dashboard_admitted(salvage_path_pending);
            bool ordinary=action==47 && !defer_next_range && !salvage_trial_pending && !salvage_read_trial_pending;
            bool card_ok=true;
            if(ordinary && kui_storage_active()==KUI_STORAGE_SCI) {
                card_ok=salvage_session_card(session_card);
                salvage_session_observe_errors();
                if(card_ok) {options.session_epoch=salvage_session.epoch;options.session_card=session_card;}
                else {
                    salvage_session_forget();
                    snprintf(result.message,sizeof(result.message),"Card identity check failed; recovery did not start");
                }
            } else salvage_session_forget();
            if(card_ok) {
                kui_salvage_run(&plan,&ops,&options,(enum kui_salvage_action)(action-46),&result);
                salvage_session.parked=result.session_retained;
            }
        } else snprintf(result.message,sizeof(result.message),"No matching salvage job found; see Diagnostics.");
        kui_disc_timing_phase(NULL,false);
        kui_log("Salvage acquisition/repair wall_ms=%" PRIu64,scan_now(NULL)-operation_started);
        kui_disc_timing_report();
        if(result.result==KUI_SALVAGE_RESOLVED && result.complete) {
            const struct kui_salvage_check_ops check_ops={.ctx=&result,.cancelled=scan_cancel,
                .progress=salvage_check_progress,.log=kui_log};
            checks_started=true;
            kui_salvage_check_complete(&plan,&result,salvage_verify_pending,&check_ops,&checked);
        }
        if(result.job[0])recovery_dashboard_guard_refresh(result.job);
        problem=kui_storage_session_close(&card);
    }
    if(problem) {
        checks_started=false;
        result.complete=result.session_retained=false;
        result.result=kui_storage_session_stopped(problem)?KUI_SALVAGE_STOPPED:KUI_SALVAGE_FAILED;
        if(result.result==KUI_SALVAGE_STOPPED) salvage_session_forget();
        else {
            mutex_lock(&lock);
            kui_recovery_dashboard_guard(&recovery_dashboard,result.job,true);
            mutex_unlock(&lock);
        }
        snprintf(result.message,sizeof(result.message),"%s",problem);
    }
    /* Restore even after Stop, SD failure, failed mode application or completion
     * checks. The adapter refuses cleanup commands after uncertain ownership. */
    bool controls_restored=kui_disc_controls_end();
    if(!controls_restored) {
        salvage_session_forget();
        snprintf(result.message,sizeof(result.message),
            "Drive unavailable. Restart console; saved progress retained.");
        mutex_lock(&lock);drive_reset_required=true;mutex_unlock(&lock);
    }
    mutex_lock(&lock);bool reset=drive_reset_required;mutex_unlock(&lock);
    if(reset || result.result==KUI_SALVAGE_FAILED || !controls_ok)salvage_session_forget();
    if(reset && result.result==KUI_SALVAGE_FAILED) {
        snprintf(result.message,sizeof(result.message),"%s",result.job[0]?
            "Drive reset required. Restart, then Continue recovery.":
            "Drive reset required. Restart, then retry salvage.");
        kui_log("Salvage: reset required; committed progress retained");
    }
    if(checks_started)salvage_check_progress(&result,&checked);
    else salvage_progress(NULL,&result);
    mutex_lock(&lock);
    salvage_status.complete=true;
    if(result.result==KUI_SALVAGE_FAILED || (checks_started && checked.result==KUI_SALVAGE_CHECK_FAILED)) salvage_status.errors=1;
    if(!controls_restored) {
        salvage_status.errors=1;
        salvage_status.passed=false;
        snprintf(salvage_status.message,sizeof(salvage_status.message),
            "Drive unavailable. Restart console; saved progress retained.");
    }
    mutex_unlock(&lock);
    kui_ui_set_hz(KUI_OPT_UI_FULL);
    const char *outcome=!controls_restored?"drive unavailable; restart required":
        checks_started && checked.result==KUI_SALVAGE_CHECK_STOPPED?"resolved; recovery checks stopped":
        checks_started && checked.result==KUI_SALVAGE_CHECK_FAILED?"resolved; recovery checks failed":
        checks_started && checked.catalogue.result==KUI_KNOWN_FULL_MATCH?
            (checked.saved_verified?"resolved; saved bytes verified; full catalogue match":"resolved; recovery CRC full catalogue match"):
        result.result==KUI_SALVAGE_RESOLVED?
            (checked.saved_verified?"resolved; saved bytes verified; no full catalogue match":"resolved; no full catalogue match"):
        result.result==KUI_SALVAGE_UNRESOLVED && salvage_read_trial_pending?
            (result.trial_budget_expired?"bounded read comparison budget reached; saved repairs retained":
                "bounded read comparison finished; unresolved sectors remain"):
        result.result==KUI_SALVAGE_UNRESOLVED && salvage_trial_pending?
            (result.trial_budget_expired?"bounded control trial budget reached; saved repairs retained":
                "bounded control trial finished; unresolved sectors remain"):
        result.result==KUI_SALVAGE_UNRESOLVED?"unresolved holes remain":
        result.result==KUI_SALVAGE_STOPPED?"stopped":"failed";
    save_report(salvage_read_trial_pending?"auto salvage read comparison":
        salvage_trial_pending?"auto salvage control trial":"auto salvage",outcome,true);
    salvage_session_observe_errors();
}
/* Video is changed only by main, while no foreground I/O runs. The canvas
 * remains 640x480. VGA always receives its native 60 Hz progressive timing. */
static void apply_video(unsigned requested) {
    unsigned actual=safe_video_boot?KUI_VIDEO_AUTO:requested;
    int mode=vid_check_cable()==CT_VGA?DM_640x480_VGA:
        actual==KUI_VIDEO_PAL50?DM_640x480_PAL_IL:
        actual==KUI_VIDEO_NTSC60?DM_640x480_NTSC_IL:DM_640x480;
    vid_set_mode(mode|DM_MULTIBUFFER,PM_RGB565);
    applied_video=requested;
}
/* Folder browsing and preference writes share the single storage owner. A
 * typed missing directory is allowed; only New dump creates its parents. */
static void destination_operation(bool save) {
    char root[KUI_DEST_ROOT_CAP]; unsigned offset;
    mutex_lock(&lock);
    strcpy(root, destination_pending); offset = destination_offset;
    mutex_unlock(&lock);
    struct kui_destination_page listing = {0};
    bool ok = false;
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
    struct kui_storage_session card={0};
    if(!kui_storage_session_open_media(&card,save)) {
        FATFS fs;
        if(kui_mount(&fs, kui_log)) {
            if(!kui_cancelled()) {
                if(save) {
                    char path[KUI_DEST_PATH_CAP]; FILINFO info;
                    snprintf(path, sizeof(path), "0:%s", root);
                    FRESULT r = f_stat(path, &info);
                    bool usable = !strcmp(root, "/") || r == FR_NO_FILE || r == FR_NO_PATH ||
                        (r == FR_OK && (info.fattrib & AM_DIR));
                    if(usable) ok = kui_destination_save(root, kui_log);
                    else kui_log("Destination is not an accessible folder: FatFs=%u", (unsigned)r);
                } else ok = kui_destination_list(root, offset, &listing, kui_log);
            }
        }
        if(kui_storage_session_close(&card)) ok=false;
    }
    mutex_lock(&lock);
    if(ok && save) { strcpy(destination_current, root); destination_ready = true; }
    destination_listing = listing;
    destination_result = ok ? (save ? 1 : 2) : 3;
    snprintf(destination_note, sizeof(destination_note), "%s", ok ? "" :
        (save ? "Save not confirmed. Retry or reload Settings to check." :
                "Cannot list folder. B: parent; X: type; Y: use a new folder."));
    ++destination_generation;
    mutex_unlock(&lock);
}
#endif

#ifdef KUI_SD_RUNTIME
static void publish_cd_audio(void) {
    struct kui_cd_audio_status status;kui_cd_audio_status_copy(&status);
    bool owns=kui_cd_audio_owns_drive();
    mutex_lock(&lock);cd_audio_snapshot=status;cd_drive_owned=owns;++cd_audio_generation;mutex_unlock(&lock);
}
static void games_media_progress(const struct kui_app_status *status) {
    mutex_lock(&lock);
    if(status->done!=games_media_status.done || status->total!=games_media_status.total ||
       strcmp(status->message,games_media_status.message))
        games_media_changed_ms=timer_ms_gettime64();
    games_media_status=*status;
    mutex_unlock(&lock);
}
static void games_media_queue_viewer(void) {
    enum kui_media_kind kind=games_media_manual?KUI_MEDIA_MANUAL:KUI_MEDIA_PREVIEW;
    if(!kui_media_local_fallback(&games_media_pending.selected,kind,games_media_view_fallback))
        games_media_view_fallback[0]=0;
    bool ok=kui_media_file_path(&games_media_pending.selected,kind,games_media_view_path);
    if(ok && games_media_manual && !games_media_view_fallback[0] &&
       !kui_media_guide_fallback(&games_media_pending.selected,games_media_view_path,
                                 games_media_view_fallback,kui_log,kui_cancelled))
        games_media_view_fallback[0]=0;
    if(!kui_games_storage_release()) ok=false;
    mutex_lock(&lock);
    if(!ok) {
        snprintf(games_media_status.message,sizeof(games_media_status.message),"Cannot open this game's media path.");
        games_media_notice_ready=true;
    }
    games_media_view_ready=ok && !cancel_requested;
    /* A pending stop can cancel before main accepts the session. Once the
     * viewer is running its own B handling releases the worker on exit. */
    while(games_media_view_ready || games_media_view_active) {
        if(cancel_requested && !games_media_view_active) {games_media_view_ready=false;break;}
        mutex_unlock(&lock);thd_sleep(16);mutex_lock(&lock);
    }
    mutex_unlock(&lock);
}
/* Under the publication lock, remember only an adapter and its last
 * observation. No addresses, credentials, extra probes or open sessions. */
static struct kui_home_network home_network;
static void home_network_locked(const char *adapter,const char *link) {
    if(!adapter || !*adapter) return;
    snprintf(home_network.adapter,sizeof(home_network.adapter),"%.47s",adapter);
    snprintf(home_network.link,sizeof(home_network.link),"%.47s",link);
}
static void ftp_publish(const struct kui_ftp_status *status) {
    mutex_lock(&lock);ftp_status=*status;ftp_seen=true;
    home_network_locked(status->adapter,status->link?"Link up":"No link reported");
    mutex_unlock(&lock);
}
static void browser_publish(const struct kui_browser_status *status) {
    mutex_lock(&lock);browser_snapshot=*status;++browser_generation;
    home_network_locked(status->adapter,status->link?"Link up":"No link reported");
    mutex_unlock(&lock);
}
/* Caller holds lock and has not queued a worker yet. The existing report
 * buffer is exclusively worker-owned while busy, and becomes an immutable
 * session-log snapshot for this job. Do not clear/replace the live log. */
static void problem_report_freeze_locked(void) {
    int n=snprintf(report,sizeof(report),KUI_RELEASE_SHORT " " KUI_ROLE " %s\nLog truncated: %s\n",
        KUI_BUILD_ID,log_truncated?"YES":"no");
    size_t used=n>0 && (size_t)n<sizeof(report)?(size_t)n:0u;
    for(unsigned i=0u;i<line_count;i++) {
        const char *line=log_row(i);
        size_t bytes=0u;while(bytes<LINE_BYTES && line[bytes])++bytes;
        if(bytes+1u>=sizeof(report)-used)break;
        memcpy(report+used,line,bytes);used+=bytes;report[used++]='\n';
    }
    report[used]=0;problem_report_log_bytes_pending=used;
}
/* Cancellation may win after UI dispatch but before the worker body. Give
 * these pages a new, terminal result instead of leaving Starting/Exporting. */
static void companion_stopped_locked(unsigned action) {
    if(action==110u) {
        memset(&browser_snapshot,0,sizeof(browser_snapshot));
        browser_snapshot.state=KUI_BROWSER_STOPPED;browser_snapshot.port=browser_options_pending.port;
        snprintf(browser_snapshot.message,sizeof(browser_snapshot.message),"Sharing stopped before starting");
        ++browser_generation;
    }
    if(action==116u) {
        memset(&problem_report_snapshot,0,sizeof(problem_report_snapshot));
        problem_report_snapshot.status.complete=true;problem_report_snapshot.status.stopped=true;
        snprintf(problem_report_snapshot.status.message,sizeof(problem_report_snapshot.status.message),"Report export stopped before starting");
        ++problem_report_generation;
    }
}
static void problem_report_operation(void) {
    struct kui_problem_report_view result={0};
    result.status.complete=true;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    if(kui_storage_session_open_media(&card,true)) {
        result.status.errors=1u;
        snprintf(result.status.message,sizeof(result.status.message),"SD card unavailable; report was not exported");
    } else {
        FATFS fs;
        if(kui_mount(&fs,kui_log)) {
            (void)kui_problem_report_export_mounted(&problem_report_options_pending,KUI_VERSION,KUI_BUILD_ID,
                report,problem_report_log_bytes_pending,&result,kui_log,kui_cancelled);
        } else {
            result.status.errors=1u;
            snprintf(result.status.message,sizeof(result.status.message),"Cannot mount SD card; report was not exported");
        }
        /* Deregister even a failed mount before this local FATFS leaves scope. */
        if(kui_storage_session_close(&card)) {
            result.status.passed=false;result.status.errors=1u;result.path[0]=0;
            result.status.line_count=0u;memset(result.status.lines,0,sizeof(result.status.lines));
            snprintf(result.status.message,sizeof(result.status.message),"SD release not confirmed; report may exist");
        }
    }
    mutex_lock(&lock);problem_report_snapshot=result;++problem_report_generation;mutex_unlock(&lock);
}
static void games_edit_operation(unsigned action) {
    struct kui_games_library_edit result=games_edit_pending;bool ok=false,full=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(action==112u)ok=kui_games_library_get_edit(games_edit_root_pending,games_edit_group_pending,
        games_edit_path_pending,&result,kui_log);
    else if(action==113u)ok=kui_games_library_save_edit(games_edit_root_pending,games_edit_group_pending,
        games_edit_path_pending,&result,kui_log,kui_cancelled,&full);
    else {
        struct kui_game_launch_settings settings;bool found=false;char anchor[KUI_GAMES_FILE_CAP];
        if(game_launch_settings_load(games_edit_path_pending,&settings,&found))
            ok=kui_games_library_verify_identity(games_edit_root_pending,games_edit_path_pending,
                (enum kui_zso_codec)settings.codec,anchor,kui_log,kui_cancelled);
        if(ok)ok=kui_games_library_get_edit(games_edit_root_pending,games_edit_group_pending,
            games_edit_path_pending,&result,kui_log);
    }
    bool stopped=kui_cancelled();if(stopped)ok=false;
    mutex_lock(&lock);
    games_edit_result=result;games_edit_result_ok=ok;games_edit_result_request=games_edit_request_pending;
    snprintf(games_edit_result_path,sizeof(games_edit_result_path),"%s",games_edit_path_pending);
    snprintf(games_edit_result_notice,sizeof(games_edit_result_notice),"%s",ok?
        action==112u?"Display choices loaded.":action==113u?"Display choices saved.":"Content identity verified.":
        stopped?"Stopped; reopen to check current choices.":
        full?"Display and identity slots full (128). Edit not saved.":"Could not verify this operation; see Diagnostics.");
    ++games_edit_result_generation;
    mutex_unlock(&lock);
}
static void vmu_history_operation(void) {
    struct kui_vmu_history_view result;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    kui_vmu_history_run(&vmu_history_pending,&result,kui_log,kui_cancelled);
    mutex_lock(&lock);vmu_history_result=result;vmu_history_result_request=vmu_history_pending;
    vmu_history_result_id=vmu_history_request_pending;++vmu_history_result_generation;
    /* A restored card adds a new candidate identity. Ask for fresh card
     * metadata before any later picker reuses the former candidate list. */
    if(result.restored)vmu_game_info_request_valid=false;
    mutex_unlock(&lock);
}
static void vmu_history_previous_session(void) {
    struct kui_vmu_history_view result;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    kui_vmu_history_resume_run(&result,kui_log,kui_cancelled);
    if(result.notice[0]) {
        mutex_lock(&lock);
        snprintf(screenshot_notice,sizeof(screenshot_notice),"%.*s",(int)sizeof(screenshot_notice)-1,result.notice);
        screenshot_notice_until=timer_ms_gettime64()+6000u;
        mutex_unlock(&lock);
    }
}
static void wifi_publish(const struct kui_wifi_view *view) {
    mutex_lock(&lock);wifi_view=*view;++wifi_generation;
    if(view->found && !view->working)
        home_network_locked("Wi-Fi board",view->wifi.state==KWM_WIFI_ONLINE?"Online":"Offline");
    mutex_unlock(&lock);
}
static void files_progress(const struct kui_app_status *status) {
    mutex_lock(&lock);files_status=*status;mutex_unlock(&lock);
}
/* A song chosen in the File Manager reports there: its name when it plays. */
static void files_song_result(const struct kui_app_status *result) {
    files_result=*result;
    if(result->passed) {
        const char *slash=strrchr(music_path_pending,'/');
        snprintf(files_result.message,sizeof(files_result.message),"Playing %.100s",slash?slash+1:music_path_pending);
    }
    files_music=false;++files_result_generation;
}
static bool needs_cd_handoff(unsigned action) {
    return action==1 || (action>=4 && action<=7) || action==12 || action==22 ||
        action==24 || action==25 || action==56 || action==57 || action==58 || action==121 || action==122 || action==65 || action==79 || action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY || action==103 || action==104 || action==105 || action==119 || action==120 || action==126 || (action>=68 && action<=71) || (action>=46 && action<=48);
}
static bool games_page(enum kui_shell_page page) {
    return page==KUI_SHELL_GAMES || page==KUI_SHELL_GAMES_ADVANCED || page==KUI_SHELL_GAMES_MEDIA ||
        page==KUI_SHELL_GAMES_DETAIL || page==KUI_SHELL_GAMES_VARIANTS ||
        page==KUI_SHELL_GAMES_PROBE_CONFIRM || page==KUI_SHELL_GAMES_IMAGE_PROBE_CONFIRM ||
        page==KUI_SHELL_GAMES_RETAIL_CONFIRM || page==KUI_SHELL_GAMES_LAUNCH_OPTIONS ||
        page==KUI_SHELL_GAMES_EXTRA_OPTIONS || page==KUI_SHELL_GAMES_TESTS || page==KUI_SHELL_GAMES_INFO ||
        page==KUI_SHELL_GAMES_PATCHES || page==KUI_SHELL_GAMES_CODEC || page==KUI_SHELL_GAMES_CHECK ||
        page==KUI_SHELL_GAMES_VMU_CARD || page==KUI_SHELL_GAMES_QUERY ||
        page==KUI_SHELL_GAMES_EDIT || page==KUI_SHELL_GAME_PROFILE || page==KUI_SHELL_VMU_HISTORY;
}
/* Background preparation of the Games page on screen: the box art of its rows
 * at the view's size. Rows come from the saved catalogue, which already holds
 * every title and needs no folder resolution, so no title records are read
 * here (the selected row still refreshes its title from its cover record).
 * Once that page is complete, what a page turn shows next follows (see
 * games_prefetch_near). One step per idle pass; input, an art request or an
 * action stops it, and it resumes at the same step. */
#define GAMES_PREFETCH_ART 1u
/* From here the step also counts the rows of the two neighbouring pages that
 * have been seen to: the next page's eight rows, then the previous page's. */
#define GAMES_PREFETCH_NEAR 2u
#define GAMES_PREFETCH_DONE (GAMES_PREFETCH_NEAR+2u*KUI_GAMES_ROWS)
static bool games_query_same(const struct kui_games_query *a,const struct kui_games_query *b) {
    return a->activity==b->activity && a->region==b->region && a->disc==b->disc && !strcmp(a->text,b->text);
}
static struct {char root[KUI_DEST_ROOT_CAP],group[33];unsigned page,view,filter,step;
    struct kui_games_query query;bool valid;} games_prefetch;
static uint16_t games_prefetch_pixels[KUI_COVER_PIXELS];
static void games_prefetch_reset(void) {games_prefetch.valid=false;}
static void games_artwork_display_reset(void) {
    games_prefetch_reset();
    mutex_lock(&lock);
    games_art_done_valid=false;games_art_result_ready=false;games_tiles_invalid=true;
    mutex_unlock(&lock);
}
static void games_artwork_changed(void) {
    kui_games_covers_cache_clear();
    games_artwork_display_reset();
}
static void games_cache_invalidate(void) {
    (void)kui_games_storage_release();
    kui_games_cache_clear();kui_games_library_clear();games_warm_done=false;
    games_artwork_changed();
}
static void games_storage_observe(void) {
    /* This is the selected boot device, read without probing the card. A
     * physical card replacement requires explicit Refresh; no CID is cached
     * by the runtime reader. The worker alone owns both cache lifetimes. */
    unsigned selected=kui_storage_selected();
    if(selected==games_storage_observed) return;
    if(games_storage_observed!=KUI_STORAGE_AUTO) games_cache_invalidate();
    games_storage_observed=selected;
}
/* One exclusive SD worker owns update listing, review and publication. The
 * GUI copies only compact review pins; the complete package stays on heap. */
static bool update_package_path(const char *path) {
    return kui_update_browser_package(path);
}
static bool update_storage_read(struct kui_shell_update_storage *out) {
    const struct kui_volume *volume=kui_media_volume();uint8_t sector[512];
    if(!volume || !volume->count || disk_read(0,sector,0,1)!=RES_OK)return false;
    /* FatFs updates exFAT PercentInUse when our own download or ZIP stage
     * allocates clusters. The serial, geometry and other boot bytes still
     * distinguish the volume when the checked package is confirmed. */
    if(!memcmp(sector+3,"EXFAT   ",8))sector[112]=0;
    memset(out,0,sizeof(*out));out->transport=kui_storage_selected();

    out->partition_first=volume->start;out->partition_blocks=volume->count;
    struct kui_sha256 sha;kui_sha256_init(&sha);kui_sha256_update(&sha,sector,sizeof(sector));
    kui_sha256_digest(&sha,out->boot_sha256);return true;
}
static bool update_storage_same(const struct kui_shell_update_storage *a,
    const struct kui_shell_update_storage *b) {
    return a->transport==b->transport && a->partition_first==b->partition_first &&
        a->partition_blocks==b->partition_blocks && !memcmp(a->boot_sha256,b->boot_sha256,32u);
}
static bool update_activation_current(struct kui_update_activation *out) {
    memset(out,0,sizeof(*out));unsigned slot=0;
    /* Never normalize corrupt records into a successful physical selection.
     * A no-op ROOT selection may legitimately have no records (sequence 0). */
    enum kui_update_result r=kui_update_activation_latest(out,&slot,NULL);
    return r==KUI_UPDATE_OK || r==KUI_UPDATE_NOT_FOUND;
}
static bool update_activation_same(const struct kui_update_activation *a,const struct kui_update_activation *b) {
    return a->sequence==b->sequence && !memcmp(a->selected,b->selected,sizeof(a->selected)) &&
        !memcmp(a->previous,b->previous,sizeof(a->previous)) && !memcmp(a->manifest_sha256,b->manifest_sha256,32u);
}
static void update_view_error(struct kui_shell_update_view *out,const char *message) {
    out->ready=false;out->already_installed=false;out->stage=KUI_SHELL_UPDATE_RESULT;
    out->status=(struct kui_app_status){.complete=true,.stopped=kui_cancelled()};
    out->status.errors=out->status.stopped?0u:1u;
    snprintf(out->status.message,sizeof(out->status.message),"%s",message);
}
static bool update_packages_list(const char *directory,unsigned page,const char *child,struct kui_shell_update_view *out) {
    struct kui_update_browser_view *listing=malloc(sizeof(*listing));
    if(!listing) {update_view_error(out,"Not enough RAM to list this update folder.");return false;}
    enum kui_update_browser_result result=kui_update_browser_focus(directory,page,child[0]?child:NULL,listing,kui_cancelled);
    if(result!=KUI_UPDATE_BROWSER_OK) {
        const char *message=result==KUI_UPDATE_BROWSER_STOPPED?"Update folder listing stopped.":
            result==KUI_UPDATE_BROWSER_LIMIT?"Too many entries in this folder; use smaller folders.":
            result==KUI_UPDATE_BROWSER_MEMORY?"Not enough RAM to list this update folder.":
            result==KUI_UPDATE_BROWSER_STALE?"Update folder changed; X Refresh the folder.":
            result==KUI_UPDATE_BROWSER_NOT_FOUND?"Update folder is no longer present; B returns to its parent.":
            "Cannot read this update folder; check the selected SD card.";
        free(listing);update_view_error(out,message);return false;
    }
    out->stage=KUI_SHELL_UPDATE_PACKAGES;out->page=listing->page;out->count=listing->count;out->total=listing->total;
    for(unsigned i=0;i<listing->count;i++) {
        memcpy(out->rows[i].name,listing->rows[i].name,sizeof(out->rows[i].name));
        memcpy(out->rows[i].path,listing->rows[i].path,sizeof(out->rows[i].path));
        out->rows[i].bytes=listing->rows[i].bytes;out->rows[i].is_directory=listing->rows[i].is_directory;
        out->rows[i].is_zip=listing->rows[i].is_zip;
    }
    free(listing);out->status.complete=out->status.passed=true;
    snprintf(out->status.message,sizeof(out->status.message),"%u entr%s. A opens folders or checks an update.",
        out->total,out->total==1u?"y":"ies");return true;
}
static bool update_space(struct kui_shell_update_view *out,const struct kui_update_package *package,
                         struct kui_update_changes *changes) {
    struct kui_update_review_problem issue;
    enum kui_update_result result=kui_update_plan_review_diagnose(package,&out->reviewed.activation,
        &out->already_installed,&out->required_bytes,&out->free_bytes,kui_cancelled,changes,&issue);
    out->changes=changes;
    out->space_known=result==KUI_UPDATE_OK || result==KUI_UPDATE_SPACE;
    if(!out->space_known && result!=KUI_UPDATE_CANCELLED) {
        out->status.errors=1u;
        if(result==KUI_UPDATE_IO && issue.operation) {
            out->stage=KUI_SHELL_UPDATE_RESULT;
            snprintf(out->status.message,sizeof(out->status.message),"Bank check: %s",issue.operation);
            if(issue.fatfs>=0)
                snprintf(out->status.lines[0],KUI_APP_LINE_CAP,"FatFs %d  %.60s",issue.fatfs,issue.path);
            else snprintf(out->status.lines[0],KUI_APP_LINE_CAP,"%.72s",issue.path);
            out->status.line_count=1u;
            if(issue.comparison_operation) {
                snprintf(out->status.lines[1],KUI_APP_LINE_CAP,"Earlier comparison: %s, FatFs %d",
                    issue.comparison_operation,issue.comparison_fatfs);
                snprintf(out->status.lines[2],KUI_APP_LINE_CAP,"%.78s",issue.comparison_path);
                out->status.line_count=3u;
                kui_log("Update comparison: %s, FatFs %d, path %s",issue.comparison_operation,
                    issue.comparison_fatfs,issue.comparison_path);
            }
            kui_log("Update review: %s, FatFs %d, path %s",issue.operation,issue.fatfs,issue.path);
        } else snprintf(out->status.message,sizeof(out->status.message),"Cannot prepare this bank: %s",kui_update_result_name(result));
    }
    return result==KUI_UPDATE_OK;
}
static void update_work(const struct kui_shell_update_request *request,struct kui_shell_update_view *out) {
    /* The UI drops its reference before it submits another worker request. */
    static struct kui_update_changes *changes;
    free(changes);changes=NULL;update_reviewed.changes=NULL;
    memset(out,0,sizeof(*out));out->generation=request->generation;out->page=request->page;
    if(kui_update_browser_path(request->directory))strcpy(out->directory,request->directory);
    else strcpy(out->directory,KUI_UPDATE_BROWSER_ROOT);
    snprintf(out->running,sizeof(out->running),"%s",KUI_BUILD_ID);
    out->stage=KUI_SHELL_UPDATE_RESULT;
    bool mutation=request->op==KUI_SHELL_UPDATE_INSTALL || request->op==KUI_SHELL_UPDATE_RESTORE;
    bool nightly=request->op==KUI_SHELL_UPDATE_NIGHTLY;
    bool list_nightlies=request->op==KUI_SHELL_UPDATE_NIGHTLY_LIST;
    bool online=nightly || list_nightlies;
    static struct kui_update_choices listed;
    static enum kui_update_channel listed_channel;
    bool save_limit=request->op==KUI_SHELL_UPDATE_SAVE_LIMIT;
    bool options=request->op==KUI_SHELL_UPDATE_OPTIONS;
    bool preferences_only=options || save_limit;
    if((unsigned)request->op>KUI_SHELL_UPDATE_NIGHTLY_LIST || !kui_update_browser_path(request->directory) ||
       ((online || save_limit) && (!kui_update_keep_valid(request->keep) || (unsigned)request->channel>KUI_UPDATE_NIGHTLIES)) ||
       (save_limit && strcmp(request->directory,KUI_UPDATE_BROWSER_ROOT)) ||
       (list_nightlies && request->test_feed) ||
       (online && ((unsigned)request->route>=KUI_INTERNET_ROUTE_COUNT || strcmp(request->directory,KUI_NIGHTLY_DIRECTORY))) ||
       kui_cancelled()) {
        update_view_error(out,"Update operation stopped before starting.");return;
    }
    /* Browsing and reviewing packages do not release the audio driver.
     * Only interrupt an active stream for an install or restore. */
    struct kui_music_status music;kui_music_status_copy(&music);
    bool paused_music=mutation && music.playing;
    if(paused_music) {kui_music_pause();publish_music();}
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool opened=kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK;
    struct kui_update_activation activation={0};struct kui_shell_update_storage storage={0};
    bool storage_ok=opened && (preferences_only || update_storage_read(&storage));unsigned activation_slot=0u;
    enum kui_update_result selection_result=storage_ok && !preferences_only?
        kui_update_activation_for_update(&activation,&activation_slot,kui_cancelled):KUI_UPDATE_IO;
    bool selection_ok=selection_result==KUI_UPDATE_OK || selection_result==KUI_UPDATE_NOT_FOUND;
    /* Browsing is read-only and remains available even when saved selection
     * cannot be recovered safely. Only review/publication needs that pin. */
    bool ok=storage_ok && (selection_ok || request->op==KUI_SHELL_UPDATE_LIST || preferences_only);
    if(!ok)update_view_error(out,!storage_ok?"Cannot verify the update SD card; refresh after checking storage.":
        selection_result==KUI_UPDATE_PROTECTED?"Saved bank selections conflict; use the bootstrap repair ZIP.":
        selection_result==KUI_UPDATE_ENGINE?"Root updater needs repair; use the bootstrap repair ZIP.":
        "Cannot read the saved update selection; check the SD card before installing.");
    if(storage_ok && selection_ok) {
        out->selection_known=true;
        memcpy(out->selected,activation.selected,sizeof(out->selected));
        memcpy(out->previous,activation.previous,sizeof(out->previous));
        char bank[KUI_UPDATE_BUILD_BYTES];uint8_t running_manifest[32];
        int known=kui_update_effective_snapshot(bank,running_manifest);
        if(known>0)out->restart_required=strcmp(activation.selected,bank)!=0 ||
            (bank[0] && memcmp(activation.manifest_sha256,running_manifest,32u));
        else out->restart_required=known<0 || activation.selected[0] || update_boot_view.bank[0];
    }
    bool up_to_date=false;
    char downloaded[KUI_SHELL_UPDATE_PATH_BYTES]={0};
    char nightly_notice[sizeof(out->status.message)]={0};
    const char *review_path=request->path;
    if(ok && (online || preferences_only)) {
        /* Use the preference on the currently mounted card unless the user
         * chose a new value. Failed downloads leave the saved choice intact. */
        ok=kui_update_preferences_load(&out->keep,&out->channel);
        if(ok && (save_limit || (online && (request->change_keep || request->change_channel)))) {
            if(request->change_channel) out->channel=request->channel;
            if(save_limit || request->change_keep) out->keep=request->keep;
            ok=!kui_cancelled() && kui_update_preferences_save(out->keep,out->channel);
        }
        out->keep_known=ok;
        out->test_feed_available=kui_update_test_feed_available();
        if(!ok)update_view_error(out,"Cannot read or save update preferences. Check the SD card.");
    }
    if(list_nightlies) listed.count=0;
    const struct kui_update_choice *choice=NULL;
    if(ok && online) {
        update_reviewed.ready=false;
        enum kui_update_channel source=request->test_feed?KUI_UPDATE_HARDWARE:out->channel;
        /* Refuse an SD swap or stale options view that would check a different
         * official channel from the one the user explicitly selected. */
        if(!request->test_feed && request->channel!=out->channel) {
            update_view_error(out,"Saved channel changed. Reopen GitHub updates.");
            ok=false;
        } else if(list_nightlies) {
            ok=kui_update_online_list(request->route,source,&out->nightlies,&out->status,kui_log,kui_cancelled,app_progress);
            if(ok) {
                out->stage=KUI_SHELL_UPDATE_NIGHTLIES;
                listed=out->nightlies;
                listed_channel=source;
            }
        } else {
            choice=source!=KUI_UPDATE_HARDWARE && source==listed_channel?
                kui_update_choice_find(&listed,&request->nightly):NULL;
            bool current=KUI_GITHUB_NIGHTLY && out->selection_known && !out->restart_required;
            const char *running_source=KUI_UPDATE_SOURCE_VERIFIED?KUI_BUILD_ID:NULL;
            if(source!=KUI_UPDATE_HARDWARE && !choice) {
                update_view_error(out,"Build selection changed. Refresh the list and choose a build.");
                ok=false;
            } else ok=kui_update_online_download(request->route,source,choice,running_source,current,out->keep,downloaded,
                &out->online_info,&out->status,kui_log,kui_cancelled,app_progress);
            if(ok && choice) {
                out->reviewed.nightly=*choice;
                out->reviewed.channel=source;
            }
        }
        up_to_date=ok && !downloaded[0];
        if(ok && !up_to_date && (!kui_update_browser_child(request->directory,downloaded) || !update_package_path(downloaded))) {
            update_view_error(out,"Downloaded package path could not be checked.");ok=false;
        }
        if(ok && !up_to_date)memcpy(nightly_notice,out->status.message,sizeof(nightly_notice));
        review_path=downloaded;
    }
    struct kui_update_package *package=NULL;
    if(ok && request->op==KUI_SHELL_UPDATE_LIST) {
        update_reviewed.ready=false;ok=update_packages_list(request->directory,request->page,request->path,out);
    } else if(ok && mutation) {
        const struct kui_shell_update_request *review=&update_reviewed.reviewed;
        if(!update_reviewed.ready || !request->token || request->token!=review->token || request->op!=review->op ||
           memcmp(request->path,review->path,sizeof(request->path)) || memcmp(request->target,review->target,sizeof(request->target)) ||
           memcmp(request->directory,review->directory,sizeof(request->directory)) ||
           !update_storage_same(&request->storage,&review->storage) || !update_storage_same(&storage,&review->storage) ||
           !update_activation_same(&request->activation,&review->activation) || !update_activation_same(&activation,&review->activation)) {
            update_view_error(out,"Update review changed; check the package or restore target again.");ok=false;
        } else {
            update_reviewed.ready=false;
            enum kui_update_result result=KUI_UPDATE_OK;char prepared[KUI_SHELL_UPDATE_PATH_BYTES];
            const char *source=review->path;
            if(request->op==KUI_SHELL_UPDATE_INSTALL && kui_update_browser_suffix(source,".zip")) {
                result=kui_update_zip_prepare(source,prepared,&out->status,kui_log,kui_cancelled,app_progress);source=prepared;
            }
            struct kui_update_activation published;
            if(result==KUI_UPDATE_OK)result=request->op==KUI_SHELL_UPDATE_INSTALL?
                kui_update_install_recorded(source,&review->package,&published,&out->status,kui_log,kui_cancelled,app_progress):
                kui_update_restore_recorded(review->target,&review->package,&published,&out->status,kui_log,kui_cancelled,app_progress);
            out->restart_required=result==KUI_UPDATE_OK || result==KUI_UPDATE_IO;
            if(result==KUI_UPDATE_OK) {
                /* A v2 package is applied to the effective installation. Its
                 * resulting snapshot identity can differ from the input ID. */
                struct kui_update_activation installed;
                if(update_activation_current(&installed) && update_activation_same(&published,&installed)) {
                    memcpy(out->gui_build,update_reviewed.gui_build,sizeof(out->gui_build));
                    memcpy(out->previous,installed.previous,sizeof(out->previous));
                    memcpy(out->selected,installed.selected,sizeof(out->selected));
                } else {
                    result=KUI_UPDATE_IO;out->selection_known=false;
                    out->selected[0]=out->previous[0]=0;
                    kui_log("Updater: saved selection differs or is unreadable after publication");
                    out->status.errors=1u;out->status.passed=false;
                    snprintf(out->status.message,sizeof(out->status.message),
                        "Activation could not be confirmed. Press X and check the selection.");
                }
            } else if(result==KUI_UPDATE_IO)out->selection_known=false;
            if(result==KUI_UPDATE_IO && !strstr(out->status.message,"Activation")) {
                snprintf(out->status.lines[0],KUI_APP_LINE_CAP,"Press X and check the selection before retrying.");out->status.line_count=1u;
            } else if(result==KUI_UPDATE_OK)snprintf(out->status.message,sizeof(out->status.message),
                "%s selected. Restart to use it.",request->op==KUI_SHELL_UPDATE_INSTALL?"Update":"Restore target");
            ok=result==KUI_UPDATE_OK;
        }
    } else if(ok && preferences_only) {
        if(save_limit) {
            ok=kui_nightly_trim(out->keep,NULL,kui_cancelled);
            if(ok)snprintf(out->status.message,sizeof(out->status.message),"Update preferences saved. L opens GitHub updates.");
            else update_view_error(out,"Preferences saved. Cleanup incomplete. Choose Save settings to retry.");
        }
    } else if(ok && !up_to_date) {
        update_reviewed.ready=false;
        package=malloc(sizeof(*package));
        if(!package) {update_view_error(out,"Not enough RAM to check the update package.");ok=false;}
        else {
            out->restore=request->op==KUI_SHELL_UPDATE_PREVIOUS || request->op==KUI_SHELL_UPDATE_BASELINE;
            enum kui_update_result result=KUI_UPDATE_ARGUMENT;
            if((nightly || request->op==KUI_SHELL_UPDATE_CHECK) && update_package_path(review_path) &&
               kui_update_browser_child(request->directory,review_path)) {
                char prepared[KUI_SHELL_UPDATE_PATH_BYTES];const char *source=review_path;result=KUI_UPDATE_OK;
                if(kui_update_browser_suffix(source,".zip")) {
                    result=kui_update_zip_prepare(source,prepared,&out->status,kui_log,kui_cancelled,app_progress);source=prepared;
                }
                if(result==KUI_UPDATE_OK)result=kui_update_inspect(source,package,&out->status,kui_log,kui_cancelled,app_progress);
                if(result==KUI_UPDATE_OK && nightly && !request->test_feed &&
                   !kui_update_choice_matches_package(out->channel,choice,package)) {
                    update_view_error(out,"Package does not match the selected official channel, source or contents.");
                    result=KUI_UPDATE_FORMAT;
                }
            }
            else if(request->op==KUI_SHELL_UPDATE_PREVIOUS || request->op==KUI_SHELL_UPDATE_BASELINE) {
                const char *target=request->op==KUI_SHELL_UPDATE_BASELINE?"":activation.previous;
                snprintf(out->reviewed.target,sizeof(out->reviewed.target),"%s",target);
                out->baseline=!target[0];
                if(out->baseline) {
                    result=kui_update_review_sd(&out->reviewed.package,&out->status,kui_log,kui_cancelled,app_progress);
                    if(result==KUI_UPDATE_OK)memcpy(out->gui_build,out->reviewed.package.build,sizeof(out->gui_build));
                    /* There is no package manifest at the card root. */
                    memset(package,0,sizeof(*package));
                } else result=kui_update_target_verify(target,package,&out->status,kui_log,kui_cancelled,app_progress);
            }
            if(result!=KUI_UPDATE_OK) {
                if(!out->status.message[0])snprintf(out->status.message,sizeof(out->status.message),"Update check: %s",kui_update_result_name(result));
                out->stage=KUI_SHELL_UPDATE_RESULT;ok=false;
            } else {
                out->stage=KUI_SHELL_UPDATE_REVIEW;
                out->reviewed.op=out->restore?KUI_SHELL_UPDATE_RESTORE:KUI_SHELL_UPDATE_INSTALL;
                if(!out->restore)snprintf(out->reviewed.path,sizeof(out->reviewed.path),"%s",review_path);
                memcpy(out->reviewed.directory,request->directory,sizeof(out->reviewed.directory));
                if(!out->baseline)kui_update_package_pin(package,&out->reviewed.package);
                for(uint32_t i=0;i<package->count;i++) {
                    const struct kui_update_entry *entry=&package->entries[i];
                    if(!strcmp(entry->path,"runtime.kui") && entry->bytes)
                        snprintf(out->gui_build,sizeof(out->gui_build),"%.12s",entry->build[0]?entry->build:package->build);
                    if(package->entries[i].policy==KUI_UPDATE_INHERIT_ROOT)++out->inherited_count;
                    else if(package->entries[i].policy==KUI_UPDATE_REMOVE)++out->removed_count;
                    else ++out->replacement_count;
                }
                if(!out->restore)memcpy(out->reviewed.target,package->build,sizeof(out->reviewed.target));
                out->reviewed.activation=activation;out->reviewed.storage=storage;
                if(!out->restore)changes=calloc(1,sizeof(*changes));
                bool space=out->restore || update_space(out,package,changes);
                ok=space && !kui_cancelled();
                if(!ok)out->already_installed=false;
                out->ready=ok && !out->already_installed;
                if(!out->status.errors || out->space_known)
                    snprintf(out->status.message,sizeof(out->status.message),"%s",out->already_installed?
                        "All package changes are already installed and verified.":out->ready?
                        out->restore?"Restore target checked. A confirms the selection.":"Package checked. A confirms installation.":
                        kui_cancelled()?"Update check stopped.":out->space_known?
                        "Not enough free space for the update and safety margin.":"Cannot confirm available SD space; installation is unavailable.");
                if(out->ready) {
                    if(++update_tokens==0u)++update_tokens;
                    out->reviewed.token=update_tokens;
                    /* Inspection replaces the transfer status. Keep cleanup or receipt warnings visible. */
                    if(nightly_notice[0])memcpy(out->status.message,nightly_notice,sizeof(nightly_notice));
                    update_reviewed=*out;
                }
            }
        }
    }
    if(package) {memset(package,0,sizeof(*package));free(package);}
    if(opened && !kui_games_storage_release()) {
        update_view_error(out,"Could not release update storage; restart/check selected version.");
        out->status.stopped=false;out->status.errors=1u;
        out->restart_required=mutation;ok=false;
    }
    out->status.complete=true;out->status.passed=ok && (!out->restore || out->ready || mutation);
    if(kui_cancelled() && !out->status.passed && !out->status.errors)out->status.stopped=true;
    if(!out->status.passed && !out->status.stopped && !out->status.errors)out->status.errors=1u;
    if(!out->status.passed) {out->ready=false;update_reviewed.ready=false;}
    if(paused_music) {
#if KUI_SCI2_STORAGE_GUI
        /* A failed handback can leave the DMA or SD bus quarantined. */
        if(!kui_sci2_storage_faulted())
#endif
            kui_music_resume();
        publish_music();
    }
}
static bool games_action_invalidates(unsigned action) {
    /* Read-only identity, music, directory and metadata jobs retain discovery.
     * So do settings, volume and log saves: they write only their own files
     * under /KUI. Writers, transport probes and memory handoffs explicitly
     * invalidate it. */
    return action==2 || (action>=4 && action<=7) || action==11 ||
        action==17 || action==18 || action==19 || action==22 ||
        action==25 || action==KUI_WORK_SCAN || action==33 || action==38 || action==40 ||
        (action>=42 && action<=48) || (action>=56 && action<=58) || action==62 ||
        action==64 || action==65 || action==67 || action==79 || action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY || action==KUI_WORK_REREAD ||
        action==83 || action==118 || action==119 || action==120 || action==126 || action==85 || action==86 || action==90 || action==92 || action==95 || action==98 || action==104 || action==105 || (action>=68 && action<=71);
}
static bool games_action_changes_content(unsigned action) {
    /* Directory-changing writers can add/remove launch selectors. Saved
     * recovery edits existing track bytes; it does not change this list and
     * must retain its same-session resume receipt. */
    /* FTP owns its mount and marks its first relevant write in that session. */
    return action==4 || action==5 || action==22 || action==62;
}
/* The item lies in the folder, or, unless it is a new empty folder, holds it. */
static bool files_item_reaches(const char *item,const char *folder,bool empty) {
    return kui_files_within(item,folder) || (!empty && kui_files_within(folder,item));
}
/* Worker: Card space's table is replaced (NULL: there is none now). The new
 * generation makes the next view drop the marks, which were for the old table. */
static void space_table_set(struct kui_files_sizes *table) {
    mutex_lock(&lock);
    struct kui_files_sizes *old=space_table;
    space_table=table;++space_generation;
    mutex_unlock(&lock);
    free(old);
}
/* UI loop, lock held: the rows Card space asked for, from the table of its
 * folder if there is one. */
static void space_view_locked(void) {
    kui_shell_set_space(&shell,space_table && !strcmp(space_table->path,shell.files_path)?space_table:NULL,
        space_generation);
}
/* Whether a File Manager job can change what Games lists: the item it takes,
 * or the place and name the item gets, lies in the folder Games watches.
 * Details changes nothing; a job that cannot be read counts as a change. */
static bool files_job_changes_games(const struct kui_files_job *job,const char *root) {
    /* Where Games keeps its saved lists and the generation files that say
     * which of them is current. Marking the list advances the generation
     * before the job runs; without that, taking away the newer generation
     * file would make a list saved under the older one current again. */
    static const char saved[]="/KUI/games-library";
    char folder[KUI_FILES_PATH_CAP],made[KUI_FILES_PATH_CAP];
    if(!root || !kui_files_path_valid(root) || !memchr(job->source,0,sizeof(job->source)) ||
       !memchr(job->target,0,sizeof(job->target)) || !memchr(job->name,0,sizeof(job->name)) ||
       !kui_files_path_valid(job->source)) return true;
    /* A new folder is empty: the folder it is made in may hold the watched
     * folder, as the top of the card does, and still nothing there changes. */
    bool empty=job->op==KUI_FILES_OP_MKDIR;
    if(!root[1] || files_item_reaches(job->source,root,empty) || files_item_reaches(job->source,saved,empty)) return true;
    switch(job->op) {
    case KUI_FILES_OP_DETAILS: case KUI_FILES_OP_DELETE: case KUI_FILES_OP_DELETE_MARKED: return false;
    case KUI_FILES_OP_MKDIR: memcpy(folder,job->source,sizeof(folder));break;
    case KUI_FILES_OP_RENAME: if(!kui_files_parent(folder,job->source)) return true;break;
    case KUI_FILES_OP_COPY: case KUI_FILES_OP_MOVE:
        if(!kui_files_path_valid(job->target)) return true;
        memcpy(folder,job->target,sizeof(folder));break;
    default: return true;
    }
    return !kui_files_join(made,folder,job->name) || kui_files_within(made,root) || files_item_reaches(made,saved,empty);
}
/* What files_game_problem returns when the card did not answer. The delete
 * tells it from a folder that changed by this address. */
static const char files_game_unread[]="Cannot read the SD card";
/* "Delete this game" only: NULL when the card itself shows that the job's
 * folder holds this game and nothing else. Worker, before the check and again
 * before the delete, each of which then connects to the card for itself. */
static const char *files_game_problem(void) {
    if(!files_game_pending[0])return NULL;
    if(kui_games_storage_open(kui_log)!=KUI_GAMES_STORAGE_OK)return files_game_unread;
    const char *problem=kui_games_folder_owns(files_job_pending.source,files_game_pending,kui_cancelled)?NULL:
        kui_cancelled()?"Stopped":kui_games_folder_unread()?files_game_unread:
        "This folder holds more than this game. Use File Manager.";
    (void)kui_games_storage_done(true);
    (void)kui_games_storage_release();
    return problem;
}
static bool games_idle_blocked_locked(void) {
    return busy || pending || video_preview || cancel_requested || games_cache_clear_pending ||
        sci_video_quiet.requested || !startup_finished || splash_active || boot_ready || probe_launch_ready;
}
#include "theme_picker_runtime.inc"
static bool games_idle_cancelled(void) {
    mutex_lock(&lock);
    bool stop=games_idle_blocked_locked();
    mutex_unlock(&lock);
    return stop;
}
/* Both rows share one read. The UI remains available while the sole I/O
 * worker owns the mount. This snapshot does not start save-history work. */
static bool vmu_tools_idle_work(void) {
    mutex_lock(&lock);
    unsigned generation=shell.vmu_emulation_generation;
    bool wanted=shell.vmu_emulation_background && generation!=vmu_tools_preference.generation &&
        !games_idle_blocked_locked();
    mutex_unlock(&lock);
    if(!wanted || kui_cd_audio_owns_drive()) return false;
    bool ok=false,enabled=true;
    unsigned slot=KUI_GAME_VMU_SLOT_A2;
    if(!salvage_session.parked) {
        kui_sd_set_params(KUI_STORAGE_AUTO,true);
        if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
            ok=kui_vmu_emulation_settings_load_full(&enabled,&slot,kui_log);
            if(!kui_games_storage_release()) ok=false;
        }
    }
    mutex_lock(&lock);
    vmu_tools_preference.generation=generation;vmu_tools_preference.slot=slot;
    vmu_tools_preference.ok=ok;vmu_tools_preference.enabled=enabled;
    mutex_unlock(&lock);
    return true;
}
/* Main only, between draws and with lock held. A held control, page change,
 * or foreground request drops the displayed movie before drawing the new UI. */
static bool games_hover_update_locked(const struct kui_shell_games_art_key *key,uint64_t now) {
    unsigned previous=games_hover_focus.generation;
    kui_shell_preview_focus_update(&games_hover_focus,key,now);
    if(previous!=games_hover_focus.generation || games_hover_finished) {
        atomic_store_explicit(&games_hover_audio_cancel,true,memory_order_relaxed);
        bool painted=games_hover_visible!=NULL;
        free(games_hover_visible);games_hover_visible=NULL;
        free(games_hover_ready);games_hover_ready=NULL;
        free(games_hover_spare);games_hover_spare=NULL;
        games_hover_finished=false;
        return painted;
    }
    if(!games_hover_ready) return false;
    games_hover_spare=games_hover_visible;
    games_hover_visible=games_hover_ready;
    games_hover_ready=NULL;
    return true;
}
static bool games_hover_current_locked(void) {
    return games_hover_focus.due && games_hover_focus.generation==games_hover_served &&
        !games_idle_blocked_locked() && !screenshot_frame_pending && !cd_drive_owned;
}
static bool games_hover_cancelled(void) {
    mutex_lock(&lock);
    bool stop=!games_hover_current_locked();
    mutex_unlock(&lock);
    return stop;
}
/* The audio thread can silence a departed row during a slow SD read without
 * waiting on the storage worker or taking the shell lock under its audio lock. */
static bool games_hover_audio_interrupted(void) {
    return atomic_load_explicit(&games_hover_audio_cancel,memory_order_relaxed);
}
/* One optional job on the sole storage worker. The file closes before this
 * returns or another action can take SD. Slow cards may skip movie frames. */
static bool games_hover_idle_work(void) {
    struct kui_games_entry entry;
    mutex_lock(&lock);
    bool wanted=games_hover_focus.due && games_hover_focus.generation!=games_hover_served &&
        !games_idle_blocked_locked() && !cd_drive_owned && !screenshot_frame_pending;
    if(wanted) {
        games_hover_served=games_hover_focus.generation;
        atomic_store_explicit(&games_hover_audio_cancel,false,memory_order_relaxed);
        entry=shell.games_listing.entries[games_hover_focus.key.row];
    }
    mutex_unlock(&lock);
    if(!wanted) return false;

    struct kui_hover_clip clip={0};
    uint16_t *pixels=NULL;
    int16_t *audio=NULL;
    bool audio_started=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(kui_hover_clip_open(&clip,&entry,kui_log,games_hover_cancelled)) {
        bool audio_pending=clip.audio_rate && kui_music_preview_enabled();
        size_t samples=(size_t)clip.frames*(clip.audio_rate/KUI_PREVIEW_FPS);
        bool audio_wanted=false;
        uint64_t started=0;
        unsigned next=0;
        while(!games_hover_cancelled()) {
            uint64_t now=timer_ms_gettime64();
            unsigned elapsed=next?(unsigned)((now-started)/(1000u/KUI_PREVIEW_FPS)):0;
            if(clip.frames==1 && !clip.audio_rate && elapsed<5u*KUI_PREVIEW_FPS) elapsed=0;
            if(elapsed>=clip.frames) break;
            if(audio_wanted && next) {
                mutex_lock(&lock);
                bool shown=games_hover_current_locked() && games_hover_visible;
                mutex_unlock(&lock);
                if(shown) {
                    /* Skip the sound for frames missed before the first paint. */
                    size_t offset=(size_t)((now-started)*clip.audio_rate/1000u);
                    if(offset<samples)
                        audio_started=kui_music_preview_play(audio+offset,samples-offset,clip.audio_rate,
                                                           games_hover_audio_interrupted);
                    audio_wanted=false;
                }
            }
            if(elapsed<next) {thd_sleep(10);continue;}
            mutex_lock(&lock);
            bool can_read=games_hover_current_locked() && !games_hover_ready;
            if(can_read) {pixels=games_hover_spare;games_hover_spare=NULL;}
            mutex_unlock(&lock);
            if(!can_read) {thd_sleep(10);continue;}
            if(!pixels) pixels=malloc(KUI_PREVIEW_FRAME_BYTES);
            if(!pixels || !kui_hover_clip_read(&clip,elapsed,pixels,games_hover_cancelled)) break;
            mutex_lock(&lock);
            if(games_hover_current_locked()) {
                games_hover_ready=pixels;pixels=NULL;
                if(!next) started=timer_ms_gettime64();
                next=elapsed+1u;
            }
            mutex_unlock(&lock);
            if(pixels) break;
            if(audio_pending) {
                /* The first frame is handed over and stays up as a still while
                 * the whole sound track is read. The clip's clock starts once
                 * the sound is in memory, so picture and sound begin together. */
                audio_pending=false;
                audio=kui_preview_load_audio(&clip.file,clip.frames,clip.audio_rate,games_hover_cancelled);
                audio_wanted=audio!=NULL;
                started=timer_ms_gettime64();
            }
        }
    }
    if(audio_started) kui_music_preview_stop();
    free(audio);
    kui_hover_clip_close(&clip);
    free(pixels);
    mutex_lock(&lock);
    if(games_hover_focus.generation==games_hover_served) games_hover_finished=true;
    mutex_unlock(&lock);
    return true;
}
/* All request/result state is protected by lock; only main applies replies. */
static void games_layout_request_update(enum kui_shell_action requested) {
    if(games_layout_seen==shell.games_layout_generation)return;
    games_layout_seen=shell.games_layout_generation;
    games_layout_request.valid=requested==KUI_SHELL_GAMES_LAYOUT_SAVE && shell.games_layout_saving;
    games_layout_request.generation=shell.games_layout_generation;
    games_layout_request.view=shell.games_view;
}
static bool games_layout_current(void) {
    return games_layout_running.valid && games_layout_request.valid && shell.games_layout_saving &&
        games_layout_running.generation==games_layout_request.generation &&
        games_layout_running.generation==shell.games_layout_generation &&
        games_layout_running.view==games_layout_request.view && games_layout_running.view==shell.games_view;
}
static bool games_layout_cancelled(void) {
    if(games_idle_cancelled())return true;
    mutex_lock(&lock);bool stop=!games_layout_current();mutex_unlock(&lock);return stop;
}
static bool games_layout_idle_work(void) {
    if(kui_cd_audio_owns_drive() || games_idle_cancelled())return false;
    mutex_lock(&lock);
    bool wanted=games_layout_request.valid && !games_layout_result_ready;
    if(wanted)games_layout_running=games_layout_request;
    mutex_unlock(&lock);
    if(!wanted || games_layout_cancelled())return false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool ok=kui_games_library_save_view(games_layout_running.view,kui_log,games_layout_cancelled);
    bool stopped=games_layout_cancelled();
    mutex_lock(&lock);
    if(!stopped && !busy && !pending && !cancel_requested && !video_preview && !sci_video_quiet.requested &&
       !boot_ready && !probe_launch_ready && games_layout_current()) {
        games_layout_result_generation=games_layout_running.generation;
        games_layout_result_view=games_layout_running.view;games_layout_result_ok=ok;
        games_layout_result_ready=true;games_layout_request.valid=false;
    }
    games_layout_running.valid=false;
    mutex_unlock(&lock);
    return true;
}
static bool games_selection_store(bool force) {
    if(!force && (kui_cd_audio_owns_drive() || games_idle_cancelled()))return false;
    mutex_lock(&lock);
    unsigned generation=games_selection_request;
    /* One failed save must not retry on every idle pass on read-only media.
     * The save before a launch still gets its own attempt. */
    bool wanted=generation!=games_selection_saved &&
        (force || (generation!=games_selection_failed && timer_ms_gettime64()>=games_selection_deadline));
    struct kui_games_selection last=games_selection_requested;
    mutex_unlock(&lock);
    if(!wanted)return false;
    salvage_session_forget();
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool ok=false;
    if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        ok=kui_games_selection_save(&last,kui_log);
        (void)kui_games_storage_done(ok);
    }
    mutex_lock(&lock);
    if(ok) games_selection_saved=generation;else games_selection_failed=generation;
    mutex_unlock(&lock);
    return true;
}
static bool games_art_cancelled(void) {
    if(games_idle_cancelled()) return true;
    mutex_lock(&lock);
    struct kui_shell_games_art_key current;
    bool stop=!games_art_request_valid || !kui_shell_games_art_key(&shell,&current) ||
        !kui_shell_games_art_same(&games_art_running,&current);
    mutex_unlock(&lock);
    return stop;
}
static bool games_art_idle_work(void) {
    if(kui_cd_audio_owns_drive() || games_idle_cancelled()) return false;
    mutex_lock(&lock);
    bool wanted=games_art_request_valid && !games_art_result_ready &&
        (!games_art_done_valid || !kui_shell_games_art_same(&games_art_requested,&games_art_done));
    if(wanted) {games_art_running=games_art_requested;games_art_running_entry=games_art_entry;}
    mutex_unlock(&lock);
    if(!wanted || games_art_cancelled()) return false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_games_cover_result result={0};
    bool ok=kui_games_selected_cover(&games_art_running_entry,kui_games_view_size(games_art_running.view),
        games_cover_staging,&result,kui_log,games_art_cancelled);
    bool stopped=games_art_cancelled();
    if(!ok && !stopped && !result.stopped) games_cache_invalidate();
    mutex_lock(&lock);
    if(!stopped && games_art_request_valid && !busy && !pending &&
       kui_shell_games_art_same(&games_art_requested,&games_art_running)) {
        games_art_result=result;games_art_published=games_art_running;games_art_result_ready=true;
        games_art_done=games_art_running;games_art_done_valid=true;
    }
    mutex_unlock(&lock);
    return true;
}
/* Requires lock; submitting a metadata hint never reserves the foreground
 * action slot or sets busy. A later hint replaces the queued request. */
static void vmu_game_info_request_start(void) {
    if(!shell.games_vmu_loading) return;
    memcpy(vmu_game_info_requested.product,shell.games_vmu_product,sizeof(vmu_game_info_requested.product));
    vmu_game_info_requested.native_route=shell.games_vmu_disc ||
        ((shell.games_detail.native_gd || shell.games_detail.native_cd) && !shell.games_detail.windows_ce);
    vmu_game_info_requested.generation=shell.games_vmu_generation;
    vmu_game_info_request_valid=true;
}
/* Requires lock. The running request is a private worker snapshot: opening
 * another game's options cannot change the product being read mid-operation. */
static bool vmu_game_info_current(void) {
    return vmu_game_info_request_valid && shell.games_vmu_loading && games_page(shell.page) &&
        vmu_game_info_running.generation==vmu_game_info_requested.generation &&
        vmu_game_info_running.generation==shell.games_vmu_generation &&
        vmu_game_info_running.native_route==vmu_game_info_requested.native_route &&
        !memcmp(vmu_game_info_running.product,vmu_game_info_requested.product,12u) &&
        !memcmp(vmu_game_info_running.product,shell.games_vmu_product,12u);
}
static bool vmu_game_info_cancelled(void) {
    if(games_idle_cancelled()) return true;
    mutex_lock(&lock);bool stop=!vmu_game_info_current();mutex_unlock(&lock);
    return stop;
}
static bool vmu_game_info_idle_work(void) {
    if(kui_cd_audio_owns_drive() || games_idle_cancelled()) return false;
    mutex_lock(&lock);
    bool wanted=vmu_game_info_request_valid && shell.games_vmu_loading && games_page(shell.page);
    if(wanted) vmu_game_info_running=vmu_game_info_requested;
    mutex_unlock(&lock);
    if(!wanted || vmu_game_info_cancelled()) return false;
    static struct kui_vmu_game_info result;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    kui_vmu_game_info_run(vmu_game_info_running.product,vmu_game_info_running.native_route,
        &result,kui_log,vmu_game_info_cancelled);
    bool stopped=vmu_game_info_cancelled();
    mutex_lock(&lock);
    if(!stopped && !busy && !pending && vmu_game_info_current()) {
        vmu_game_info_snapshot=result;
        vmu_game_info_request_result=vmu_game_info_running.generation;++vmu_game_info_generation;
        vmu_game_info_request_valid=false;
    }
    mutex_unlock(&lock);
    return true;
}
/* Requires lock, just like the read-only information request fence. */
static bool vmu_game_default_current(void) {
    return shell.games_vmu_default_saving && shell.games_vmu_loading &&
        shell.page==KUI_SHELL_GAMES_VMU_CARD && shell.games_vmu_generation==vmu_game_default_generation &&
        !memcmp(shell.games_vmu_product,vmu_game_default_pending.product,12u) &&
        !memcmp(shell.games_vmu_selection.product,vmu_game_default_pending.product,12u) &&
        shell.games_vmu_selection.selected &&
        shell.games_vmu_selection.pair==vmu_game_default_pending.pair &&
        !memcmp(shell.games_vmu_selection.identity,vmu_game_default_pending.identity,16u) &&
        shell.games_vmu_selection.candidates_sequence==vmu_game_default_pending.candidates_sequence &&
        !memcmp(shell.games_vmu_selection.storage.cid,vmu_game_default_pending.storage.cid,16u) &&
        shell.games_vmu_selection.storage.card_sectors==vmu_game_default_pending.storage.card_sectors &&
        shell.games_vmu_selection.storage.partition_first==vmu_game_default_pending.storage.partition_first &&
        shell.games_vmu_selection.storage.partition_end==vmu_game_default_pending.storage.partition_end &&
        shell.games_vmu_selection.storage.high_capacity==vmu_game_default_pending.storage.high_capacity &&
        shell.games_vmu_default_clear==vmu_game_default_clear_pending;
}
static bool vmu_game_default_cancelled(void) {
    if(kui_cancelled()) return true;
    mutex_lock(&lock);bool same=vmu_game_default_current();mutex_unlock(&lock);return !same;
}
static void vmu_game_default_publish(const struct kui_vmu_game_info *result) {
    mutex_lock(&lock);
    if(vmu_game_default_current()) {
        vmu_game_info_snapshot=*result;
        vmu_game_info_request_result=vmu_game_default_generation;++vmu_game_info_generation;
    }
    mutex_unlock(&lock);
}
static void vmu_game_default_work(void) {
    static struct kui_vmu_game_info result;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    (void)kui_vmu_game_info_default(&vmu_game_default_pending,vmu_game_default_clear_pending,
        &result,kui_log,vmu_game_default_cancelled);
    vmu_game_default_publish(&result);
}
/* These jobs use one private request and a worker-owned preview token. The
 * shell never confirms a row number, nor supplies a replacement image. */
static bool vmu_virtual_storage_pin(struct kui_vmu_game_candidates_storage *storage) {
    memset(storage,0,sizeof(*storage));
    struct kui_vmu_sd_identity id;const struct kui_volume *volume=kui_media_volume();
    if(!volume || !volume->count || !kui_storage_session_identity(&id) || !id.sectors) return false;
    memcpy(storage->cid,id.cid,16u);storage->card_sectors=id.sectors;
    storage->high_capacity=id.high_capacity?1u:0u;
    storage->partition_first=volume->start;storage->partition_end=(uint64_t)volume->start+volume->count;
    return true;
}
static bool vmu_virtual_storage_same(const struct kui_vmu_game_candidates_storage *a,
        const struct kui_vmu_game_candidates_storage *b) {
    return !memcmp(a->cid,b->cid,16u) && a->card_sectors==b->card_sectors &&
        a->high_capacity==b->high_capacity && a->partition_first==b->partition_first &&
        a->partition_end==b->partition_end;
}
static void vmu_virtual_delete_work(bool commit) {
    struct kui_app_status status={0};int result=KUI_VMU_LIBRARY_IO;
    char backup[8]={0};bool backup_failed=false;
    if(!commit) {
        memset(&vmu_virtual_preview,0,sizeof(vmu_virtual_preview));
        memset(&vmu_virtual_preview_storage,0,sizeof(vmu_virtual_preview_storage));
        vmu_virtual_preview_storage_valid=false;
    }
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
#if KUI_SCI2_NATIVE_GUI
        if(commit && kui_sci2_active()) kui_sci2_guard_vmu_writes();
#endif
        const struct kui_shell_vmu_delete_request *r=&vmu_virtual_request_pending;
        struct kui_vmu_game_candidates_storage storage;
        bool pin=vmu_virtual_storage_pin(&storage);
        if(!commit) {
            result=pin?kui_vmu_library_delete_preview(r->path,r->identity,r->whole_card?NULL:r->save_name,
                &vmu_virtual_preview,kui_log,kui_cancelled):KUI_VMU_LIBRARY_INVALID;
            /* The pin is independent of catalogue existence. Recheck after
             * reading so the confirmed bytes also belong to this same SD. */
            if(result==KUI_VMU_LIBRARY_OK) {
                struct kui_vmu_game_candidates_storage after;
                if(!vmu_virtual_storage_pin(&after) || !vmu_virtual_storage_same(&storage,&after))
                    result=KUI_VMU_LIBRARY_INVALID;
                else {
                    memcpy(&vmu_virtual_preview_storage,&storage,sizeof(storage));
                    vmu_virtual_preview_storage_valid=true;
                }
            }
        } else {
            bool same=vmu_virtual_preview.ready && !strcmp(r->path,vmu_virtual_preview.path) &&
                !memcmp(r->identity,vmu_virtual_preview.identity,16u) &&
                r->whole_card==vmu_virtual_preview.whole_card &&
                (r->whole_card || !strcmp(r->save_name,vmu_virtual_preview.save_name));
            result=KUI_VMU_LIBRARY_INVALID;
            if(same && pin && vmu_virtual_preview_storage_valid &&
               vmu_virtual_storage_same(&storage,&vmu_virtual_preview_storage)) {
                result=kui_vmu_predelete_archive(&vmu_virtual_preview,backup,kui_log,kui_cancelled);
                backup_failed=result!=KUI_VMU_LIBRARY_OK;
                if(!backup_failed) {
                    struct kui_vmu_game_candidates_storage after_backup;
                    result=vmu_virtual_storage_pin(&after_backup) && vmu_virtual_storage_same(&storage,&after_backup)?
                        kui_vmu_library_delete_commit(&vmu_virtual_preview,&storage,backup,kui_log,kui_cancelled):KUI_VMU_LIBRARY_INVALID;
                }
            }
            if(result==KUI_VMU_LIBRARY_OK) {
                struct kui_vmu_game_candidates_storage after;
                if(!vmu_virtual_storage_pin(&after) || !vmu_virtual_storage_same(&storage,&after))
                    result=KUI_VMU_LIBRARY_UNCERTAIN;
            }
            vmu_virtual_preview.ready=false;
        }
        if(!kui_games_storage_done(false)) result=KUI_VMU_LIBRARY_UNCERTAIN;
    }
    status.complete=true;status.passed=result==KUI_VMU_LIBRARY_OK;
    if(commit || !status.passed) {
        vmu_virtual_preview.ready=false;vmu_virtual_preview_storage_valid=false;
    }
    status.stopped=result==KUI_VMU_LIBRARY_CANCELLED;status.errors=!status.passed && !status.stopped;
    snprintf(status.message,sizeof(status.message),"%s",status.passed?
        (commit?(vmu_virtual_request_pending.whole_card?"Virtual card deleted.":"Save deleted from the virtual card."):
            "Selected card checked. Choose Cancel or Delete."):
        status.stopped?"Delete stopped safely; reopen the card to check it.":
        result==KUI_VMU_LIBRARY_UNCERTAIN?"Storage result uncertain. Refresh VMU tools before another action.":
        "Delete refused: card or save changed, or storage could not be checked. Refresh and retry.");
    if(status.passed && commit && backup[0])
        snprintf(status.message,sizeof(status.message),"%s deleted. SD backups / %s / card.vmd",
            vmu_virtual_request_pending.whole_card?"Card":"Save",backup);
    if(commit && backup[0] && !status.passed && !status.stopped)
        snprintf(status.message,sizeof(status.message),result==KUI_VMU_LIBRARY_UNCERTAIN?
            "Delete uncertain. Check card and SD backups / %s":"Delete blocked. Check card and SD backups / %s",backup);
    if(backup_failed && !status.stopped && result!=KUI_VMU_LIBRARY_UNCERTAIN)
        snprintf(status.message,sizeof(status.message),"%s",result==KUI_VMU_LIBRARY_UNEXTRACTABLE?
            "Delete blocked. Some saves cannot be extracted.":"Delete blocked. Cannot verify the SD recovery copy.");
    mutex_lock(&lock);vmu_virtual_status=status;vmu_virtual_committed=commit;
    vmu_virtual_ready=!commit && status.passed && vmu_virtual_preview.ready;
    vmu_virtual_users=vmu_virtual_preview.users;vmu_virtual_result_generation=vmu_virtual_request_generation;
    ++vmu_virtual_generation;mutex_unlock(&lock);
}
static void vmu_card_load_work(void) {
    struct kui_vmu_backup_entry card=vmu_card_pending;card.readable=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    if(kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
        int result=kui_vmu_library_describe(vmu_card_pending.path,vmu_card_pending.identity,&card,kui_log,kui_cancelled);
        if(!kui_games_storage_done(false) || result!=KUI_VMU_LIBRARY_OK) card.readable=false;
        if(card.readable && !card.custom_label && vmu_card_pending.label[0])
            memcpy(card.label,vmu_card_pending.label,sizeof(card.label));
    }
    if(!card.readable) {
        card=vmu_card_pending;card.readable=false;
        snprintf(card.games,sizeof(card.games),"Card changed or could not be checked. Return and refresh game options.");
    }
    mutex_lock(&lock);vmu_card_result=card;vmu_card_result_generation=vmu_card_request_generation;
    ++vmu_card_generation;mutex_unlock(&lock);
}
static bool games_warm_cancelled(void) {
    if(games_idle_cancelled()) return true;
    mutex_lock(&lock);
    bool stop=(games_hover_focus.due && games_hover_focus.generation!=games_hover_served) ||
        (games_art_request_valid &&
         (!games_art_done_valid || !kui_shell_games_art_same(&games_art_requested,&games_art_done)));
    mutex_unlock(&lock);
    return stop;
}
/* Only Games browsing (listing, inspection and its launch settings) shares
 * the held storage session. Every other job connects and mounts for itself,
 * so it starts with the card released. */
static bool games_session_action(unsigned action) {
    return action==54 || action==55 || action==76 || action==109 || (action>=112u && action<=115u) ||
        action==KUI_GAMES_ART_SOURCE_READ_JOB || action==KUI_GAMES_ART_SOURCE_SAVE_JOB;
}
/* Release the held session when the owner leaves Games or browsing has done
 * no storage work for a while; the next browsing job connects again. */
#define GAMES_STORAGE_IDLE_MS 15000u
static void games_storage_idle(void) {
    static unsigned seen;static uint64_t last;
    uint64_t now=timer_ms_gettime64();
    unsigned jobs=kui_games_storage_jobs();
    if(jobs!=seen || !last) {seen=jobs;last=now;}
    if(!kui_games_storage_active()) return;
    mutex_lock(&lock);
    bool browsing=games_page(shell.page) || shell.page==KUI_SHELL_THEME_PICKER;
    mutex_unlock(&lock);
    if(!browsing || now-last>=GAMES_STORAGE_IDLE_MS) (void)kui_games_storage_release();
}
/* A Flow neighbor is ordinary bounded catalogue work on the sole worker.
 * Row preloading precedes artwork so moving past row eight need not wait for
 * decoding covers. A failed card gets one attempt per viewport/context. */
static bool games_flow_current(void) {
    return shell.page==KUI_SHELL_GAMES && !shell.games_loading &&
        kui_shell_games_view(&shell)==KUI_GAMES_VIEW_FLOW && games_flow_request.valid &&
        shell.games_page==games_flow_request.origin && shell.games_flow_epoch==games_flow_request.epoch &&
        !strcmp(shell.games_path,games_flow_request.root) && !strcmp(shell.games_group,games_flow_request.group) &&
        shell.games_filter==games_flow_request.query.activity && games_query_same(&shell.games_query,&games_flow_request.query);
}
static bool games_flow_cancelled(void) {
    if(games_idle_cancelled())return true;
    mutex_lock(&lock);bool stop=!games_flow_current();mutex_unlock(&lock);
    return stop;
}
static bool games_flow_idle_work(void) {
    if(kui_cd_audio_owns_drive() || games_idle_cancelled())return false;
    mutex_lock(&lock);
    unsigned page=0,epoch=0;
    bool wanted=!games_flow_ready && kui_shell_games_flow_needed(&shell,&page,&epoch);
    if(wanted && games_flow_request.valid && games_flow_request.failed && games_flow_request.page==page &&
       games_flow_request.epoch==epoch && games_flow_current())wanted=false;
    if(wanted) {
        snprintf(games_flow_request.root,sizeof(games_flow_request.root),"%s",shell.games_path);
        snprintf(games_flow_request.group,sizeof(games_flow_request.group),"%s",shell.games_group);
        games_flow_request.query=shell.games_query;games_flow_request.query.activity=shell.games_filter;
        games_flow_request.origin=shell.games_page;games_flow_request.page=page;games_flow_request.epoch=epoch;
        games_flow_request.failed=false;games_flow_request.valid=true;
    }
    mutex_unlock(&lock);
    if(!wanted)return false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    /* Catalogue rows already carry their titles; no title records are read. */
    bool ok=page<=UINT_MAX/KUI_GAMES_ROWS &&
        kui_games_library_rows_query(games_flow_request.root,games_flow_request.group,page*KUI_GAMES_ROWS,
            KUI_GAMES_VIEW_FLOW,&games_flow_request.query,&games_flow_rows,kui_log,games_flow_cancelled);
    mutex_lock(&lock);
    if(games_flow_current() && !busy && !pending && !cancel_requested && !games_cache_clear_pending &&
       !video_preview && !sci_video_quiet.requested && !boot_ready && !probe_launch_ready) {
        if(ok) {
            games_flow_result_page=page;games_flow_result_epoch=epoch;games_flow_ready=true;
        } else games_flow_request.failed=true;
    }
    mutex_unlock(&lock);
    return true;
}
/* Requires the lock. True while the page the work began on is still the one
 * shown, settled, with its selected art done. */
static bool games_prefetch_current(void) {
    return shell.page==KUI_SHELL_GAMES && !shell.games_loading &&
        games_prefetch.valid && shell.games_page==games_prefetch.page &&
        shell.games_filter==games_prefetch.filter &&
        games_query_same(&shell.games_query,&games_prefetch.query) &&
        !strcmp(shell.games_group,games_prefetch.group) &&
        kui_shell_games_view(&shell)==games_prefetch.view && !strcmp(shell.games_path,games_prefetch.root) &&
        !strcmp(shell.games_path,shell.games_listing.root) &&
        (!games_art_request_valid ||
         (games_art_done_valid && kui_shell_games_art_same(&games_art_requested,&games_art_done)));
}
static bool games_prefetch_cancelled(void) {
    if(games_idle_cancelled()) return true;
    mutex_lock(&lock);
    bool stop=!games_prefetch_current() || (games_hover_focus.due && games_hover_focus.generation!=games_hover_served);
    mutex_unlock(&lock);
    return stop;
}
/* List one page for background work. A stop resumes the step later; a
 * storage failure ends the work for this page, so a failing card is not
 * reread on every idle pass. */
static bool games_prefetch_rows(unsigned offset,struct kui_games_page *rows) {
    if(kui_games_library_rows_query(games_prefetch.root,games_prefetch.group,offset,games_prefetch.view,
       &games_prefetch.query,rows,kui_log,
       games_prefetch_cancelled)) return true;
    if(!games_prefetch_cancelled()) games_prefetch.step=GAMES_PREFETCH_DONE;
    return false;
}
/* Worker only. True when the row's tile is published or not needed. */
static bool games_tile_publish(unsigned row,const struct kui_games_entry *entry,unsigned view,enum kui_cover_size size) {
    if(row>=KUI_GAMES_ROWS || (view!=KUI_GAMES_VIEW_COMPACT && view!=KUI_GAMES_VIEW_GALLERY) ||
       size!=kui_games_view_size(view) || !memchr(entry->group,0,sizeof(entry->group)) ||
       !memchr(entry->cover_path,0,sizeof(entry->cover_path))) return true;
    unsigned edge=kui_cover_edge(size);
    bool done=false;
    mutex_lock(&lock);
    if(!games_prefetch_current() || games_tiles_invalid) done=true; /* Nothing to show now. */
    else if(games_tile_info[row].published) {
        done=games_tile_info[row].view==view && !strcmp(games_tile_info[row].path,entry->path) &&
            !strcmp(games_tile_info[row].name,entry->name) &&
            !strcmp(games_tile_info[row].group,entry->group) &&
            !strcmp(games_tile_info[row].cover_path,entry->cover_path);
    } else {
        if(!games_tiles[row]) games_tiles[row]=malloc(GAMES_TILE_BYTES);
        if(games_tiles[row]) {
            memcpy(games_tiles[row],games_prefetch_pixels,(size_t)edge*edge*sizeof(uint16_t));
            snprintf(games_tile_info[row].path,sizeof(games_tile_info[row].path),"%s",entry->path);
            snprintf(games_tile_info[row].name,sizeof(games_tile_info[row].name),"%s",entry->name);
            strcpy(games_tile_info[row].group,entry->group);
            strcpy(games_tile_info[row].cover_path,entry->cover_path);
            games_tile_info[row].view=view;games_tile_info[row].published=true;games_tiles_changed=true;
        }
        done=true; /* Allocation failure leaves the placeholder. */
    }
    mutex_unlock(&lock);
    return done;
}
/* The rows of the page after or before the one shown; none past either end. */
static bool games_prefetch_side(const struct kui_games_page *shown,unsigned page,bool previous,struct kui_games_page *out) {
    if(previous?!page:(!shown->has_more || page>=UINT_MAX/KUI_GAMES_ROWS)) {out->count=0;return true;}
    return games_prefetch_rows((previous?page-1u:page+1u)*KUI_GAMES_ROWS,out);
}
/* Worker only, with the page on screen complete. What a page turn shows next
 * goes into the same cover cache, within its budget: every tile of both
 * neighbouring pages in Compact and Gallery; in List and Flow, which draw one
 * cover, the row the selection lands on (the next page's first row, and the
 * previous page's first row in List or last row in Flow). One call reads at
 * most one cover from the card, so a foreground request and the other idle
 * jobs get their turn in between. The step only moves forward, so each row
 * is read at most once per visit however the cache turns over. */
static void games_prefetch_near(const struct kui_games_page *shown,unsigned page,unsigned view) {
    const enum kui_cover_size size=kui_games_view_size(view);
    const bool tiles=view==KUI_GAMES_VIEW_COMPACT || view==KUI_GAMES_VIEW_GALLERY;
    const unsigned end=2u*KUI_GAMES_ROWS,from=games_prefetch.step-GAMES_PREFETCH_NEAR;
    unsigned target=end;
    struct kui_games_page *other=malloc(sizeof(*other));
    if(!other) {games_prefetch.step=GAMES_PREFETCH_DONE;return;}
    /* Neighbours already in the cache count as used before anything is read,
     * so a new cover displaces a page that is no longer near, not one of
     * them. Previous page first: the pass ends holding the next page's rows. */
    for(unsigned side=2u;side--;) {
        if(!games_prefetch_side(shown,page,side,other)) {free(other);return;}
        for(unsigned row=other->count;row--;) {
            const struct kui_games_entry *entry=&other->entries[row];
            unsigned landing=side && view==KUI_GAMES_VIEW_FLOW?other->count-1u:0u;
            /* An assigned picture is decoded whole, which cannot be stopped
             * part-way: it is left to its own page. */
            if((!tiles && row!=landing) || entry->directory || entry->disabled || entry->cover_path[0]) continue;
            if(!kui_games_cover_cached(entry,size) && side*KUI_GAMES_ROWS+row>=from) target=side*KUI_GAMES_ROWS+row;
        }
    }
    if(target==end) games_prefetch.step=GAMES_PREFETCH_DONE;
    else if(target<KUI_GAMES_ROWS || games_prefetch_side(shown,page,true,other)) {
        /* The page on screen becomes the most recently used. Storing the new
         * cover drops the least recently used first, and eight covers with
         * one more always fit, so no cover on screen is dropped for it. */
        for(unsigned row=0;row<shown->count;row++) (void)kui_games_cover_cached(&shown->entries[row],size);
        if(target%KUI_GAMES_ROWS>=other->count) games_prefetch.step=GAMES_PREFETCH_DONE;
        else {
            struct kui_games_cover_result result;
            bool ok=kui_games_selected_cover(&other->entries[target%KUI_GAMES_ROWS],size,games_prefetch_pixels,
                &result,kui_log,games_prefetch_cancelled);
            /* A stop tries this row again later; a failing card ends the work. */
            if(!result.stopped && !games_prefetch_cancelled())
                games_prefetch.step=ok?GAMES_PREFETCH_NEAR+target+1u:GAMES_PREFETCH_DONE;
        }
    }
    free(other);
}
static bool games_prefetch_idle_work(void) {
    if(kui_cd_audio_owns_drive() || games_idle_cancelled()) return false;
    mutex_lock(&lock);
    bool showing=shell.page==KUI_SHELL_GAMES && !shell.games_loading &&
        !strcmp(shell.games_path,shell.games_listing.root);
    if(showing && (!games_prefetch.valid || shell.games_page!=games_prefetch.page ||
       kui_shell_games_view(&shell)!=games_prefetch.view || shell.games_filter!=games_prefetch.filter ||
       !games_query_same(&shell.games_query,&games_prefetch.query) ||
       strcmp(shell.games_path,games_prefetch.root) ||
       strcmp(shell.games_group,games_prefetch.group))) {
        snprintf(games_prefetch.root,sizeof(games_prefetch.root),"%s",shell.games_path);
        snprintf(games_prefetch.group,sizeof(games_prefetch.group),"%s",shell.games_group);
        games_prefetch.page=shell.games_page;games_prefetch.view=kui_shell_games_view(&shell);
        games_prefetch.filter=shell.games_filter;
        games_prefetch.query=shell.games_query;games_prefetch.query.activity=shell.games_filter;
        games_prefetch.step=0;games_prefetch.valid=true;
    }
    bool wanted=showing && games_prefetch_current() && games_prefetch.step<GAMES_PREFETCH_DONE;
    mutex_unlock(&lock);
    if(!wanted) return false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    const unsigned page=games_prefetch.page,view=games_prefetch.view,offset=page*KUI_GAMES_ROWS;
    struct kui_games_page *rows=&games_idle_rows;
    if(games_prefetch.step<GAMES_PREFETCH_ART) games_prefetch.step=GAMES_PREFETCH_ART;
    /* Box art of every row on screen, so moving the selection shows it, and
     * Compact/Gallery tiles for every row. A slot still holding the previous
     * page's tile is retried on a later pass, served from the cover cache. */
    if(!games_prefetch_rows(offset,rows)) return true;
    if(games_prefetch.step>=GAMES_PREFETCH_NEAR) {games_prefetch_near(rows,page,view);return true;}
    bool tiles_done=true;
    for(unsigned row=0;row<rows->count;row++) {
        struct kui_games_cover_result result;
        (void)kui_games_selected_cover(&rows->entries[row],kui_games_view_size(view),
            games_prefetch_pixels,&result,kui_log,games_prefetch_cancelled);
        if(games_prefetch_cancelled()) return true;
        if(result.cover && !result.stopped && !games_tile_publish(row,&rows->entries[row],view,result.size))
            tiles_done=false;
    }
    if(tiles_done) games_prefetch.step=GAMES_PREFETCH_NEAR;
    return true;
}
static void games_warm_idle_work(void) {
    if(games_warm_done || kui_cd_audio_owns_drive() || games_warm_cancelled()) return;
    mutex_lock(&lock);bool song_pending=music_requested>=0 && music_snapshot.enabled && music_snapshot.volume;mutex_unlock(&lock);
    /* A song that waits for its next try does not hold the Games library back. */
    if(song_pending && !music_retry_waiting()) return;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    bool ok=kui_games_library_rows(KUI_GAMES_SCAN_ROOT,"",0,KUI_GAMES_VIEW_SAVED,&games_idle_rows,kui_log,games_warm_cancelled);
    if(!games_warm_cancelled()) {
        if(!ok) games_cache_invalidate();
        games_warm_done=true;
    }
}
#endif
#ifdef KUI_SD_RUNTIME
/* Called by the drawing thread with lock held, before dispatching the chord
 * as ordinary menu input. Capture the last completed picture, before notices. */
static void screenshot_request(void) {
    bool handoff=worker_active_action==22u || worker_active_action==25u || worker_active_action==44u || worker_active_action==126u ||
        (worker_active_action>=56u && worker_active_action<=58u) || worker_active_action==104u;
    if(screenshot_frame_pending || screenshot_writing) {
        snprintf(screenshot_notice,sizeof(screenshot_notice),"Screenshot already queued; please wait.");
    } else if(!shell_frame || !shell_frame_ready || boot_ready || probe_launch_ready || handoff) {
        /* A launch gives the picture up when it is queued, before the worker
         * takes it. Other large jobs give it up too, and are no handoff. */
        bool leaving=handoff || boot_ready || probe_launch_ready || pending==104u || pending==126u ||
            (pending>=56u && pending<=58u);
        snprintf(screenshot_notice,sizeof(screenshot_notice),"%s",leaving?
            "Screenshot unavailable during game handoff; try again in K-UI.":
            "Screenshot unavailable while this job runs.");
    } else {
        screenshot_frame_pending=shell_frame;
        shell_frame=NULL;shell_frame_ready=false;
        snprintf(screenshot_notice,sizeof(screenshot_notice),"Screenshot queued; saving when storage is free.");
        if(!busy && !pending) {pending=108u;busy=true;cancel_requested=false;ui_hz_busy=2;}
    }
    screenshot_notice_until=timer_ms_gettime64()+5000u;
}
static void screenshot_operation(void) {
    mutex_lock(&lock);
    uint16_t *pixels=screenshot_frame_pending;
    screenshot_frame_pending=NULL;screenshot_writing=true;
    mutex_unlock(&lock);
    char path[KUI_SCREENSHOT_PATH_CAP]={0};
    bool saved=false;
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    if(pixels && !kui_storage_session_open_media(&card,true)) {
        FATFS fs;
        if(kui_mount(&fs,kui_log)) {
            saved=kui_screenshot_save_rgb565(pixels,640u*480u,640u,480u,640u,path,kui_log);
        }
        if(kui_storage_session_close(&card)) saved=false;
    }
    free(pixels);
    mutex_lock(&lock);
    screenshot_writing=false;
    if(saved)snprintf(screenshot_notice,sizeof(screenshot_notice),"Saved %s",path+2);
    else snprintf(screenshot_notice,sizeof(screenshot_notice),"Screenshot save failed; see Diagnostics.");
    screenshot_notice_until=timer_ms_gettime64()+5000u;
    mutex_unlock(&lock);
    kui_log("K-UI screenshot: %s",saved?path:"save not confirmed");
}
static void update_restart_failure(bool stopped,const char *message) {
    mutex_lock(&lock);
    update_failure(update_restart_generation,stopped,message);update_snapshot.restart_required=true;
    mutex_unlock(&lock);
}
/* Runs only on the exclusive storage worker. Once ready is published, this
 * worker parks without further storage/audio work until main accepts or
 * rejects the image. BIOS restart remains the separate action44 path. */
static void update_restart_operation(void) {
    if(!update_snapshot.selection_known) {
        update_restart_failure(false,"Restart target unchecked. Press X to refresh.");return;
    }
    mutex_lock(&lock);kui_menu_sound_shutdown();mutex_unlock(&lock);
    kui_music_shutdown();publish_music();
    struct kui_update_boot_view view={0};FATFS fs;
    enum kui_update_boot_result result=KUI_UPDATE_BOOT_ERROR;
    kui_disc_idle_cancel(&disc_idle);
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    struct kui_storage_session card={0};
    bool connected=!kui_storage_session_open_media(&card,true),mounted=connected && kui_mount(&fs,kui_log);
    if(mounted)result=kui_update_boot_reload(KUI_BUILD_ID,kui_storage_selected(),
        &update_restart_image,&view,kui_log,kui_cancelled);
    bool released=!kui_storage_session_close(&card);
    /* Recovery may load an older bank or ROOT. Compare the actual bank,
     * since two kits can share a GUI and a damaged unused slot sets fallback. */
    if(result==KUI_UPDATE_BOOT_CHAIN && released && !kui_cancelled() &&
       !strcmp(view.bank,update_snapshot.selected)) {
        mutex_lock(&lock);update_restart_ready=true;mutex_unlock(&lock);
        for(;;) {
            thd_sleep(16);
            mutex_lock(&lock);bool waiting=update_restart_ready;mutex_unlock(&lock);
            if(!waiting)break;
        }
    } else {
        kui_runtime_free(&update_restart_image);kui_update_boot_reload_abort();
        update_restart_failure(kui_cancelled(),!connected || !mounted?
            "Restart K-UI could not open the boot SD card; current GUI retained.":!released?
            "Restart K-UI could not release storage; current GUI retained.":kui_cancelled()?
            "Restart K-UI stopped; current GUI retained.":result==KUI_UPDATE_BOOT_CHAIN?
            "Restart target changed. X refresh, Y previous, R SD.":view.notice[0]?view.notice:
            "Restart K-UI could not validate the selected runtime; current GUI retained.");
    }
    /* Main freed/rejected the image and restored the original module pin.
     * Shutdown joined the audio thread; recreate its RAM services on abort. */
    restore_menu_music();
    mutex_lock(&lock);music_cache_attempted=0;
    (void)kui_menu_sound_init();kui_menu_sound_config(system_current.menu_sounds,system_current.music_volume);
    mutex_unlock(&lock);publish_music();
}
#endif
#ifdef KUI_SD_RUNTIME
/* A failed fill may have decoded part of a page. Keep the request
 * identity and reason for the shell, never a selectable partial row.
 * Matching the layout lets Flow keep its window at a failed cold edge. */
static void games_failed_rows(struct kui_games_page *page,unsigned view,bool stopped) {
    page->count=page->total=0;page->has_more=false;page->activity_notice=true;
    if(view<KUI_GAMES_VIEW_COUNT)page->view=view;
    if(!page->message[0])snprintf(page->message,sizeof(page->message),"%s",stopped?
        "Games browse stopped.":"Cannot read this folder. Check storage or scan again.");
}
/* Only a successful jump overrides the selected name. On a miss, follow
 * the row through the newly filtered order, then choose its nearest
 * surviving neighbor. A shorter final page may now be one page earlier. */
static bool games_seek_rows(bool jump,unsigned row,unsigned *offset,unsigned *selected,
        struct kui_games_page *page,kui_cancel_fn cancel) {
    bool missing=false;
    if(jump) {
        if(games_jump_step_pending) {
            (void)kui_games_library_step_query(games_path_pending,games_group_pending,&games_query_pending,
                row,games_jump_step_pending>0,&row,kui_log,cancel);
        } else missing=!kui_games_library_jump_query(games_path_pending,games_group_pending,games_jump_pending,
            &games_query_pending,&row,kui_log,cancel);
    }
    if((!jump || missing) && games_seek_pending[0])
        (void)kui_games_library_find_query(games_path_pending,games_group_pending,games_seek_pending,
            &games_query_pending,&row,kui_log,cancel);
    *offset=row/KUI_GAMES_ROWS*KUI_GAMES_ROWS;
    if(!kui_games_library_rows_query(games_path_pending,games_group_pending,*offset,games_view_pending,
            &games_query_pending,page,kui_log,cancel))return false;
    if(row>=page->total) {
        row=page->total?page->total-1u:0u;
        if(row<*offset) {
            *offset=row/KUI_GAMES_ROWS*KUI_GAMES_ROWS;
            if(page->total && !kui_games_library_rows_query(games_path_pending,games_group_pending,*offset,
                    games_view_pending,&games_query_pending,page,kui_log,cancel))return false;
        }
    }
    *selected=row-*offset;
    if(missing) {
        page->activity_notice=true;
        snprintf(page->message,sizeof(page->message),"No %c titles in this view.",games_jump_pending);
    }
    return true;
}

/* Display metadata is private to a single visit. A direct-mapped window
 * keeps six consecutive pages without retaining card images or a mount.
 * Opening or changing a card still goes through the normal identity checks. */
enum { VMU_COLLECTION_PAGES=6 };
struct vmu_collection_pages {
    struct kui_vmu_backup_view *slot[VMU_COLLECTION_PAGES];
};
static void vmu_collection_forget(struct vmu_collection_pages *pages) {
    for(unsigned i=0;i<VMU_COLLECTION_PAGES;i++) if(pages->slot[i]) {
        free(pages->slot[i]);pages->slot[i]=NULL;
    }
}
static bool vmu_collection_blocked(void) {
#if KUI_SCI2_RIPPER
    return kui_sci2_storage_blocked();
#else
    return false;
#endif
}
static void vmu_collection_browse(struct vmu_collection_pages *pages,unsigned page,unsigned total,
                                  bool release_failed,struct kui_vmu_backup_view *out) {
    if(release_failed || vmu_collection_blocked()) {
        vmu_collection_forget(pages);
        memset(out,0,sizeof(*out));out->page=page;
        out->status.complete=true;out->status.errors=1;
        snprintf(out->status.message,sizeof(out->status.message),"Storage unavailable. Virtual VMUs not read.");
        return;
    }
    if(!total) vmu_collection_forget(pages);
    struct kui_vmu_backup_view **slot=&pages->slot[page%VMU_COLLECTION_PAGES];
    if(*slot && (*slot)->page==page && (*slot)->total==total && !kui_cancelled()) {
        *out=**slot;
        return;
    }
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
    kui_vmu_collection_run(page,out,kui_log,kui_cancelled,app_progress);
    /* The app publishes success only after release. Discard partial rows
     * even when the catalog read succeeded but the final release failed. */
    if(!out->status.complete || !out->status.passed || out->status.stopped ||
       out->status.errors || vmu_collection_blocked() || kui_cancelled()) {
        vmu_collection_forget(pages);
        out->count=out->total=0;
        return;
    }
    if(total && total!=out->total) vmu_collection_forget(pages);
    if(out->total<=KUI_VMU_ROWS || out->page!=page || !out->count || out->count>KUI_VMU_ROWS) return;
    if(!*slot) *slot=malloc(sizeof(**slot));
    if(*slot) **slot=*out;
}
#endif
static void *worker(void *unused) {
    (void)unused;
#ifdef KUI_SD_RUNTIME
    struct kui_vmu_backup_index backup_index={0};
    struct vmu_collection_pages collection_pages={0};
    kui_games_storage_hold(true);
#endif
    for(;;) {
        mutex_lock(&lock);
        unsigned action = pending;
        pending = 0;
#ifdef KUI_SD_RUNTIME
        if(!action && screenshot_frame_pending) {
            action=108u;busy=true;cancel_requested=false;ui_hz_busy=2;
        }
        worker_active_action=action;
        bool clear_games_cache=games_cache_clear_pending;
        games_cache_clear_pending=false;
        bool clear_collection=vmu_collection_clear_pending || cancel_requested;
        vmu_collection_clear_pending=false;
        bool inspection_passed=false,inspection_read=false;
        /* An automatic history job uses the same sole worker and busy/cancel
         * contract as foreground jobs. Off never triggers a card lookup. */
        if(!action && vmu_history_resume_needed && startup_finished && !splash_active &&
           !busy && !pending && !cancel_requested && vmu_emulation_generation &&
           vmu_emulation_ok && vmu_emulation_enabled && !boot_ready && !probe_launch_ready &&
           !video_preview && !sci_video_quiet.requested && !salvage_session.parked) {
            action=117u;worker_active_action=action;busy=true;ui_hz_busy=2;
            vmu_history_resume_needed=false;
        }
#endif
        mutex_unlock(&lock);
#ifdef KUI_SD_RUNTIME
#if KUI_SCI2_STORAGE_GUI
        struct kui_sci_audit prior;
        kui_sci_audit_copy(&prior);
#endif
        salvage_session_observe_errors();
        bool ordinary_continue=action==47 && !salvage_defer_pending && !salvage_trial_pending && !salvage_read_trial_pending &&
            !salvage_speed_probe_pending && salvage_diagnostic_pending==KUI_SALVAGE_DIAGNOSTIC_NONE;
        if(!kui_salvage_session_policy_action(action,ordinary_continue))salvage_session_forget();
        /* A restore preview (32) and an image listing (84) open the card for
         * reading only, so the sorted backups list stays right. Any other
         * job may change the backups: they are read again. */
        if(action && action!=31 && action!=32 && action!=84 && backup_index.rows)
            kui_vmu_backup_index_clear(&backup_index);
        bool release_failed=action && !games_session_action(action) && !kui_games_storage_release();
#if KUI_SCI2_STORAGE_GUI
        if(release_failed && action==KUI_SCI2_CHECK_JOB) kui_sci2_halt("Browser storage release failed");
#endif
        if(clear_collection || (!action && vmu_collection_blocked())) vmu_collection_forget(&collection_pages);
        /* The worker exclusively owns cached discovery and artwork. */
        games_storage_observe();
        if(clear_games_cache) games_cache_invalidate();
#endif
        if(!action) {
#ifdef KUI_SD_RUNTIME
            if(vmu_tools_idle_work()) {thd_sleep(1);continue;}
            /* This read-only hint never makes the UI busy. A newly queued
             * foreground job cancels it, then runs on this same worker after
             * the lookup has released its filesystem; no storage concurrency. */
            if(!salvage_session.parked && vmu_game_info_idle_work()) {thd_sleep(1);continue;}
            /* Only this worker touches the drive. A queued foreground action
             * always wins over the optional insertion title read. */
            mutex_lock(&lock);
            bool idle=!busy && !video_preview;
            bool reset=drive_reset_required;
            mutex_unlock(&lock);
            if(idle && kui_cd_audio_owns_drive()) {
                kui_disc_idle_cancel(&disc_idle);
                static uint64_t next_cd_poll;
                uint64_t now=timer_ms_gettime64();
                if(now>=next_cd_poll) {
                    kui_cd_audio_poll(NULL,kui_log);publish_cd_audio();next_cd_poll=now+1000;
                    /* A completed track releases ownership but need not stop
                     * the spindle. Cleanup is exclusive on this same worker. */
                    if(!kui_cd_audio_owns_drive()) (void)kui_disc_stop();
                }
            }
            if(idle && !reset && !kui_cd_audio_owns_drive()) {
                const struct kui_disc_identity_ops *ops=kui_disc_identity_console_ops();
                enum kui_disc_identity_state before=disc_identity.state;
                int before_result=disc_identity.last_status_result;
                bool identify=kui_disc_identity_poll(&disc_identity,ops,timer_ms_gettime64(),true);
                if(before!=disc_identity.state || before_result!=disc_identity.last_status_result)
                    kui_log("Disc insertion: %s; BIOS result=%d status=%d type=%d",
                        kui_disc_identity_text(disc_identity.state),disc_identity.last_status_result,
                        disc_identity.last_status,disc_identity.last_disc_type);
                mutex_lock(&lock);
                /* Observed removal invalidates the presentation cache even
                 * when the next disc has the same title. Routine post-I/O
                 * parking below is not a removal and retains earned counts. */
                if(disc_identity.state==KUI_DISC_IDENTITY_OPEN || disc_identity.state==KUI_DISC_IDENTITY_EMPTY) {
                    kui_recovery_dashboard_clear(&recovery_dashboard);
                    salvage_session_forget();
                }
                disc_snapshot=disc_identity;
                if(identify && !pending && !busy && !video_preview) {
                    busy=true;cancel_requested=false;ui_hz_busy=2;action=12;
                }
                mutex_unlock(&lock);
            }
            if(!action) {
                mutex_lock(&lock);
                bool can_stop=!busy && !pending && !video_preview;
                bool no_media=disc_identity.state==KUI_DISC_IDENTITY_OPEN ||
                    disc_identity.state==KUI_DISC_IDENTITY_EMPTY;
                bool must_reset=drive_reset_required;
                mutex_unlock(&lock);
                if(kui_disc_idle_take_stop(&disc_idle,timer_ms_gettime64(),can_stop,
                   kui_cd_audio_owns_drive(),must_reset,no_media)) {
                    kui_log("Disc idle for 45 seconds; stopping spindle.");
                    if(!kui_disc_stop()) salvage_session_forget();
                }
            }
            if(!action) {
                /* Keep the just-validated job exclusive while paused. Audio
                 * keeps playing from RAM; unrelated preloads/cache writers
                 * resume after another foreground action revokes the receipt. */
                if(theme_picker_idle_work()) {thd_sleep(12);continue;}
                if(!salvage_session.parked) {
                    games_storage_idle();
                    /* The first menu song is read before the Games page's
                     * background card work. Entering Games straight from the
                     * splash otherwise queued it behind every art, layout and
                     * hover read, and the menu stayed silent. Later songs are
                     * preloaded while one plays, so they keep the old order. */
                    if(idle && music_first_song_pending()) music_idle_work();
                    if(idle && games_hover_idle_work()) {thd_sleep(1);continue;}
                    if(idle && !games_layout_idle_work() && !games_flow_idle_work() && !games_art_idle_work() && !games_selection_store(false)) {
                        music_idle_work();games_warm_idle_work();(void)games_prefetch_idle_work();
                    }
                }
                thd_sleep(16);continue;
            }
#else
            thd_sleep(16);continue;
#endif
        }
#ifdef KUI_SD_RUNTIME
        /* Other operations may alter card content, reconnect storage or hand
         * all memory to a game. Only browsing and inspection retain the cache. */
        if(action!=93) vmu_collection_forget(&collection_pages);
        if((action==23 && !music_paging_pending) || (action!=23 && action!=24))
            kui_music_player_forget_listing();
        if(games_action_invalidates(action)) games_cache_invalidate();
        if(action>=49u && action<=53u) kui_disc_idle_cancel(&disc_idle);
        if(action==1 || is_capture_action(action) || action==7 || action==49 ||
           action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY) {
            mutex_lock(&lock);kui_recovery_dashboard_clear(&recovery_dashboard);mutex_unlock(&lock);
        }
        if(action && needs_cd_handoff(action) && !kui_cd_audio_stop_for_io(kui_log)) {
            publish_cd_audio();
            mutex_lock(&lock);
            snprintf(capture_message,sizeof(capture_message),"Audio CD stop failed; no new optical operation started.");
            if(action==119) disc_cards_failure(disc_cards_pending.generation,false,
                "Audio CD stop failed; disc cards were not checked.");
            if(action==120) update_failure(update_pending.generation,false,
                "Audio CD stop failed; update storage was not opened.");
            if(action==126) {update_failure(update_restart_generation,false,
                "Audio CD stop failed; Restart K-UI did not start.");update_snapshot.restart_required=true;}
            if(is_capture_action(action)) {capture_outcome=KUI_SHELL_OUTCOME_FAILED;observing_capture=false;}
            if(action==24) {player_status.errors=1;snprintf(player_status.message,sizeof(player_status.message),"Audio CD stop failed; SD playback refused.");}
            if(action>=46 && action<=48) {salvage_status.complete=true;salvage_status.errors=1;snprintf(salvage_status.message,sizeof(salvage_status.message),"Audio CD stop failed; salvage refused.");}
            if(action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY) {scan_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(scan_status.message,sizeof(scan_status.message),"Audio CD stop failed; repair did not start.");}
            if(action==56 || action==57 || action==58 || action==104 || action==121 || action==122) probe_launch_failed=true;
            if(action==103 || action==104 || action==105) {
                probe_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(probe_status.message,sizeof(probe_status.message),"Audio CD stop failed; disc test did not start.");
                if(action==105) disc_vmu_info_failure(disc_vmu_info_request_pending,probe_status.message);
            }
            if(action==79) {
                probe_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(probe_status.message,sizeof(probe_status.message),"Audio CD stop failed; executable check did not start.");
            }
            if(action>=68 && action<=71) {
                sci_async_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(sci_async_status.message,sizeof(sci_async_status.message),"Audio CD stop failed; probe did not start.");
            }
            if(action==65) {
                storage_test_result=(struct kui_storage_test_result){0};
                storage_test_result.request=storage_test_pending;
                storage_test_result.outcome=KUI_STORAGE_TEST_FAILED;
                snprintf(storage_test_result.message,sizeof(storage_test_result.message),
                    "Audio CD stop failed; storage test did not start.");
                ++storage_test_generation;
            }
            mutex_unlock(&lock);action=0;
        } else if(action && needs_cd_handoff(action)) publish_cd_audio();
        if(action && space_table && !(action==61 && files_job_pending.op==KUI_FILES_OP_SIZES) &&
           !(action==62 && files_job_pending.op==KUI_FILES_OP_DELETE_MARKED)) space_table_set(NULL);
        if(games_action_changes_content(action) && !kui_cancelled()) {
            kui_sd_set_params(KUI_STORAGE_AUTO,true);
            /* A File Manager job elsewhere on the card leaves the saved list
             * valid, as an FTP write there does. Decided here, before the
             * job's first write; a card that cannot answer means a change. */
            bool changes=true;
            if(action==62 && kui_games_storage_open(kui_log)==KUI_GAMES_STORAGE_OK) {
                changes=files_job_changes_games(&files_job_pending,kui_games_library_watch_root_mounted());
                (void)kui_games_storage_done(true);
            }
            if(changes && !kui_games_library_invalidate(KUI_GAMES_SCAN_ROOT,kui_log))
                kui_log("Games: saved library invalidation failed; scan after editing game files.");
            (void)kui_games_storage_release();
        }
#endif
        if(kui_cancelled()
#ifdef KUI_SD_RUNTIME
           /* The card check reports a failed release even if Stop arrived first. */
           && action!=KUI_SCI2_CHECK_JOB
           && action!=27 && action!=53 && action!=44 && action!=108
           && !(action>=THEME_SCAN_WORK && action<=THEME_RESTORE_WORK)
#endif
        ) {
            kui_log("Operation stopped before starting.");
#ifdef KUI_SD_RUNTIME
            if(action==12) {
                kui_disc_identity_read(&disc_identity,kui_disc_identity_console_ops());
                mutex_lock(&lock);
                if(!drive_reset_required) disc_snapshot=disc_identity;
                mutex_unlock(&lock);
            }
            mutex_lock(&lock);
            if(action==KUI_GAMES_ART_SOURCE_READ_JOB || action==KUI_GAMES_ART_SOURCE_SAVE_JOB) {
                games_art_source_ok=false;games_art_source_ready=true;
            }
            if(action==KUI_GAMES_MEDIA_DETAILS_JOB) {
                games_report_result=KUI_MEDIA_REPORT_ERROR;games_report_ready=true;
            }
            if(action==KUI_GAMES_MEDIA_DOWNLOAD_JOB || action==KUI_GAMES_MEDIA_VIEW_JOB) {
                games_media_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(games_media_status.message,sizeof(games_media_status.message),"Stopped before starting.");
                games_media_notice_ready=action!=KUI_GAMES_MEDIA_DOWNLOAD_JOB;
            }
            if(action==126) {update_failure(update_restart_generation,true,
                "Restart K-UI stopped before starting.");update_snapshot.restart_required=true;}
            if(action==111u) {
                memset(&vmu_history_result,0,sizeof(vmu_history_result));
                snprintf(vmu_history_result.notice,sizeof(vmu_history_result.notice),"Stopped; current save card retained.");
                vmu_history_result_request=vmu_history_pending;vmu_history_result_id=vmu_history_request_pending;
                ++vmu_history_result_generation;
            }
            if(action==112u || action==113u || action==115u) {
                games_edit_result=games_edit_pending;games_edit_result_ok=false;
                games_edit_result_request=games_edit_request_pending;
                snprintf(games_edit_result_path,sizeof(games_edit_result_path),"%s",games_edit_path_pending);
                snprintf(games_edit_result_notice,sizeof(games_edit_result_notice),"Stopped; previous choices retained.");
                ++games_edit_result_generation;
            }
            if(is_capture_action(action)) {capture_outcome = KUI_SHELL_OUTCOME_STOPPED;observing_capture=false;}
            if(action == 10 || action == 11) {
                destination_result = 3;
                snprintf(destination_note, sizeof(destination_note), "Folder operation stopped.");
                ++destination_generation;
            }
            if(action==13 || action==14) {
                system_ok=false;++system_generation;
                system_feedback=action==14?KUI_SYSTEM_SAVE_FAILED:KUI_SYSTEM_LOAD_FAILED;
                snprintf(system_note,sizeof(system_note),"%s",action==14?"Save stopped before writing.":"Settings load stopped.");
            }
            if((action>=16 && action<=20) || action==23 || action==24) {
                struct kui_app_status stopped={.stopped=true};
                snprintf(stopped.message,sizeof(stopped.message),"Operation stopped before starting.");
                if(action==19) memory_test_status=stopped;
                else if(action==20) network_test_status=stopped;
                else if(action==23 || action==24) player_status=stopped;
                else vmu_snapshot.status=stopped;
            }
            if(action>=30 && action<=33) {
                struct kui_app_status stopped={.stopped=true};
                snprintf(stopped.message,sizeof(stopped.message),"Operation stopped before starting.");
                if(action==KUI_WORK_SCAN) scan_status=stopped;
                else if(action==31) {
                    memset(&vmu_backups,0,sizeof(vmu_backups));vmu_backups.page=vmu_backup_page_pending;
                    vmu_backups.status=stopped;vmu_backups_result=vmu_backups_request;++vmu_backups_generation;
                }
                else {vmu_snapshot.status=stopped;vmu_snapshot.restore_ready=false;++vmu_restore_generation;}
            }
            if(action==KUI_WORK_RESUME_COPY || action==KUI_WORK_REREAD || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY) {
                scan_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(scan_status.message,sizeof(scan_status.message),"Operation stopped before starting.");
            }
            if(action>=46 && action<=48) {
                salvage_session_forget();
                salvage_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(salvage_status.message,sizeof(salvage_status.message),"Salvage stopped before starting.");
            }
            if(action>=49 && action<=52) {
                snprintf(cd_audio_snapshot.message,sizeof(cd_audio_snapshot.message),"Audio CD operation stopped before starting.");
                ++cd_audio_generation;
            }
            if(action==54 || action==109 || action==114) {
                memset(&games_listing,0,sizeof(games_listing));
                games_listing.view=games_view_pending<KUI_GAMES_VIEW_COUNT?games_view_pending:KUI_GAMES_VIEW_SAVED;
                games_listing.filter=games_filter_pending;games_listing.query=games_query_pending;
                snprintf(games_listing.root,sizeof(games_listing.root),"%.*s",
                    (int)sizeof(games_listing.root)-1,games_path_pending);
                snprintf(games_listing.group,sizeof(games_listing.group),"%s",games_group_pending);
                snprintf(games_listing.message,sizeof(games_listing.message),"Games browse stopped before starting");
                games_listing.activity_notice=true;
                games_result_offset=games_offset_pending;
                games_result_restore=(action==54 || action==109 || action==114) && games_seek_request;games_result_selected=0;
                games_result_epoch=games_epoch_pending;games_result_view=games_view_pending;++games_listing_generation;
            }
            if(action==60 || action==62) {
                memset(&files_listing_result,0,sizeof(files_listing_result));
                memcpy(files_listing_result.path,files_request_pending.path,sizeof(files_listing_result.path));
                files_listing_result.folders_only=files_request_pending.folders_only;
                snprintf(files_listing_result.message,sizeof(files_listing_result.message),
                    "Stopped before listing; press R to list this folder again.");
                ++files_listing_generation;
            }
            if(action==61) {
                memset(&files_preview_result,0,sizeof(files_preview_result));
                files_preview_result.job=files_job_pending;
                files_preview_result.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(files_preview_result.status.message,sizeof(files_preview_result.status.message),"Check stopped before starting");
                ++files_preview_generation;
            }
            if(action==62) {
                files_result=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(files_result.message,sizeof(files_result.message),"Stopped before starting; nothing changed.");
                ++files_result_generation;
            }
            if(action==64) {
                ftp_status.state=KUI_FTP_STOPPED;
                snprintf(ftp_status.message,sizeof(ftp_status.message),"Stopped before starting");
            }
            companion_stopped_locked(action);
            if((action>=72 && action<=75) || action==77 || action==78) {
                memset(wifi_request_pending.password,0,sizeof(wifi_request_pending.password));
                wifi_view.working=false;
                wifi_view.firmware_updating=false;
                wifi_view.firmware_ready=false;
                wifi_view.firmware_committing=false;
                snprintf(wifi_view.message,sizeof(wifi_view.message),"Stopped before starting");
                ++wifi_generation;
            }
            if(action==63) {
                memset(&files_picture_result,0,sizeof(files_picture_result));
                memcpy(files_picture_result.path,files_picture_pending,sizeof(files_picture_result.path));
                files_picture_result.format="";
                snprintf(files_picture_result.message,sizeof(files_picture_result.message),"Picture stopped before loading");
                ++files_picture_generation;
            }
            if(action==24 && files_music) files_song_result(&player_status);
            if(action==55) {
                memset(&games_detail,0,sizeof(games_detail));games_detail.stopped=true;
                strcpy(games_detail.path,games_path_pending);
                snprintf(games_detail.message,sizeof(games_detail.message),"Games inspection stopped before starting");
                kui_game_launch_settings_default(&games_detail_launch_settings);
                games_detail_launch_loaded=games_detail_launch_found=false;
                ++games_detail_generation;
            }
            if(action==79) {
                probe_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(probe_status.message,sizeof(probe_status.message),"Executable check stopped before starting.");
            }
            if(action==103 || action==105) {
                probe_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(probe_status.message,sizeof(probe_status.message),"Physical-disc check stopped before starting.");
                if(action==105) disc_vmu_info_failure(disc_vmu_info_request_pending,probe_status.message);
            }
            if(action==76) {
                memcpy(games_launch_result_path,games_launch_path_pending,sizeof(games_launch_result_path));
                games_launch_saved=false;++games_launch_result_generation;
            }
            if(action==102 && vmu_game_default_current()) {
                memset(&vmu_game_info_snapshot,0,sizeof(vmu_game_info_snapshot));
                memcpy(vmu_game_info_snapshot.product,vmu_game_default_pending.product,12u);
                snprintf(vmu_game_info_snapshot.label,sizeof(vmu_game_info_snapshot.label),"Unavailable");
                snprintf(vmu_game_info_snapshot.notice,sizeof(vmu_game_info_snapshot.notice),"Card preference operation stopped; reopen game options.");
                vmu_game_info_request_result=vmu_game_default_generation;++vmu_game_info_generation;
            }
            if(action==56 || action==57 || action==58 || action==104 || action==121 || action==122) {
                probe_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(probe_status.message,sizeof(probe_status.message),"%s",action==104?
                    "Direct disc boot stopped before starting.":"Games handoff stopped before starting.");
                probe_launch_failed=true;
            }
            if((action>=41 && action<=43) || action==87 || action==88) {
                maintenance_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(maintenance_status.message,sizeof(maintenance_status.message),"System operation stopped before starting.");
            }
            if(action==83 || action==118) {
                vmu_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_snapshot.status.message,sizeof(vmu_snapshot.status.message),"VMU image backup stopped before starting.");
                ++vmu_generation;
            }
            if(action>=84 && action<=86) {
                vmu_image_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_image_snapshot.status.message,sizeof(vmu_image_snapshot.status.message),"Image operation stopped before starting.");
                ++vmu_image_generation;
            }
            if(action==123 || action==124) {
                vmu_virtual_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_virtual_status.message,sizeof(vmu_virtual_status.message),"Delete stopped before starting; no files changed.");
                vmu_virtual_ready=false;vmu_virtual_committed=action==124;
                vmu_virtual_result_generation=vmu_virtual_request_generation;++vmu_virtual_generation;
                vmu_virtual_preview.ready=false;
                vmu_virtual_preview_storage_valid=false;
            }
            if(action==125) {
                vmu_card_result=vmu_card_pending;vmu_card_result.readable=false;
                snprintf(vmu_card_result.games,sizeof(vmu_card_result.games),"Card check stopped. Return and reopen this card.");
                vmu_card_result_generation=vmu_card_request_generation;++vmu_card_generation;
            }
            if(action==89 || action==90) {
                vmu_bulk_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_bulk_snapshot.status.message,sizeof(vmu_bulk_snapshot.status.message),"Copy-all stopped before starting; no VMU writes.");
                vmu_bulk_snapshot.copy_ready=false;
                vmu_bulk_source_result=vmu_slot_pending;vmu_bulk_destination_result=vmu_copy_slot_pending;
                vmu_bulk_commit_result=action==90;++vmu_bulk_generation;
            }
            if(action==91 || action==92) {
                vmu_import_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_import_snapshot.status.message,sizeof(vmu_import_snapshot.status.message),"Save import stopped before starting.");
                vmu_import_snapshot.import_ready=false;
                memcpy(vmu_import_path_result,vmu_import_path_pending,sizeof(vmu_import_path_result));
                vmu_import_request_result=vmu_import_request_pending;vmu_import_commit_result=action==92;
                ++vmu_import_generation;
            }
            if(action==93 || action==101) {
                memset(&vmu_collection_snapshot,0,sizeof(vmu_collection_snapshot));
                vmu_collection_snapshot.page=vmu_collection_page_pending;
                vmu_collection_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_collection_snapshot.status.message,sizeof(vmu_collection_snapshot.status.message),
                    "Virtual VMU operation stopped before starting.");
                vmu_collection_request_result=vmu_collection_request_pending;++vmu_collection_generation;
            }
            if(action==94 || action==95) {
                memset(&vmu_collection_copy_snapshot,0,sizeof(vmu_collection_copy_snapshot));
                vmu_collection_copy_snapshot.slot=vmu_slot_pending;vmu_collection_copy_snapshot.page=vmu_page_pending;
                vmu_collection_copy_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_collection_copy_snapshot.status.message,sizeof(vmu_collection_copy_snapshot.status.message),
                    "Virtual card copy stopped before starting.");
                vmu_collection_copy_source_result=vmu_slot_pending;vmu_collection_copy_page_result=vmu_page_pending;
                vmu_collection_copy_selected_result=vmu_selected_pending;
                vmu_collection_copy_all_result=vmu_collection_copy_all_pending;
                vmu_collection_copy_request_result=vmu_collection_copy_request_pending;
                vmu_collection_copy_commit_result=action==95;++vmu_collection_copy_generation;
            }
            if(action==45) {
                network_test_status=(struct kui_app_status){.stopped=true};
                snprintf(network_test_status.message,sizeof(network_test_status.message),"Connection test stopped before starting.");
            }
            if(action==98) {
                vmu_wizard_snapshot.generation=vmu_wizard_pending.generation;
                if(vmu_wizard_pending.op==KUI_VMU_WIZARD_USE_CARD) {
                    vmu_wizard_snapshot.view_only=vmu_wizard_pending.view_only;
                    vmu_wizard_snapshot.existing_card=true;
                    vmu_wizard_snapshot.stage=KUI_VMU_WIZARD_GAMES_STAGE;
                    vmu_wizard_snapshot.count=vmu_wizard_snapshot.total=0;
                }
                vmu_wizard_snapshot.status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(vmu_wizard_snapshot.status.message,sizeof(vmu_wizard_snapshot.status.message),
                    "Import wizard stopped before starting.");
                ++vmu_wizard_generation;
            }
            if(action==119) disc_cards_failure(disc_cards_pending.generation,true,
                "Disc card operation stopped before starting.");
            if(action==120) update_failure(update_pending.generation,true,
                "Update operation stopped before starting.");
            if(action==106 || action==107) {
                disc_region_result=disc_region_request;disc_region_ok=false;
                snprintf(disc_region_note,sizeof(disc_region_note),"Preference operation stopped; X Reload to retry.");
                ++disc_region_generation;
            }
            if(action==99 || action==100 || action==106) {
                vmu_emulation_result=vmu_emulation_request;
                vmu_emulation_ok=false;vmu_emulation_stopped=true;
                snprintf(vmu_emulation_note,sizeof(vmu_emulation_note),"VMU setting operation stopped before starting.");
                ++vmu_emulation_generation;
            }
            if(action>=37 && action<=40) {
                vmu_snapshot.status=(struct kui_app_status){.stopped=true};
                snprintf(vmu_snapshot.status.message,sizeof(vmu_snapshot.status.message),"VMU operation stopped before starting.");
                vmu_snapshot.delete_ready=vmu_snapshot.copy_ready=false;
                if(action<=38) ++vmu_delete_generation;else ++vmu_copy_generation;
            }
            if(action==34 || action==35) {
                clock_valid=false;++clock_generation;
                snprintf(clock_note,sizeof(clock_note),"Clock operation stopped before starting.");
            }
            if(action>=68 && action<=71) {
                sci_async_status=(struct kui_app_status){.complete=true,.stopped=true};
                snprintf(sci_async_status.message,sizeof(sci_async_status.message),"Stopped before starting.");
            }
            if(action==65) {
                storage_test_result=(struct kui_storage_test_result){0};
                storage_test_result.request=storage_test_pending;
                storage_test_result.outcome=KUI_STORAGE_TEST_STOPPED;
                snprintf(storage_test_result.message,sizeof(storage_test_result.message),"Stopped before starting.");
                ++storage_test_generation;
            }
            if(action == 8 || action == 9)
                snprintf(settings_note, sizeof(settings_note), "Settings operation stopped before starting.");
            mutex_unlock(&lock);
#endif
        }
        else {
            if(action == 1) kui_disc_probe();
#if !KUI_BOOT_READONLY
            if(action == 2) {
#ifdef KUI_SD_RUNTIME
                struct kui_storage_session card={0};
                const char *problem=kui_storage_session_open(&card,true);
                if(!problem) {
                    kui_storage_probe(kui_log,kui_cancelled);
                    problem=kui_storage_session_close(&card);
                }
                if(problem) kui_log("Storage probe failed: %s",problem);
#else
                if(kui_sd_connect()) {
                    kui_storage_probe(kui_log,kui_cancelled);
                    kui_sd_disconnect();
                }
#endif
            }
            if(action == 3) save_report("manual","see operation log",false);
#if KUI_MEASURE_PROGRAM
            if(action==KUI_MEASURE_ACTION) measure_operation();
#endif
#ifdef KUI_SD_RUNTIME
            if(action==108u)screenshot_operation();
#endif
            if(action == 7) {
#ifdef KUI_SD_RUNTIME
                kui_memory_log("bench start");
#endif
                enum kui_bench_result result=kui_bench_start();
                kui_ui_set_hz(KUI_OPT_UI_FULL);   /* the cap is for the measurement, not the report save */
#ifdef KUI_SD_RUNTIME
                kui_memory_log("bench end");
#endif
                const char *outcome=result==KUI_BENCH_COMPLETE?"complete":result==KUI_BENCH_STOPPED?"stopped":"failed";
                kui_log("Bench result: %s",outcome);
#if KUI_SCI2_BOOT
                if(result!=KUI_BENCH_COMPLETE || kui_cancelled() || kui_boot_storage_halted())
                    kui_log("No automatic report after failure or stop.");
                else {
#endif
                    kui_log("Saving diagnostic report automatically; B cancels log save.");
                    save_report("auto bench",outcome,true);
#if KUI_SCI2_BOOT
                }
#endif
            }
#endif
#ifdef KUI_SD_RUNTIME
            if(action>=65 && action<=67) storage_test_operation(action);
#if KUI_SCI2_STORAGE_GUI
            if(action==KUI_SCI2_CHECK_JOB) sci2_check_operation();
#endif
#if !KUI_SCI2_SPECIAL_GUI
            if(action>=68 && action<=71) sci_async_operation(action-68u);
#endif
            if(action == 8 || action == 9) {
                settings_operation(action == 9,false);
                if(!system_loaded) system_operation(false);
            }
            if(action==12) {
                kui_disc_identity_read(&disc_identity,kui_disc_identity_console_ops());
                mutex_lock(&lock);
                if(!drive_reset_required) disc_snapshot=disc_identity;
                mutex_unlock(&lock);
                if(disc_identity.state==KUI_DISC_IDENTITY_READY)
                    kui_log("Inserted disc: %s",disc_identity.title);
                inspection_passed=inspection_read=disc_identity.state==KUI_DISC_IDENTITY_READY;
            }
            if(action==13 || action==14) system_operation(action==14);
            if(action==21) {
                static const unsigned levels[]={15,30,50,75,100};
                struct kui_music_status live;kui_music_status_copy(&live);
                mutex_lock(&lock);
                struct kui_system_settings next=system_current;
                unsigned level=live.enabled?live.volume:0;
                unsigned wanted=0;
                for(unsigned i=0;i<sizeof(levels)/sizeof(levels[0]);i++)
                    if(levels[i]>level) {wanted=levels[i];break;}
                next.music_enabled=wanted!=0;
                if(wanted) next.music_volume=wanted;
                /* A volume/off command remains effective even if SD is full
                 * or unavailable. Persistence is a separate best-effort step. */
                mutex_unlock(&lock);
                configure_music(next,false,true);
                system_transfer(true,&next);
            }
            if(action==23) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_music_player_page page;
                bool ok=kui_music_player_list(music_path_pending,music_offset_pending,&page,kui_log,kui_cancelled);
                mutex_lock(&lock);
                music_listing=page;++music_listing_generation;
                snprintf(player_status.message,sizeof(player_status.message),"%s",page.message);
                player_status.complete=true;player_status.passed=ok;player_status.errors=ok?0u:1u;
                mutex_unlock(&lock);
            }
            if(action==24) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_app_status result;
                active_app=24;
                kui_music_player_run(music_path_pending,system_current.music_volume,&result,
                    kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);
                player_status=result;
                if(files_music) files_song_result(&result);
                if(result.passed) {
                    /* The player owns this session. Only an explicit settings
                     * change or Home volume command changes saved preferences. */
                    music_requested=-1;++music_request_generation;music_cache_attempted=0;
                }
                mutex_unlock(&lock);
                if(result.passed) music_folder_begin();
                publish_music();
            }
            if(action==54 || action==109 || action==114) {
                uint64_t list_started=timer_ms_gettime64();
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                bool scanned=true;
                bool favorite_saved=action!=109 || kui_games_library_favorite_toggle(games_path_pending,
                    games_favorite_group_pending,games_favorite_path_pending,kui_log);
                if(action==109)games_prefetch_reset();
                const char *scan_problem=NULL;
                if(action==54 && games_refresh_pending) {
                    games_prefetch_reset();
#if KUI_SCI2_NETWORK_GUI
                    scanned=!kui_cancelled() && kui_games_scan_begin(kui_log);
#endif
                    if(scanned)scanned=kui_games_library_refresh(games_path_pending,kui_log,kui_cancelled);
#if KUI_SCI2_NETWORK_GUI
                    scan_problem=kui_games_scan_end();
#endif
                }
                bool stopped_scan=action==54 && games_refresh_pending && !scanned && kui_cancelled();
                unsigned offset=games_offset_pending,selected=0;
                bool restore=games_seek_request || action==114;
                kui_cancel_fn list_cancel=stopped_scan && kui_games_library_ready(games_path_pending)?NULL:kui_cancelled;
                struct kui_games_page page={0};
                bool ok=!scan_problem && (restore?games_seek_rows(action==114,action==54 && !games_refresh_pending?0u:games_jump_from_pending,
                        &offset,&selected,&page,list_cancel):
                    kui_games_library_rows_query(games_path_pending,games_group_pending,offset,games_view_pending,
                        &games_query_pending,&page,kui_log,list_cancel));
                if(!scan_problem && !ok && games_group_pending[0] && !kui_cancelled()) {
                    offset=selected=0;restore=true;
                    ok=kui_games_library_rows_query(games_path_pending,"",0,games_view_pending,
                        &games_query_pending,&page,kui_log,kui_cancelled);
                }
                if(!scan_problem && !ok && restore && !kui_cancelled() && strcmp(games_path_pending,"/Games")) {
                    offset=selected=0;
                    ok=kui_games_library_rows_query("/Games","",0,games_view_pending,
                        &games_query_pending,&page,kui_log,kui_cancelled);
                }
                if(action==54 && games_refresh_pending && ok) {page.activity_notice=true;snprintf(page.message,sizeof(page.message),"%s",
                    scanned?"Game library updated.":stopped_scan?"Library refresh stopped.":
                    "Library refresh incomplete. Check storage.");}
                if(action==109 && ok) {
                    page.activity_notice=true;
                    snprintf(page.message,sizeof(page.message),"%s",favorite_saved?
                        "Favorite updated.":"Favorite not saved; previous favorites retained.");
                }
                if(!ok) {
                    bool stopped=kui_cancelled();
                    games_failed_rows(&page,games_view_pending,stopped);
                    if(scan_problem) {
                        /* No rows query ran on a refused card handoff.
                         * Return a matching empty reply to clear Loading. */
                        page.filter=games_filter_pending;page.query=games_query_pending;
                        snprintf(page.root,sizeof(page.root),"%.*s",(int)sizeof(page.root)-1,games_path_pending);
                        snprintf(page.message,sizeof(page.message),"%s",scan_problem);
                    }
                    if(scan_problem || !stopped)games_cache_invalidate();
                }
                kui_log("Games list: %lu ms, %u/%u rows%s %.38s",
                    (unsigned long)(timer_ms_gettime64()-list_started),page.count,page.total,
                    ok?"":" (failed/stopped)",page.root[0]?page.root:games_path_pending);
                mutex_lock(&lock);games_listing=page;games_result_offset=offset;
                games_result_restore=restore;games_result_selected=selected;
                games_result_epoch=games_epoch_pending;games_result_view=games_view_pending;
                ++games_listing_generation;mutex_unlock(&lock);
            }
            if(action==KUI_GAMES_ART_SOURCE_READ_JOB || action==KUI_GAMES_ART_SOURCE_SAVE_JOB) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                enum kui_games_art_preference source=games_art_source_pending;
                bool saving=action==KUI_GAMES_ART_SOURCE_SAVE_JOB;
                bool ok=saving?kui_games_art_preference_save(source,kui_log):kui_games_art_preference_get(&source,kui_log);
                if(ok && saving)games_artwork_display_reset();
                mutex_lock(&lock);
                if(ok)games_art_source_active=source;
                games_art_source_ok=ok;games_art_source_ready=true;
                mutex_unlock(&lock);
            }
            if(action==KUI_GAMES_MEDIA_DOWNLOAD_JOB) {
                struct kui_app_status result;
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                /* Give clip conversion the cover cache's heap too. Covers are
                 * read again after the scan in any case. */
                kui_games_covers_content_clear();
                bool readable=kui_games_media_run(&games_media_pending,&result,kui_log,kui_cancelled,games_media_progress);
                /* Media files live outside the game images. Keep the saved
                 * catalogue and favorites in RAM after a successful scan. */
                if(result.passed) games_artwork_changed();
                else games_cache_invalidate();
                mutex_lock(&lock);
                games_media_status=result;
                games_media_readable=readable;
                games_media_saved=kui_media_report_saved();
                mutex_unlock(&lock);
            }
            if(action==KUI_GAMES_MEDIA_DETAILS_JOB) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                enum kui_media_report_result result=kui_media_report_read_page(games_report_cursor,&games_report_page,kui_log);
                mutex_lock(&lock);
                games_report_result=result;games_report_ready=true;
                mutex_unlock(&lock);
            }
            if(action==KUI_GAMES_MEDIA_VIEW_JOB) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                games_media_queue_viewer();
            }
            if(action==60) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_files_page page;
                kui_files_list(&files_request_pending,&page,kui_log,kui_cancelled);
                mutex_lock(&lock);files_listing_result=page;++files_listing_generation;mutex_unlock(&lock);
            }
            if(action==61 && files_job_pending.op==KUI_FILES_OP_SIZES) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_files_preview preview={.job=files_job_pending};
                struct kui_files_sizes *table=calloc(1,sizeof(*table));
                if(table) preview.ready=kui_files_sizes(files_job_pending.source,table,&preview.status,kui_log,kui_cancelled,files_progress);
                else {
                    preview.status=(struct kui_app_status){.complete=true,.errors=1};
                    snprintf(preview.status.message,sizeof(preview.status.message),"Insufficient memory");
                }
                if(!preview.ready) {free(table);table=NULL;}
                space_table_set(table);
                mutex_lock(&lock);files_preview_result=preview;++files_preview_generation;mutex_unlock(&lock);
            } else if(action==61) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_files_preview preview;
                const char *problem=files_game_problem();
                if(problem) {
                    memset(&preview,0,sizeof(preview));
                    preview.job=files_job_pending;preview.status.complete=true;
                    snprintf(preview.status.message,sizeof(preview.status.message),"%s",problem);
                } else kui_files_preview(&files_job_pending,&preview,kui_log,kui_cancelled,files_progress);
                mutex_lock(&lock);files_preview_result=preview;++files_preview_generation;mutex_unlock(&lock);
            }
            if(action==62) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_app_status status;
                const char *game_problem;
                if(files_job_pending.op==KUI_FILES_OP_DELETE_MARKED) {
                    uint32_t gone[2]={0};
                    if(space_table && space_generation==space_generation_pending &&
                       !strcmp(space_table->path,files_job_pending.source))
                        kui_files_sizes_delete(space_table,space_marks_pending,gone,&status,kui_log,kui_cancelled,files_progress);
                    else {
                        status=(struct kui_app_status){.complete=true,.errors=1};
                        snprintf(status.message,sizeof(status.message),"The item or card changed. Review it again.");
                    }
                    mutex_lock(&lock);
                    if(space_table) kui_files_sizes_drop(space_table,gone);
                    ++space_generation;
                    mutex_unlock(&lock);
                } else if((game_problem=files_game_problem())) {
                    /* A card that did not answer has not shown a change. */
                    status=(struct kui_app_status){.complete=true,.errors=1};
                    snprintf(status.message,sizeof(status.message),"%s",game_problem==files_game_unread?game_problem:
                        "The item or card changed. Review it again.");
                } else kui_files_commit(&files_job_pending,&files_totals_pending,&status,kui_log,kui_cancelled,files_progress);
                /* The folder is listed again even after Stop, which ended the run itself. */
                struct kui_files_page page;
                kui_files_list(&files_request_pending,&page,kui_log,NULL);
                mutex_lock(&lock);
                /* The table's free space was read before this job took items
                 * away; the listing above read it again, or it is unknown. */
                if(files_job_pending.op==KUI_FILES_OP_DELETE_MARKED && space_table) {
                    space_table->free_known=page.ok && page.free_known;
                    space_table->free_bytes=page.free_bytes;space_table->total_bytes=page.total_bytes;
                }
                files_result=status;++files_result_generation;
                files_listing_result=page;++files_listing_generation;
                mutex_unlock(&lock);
            }
            if(action==63) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_files_picture picture;
                kui_files_picture(files_picture_pending,files_picture_pixels,&picture,kui_log,kui_cancelled);
                mutex_lock(&lock);files_picture_result=picture;++files_picture_generation;mutex_unlock(&lock);
            }
            if(action==64) {
                /* An expansion-port adapter can share the boot-selected SCI card. */
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_ftp_options options={0};
                options.seed=(uint32_t)timer_us_gettime64();
                options.games_watch_root=kui_games_library_watch_root_mounted;
                options.invalidate_games=kui_games_library_invalidate_mounted;
                const struct kui_net_ports ports={.w5500=kui_w5500_console_port(),
                    .wifi=kui_wifi_console_port(),.bba=kui_bba_console_port()};
                struct kui_ftp_status result;
                /* KOS's SD writes wait out the card's busy time after each
                 * write by polling it at the scheduler's ticks, 10 ms apart
                 * at KOS's 100 Hz; at 1000 Hz that wait is a millisecond at
                 * most. Only while the FTP server runs. */
                unsigned hz=thd_get_hz();
                thd_set_hz(1000);
                kui_ftp_run(&ports,&options,&result,kui_log,kui_cancelled,ftp_publish);
                thd_set_hz(hz);
                mutex_lock(&lock);ftp_status=result;ftp_seen=true;mutex_unlock(&lock);
            }
            if(action==110) {
                /* Identical adapter/storage ownership to FTP: the SCI port
                 * reservation is enforced by the existing console backend. */
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                const struct kui_net_ports ports={.w5500=kui_w5500_console_port(),
                    .wifi=kui_wifi_console_port(),.bba=kui_bba_console_port()};
                struct kui_browser_status result;
                kui_browser_run(&ports,&browser_options_pending,&result,kui_log,kui_cancelled,browser_publish);
                browser_publish(&result);
            }
            if(action==116)problem_report_operation();
            if(action==111)vmu_history_operation();
            if(action>=112u && action<=113u) {games_prefetch_reset();games_edit_operation(action);}
            if(action==115u) {games_prefetch_reset();games_edit_operation(action);}
            if(action==117u)vmu_history_previous_session();
            if(action>=72 && action<=75) {
                /* The card is not used: the Wi-Fi board has the SCI port. */
                struct kui_wifi_view view;
                kui_wifi_run(kui_wifi_console_port(),&wifi_request_pending,&view,kui_log,kui_cancelled,wifi_publish);
                mutex_lock(&lock);
                memset(wifi_request_pending.password,0,sizeof(wifi_request_pending.password));
                mutex_unlock(&lock);
            }
            if(action==77 || action==78) {
                /* Use the boot-selected card, normally SCIF with this SCI
                 * adapter, and keep all storage/link I/O on this worker. */
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_wifi_view view;
                kui_wifi_update_run(kui_wifi_console_port(),&wifi_request_pending,&view,
                    kui_log,kui_cancelled,wifi_publish);
                mutex_lock(&lock);
                memset(&wifi_request_pending.firmware,0,sizeof(wifi_request_pending.firmware));
                mutex_unlock(&lock);
            }
            if(action==55) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_games_detail detail;
                struct kui_game_launch_settings value;
                bool found=false;
                bool loaded=game_launch_settings_load(games_path_pending,&value,&found);
                if(games_codec_override_pending) {
                    value.codec=games_codec_pending;
                    /* Preserve every other saved setting. A failed read cannot
                     * safely overwrite the collection; this choice remains temporary. */
                    bool saved=loaded && game_launch_settings_write(games_path_pending,&value);
                    game_launch_settings_publish_save(games_path_pending,saved);
                    loaded=true;found=true;
                }
                kui_games_inspect_cover_codec(games_path_pending,(enum kui_zso_codec)value.codec,
                    &detail,games_detail_cover,kui_log,kui_cancelled);
                mutex_lock(&lock);
                games_detail=detail;games_detail_launch_settings=value;
                games_detail_launch_loaded=loaded;games_detail_launch_found=found;
                ++games_detail_generation;
                mutex_unlock(&lock);
            }
            if(action==76) game_launch_settings_save();
            if(action==79) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                bool ok=kui_games_retail_check_launch_card(games_path_pending,games_reader_pending,
                    &games_patches_pending,&games_vmu_selection_pending,kui_log,kui_cancelled);
                bool stopped=kui_cancelled();if(stopped)ok=false;
                struct kui_app_status checked={.complete=true,.passed=ok,.stopped=stopped};
                checked.errors=!ok && !checked.stopped?1u:0u;
                snprintf(checked.message,sizeof(checked.message),"%s",ok?
                    "Executable preparation passed. The game was not started.":checked.stopped?
                    "Executable check stopped. The game was not started.":
                    "Executable check failed. See Diagnostics for the exact reason.");
                mutex_lock(&lock);probe_status=checked;mutex_unlock(&lock);
            }
            if(action==105) {
                struct kui_app_status result;struct kui_vmu_game_info info;
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_disc_launcher_vmu_info(&info,&result,kui_log,kui_cancelled,disc_launch_progress);
                inspection_passed=result.complete && result.passed && !result.stopped;
                inspection_read=inspection_passed && info.enabled;
                disc_launch_progress(&result);
                mutex_lock(&lock);disc_vmu_info_snapshot=info;
                disc_vmu_info_request_result=disc_vmu_info_request_pending;++disc_vmu_info_generation;
                mutex_unlock(&lock);
            }
            if(action==103) {
                struct kui_app_status result;
                kui_disc_launcher_check(&result,kui_log,kui_cancelled,disc_launch_progress);
                inspection_passed=inspection_read=result.complete && result.passed && !result.stopped;
                disc_launch_progress(&result);
                disc_launch_failure_report("auto GD Play check failure",&result);
            }
            if(action==56 || action==57 || action==58 || action==104 || action==121 || action==122) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_native_session_request session_request={0};
                bool session_ready=(action==58 || action==121 || action==122) && !kui_cancelled() &&
                    kui_games_library_session_request(games_activity_root_pending,games_path_pending,
                        &session_request,kui_log,kui_cancelled);
                struct kui_games_activity_entry recent_key;
                bool recent_ready=(action==58 || action==121 || action==122) && !kui_cancelled() &&
                    kui_games_library_activity_key(games_activity_root_pending,games_path_pending,&recent_key,kui_log);
                /* Resolve the disc-set identity while normal file services
                 * still own it, then release catalogue RAM before preparation. */
                if(action==58 || action==121 || action==122) {kui_games_library_clear();(void)kui_games_storage_release();}
                if(action!=104) (void)games_selection_store(true);
                else disc_launch_release_menu_memory();
                /* The menu songs play on through preparation. Only a program
                 * too large to hold whole frees them (docs/cdda-ab-r3-port.md). */
                if(action==58 || action==121 || action==122) kui_games_retail_set_memory_release(games_launch_release_menu_memory);
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                struct kui_app_status disc_result;
                /* Recover on the prepare's mounted owner, after selection
                 * writes but before launch/card allocation. The request is
                 * consumed even by CE/CDDA/standalone routes without a card
                 * boundary. No proof survives this one foreground call. */
                if((action==58 || action==121 || action==122) && vmu_history_resume_needed && vmu_emulation_generation &&
                   vmu_emulation_ok && vmu_emulation_enabled) {
                    kui_vmu_launch_history_request(true);
                } else kui_vmu_launch_history_request(false);
                bool prepared=action==121 || action==122?
                    kui_games_smash_native_prepare(action==121?KUI_SMASH_NATIVE_CHILD_PHANTASY_STAR_II:
                        KUI_SMASH_NATIVE_CHILD_SHINING_FORCE,games_path_pending,games_reader_pending,
                        &games_patches_pending,&games_vmu_selection_pending,session_ready?&session_request:NULL,
                        &probe_image,kui_log,kui_cancelled):action==104?
                    (disc_vmu_launch_pending?
                     kui_disc_launcher_prepare_vmu(&games_vmu_selection_pending,&probe_image,&disc_result,kui_log,kui_cancelled,disc_launch_progress):
                     kui_disc_launcher_prepare(&probe_image,&disc_result,kui_log,kui_cancelled,disc_launch_progress)):action==58?
                    kui_games_retail_prepare_launch_session_card(games_path_pending,games_reader_pending,&games_patches_pending,
                        &games_vmu_selection_pending,session_ready?&session_request:NULL,&probe_image,
                        kui_log,kui_cancelled):action==57?
                    kui_games_image_probe_prepare(games_path_pending,&probe_image,kui_log,kui_cancelled):
                    kui_games_probe_prepare(&probe_image,kui_log,kui_cancelled);
                kui_games_retail_set_memory_release(NULL);
                if(kui_vmu_launch_history_performed())vmu_history_resume_needed=false;
                kui_vmu_launch_history_end();
                kui_smash_launch_timing_phase(KUI_SMASH_UI_POST_PREPARE);
                if(prepared && kui_cancelled()) {
                    kui_runtime_free(&probe_image);prepared=false;
                    if(action==104) {
                        disc_result.complete=disc_result.stopped=true;
                        disc_result.passed=false;disc_result.errors=0;
                        snprintf(disc_result.message,sizeof(disc_result.message),"Direct disc boot stopped before game handoff.");
                        disc_launch_progress(&disc_result);
                    }
                }
                if(prepared) {
                    kui_smash_launch_timing_phase(KUI_SMASH_UI_ACTIVITY);
                    /* A recent item means a prepared launch. Read tests and
                     * failed preparation never enter this history. This is
                     * still the sole storage worker, before main's handoff. */
                    if(recent_ready) {
                        if(!kui_games_library_record_played(&recent_key,kui_log))
                            kui_log("Recently played could not be saved; continuing game launch");
                        (void)kui_games_storage_release();
                    }
                    /* No more filesystem work may run once main owns this
                     * image. arch_exec performs the final KOS teardown. */
                    kui_smash_launch_timing_phase(KUI_SMASH_UI_AUDIO);
                    mutex_lock(&lock);kui_menu_sound_shutdown();mutex_unlock(&lock);
                    kui_music_shutdown();publish_music();
                    kui_smash_launch_timing_finish(true,kui_log,kui_cancelled);
                    mutex_lock(&lock);probe_launch_disc=action==104;probe_launch_ready=true;mutex_unlock(&lock);
                    for(;;) {
                        thd_sleep(16);
                        mutex_lock(&lock);bool waiting=probe_launch_ready;mutex_unlock(&lock);
                        if(!waiting) break; /* main rejected the staging range */
                    }
                    /* A last-moment B or staging guard can return here. The
                     * shutdown joined the audio thread, so recreate services
                     * before making the menu usable again. */
                    restore_menu_music();
                    mutex_lock(&lock);
                    music_cache_attempted=0;
                    (void)kui_menu_sound_init();
                    kui_menu_sound_config(system_current.menu_sounds,system_current.music_volume);
                    mutex_unlock(&lock);
                    publish_music();
                    if(action==104) {
                        /* Main released the rejected payload before clearing
                         * probe_launch_ready. No successful launch returns. */
                        mutex_lock(&lock);disc_result=probe_status;mutex_unlock(&lock);
                        disc_launch_failure_report("auto GD Play handoff failure",&disc_result);
                    }
                } else {
                    kui_smash_launch_timing_finish(false,kui_log,kui_cancelled);
                    /* The timing lines above follow the launcher's reason in
                     * the log. Say it again, so that the log page this
                     * failure opens ends on it. */
                    if(action==58 || action==121 || action==122) {
                        const char *why=kui_games_retail_last_refusal();
                        if(why[0])kui_log("Retail boot: %s",why);
                    }
                    mutex_lock(&lock);probe_launch_failed=true;mutex_unlock(&lock);
                    if(action==104) disc_launch_failure_report("auto GD Play boot failure",&disc_result);
                }
            }
            if(action>=THEME_SCAN_WORK && action<=THEME_RESTORE_WORK) theme_operation(action);
            if(action==126)update_restart_operation();
            if(action==25 || action==44) {
                /* Restart must remain usable after an optical recovery failure. */
                if(action==44) {
                    kui_cd_audio_set_volume(0);
                    (void)kui_cd_audio_stop_for_io(kui_log);
                }
                /* All app I/O is finished; keep the worker parked until main's
                 * normal KOS shutdown tears down the remaining services. */
                mutex_lock(&lock);kui_menu_sound_shutdown();mutex_unlock(&lock);
                kui_music_shutdown();publish_music();
                mutex_lock(&lock);boot_ready=true;mutex_unlock(&lock);
                for(;;) thd_sleep(1000);
            }
            if(action==27) {
                system_operation(false);
                if(system_current.startup_chime && !startup_sound_cancelled())
                    kui_music_play_boot_chime(startup_sound_cancelled);
                mutex_lock(&lock);
                bool menu_sound_ok=kui_menu_sound_init();
                kui_menu_sound_config(system_current.menu_sounds,system_current.music_volume);
                splash_active=false;startup_finished=true;
                mutex_unlock(&lock);
                if(!menu_sound_ok) kui_log("Menu sounds unavailable; other audio remains usable.");
            }
            if(action>=49 && action<=53) {
                if(action==50 || action==52) {
                    mutex_lock(&lock);music_requested=-1;++music_request_generation;mutex_unlock(&lock);
                    kui_music_pause();publish_music();
                }
                /* The CD player retains its own gain across Pause/Resume.
                 * Playing a track explicitly enables sound for this session. */
                if(action==50) kui_cd_audio_set_volume(system_current.music_volume);
                kui_cd_audio_run((enum kui_cd_audio_action)(action-49),cd_track_pending,NULL,kui_log,kui_cancelled);
                struct kui_cd_audio_status result;kui_cd_audio_status_copy(&result);
                if(action==50 && result.playing) {
                    /* Publish playback only. A general settings publication would
                     * replace edits made while browsing with X in Settings. */
                    kui_music_set_config(true,system_current.music_volume);publish_music();
                }
                publish_cd_audio();
            }
            if(action==KUI_WORK_SCAN) scan_operation();
            if(action==KUI_WORK_RESUME_COPY || action==KUI_WORK_REREAD || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY)repair_operation(action==KUI_WORK_REREAD);
            if(action==31) {
                struct kui_vmu_backup_view result;
                active_app=31;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_backups_browse(&backup_index,vmu_backup_paging_pending,vmu_backup_page_pending,
                    vmu_backup_focus,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_backups=result;vmu_backups_result=vmu_backups_request;++vmu_backups_generation;mutex_unlock(&lock);
            }
            if(action==32 || action==33) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_restore_run(vmu_restore_path_pending,vmu_slot_pending,action==33,
                    &result,kui_log,kui_cancelled,app_progress);
                /* A failure can mean another card: do not page an old list. */
                if(!result.status.passed) kui_vmu_backup_index_clear(&backup_index);
                mutex_lock(&lock);vmu_snapshot=result;++vmu_restore_generation;mutex_unlock(&lock);
                if(action==33) {
                    kui_log("VMU restore result: %s",result.status.message);
                    kui_ui_set_hz(KUI_OPT_UI_FULL);
                    save_report("auto VMU restore",result.status.passed?"verified":
                        result.status.stopped?"stopped":"not verified",true);
                }
            }
            if(action==34 || action==35) clock_operation(action==35);
            if(action==36) {
                mutex_lock(&lock);music_requested=-1;++music_request_generation;mutex_unlock(&lock);
                kui_music_clear_cache();publish_music();
                mutex_lock(&lock);music_cache_attempted=0;
                snprintf(player_status.message,sizeof(player_status.message),"Playback stopped. Cache cleared.");
                mutex_unlock(&lock);
                kui_music_log_stats("clear cache");
            }
            if(action>=37 && action<=40) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                if(action<=38) kui_vmu_delete_run(vmu_slot_pending,vmu_page_pending,vmu_selected_pending,
                    action==38,&result,kui_log,kui_cancelled,app_progress);
                else if(vmu_copy_slot_pending<8)
                    kui_vmu_copy_run(vmu_slot_pending,vmu_page_pending,vmu_selected_pending,
                        vmu_copy_slot_pending,action==40,&result,kui_log,kui_cancelled,app_progress);
                else {
                    memset(&result,0,sizeof(result));result.slot=vmu_slot_pending;result.page=vmu_page_pending;
                    result.status.complete=true;result.status.errors=1;
                    snprintf(result.status.message,sizeof(result.status.message),"Choose a physical VMU or start a new virtual card check.");
                }
                if(action==38 || action==40) {
                    struct kui_app_status completed=result.status;
                    if(completed.passed) {
                        unsigned refresh=vmu_page_pending;
                        if(action==38 && refresh && !vmu_selected_pending &&
                           result.total==refresh*KUI_VMU_ROWS+1u) --refresh;
                        kui_vmu_app_run(0,vmu_slot_pending,refresh,0,&result,kui_log,NULL,NULL);
                        if(!result.status.passed)
                            snprintf(completed.message,sizeof(completed.message),
                                "Save %s. VMU refresh failed. Press B to retry.",action==38?"deleted":"copied");
                    } else {
                        memset(&result,0,sizeof(result));result.slot=vmu_slot_pending;
                    }
                    result.status=completed;
                }
                mutex_lock(&lock);vmu_snapshot=result;
                if(action==38 || action==40) {
                    ++vmu_generation;
                } else if(action==37) ++vmu_delete_generation;else ++vmu_copy_generation;
                mutex_unlock(&lock);
                if(action==38 || action==40) {
                    kui_ui_set_hz(KUI_OPT_UI_FULL);
                    save_report(action==38?"auto VMU delete":"auto VMU copy",result.status.passed?"verified":
                        result.status.stopped?"stopped":"not verified",true);
                }
            }
            if(action>=41 && action<=43) {
                struct kui_app_status result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_maintenance_run(action-41,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);maintenance_status=result;mutex_unlock(&lock);
                if(action!=41) {
                    kui_ui_set_hz(KUI_OPT_UI_FULL);
                    save_report(action==42?"auto settings flash backup":"auto visible BIOS backup",
                        result.passed?"backup verified":result.stopped?"stopped":"not verified",true);
                }
            }
            if(action==87 || action==88) {
                struct kui_app_status result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_maintenance_compare_run(maintenance_compare_path_pending,action==88,&result,
                    kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);maintenance_status=result;mutex_unlock(&lock);
            }
            if(action==83 || action==118) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_app_run(action==118?4u:3u,vmu_slot_pending,vmu_page_pending,vmu_selected_pending,
                    &result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_snapshot=result;++vmu_generation;mutex_unlock(&lock);
            }
            if(action>=84 && action<=86) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_image_run(vmu_image_path_pending,vmu_image_page_pending,vmu_image_selected_pending,
                    action-84,&result,kui_log,kui_cancelled,app_progress);
                if(!result.status.passed) kui_vmu_backup_index_clear(&backup_index);
                mutex_lock(&lock);vmu_image_snapshot=result;++vmu_image_generation;mutex_unlock(&lock);
            }
            if(action==123 || action==124) {active_app=action;vmu_virtual_delete_work(action==124);}
            if(action==125) {active_app=action;vmu_card_load_work();}
            if(action==89 || action==90) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                if(vmu_copy_slot_pending<8)
                    kui_vmu_copy_all_run(vmu_slot_pending,vmu_copy_slot_pending,action==90,
                        &result,kui_log,kui_cancelled,app_progress);
                else {
                    memset(&result,0,sizeof(result));result.slot=vmu_slot_pending;
                    result.status.complete=true;result.status.errors=1;
                    snprintf(result.status.message,sizeof(result.status.message),"Choose a physical VMU or start a new virtual card check.");
                }
                mutex_lock(&lock);vmu_bulk_snapshot=result;
                vmu_bulk_source_result=vmu_slot_pending;vmu_bulk_destination_result=vmu_copy_slot_pending;
                vmu_bulk_commit_result=action==90;++vmu_bulk_generation;mutex_unlock(&lock);
            }
            if(action==91 || action==92) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_import_run(vmu_import_path_pending,action==92,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_import_snapshot=result;
                memcpy(vmu_import_path_result,vmu_import_path_pending,sizeof(vmu_import_path_result));
                vmu_import_request_result=vmu_import_request_pending;vmu_import_commit_result=action==92;
                ++vmu_import_generation;mutex_unlock(&lock);
            }
            if(action==93) {
                struct kui_vmu_backup_view result;
                active_app=action;
                vmu_collection_browse(&collection_pages,vmu_collection_page_pending,vmu_collection_total_pending,
                                      release_failed,&result);
                mutex_lock(&lock);
                if(cancel_requested && result.status.passed) {
                    result.count=result.total=0;
                    result.status.passed=false;result.status.stopped=true;
                    snprintf(result.status.message,sizeof(result.status.message),"Virtual VMU listing stopped.");
                }
                vmu_collection_snapshot=result;
                vmu_collection_request_result=vmu_collection_request_pending;++vmu_collection_generation;
                mutex_unlock(&lock);
            }
            if(action==94 || action==95) {
                struct kui_vmu_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_collection_copy_run(vmu_slot_pending,vmu_page_pending,vmu_selected_pending,
                    vmu_collection_copy_all_pending,action==95,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_collection_copy_snapshot=result;
                vmu_collection_copy_source_result=vmu_slot_pending;vmu_collection_copy_page_result=vmu_page_pending;
                vmu_collection_copy_selected_result=vmu_selected_pending;
                vmu_collection_copy_all_result=vmu_collection_copy_all_pending;
                vmu_collection_copy_request_result=vmu_collection_copy_request_pending;
                vmu_collection_copy_commit_result=action==95;++vmu_collection_copy_generation;
                mutex_unlock(&lock);
            }
            if(action==98) {
                struct kui_vmu_wizard_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_wizard_run(&vmu_wizard_pending,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_wizard_snapshot=result;++vmu_wizard_generation;mutex_unlock(&lock);
            }
            if(action==119) {
                struct kui_disc_cards_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_disc_cards_run(&disc_cards_pending,&result,kui_log,kui_cancelled,app_progress);
                inspection_passed=result.status.complete && result.status.passed && !result.status.stopped;
                inspection_read=result.identified;
                mutex_lock(&lock);disc_cards_snapshot=result;++disc_cards_generation;mutex_unlock(&lock);
            }
            if(action==120) {
                static struct kui_shell_update_view result;
                active_app=action;update_work(&update_pending,&result);
                mutex_lock(&lock);update_snapshot=result;++update_generation;mutex_unlock(&lock);
            }
            if(action==101) {
                struct kui_vmu_backup_view result;
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                kui_vmu_collection_rename_run(vmu_name_path_pending,vmu_name_label_pending,vmu_name_identity_pending,
                    vmu_collection_page_pending,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);vmu_collection_snapshot=result;
                vmu_collection_request_result=vmu_collection_request_pending;++vmu_collection_generation;
                mutex_unlock(&lock);
            }
            if(action==106 || action==107) {
                kui_sd_set_params(KUI_STORAGE_AUTO,true);
                if(action==106) vmu_emulation_operation(false);
                disc_region_operation(action==107);
            }
            if(action==102) vmu_game_default_work();
            if(action==99 || action==100) {
                active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);
                vmu_emulation_operation(action==100);
            }
            if(action>=46 && action<=48) salvage_operation(action);
            if(action==45) {
                struct kui_app_status result;
                active_app=action;
                kui_network_connect_run(NULL,&result,kui_log,kui_cancelled,app_progress);
                mutex_lock(&lock);network_test_status=result;
                if(!result.stopped) home_network_locked("Network test",result.message);
                mutex_unlock(&lock);
                kui_ui_set_hz(KUI_OPT_UI_FULL);
                save_report("auto network connection",result.passed?"local network passed":
                    result.stopped?"stopped":"not confirmed",true);
            }
            if(action>=16 && action<=20) {
                active_app=action;
                if(action<=18) {
                    struct kui_vmu_view result;
                    kui_vmu_app_run(action-16,vmu_slot_pending,vmu_page_pending,vmu_selected_pending,
                        &result,kui_log,kui_cancelled,app_progress);
                    mutex_lock(&lock);vmu_snapshot=result;++vmu_generation;mutex_unlock(&lock);
                } else {
                    struct kui_app_status result;
                    if(action==19) kui_memory_app_run(&result,kui_log,kui_cancelled,app_progress);
                    else kui_network_app_run(&result,kui_log,kui_cancelled);
                    mutex_lock(&lock);
                    if(action==19) memory_test_status=result;
                    else {
                        network_test_status=result;
                        if(!result.stopped && result.complete) {
                            if(result.line_count>=3 && !strncmp(result.lines[0],"Adapter: ",9))
                                home_network_locked(result.lines[0]+9,result.lines[2]);
                            else home_network_locked("Network inspection",result.message);
                        }
                    }
                    mutex_unlock(&lock);
                }
            }
            if(action == 10 || action == 11) destination_operation(action == 11);
            if(is_capture_action(action)) {
                kui_memory_log("capture/verify start");
#if KUI_SCI2_RIPPER
                kui_sci2_reset_failure();
#if KUI_SCI2_STORAGE_GUI
                kui_music_capture_begin();
#else
                /* Quiesce menu audio before switching owners. The capture
                 * adapter refreshes settings and decides final eligibility. */
                struct kui_music_status before_capture;
                kui_music_status_copy(&before_capture);
                bool resume_menu=!capture_network_pending && !capture_cd_toc_pending &&
                    kui_storage_selected()==KUI_STORAGE_SCI && before_capture.playing;
                if(resume_menu) kui_music_pause();
#endif
#endif
                struct kui_capture_receipt receipt=receipt_pending;
                kui_capture_set_receipt(capture_network_pending?NULL:&receipt);
                enum kui_capture_result result=kui_capture_start_target(
                    capture_mode,KUI_BUILD_ID,
                    capture_destination,action==4?NULL:capture_job_pending,
                    action==4?capture_label_pending:NULL,action==22,capture_network_pending,capture_cd_toc_pending);
                kui_capture_set_receipt(NULL);
#if KUI_SCI2_RIPPER
                bool storage_reset=kui_sci2_storage_blocked();
#if KUI_SCI2_STORAGE_GUI
                kui_music_capture_end(storage_reset);
#else
                if(resume_menu && !storage_reset) kui_music_resume();
#endif
#endif
                mutex_lock(&lock);
                capture_summary = *kui_capture_last_stats();
#if KUI_SCI2_SPECIAL_GUI
                verify_sd_recovered=result==KUI_CAPTURE_COMPLETE && capture_mode==KUI_CAPTURE_VERIFY &&
                    !capture_network_pending && kui_storage_selected()==KUI_STORAGE_SCI &&
                    kui_sci2_native_verify_recovered();
#endif
                if(result==KUI_CAPTURE_COMPLETE)
                    kui_capture_display_finish(&capture_display,&capture_summary);
                receipt_result=receipt;
                receipt_published=!capture_network_pending;
                observing_capture=false;
#if KUI_SCI2_RIPPER
                struct frame_stats cap=rip_frames[0],verify=rip_frames[1],prefix=rip_frames[2];
#endif
                capture_outcome = result == KUI_CAPTURE_COMPLETE ? KUI_SHELL_OUTCOME_COMPLETE :
                    result == KUI_CAPTURE_STOPPED ? KUI_SHELL_OUTCOME_STOPPED : KUI_SHELL_OUTCOME_FAILED;
                const char *stage=action==6?"Verification":(action==5 || action==22)?"Resume":"Capture";
                snprintf(capture_message,sizeof(capture_message),"%s",
#if KUI_SCI2_RIPPER
                    *kui_sci2_failure()?kui_sci2_failure():
#endif
                    result==KUI_CAPTURE_FAILED?(drive_reset_required?
                        "Drive reset required. Reboot, then Resume the partial dump.":
                        receipt.guarded && !receipt.ready?"Cannot match recent disc, card or job. Check all three.":
                        capture_status.phase==KUI_EXPORTING?"Raw rip kept; export failed. See Diagnostics, then Resume.":
                        capture_status.phase==KUI_VERIFYING?"Saved-file verification failed. See Diagnostics.":
                        capture_status.phase==KUI_PREFIX_CHECK?"Saved-prefix check failed. See Diagnostics.":
                        "Disc operation failed before verification completed."):"");
                mutex_unlock(&lock);
#if KUI_SCI2_RIPPER
                if(prefix.count) kui_log("SCI2 prefix frames=%u max_gap_ms=%u",prefix.count,prefix.longest_ms);
                if(cap.count || verify.count) {
                    kui_log("SCI2 capture frames=%u max_gap_ms=%u",cap.count,cap.longest_ms);
                    kui_log("SCI2 verify frames=%u max_gap_ms=%u",verify.count,verify.longest_ms);
                }
#endif
                kui_log("%s operation ended during %s",stage,
                    capture_status.phase==KUI_VERIFYING?"saved-file verification":
                    capture_status.phase==KUI_CAPTURING?"disc capture":
                    capture_status.phase==KUI_EXPORTING?"compressed export":
                    capture_status.phase==KUI_PREFIX_CHECK?"resume checks":
                    capture_status.phase==KUI_FINISHED?"completion":"disc identification");
                kui_ui_set_hz(KUI_OPT_UI_FULL);   /* the cap is for the capture, not the report save */
                kui_memory_log("capture/verify end");
                const char *outcome=result==KUI_CAPTURE_COMPLETE?"complete":result==KUI_CAPTURE_STOPPED?"stopped":"failed";
                kui_log("Capture result: %s",outcome);
#if KUI_SCI2_RIPPER
                if(storage_reset) report_unavailable();
                else
#endif
#if KUI_SCI2_SPECIAL_GUI
                /* Keep the local Verify job read-only through completion.
                 * A later explicit diagnostic save is a separate action. */
                if(receipt.guarded || (!capture_network_pending && capture_mode==KUI_CAPTURE_VERIFY))
                    kui_log("Verify: read only. Use Diagnostics Y to save a report.");
#else
                if(receipt.guarded) kui_log("Recent Verify: automatic report skipped; no card writes");
#endif
                else {
                    kui_log("Saving diagnostic report automatically; B cancels log save.");
                    save_report(action==4?"auto new capture":action==5?"auto resume":action==22?"auto quick resume":"auto verify",outcome,true);
                }
            }
#endif
        }
#ifdef KUI_SD_RUNTIME
#if KUI_SCI2_RIPPER
#if KUI_SCI2_STORAGE_GUI
        struct kui_sci_audit now;
        kui_sci_audit_copy(&now);
        const char *job=action==105?"GD VMU":action==106?"GD options":action==107?"GD region":
            action==KUI_SCI2_CHECK_JOB?"Card check":action==64?"FTP":action==77 || action==78?"Wi-Fi":"";
        if(*job || now.opens!=prior.opens || now.reads!=prior.reads || now.writes!=prior.writes ||
           now.identities!=prior.identities || now.syncs!=prior.syncs) {
            kui_log("Job %u %s on %s",action,job,kui_storage_name(kui_storage_selected()));
            kui_log("Legacy SCI op=%lu rd=%lu wr=%lu id=%lu sync=%lu",
                (unsigned long)(now.opens-prior.opens),(unsigned long)(now.reads-prior.reads),
                (unsigned long)(now.writes-prior.writes),(unsigned long)(now.identities-prior.identities),
                (unsigned long)(now.syncs-prior.syncs));
        }
#endif
        /* A healthy held browser session is not a release fault. */
        if(kui_sci2_storage_faulted()) {
            if(!report_blocked) report_unavailable();
        } else
#endif
        /* A Games page turn ends without a line, as a File Manager listing
         * does: browsing must not push startup and launch lines out. */
        if(action!=12 && action!=27 && action!=60 && (action!=54 || games_refresh_pending))
            kui_log("Operation ended. Diagnostics page: Y saves the log to SD.");
        if(kui_disc_idle_cleanup(action)) {
            enum kui_disc_idle_result cleanup=kui_disc_idle_complete(&disc_idle,action,
                inspection_passed && !kui_cancelled(),inspection_read,timer_ms_gettime64(),
                kui_cd_audio_owns_drive());
            if(cleanup==KUI_DISC_IDLE_STOP && !kui_disc_stop())salvage_session_forget();
            if(action!=12) kui_disc_identity_invalidate(&disc_identity);
            mutex_lock(&lock);
            if(!drive_reset_required) disc_snapshot=disc_identity;
            mutex_unlock(&lock);
        }
        salvage_session_observe_errors();
#else
        if(action==1 || action==7) (void)kui_disc_stop();
#if KUI_MEASURE_PROGRAM
        if(action==KUI_MEASURE_ACTION) kui_measure_finish();
        else
#endif
        kui_log("Operation ended. View Log; saving a report is a separate write action.");
#endif
        mutex_lock(&lock);
        busy = false;
#ifdef KUI_SD_RUNTIME
        /* Keep the UI from starting a handoff before a queued frame is saved. */
        if(screenshot_frame_pending)busy=true;
        worker_active_action=0u;
        if(cancel_requested) vmu_collection_clear_pending=true;
        storage_test_running=false;
        salvage_defer_pending=false;
#endif
        cancel_requested = false;
        ui_hz_busy = KUI_OPT_UI_FULL;   /* no operation leaves its cap behind for the next */
        mutex_unlock(&lock);
    }
    return NULL;
}

#ifdef KUI_SD_RUNTIME
/* vid_waitvbl() busy-waits on the PVR status register for up to a whole
 * frame, taking that CPU from the I/O worker on this one-CPU machine. The
 * vertical-blank interrupt wakes the drawing thread instead; if no handler
 * could be registered, or no interrupt arrives in time, the original wait
 * is used. Only the drawing thread waits here. */
static volatile unsigned vblank_seen;
static int vblank_handle=-1;
static void vblank_wake(uint32_t code,void *data) {
    (void)code;(void)data;
    ++vblank_seen;genwait_wake_all((const void *)&vblank_seen);
}
static bool vblank_registration_tried;
static void wait_vblank(void) {
    /* Registered on first use, so startup order is unchanged. */
    if(!vblank_registration_tried) {
        vblank_registration_tried=true;vblank_handle=vblank_handler_add(vblank_wake,NULL);
    }
    if(vblank_handle<0) {vid_waitvbl();return;}
    irq_mask_t irq=irq_disable();
    unsigned start=vblank_seen;
    bool woken=true;
    /* Interrupts stay masked from the check until this thread sleeps, so a
     * vertical blank cannot slip between them. genwait restores them while
     * blocked. 34 ms covers one 50 Hz frame plus scheduling slack. */
    while(vblank_seen==start && woken) woken=genwait_wait((void *)&vblank_seen,"kui-vblank",34)==0;
    irq_restore(irq);
    if(!woken) vid_waitvbl();
}
#endif

#ifndef KUI_SD_RUNTIME
/* Boot frames are painted in cached RAM and reach the back buffer in one
 * store-queue copy. Painting VRAM pixel by pixel made every repaint several
 * times slower, including those made from the loader's cancel callback while
 * an image is read. Without the 600 KiB canvas, VRAM is painted directly as
 * before. Frame order, flips and vertical-blank waits are unchanged. */
static uint16_t *boot_canvas;
static bool boot_canvas_tried;
static void draw_boot(void) {
#if KUI_MEASURE_PROGRAM
    if(kui_measure_quiet) return;
#endif
    /* Keep the displayed frame until something visible changes. In particular,
     * reading another 32 KiB must not copy/dim 600 KiB of VRAM and wait for
     * vertical blank again. Each changed frame fully repaints the back buffer. */
    static bool drawn;
    static struct kui_boot_ui last_ui;
    static struct kui_boot_view last_view;
    static char last_lines[KUI_BOOT_LOG_ROWS][LINE_BYTES],last_status[128];
    char visible[KUI_BOOT_LOG_ROWS][LINE_BYTES]={{0}},status[128];
    struct kui_boot_view view={.build=KUI_BUILD_ID,.worker_available=boot_worker_available,
        .from_card=kui_storage_boot_from_card()};
    mutex_lock(&lock);
    view.line_count=log_window_locked(&boot_ui.scroll,KUI_BOOT_LOG_ROWS,visible,view.lines);
    view.total_lines=line_count;
    view.busy=busy;view.cancelled=cancel_requested;
    if(busy) snprintf(status,sizeof(status),"%s",cancel_requested?"Stopping safely...":
        saving_report?"Saving diagnostic report...":line_count?log_row(line_count-1u):"Working...");
    else snprintf(status,sizeof(status),"%s",boot_notice);
    mutex_unlock(&lock);
    uint64_t now=timer_ms_gettime64();
    if(boot_ui.autoboot_until>now)
        view.countdown=(unsigned)((boot_ui.autoboot_until-now+999u)/1000u);
    view.status=status;
    bool same=drawn && boot_ui.page==last_ui.page && boot_ui.selected==last_ui.selected &&
        boot_ui.transport==last_ui.transport && boot_ui.confirm==last_ui.confirm &&
        boot_ui.scroll==last_ui.scroll && boot_ui.log_column==last_ui.log_column &&
        view.busy==last_view.busy && view.cancelled==last_view.cancelled &&
        view.worker_available==last_view.worker_available && view.from_card==last_view.from_card &&
        view.countdown==last_view.countdown &&
        view.line_count==last_view.line_count && view.total_lines==last_view.total_lines &&
        !strcmp(status,last_status) && !memcmp(visible,last_lines,sizeof(visible));
    if(same) return;
    uint64_t started=timer_us_gettime64();
    if(!boot_canvas_tried) {
        boot_canvas_tried=true;boot_canvas=aligned_alloc(32u,640u*480u*sizeof(*boot_canvas));
    }
#if KUI_SCI2_BOOT
    /* Never wait under the UI mutex or hold the transfer permit over VBL. */
    if(!boot_canvas) kui_sci2_transfer_begin();
#endif
    kui_boot_ui_draw(boot_canvas?boot_canvas:vram_s,&boot_ui,&view);
#if KUI_SCI2_BOOT
    if(boot_canvas) kui_sci2_transfer_begin();
#endif
    if(boot_canvas) {sq_cpy(vram_s,boot_canvas,640u*480u*sizeof(*boot_canvas));sq_wait();}
#if KUI_SCI2_BOOT
    kui_sci2_transfer_end();
#endif
    /* A busy repaint runs on the loader's thread between reads. It changes
     * only status/log text, so it flips without idling for vertical blank;
     * at most a status line can tear for one refresh. Idle frames wait. */
    if(!view.busy) vid_waitvbl();
    vid_flip(-1);
    boot_draw_us+=timer_us_gettime64()-started;++boot_draw_count;
    boot_last_draw=timer_ms_gettime64();
    last_ui=boot_ui;
    /* Only retain scalar fields: the snapshot's text pointers are stack-local. */
    last_view=(struct kui_boot_view){.busy=view.busy,.cancelled=view.cancelled,
        .worker_available=view.worker_available,.from_card=view.from_card,.countdown=view.countdown,
        .line_count=view.line_count,.total_lines=view.total_lines};
    strcpy(last_status,status);memcpy(last_lines,visible,sizeof(visible));drawn=true;
}
#endif

#ifdef KUI_SD_RUNTIME
/* Idle frames repaint only when what they show changes (see ui_rate.h). The
 * fingerprint covers the reducer state (kui_shell_fingerprint: all of it but
 * the per-pass clock), every value copied into the view and a sparse sample
 * of the published pixel buffers, whose contents change together with the
 * reducer state that selects them. */
static uint64_t shell_frame_fingerprint;
/* Draw-thread counters. Read only on explicit support export and when the
 * Diagnostics page opens, under lock. No on-frame logging or changes to busy
 * capture cadence. */
static struct kui_ui_idle_cost idle_cost[3];
static struct kui_ui_paint_cost paint_total,paint_recent;
static void report_paint_cost_locked(const char *label,const struct kui_ui_paint_cost *c) {
    if(!c->frames) return;
    char line[128];
    snprintf(line,sizeof(line),"%s %lu: draw %llu us max %lu, copy %llu us max %lu",label,(unsigned long)c->frames,
        (unsigned long long)c->draw_us,(unsigned long)c->draw_worst_us,
        (unsigned long long)c->copy_us,(unsigned long)c->copy_worst_us);
    append_log_locked(line);
}
static void report_idle_cost_locked(void) {
    static const char *const labels[]={"Home","Files","Flow"};
    for(unsigned i=0;i<3;i++) {
        const struct kui_ui_idle_cost *c=&idle_cost[i];
        if(!c->checks) continue;
        char line[LINE_BYTES];
        snprintf(line,sizeof(line),"UI %s hash %llu us / %lu checks, %lu skipped",labels[i],
            (unsigned long long)c->us,(unsigned long)c->checks,(unsigned long)c->skipped);
        append_log_locked(line);
    }
    struct kui_ui_paint_cost all=paint_total;
    kui_ui_paint_add(&all,&paint_recent);
    report_paint_cost_locked("UI total",&all);
}
/* Opening the Diagnostics page logs what was painted since it last did. */
static void paint_cost_opened_locked(void) {
    static bool showing;
    bool opened=!showing && shell.page==KUI_SHELL_DIAGNOSTICS;
    showing=shell.page==KUI_SHELL_DIAGNOSTICS;
    if(!opened) return;
    report_paint_cost_locked("UI paint",&paint_recent);
    kui_ui_paint_add(&paint_total,&paint_recent);
    paint_recent=(struct kui_ui_paint_cost){0};
}
static bool shell_frame_fingerprint_valid;
static uint64_t shell_frame_drawn_at;
static void fingerprint_pixels(struct kui_ui_fingerprint *f,const uint16_t *pixels,size_t count) {
    if(!pixels) {kui_ui_fingerprint_text(f,NULL);return;}
    for(size_t i=0;i<count;i+=97u) {uint32_t value=pixels[i];kui_ui_fingerprint_words(f,&value,1);}
}
static uint64_t shell_view_fingerprint(const struct kui_shell_view *v,const char *notice,unsigned inset) {
    struct kui_ui_fingerprint f;kui_ui_fingerprint_init(&f);
    kui_shell_fingerprint(&shell,&f);
    struct kui_shell_view scalars=*v;
    scalars.build=scalars.job_dir=scalars.message=scalars.settings_notice=NULL;
    scalars.disc_title=scalars.inserted_title=scalars.gdi_name=NULL;
    scalars.music_title=scalars.music_notice=scalars.storage_test_target=NULL;
    scalars.app_status=NULL;scalars.log_lines=NULL;scalars.game_covers=NULL;
    scalars.game_preview_frame=scalars.game_selected_cover=scalars.game_detail_cover=scalars.files_picture=NULL;
    scalars.ftp=NULL;scalars.storage_test_progress=NULL;
    /* Only the Diagnostics page draws the log; a new line repaints no other. */
    bool log_drawn=shell.page==KUI_SHELL_DIAGNOSTICS;
    if(!log_drawn) {scalars.log_count=scalars.total_log_lines=0;scalars.log_truncated=false;}
    /* Elapsed-time fields advance every millisecond; only whole seconds can
     * change what is drawn. */
    scalars.phase_elapsed_ms/=1000u;scalars.progress_age_ms/=1000u;
    kui_ui_fingerprint_bytes(&f,&scalars,sizeof(scalars));
    const char *const texts[]={v->build,v->job_dir,v->message,v->settings_notice,v->disc_title,
        v->inserted_title,v->gdi_name,v->music_title,v->music_notice,v->storage_test_target,notice};
    for(unsigned i=0;i<sizeof(texts)/sizeof(texts[0]);i++) kui_ui_fingerprint_text(&f,texts[i]);
    for(unsigned i=0;log_drawn && v->log_lines && i<v->log_count;i++) kui_ui_fingerprint_text(&f,v->log_lines[i]);
    if(v->app_status) kui_ui_fingerprint_bytes(&f,v->app_status,sizeof(*v->app_status));
    if(v->ftp) kui_ui_fingerprint_bytes(&f,v->ftp,sizeof(*v->ftp));
    if(v->storage_test_progress) kui_ui_fingerprint_bytes(&f,v->storage_test_progress,sizeof(*v->storage_test_progress));
    fingerprint_pixels(&f,v->game_selected_cover,KUI_COVER_PIXELS);
    fingerprint_pixels(&f,v->game_detail_cover,KUI_COVER_PIXELS);
    fingerprint_pixels(&f,v->files_picture,(size_t)KUI_FILES_PICTURE_EDGE*KUI_FILES_PICTURE_EDGE);
    for(unsigned row=0;row<KUI_GAMES_ROWS;row++)
        fingerprint_pixels(&f,v->game_tile_covers[row],(size_t)KUI_COVER_SMALL*KUI_COVER_SMALL);
    if(v->theme_palette) kui_ui_fingerprint_bytes(&f,v->theme_palette,sizeof(*v->theme_palette));
    if(v->theme_asset_status) kui_ui_fingerprint_bytes(&f,v->theme_asset_status,
        KUI_THEME_ASSET_COUNT*sizeof(*v->theme_asset_status));
    uint32_t inset_word=inset;kui_ui_fingerprint_words(&f,&inset_word,1);
    return kui_ui_fingerprint_value(&f);
}
#if KUI_SCI2_RIPPER
/* During a ripper job the destination, theme and controls are fixed. The
 * renderer owns the cache. Invalidate it on any change outside the panel,
 * including the RAM line and music header. No pointers to the view survive. */
static bool ripper_panel_only(bool eligible,const struct kui_shell_view *v) {
    static bool valid;
    static char song[40],title[129],message[128];
    if(!eligible || !v->busy || v->saving || v->cancel_requested || v->video_trial ||
       v->retry_attempt || v->retry_fad || v->drive_reset_required || v->dma_degraded ||
       v->music_change_pending || !v->disc_title[0] ||
       (v->phase!=KUI_CAPTURING && v->phase!=KUI_VERIFYING && v->phase!=KUI_PREFIX_CHECK)) {
        valid=false;
        return false;
    }
    const uint32_t current[]={v->memory_valid,v->memory_used/1024u,v->memory_physical/1024u,
        v->memory_peak/1024u,v->music_enabled,v->music_paused,v->music_playing,v->music_adpcm,v->music_volume};
    static uint32_t prior[sizeof(current)/sizeof(*current)];
    if(valid && !memcmp(prior,current,sizeof(current)) && !strcmp(song,v->music_title) &&
       !strcmp(title,v->disc_title) && !strcmp(message,v->message)) return true;
    memcpy(prior,current,sizeof(current));
    /* Sizes match the bounded snapshots in draw_shell_frame. */
    strcpy(song,v->music_title);strcpy(title,v->disc_title);strcpy(message,v->message);
    valid=true;
    return false;
}
#endif
/* Returns whether a frame was painted. `force` repaints regardless: input,
 * published results, busy edges and motion. Busy screens keep their existing
 * redraw caps unchanged; only idle frames can be skipped. */
static bool draw_shell_frame(bool force) {
    mutex_lock(&lock);
    if(!kui_sci_video_quiet_draw_begin(&sci_video_quiet)) {mutex_unlock(&lock);return false;}
    bool startup=splash_active;
    bool working=busy || boot_ready || probe_launch_ready || update_restart_ready;
    if(sci_video_quiet.requested && !sci_video_quiet.acknowledged) force=true;
    mutex_unlock(&lock);
    uint16_t *frame=shell_frame_prepare(working);
    if(startup) {
        theme_draw_startup_splash(theme_visible_bundle(),frame?frame:vram_s);
        if(frame) {sq_cpy(vram_s,frame,640u*480u*sizeof(*frame));sq_wait();}
        shell_frame_ready=frame!=NULL;shell_frame_fingerprint_valid=false;
        vid_waitvbl();vid_flip(-1);return true;
    }
    kui_splash_release(); /* The splash has ended: free its inflated copy (no-op later). */
    if(theme_saved_bundle.images[KUI_THEME_SPLASH].pixels)
        kui_theme_bundle_release_asset(&theme_saved_bundle,KUI_THEME_SPLASH);
    char visible[KUI_SHELL_LOG_ROWS][LINE_BYTES] = {{0}};
    const char *log_rows[KUI_SHELL_LOG_ROWS];
    char path[KUI_DEST_JOB_CAP], notice[128], title[129], gdi[KUI_DEST_TITLE_CAP+5u];
    char inserted[129],music_title[40],music_notice[128],message[128];
    struct kui_app_status app_status;
    static struct kui_ftp_status ftp_view;
    struct kui_storage_test_progress test_progress;
    struct kui_shell_view view = {.build = KUI_BUILD_ID, .job_dir = path,
        .disc_title = title, .gdi_name = gdi, .settings_notice = notice, .message = message, .log_lines = log_rows,
        .inserted_title=inserted,.music_title=music_title,.music_notice=music_notice,.app_status=&app_status,
        .game_selected_cover=games_cover_pixels,.game_detail_cover=games_detail_cover,
        .files_picture=files_picture_pixels};
    const struct kui_theme_bundle *theme=theme_visible_bundle();
    view.theme_palette=&theme->palette;view.theme_images=theme->images;
    view.theme_asset_status=theme->status;view.branded_banner=theme->branded_banner;
    if(shell.page==KUI_SHELL_THEME_PICKER) {
        view.theme_picker_image=picker_visible;view.theme_picker_status=picker_status;
    }
#if KUI_SCI2_RIPPER
    /* Take the progress snapshot only after the current SD transfer ends. */
    kui_sci2_transfer_begin();
#endif
    mutex_lock(&lock);
    paint_cost_opened_locked();
    view.log_count=log_window_locked(&shell.scroll,KUI_SHELL_LOG_ROWS,visible,log_rows);
    view.total_log_lines=line_count;
    view.log_truncated = log_truncated;
    test_progress=storage_test_progress;
    view.storage_test_progress=storage_test_running?&test_progress:NULL;
    view.storage_test_target=kui_storage_name(kui_storage_selected());
    view.busy = busy; view.saving = saving_report; view.cancel_requested = cancel_requested;
    view.salvage_control_trial=salvage_trial_pending;
    view.salvage_read_trial=salvage_read_trial_pending;
    view.salvage_speed_probe=salvage_speed_probe_pending;
    view.salvage_diagnostic=salvage_diagnostic_pending;
    view.sci_video_quiet=sci_video_quiet.requested;
    view.outcome = capture_outcome; view.capture_mode = capture_mode;
    if(shell.page==KUI_SHELL_HOME) view.network=home_network;
    view.saved_verified = capture_summary.verified;
#if KUI_SCI2_SPECIAL_GUI
    view.verify_sd_recovered=view.saved_verified && verify_sd_recovered;
#endif
    view.verifying_recent=observing_capture && receipt_pending.guarded;
    snprintf(path, sizeof(path), "%s", capture_summary.job_dir);
    snprintf(title, sizeof(title), "%s", capture_summary.disc_title[0]?
        capture_summary.disc_title:capture_display.title);
    snprintf(gdi, sizeof(gdi), "%s", capture_summary.output_name[0]?
        capture_summary.output_name:capture_summary.gdi_name);
    view.reference_checked = capture_summary.reference_checked;
    view.reference = capture_summary.reference;
    if(shell.page==KUI_SHELL_SETTINGS || shell.page==KUI_SHELL_CONTROLS) {
        view.system_feedback=system_feedback;
        snprintf(notice,sizeof(notice),"%s",system_note);
    } else snprintf(notice,sizeof(notice),"%s",settings_note);
    /* The renderer supplies the operation-specific Stop hint unless a device error takes priority. */
    snprintf(message,sizeof(message),"%s",capture_message[0] || capture_outcome==KUI_SHELL_OUTCOME_STOPPED?
        capture_message:shell.destination_notice);
#if KUI_SCI2_RIPPER
#if KUI_SCI2_SPECIAL_GUI
    bool storage_halted=report_blocked;
#endif
    if(shell.page==KUI_SHELL_DIAGNOSTICS ||
       (shell.page==KUI_SHELL_RIPPER && report_blocked))
        snprintf(message,sizeof(message),"%s",report_notice);
#endif
    snprintf(inserted,sizeof(inserted),"%s",disc_snapshot.state==KUI_DISC_IDENTITY_READY?
        disc_snapshot.title:kui_disc_identity_text(disc_snapshot.state));
    bool folder_waiting=music_folder_waiting();
    snprintf(music_title,sizeof(music_title),"%.39s",
        folder_waiting && !music_snapshot.loaded?music_folder.name:music_snapshot.title);
    music_silent_reason(music_notice,sizeof(music_notice));
    view.music_adpcm=!cd_drive_owned && music_snapshot.adpcm;
    view.music_enabled=music_snapshot.enabled;
    view.music_playing=music_snapshot.playing;
    view.music_paused=music_snapshot.paused;
    view.music_volume=music_snapshot.volume;
    view.music_change_pending=music_requested>=0 || folder_waiting;
    view.music_cache_bytes=music_snapshot.cache_bytes;
    view.music_loading_bytes=music_snapshot.loading_bytes;
    view.music_peak_file_bytes=music_snapshot.peak_file_bytes;
    if(shell.page==KUI_SHELL_MUSIC && !cd_drive_owned) {
        view.music_collection=music_snapshot.collection;
        view.music_mode=music_snapshot.mode;
        view.music_elapsed_seconds=music_snapshot.elapsed_ms/1000u;
        view.music_duration_seconds=(music_snapshot.duration_ms+999u)/1000u;
        bool follows=music_folder_on() && !folder_waiting && music_folder.next[0] &&
            music_snapshot.mode!=KUI_MUSIC_REPEAT;
        snprintf(view.music_next_title,sizeof(view.music_next_title),"%.39s",
            follows?music_folder.next:music_snapshot.next_title);
    }
    if(cd_drive_owned) {
        snprintf(music_title,sizeof(music_title),"Audio CD - Track %u",cd_audio_snapshot.current);
        music_notice[0]=0;
        view.music_playing=cd_audio_snapshot.playing;view.music_paused=cd_audio_snapshot.paused;
        if(!view.music_enabled) view.music_volume=0;
        view.music_change_pending=false;
    }
    view.drive_reset_required=drive_reset_required;
    view.dma_degraded=dma_degraded;
    view.video_trial=video_preview;
    uint64_t now=timer_ms_gettime64();
    view.video_seconds=video_preview && video_deadline>now?(unsigned)((video_deadline-now+999)/1000):0;
    view.phase_elapsed_ms=now>=phase_started_ms?now-phase_started_ms:0;
    view.progress_age_ms=now>=progress_updated_ms?now-progress_updated_ms:0;
    bool files_page=shell.page==KUI_SHELL_FILES || shell.page==KUI_SHELL_FILES_ACTIONS ||
        shell.page==KUI_SHELL_FILES_PICK || shell.page==KUI_SHELL_FILES_CONFIRM ||
        shell.page==KUI_SHELL_FILES_INFO || shell.page==KUI_SHELL_FILES_VIEW || shell.page==KUI_SHELL_FILES_SPACE;
    app_status=shell.page==KUI_SHELL_SCI2_CHECK?sci2_check_status:
        shell.page==KUI_SHELL_SCI_ASYNC_PROBE?sci_async_status:
        files_page?files_status:
        shell.page==KUI_SHELL_GAMES_MEDIA?games_media_status:
        shell.page==KUI_SHELL_MEMORY?memory_test_status:
        (shell.page==KUI_SHELL_GAMES_PROBE_CONFIRM || shell.page==KUI_SHELL_GAMES_IMAGE_PROBE_CONFIRM ||
         shell.page==KUI_SHELL_GAMES_RETAIL_CONFIRM || shell.page==KUI_SHELL_GAMES_LAUNCH_OPTIONS ||
         shell.page==KUI_SHELL_GAMES_EXTRA_OPTIONS || shell.page==KUI_SHELL_GAMES_TESTS ||
         shell.page==KUI_SHELL_GAMES_INFO || shell.page==KUI_SHELL_GAMES_CHECK || shell.page==KUI_SHELL_GD_PLAY)?probe_status:
        shell.page==KUI_SHELL_NETWORK?network_test_status:
        shell.page==KUI_SHELL_MUSIC?player_status:
        shell.page==KUI_SHELL_CRC_SCAN?scan_status:
        shell.page==KUI_SHELL_SALVAGE?salvage_status:
        shell.page==KUI_SHELL_SYSTEM_TOOLS?maintenance_status:
        (shell.vmu_virtual_delete_loading || shell.confirm_vmu_virtual_delete)?vmu_virtual_status:
        shell.page==KUI_SHELL_VMU_IMAGE?vmu_image_snapshot.status:
        shell.page==KUI_SHELL_VMU_IMPORT?vmu_import_snapshot.status:
        shell.page==KUI_SHELL_VMU_COLLECTION?vmu_collection_snapshot.status:
        shell.page==KUI_SHELL_VMU_WIZARD?vmu_wizard_snapshot.status:
        shell.page==KUI_SHELL_DISC_CARDS?disc_cards_snapshot.status:
        shell.page==KUI_SHELL_UPDATES?update_snapshot.status:
        shell.page==KUI_SHELL_VMU_ACTIONS && shell.vmu_copy_slot==8 &&
            (shell.vmu_action_selected==1 || shell.vmu_action_selected==3)?vmu_collection_copy_snapshot.status:
        shell.page==KUI_SHELL_VMU_ACTIONS && shell.vmu_action_selected==3?vmu_bulk_snapshot.status:
        shell.page==KUI_SHELL_VMU_RESTORE && active_app!=32 && active_app!=33?vmu_backups.status:vmu_snapshot.status;
    if(shell.page==KUI_SHELL_GAMES_MEDIA && busy && !app_status.complete &&
       games_media_changed_ms && now-games_media_changed_ms>=3000u) {
        unsigned i=app_status.line_count<4?app_status.line_count++:3;
        snprintf(app_status.lines[i],KUI_APP_LINE_CAP,"No new progress for %lus",
            (unsigned long)((now-games_media_changed_ms)/1000u));
    }
    view.phase = capture_status.phase; view.track = capture_status.track; view.tracks = capture_status.tracks;
    view.rate_kib = rate_kib; view.retries = capture_display.retries;
    view.rip_avg_kib=capture_display.rip_avg_kib;
    view.verify_avg_kib=capture_display.verify_avg_kib;
    view.retry_attempt=capture_display.retry_attempt;view.retry_limit=capture_display.retry_limit;
    view.retry_fad=capture_display.retry_fad;
    view.done = capture_status.done; view.total = capture_status.total;
    view.committed = capture_status.committed; view.elapsed_ms = capture_status.elapsed_ms;
    if(shell.page==KUI_SHELL_FTP && ftp_seen) {ftp_view=ftp_status;view.ftp=&ftp_view;}
    view.game_preview_frame=games_hover_visible;
    games_tiles_snapshot_locked(&view);
    unsigned screen_inset=system_current.screen_inset*16u;
    char capture_notice[sizeof(screenshot_notice)]={0};
    if(now<screenshot_notice_until)snprintf(capture_notice,sizeof(capture_notice),"%s",screenshot_notice);
#if KUI_SCI2_RIPPER
    bool rip_screen=observing_capture && sci2_progress && shell.page==KUI_SHELL_RIPPER;
    if(rip_screen && (view.phase==KUI_VERIFYING || view.phase==KUI_PREFIX_CHECK)) view.eta_rate_kib=verify_eta_kib;
    bool panel_candidate=rip_screen && frame && shell_frame_ready && !screen_inset && !capture_notice[0] && !force;
#if KUI_SCI2_SPECIAL_GUI
    if(storage_halted) panel_candidate=false;
#endif
#endif
    mutex_unlock(&lock);
    view.memory_valid = memory_valid; view.memory_used = memory_status.used;
    view.memory_physical = memory_status.physical; view.memory_peak = memory_status.sampled_peak;
    uint64_t fingerprint=0;
    if(!working && frame) {
        struct kui_ui_idle_cost *cost=shell.page==KUI_SHELL_HOME?&idle_cost[0]:
            shell.page==KUI_SHELL_FILES?&idle_cost[1]:
            shell.page==KUI_SHELL_GAMES && kui_shell_games_view(&shell)==KUI_GAMES_VIEW_FLOW?&idle_cost[2]:NULL;
        uint64_t started=cost?timer_us_gettime64():0;
        fingerprint=shell_view_fingerprint(&view,capture_notice,screen_inset);
#if KUI_SCI2_SPECIAL_GUI
        if(storage_halted) fingerprint=~fingerprint;
#endif
        uint64_t finished=cost?timer_us_gettime64():0;
        bool reuse=kui_ui_frame_unchanged(force,shell_frame_ready,shell_frame_fingerprint_valid,
           shell_frame_fingerprint,fingerprint,now,shell_frame_drawn_at);
        if(cost) kui_ui_idle_observe(cost,started,finished,reuse);
        if(reuse) {
            /* The displayed buffer already shows this state; nothing is flipped. */
#if KUI_SCI2_RIPPER
            kui_sci2_transfer_end();
#endif
            mutex_lock(&lock);kui_sci_video_quiet_draw_skipped(&sci_video_quiet);mutex_unlock(&lock);
            return false;
        }
    }
    /* DM_MULTIBUFFER cycles through every VRAM page. After any full redraw
     * send a complete RAM image to each page once before narrowing uploads. */
    uint16_t theme_background=kui_theme_rgb565(theme->palette.colors[KUI_THEME_BACKGROUND]);
    unsigned first=0,rows=480;
    bool whole=false;
    uint64_t draw_started=timer_us_gettime64();
#if KUI_SCI2_RIPPER
    static unsigned prime;
    if(ripper_panel_only(panel_candidate,&view)) {
        kui_shell_redraw_ripper_panel(frame,&view);
        if(!prime) {first=KUI_RIPPER_PANEL_TOP;rows=KUI_RIPPER_PANEL_HEIGHT;}
    } else
#endif
    {
        kui_shell_draw_background(frame?frame:vram_s,&shell,&view);
        kui_shell_draw_content(frame?frame:vram_s, &shell, &view, NULL, NULL);
#if KUI_SCI2_SPECIAL_GUI
        if(storage_halted) draw_storage_halt(frame?frame:vram_s);
#endif
        kui_viewport_inset(frame?frame:vram_s,640,480,screen_inset,theme_background);
        whole=true;
#if KUI_SCI2_RIPPER
        prime=vid_mode->fb_count;
#endif
    }
    if(frame) {
        uint64_t drawn=timer_us_gettime64();
        sq_cpy(vram_s+first*640u,frame+first*640u,640u*rows*sizeof(*frame));
        sq_wait();
        /* The Ripper's partial panel would hide what a page costs. */
        if(whole) kui_ui_paint_observe(&paint_recent,draw_started,drawn,timer_us_gettime64());
#if KUI_SCI2_RIPPER
        if(prime) --prime;
#endif
    }
    shell_frame_ready=frame!=NULL;
    /* Toasts are displayed after the captured RAM picture is complete. A
     * release screenshot therefore never contains its own save notification. */
    if(capture_notice[0]) {
        for(unsigned y=403u;y<435u;++y)
            for(unsigned x=32u+screen_inset;x<608u-screen_inset;++x)vram_s[y*640u+x]=theme_background;
        kui_shell_font_draw(vram_s,40+(int)screen_inset,410,
            kui_theme_rgb565(theme->palette.colors[KUI_THEME_TEXT]),capture_notice,false);
    }
#if KUI_SCI2_RIPPER
    kui_sci2_transfer_end();
#endif
    shell_frame_fingerprint=fingerprint;shell_frame_fingerprint_valid=!working && frame;
    shell_frame_drawn_at=now;
    wait_vblank(); vid_flip(-1);
#if KUI_SCI2_RIPPER
    if(rip_screen && (view.phase==KUI_CAPTURING || view.phase==KUI_VERIFYING || view.phase==KUI_PREFIX_CHECK)) {
        uint32_t tick=(uint32_t)timer_ms_gettime64();
        mutex_lock(&lock);
        struct frame_stats *f=&rip_frames[view.phase==KUI_PREFIX_CHECK?2:view.phase==KUI_VERIFYING];
        if(f->count && tick-f->last_ms>f->longest_ms) f->longest_ms=tick-f->last_ms;
        f->last_ms=tick;
        ++f->count;
        mutex_unlock(&lock);
    }
#endif
    return true;
}
/* Startup and fatal paths always paint, exactly as before. */
static void draw_shell(void) {(void)draw_shell_frame(true);}
static unsigned shell_buttons(unsigned buttons) {
    unsigned mapped = 0;
    if(buttons & CONT_DPAD_UP) mapped |= KUI_SHELL_UP;
    if(buttons & CONT_DPAD_DOWN) mapped |= KUI_SHELL_DOWN;
    if(buttons & CONT_DPAD_LEFT) mapped |= KUI_SHELL_LEFT;
    if(buttons & CONT_DPAD_RIGHT) mapped |= KUI_SHELL_RIGHT;
    if(buttons & CONT_A) mapped |= KUI_SHELL_A;
    if(buttons & CONT_B) mapped |= KUI_SHELL_B;
    if(buttons & CONT_X) mapped |= KUI_SHELL_X;
    if(buttons & CONT_Y) mapped |= KUI_SHELL_Y;
    if(buttons & CONT_START) mapped |= KUI_SHELL_START;
    if(buttons & KUI_BUTTON_MSTATS) mapped |= KUI_SHELL_L;
    if(buttons & KUI_BUTTON_BENCH) mapped |= KUI_SHELL_R;
    return mapped;
}
static unsigned worker_action(enum kui_shell_action action) {
    switch(action) {
        case KUI_SHELL_ADVANCED_CRC: return KUI_WORK_SCAN;
        case KUI_SHELL_REPAIR_COPY: return KUI_WORK_RESUME_COPY;
        case KUI_SHELL_FORENSIC: return KUI_WORK_REREAD;
        case KUI_SHELL_REPAIR_IN_PLACE: return KUI_WORK_IN_PLACE;
        case KUI_SHELL_REPAIR_NEW_COPY: return KUI_WORK_NEW_COPY;
        case KUI_SHELL_DISC_PROBE: return 1;
        case KUI_SHELL_STORAGE_PROBE: return 2;
        case KUI_SHELL_SAVE_LOG: return 3;
        case KUI_SHELL_NEW_DUMP: return 4;
        case KUI_SHELL_RESUME: return 5;
        case KUI_SHELL_VERIFY_RECENT:
        case KUI_SHELL_VERIFY: return 6;
        case KUI_SHELL_BENCH: return 7;
        case KUI_SHELL_LOAD_SETTINGS: return 8;
        case KUI_SHELL_SAVE_SETTINGS: return 9;
        case KUI_SHELL_DEST_LIST: return 10;
        case KUI_SHELL_DEST_SAVE: return 11;
        case KUI_SHELL_LOAD_SYSTEM: return 13;
        case KUI_SHELL_SAVE_SYSTEM: return 14;
        case KUI_SHELL_VMU_LIST: return 16;
        case KUI_SHELL_VMU_BACKUP: return 17;
        case KUI_SHELL_VMU_BACKUP_ALL: return 18;
        case KUI_SHELL_MEMORY_TEST: return 19;
        case KUI_SHELL_NETWORK_TEST: return 20;
        case KUI_SHELL_MUSIC_CYCLE: return 21;
        case KUI_SHELL_RESUME_QUICK: return 22;
        case KUI_SHELL_MUSIC_LIST: return 23;
        case KUI_SHELL_MUSIC_PLAY: return 24;
        case KUI_SHELL_GD_BOOT: return 25;

        case KUI_SHELL_VMU_BACKUPS_LIST: return 31;
        case KUI_SHELL_VMU_RESTORE_PREVIEW: return 32;
        case KUI_SHELL_VMU_RESTORE_COMMIT: return 33;
        case KUI_SHELL_CLOCK_READ: return 34;
        case KUI_SHELL_CLOCK_WRITE: return 35;
        case KUI_SHELL_MUSIC_CLEAR_CACHE: return 36;
        case KUI_SHELL_VMU_DELETE_PREVIEW: return 37;
        case KUI_SHELL_VMU_DELETE_COMMIT: return 38;
        case KUI_SHELL_VMU_COPY_PREVIEW: return 39;
        case KUI_SHELL_VMU_COPY_COMMIT: return 40;
        case KUI_SHELL_SYSTEM_INSPECT: return 41;
        case KUI_SHELL_FLASH_BACKUP: return 42;
        case KUI_SHELL_BIOS_BACKUP: return 43;
        case KUI_SHELL_RESTART: return 44;
        case KUI_SHELL_RESTART_KUI: return 126;
        case KUI_SHELL_NETWORK_CONNECT: return 45;
        case KUI_SHELL_SALVAGE_NEW: return 46;
        case KUI_SHELL_SALVAGE_RESUME:
        case KUI_SHELL_SALVAGE_RESUME_DEFER: return 47;
        case KUI_SHELL_SALVAGE_RECOVER: return 48;
        case KUI_SHELL_CD_LIST: return 49;
        case KUI_SHELL_CD_PLAY: return 50;
        case KUI_SHELL_CD_PAUSE: return 51;
        case KUI_SHELL_CD_RESUME: return 52;
        case KUI_SHELL_CD_STOP: return 53;
        case KUI_SHELL_GAMES_LIST: return 54;
        case KUI_SHELL_GAMES_INSPECT: return 55;
        case KUI_SHELL_GAMES_PROBE: return 56;
        case KUI_SHELL_GAMES_IMAGE_PROBE: return 57;
        case KUI_SHELL_GAMES_RETAIL: return 58;
        case KUI_SHELL_GAMES_SMASH_PHANTASY_STAR_II: return 121;
        case KUI_SHELL_GAMES_SMASH_SHINING_FORCE: return 122;
        case KUI_SHELL_GAMES_ART_SOURCE_READ:return KUI_GAMES_ART_SOURCE_READ_JOB;
        case KUI_SHELL_GAMES_ART_SOURCE_SAVE:return KUI_GAMES_ART_SOURCE_SAVE_JOB;
        case KUI_SHELL_MEDIA_DOWNLOAD:return KUI_GAMES_MEDIA_DOWNLOAD_JOB;
        case KUI_SHELL_MEDIA_SCAN_DETAILS:return KUI_GAMES_MEDIA_DETAILS_JOB;
        case KUI_SHELL_MEDIA_OPEN_MANUAL:
        case KUI_SHELL_MEDIA_PLAY_PREVIEW:return KUI_GAMES_MEDIA_VIEW_JOB;
        case KUI_SHELL_FILES_LIST: return 60;
        case KUI_SHELL_FILES_CHECK: return 61;
        case KUI_SHELL_FILES_RUN: return 62;
        case KUI_SHELL_FILES_PICTURE: return 63;
        case KUI_SHELL_FTP_START: return 64;
        case KUI_SHELL_TEST_RUN: return 65;
        case KUI_SHELL_TEST_HISTORY: return 66;
        case KUI_SHELL_TEST_BASELINE: return 67;
        case KUI_SHELL_SCI2_RUN: return KUI_SCI2_CHECK_JOB;
#if !KUI_SCI2_SPECIAL_GUI
        case KUI_SHELL_SCI_ASYNC_RUN: return 68;
        case KUI_SHELL_SCI_ASYNC_STRESS: return 69;
        case KUI_SHELL_SCI_ASYNC_SCREEN: return 70;
        case KUI_SHELL_SCI_ASYNC_SPEED: return 71;
#endif
        case KUI_SHELL_WIFI_REFRESH: return 72;
        case KUI_SHELL_WIFI_JOIN: return 73;
        case KUI_SHELL_WIFI_FORGET: return 74;
        case KUI_SHELL_WIFI_BAND: return 75;
        case KUI_SHELL_SAVE_GAME_LAUNCH: return 76;
        case KUI_SHELL_GAMES_CHECK_EXECUTABLE: return 79;
        case KUI_SHELL_WIFI_UPDATE_CHECK: return 77;
        case KUI_SHELL_WIFI_UPDATE: return 78;
        case KUI_SHELL_VMU_BACKUP_CARD:return 83;
        case KUI_SHELL_VMU_IMAGE_LIST:return 84;
        case KUI_SHELL_VMU_IMAGE_EXTRACT:return 85;
        case KUI_SHELL_VMU_IMAGE_EXTRACT_ALL:return 86;
        case KUI_SHELL_FLASH_COMPARE:return 87;
        case KUI_SHELL_BIOS_COMPARE:return 88;
        case KUI_SHELL_VMU_COPY_ALL_PREVIEW:return 89;
        case KUI_SHELL_VMU_COPY_ALL_COMMIT:return 90;
        case KUI_SHELL_VMU_IMPORT_PREVIEW:return 91;
        case KUI_SHELL_VMU_IMPORT_COMMIT:return 92;
        case KUI_SHELL_VMU_COLLECTION_LIST:return 93;
        case KUI_SHELL_VMU_COLLECTION_COPY_PREVIEW:return 94;
        case KUI_SHELL_VMU_COLLECTION_COPY_COMMIT:return 95;
        case KUI_SHELL_VMU_WIZARD_RUN:return 98;
        case KUI_SHELL_VMU_EMULATION_LOAD:return 99;
        case KUI_SHELL_VMU_EMULATION_SAVE:return 100;
        case KUI_SHELL_VMU_RENAME:return 101;
        case KUI_SHELL_VMU_GAME_CARD_DEFAULT:return 102;
        case KUI_SHELL_GD_CHECK:return 103;
        case KUI_SHELL_GD_DIRECT_BOOT:return 104;
        case KUI_SHELL_GD_VMU_INFO:return 105;
        case KUI_SHELL_GD_OPTIONS_LOAD:return 106;
        case KUI_SHELL_GD_REGION_SAVE:return 107;
        case KUI_SHELL_GAMES_FAVORITE:return 109;
        case KUI_SHELL_BROWSER_START:return 110;
        case KUI_SHELL_VMU_HISTORY_RUN:return 111;
        case KUI_SHELL_GAMES_EDIT_LOAD:return 112;
        case KUI_SHELL_GAMES_EDIT_SAVE:return 113;
        case KUI_SHELL_GAMES_JUMP:return 114;
        case KUI_SHELL_GAMES_IDENTITY_VERIFY:return 115;
        case KUI_SHELL_PROBLEM_REPORT:return 116;
        case KUI_SHELL_VMU_BACKUP_SAVES:return 118;
        case KUI_SHELL_DISC_CARDS_RUN:return 119;
        case KUI_SHELL_VMU_VIRTUAL_DELETE_PREVIEW:return 123;
        case KUI_SHELL_VMU_VIRTUAL_DELETE_COMMIT:return 124;
        case KUI_SHELL_VMU_CARD_LOAD:return 125;
        case KUI_SHELL_UPDATE_RUN:return 120;
        case KUI_SHELL_THEME_SCAN:return THEME_SCAN_WORK;
        case KUI_SHELL_THEME_PREVIEW:return THEME_PREVIEW_WORK;
        case KUI_SHELL_THEME_APPLY:return THEME_APPLY_WORK;
        case KUI_SHELL_THEME_CANCEL:return THEME_CANCEL_WORK;
        default: return 0;
    }
}
#endif

static unsigned controller_buttons(void) {
    maple_device_t *controller = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state = controller ? maple_dev_status(controller) : NULL;
    if(!state) return 0;
    unsigned buttons=state->buttons;
    int deadzone=48;
#ifdef KUI_SD_RUNTIME
    deadzone=(int)kui_system_stick_deadzone_value(&shell.system_saved);
#endif
    /* Only the main thread reads the controller. */
    static enum kui_ui_stick stick;
    stick=kui_ui_stick_direction(stick,state->joyx,state->joyy,deadzone);
    if(stick==KUI_UI_STICK_LEFT) buttons|=CONT_DPAD_LEFT;
    if(stick==KUI_UI_STICK_RIGHT) buttons|=CONT_DPAD_RIGHT;
    if(stick==KUI_UI_STICK_UP) buttons|=CONT_DPAD_UP;
    if(stick==KUI_UI_STICK_DOWN) buttons|=CONT_DPAD_DOWN;
#ifdef KUI_SD_RUNTIME
    if(state->ltrig>128) buttons|=KUI_BUTTON_MSTATS;
#else
    if(state->ltrig>128) buttons|=KUI_BUTTON_BOOT_LEFT;
#endif
    if(state->rtrig>128) buttons|=KUI_BUTTON_BENCH;
    return buttons;
}

#ifndef KUI_SD_RUNTIME
static unsigned boot_buttons(unsigned buttons) {
    unsigned out=0;
    if(buttons&CONT_DPAD_UP) out|=KUI_BOOT_UP;
    if(buttons&CONT_DPAD_DOWN) out|=KUI_BOOT_DOWN;
    if(buttons&(CONT_DPAD_LEFT|KUI_BUTTON_BOOT_LEFT)) out|=KUI_BOOT_LEFT;
    if(buttons&(CONT_DPAD_RIGHT|KUI_BUTTON_BENCH)) out|=KUI_BOOT_RIGHT;
    if(buttons&CONT_A) out|=KUI_BOOT_A;
    if(buttons&CONT_B) out|=KUI_BOOT_B;
    if(buttons&CONT_X) out|=KUI_BOOT_X;
    if(buttons&CONT_Y) out|=KUI_BOOT_Y;
    if(buttons&CONT_START) out|=KUI_BOOT_START;
    return out;
}
static unsigned boot_input_events(unsigned buttons,unsigned pressed,uint64_t now) {
    /* Repeat only vertical log navigation; boot and write actions remain
     * edge-triggered. This also runs while the synchronous loader owns main. */
    unsigned held=boot_ui.page==KUI_BOOT_LOG?
        buttons&(CONT_DPAD_UP|CONT_DPAD_DOWN):0;
    if(held!=boot_held_navigation) {
        boot_held_navigation=held;boot_repeat_at=now+400u;
    } else if(held && now>=boot_repeat_at) {
        pressed|=held;boot_repeat_at=now+80u;
    }
    if(pressed && (buttons&CONT_B)) pressed|=CONT_B;
    return boot_buttons(pressed);
}
static bool boot_cancelled(void) {
    unsigned buttons=controller_buttons();
    uint64_t now=timer_ms_gettime64();
    unsigned pressed=boot_input_events(buttons,buttons&~boot_attempt_previous,now);
    boot_attempt_previous=buttons;
    /* Busy input can only open/scroll the log or request Stop. It cannot
     * change transport, queue a worker, or start a second boot attempt. */
    (void)kui_boot_ui_input(&boot_ui,pressed,now,true,boot_worker_available);
    /* Sticky only for this attempt; retry resets it after B is released. */
    boot_attempt_cancelled=boot_attempt_cancelled || (buttons&CONT_B)!=0;
    mutex_lock(&lock);cancel_requested=boot_attempt_cancelled;mutex_unlock(&lock);
    if(now-boot_last_draw>=125u) draw_boot();
    return boot_attempt_cancelled;
}
#endif

#ifdef KUI_SD_RUNTIME
static bool update_boot_no_cancel(void) {return false;}
static const char *startup_selection_name(enum kui_update_boot_result result) {
    switch(result) {
    case KUI_UPDATE_BOOT_BASELINE:return "root baseline";
    case KUI_UPDATE_BOOT_PINNED:return "checked bank";
    case KUI_UPDATE_BOOT_CHAIN:return "checked GUI handoff";
    default:return "module loading blocked";
    }
}
static void startup_report_save_mounted(void) {
    /* No app worker exists yet. Keep chain predecessors as separate appended
     * records so the final GUI cannot erase the reason a bank was refused. */
    mutex_lock(&lock);
    const size_t limit=KUI_STARTUP_REPORT_RECORD_MAX;
    size_t used=(size_t)snprintf(report,limit,
        "\n--- K-UI startup %.12s ---\nScope: current GUI startup through version selection, before storage release.\n"
        "Entry: explicit checked GUI restart handoff.\n"
        "Earlier CD bootstrap/firmware logs are not carried across execution.\n",KUI_BUILD_ID);
    bool clipped=false;
    for(unsigned i=0;i<line_count;i++) {
        const char *line=log_row(i);
        size_t bytes=strlen(line);
        if(bytes+used+80u>=limit) {clipped=true;break;}
        memcpy(report+used,line,bytes);used+=bytes;report[used++]='\n';
    }
    used+=(size_t)snprintf(report+used,limit-used,"--- End startup record%s ---\n",
        clipped || log_truncated?" (RAM log truncated)":"");
    mutex_unlock(&lock);
    bool saved=kui_startup_report_append_mounted(report,used);
    kui_log("Startup report %s: /KUI/startup.txt",saved?"saved":"unavailable; startup continues");
}
static void update_boot_timing_save(uint64_t connected_at,uint64_t mounted_at,uint64_t selected_at,
    uint64_t started,uint64_t connect_started,enum kui_update_boot_result result) {
    /* The startup caller already owns this mount. Keep the last dispatcher's
     * timings outside software banks; a chained test GUI cannot overwrite it.
     * Reporting failure is diagnostic only and never changes selection. */
    char text[768];
    int bytes=snprintf(text,sizeof(text),
        "K-UI updater startup\nBuild: %.12s\nStorage: %s\n"
        "Display setup: %llu ms\nConnection: %llu ms\nMount: %llu ms\nVersion selection: %llu ms\n"
        "Before report: %llu ms\nResult: %u\nBank: %s\nGUI: %s\nFallback: %s\nNotice: %s\n",
        KUI_BUILD_ID,kui_storage_name(kui_storage_selected()),
        (unsigned long long)(connect_started-started),(unsigned long long)(connected_at-connect_started),
        (unsigned long long)(mounted_at-connected_at),
        (unsigned long long)(selected_at-mounted_at),(unsigned long long)(selected_at-started),
        (unsigned)result,update_boot_view.bank[0]?update_boot_view.bank:"root",
        update_boot_view.build[0]?update_boot_view.build:KUI_BUILD_ID,
        update_boot_view.fallback?"yes":"no",update_boot_view.notice);
    if(bytes<0 || (size_t)bytes>=sizeof(text))return;
    FIL file;
    if(f_open(&file,"0:/KUI/updater-startup.txt",FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)return;
    UINT written=0;
    bool saved=f_write(&file,text,(UINT)bytes,&written)==FR_OK && written==(UINT)bytes;
    if(saved)saved=f_sync(&file)==FR_OK;
    if(f_close(&file)!=FR_OK)saved=false;
    kui_log("Updater startup timings %s: /KUI/updater-startup.txt",saved?"saved":"unavailable");
}
static void update_boot_start(void) {
    uint64_t started=timer_ms_gettime64();
    struct kui_runtime_image image={0};FATFS fs;
    struct kui_update_handoff_context handoff={.payload_offset=UINT32_MAX};
    uintptr_t slot=(uintptr_t)kui_update_ram_handoff;
    if(slot>=KUI_RUNTIME_ADDRESS && slot-KUI_RUNTIME_ADDRESS<=KUI_RUNTIME_MAX_BYTES-KUI_UPDATE_HANDOFF_BYTES)
        handoff.payload_offset=(uint32_t)(slot-KUI_RUNTIME_ADDRESS);
    for(unsigned i=0;i<KUI_UPDATE_HANDOFF_BYTES;i++)handoff.wire[i]=kui_update_ram_handoff[i];
    for(unsigned i=16u;i<KUI_UPDATE_HANDOFF_BYTES;i++)kui_update_ram_handoff[i]=0;
    bool baseline=(controller_buttons()&CONT_B)!=0;
    kui_log("Startup: compiled %.12s; catalog=%u; baseline button=%s; RAM handoff=%s",
        KUI_BUILD_ID,(unsigned)kui_update_catalog_count(),baseline?"held":"released",
        kui_update_handoff_empty(handoff.wire,sizeof(handoff.wire),NULL)?"empty":"present/invalid");
    /* Keep normal boot artwork until the regular splash. Selection timings
     * and failures remain in the startup reports and eventual GUI notice;
     * this storage preflight needs no separate waiting screen. */
    kui_update_boot_block();
    /* The CD/previous GUI already pinned the boot device. Opening that exact
     * device avoids AUTO's extra probe mount/unmount before our own mount. */
    kui_sd_set_params(kui_storage_selected(),true);
    uint64_t connect_started=timer_ms_gettime64();
    struct kui_storage_session card={0};
    bool connected=!kui_storage_session_open_media(&card,true);
    uint64_t connected_at=timer_ms_gettime64();
    bool mounted=connected && kui_mount(&fs,kui_log);
    uint64_t mounted_at=timer_ms_gettime64();
    enum kui_update_boot_result result=KUI_UPDATE_BOOT_ERROR;
    if(mounted)result=baseline?
        kui_update_boot_baseline_handoff(KUI_BUILD_ID,kui_storage_selected(),&handoff,&image,&update_boot_view,kui_log,update_boot_no_cancel):
        kui_update_boot_read_handoff(KUI_BUILD_ID,kui_storage_selected(),&handoff,&image,&update_boot_view,kui_log,update_boot_no_cancel);
    else snprintf(update_boot_view.notice,sizeof(update_boot_view.notice),"Update storage unavailable; module loading blocked. Restart after checking SD.");
    uint64_t selected_at=timer_ms_gettime64();
    kui_log("Updater startup: connection=%llu ms mount=%llu ms selection=%llu ms",
        (unsigned long long)(connected_at-connect_started),(unsigned long long)(mounted_at-connected_at),
        (unsigned long long)(selected_at-mounted_at));
    bool safe_chain=false;
    if(result==KUI_UPDATE_BOOT_CHAIN) {
        uintptr_t stack;__asm__ __volatile__("mov r15,%0":"=r"(stack));
        uintptr_t source=(uintptr_t)image.data;uint32_t bytes=image.info.payload_bytes;
        safe_chain=!update_runtime_handoff_refusal(source,bytes,stack);
        if(!safe_chain) {
            kui_update_boot_block();result=KUI_UPDATE_BOOT_ERROR;
            snprintf(update_boot_view.notice,sizeof(update_boot_view.notice),"Update runtime handoff refused; module loading blocked. Hold B on restart.");
        }
    }
    kui_log("Startup selection: %s; transport=%s; bank=%s; build=%s; fallback=%s; elapsed=%llu ms",
        startup_selection_name(result),kui_storage_name(kui_storage_selected()),
        update_boot_view.bank[0]?update_boot_view.bank:"root",update_boot_view.build[0]?update_boot_view.build:KUI_BUILD_ID,
        update_boot_view.fallback?"yes":"no",(unsigned long long)(timer_ms_gettime64()-started));
    if(update_boot_view.notice[0])kui_log("Updates: %s",update_boot_view.notice);
    if(baseline && result==KUI_UPDATE_BOOT_BASELINE)kui_log("Updates: B selected the original baseline for this boot.");
    if(mounted)startup_report_save_mounted();
    if(mounted && (kui_update_handoff_empty(handoff.wire,sizeof(handoff.wire),NULL) ||
       result!=KUI_UPDATE_BOOT_PINNED))
        update_boot_timing_save(connected_at,mounted_at,selected_at,started,connect_started,result);
    bool released=!kui_storage_session_close(&card);
    kui_log("Updater startup: report/release=%llu ms total=%llu ms",
        (unsigned long long)(timer_ms_gettime64()-selected_at),
        (unsigned long long)(timer_ms_gettime64()-started));
    if(!released) {
        kui_update_boot_block();result=KUI_UPDATE_BOOT_ERROR;
        snprintf(update_boot_view.notice,sizeof(update_boot_view.notice),"Could not release update boot storage; restart after checking SD.");
        kui_log("Updates: %s",update_boot_view.notice);
    }
    if(result==KUI_UPDATE_BOOT_CHAIN && safe_chain) {
        arch_exec(image.data,image.info.payload_bytes);
        kui_update_boot_block();
        snprintf(update_boot_view.notice,sizeof(update_boot_view.notice),"Update runtime handoff refused; module loading blocked. Hold B on restart.");
        kui_log("Updates: %s",update_boot_view.notice);
    }
    kui_runtime_free(&image);
}
#endif
int main(void) {
    kui_storage_boot_begin();
#if KUI_MEASURE_PROGRAM
    kui_measure_mark(KUI_MEASURE_MAIN);
#endif
#ifdef KUI_SD_RUNTIME
    if(kui_update_bank_capability[8]!=1u || kui_update_engine_capability[8]!=KUI_UPDATE_ENGINE_CURRENT) return 1;
#endif
    ui_thread = thd_get_current();
    vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565);
    kui_log("Running " KUI_RELEASE_SHORT " " KUI_ROLE " build " KUI_BUILD_ID);
    kui_clock_start(kui_log);
    kui_log("Video: %ux%u %s %s, buffered",
        (unsigned)vid_mode->width, (unsigned)vid_mode->height,
        vid_mode->cable_type == CT_VGA ? "VGA" :
            (vid_mode->flags & VID_PAL ? "PAL" : "NTSC"),
        vid_mode->flags & VID_INTERLACE ? "interlaced" : "progressive");
#ifndef KUI_SD_RUNTIME
    kui_boot_ui_init(&boot_ui,timer_ms_gettime64());
    kui_log("CD menu: B stays here; X opens recovery; startup boot begins after 3 seconds.");
    kui_log(kui_storage_boot_from_card()?"Card boot: automatic loader override bypassed.":
        "CD autoboot: optional /KUI/boot.kui first; Start K-UI bypasses it.");
#if KUI_SCI2_BOOT
    kui_log("Choose Auto, SCIF, SCI2 or IDE/CF. Power off before swapping cards.");
#else
    kui_log("Choose Auto, SCIF, SCI or IDE/CF. A retries after inserting an SD card.");
    kui_log("Boot images are read-only. Built-in diagnostics label and confirm writes.");
#endif
#endif
    kui_log("Diagnostic code and fonts are loaded entirely in RAM.");
    kui_log("Replace boot CD with a known-good retail GD-ROM; close lid.");
#ifdef KUI_SD_RUNTIME
    kui_log("Diagnostics page: A disc samples; X SD test; Y save log.");
#elif KUI_BOOT_READONLY
    kui_log("Read only. Check optical drive or measure load time. No card writes.");
#else
    kui_log("Open Diagnostics for disc samples, storage write/read checks, or log saving.");
#endif
#if !KUI_BOOT_READONLY
    kui_log("Use a spare test card for write tests. No formatting; existing files preserved.");
#endif
#ifdef KUI_SD_RUNTIME
    /* Restore direct CD/root startup: the loaded physical GUI goes straight
     * to its original splash/chime lifecycle, with no version-selection
     * mount, rechain or diagnostic writes. Only an explicit checked RAM
     * restart needs the bank recipient's existing adoption/validation path. */
    uint8_t startup_handoff[KUI_UPDATE_HANDOFF_BYTES];
    for(unsigned i=0;i<KUI_UPDATE_HANDOFF_BYTES;i++)
        startup_handoff[i]=kui_update_ram_handoff[i];
    kui_update_boot_require_engine(KUI_UPDATE_ENGINE_CURRENT);
    if(kui_update_handoff_empty(startup_handoff,sizeof(startup_handoff),NULL)) {
        kui_update_boot_reset();
        snprintf(update_boot_view.build,sizeof(update_boot_view.build),"%.12s",KUI_BUILD_ID);
    } else update_boot_start();
    kui_system_settings_default(&system_current);system_pending=system_current;
    kui_music_init(kui_log);kui_disc_identity_init(&disc_identity);
    /* The owner, 26 December 2026: not the same first song at every start.
     * The clock differs from start to start; the timer covers a clock whose
     * battery is flat. No card or disc is read for this. */
    kui_music_first_song(((uint32_t)rtc_boot_time()*2654435761u^(uint32_t)timer_us_gettime64())|1u);
    kui_disc_identity_park(&disc_identity);disc_snapshot=disc_identity;
    safe_video_boot=(controller_buttons()&CONT_Y)!=0;
    kui_settings_default(&settings_current);
    settings_pending = settings_current;
    kui_shell_init(&shell, &settings_current);
#if KUI_SCI2_STORAGE_GUI
    shell.sci2_check_available=true;
#if KUI_SCI2_SPECIAL_GUI
    shell.sci2_native_check=true;
#endif
#endif
    theme_init();
    shell.theme_catalog=&theme_catalog;
    kui_shell_set_system_preferences(&shell,&system_current);
    kui_destination_default(destination_current);
    snprintf(settings_note,sizeof(settings_note),"Loading preferences from storage...");
    pending = 27; busy = true; splash_active=true;
    splash_deadline=timer_ms_gettime64()+3000;
    kui_log("K-UI launcher: Disc Ripper, VMU, Memory, Network, Settings, Diagnostics, GD Play and Music.");
    kui_log("B skips the startup splash/chime. Home Y cycles menu music volume/off.");
    kui_log("Ripper: A new dump (confirm), X resume latest matching disc, Y verify.");
    kui_log("B returns home while idle; during work it stops and checkpoints.");
    kui_log("New dumps use game-named folders in /Games; duplicates get a number.");
    kui_log("Home/Ripper L/R: previous/next song. Ripper Start: Advanced, destination and settings.");
    kui_log("Newly inserted GD-ROM titles appear while idle; the drive stays ready for 45 seconds.");
    kui_log("The boot disc stays stopped; disc apps start the drive when requested.");
    kui_log("System Settings: video, memory display and menu music. Hold Y on runtime start for safe video.");
    kui_log("Reports say if a dump matches Redump/TOSEC (copy data/known-dumps/*.db to KUI/).");
    kui_log("Capture defaults: CRC32, no automatic readback. Y Verify rereads saved files.");
    kui_log("Saved preferences apply first; explicit /KUI/bench.cfg keys override them.");
#if KUI_SCI2_SPECIAL_GUI
    kui_log("Capture and Resume save reports. Local Verify is read only. Wait for READY.");
#else
    kui_log("Capture/Resume/Verify auto-save a report after ending. Wait for READY.");
#endif
    kui_log("Diagnostics R trigger: isolated benchmarks from /KUI/bench.cfg.");
    kui_log("The screen redraws 2x a second while working, which frees CPU (ui_hz=full: off).");
#elif KUI_SCI2_BOOT
#if !KUI_BOOT_READONLY
    kui_log("Pick a source before writing. A confirms and B requests Stop.");
    kui_log("Bench uses /KUI/bench.cfg on that device. Only success auto-saves.");
#endif
#else
    kui_log("Configured benchmarks use /KUI/bench.cfg; B stops safely.");
    kui_log("Bench SD sections write temporary test files; results auto-save to SD.");
    kui_log("Full capture is available in the updated SD runtime.");
#endif
    /* Code, fonts and assets are already in RAM. Show the boot screen before
     * the bounded STOP; no worker or app can own the drive at this point. Do
     * not read the boot disc merely to populate the optional idle title. */
#ifdef KUI_SD_RUNTIME
    settings_operation(false,true);
#else
    draw_boot();
#endif
#if KUI_MEASURE_PROGRAM
    kui_measure_mark(KUI_MEASURE_PICTURE);
#endif
    (void)kui_disc_stop();
#if KUI_MEASURE_PROGRAM
    kui_measure_mark(KUI_MEASURE_STOP);
#endif
    kui_vmu_lcd_startup();
#if KUI_MEASURE_PROGRAM
    kui_measure_mark(KUI_MEASURE_VMU);
#endif
    /* A slow STOP must not consume the interval in which input can cancel
     * automatic startup, nor expire the chime before its worker starts. */
#ifdef KUI_SD_RUNTIME
    splash_deadline=timer_ms_gettime64()+3000;
#else
    kui_boot_ui_init(&boot_ui,timer_ms_gettime64());
#endif
    kthread_attr_t attrs = {.stack_size = KUI_IO_WORKER_STACK_BYTES, .label = "kui-io"};
    kthread_t *io_worker=thd_create_ex(&attrs,worker,NULL);
#ifndef KUI_SD_RUNTIME
    boot_worker_available=io_worker!=NULL;
#endif
    if(!io_worker) {
#ifdef KUI_SD_RUNTIME
        kui_log("Unable to start I/O worker; reset console");
        for(;;) {draw_shell();thd_sleep(100);}
#else
        kui_log("Diagnostic worker unavailable; boot, recovery, tools and log viewing remain available.");
        snprintf(boot_notice,sizeof(boot_notice),"Diagnostics unavailable; boot and recovery still work.");
#endif
    }
#if KUI_MEASURE_PROGRAM
    /* Started from the card only. As a disc this is just the boot menu. */
    if(boot_worker_available && kui_storage_boot_from_card()) {
        boot_ui.autoboot_until=0;
        boot_ui.page=KUI_BOOT_LOG;boot_ui.return_page=KUI_BOOT_HOME;
        mutex_lock(&lock);
        pending=KUI_MEASURE_ACTION;busy=true;cancel_requested=false;ui_hz_busy=2;
        mutex_unlock(&lock);
    }
#endif
#ifdef KUI_SD_RUNTIME
    kui_memory_log("runtime ready");
    memory_valid=kui_memory_snapshot(&memory_status);
    uint64_t next_memory_sample=timer_ms_gettime64()+1000;
#endif
    unsigned previous = 0;
    uint64_t last_draw = 0;
    bool was_busy = false;
#ifdef KUI_SD_RUNTIME
    unsigned seen_settings_generation = 0, seen_destination_generation = 0;
    unsigned seen_system_generation=0,seen_vmu_generation=0,seen_music_listing=0;
    unsigned seen_clock_generation=0,seen_vmu_backups=0,seen_vmu_restore=0;
    unsigned seen_storage_test=0,seen_storage_history=0;
    unsigned seen_vmu_delete=0,seen_vmu_copy=0,seen_cd_audio=0,seen_vmu_image=0;
    unsigned seen_vmu_virtual_delete=0,seen_vmu_card=0;
    unsigned seen_games_listing=0,seen_games_detail=0,seen_games_launch_result=0;
    unsigned seen_games_selection=0;
    unsigned seen_files_listing=0,seen_files_preview=0,seen_files_result=0,seen_files_picture=0;
    unsigned seen_wifi_generation=0,seen_vmu_bulk=0,seen_vmu_import=0;
    unsigned seen_browser_generation=0,seen_problem_report_generation=0;
    unsigned seen_vmu_history_generation=0,seen_games_edit_generation=0;
    unsigned seen_vmu_collection=0,seen_vmu_collection_copy=0,seen_vmu_wizard=0,seen_vmu_emulation=0;
    unsigned seen_vmu_game_info=0,seen_disc_vmu_info=0,seen_disc_region=0;
    unsigned seen_disc_cards=0;
    unsigned seen_update=0;
    bool startup_routed=false;
    unsigned held_navigation = 0;
    uint64_t repeat_at = 0;
    struct kui_ui_screenshot screenshot={0};
    /* When the running job is a plain Games page turn: when it was queued,
     * whether that was in this pass of the loop, and whether it has
     * published something not yet painted (ui_rate.h). */
    uint64_t quiet_job_started=0;
    bool quiet_job_queued=false,quiet_changed=false;
#endif
    for(;;) {
        unsigned buttons = controller_buttons();
        unsigned pressed = buttons & ~previous;
        previous = buttons;
#ifdef KUI_SD_RUNTIME
        const unsigned navigation = CONT_DPAD_UP | CONT_DPAD_DOWN | CONT_DPAD_LEFT | CONT_DPAD_RIGHT;
        unsigned held = buttons & navigation;
        uint64_t input_at = timer_ms_gettime64();
        bool games_ui_changed=false;
        enum kui_shell_action vmu_virtual_refresh=KUI_SHELL_NONE;
        publish_music_if_ready();
        mutex_lock(&lock);
        if(!busy) quiet_job_started=0;
        if(theme_accept_result()) {last_draw=0;games_ui_changed=true;}
        if(receipt_published) {
            kui_shell_set_recent(&shell,&capture_summary,&receipt_result,capture_mode,capture_outcome);
            receipt_published=false;
        }
        if(repair_new_copy_created) {
            repair_new_copy_created=false;
            if(shell.recovery_operation==KUI_PICK_NEW_COPY)shell.recovery_operation=KUI_PICK_RESUME_COPY;
        }
        if(splash_active && input_at>=splash_deadline) {splash_active=false;last_draw=0;}
        if(seen_settings_generation != settings_generation) {
            kui_shell_set_preferences(&shell, &settings_current);
            seen_settings_generation = settings_generation;
        }
        if(seen_destination_generation != destination_generation) {
            if(destination_result == 1) kui_shell_set_destination(&shell, destination_current);
            else if(destination_result == 2) kui_shell_set_listing(&shell, &destination_listing);
            else kui_shell_destination_error(&shell, destination_note);
            seen_destination_generation = destination_generation;
        }
        if(seen_system_generation!=system_generation) {
            if(system_ok) {
                kui_shell_set_system_preferences(&shell,&system_current);
                kui_menu_sound_config(system_current.menu_sounds,system_current.music_volume);
                if(applied_video!=system_current.video_mode) apply_video(system_current.video_mode);
            } else if(video_awaiting_save) {
                safe_video_boot=video_prior_safe;apply_video(video_prior_mode);
                snprintf(system_note,sizeof(system_note),"Save not confirmed. Previous video mode restored.");
            }
            video_awaiting_save=false;
            seen_system_generation=system_generation;
        }
        if(seen_vmu_generation!=vmu_generation) {
            kui_shell_set_vmu(&shell,vmu_page_pending,&vmu_snapshot);seen_vmu_generation=vmu_generation;
        }
        if(seen_vmu_image!=vmu_image_generation) {
            kui_shell_set_vmu_image(&shell,vmu_image_path_pending,vmu_image_page_pending,&vmu_image_snapshot);
            seen_vmu_image=vmu_image_generation;
        }
        if(seen_vmu_card!=vmu_card_generation) {
            kui_shell_set_vmu_card(&shell,vmu_card_result_generation,&vmu_card_result);
            seen_vmu_card=vmu_card_generation;
        }
        if(seen_vmu_virtual_delete!=vmu_virtual_generation) {
            vmu_virtual_refresh=kui_shell_set_vmu_virtual_delete(&shell,vmu_virtual_result_generation,
                vmu_virtual_committed,vmu_virtual_ready,vmu_virtual_users,&vmu_virtual_status);
            seen_vmu_virtual_delete=vmu_virtual_generation;
        }
        if(seen_vmu_bulk!=vmu_bulk_generation) {
            kui_shell_set_vmu_copy_all(&shell,vmu_bulk_source_result,vmu_bulk_destination_result,
                vmu_bulk_commit_result,&vmu_bulk_snapshot);seen_vmu_bulk=vmu_bulk_generation;
        }
        if(seen_vmu_import!=vmu_import_generation) {
            kui_shell_set_vmu_import(&shell,vmu_import_path_result,vmu_import_request_result,
                vmu_import_commit_result,&vmu_import_snapshot);seen_vmu_import=vmu_import_generation;
        }
        if(seen_music_listing!=music_listing_generation) {
            kui_shell_set_music_listing(&shell,&music_listing);
            seen_music_listing=music_listing_generation;
        }
        if(seen_games_listing!=games_listing_generation) {
            if(games_result_restore)(void)kui_shell_set_games_found_rows(&shell,&games_listing,games_result_epoch,
                games_result_offset,games_result_view,games_result_selected);
            else (void)kui_shell_set_games_rows(&shell,&games_listing,games_result_epoch,
                games_result_offset,games_result_view);
            seen_games_listing=games_listing_generation;
            games_ui_changed=true;
        }
        if(seen_games_selection!=games_selection_generation) {
            kui_shell_set_games_selection(&shell,&games_selection_loaded);
            seen_games_selection=games_selection_generation;
        }
        if(games_tiles_changed) {games_tiles_changed=false;games_ui_changed=true;}
        if(games_art_source_ready) {
            kui_shell_set_games_art_source(&shell,games_art_source_active,games_art_source_ok);
            games_art_source_ready=false;games_ui_changed=true;
        }
        if(games_art_result_ready) {
            if(kui_shell_set_games_art(&shell,&games_art_published,&games_art_result)) {
                if(games_art_result.cover) memcpy(games_cover_pixels,games_cover_staging,sizeof(games_cover_pixels));
                games_ui_changed=true;
            }
            games_art_result_ready=false;
        }
        if(games_layout_result_ready) {
            if(kui_shell_set_games_layout_saved(&shell,games_layout_result_generation,games_layout_result_view,
               games_layout_result_ok,games_layout_result_ok?"Layout saved.":"Layout save not confirmed; current layout stays active."))
                games_ui_changed=true;
            games_layout_result_ready=false;
        }
        if(games_flow_ready) {
            if(kui_shell_set_games_flow_rows(&shell,&games_flow_rows,games_flow_result_epoch,games_flow_result_page))
                games_ui_changed=true;
            games_flow_ready=false;
        }
        if(seen_files_result!=files_result_generation) {
            kui_shell_set_files_status(&shell,&files_result);seen_files_result=files_result_generation;
        }
        if(seen_files_listing!=files_listing_generation) {
            kui_shell_set_files_listing(&shell,&files_listing_result);seen_files_listing=files_listing_generation;
        }
        if(seen_files_preview!=files_preview_generation) {
            kui_shell_set_files_preview(&shell,&files_preview_result);seen_files_preview=files_preview_generation;
        }
        if(shell.space_want) space_view_locked();
        if(seen_files_picture!=files_picture_generation) {
            kui_shell_set_files_picture(&shell,&files_picture_result);seen_files_picture=files_picture_generation;
        }
        if(seen_wifi_generation!=wifi_generation) {
            kui_shell_set_wifi(&shell,&wifi_view);seen_wifi_generation=wifi_generation;
        }
        if(seen_browser_generation!=browser_generation) {
            kui_shell_browser_status(&shell,&browser_snapshot);seen_browser_generation=browser_generation;
        }
        if(seen_problem_report_generation!=problem_report_generation) {
            kui_shell_problem_report_status(&shell,&problem_report_snapshot);
            seen_problem_report_generation=problem_report_generation;
        }
        if(seen_vmu_history_generation!=vmu_history_result_generation) {
            kui_shell_set_vmu_history(&shell,vmu_history_result_id,&vmu_history_result_request,&vmu_history_result);
            seen_vmu_history_generation=vmu_history_result_generation;
        }
        shell.games_media_readable=games_media_readable;
        shell.games_media_saved=games_media_saved;
        if(games_report_ready) {
            games_report_ready=false;
            kui_shell_set_media_details(&shell.games_media_details,games_report_request,games_report_result,&games_report_page);
            games_ui_changed=true;
        }
        if(games_media_notice_ready) {
            games_media_notice_ready=false;
            snprintf(shell.games_media_notice,sizeof(shell.games_media_notice),"%.99s",games_media_status.message);
            games_ui_changed=true;
        }
        if(seen_games_edit_generation!=games_edit_result_generation) {
            kui_shell_set_games_edit(&shell,games_edit_result_request,games_edit_result_path,
                &games_edit_result,games_edit_result_ok,games_edit_result_notice);
            seen_games_edit_generation=games_edit_result_generation;
        }
        if(seen_games_detail!=games_detail_generation) {
            kui_shell_set_games_detail(&shell,&games_detail);
            kui_shell_set_game_launch_settings(&shell,games_detail.path,
                games_detail_launch_found?&games_detail_launch_settings:NULL,games_detail_launch_loaded);
            /* Opened from the list and launch-ready: continue to the launch
             * screen exactly as the details page's A does. */
            if(kui_shell_games_detail_arrived(&shell)==KUI_SHELL_VMU_GAME_INFO && !busy) vmu_game_info_request_start();
            seen_games_detail=games_detail_generation;
            games_ui_changed=true;
        }
        if(seen_games_launch_result!=games_launch_result_generation) {
            kui_shell_game_launch_saved(&shell,games_launch_result_path,games_launch_saved);
            seen_games_launch_result=games_launch_result_generation;
            games_ui_changed=true;
        }
        if(seen_clock_generation!=clock_generation) {
            kui_shell_set_clock(&shell,clock_valid?&clock_snapshot:NULL,clock_note);
            seen_clock_generation=clock_generation;
        }
        if(seen_storage_test!=storage_test_generation) {
            kui_shell_set_storage_test_result(&shell,&storage_test_result);
            seen_storage_test=storage_test_generation;
        }
        if(seen_storage_history!=storage_history_generation) {
            kui_shell_set_storage_test_history(&shell,&storage_test_history);
            seen_storage_history=storage_history_generation;
        }
        if(seen_vmu_backups!=vmu_backups_generation) {
            kui_shell_set_vmu_backups_result(&shell,vmu_backups_result,&vmu_backups);
            seen_vmu_backups=vmu_backups_generation;
        }
        if(seen_vmu_collection!=vmu_collection_generation) {
            kui_shell_set_vmu_collection(&shell,vmu_collection_request_result,&vmu_collection_snapshot);
            seen_vmu_collection=vmu_collection_generation;
        }
        if(seen_disc_region!=disc_region_generation) {
            kui_shell_set_disc_region(&shell,disc_region_result,disc_region_enabled,disc_region_ok,disc_region_note);
            seen_disc_region=disc_region_generation;
        }
        if(seen_disc_vmu_info!=disc_vmu_info_generation) {
            kui_shell_set_disc_vmu_cards(&shell,disc_vmu_info_request_result,&disc_vmu_info_snapshot);
            seen_disc_vmu_info=disc_vmu_info_generation;
        }
        if(seen_disc_cards!=disc_cards_generation) {
            kui_shell_set_disc_cards(&shell,&disc_cards_snapshot);seen_disc_cards=disc_cards_generation;
        }
        if(seen_update!=update_generation) {
            kui_shell_set_update(&shell,&update_snapshot);seen_update=update_generation;
        }
        if(seen_vmu_game_info!=vmu_game_info_generation) {
            kui_shell_set_game_vmu_cards(&shell,vmu_game_info_request_result,&vmu_game_info_snapshot);
            seen_vmu_game_info=vmu_game_info_generation;
        }
        if(seen_vmu_collection_copy!=vmu_collection_copy_generation) {
            kui_shell_set_vmu_collection_copy(&shell,vmu_collection_copy_source_result,
                vmu_collection_copy_page_result,vmu_collection_copy_selected_result,vmu_collection_copy_all_result,
                vmu_collection_copy_request_result,vmu_collection_copy_commit_result,&vmu_collection_copy_snapshot);
            seen_vmu_collection_copy=vmu_collection_copy_generation;
        }
        if(seen_vmu_restore!=vmu_restore_generation) {
            kui_shell_set_vmu_restore_preview(&shell,&vmu_snapshot);
            seen_vmu_restore=vmu_restore_generation;
        }
        if(seen_vmu_wizard!=vmu_wizard_generation) {
            kui_shell_set_vmu_wizard(&shell,&vmu_wizard_snapshot);
            seen_vmu_wizard=vmu_wizard_generation;
        }
        if(seen_vmu_emulation!=vmu_emulation_generation) {
            kui_shell_set_vmu_emulation_full(&shell,vmu_emulation_result,vmu_emulation_enabled,vmu_emulation_slot,
                vmu_emulation_ok,vmu_emulation_stopped,vmu_emulation_note);
            seen_vmu_emulation=vmu_emulation_generation;
        }
        if(vmu_tools_warm_ready) {
            if(!shell.vmu_emulation_generation) {
                shell.vmu_emulation_enabled=vmu_tools_preference.enabled;
                shell.vmu_emulation_slot=vmu_tools_preference.slot;shell.vmu_emulation_known=true;
            }
            vmu_tools_warm_ready=false;
        }
        if(shell.vmu_emulation_background && shell.vmu_emulation_generation==vmu_tools_preference.generation) {
            kui_shell_set_vmu_emulation_full(&shell,vmu_tools_preference.generation,vmu_tools_preference.enabled,
                vmu_tools_preference.slot,vmu_tools_preference.ok,false,NULL);
            last_draw=0;
        }
        if(seen_vmu_delete!=vmu_delete_generation) {
            kui_shell_set_vmu_delete_preview(&shell,&vmu_snapshot);seen_vmu_delete=vmu_delete_generation;
        }
        if(seen_vmu_copy!=vmu_copy_generation) {
            kui_shell_set_vmu_copy_preview(&shell,&vmu_snapshot);seen_vmu_copy=vmu_copy_generation;
        }
        if(seen_cd_audio!=cd_audio_generation) {
            kui_shell_set_cd_audio(&shell,&cd_audio_snapshot);seen_cd_audio=cd_audio_generation;
        }
        enum kui_shell_action requested=KUI_SHELL_NONE;
        enum kui_shell_page page_before_input=shell.page;
        if(startup_finished && !splash_active && !busy && !startup_routed) {
            startup_routed=true;
            requested=kui_shell_open_startup(&shell,system_current.startup_app);
            if(shell.page==KUI_SHELL_VMU_TOOLS) kui_shell_vmu_tools_enter(&shell);
            /* Populate read-only lists through the storage worker. A save,
             * rip or VMU write always needs an explicit controller action. */
            if(shell.page==KUI_SHELL_VMU) {
                vmu_slot_pending=shell.vmu_slot;vmu_page_pending=shell.vmu_page;
                vmu_selected_pending=shell.vmu_selected;pending=16;
            } else if(shell.page==KUI_SHELL_MUSIC) {
                snprintf(music_path_pending,sizeof(music_path_pending),"%s",shell.music_path);
                music_offset_pending=0;music_paging_pending=false;pending=23;
            }
            if(pending) {busy=true;cancel_requested=false;ui_hz_busy=2;}
            last_draw=0;
        }
        if(!busy && requested==KUI_SHELL_NONE) requested=kui_shell_games_continue(&shell);
        if(video_preview && input_at>=video_deadline) {
            video_preview=false;shell.video_trial=false;
            safe_video_boot=video_prior_safe;apply_video(video_prior_mode);
            shell.system_draft.video_mode=system_current.video_mode;
            system_feedback=KUI_SYSTEM_NOTICE;
            snprintf(system_note,sizeof(system_note),"Video reverted after 10 seconds.");
        }
        /* UI-thread ownership: worker snapshots are copied under lock before
         * controller dispatch, then stay immutable while this thread draws. */
        shell.salvage_dashboard=recovery_dashboard;
        bool flow_moved=kui_shell_games_flow_tick(&shell,input_at);
        if(flow_moved && !kui_shell_games_flow_animating(&shell))games_ui_changed=true;
        /* Resolve deferred edges against the page after worker results.
         * Capture still owns the last completed frame, before shell input. */
        if(kui_ui_screenshot_poll(&screenshot,buttons,&pressed,&held,KUI_BUTTON_MSTATS|KUI_BUTTON_BENCH,
                CONT_Y,CONT_B,shell.page,busy)) {screenshot_request();last_draw=0;}
        if(splash_active || vmu_virtual_refresh!=KUI_SHELL_NONE)screenshot.pending=0;
        unsigned edges=pressed; /* real new presses, without repeat steps */
        pressed=kui_ui_navigation_repeat_configured(held,pressed,&held_navigation,&repeat_at,input_at,
            kui_system_repeat_delay_ms(&shell.system_saved),kui_system_repeat_interval_ms(&shell.system_saved));
        pressed=kui_ui_action_over_repeat(pressed,edges,navigation);
        /* Preserve Stop/cancel priority even if B was held before an A edge. */
        pressed=kui_ui_back_priority(pressed,edges,buttons,CONT_B);
        if(splash_active) {if(pressed&CONT_B) {startup_skip=true;splash_active=false;last_draw=0;}}
        else if(requested==KUI_SHELL_NONE) {
            requested=vmu_virtual_refresh!=KUI_SHELL_NONE?vmu_virtual_refresh:
                kui_shell_input(&shell,shell_buttons(pressed),busy);
            /* A key that changes which rows Card space shows gets them
             * before this pass paints and before the next key. */
            if(shell.space_want) space_view_locked();
            if(pressed && !busy && startup_finished)
                kui_menu_sound_play(pressed&CONT_A?KUI_MENU_SOUND_CONFIRM:KUI_MENU_SOUND_MOVE);
        }
        if(page_before_input!=shell.page) games_ui_changed=true;
        if(page_before_input==KUI_SHELL_VMU_COLLECTION && shell.page!=page_before_input)
            vmu_collection_clear_pending=true;
        games_layout_request_update(requested);
        if(startup_finished) {
            struct kui_games_selection last;
            if(kui_shell_games_selection(&shell,&last) && !kui_games_selection_equal(&last,&games_selection_requested)) {
                games_selection_requested=last;++games_selection_request;games_selection_deadline=input_at+750u;
            }
        }
        if(requested==KUI_SHELL_PREVIEW_VIDEO && !busy) {
            video_prior_safe=safe_video_boot;video_prior_mode=applied_video;
            safe_video_boot=false;
            apply_video(shell.system_draft.video_mode);
            video_preview=true;shell.video_trial=true;video_deadline=input_at+10000;
        }
        if(requested==KUI_SHELL_CANCEL_VIDEO) {
            video_preview=false;shell.video_trial=false;
            safe_video_boot=video_prior_safe;apply_video(video_prior_mode);
            shell.system_draft.video_mode=system_current.video_mode;
            system_feedback=KUI_SYSTEM_NOTICE;
            snprintf(system_note,sizeof(system_note),"Video reverted. Other edits are not saved.");
        }
        if(requested==KUI_SHELL_CONFIRM_VIDEO && video_preview) {
            video_preview=false;shell.video_trial=false;video_awaiting_save=true;
            requested=KUI_SHELL_SAVE_SYSTEM;
        }
        if(requested == KUI_SHELL_STOP) cancel_requested = true;
        if(cd_drive_owned && !busy && (requested==KUI_SHELL_MUSIC_NEXT || requested==KUI_SHELL_MUSIC_PREVIOUS)) {
            unsigned count=cd_audio_snapshot.count,index=0;
            while(index<count && cd_audio_snapshot.tracks[index].number!=cd_audio_snapshot.current) ++index;
            if(count) {
                if(index==count) index=0;
                index=(index+count+(requested==KUI_SHELL_MUSIC_PREVIOUS?-1:1))%count;
                shell.cd_audio=cd_audio_snapshot;shell.cd_selected=index;
                requested=KUI_SHELL_CD_PLAY;
            }
        }
        if(cd_drive_owned && requested==KUI_SHELL_MUSIC_STOP) requested=KUI_SHELL_CD_STOP;
        if(requested==KUI_SHELL_VMU_GAME_INFO && !busy) vmu_game_info_request_start();
        /* Settings opens a draft from the confirmed snapshot. Retry SD
         * only if the initial settings read never succeeded. */
        if(requested==KUI_SHELL_LOAD_SYSTEM && system_loaded) {
            system_feedback=KUI_SYSTEM_NOTICE;system_note[0]=0;
            requested=KUI_SHELL_NONE;
        }
        unsigned action = worker_action(requested);
        if(drive_reset_required && (action==1 || (action>=4 && action<=7) || action==22 || action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY || action==103 || action==104 || action==105 || action==119 || (action>=46 && action<=53))) {
            snprintf(capture_message,sizeof(capture_message),
                "Drive reset required. Reboot, then Resume the partial dump.");
            if(action==119) disc_cards_failure(shell.disc_cards_request.generation,false,
                "Drive reset required. Use System Tools > Restart.");
            if(action>=46 && action<=48) {
                salvage_defer_pending=false;
                salvage_trial_pending=false;
                salvage_read_trial_pending=false;
                salvage_speed_probe_pending=false;
                salvage_diagnostic_pending=KUI_SALVAGE_DIAGNOSTIC_NONE;
                shell.salvage_diagnostic_requested=KUI_SALVAGE_DIAGNOSTIC_NONE;
                shell.salvage_speed_probe_requested=false;
                shell.salvage_trial_requested=shell.salvage_trial_result=false;
                shell.salvage_read_trial_requested=false;
                salvage_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(salvage_status.message,sizeof(salvage_status.message),"Drive reset required. Use System Tools > Restart.");
            }
            if(action==KUI_WORK_RESUME_COPY || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY) {scan_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(scan_status.message,sizeof(scan_status.message),"Drive reset required. Use System Tools > Restart.");}
            if(action==103 || action==104 || action==105) {
                probe_status=(struct kui_app_status){.complete=true,.errors=1};
                snprintf(probe_status.message,sizeof(probe_status.message),"Drive reset required. Use System Tools > Restart.");
                if(action==105) disc_vmu_info_failure(shell.games_vmu_generation,probe_status.message);
            }
            if(action>=49 && action<=53) {
                cd_audio_snapshot.poisoned=true;
                snprintf(cd_audio_snapshot.message,sizeof(cd_audio_snapshot.message),"Drive reset required. Use System Tools > Restart.");
                ++cd_audio_generation;
            }
            action=0;
        }
        if(is_capture_action(action) && !destination_ready && !shell.capture_network &&
           !(action!=4 && shell.capture_job[0])) {
            capture_summary = (struct kui_capture_stats){0};
            capture_status = (struct kui_capture_progress){0};
            capture_outcome = KUI_SHELL_OUTCOME_FAILED;
            kui_shell_destination_error(&shell, "Destination unavailable. Start > Destination to choose a folder.");
            action = 0;
        }
        if(action==76 && !busy) {
            if(kui_shell_game_launch_settings(&shell,&games_launch_settings_pending))
                snprintf(games_launch_path_pending,sizeof(games_launch_path_pending),"%s",shell.games_selected_path);
            else {
                kui_shell_game_launch_saved(&shell,shell.games_selected_path,false);
                action=0;
            }
        }
        if(action && !busy) {
            /* Main is the sole frame owner. Free before exposing pending to
             * the worker; drawing cannot reallocate it while this job is busy. */
            shell_frame_release_for_action(action);
            if(action==KUI_GAMES_ART_SOURCE_SAVE_JOB)
                games_art_source_pending=shell.games_art_preference==KUI_GAMES_ART_DISC_FIRST?
                    KUI_GAMES_ART_DOWNLOADED_FIRST:KUI_GAMES_ART_DISC_FIRST;
            if(action==KUI_GAMES_MEDIA_DETAILS_JOB) {
                games_report_ready=false;
                games_report_request=shell.games_media_details.request;
                games_report_cursor=shell.games_media_details.cursor;
            }
            if(action==KUI_GAMES_MEDIA_DOWNLOAD_JOB || action==KUI_GAMES_MEDIA_VIEW_JOB) {
                kui_shell_media_job(&shell,&games_media_pending);
                games_media_manual=requested==KUI_SHELL_MEDIA_OPEN_MANUAL;
                games_media_readable=false;
                if(action==KUI_GAMES_MEDIA_DOWNLOAD_JOB)games_media_saved=false;
                games_media_changed_ms=timer_ms_gettime64();
                games_media_status=(struct kui_app_status){0};
                snprintf(games_media_status.message,sizeof(games_media_status.message),"%s",
                    games_media_pending.retry_failed?"Reading last scan results...":
                    action==KUI_GAMES_MEDIA_DOWNLOAD_JOB?"Starting scan...":"Opening media...");
            } else if(action>=THEME_SCAN_WORK && action<=THEME_CANCEL_WORK) {
                theme_pending=shell.theme_draft;theme_request_pending=shell.theme_generation;
            }
            if(action==126u) {
                /* Use the selection shown on screen, including after leaving options. */
                update_snapshot=shell.update;
                update_restart_generation=shell.update_request.generation;update_restart_ready=false;
                update_snapshot.generation=update_restart_generation;update_snapshot.stage=KUI_SHELL_UPDATE_RESULT;
                update_snapshot.status=(struct kui_app_status){0};
                snprintf(update_snapshot.status.message,sizeof(update_snapshot.status.message),"Reading and validating the selected K-UI runtime...");
                ++update_generation;
            }
            if(action==KUI_SCI2_CHECK_JOB) sci2_check_status=(struct kui_app_status){0};
            if(action>=68 && action<=71) {
                sci_async_status=(struct kui_app_status){0};
                snprintf(sci_async_status.message,sizeof(sci_async_status.message),"%s",
                    action==71?"Locating /KUI/runtime.kui, then reading 1 MiB with each reader...":
                    action==70?"Preparing 16 baselines, then 60 seconds of reads with the screen updating...":
                    action==69?"Preparing 16 baselines, then 60 seconds of varied reads...":
                    "Preparing baseline, then slow and fast read trials...");
            }
            if(action==65) {
                storage_test_running=true;
                storage_test_pending=shell.storage_test_request;
                storage_test_progress=(struct kui_storage_test_progress){.preset=storage_test_pending.preset};
                snprintf(storage_test_progress.phase,sizeof(storage_test_progress.phase),"Preparing");
            }
            if(action==67) storage_baseline_pending=shell.storage_test_baseline_id;
            if(action == 10 || action == 11) {
                strcpy(destination_pending, shell.browse_path);
                destination_offset = shell.browser_page * KUI_DEST_PAGE_SIZE;
            }
            if(is_capture_action(action)) {
                strcpy(capture_destination,shell.destination);
                bool recent=requested==KUI_SHELL_VERIFY_RECENT;
                strcpy(capture_job_pending,recent?shell.recent_job:kui_shell_capture_job(&shell));
                strcpy(capture_label_pending,shell.capture_folder_label);
                capture_network_pending=!recent && shell.capture_network;
                capture_cd_toc_pending=recent?shell.recent_receipt.cd:shell.capture_cd_toc;
                receipt_pending=recent?shell.recent_receipt:(struct kui_capture_receipt){0};
                receipt_pending.guarded=recent;
            }
            if(action == 9) settings_pending = shell.draft;
            if(action==14) system_pending=shell.system_draft;
            if(action==13 || action==14) {
                system_feedback=KUI_SYSTEM_PENDING;
                snprintf(system_note,sizeof(system_note),"%s",action==14?"Saving system settings...":"Loading system settings...");
            }
            if((action>=16 && action<=18) || action==83 || action==118) {
                vmu_slot_pending=shell.vmu_slot;vmu_page_pending=shell.vmu_page;
                vmu_selected_pending=shell.vmu_selected;
                vmu_snapshot.status=(struct kui_app_status){0};
            }
            if(action==KUI_WORK_SCAN || action==KUI_WORK_RESUME_COPY || action==KUI_WORK_REREAD || action==KUI_WORK_IN_PLACE || action==KUI_WORK_NEW_COPY) {
                /* Consume New only after creation. Preparation failures retain
                 * it, while stopped created work uses Resume on this page. */
                for(unsigned i=0;i<KUI_PICK_COUNT;++i)
                    if(kui_shell_pickers[i].action==requested) shell.recovery_operation=(enum kui_shell_picker)i;
                repair_in_place_pending=action==KUI_WORK_IN_PLACE;
                repair_new_copy_pending=action==KUI_WORK_NEW_COPY;
                repair_new_copy_created=false;
                repair_saved_identity_pending=shell.repair_saved_identity;
                repair_passes_pending=shell.salvage_passes;
                recovery_cd_pending=shell.capture_cd_toc;
                repair_attempts_pending=shell.saved.retry_limit?shell.saved.retry_limit:10u;
                snprintf(scan_path_pending,sizeof(scan_path_pending),"%s",shell.browse_path);
                scan_status=(struct kui_app_status){0};
            }
            if(action==31) {
                /* list_backups retains the total only on a page turn. */
                vmu_backup_paging_pending=shell.backups.total!=0;
                vmu_backup_page_pending=shell.backup_page;vmu_backups_request=shell.backup_generation;
                snprintf(vmu_backup_focus,sizeof(vmu_backup_focus),"%s",shell.backup_focus);
                vmu_backups.status=(struct kui_app_status){0};
            }
            if(action==32 || action==33) {
                vmu_slot_pending=shell.restore_slot;
                snprintf(vmu_restore_path_pending,sizeof(vmu_restore_path_pending),"%s",shell.restore_path);
                vmu_snapshot.status=(struct kui_app_status){0};
            }
            if(action>=37 && action<=40) {
                vmu_slot_pending=shell.vmu_slot;vmu_page_pending=shell.vmu_page;
                vmu_selected_pending=shell.vmu_selected;vmu_copy_slot_pending=shell.vmu_copy_slot;
                vmu_snapshot.status=(struct kui_app_status){0};
            }
            if(action>=46 && action<=48) {
                recovery_cd_pending=shell.capture_cd_toc;
                salvage_passes_pending=shell.salvage_passes;
                salvage_drive_pending=shell.salvage_drive_options;
                salvage_trial_pending=action==48 && shell.salvage_trial_requested;
                salvage_read_trial_pending=action==48 && shell.salvage_read_trial_requested;
                salvage_speed_probe_pending=shell.salvage_speed_probe_requested;
                salvage_diagnostic_pending=action==48?shell.salvage_diagnostic_requested:KUI_SALVAGE_DIAGNOSTIC_NONE;
                if(salvage_diagnostic_pending!=KUI_SALVAGE_DIAGNOSTIC_NONE)
                    salvage_trial_pending=salvage_read_trial_pending=salvage_speed_probe_pending=false;
                shell.salvage_diagnostic_requested=KUI_SALVAGE_DIAGNOSTIC_NONE;
                shell.salvage_speed_probe_requested=false;
                shell.salvage_trial_requested=false;
                shell.salvage_read_trial_requested=false;
                salvage_verify_pending=shell.salvage_verify_files;
                salvage_defer_pending=requested==KUI_SHELL_SALVAGE_RESUME_DEFER;
                salvage_path_pending[0]=0;
                salvage_status=(struct kui_app_status){0};
            }
            if(action>=49 && action<=53) cd_track_pending=shell.cd_selected<shell.cd_audio.count?
                shell.cd_audio.tracks[shell.cd_selected].number:0;
            if((action>=41 && action<=43) || action==87 || action==88) maintenance_status=(struct kui_app_status){0};
            if(action==87 || action==88)
                memcpy(maintenance_compare_path_pending,shell.system_compare_path,sizeof(maintenance_compare_path_pending));
            if(action==89 || action==90) {
                vmu_slot_pending=shell.vmu_slot;vmu_copy_slot_pending=shell.vmu_copy_slot;
                vmu_bulk_snapshot=shell.vmu_copy_all;vmu_bulk_snapshot.slot=vmu_slot_pending;vmu_bulk_snapshot.copy_ready=false;
                vmu_bulk_snapshot.status=(struct kui_app_status){0};
            }
            if(action==91 || action==92) {
                memcpy(vmu_import_path_pending,shell.vmu_import_path,sizeof(vmu_import_path_pending));
                vmu_import_request_pending=shell.vmu_import_generation;
                vmu_import_snapshot=shell.vmu_import;vmu_import_snapshot.import_ready=false;
                vmu_import_snapshot.status=(struct kui_app_status){0};
            }
            if(action==93 || action==101) {
                vmu_collection_page_pending=shell.vmu_collection_page;
                vmu_collection_total_pending=shell.vmu_collection.total;
                vmu_collection_request_pending=shell.vmu_collection_generation;
                vmu_collection_snapshot=shell.vmu_collection;
                vmu_collection_snapshot.status=(struct kui_app_status){0};
            }
            if(action==101) {
                memcpy(vmu_name_path_pending,shell.vmu_name_path,sizeof(vmu_name_path_pending));
                memcpy(vmu_name_label_pending,shell.vmu_name_label,sizeof(vmu_name_label_pending));
                memcpy(vmu_name_identity_pending,shell.vmu_name_identity,sizeof(vmu_name_identity_pending));
            }
            if(action==102) {
                vmu_game_default_pending=shell.games_vmu_selection;
                vmu_game_default_clear_pending=shell.games_vmu_default_clear;
                vmu_game_default_generation=shell.games_vmu_generation;
            }
            if(action==98) {
                vmu_wizard_pending=shell.vmu_wizard_request;
                vmu_wizard_snapshot=shell.vmu_wizard;
                vmu_wizard_snapshot.status=(struct kui_app_status){0};
            }
            if(action==119) {
                disc_cards_pending=shell.disc_cards_request;disc_cards_snapshot=shell.disc_cards;
                disc_cards_snapshot.status=(struct kui_app_status){0};
            }
            if(action==120) {
                update_pending=shell.update_request;update_snapshot=shell.update;
                update_snapshot.status=(struct kui_app_status){0};
            }
            if(action==99 || action==100 || action==106) {
                vmu_emulation_request=shell.vmu_emulation_generation;
                vmu_emulation_requested=shell.vmu_emulation_requested;
                vmu_emulation_slot_requested=shell.vmu_emulation_slot_requested;
                vmu_emulation_slot_change=shell.vmu_emulation_slot_change;
            }
            if(action==94 || action==95) {
                vmu_slot_pending=shell.vmu_slot;vmu_page_pending=shell.vmu_page;
                vmu_selected_pending=shell.vmu_selected;
                vmu_collection_copy_all_pending=shell.vmu_collection_copy_all;
                vmu_collection_copy_request_pending=shell.vmu_collection_copy_generation;
                vmu_collection_copy_snapshot=shell.vmu_collection_copy;
                vmu_collection_copy_snapshot.slot=vmu_slot_pending;vmu_collection_copy_snapshot.page=vmu_page_pending;
                vmu_collection_copy_snapshot.copy_ready=false;
                vmu_collection_copy_snapshot.status=(struct kui_app_status){0};
            }
            if(action>=84 && action<=86) {
                memcpy(vmu_image_path_pending,shell.vmu_image_path,sizeof(vmu_image_path_pending));
                vmu_image_page_pending=shell.vmu_image_page;vmu_image_selected_pending=shell.vmu_image_selected;
                vmu_image_snapshot=shell.vmu_image;vmu_image_snapshot.page=vmu_image_page_pending;
                vmu_image_snapshot.status=(struct kui_app_status){0};
            }
            if(action==123 || action==124) {
                vmu_virtual_request_pending=shell.vmu_virtual_delete_request;
                vmu_virtual_request_generation=shell.vmu_virtual_delete_generation;
                vmu_virtual_status=(struct kui_app_status){0};
                snprintf(vmu_virtual_status.message,sizeof(vmu_virtual_status.message),"%s",
                    action==123?"Checking selected card and save...":"Deleting the confirmed selection...");
            }
            if(action==125) {
                vmu_card_pending=shell.vmu_card;vmu_card_request_generation=shell.vmu_card_generation;
            }
            if(action==35) clock_pending=shell.clock_draft;
            if(action==23 || action==24) {
                snprintf(music_path_pending,sizeof(music_path_pending),"%s",
                    action==23?shell.music_path:shell.music_selected_path);
                music_offset_pending=shell.music_page*KUI_MUSIC_PLAYER_ROWS;
                music_paging_pending=shell.music_paging;
                player_status=(struct kui_app_status){0};
            }
            if(action==54 || action==55 || action==57 || action==58 || action==79 || action==109 || action==114 || action==121 || action==122) {
                snprintf(games_path_pending,sizeof(games_path_pending),"%s",
                    action==54 || action==109 || action==114?shell.games_path:shell.games_selected_path);
                games_offset_pending=shell.games_page*KUI_GAMES_ROWS;
                games_reader_pending=shell.games_retail_reader;
                games_patches_pending=shell.games_launch_patches;
                games_vmu_selection_pending=shell.games_vmu_selection;
            }
            if(action==121 || action==122) {
                games_reader_pending=KUI_RETAIL_READER_STANDARD;
                games_patches_pending=(struct kui_game_ram_patches){0};
                games_vmu_selection_pending=(struct kui_vmu_game_selection){0};
            }
            if(action==58 || action==121 || action==122)snprintf(games_activity_root_pending,sizeof(games_activity_root_pending),"%s",shell.games_path);
            if(action==109) {
                snprintf(games_favorite_path_pending,sizeof(games_favorite_path_pending),"%s",shell.games_favorite_path);
                snprintf(games_favorite_group_pending,sizeof(games_favorite_group_pending),"%s",shell.games_favorite_group);
            }
            if(action==106 || action==107) {
                disc_region_request=shell.gd_region_generation;disc_region_requested=shell.gd_region_requested;
            }
            if(action==105) disc_vmu_info_request_pending=shell.games_vmu_generation;
            if(action==104) {
                disc_vmu_launch_pending=shell.gd_vmu_launch;
                games_vmu_selection_pending=disc_vmu_launch_pending?shell.games_vmu_selection:(struct kui_vmu_game_selection){0};
            }
            if(action==55) {games_codec_pending=shell.games_launch_codec;games_codec_override_pending=shell.games_codec_override;}
            if(action==54 || action==109 || action==114) {
                games_view_pending=shell.games_view;games_epoch_pending=shell.games_generation;
                games_filter_pending=shell.games_filter;
                games_query_pending=shell.games_query;games_query_pending.activity=shell.games_filter;
                games_jump_pending=shell.games_jump;
                games_jump_step_pending=shell.games_jump_step;games_jump_from_pending=shell.games_jump_from;
            }
            if(action==54 || action==109 || action==114) {
                games_refresh_pending=shell.games_refresh;
                snprintf(games_group_pending,sizeof(games_group_pending),"%s",shell.games_group);
            }
            if(action==54 || action==109 || action==114) {
                snprintf(games_seek_pending,sizeof(games_seek_pending),"%s",shell.games_seek_name);
                games_seek_request=shell.games_seek;
            }
            if(action>=60 && action<=63) {
                files_request_pending=shell.files_request;
                files_job_pending=shell.files_job;
                files_game_pending[0]=0;
                if(shell.files_from_games && files_job_pending.op==KUI_FILES_OP_DELETE)
                    snprintf(files_game_pending,sizeof(files_game_pending),"%s",shell.games_edit_path);
                if(action==62) files_totals_pending=shell.files_preview;
                memcpy(space_marks_pending,shell.space_marks,sizeof(space_marks_pending));
                space_generation_pending=shell.space_generation;
                if(action==63) memcpy(files_picture_pending,shell.files_picture.path,sizeof(files_picture_pending));
                files_status=(struct kui_app_status){0};
            }
            if(action==24) files_music=shell.page==KUI_SHELL_FILES;
            if(action==64) {
                ftp_status=(struct kui_ftp_status){0};
                snprintf(ftp_status.message,sizeof(ftp_status.message),"Starting");
                ftp_seen=true;
            }
            if(action==110) {
                browser_options_pending=shell.browser_options;
                memset(&browser_snapshot,0,sizeof(browser_snapshot));browser_snapshot.state=KUI_BROWSER_STARTING;
                browser_snapshot.port=browser_options_pending.port;
                snprintf(browser_snapshot.message,sizeof(browser_snapshot.message),"Starting SD browser...");
                ++browser_generation;
            }
            if(action==111) {
                vmu_history_pending=shell.vmu_history_request;
                vmu_history_request_pending=shell.vmu_history_generation;
            }
            if(action==112 || action==113 || action==115) {
                games_edit_pending=shell.games_edit;games_edit_request_pending=shell.games_edit_generation;
                snprintf(games_edit_root_pending,sizeof(games_edit_root_pending),"%s",shell.games_edit_root);
                snprintf(games_edit_path_pending,sizeof(games_edit_path_pending),"%s",shell.games_edit_path);
                snprintf(games_edit_group_pending,sizeof(games_edit_group_pending),"%s",shell.games_edit_group);
            }
            if(action==116) {
                problem_report_options_pending=shell.problem_report_options;
                report_idle_cost_locked();
                problem_report_freeze_locked();
                memset(&problem_report_snapshot,0,sizeof(problem_report_snapshot));
                snprintf(problem_report_snapshot.status.message,sizeof(problem_report_snapshot.status.message),"Exporting problem report...");
                ++problem_report_generation;
            }
            if((action>=72 && action<=75) || action==77 || action==78) {
                wifi_request_pending=shell.wifi_request;
                wifi_request_pending.action=action==72?KUI_WIFI_REFRESH:action==73?KUI_WIFI_JOIN:
                    action==74?KUI_WIFI_FORGET:action==75?KUI_WIFI_BAND:
                    action==77?KUI_WIFI_UPDATE_CHECK:KUI_WIFI_UPDATE;
                /* The password lives only in the job now. */
                memset(shell.wifi_request.password,0,sizeof(shell.wifi_request.password));
                if(action==77 || action==78) {
                    wifi_view.working=true;
                    wifi_view.failed=false;
                    wifi_view.firmware_ready=false;
                    wifi_view.firmware_updating=action==78;
                    wifi_view.firmware_committing=false;
                    wifi_view.firmware_done=wifi_view.firmware_total=0;
                    snprintf(wifi_view.message,sizeof(wifi_view.message),"%s",action==77?
                        "Checking the Wi-Fi firmware image on the card":"Preparing Wi-Fi firmware update");
                    ++wifi_generation;
                }
            }
            if(action==79) {
                probe_status=(struct kui_app_status){0};
                snprintf(probe_status.message,sizeof(probe_status.message),"Reading executable, checking its package and preparing the launch map...");
            }
            if(action==103 || action==104 || action==105) {
                probe_status=(struct kui_app_status){0};
                snprintf(probe_status.message,sizeof(probe_status.message),"Checking native GD boot bytes...");
                probe_launch_disc=action==104;probe_launch_failed=false;
            }
            if(action==56 || action==57 || action==58 || action==121 || action==122) {
                probe_status=(struct kui_app_status){0};
                snprintf(probe_status.message,sizeof(probe_status.message),"%s",action==121?
                    "Preparing Phantasy Star II with the shared VC2 card...":action==122?
                    "Preparing Shining Force with the shared VC2 card...":action==58?
                    "Preparing selected game launch...":action==57?
                    "Mapping selected image and reading reference samples...":
                    "Preparing resident probe and SD map...");
                probe_launch_disc=false;probe_launch_failed=false;
            }
            if(action==19) memory_test_status=(struct kui_app_status){0};
            if(action==20 || action==45) network_test_status=(struct kui_app_status){0};
            if(action == 8 || action == 9)
                snprintf(settings_note, sizeof(settings_note), "%s", action == 8 ?
                    "Loading preferences from storage..." : "Saving preferences to SD...");
            if(action==56 || action==57 || action==58 || action==104 || action==121 || action==122)
                kui_smash_launch_timing_request(action==58 || action==121 || action==122,input_at);
            pending = action; busy = true; cancel_requested = false; shell.scroll = 0;
            ui_hz_busy = 2;
            /* Only a page turn that keeps its page on screen: not a first
             * listing, folder, refresh, favorite, letter jump or Flow edge. */
            quiet_job_started=action==54 && shell.games_turning && !shell.games_folder_turn &&
                !shell.games_refresh && !shell.games_seek && !shell.games_flow_edge_pending?input_at:0;
            quiet_job_queued=quiet_job_started!=0;
            if(is_capture_action(action)) {
                kui_capture_display_start(&capture_display,
                    disc_snapshot.state==KUI_DISC_IDENTITY_READY?disc_snapshot.title:NULL);
                observing_capture=true;
                capture_status = (struct kui_capture_progress){0};
                capture_summary = (struct kui_capture_stats){0};
                capture_outcome = KUI_SHELL_OUTCOME_NONE;
                capture_mode=action==22?KUI_CAPTURE_RESUME:(enum kui_capture_mode)(action-4);
                rate_at = rate_bytes = 0; rate_kib = 0;
#if KUI_SCI2_RIPPER
                sci2_progress=false;
                memset(rip_frames,0,sizeof(rip_frames));
                if(!report_blocked) report_notice[0]=0;
#endif
                capture_message[0]=0;phase_started_ms=progress_updated_ms=input_at;
            }
        }
        if(theme_restore_needed && startup_finished && !busy && !pending &&
           !boot_ready && !probe_launch_ready && !update_restart_ready) {
            theme_pending=theme_saved_bundle.settings;theme_request_pending=0;
            pending=THEME_RESTORE_WORK;busy=true;cancel_requested=false;
            theme_restore_needed=false;ui_hz_busy=2;
        }
        if(theme_picker_update_locked(input_at)) {last_draw=0;games_ui_changed=true;}
        struct kui_shell_games_art_key art_key;
        bool art_wanted=!busy && kui_shell_games_art_key(&shell,&art_key);
        if(art_wanted) {
            games_art_requested=art_key;
            games_art_entry=shell.games_listing.entries[art_key.row];
            bool loading=!games_art_done_valid || !kui_shell_games_art_same(&games_art_done,&art_key);
            if(shell.games_art_loading!=loading) games_ui_changed=true;
            shell.games_art_loading=loading;
        } else shell.games_art_loading=false;
        games_art_request_valid=art_wanted;
        bool flow_motion=kui_shell_games_flow_animating(&shell);
        bool hover_eligible=art_wanted && !buttons && !flow_motion && !shell.games_turning &&
            !shell.games_rows_stale && !shell.games_flow_edge_pending &&
            !shell.confirm_games_identity && !shell.confirm_restart && !games_idle_blocked_locked() &&
            !cd_drive_owned && !screenshot_frame_pending;
        bool view_changed=games_ui_changed;
        if(games_hover_update_locked(hover_eligible?&art_key:NULL,input_at)) games_ui_changed=true;
        bool is_busy = busy, cd_owned=cd_drive_owned;
        if(games_media_view_ready && !kui_shell_media_page(&shell))cancel_requested=true;
        bool open_media=games_media_view_ready && !cancel_requested && kui_shell_media_page(&shell);
        if(open_media) {games_media_view_ready=false;games_media_view_active=true;}
        mutex_unlock(&lock);
        if(open_media) {
            char notice[sizeof(shell.games_media_notice)]={0};
            (void)kui_media_view(games_media_view_path,games_media_view_fallback,games_media_manual,
                kui_log,notice,sizeof(notice),shell_frame_prepare(false));
            mutex_lock(&lock);
            games_media_view_active=false;
            snprintf(shell.games_media_notice,sizeof(shell.games_media_notice),"%s",notice);
            mutex_unlock(&lock);
            shell_frame_ready=shell_frame_fingerprint_valid=false;
            previous=controller_buttons();held_navigation=0;last_draw=0;
            continue;
        }
        if(requested==KUI_SHELL_MUSIC_NEXT && !cd_owned) music_step(1);
        if(requested==KUI_SHELL_MUSIC_PREVIOUS && !cd_owned) music_step(-1);
        if(requested==KUI_SHELL_MUSIC_STOP) {
            mutex_lock(&lock);music_requested=-1;++music_request_generation;
            player_status=(struct kui_app_status){.complete=true,.passed=true,.message="Playback stopped."};
            mutex_unlock(&lock);
            kui_music_pause();publish_music();
        }
        mutex_lock(&lock);bool exiting=boot_ready && !screenshot_frame_pending && !screenshot_writing;mutex_unlock(&lock);
        if(exiting) kui_gd_play_boot();
        mutex_lock(&lock);
        bool restart_kui=update_restart_ready && !screenshot_frame_pending && !screenshot_writing;
        mutex_unlock(&lock);
        if(restart_kui) {
            uintptr_t stack;__asm__ __volatile__("mov r15,%0":"=r"(stack));
            uintptr_t source=(uintptr_t)update_restart_image.data;size_t bytes=update_restart_image.info.payload_bytes;
            const char *refusal=update_runtime_handoff_refusal(source,bytes,stack);
            bool cancelled=kui_cancelled();
            if(!refusal && !cancelled)arch_exec(update_restart_image.data,(uint32_t)bytes);
            if(!refusal && !cancelled)refusal="K-UI runtime handoff unexpectedly returned";
            kui_log("Restart K-UI refused: %s",cancelled?"cancelled":refusal);
            kui_runtime_free(&update_restart_image);kui_update_boot_reload_abort();
            update_restart_failure(cancelled,cancelled?"Restart K-UI stopped; current GUI retained.":refusal);
            mutex_lock(&lock);update_restart_ready=false;mutex_unlock(&lock);
            shell.page=KUI_SHELL_UPDATES;shell.scroll=0;
        }
        mutex_lock(&lock);
        bool launch_probe=probe_launch_ready && !screenshot_frame_pending && !screenshot_writing;
        bool probe_failed=probe_launch_failed,launch_disc=probe_launch_disc;
        probe_launch_failed=false;
        mutex_unlock(&lock);
        if(probe_failed) {shell.page=probe_handoff_failure_page(launch_disc);shell.scroll=0;}
        if(launch_probe) {
            uintptr_t stack;
            __asm__ __volatile__("mov r15,%0" : "=r"(stack));
            uintptr_t source=(uintptr_t)probe_image.data;
            size_t length=probe_image.info.payload_bytes;
            /* arch_exec copies forward to low RAM and executes its trampoline
             * on main's stack. High resident relocation occurs only afterwards. */
            const char *refusal=probe_handoff_refusal(source,length,stack,launch_disc,probe_image.data);
            bool cancelled=kui_cancelled();
            if(!refusal && !cancelled) arch_exec(probe_image.data,(uint32_t)length);
            if(!refusal && !cancelled) refusal="Game handoff unexpectedly returned";
            if(launch_disc) {
                struct kui_app_status result=disc_handoff_refusal_status(refusal,cancelled,source,length,stack);
                disc_launch_progress(&result);
                kui_log("Physical disc handoff refused: %s; source=%08" PRIXPTR " bytes=%lu stack=%08" PRIXPTR,
                    cancelled?"cancelled":refusal,source,(unsigned long)length,stack);
            }
            kui_runtime_free(&probe_image);
            if(!launch_disc) kui_log("Games handoff refused: %s",cancelled?"cancelled":refusal);
            mutex_lock(&lock);probe_launch_ready=false;mutex_unlock(&lock);
            shell.page=probe_handoff_failure_page(launch_disc);shell.scroll=0;
        }
        if(requested == KUI_SHELL_MSTATS) {
            kui_memory_log("L trigger");kui_music_log_stats("L trigger");shell.scroll=0;
        }
        if(timer_ms_gettime64() >= next_memory_sample) {
            memory_valid = kui_memory_snapshot(&memory_status); next_memory_sample = timer_ms_gettime64() + 1000;
        }
#else
        /* Only the main thread updates menu state. A CD worker has no idle
         * peripheral activity, and busy remains set until its cleanup ends. */
        uint64_t input_at=timer_ms_gettime64();
        unsigned menu_input=boot_input_events(buttons,pressed,input_at);
        mutex_lock(&lock);bool working=busy;mutex_unlock(&lock);
        if(was_busy && !working)
            snprintf(boot_notice,sizeof(boot_notice),"Operation finished. View Log for the result.");
        enum kui_boot_action requested=kui_boot_ui_input(&boot_ui,menu_input,
            input_at,working,boot_worker_available);
#if KUI_SCI2_BOOT
        if(!working && kui_boot_storage_halted()) {
            snprintf(boot_notice,sizeof(boot_notice),"Storage halted. Power off. %.36s",kui_sci2_failure());
            requested=KUI_BOOT_NONE;
        }
#endif
        if(requested==KUI_BOOT_STOP) {
            mutex_lock(&lock);if(busy) cancel_requested=true;mutex_unlock(&lock);
        } else if(requested==KUI_BOOT_RUNTIME || requested==KUI_BOOT_RECOVERY ||
                  requested==KUI_BOOT_TOOLS || requested==KUI_BOOT_MEASURE ||
                  requested==KUI_BOOT_AUTOBOOT) {
            mutex_lock(&lock);
            bool claimed=!busy && !pending && !(buttons&CONT_B);
            if(claimed) {busy=true;cancel_requested=false;ui_hz_busy=2;}
            mutex_unlock(&lock);
            if(claimed) {
                enum kui_boot_mode mode=requested==KUI_BOOT_RECOVERY?KUI_BOOT_MODE_RECOVERY:
                    requested==KUI_BOOT_TOOLS?KUI_BOOT_MODE_TOOLS:
                    requested==KUI_BOOT_AUTOBOOT?kui_boot_autostart_mode(kui_storage_boot_from_card()):
                    KUI_BOOT_MODE_NORMAL;
                boot_ui.autoboot_until=0;boot_attempt_cancelled=false;
                boot_attempt_previous=controller_buttons();boot_held_navigation=0;
                bool measure=requested==KUI_BOOT_MEASURE;
                boot_draw_us=0;boot_draw_count=0;
                if(measure) {
                    boot_ui.page=KUI_BOOT_LOG;boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;
                    boot_ui.scroll=boot_ui.log_column=0;
                }
                snprintf(boot_notice,sizeof(boot_notice),"Reading selected boot image...");
                kui_log("%s boot: %s from %s",kui_storage_boot_from_card()?"Card":"CD",
                    requested==KUI_BOOT_RECOVERY?"recovery":requested==KUI_BOOT_TOOLS?"card tools":
                    measure?"measure runtime":mode==KUI_BOOT_MODE_AUTOBOOT?"optional loader/runtime":"runtime",
                    kui_storage_name(boot_ui.transport));
                draw_boot();
                enum kui_runtime_result result=measure?kui_bootstrap_measure(boot_ui.transport,boot_cancelled):
                    kui_bootstrap_start(boot_ui.transport,mode,boot_cancelled);
                /* Successful handoff never returns. Failed/cancelled attempts
                 * release storage before the menu permits another action. */
                mutex_lock(&lock);busy=false;cancel_requested=false;ui_hz_busy=KUI_OPT_UI_FULL;mutex_unlock(&lock);
                if(measure) {
                    kui_log("Boot screen: %u redraws, %" PRIu64 " ms drawing/waiting",boot_draw_count,boot_draw_us/1000u);
                    kui_log("Load measurement: %s; runtime was not started",kui_runtime_result_name(result));
                    snprintf(boot_notice,sizeof(boot_notice),"Measurement finished. B returns to Diagnostics.");
                    boot_ui.page=KUI_BOOT_LOG;boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;
                    boot_ui.selected=4;boot_ui.scroll=boot_ui.log_column=0;
                } else {
#if KUI_SCI2_BOOT
                    snprintf(boot_notice,sizeof(boot_notice),"%s. A retries. Power off before swapping cards.",
#else
                    snprintf(boot_notice,sizeof(boot_notice),"%s. Insert/check the card, then press A to retry.",
#endif
                        kui_runtime_result_name(result));
                    boot_ui.page=KUI_BOOT_HOME;boot_ui.selected=requested==KUI_BOOT_AUTOBOOT?0u:
                        (unsigned)requested-(unsigned)KUI_BOOT_RUNTIME;
                }
                previous=controller_buttons();boot_held_navigation=0;last_draw=0;was_busy=false;
            }
        } else {
#if KUI_BOOT_READONLY
            unsigned action=requested==KUI_BOOT_PROBE?1u:0u;
#else
            unsigned action=requested==KUI_BOOT_PROBE?1u:requested==KUI_BOOT_WRITE_TEST?2u:
                requested==KUI_BOOT_SAVE_LOG?3u:requested==KUI_BOOT_BENCH?7u:0u;
#if KUI_SCI2_BOOT
            if(action>1 && boot_ui.transport==KUI_STORAGE_AUTO) {
                snprintf(boot_notice,sizeof(boot_notice),"Choose a source with Left/Right before writing.");
                action=0;
            }
#endif
#endif
            if(action && boot_worker_available) {
                mutex_lock(&lock);
                if(!busy && !pending && !(buttons&CONT_B)) {
                    kui_sd_set_params(boot_ui.transport,true);
                    pending=action;busy=true;cancel_requested=false;ui_hz_busy=2;
                    boot_ui.scroll=boot_ui.log_column=0;
                    boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;boot_ui.page=KUI_BOOT_LOG;
                }
                mutex_unlock(&lock);
            }
        }
        mutex_lock(&lock);bool is_busy=busy;mutex_unlock(&lock);
#endif
        /* Idle controls on every shell page run independently of the 33 ms
         * redraw cadence. Busy: at most ui_hz_busy redraws per
         * second, plus one at each start and end so the screen is never stale
         * about what state it is in. The controller is polled every loop either
         * way, so B still stops an operation whatever the cap. Keyed on when
         * the last draw happened, not on a precomputed deadline, so a cap that
         * changes mid-operation (the bench changes it between passes) applies at
         * once instead of waiting out the schedule the old value set. */
        unsigned hz = ui_hz_busy;
        uint64_t t = timer_ms_gettime64();
#ifdef KUI_SD_RUNTIME
        bool menu_drew=false;
        /* A plain Games page turn is not shown as an operation for its first
         * KUI_UI_QUIET_JOB_MS: nothing is painted for it, what it publishes
         * is held, and when it ends the new page is painted once. One that
         * lasts longer gets the ordinary start frame then. Not while the
         * screen still shows an earlier operation. A pending video-quiet
         * request below still gets its frame.
         * What is unpainted in the pass that queues the turn came from the
         * job before it (a held direction that repeats just as a turn ends),
         * so it is painted in that pass. Held for the new turn, it would be
         * held again by each turn that follows in the same way. The same
         * holds for a shown turn: its busy cap would skip that page, so
         * what it publishes in a pass that does not paint is remembered.
         * The end of a hover clip is not such work, and view_changed is
         * without it: the press that queues the turn took the clip down, and
         * the page under it is painted once, when the turn ends. */
        bool quiet=!was_busy && kui_ui_quiet_job(is_busy,quiet_job_started,t);
        bool owed=quiet_job_queued && (view_changed || quiet_changed);
        bool hold=quiet && !owed;
        quiet_job_queued=false;
        bool shown=is_busy && !quiet;
        bool changed=!hold && (pressed || games_ui_changed || quiet_changed);
        bool due = kui_ui_menu_flow_redraw_due(flow_motion,shown,was_busy,hz,
            changed,t,last_draw);
        /* An unchanged idle screen is checked at this cadence but repainted
         * only for these events, a changed view or the 1 s refresh. */
        bool force_draw = changed || flow_motion || shown!=was_busy;
        if(hold && !flow_motion) due=false;
        if(owed) due=true;
        quiet_changed=(hold || (shown && quiet_job_started && !due)) && (quiet_changed || games_ui_changed);
#else
        bool shown=is_busy;
        bool due = kui_ui_redraw_due(is_busy,was_busy,hz,t,last_draw);
#endif
        was_busy = shown;
#ifdef KUI_SD_RUNTIME
        mutex_lock(&lock);
        uint32_t quiet_generation;bool quiet_pending,quiet_skipped;
        due=kui_sci_video_quiet_draw_due(&sci_video_quiet,due,&quiet_generation,&quiet_pending,&quiet_skipped);
        if(quiet_skipped) last_draw=t;
        mutex_unlock(&lock);
#endif
        if(due) {
#ifdef KUI_SD_RUNTIME
            menu_drew=draw_shell_frame(force_draw);
            if(quiet_pending) {
                /* This is the sole drawing thread. Complete every store queue
                 * write from this and prior frames before releasing the worker.
                 * This handoff adds no IRQ mask around drawing or sq_wait. */
                sq_wait();
                mutex_lock(&lock);
                (void)kui_sci_video_quiet_ack(&sci_video_quiet,quiet_generation);
                mutex_unlock(&lock);
            }
#else
            draw_boot();
#endif
#ifdef KUI_SD_RUNTIME
            /* Short Flow motion uses start-to-start pacing; static idle
             * screens still leave a full polling interval after painting. */
            last_draw=kui_ui_menu_frame_timestamp(is_busy,flow_motion,t,timer_ms_gettime64());
#else
            last_draw = t;
#endif
        }
#ifdef KUI_SD_RUNTIME
        if(quiet) thd_sleep(KUI_UI_QUIET_JOB_POLL_MS);
        else thd_sleep(kui_ui_menu_wait_ms(is_busy,menu_drew));
#else
        thd_sleep(33);
#endif
    }
}
