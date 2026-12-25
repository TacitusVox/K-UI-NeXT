/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/games_media.h"
#include "kui/core.h"
#include "kui/internet_extra.h"
#include "kui/artwork_cleanup.h"
#include "kui/media_scan_report.h"
#include "kui/games_covers.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include "kui/games_media_storage.h"
#if KUI_SCI2_NETWORK_GUI
#include "games_scan_storage.h"
#include "../dreamcast/sci2_session.h"
#include "kui/media.h"
#endif
#include "kui/media_download.h"
#include "kui/internet.h"
#include "kui/internet_cover.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum manual_status { MANUAL_UNCHECKED, MANUAL_READABLE, MANUAL_PDF, MANUAL_GUIDE, MANUAL_MISSING };

struct batch {
    const struct kui_games_media_job *job;
    struct kui_artwork_batch checked_art;
    struct kui_manual_batch books;
    struct kui_media_history history;
    unsigned reused,consolidated;
    uint64_t reclaimed_bytes;
    const char *asset;
    struct kui_media_report_writer *report;
    struct kui_internet *session;
    const struct kui_media_game *preview;
    const char *sample;
    char current[104],first_unmatched[KUI_DEST_NAME_CAP];
    char adapter[40];
    char connection_problem[128],failed_asset[KUI_APP_LINE_CAP],failed_site[KUI_APP_LINE_CAP];
    unsigned skipped_connections,consecutive_connections,retry_kind;
    char attempt[104];
    unsigned unavailable[3],us_manuals,loose_bins,guides,gone,changed;
    enum kui_media_reason missing_reason[3];
    unsigned covers_removed,previews_removed;
    bool cover_cleanup_pending,preview_cleanup_pending,local_copy;
    bool requested_connection,refresh_artwork,started_game,cover_changed,saved_list;
    const char *last_asset;
    unsigned last_ms;
#if KUI_SCI2_NETWORK_GUI
    bool read_retry, late_write;
    const char *storage_asset;
#endif
    struct kui_app_status *out;
    kui_log_fn log;
    kui_cancel_fn cancel;
    kui_app_progress_fn progress;
    enum manual_status manual;
    bool offline,link_lost;
    unsigned needs_internet,unreadable;
    struct kui_media_mark *marks;
    unsigned mark_count,marks_saved,skipped;
    bool marks_restart;
    unsigned games,installed,covers_installed,existing,missing,unknown,owner_art,pdfs,folders_skipped,visited;
};
static bool stopped(const struct batch *b) {return b->cancel && b->cancel();}
/* The next status line, or a spare one when all twelve are used. */
static char *line(struct kui_app_status *s) {
    static char spare[KUI_APP_LINE_CAP];
    return s->line_count<KUI_APP_LINES?s->lines[s->line_count++]:spare;
}
static void counts(const struct batch *b,struct kui_app_status *s) {
    const char *items=b->job && !b->job->all && b->job->selected.group[0]?"Discs":"Games";
    if(b->refresh_artwork && b->job->kinds==KUI_GAMES_MEDIA_ART) {
        snprintf(s->lines[0],sizeof(s->lines[0]),"%s: %u   Covers installed: %u   Already current: %u",
            items,b->games,b->covers_installed,b->existing);
    } else if(b->refresh_artwork) {
        snprintf(s->lines[0],sizeof(s->lines[0]),"%s: %u Installed: %u (covers: %u) Already present: %u",
            items,b->games,b->installed,b->covers_installed,b->existing);
    } else snprintf(s->lines[0],sizeof(s->lines[0]),"%s checked: %u   Installed: %u   Already present: %u",
        items,b->games,b->installed,b->existing);
    snprintf(s->lines[1],sizeof(s->lines[1]),"Unavailable assets: %u   Unmatched games: %u",b->missing,b->unknown);
    if(b->owner_art) {
        size_t used=strlen(s->lines[1]);
        snprintf(s->lines[1]+used,sizeof(s->lines[1])-used,"   Owner art kept: %u",b->owner_art);
    }
    if(b->sample && !s->complete)
        snprintf(s->lines[1],sizeof(s->lines[1]),"%s",b->sample);
    s->line_count=2;
    if(b->failed_asset[0]) {
        snprintf(line(s),KUI_APP_LINE_CAP,"%s",b->failed_asset);
        if(b->failed_site[0]) snprintf(line(s),KUI_APP_LINE_CAP,"%s",b->failed_site);
    }
    if(s->complete && b->skipped)
        snprintf(line(s),KUI_APP_LINE_CAP,"Finished by an earlier scan, skipped: %u",b->skipped);
    if(s->complete && b->needs_internet) {
        snprintf(line(s),KUI_APP_LINE_CAP,"Not downloaded, needs a connection: %u file%s",
            b->needs_internet,b->needs_internet==1?"":"s");
        if(!b->job->offline && !b->link_lost && b->connection_problem[0]) snprintf(line(s),KUI_APP_LINE_CAP,"%.79s",b->connection_problem);
    }
    if(s->complete && b->unreadable)
        snprintf(line(s),KUI_APP_LINE_CAP,"Could not be read: %u. Start scan tries them again.",b->unreadable);
    /* Keep the storage result visible even on a mixed or stopped scan.
     * Count only completed removals, using net space in 512-byte sectors. */
    if(s->complete && b->reused)
        snprintf(line(s),KUI_APP_LINE_CAP,"Reused from other game paths on SD: %u",b->reused);
    if(s->complete && b->consolidated)
        snprintf(line(s),KUI_APP_LINE_CAP,"Reclaimed %llu%s KiB from %u duplicate%s",
            (unsigned long long)(b->reclaimed_bytes/1024u),b->reclaimed_bytes%1024u?".5":"",
            b->consolidated,b->consolidated==1?"":"s");
    if(s->complete && b->saved_list)
        snprintf(line(s),KUI_APP_LINE_CAP,"Could not update the game list. Used the saved one.");
    if(s->complete && b->loose_bins)
        snprintf(line(s),KUI_APP_LINE_CAP,"Review %u possible extra BIN file%s. Files kept.",
            b->loose_bins,b->loose_bins==1?"":"s");
    if(s->complete && b->gone)
        snprintf(line(s),KUI_APP_LINE_CAP,"No longer on the card: %u",b->gone);
    if(s->complete && b->changed)
        snprintf(line(s),KUI_APP_LINE_CAP,"Changed since the last scan: %u. Use Start scan for them.",b->changed);
    if(b->manual != MANUAL_UNCHECKED) {
        static const char *const labels[] = {
            [MANUAL_READABLE] = "Manual ready for offline reading.",
            [MANUAL_PDF] = "Original PDF on card. No readable page scans available.",
            [MANUAL_GUIDE] = "K-UI quick guide ready. Original manual unavailable.",
            [MANUAL_MISSING] = "No manual found for this release."
        };
        snprintf(line(s),KUI_APP_LINE_CAP,"%s",labels[b->manual]);
    } else if(b->pdfs || b->folders_skipped) {
        snprintf(line(s),KUI_APP_LINE_CAP,"PDF-only manuals: %u   Folders below scan depth: %u",b->pdfs,b->folders_skipped);
    }
    /* Explain individual requests immediately. Keep multi-disc and library
     * counts separate from unmatched images and failed connections. The
     * report contains per-title reasons even for a mixed result. */
    if(s->complete && b->missing) {
        if(b->job->all || b->job->selected.group[0]) {
            snprintf(line(s),KUI_APP_LINE_CAP,
                "Missing   Art %u   Manuals %u   Previews %u",
                b->unavailable[KUI_MEDIA_COVER],b->unavailable[KUI_MEDIA_MANUAL],
                b->unavailable[KUI_MEDIA_PREVIEW]);
        } else {
            for(unsigned i=0;i<3;i++) if(b->unavailable[i] && i!=KUI_MEDIA_MANUAL) {
                const char *reason=kui_media_reason_text(b->missing_reason[i]);
                snprintf(line(s),KUI_APP_LINE_CAP,"%s   %.57s",
                    i==KUI_MEDIA_COVER?"Box art":"Preview",*reason?reason:"Unavailable");
            }
        }
    }
    if(s->complete && b->guides && b->manual!=MANUAL_GUIDE && s->line_count<KUI_APP_LINES)
        snprintf(line(s),KUI_APP_LINE_CAP,"K-UI quick guides: %u   Original manuals unavailable.",b->guides);
    if(s->complete && b->us_manuals && s->line_count<KUI_APP_LINES)
        snprintf(line(s),KUI_APP_LINE_CAP,"US English manuals used for other regions: %u",b->us_manuals);
    if(b->adapter[0] && s->line_count<KUI_APP_LINES)
        snprintf(line(s),KUI_APP_LINE_CAP,"Connection: %s",b->adapter);
    if(s->complete && b->first_unmatched[0] && s->line_count<KUI_APP_LINES)
        snprintf(line(s),KUI_APP_LINE_CAP,"%s: %.60s",
            b->unknown==1?"Unmatched":"First unmatched",b->first_unmatched);
    if(s->complete) {
        bool pending=b->cover_cleanup_pending || b->preview_cleanup_pending;
        if(s->line_count>=KUI_APP_LINES) return;
        if(b->covers_removed || b->previews_removed)
            snprintf(line(s),KUI_APP_LINE_CAP,"Old files removed: %u covers, %u previews%s",
                b->covers_removed,b->previews_removed,pending?". More cleanup pending.":"");
        else if(pending) snprintf(line(s),KUI_APP_LINE_CAP,"Storage cleanup incomplete. Retry the media scan.");
    }
}
static void transfer_progress(void *ctx,enum kui_media_phase phase,uint32_t done,uint32_t total) {
    struct batch *b=ctx;
#if KUI_SCI2_NETWORK_GUI
    if(phase==KUI_MEDIA_REUSE) b->storage_asset="SD media reuse";
    if(phase==KUI_MEDIA_COMPARE) b->storage_asset="SD media comparison";
    if(b->preview && b->requested_connection && phase==KUI_MEDIA_RECEIVE) b->storage_asset="Preview download";
    if(b->preview && phase==KUI_MEDIA_CONVERTING && total)
        b->storage_asset=done>=total?"Preview finalize":done<90?"Preview video":"Preview audio";
#endif
    if(phase==KUI_MEDIA_PAGE_CONNECT || phase==KUI_MEDIA_PAGE_WAIT || phase==KUI_MEDIA_PAGE_RECEIVE) {
        /* Busy view has four visible rows. Temporarily use the second
         * summary row, keeping the game, page number and byte bar intact. */
        const char *activity=phase==KUI_MEDIA_PAGE_CONNECT?"Connecting to website":
                             phase==KUI_MEDIA_PAGE_WAIT?"Waiting for page data":"Receiving page data";
        snprintf(b->out->lines[1],KUI_APP_LINE_CAP,"%s    %us elapsed",activity,(unsigned)done);
        if(b->progress)b->progress(b->out);
        return;
    }
    if(phase==KUI_MEDIA_REUSE || phase==KUI_MEDIA_COMPARE) b->local_copy=true;
    if(phase!=KUI_MEDIA_RECEIVE) counts(b,b->out);
    if(phase==KUI_MEDIA_COMPARE)
        snprintf(b->out->message,sizeof(b->out->message),"Comparing %.8s on SD: %.90s",b->asset,b->current);
    else if(phase==KUI_MEDIA_SEARCH_CARD || phase==KUI_MEDIA_REUSE)
        snprintf(b->out->message,sizeof(b->out->message),"%s %.8s on SD: %.90s",
            phase==KUI_MEDIA_REUSE?"Reusing":"Finding",b->asset,b->current);
    else if(phase==KUI_MEDIA_CONVERTING && total)
        snprintf(b->out->message,sizeof(b->out->message),"Converting %s   %u%%   %.84s",
                 done<90?"video":"audio",(unsigned)done,b->current);
    else if(phase==KUI_MEDIA_CONVERTING)
        snprintf(b->out->message,sizeof(b->out->message),"Preparing preview: %.100s",b->current);
    else if(phase==KUI_MEDIA_COVER_SCALING)
        snprintf(b->out->message,sizeof(b->out->message),"Resizing box art: %.102s",b->current);
    else if(phase==KUI_MEDIA_MANUAL_PAGE || phase==KUI_MEDIA_MANUAL_RETRY || phase==KUI_MEDIA_MANUAL_RESUME)
        snprintf(b->out->message,sizeof(b->out->message),"%s page %u of %u: %.84s",
            phase==KUI_MEDIA_MANUAL_RESUME?"Resuming":phase==KUI_MEDIA_MANUAL_RETRY?"Retrying":"Manual",(unsigned)done,(unsigned)total,b->current);
    else if(phase==KUI_MEDIA_MANUAL_PDF)
        snprintf(b->out->message,sizeof(b->out->message),"Manual PDF: %s",b->current);
    else if(phase==KUI_MEDIA_MANUAL_COPY)
        snprintf(b->out->message,sizeof(b->out->message),"Copying manual: %s",b->current);
    /* A phase change clears the previous file's byte bar. Receive events
     * then update that bar while keeping the phase and page visible. */
    b->out->done=phase==KUI_MEDIA_RECEIVE?done:0;
    b->out->total=phase==KUI_MEDIA_RECEIVE?total:0;
    if(b->progress)b->progress(b->out);
}
/* A scan of every game goes on with the discs when there is no connection,
 * and so does any scan that was told not to connect. */
static bool discs_only_allowed(const struct batch *b) {
    return b->job->offline || (b->job->all && !b->job->retry_failed);
}
static struct kui_internet *connect_for_download(void *ctx) {
    struct batch *b=ctx;
    b->requested_connection=true;
    if(b->offline) return NULL;
    /* Resolve after local hits have returned, including preview-only jobs
     * whose disc identity was first read inside the downloader. */
    if(b->preview) {
        const struct kui_media_game *g=b->preview;
        const char *release=kui_internet_cover_name(g->set_identity.product[0]?&g->set_identity:&g->identity);
        if(release && !strcmp(release,"Dorimaga GD Vol. 1 (Japan)"))b->sample=KUI_SAMPLE_DORIMAGA_1;
        if(release && !strcmp(release,"Cool Boarders Burrrn! (Japan) (Taikenban)"))b->sample=KUI_SAMPLE_BURRRN_TRIAL;
        if(!b->sample) b->sample=kui_internet_preview_sample(release);
        if(b->sample)counts(b,b->out);
    }
    if(stopped(b)) return b->session;
    snprintf(b->out->message,sizeof(b->out->message),"Requesting %.8s: %.100s",b->asset,b->current);
    if(b->session) {
        if(b->progress)b->progress(b->out);
        return b->session;
    }
    char asset[sizeof(b->out->message)];
    snprintf(asset,sizeof(asset),"%s",b->out->message);
    snprintf(b->out->message,sizeof(b->out->message),"%s",b->job->route==KUI_INTERNET_DREAMPI?
        "Connecting through the DreamPi modem...":"Connecting to the internet...");
    if(b->progress)b->progress(b->out);
    if(stopped(b))return NULL;
    b->session=kui_internet_open(b->job->route,b->log,b->cancel,b->connection_problem);
    if(b->session) {
#if KUI_SCI2_NETWORK_GUI
        if(kui_games_scan_active())
            snprintf(b->adapter,sizeof(b->adapter),"%.31s + SCI2",kui_internet_adapter(b->session));
        else
#endif
            snprintf(b->adapter,sizeof(b->adapter),"%s",kui_internet_adapter(b->session));
        snprintf(b->out->message,sizeof(b->out->message),"%s",asset);
        counts(b,b->out);
        if(b->progress)b->progress(b->out);
    } else {
        if(!b->connection_problem[0])
            snprintf(b->connection_problem,sizeof(b->connection_problem),"Could not connect to the internet.");
        if(discs_only_allowed(b) && !stopped(b)) b->offline=true;
    }
    return b->session;
}
static void page_attempt(void *ctx,const char *product,unsigned page,
        const struct kui_http_page_stats *s,enum kui_http_result result) {
    struct batch *b=ctx;
    char trace[144];
    snprintf(b->attempt,sizeof(b->attempt),"%.30s reused=%u retries=%u %ums %lu/%lu B",
        s->host,(unsigned)s->reused,s->retries,s->elapsed_ms,(unsigned long)s->bytes,(unsigned long)s->total);
    snprintf(trace,sizeof(trace),"%.10s page=%u %s %s",product,page,
        result==KUI_HTTP_OK?"ok":result==KUI_HTTP_IDLE_TIMEOUT?"timeout":
        result==KUI_HTTP_STOPPED?"stopped":"failed",b->attempt);
    kui_media_report_trace(b->report,trace);
}
static void record_issue(struct batch *b,const struct kui_games_entry *entry,
        const struct kui_games_disc_identity *id,const char *category,const char *asset,const char *reason) {
    struct kui_media_report_entry e={0};
    const char *name=entry->title[0]?entry->title:entry->name;
    if(!strcmp(category,"Check folder")) {
        const char *slash=strrchr(entry->path,'/');
        if(slash && slash[1]) name=slash+1;
    }
    if(entry->disc) {
        name=entry->custom_title?name:id && id->title[0]?id->title:entry->name;
        snprintf(e.title,sizeof(e.title),"%.*s (Disc %u)",(int)sizeof(e.title)-20,name,entry->disc);
    } else snprintf(e.title,sizeof(e.title),"%.*s",(int)sizeof(e.title)-1,name);
    if(!b->first_unmatched[0] && !strcmp(category,"Unmatched"))
        snprintf(b->first_unmatched,sizeof(b->first_unmatched),"%s",e.title);
    snprintf(e.path,sizeof(e.path),"%s",entry->path);
    if(id) snprintf(e.product,sizeof(e.product),"%s",id->product);
    snprintf(e.category,sizeof(e.category),"%s",category);
    snprintf(e.asset,sizeof(e.asset),"%s",asset);
    if(b->attempt[0] && !strncmp(asset,"Manual page ",12))
        snprintf(e.reason,sizeof(e.reason),"%.*s | %s",(int)(sizeof(e.reason)-4-strlen(b->attempt)),reason,b->attempt);
    else snprintf(e.reason,sizeof(e.reason),"%s",reason);
    kui_media_report_add(b->report,&e);
}
/* Retry never takes these rows. */
#define GONE_CATEGORY "Not on card"
#define GONE_REASON "No longer on the card. Refresh library updates the list."
static void record_gone(struct batch *b,const struct kui_games_entry *entry,
        const struct kui_games_disc_identity *id,const char *asset) {
    ++b->gone;
    record_issue(b,entry,id,GONE_CATEGORY,asset,GONE_REASON);
    if(b->log)b->log("Media: not on card: %.110s",entry->path);
}
/* Each attempt, including a fresh read-only lookup after remount, owns
 * its wait policy. Leave the scope before checking for storage faults. */
static enum kui_media_result fetch_asset(struct batch *b,struct kui_media_game *game,
                                         enum kui_media_kind kind) {
#if KUI_SCI2_NETWORK_GUI
    bool preview=kind==KUI_MEDIA_PREVIEW && kui_games_scan_active();
    if(preview) (void)kui_sci2_preview_wait(true);
#endif
    enum kui_media_result r=kui_media_fetch_internet(game,kind,connect_for_download,b->log,
                                                    b->cancel,transfer_progress,b);
#if KUI_SCI2_NETWORK_GUI
    if(preview && kui_sci2_preview_wait(false)) b->late_write=true;
#endif
    return r;
}

/* The games earlier scans finished. Without the list the scan still runs. */
static bool marks_begin(struct batch *b) {
    b->marks=malloc(KUI_MEDIA_MARKS_MAX*sizeof(*b->marks));
    if(!b->marks) {
        if(b->log)b->log("Media: no memory for the list of scanned games");
        if(b->job->unscanned) {
            snprintf(b->out->message,sizeof(b->out->message),"Out of memory while reading the scan list.");
            return false;
        }
        return true;
    }
    bool damaged=false;
    b->mark_count=b->marks_saved=kui_media_marks_load(b->marks,&damaged,b->log);
    b->marks_restart=damaged;
    /* A full list starts again in a scan that checks every game anyway. */
    if(b->mark_count>=KUI_MEDIA_MARKS_MAX && !b->job->unscanned) {
        b->mark_count=b->marks_saved=0;
        b->marks_restart=true;
    }
    return true;
}
static unsigned marked_kinds(const struct batch *b,uint32_t crc) {
    unsigned kinds=0;
    for(unsigned i=0;i<b->mark_count;i++) if(b->marks[i].path_crc==crc) kinds|=b->marks[i].check&7u;
    return kinds;
}
static void marks_flush(struct batch *b) {
    if(!b->marks || (b->marks_saved==b->mark_count && !b->marks_restart)) return;
#if KUI_SCI2_NETWORK_GUI
    if(kui_games_scan_faulted()) return;
#endif
    bool ok=b->marks_restart?kui_media_marks_append(b->marks,b->mark_count,true,b->log):
        kui_media_marks_append(b->marks+b->marks_saved,b->mark_count-b->marks_saved,false,b->log);
    if(!ok && b->log)b->log("Media: could not save the list of scanned games");
    /* A failed write is not repeated. Those games are checked again next time. */
    b->marks_saved=b->mark_count;
    b->marks_restart=false;
}
static void mark_finished(struct batch *b,const struct kui_games_entry *entry) {
    if(!b->marks) return;
    uint32_t crc=kui_crc32(0,entry->path,strlen(entry->path));
    unsigned kinds=b->job->kinds&7u;
    if((marked_kinds(b,crc)&kinds)==kinds || b->mark_count>=KUI_MEDIA_MARKS_MAX) return;
    b->marks[b->mark_count++]=(struct kui_media_mark){crc,KUI_MEDIA_MARK_CHECK(crc,kinds)};
    if(b->mark_count-b->marks_saved>=32u) marks_flush(b);
}

static bool fetch_game(struct batch *b,const struct kui_games_entry *entry,unsigned *shared_done) {
    static const enum kui_media_kind kind[]={KUI_MEDIA_COVER,KUI_MEDIA_MANUAL,KUI_MEDIA_PREVIEW};
    static const char *const name[]={"Artwork","Manual","Preview"};
    if(b->games+b->loose_bins>=KUI_GAMES_SCAN_MAX) {
        snprintf(b->out->message,sizeof(b->out->message),"Reached the %u-game scan limit.",KUI_GAMES_SCAN_MAX);
        return false;
    }
    b->started_game=true;
    if(entry->disc) {
        snprintf(b->current,sizeof(b->current),"Disc %u - %.82s",entry->disc,entry->name);
        if(b->log)b->log("Game media: %s (%.110s)",b->current,entry->path);
    } else snprintf(b->current,sizeof(b->current),"%.103s",entry->name);
    bool selected_manual=!b->job->all && (shared_done || !strcmp(entry->path,b->job->selected.path));
    bool unidentified=false,unfinished=false;
    struct kui_media_game game={.attempt=page_attempt,.entry=entry,.artwork_batch=&b->checked_art,.manual_batch=&b->books,
        .history=b->job->retry_failed || b->refresh_artwork?NULL:&b->history,
        .artwork_mode=b->job->artwork_mode};
    for(unsigned i=0;i<3;i++) {
        /* A disc set can resolve its shared manual and preview from Disc 1
         * even when a later disc's cover couldn't be identified. */
        if(unidentified && !entry->media_disc1_key[0])break;
        unsigned bit=1u<<i;
        if(!(bit & (b->retry_kind?b->retry_kind:b->job->kinds)) || (shared_done && (*shared_done & bit)))continue;
        if(stopped(b))return false;
        b->asset=name[i];b->local_copy=false;
        snprintf(b->out->message,sizeof(b->out->message),"Checking %.8s on SD: %.98s",b->asset,b->current);
        b->out->done=b->out->total=0;
        counts(b,b->out);
        if(b->progress)b->progress(b->out);
        b->requested_connection=false;b->attempt[0]=0;
        b->preview=kind[i]==KUI_MEDIA_PREVIEW?&game:NULL;
        enum kui_media_result r;
#if KUI_SCI2_NETWORK_GUI
        /* A previous report flush or cleanup may already have failed.
         * Don't charge that error to the next game. */
        if(kui_games_scan_faulted()) return false;
        b->storage_asset=name[i];
        uint64_t before=kui_media_mutation_epoch();
#endif
        game.offline=b->offline;
        unsigned start=kui_media_scan_ms();
        r=fetch_asset(b,&game,kind[i]);
#if KUI_SCI2_NETWORK_GUI
        /* Even an optional lookup can latch an SD error. Check before
         * counting a hit/miss. Only repeat a local, read-only check. */
        if(kui_games_scan_faulted()) {
            if(b->read_retry || b->requested_connection || stopped(b)) return false;
            if(b->session) {
                kui_internet_close(b->session);
                b->session=NULL;
            }
            if(!kui_games_scan_read_retry(b->log,before)) return false;
            b->read_retry=true;
            memset(&game.identity,0,sizeof(game.identity));
            memset(&game.set_identity,0,sizeof(game.set_identity));
            memset(&b->checked_art,0,sizeof(b->checked_art));
            memset(&b->books,0,sizeof(b->books));
            free(b->history.items);
            free(b->history.sizes);
            b->history=(struct kui_media_history){0};
            r=fetch_asset(b,&game,kind[i]);
            if(kui_games_scan_faulted()) return false;
        }
        /* A sibling can republish a cover link and still report an
         * existing asset. Count mutations during cover work only. */
        if(kind[i]==KUI_MEDIA_COVER && kui_media_mutation_epoch()!=before) b->cover_changed=true;
        b->storage_asset=NULL;
#else
        if(kind[i]==KUI_MEDIA_COVER) b->cover_changed=true;
#endif
        /* The first file that needed the network found none. */
        if(r==KUI_MEDIA_ERROR && b->offline && b->requested_connection && !b->session) r=KUI_MEDIA_NEEDS_INTERNET;
        b->consolidated+=game.consolidated;
        b->reclaimed_bytes+=game.reclaimed_bytes;
        if(game.reused) {
            ++b->reused;
            if(b->log) b->log("Media reused on SD: %s %.75s",name[i],b->current);
        } else if(b->requested_connection && b->log)
            b->log("Media requested online: %s %.75s",name[i],b->current);
        b->last_asset=name[i];
        b->last_ms=kui_media_scan_ms()-start;
        if(b->log && b->last_ms>=3000u)
            b->log("Media %s %ums: %.65s",b->last_asset,b->last_ms,b->current);
        b->preview=NULL;
        b->sample=NULL;
        if(kind[i]==KUI_MEDIA_PREVIEW) {
            b->previews_removed+=game.previews_removed;
            b->preview_cleanup_pending|=game.preview_cleanup_pending;
        }
        if(shared_done && kind[i]!=KUI_MEDIA_COVER && (r==KUI_MEDIA_NEEDS_INTERNET || r==KUI_MEDIA_INSTALLED || r==KUI_MEDIA_EXISTING ||
           r==KUI_MEDIA_ORIGINAL || r==KUI_MEDIA_ORIGINAL_EXISTING ||
           (kind[i]==KUI_MEDIA_PREVIEW && (r==KUI_MEDIA_MISSING || r==KUI_MEDIA_CONNECT_FAILED)))) *shared_done|=bit;
        if(selected_manual && kind[i]==KUI_MEDIA_MANUAL) {
            if(r==KUI_MEDIA_INSTALLED || r==KUI_MEDIA_EXISTING)b->manual=MANUAL_READABLE;
            else if(r==KUI_MEDIA_ORIGINAL || r==KUI_MEDIA_ORIGINAL_EXISTING)b->manual=MANUAL_PDF;
            else if(r==KUI_MEDIA_GUIDE)b->manual=MANUAL_GUIDE;
            else if(r==KUI_MEDIA_MISSING)b->manual=MANUAL_MISSING;
        }
        if(game.provider_responded) b->consecutive_connections=0;
        const struct kui_games_disc_identity *id=kind[i]!=KUI_MEDIA_COVER && game.set_identity.product[0]?
            &game.set_identity:&game.identity;
        const char *reason=kui_media_reason_text(game.reason);
        char page_label[32];
        const char *asset=name[i];
        if(kind[i]==KUI_MEDIA_MANUAL) {
            if(game.us_manual && (r==KUI_MEDIA_INSTALLED || r==KUI_MEDIA_ORIGINAL)) ++b->us_manuals;
            if(game.failed_page) {
                snprintf(page_label,sizeof(page_label),"Manual page %u",game.failed_page);
                asset=page_label;
            }
        }
        switch(r) {
        case KUI_MEDIA_INSTALLED:
            b->installed++;
            if(kind[i]==KUI_MEDIA_COVER)b->covers_installed++;
            break;
        case KUI_MEDIA_ORIGINAL:
        case KUI_MEDIA_ORIGINAL_EXISTING:
            if(r==KUI_MEDIA_ORIGINAL) b->installed++; else b->existing++;
            ++b->pdfs;
            record_issue(b,entry,id,"PDF only",asset,"Original PDF saved. No readable page scans available.");
            break;
        case KUI_MEDIA_EXISTING: b->existing++;break;
        case KUI_MEDIA_GUIDE:
            ++b->guides;
            record_issue(b,entry,id,"Quick guide",asset,"K-UI guide on card. Original manual unavailable.");
            break;
        case KUI_MEDIA_OWNER: b->owner_art++;break;
        case KUI_MEDIA_NEEDS_INTERNET: ++b->needs_internet;unfinished=true;break;
        case KUI_MEDIA_MISSING:
            ++b->missing;
            ++b->unavailable[kind[i]];b->missing_reason[kind[i]]=game.reason;
            /* The owner can end these: a decoder to install, a drive to reset. */
            if(game.reason==KUI_MEDIA_REASON_AVC_MODULE || game.reason==KUI_MEDIA_REASON_AVC_BUSY) unfinished=true;
            if(game.reason==KUI_MEDIA_REASON_AVC_MEMORY || game.reason==KUI_MEDIA_REASON_AVC_LIMIT) {
                char detail[128];
                snprintf(detail,sizeof(detail),"%.42s | peak %lu B | denied by heap %lu B | start %lu KiB",
                    reason,(unsigned long)game.avc_peak,(unsigned long)game.avc_denied,
                    (unsigned long)(game.avc_available/1024));
                record_issue(b,entry,id,"Unavailable",asset,detail);
            } else record_issue(b,entry,id,"Unavailable",asset,*reason?reason:"Asset unavailable");
            break;
        case KUI_MEDIA_UNIDENTIFIED:
            if(game.reason==KUI_MEDIA_REASON_LOOSE_BIN) {
                ++b->loose_bins;
                record_issue(b,entry,NULL,"Check folder","BIN file",reason);
                if(b->log) b->log("Media: check folder for %.110s",entry->path);
                return true; /* One local finding, no other requests for this file. */
            }
            if(!unidentified) {
                ++b->unknown;
                record_issue(b,entry,id,"Unmatched",asset,*reason?reason:"Could not identify a matching release");
            }
            unidentified=true;
            break;
        case KUI_MEDIA_STOPPED: b->out->stopped=true;return false;
        case KUI_MEDIA_CONNECT_FAILED: {
            const char *problem=kui_internet_problem(b->session);
            record_issue(b,entry,id,"Connection failure",asset,problem);
            snprintf(b->failed_asset,sizeof(b->failed_asset),"Failed %.24s: %.45s",asset,b->current);
            snprintf(b->failed_site,sizeof(b->failed_site),"%.79s",problem);
            if(b->log)b->log("Game media: %s for %s: %s",asset,b->current,problem);
            ++b->consecutive_connections;
            if(discs_only_allowed(b) && b->consecutive_connections>=3) {
                /* The site or the line is down. Finish the discs. */
                b->offline=b->link_lost=true;
            } else if(!b->job->all || b->consecutive_connections>=3) {
                snprintf(b->out->message,sizeof(b->out->message),"%s",b->job->all ?
                    "Scan stopped after three connection failures. Retry later." : problem);
                return false;
            }
            unfinished=true;
            b->skipped_connections++;
            break;
        }
        case KUI_MEDIA_LIMITED:
            record_issue(b,entry,id,"Provider limit",asset,"Provider requested that the scan retry later");
            snprintf(b->out->message,sizeof(b->out->message),"Provider limit reached. Retry later to continue.");
            return false;
        default: {
            /* Only now ask whether the game itself is gone. An ordinary
             * game costs no extra read. */
            if(kui_games_storage_absent(entry->path,b->log)) {
                record_gone(b,entry,id,"Game");
                if(b->job->all || b->job->selected.group[0]) return true;
                snprintf(b->out->message,sizeof(b->out->message),"This game is no longer on the card. Refresh the library.");
                return false;
            }
            bool local=!b->requested_connection;
            const char *problem=b->local_copy?"Could not reuse media on SD. Check free space and diagnostics.":
                local?"":b->session?kui_internet_problem(b->session):b->connection_problem;
            snprintf(b->failed_asset,sizeof(b->failed_asset),"Failed %.24s: %.45s",asset,b->current);
            b->failed_site[0]=0;
            record_issue(b,entry,id,"Failed",asset,*problem?problem:*reason?reason:
                local?"Could not read this game or save its files.":"Could not install the complete asset");
            /* One row, as in the old box-art scan. A card that no longer opens ends the scan. */
            if(local && discs_only_allowed(b) && kui_games_storage_open(b->log)==KUI_GAMES_STORAGE_OK) {
                ++b->unreadable;
                if(b->log)b->log("Media: could not read %.110s",entry->path);
                return true;
            }
            if(problem[0])
                snprintf(b->out->message,sizeof(b->out->message),"%.127s",problem);
            else snprintf(b->out->message,sizeof(b->out->message),"%.24s failed for %.68s. Check diagnostics.",asset,b->current);
            return false;
        }
        }
    }
    ++b->games;
    if(!unfinished) mark_finished(b,entry);
    return true;
}

/* The catalogue groups discs and only indexes immediate children of each
 * browsable folder. Keep snapshots on the heap. There are no open directory
 * iterators while a fetch or a child catalogue accesses the card. */
static bool walk(struct batch *b,const char *root,const char *group,unsigned depth,const struct kui_games_entry *set) {
    struct kui_games_page *page=malloc(sizeof(*page));
    if(!page) {
        snprintf(b->out->message,sizeof(b->out->message),"Out of memory while listing games.");
        return false;
    }
    bool ok=true;
    /* One preview source per verified set, even across pages of a bulk scan.
     * Unidentified members can still fall back to the next disc. */
    unsigned shared_done=0;
    for(unsigned offset=0;ok;) {
        if(stopped(b)) {ok=false;break;}
        if(!kui_games_library_rows(root,group,offset,KUI_GAMES_VIEW_SAVED,page,b->log,b->cancel) ||
           (!page->count && page->has_more)) {
            snprintf(b->out->message,sizeof(b->out->message),"Cannot list %.80s. Check the Games library.",root);
            ok=false;break;
        }
        for(unsigned i=0;ok && i<page->count;i++) {
            struct kui_games_entry *entry=&page->entries[i];
            if(++b->visited>KUI_GAMES_SCAN_MAX*4u) {
                snprintf(b->out->message,sizeof(b->out->message),"Reached the folder and entry scan limit.");
                ok=false;break;
            }
            if(entry->disabled)continue;
            if(entry->directory) {
                if(depth>=KUI_GAMES_SCAN_DEPTH) {
                    ++b->folders_skipped;
                    record_issue(b,entry,NULL,"Folder skipped","Library","Below the maximum scan depth");
                } else if(kui_games_storage_absent(entry->path,b->log)) record_gone(b,entry,NULL,"Folder");
                else ok=walk(b,entry->path,"",depth+1u,NULL);
            } else if(!*group && entry->group[0]) {
                ok=walk(b,root,entry->group,depth,entry);
            } else {
                if(b->job->unscanned) {
                    unsigned kinds=b->job->kinds&7u;
                    if((marked_kinds(b,kui_crc32(0,entry->path,strlen(entry->path)))&kinds)==kinds) {++b->skipped;continue;}
                }
                if(set && set->cover_path[0] && !entry->cover_path[0])
                    snprintf(entry->cover_path,sizeof(entry->cover_path),"%s",set->cover_path);
                bool shared=set && entry->media_disc1_key[0] &&
                    !strcmp(entry->media_disc1_key,set->media_disc1_key);
                ok=fetch_game(b,entry,shared?&shared_done:NULL);
            }
        }
        if(!page->has_more)break;
        offset+=page->count;
    }
    free(page);
    return ok;
}

/* The saved list can name games and folders that were deleted or renamed on
 * a computer. Read the folders again before a scan of every game. */
static bool refresh_library(struct batch *b) {
    if(stopped(b)) return false;
    snprintf(b->out->message,sizeof(b->out->message),"Updating the game list...");
    if(b->progress)b->progress(b->out);
    if(kui_games_library_scan(KUI_GAMES_SCAN_ROOT,false,b->log,b->cancel)) return true;
    if(stopped(b)) return false;
#if KUI_SCI2_NETWORK_GUI
    if(kui_games_scan_faulted()) return false;
#endif
    if(kui_games_storage_absent(KUI_GAMES_SCAN_ROOT,b->log)) {
        snprintf(b->out->message,sizeof(b->out->message),"No /Games folder on this card.");
        return false;
    }
    b->saved_list=true;
    return true;
}

static unsigned retry_kind(const struct kui_media_report_entry *row) {
    if(strcmp(row->category,"Connection failure"))return 0;
    if(!strcmp(row->asset,"Artwork"))return KUI_GAMES_MEDIA_ART;
    if(!strcmp(row->asset,"Preview"))return KUI_GAMES_MEDIA_PREVIEW;
    if(!strcmp(row->asset,"Manual"))return KUI_GAMES_MEDIA_MANUAL;
    unsigned page;char tail;
    if(sscanf(row->asset,"Manual page %3u%c",&page,&tail)==1 && page && page<=256)
        return KUI_GAMES_MEDIA_MANUAL;
    return 0;
}
static bool retry_one(struct batch *b,const struct kui_media_report_entry *row,
        struct kui_games_entry *entry) {
    if(!row->product[0] || !kui_games_library_retry_entry(row->path,entry,b->log,b->cancel))return false;
    /* Use the same canonical Disc 1 identity as the original media scan.
     * Never derive a URL or a write destination from the report text. */
    char first[KUI_GAMES_FILE_CAP];
    const char *path=entry->path;
    if(b->retry_kind!=KUI_GAMES_MEDIA_ART && entry->media_disc1_key[0] &&
       kui_games_library_media_disc1(entry,first))path=first;
    struct kui_games_disc_identity id;
    return kui_games_storage_open(b->log)==KUI_GAMES_STORAGE_OK &&
        kui_games_media_identity(path,&id,b->log,b->cancel)==KUI_GAMES_IDENTITY_FOUND &&
        !strcmp(id.product,row->product);
}
/* The game behind a failed row is gone, changed or cannot be read. List a
 * gone game as such and keep the row of a changed one. False ends Retry. */
static bool retry_skip(struct batch *b,struct kui_media_report_entry *row) {
    if(stopped(b)) return false;
#if KUI_SCI2_NETWORK_GUI
    if(kui_games_scan_faulted()) return false;
#endif
    if(kui_games_storage_absent(row->path,b->log)) {
        ++b->gone;
        strcpy(row->category,GONE_CATEGORY);strcpy(row->asset,"Game");strcpy(row->reason,GONE_REASON);
    } else {
        /* A card that no longer opens says nothing about the game. */
        if(kui_games_storage_open(b->log)!=KUI_GAMES_STORAGE_OK) return false;
        ++b->changed;
    }
    kui_media_report_add(b->report,row);
    return true;
}
static bool retry_failures(struct batch *b) {
    struct kui_media_report_page *p=malloc(sizeof(*p));
    struct kui_games_entry *entry=malloc(sizeof(*entry));
    const char *problem="Could not read last scan. Run a normal scan.";
    static const char changed[]="Game changed or unavailable. Refresh library and scan again.";
    bool ok=false;
    if(!p || !entry || !b->report)goto done;
    /* Validate pagination before starting a transfer. Keep the original
     * report until the retry finishes, so Stop cannot drop pending jobs. */
    unsigned failures=0;
    for(unsigned pass=0;pass<2;pass++) {
        unsigned cursor=0,seen=0;
        do {
            if(stopped(b))goto done;
            enum kui_media_report_result r=kui_media_report_read_page(cursor,p,b->log);
            if(r==KUI_MEDIA_REPORT_NONE || !strncmp(p->status,"Previous:",9)) {
                problem="No current scan report. Run a normal scan first.";
                goto done;
            }
            if(r!=KUI_MEDIA_REPORT_OK || p->total>4u*KUI_GAMES_SCAN_MAX ||
               p->first!=seen || (p->next && p->next<=cursor))goto done;
            for(unsigned i=0;i<p->count;i++) {
                struct kui_media_report_entry *row=&p->entries[i];
                b->retry_kind=retry_kind(row);
                if(!pass) {
                    if(b->retry_kind && ++failures>KUI_GAMES_SCAN_MAX)goto done;
                } else if(!b->retry_kind) {
                    kui_media_report_add(b->report,row);
                } else {
                    if(!retry_one(b,row,entry)) {
                        if(!retry_skip(b,row)) {problem=changed;goto done;}
                        continue;
                    }
                    if(!fetch_game(b,entry,NULL)) {problem=NULL;goto done;}
                }
            }
            seen+=p->count;cursor=p->next;
        } while(cursor);
        if(!failures)break;
    }
    if(b->changed && !b->started_game && !b->gone) {problem=changed;goto done;}
    ok=true;problem=NULL;
done:
    free(entry);free(p);
    if(problem)snprintf(b->out->message,sizeof(b->out->message),"%s",problem);
    return ok;
}

/* Publish a new snapshot without overwriting the actual error or result.
 * In particular, never leave a completed download bar over report I/O. */
static void finish_progress(const struct batch *b,const char *message) {
    if(!b->progress || !b->job || b->job->retry_failed) return;
    struct kui_app_status stage={0};
    counts(b,&stage);
    snprintf(stage.message,sizeof(stage.message),"%s",message);
    b->progress(&stage);
}

/* Recover leftovers before transfers need space. After the scan, collect
 * generations displaced by this run. A clean card only checks the marker. */
static void cleanup_artwork(struct batch *b) {
    if(b->job->retry_failed || !(b->job->kinds & KUI_GAMES_MEDIA_ART) || stopped(b)) return;
    unsigned removed=0;
    b->cover_cleanup_pending=kui_games_storage_open(b->log)!=KUI_GAMES_STORAGE_OK ||
        !kui_artwork_cleanup_mounted(&removed,b->log,b->cancel);
    b->covers_removed+=removed;
}

#if KUI_SCI2_NETWORK_GUI
static bool storage_failure(struct batch *b,const char *fault) {
    /* With a NULL writer this also clears a tentative report result
     * after a failed final sync. Never write or replay on this path. */
    (void)kui_media_report_finish(b->report,"Incomplete",false);
    struct kui_app_status *out=b->out;
    out->complete=true;out->passed=out->stopped=false;
    out->errors=b->skipped_connections+1;out->done=out->total=0;
    snprintf(out->message,sizeof(out->message),"%s",fault);
    b->failed_asset[0]=b->failed_site[0]=0;
    b->manual=MANUAL_UNCHECKED;
    if(b->storage_asset)
        snprintf(b->failed_asset,sizeof(b->failed_asset),"Stopped at %s: %.45s",b->storage_asset,b->current);
    if(!strcmp(fault,KUI_SCAN_READ_TIMEOUT)) {
        snprintf(out->message,sizeof(out->message),"SCI2 SD read timed out. Use Start scan.");
        snprintf(b->failed_site,sizeof(b->failed_site),"Save log in Diagnostics with Y before rebooting.");
    }
    if(b->log)b->log("Media: %s after %u games. %s",fault,b->games,b->failed_asset);
    counts(b,b->out);
    return false;
}
#endif

bool kui_games_media_run(const struct kui_games_media_job *job,struct kui_app_status *out,
        kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    memset(out,0,sizeof(*out));
    struct batch b={.job=job,.out=out,.log=log,.cancel=cancel,.progress=progress};
    unsigned finished=0,closed=0;
    bool ok=false;
    b.refresh_artwork=job && (job->kinds & KUI_GAMES_MEDIA_ART) && job->artwork_mode!=KUI_ART_MISSING;
    b.offline=job && job->offline;
    if(!job || !job->kinds || (job->retry_failed && (!job->all || job->artwork_mode!=KUI_ART_MISSING)) || (job->retry_failed && job->offline) ||
       (job->unscanned && (!job->all || job->retry_failed || job->artwork_mode!=KUI_ART_MISSING)) ||
       (unsigned)job->artwork_mode>=KUI_ART_MODE_COUNT ||
       (unsigned)job->route>=KUI_INTERNET_ROUTE_COUNT || (job->kinds & ~7u) || (!job->all &&
       (!job->selected.path[0] || job->selected.directory || job->selected.disabled))) {
        snprintf(out->message,sizeof(out->message),"Select a game and choose a media type.");
#if KUI_SCI2_NETWORK_GUI
    } else if(!stopped(&b) &&
#if !KUI_SCI2_SPECIAL_GUI
              (job->offline || job->route==KUI_INTERNET_BBA || job->route==KUI_INTERNET_AUTO) &&
#endif
              !kui_games_scan_begin(log)) {
        /* The handoff consumed its device. End reports the cause below. */
#endif
    } else if(!stopped(&b) && kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK) {
        snprintf(out->message,sizeof(out->message),"Cannot open the SD card to store game media.");
    } else if(!stopped(&b)) {
        snprintf(out->message,sizeof(out->message),"%s",b.refresh_artwork?
            "Starting artwork scan...":"Checking the card for missing game media...");
        if(progress)progress(out);
        b.report=kui_media_report_begin(job->all,job->kinds,log);
        cleanup_artwork(&b);
        if(job->retry_failed)ok=retry_failures(&b);
        else if(job->all) {
            ok=marks_begin(&b) && refresh_library(&b) && walk(&b,KUI_GAMES_SCAN_ROOT,"",0,NULL);
            marks_flush(&b);
            free(b.marks);b.marks=NULL;
        } else if(job->selected.group[0]) {
            const char *root=job->selected_root[0]?job->selected_root:KUI_GAMES_SCAN_ROOT;
            ok=walk(&b,root,job->selected.group,0,&job->selected);
        } else ok=fetch_game(&b,&job->selected,NULL);
        free(b.history.items);
        free(b.history.sizes);
        if(log && b.consolidated)
            log("Media cleanup removed %u duplicate%s and reclaimed %llu bytes",
                b.consolidated,b.consolidated==1?"":"s",(unsigned long long)b.reclaimed_bytes);
        finished=kui_media_scan_ms();
        if(b.session) {
            finish_progress(&b,"Closing internet connection...");
            kui_internet_close(b.session);
        }
        closed=kui_media_scan_ms();
        if((b.covers_installed || (ok && b.cover_changed)) && !stopped(&b)
#if KUI_SCI2_NETWORK_GUI
           && !kui_games_scan_faulted()
#endif
        ) {
            finish_progress(&b,"Checking replaced artwork...");
            cleanup_artwork(&b);
        }
        finish_progress(&b,"Finishing SD reads...");
    }
    unsigned art_done=kui_media_scan_ms();
    bool released=kui_games_storage_release();
    unsigned released_at=kui_media_scan_ms();
#if KUI_SCI2_NETWORK_GUI
    /* All transfer sockets and staged handles are closed. Keep the
     * native card pin until the final report has closed, even on Stop. */
#if KUI_SCI2_SPECIAL_GUI
    bool pinned=released && kui_games_scan_active() && !kui_games_scan_faulted();
    const char *fault=pinned?NULL:kui_games_scan_end();
#else
    const char *fault=kui_games_scan_end();
#endif
    if(fault) return storage_failure(&b,fault);
#endif
    if(!released) {
        b.manual=MANUAL_UNCHECKED;
        ok=false;snprintf(out->message,sizeof(out->message),"Could not release SD storage. Check diagnostics.");
    }
    out->complete=true;counts(&b,out);out->done=out->total=0;
#if KUI_SCI2_NETWORK_GUI
    if(b.late_write && out->line_count<KUI_APP_LINES)
        snprintf(line(out),KUI_APP_LINE_CAP,"SCI2 preview write needed extra time.");
    if(b.read_retry && out->line_count<KUI_APP_LINES)
        snprintf(line(out),KUI_APP_LINE_CAP,"SCI2 read recovered. Card verified again.");
#endif
    out->stopped=out->stopped || stopped(&b);
    out->errors=b.skipped_connections+b.unreadable+(!ok && !out->stopped);
    out->passed=ok && !out->errors && !out->stopped;
    if(out->stopped)snprintf(out->message,sizeof(out->message),"Stopped. Completed downloads are on the card.");
    else if(ok && b.needs_internet)
        snprintf(out->message,sizeof(out->message),"%s",job->offline?
            "Discs scanned. Connection is Off, so nothing was downloaded.":b.link_lost?
            "Discs scanned. Connection failed; the rest was not downloaded.":
            "Discs scanned. No internet connection, nothing was downloaded.");
    else if(out->passed && job->unscanned && !b.started_game)
        snprintf(out->message,sizeof(out->message),"No new or unfinished games found.");
    else if(out->passed && job->retry_failed)
        snprintf(out->message,sizeof(out->message),"%s",!b.started_game && !b.gone?"No failed downloads to retry.":
                 b.missing || b.unknown?"Retry finished. Some media unavailable.":"Retry finished.");
    else if(out->passed && b.loose_bins)
        snprintf(out->message,sizeof(out->message),"Scan finished. Check possible extra BIN files.");
    else if(out->passed && (b.missing || b.unknown || b.folders_skipped))
        snprintf(out->message,sizeof(out->message),"Scan finished. Some media unavailable.");
    else if(out->passed)snprintf(out->message,sizeof(out->message),"%s",b.refresh_artwork?
        "Game media scan finished.":"Missing-media scan finished.");
    else if(ok && b.unreadable && !b.skipped_connections)
        snprintf(out->message,sizeof(out->message),"Scan finished. %u game%s could not be read.",
            b.unreadable,b.unreadable==1?"":"s");
    else if(ok) snprintf(out->message,sizeof(out->message),"Scan finished. Retry %u failed connection%s.",
        b.skipped_connections,b.skipped_connections==1?"":"s");
    /* Retain findings from the first game if it failed before completion. */
    bool publish=released && (job && job->retry_failed ?
        ok && !out->stopped && (b.started_game || b.gone) : ok || b.started_game);
    const char *state=out->stopped?"Stopped":ok?(b.skipped_connections || b.unreadable?"Completed with errors":"Completed"):"Incomplete";
    if(ok && !out->stopped && b.needs_internet && !b.skipped_connections && !b.unreadable) state="Completed (discs only)";
#if KUI_SCI2_NETWORK_GUI
    if(b.late_write && out->passed) state=b.read_retry?"Completed (SD retry + wait)":"Completed (SD wait)";
    else if(b.read_retry && out->passed) state="Completed (SD retry)";
#endif
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_SPECIAL_GUI
    if(pinned && publish && b.report) {
        finish_progress(&b,"Checking card for scan report...");
        if(!kui_games_scan_prepare_report()) publish=false;
    }
#endif
    unsigned ready=kui_media_scan_ms();
    if(publish && b.report) finish_progress(&b,"Saving scan report...");
    bool saved=kui_media_report_finish(b.report,state,publish);
    unsigned published=kui_media_scan_ms();
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_SPECIAL_GUI
    if(pinned) {
        b.report=NULL;
        finish_progress(&b,"Releasing SD card...");
        fault=kui_games_scan_end();
        if(fault) return storage_failure(&b,fault);
    }
#endif
    if(b.last_asset) {
        unsigned end=kui_media_scan_ms(),elapsed=end-finished;
        if(log) {
            log("Media last %s %ums, finish %ums",b.last_asset,b.last_ms,elapsed);
            log("Media ms net=%u art=%u SD=%u check=%u report=%u sync=%u",
                closed-finished,art_done-closed,released_at-art_done,ready-released_at,published-ready,end-published);
        }
        if(out->passed && (b.last_ms>=3000u || elapsed>=3000u) && out->line_count<7)
            snprintf(line(out),KUI_APP_LINE_CAP,"Last %s %us   Finish %us",
                b.last_asset,b.last_ms/1000u,elapsed/1000u);
    }
    if(log)log("Game media: %s; %s; %s",out->message,out->lines[0],out->lines[1]);
    if(publish && out->line_count<KUI_APP_LINES)
        snprintf(line(out),KUI_APP_LINE_CAP,"%s",saved?
            "Scan report: /KUI/media/last-scan.txt":"Could not save this scan report.");
    return b.manual==MANUAL_READABLE || b.manual==MANUAL_GUIDE;
}
