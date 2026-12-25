/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the real batch worker against paginated catalogue snapshots.
 * The separate image-backed network test checks the TCP/file implementation. */
#include "kui/games_media.h"
#include "kui/core.h"
#include "kui/games_media_storage.h"
#include "kui/artwork_cleanup.h"
#include "kui/media_scan_report.h"
#include "kui/internet.h"
#include "kui/internet_cover.h"
#include "kui/media_download.h"
#include "kui/games_covers.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct {
    unsigned opens,ends,releases,main_pages,group_pages,folder_pages,requests,checked,cached;
    unsigned seen[14][3],progress_updates;
    enum kui_artwork_mode expected_artwork_mode;
    bool selected_group,independent_media,saw_second_disc;
    bool saw_page,saw_conversion,saw_scaling;
    bool retry_manual,copy_manual,large_catalogue;
    struct kui_manual_batch *books;
    char at_connect[KUI_APP_LINE_CAP];
    struct kui_app_status latest;
    bool stopped,online,opened_sd,fail_mount;
    enum kui_internet_route route;
    enum kui_media_result inject;
    unsigned inject_at,inject_count,failed_page;
    bool us_manual;
    enum kui_media_reason inject_reason;
    unsigned cached_at,not_modified_at;
    struct kui_media_report_entry details[40];
    unsigned detail_count;
    char report_state[32];
    bool report_failed;
    bool fail_cleanup;
    unsigned cleanups,ms;
    bool linked,saw_close,saw_sweep,saw_save,saw_release,stop_close,stop_open,slow_last;
    bool saw_burrrn,saw_dorimaga;
    enum {REFRESHED,REFRESH_FAILS,REFRESH_STOPS,REFRESH_FAULTS} refresh;
    char order[48];
    const char *absent; /* The only path the card says it does not have. */
    const char *unreadable;
    unsigned unread;
    bool lose_card,linked_set;
    const char *unlisted,*replaced; /* On the card, but a new path or another disc. */
    unsigned gone_checks;
    enum kui_media_kind gone_from; /* The first kind that needs the missing file. */
    /* The list of finished games: what the card has, and what is written. */
    const struct kui_media_mark *marks;
    unsigned mark_count,mark_loads,mark_appends,added_count,append_size[80];
    bool marks_damaged,marks_fail,append_restart[80];
    struct kui_media_mark added[KUI_MEDIA_MARKS_MAX];
} state;
/* Cleanup, game list refresh, root listing and progress, as they happen. */
static void note(char c) {
    size_t n=strlen(state.order);
    if(n+1<sizeof(state.order))state.order[n]=c;
}

const char *kui_internet_preview_sample(const char *name) {(void)name;return NULL;}
const char *kui_internet_cover_name(const struct kui_games_disc_identity *id) {
    if(!strcmp(id->product,"T-0"))return "Cool Boarders Burrrn! (Japan) (Taikenban)";
    if(!strcmp(id->product,"T-12"))return "Dorimaga GD Vol. 1 (Japan)";
    return "Cool Boarders Burrrn! (Japan)";
}

#if KUI_SCI2_SPECIAL_GUI
#include "sci2_special_scan.inc"
#endif
struct kui_media_report_writer { int placeholder; };
static struct kui_media_report_writer writer;
unsigned kui_media_scan_ms(void) {return state.ms;}
struct kui_media_report_writer *kui_media_report_begin(bool all,unsigned kinds,kui_log_fn log) {
    (void)all;(void)kinds;(void)log;
    return &writer;
}
void kui_media_report_add(struct kui_media_report_writer *w,const struct kui_media_report_entry *entry) {
    assert(w==&writer && state.detail_count<40);
    state.details[state.detail_count++]=*entry;
}
bool kui_media_report_finish(struct kui_media_report_writer *w,const char *status,bool publish) {
#if KUI_SCI2_SPECIAL_GUI
    state.report_state[0]=0;
    if(w && publish) check_report(status);
#endif
    if(!w || !publish || state.report_failed) return false;
    snprintf(state.report_state,sizeof(state.report_state),"%s",status);
    return true;
}
void kui_media_report_trace(struct kui_media_report_writer *w,const char *line) {
    assert(w==&writer && line && *line);
}
uint32_t kui_crc32(uint32_t previous,const void *data,size_t size) {
    const unsigned char *p=data;
    uint32_t c=~previous;
    while(size--) {
        c^=*p++;
        for(unsigned i=0;i<8;i++)c=(c>>1)^(c&1u?0xedb88320u:0u);
    }
    return ~c;
}
unsigned kui_media_marks_load(struct kui_media_mark out[KUI_MEDIA_MARKS_MAX],bool *damaged,kui_log_fn log) {
    (void)log;
    assert(!state.mark_loads++ && !state.checked && !strchr(state.order,'r') && !*damaged);
    *damaged=state.marks_damaged;
    if(state.mark_count) memcpy(out,state.marks,state.mark_count*sizeof(*out));
    return state.mark_count;
}
bool kui_media_marks_append(const struct kui_media_mark *marks,unsigned count,bool restart,kui_log_fn log) {
    (void)log;
    /* After the list is read, before the connection closes and the card is
     * released for the report. */
    assert(state.mark_loads==1 && !state.saw_close && !state.saw_save && !state.releases);
    assert(state.mark_appends<80 && state.added_count+count<=KUI_MEDIA_MARKS_MAX && (count || restart));
    state.append_size[state.mark_appends]=count;state.append_restart[state.mark_appends++]=restart;
    memcpy(state.added+state.added_count,marks,count*sizeof(*marks));state.added_count+=count;
    return !state.marks_fail;
}
static bool stop(void) {return state.stopped;}
bool kui_artwork_cleanup_mounted(unsigned *removed,kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;
    assert(state.opened_sd && !cancel());
    ++state.cleanups; *removed=0;
    note('c');
    return !state.fail_cleanup;
}
struct kui_internet {unsigned active;};
static struct kui_internet mock;
#if !KUI_SCI2_SPECIAL_GUI
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;
    if(state.fail_mount)return KUI_GAMES_STORAGE_NO_CARD;
    state.opened_sd=true;
    return KUI_GAMES_STORAGE_OK;
}
bool kui_games_storage_absent(const char *path,kui_log_fn log) {
    (void)log;
    return state.absent && !strcmp(path,state.absent);
}
#endif
bool kui_games_library_scan(const char *root,bool rebuild,kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;
    assert(!strcmp(root,"/Games") && !rebuild && cancel && !cancel() && state.opened_sd && !state.checked);
    assert(!strcmp(state.latest.message,"Updating the game list..."));
    note('r');
    if(state.refresh==REFRESH_STOPS)state.stopped=true;
#if KUI_SCI2_SPECIAL_GUI
    if(state.refresh==REFRESH_FAULTS)card.error=KUI_SCAN_READ_TIMEOUT;
#endif
    return state.refresh==REFRESHED;
}
struct kui_internet *kui_internet_open(enum kui_internet_route route,kui_log_fn log,kui_cancel_fn cancel,char problem[128]) {
    (void)log;
    assert(!cancel() && state.opened_sd && !mock.active);
    ++state.opens;state.route=route;
    if(state.stop_open) state.stopped=true;
    if(!state.online) {strcpy(problem,"Adapter link down.");return NULL;}
    mock.active=1;
    return &mock;
}
const char *kui_internet_adapter(const struct kui_internet *s) {assert(s==&mock && s->active);return "Test adapter";}
const char *kui_internet_problem(const struct kui_internet *s) {assert(s==&mock && s->active);return state.inject==KUI_MEDIA_CONNECT_FAILED ? "Cannot connect: media.example.org:443" : "Certificate check failed.";}
void kui_internet_close(struct kui_internet *s) {assert(s==&mock && s->active && state.opened_sd);++state.ends;s->active=0;}
#if !KUI_SCI2_SPECIAL_GUI
bool kui_games_storage_release(void) {assert(!mock.active);state.opened_sd=false;++state.releases;return true;}
#endif

static void game(struct kui_games_entry *entry,unsigned id) {
    snprintf(entry->name,sizeof(entry->name),"Game %u",id);
    snprintf(entry->path,sizeof(entry->path),"/Games/Test %u/disc.gdi",id);
}
static struct kui_media_report_page source;
enum kui_media_report_result kui_media_report_read_page(unsigned cursor,struct kui_media_report_page *page,kui_log_fn log) {
    (void)log;
    assert(!cursor);
    *page=source;
    return KUI_MEDIA_REPORT_OK;
}
bool kui_games_library_retry_entry(const char *path,struct kui_games_entry *entry,kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;(void)cancel;
    unsigned id=12;
    (void)sscanf(path,"/Games/Test %u/",&id);
    memset(entry,0,sizeof(*entry));game(entry,id);
    return !strcmp(path,entry->path) && !(state.unlisted && !strcmp(path,state.unlisted));
}
bool kui_games_library_media_disc1(const struct kui_games_entry *entry,char path[KUI_GAMES_FILE_CAP]) {
    (void)entry;(void)path;assert(0);return false;
}
enum kui_games_identity_result kui_games_media_identity(const char *path,struct kui_games_disc_identity *out,
        kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;(void)cancel;
    if(state.absent && !strcmp(path,state.absent)) return KUI_GAMES_IDENTITY_ERROR;
    unsigned id;
    assert(sscanf(path,"/Games/Test %u/disc.gdi",&id)==1);
    snprintf(out->product,sizeof(out->product),"T-%u",state.replaced && !strcmp(path,state.replaced)?99u:id);
    return KUI_GAMES_IDENTITY_FOUND;
}
bool kui_games_library_rows(const char *root,const char *group,unsigned offset,unsigned view,
        struct kui_games_page *page,kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;
    assert(cancel && !cancel() && view==KUI_GAMES_VIEW_SAVED);
    memset(page,0,sizeof(*page));
    note('l');
    if(state.large_catalogue) {
        assert(!*group && offset<=KUI_GAMES_SCAN_MAX);
        page->total=KUI_GAMES_SCAN_MAX+1;
        page->count=page->total-offset;
        if(page->count>8)page->count=8;
        page->has_more=offset+page->count<page->total;
        for(unsigned i=0;i<page->count;i++)game(&page->entries[i],offset+i);
    } else if(*group && state.selected_group) {
        assert(!strcmp(root,"/Games/Category") && !strcmp(group,"two-discs") && offset<2);
        ++state.group_pages;
        page->count=1;page->total=2;page->has_more=offset==0;
        game(&page->entries[0],10+offset);
        page->entries[0].disc=1+offset;
        if(!state.independent_media)strcpy(page->entries[0].media_disc1_key,"0123456789abcdef0123456789abcdef");
    } else if(!strcmp(root,"/Games/Category")) {
        assert(!*group && !offset);
        ++state.folder_pages;
        game(&page->entries[0],13);
        page->count=page->total=1;
    } else if(*group) {
        assert(!strcmp(root,"/Games") && !strcmp(group,"two-discs") && !offset);
        ++state.group_pages;
        page->count=page->total=2;
        game(&page->entries[0],10);game(&page->entries[1],11);
        strcpy(page->entries[1].cover_path,"/Custom/disc2.png");
        if(state.linked_set) for(unsigned i=0;i<2;i++)
            strcpy(page->entries[i].media_disc1_key,"0123456789abcdef0123456789abcdef");
    } else {
        assert(!strcmp(root,"/Games") && (offset==0 || offset==8));
        ++state.main_pages;
        page->total=12;page->count=offset?4:8;page->has_more=!offset;
        for(unsigned i=0;i<page->count;i++)game(&page->entries[i],offset+i);
        if(!offset)page->entries[5].disabled=true;
        else {
            strcpy(page->entries[1].group,"two-discs");
            strcpy(page->entries[1].cover_path,"/Custom/group.png");
            page->entries[2].directory=true;strcpy(page->entries[2].path,"/Games/Category");
            game(&page->entries[3],12);
        }
    }
    return true;
}
enum kui_media_result kui_media_fetch_internet(struct kui_media_game *game,
        enum kui_media_kind kind,kui_media_connect_fn connect,kui_log_fn log,kui_cancel_fn cancel,kui_media_progress_fn progress,void *ctx) {
    const struct kui_games_entry *entry=game->entry;
    (void)log;
    assert(!cancel());
    assert(!entry->directory && !entry->disabled && !entry->group[0]);
    assert(game->artwork_mode==state.expected_artwork_mode);
#if KUI_SCI2_SPECIAL_GUI
    if(fail_lookup(kind,connect,ctx)) return KUI_MEDIA_ERROR;
#endif
    if(state.inject_reason==KUI_MEDIA_REASON_LOOSE_BIN) {
        assert(!state.checked++ && kind==KUI_MEDIA_COVER);
        game->reason=state.inject_reason;
        return KUI_MEDIA_UNIDENTIFIED;
    }
    if(state.absent && kind>=state.gone_from && !strcmp(entry->path,state.absent)) {
        ++state.gone_checks;
        return KUI_MEDIA_ERROR;
    }
    /* The game itself, or the first disc of its set, cannot be read. */
    if((state.unreadable && !strcmp(entry->path,state.unreadable)) ||
       (state.linked_set && kind==KUI_MEDIA_MANUAL && !strcmp(entry->path,"/Games/Test 11/disc.gdi"))) {
        ++state.unread;
        state.fail_mount=state.lose_card;
#if KUI_SCI2_SPECIAL_GUI
        (void)kui_games_storage_done(false);
#endif
        return KUI_MEDIA_ERROR;
    }
    if(!state.books)state.books=game->manual_batch;
    assert(state.books && state.books==game->manual_batch);
    if(state.large_catalogue) {
        assert(kind==KUI_MEDIA_COVER);
        ++state.checked;
        return KUI_MEDIA_EXISTING;
    }
    unsigned id;
    assert(sscanf(entry->name,"Game %u",&id)==1 && id<14 && kind<=KUI_MEDIA_PREVIEW);
    assert(!state.seen[id][kind]++);
    game->provider_responded=false;
#if KUI_SCI2_SPECIAL_GUI
    if(state.linked && kind==KUI_MEDIA_COVER) ++card.epoch;
#endif
    if(state.slow_last) state.ms+=9000u;
    if(++state.checked<=state.cached || state.checked==state.cached_at)return KUI_MEDIA_EXISTING;
    if(kind==KUI_MEDIA_MANUAL && state.copy_manual) {
        progress(ctx,KUI_MEDIA_MANUAL_COPY,0,0);
        assert(!strcmp(state.latest.message,"Copying manual: Game 12"));
        progress(ctx,KUI_MEDIA_RECEIVE,512,1024);
        assert(!strcmp(state.latest.message,"Copying manual: Game 12"));
        return KUI_MEDIA_INSTALLED;
    }
    char product[11];
    snprintf(product,sizeof(product),"T-%u",id);
    if(game->identity.product[0])assert(!strcmp(game->identity.product,product));
    else strcpy(game->identity.product,product);
    if(game->offline)return KUI_MEDIA_NEEDS_INTERNET;
    struct kui_internet *session=connect(ctx);
    if(!session)return KUI_MEDIA_ERROR;
    assert(session==&mock && session->active);
    if(++state.requests==state.not_modified_at) {
        assert(kind==KUI_MEDIA_COVER && game->artwork_mode==KUI_ART_CHECK);
        game->provider_responded=true;
        return KUI_MEDIA_EXISTING;
    }
    if(id==10 && !state.selected_group)assert(!strcmp(entry->cover_path,"/Custom/group.png"));
    if(id==11 && !state.selected_group)assert(!strcmp(entry->cover_path,"/Custom/disc2.png"));
    if(kind==KUI_MEDIA_MANUAL && state.retry_manual) {
        progress(ctx,KUI_MEDIA_MANUAL_PAGE,2,12);
        progress(ctx,KUI_MEDIA_PAGE_CONNECT,2,0);
        assert(strstr(state.latest.lines[1],"Connecting to website") && !state.latest.done);
        progress(ctx,KUI_MEDIA_PAGE_WAIT,12,0);
        assert(strstr(state.latest.lines[1],"Waiting for page data") && strstr(state.latest.lines[1],"12s elapsed"));
        progress(ctx,KUI_MEDIA_RECEIVE,17*1024,56*1024);
        progress(ctx,KUI_MEDIA_PAGE_RECEIVE,19,0);
        assert(strstr(state.latest.lines[1],"Receiving page data") && strstr(state.latest.lines[1],"19s elapsed"));
        assert(!strcmp(state.latest.message,"Manual page 2 of 12: Game 12"));
        assert(state.latest.done==17*1024 && state.latest.total==56*1024);
        progress(ctx,KUI_MEDIA_MANUAL_RESUME,2,12);
        assert(!strcmp(state.latest.message,"Resuming page 2 of 12: Game 12"));
        progress(ctx,KUI_MEDIA_MANUAL_RETRY,2,12);
        assert(strstr(state.latest.lines[1],"Unavailable assets"));
        assert(!state.latest.done && !state.latest.total);
        assert(!strcmp(state.latest.message,"Retrying page 2 of 12: Game 12"));
        progress(ctx,KUI_MEDIA_RECEIVE,512,1024);
        assert(!strcmp(state.latest.message,"Retrying page 2 of 12: Game 12"));
        assert(state.latest.done==512 && state.latest.total==1024);
        progress(ctx,KUI_MEDIA_MANUAL_PDF,0,0);
        assert(!state.latest.done && !state.latest.total);
    } else if(kind==KUI_MEDIA_MANUAL)progress(ctx,KUI_MEDIA_MANUAL_PAGE,1,5);
    progress(ctx,KUI_MEDIA_RECEIVE,512,1024);
    if(kind==KUI_MEDIA_PREVIEW && id==0) {
        assert(!strcmp(state.latest.lines[1],KUI_SAMPLE_BURRRN_TRIAL));
        state.saw_burrrn=true;
    } else if(kind==KUI_MEDIA_PREVIEW && id==12) {
        assert(!strcmp(state.latest.lines[1],KUI_SAMPLE_DORIMAGA_1));
        state.saw_dorimaga=true;
    } else assert(!strstr(state.latest.lines[1],"Online sample"));
    if(state.retry_manual) {
        assert(!strcmp(state.latest.message,"Manual PDF: Game 12"));
        assert(strstr(state.latest.lines[0],"Games checked: 0 "));
    }
    if(kind==KUI_MEDIA_PREVIEW)progress(ctx,KUI_MEDIA_CONVERTING,0,0);
    if(kind==KUI_MEDIA_COVER)progress(ctx,KUI_MEDIA_COVER_SCALING,0,0);
    if(state.requests==state.inject_at || (state.requests>state.inject_at && state.requests-state.inject_at<state.inject_count)) {
        if(state.inject==KUI_MEDIA_STOPPED)state.stopped=true;
        game->reason=state.inject_reason;
        game->failed_page=state.failed_page;
        if(game->reason==KUI_MEDIA_REASON_AVC_MEMORY || game->reason==KUI_MEDIA_REASON_AVC_LIMIT) {
            game->avc_available=5*1024*1024;
            game->avc_peak=3700000;
            game->avc_denied=game->reason==KUI_MEDIA_REASON_AVC_MEMORY?554163:0;
        }
        game->us_manual=state.us_manual;
        return state.inject;
    }
    if(id==0 && kind==KUI_MEDIA_COVER) {
        game->reason=KUI_MEDIA_REASON_NOT_LISTED;
        return KUI_MEDIA_MISSING;
    }
    if(id==1 && kind==KUI_MEDIA_COVER) {
        game->reason=KUI_MEDIA_REASON_NO_RELEASE;
        return KUI_MEDIA_UNIDENTIFIED;
    }
    if(entry->cover_path[0] && kind==KUI_MEDIA_COVER)return KUI_MEDIA_EXISTING;
    game->provider_responded=true;
    if(id==10 && kind==KUI_MEDIA_MANUAL)return KUI_MEDIA_ORIGINAL;
    return KUI_MEDIA_INSTALLED;
}
static void report(const struct kui_app_status *out) {
    state.latest=*out;
    if(!strcmp(out->message,"Closing internet connection...")) {
        assert(!state.ends && !out->complete && !out->done && !out->total);
        state.saw_close=true;
        if(state.stop_close) state.stopped=true;
    }
    if(!strcmp(out->message,"Checking replaced artwork..."))state.saw_sweep=true;
    if(!strcmp(out->message,"Saving scan report...")) {
        assert(!out->complete && !out->done && !out->total);
        state.saw_save=true;
    }
    if(!strcmp(out->message,"Releasing SD card..."))state.saw_release=true;
    if(!strncmp(out->message,"Connecting ",11)) {
        assert(!state.opens && out->line_count>=2);
        strcpy(state.at_connect,out->lines[0]);
    }
    if(strstr(out->message,"Disc 2 - Game 11"))state.saw_second_disc=true;
    if(!strncmp(out->message,"Manual page 1 of 5:",19))state.saw_page=true;
    if(!strncmp(out->message,"Resizing box art:",17))state.saw_scaling=true;
    if(!strncmp(out->message,"Preparing preview:",18)) {
        assert(!out->total && !out->done);
        state.saw_conversion=true;
    }
    if(out->total) {
        assert((out->total==1024 && out->done==512) ||
               (state.retry_manual && out->total==56*1024 && out->done==17*1024));
        ++state.progress_updates;
    }
}
static void reset(void) {memset(&state,0,sizeof(state));state.online=true;}
static void retry_jobs(void) {
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.retry_failed=true,.kinds=7};
    const char *const kinds[]={"Artwork","Manual page 13","Preview"};
    for(unsigned i=0;i<3;i++) {
        reset();
        source=(struct kui_media_report_page){.total=1,.count=1,.entries={{
            .category="Connection failure",.path="/Games/Test 12/disc.gdi",.product="T-12",.title="Game 12"}}};
        strcpy(source.entries[0].asset,kinds[i]);
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && state.checked==1 && state.seen[12][i]==1 && state.requests==1);
        assert(!state.main_pages && !state.folder_pages && !state.cleanups && !state.order[0]);
    }
    /* Of a mixed report only the failed file is asked for again. The other
     * rows are copied. Asking for one of them would fail its path check. */
    reset();
    source=(struct kui_media_report_page){.total=4,.count=4,.entries={
        {.category="Unavailable",.asset="Preview",.path="/Games/Test 2/disc.gdi",.product="T-2",.title="Game 2"},
        {.category="Connection failure",.asset="Preview",.path="/Games/Test 12/disc.gdi",.product="T-12",.title="Game 12"},
        {.category="Failed",.asset="Artwork",.path="/Games/Test 3/disc.gdi",.product="T-3",.title="Game 3"},
        {.category="Unmatched",.asset="Artwork",.path="/Games/Test 4/disc.gdi",.title="Game 4"}}};
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==1 && state.requests==1 && state.seen[12][KUI_MEDIA_PREVIEW]==1);
    assert(state.detail_count==3 && !strcmp(state.details[0].title,"Game 2") &&
        !strcmp(state.details[1].title,"Game 3") && !strcmp(state.details[2].title,"Game 4"));
    source=(struct kui_media_report_page){.total=1,.count=1,.entries={{
        .category="Connection failure",.asset="Preview",.product="T-12",.title="Game 12"}}};
    reset();strcpy(source.entries[0].path,"/Games/../Bad.cdi");
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && !state.opens && !state.checked && !state.report_state[0]);
    reset();source.next=1;source.first=1;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && !state.opens && !state.checked && !state.report_state[0]);
    puts("PASS exact artwork, manual and preview retries, stale path and invalid page");
}
/* Only a scan of every game reads the card's folders first. */
static void refresh_jobs(void) {
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.kinds=KUI_GAMES_MEDIA_ART};
    static const char saved[]="Could not update the game list. Used the saved one.";
    for(unsigned i=REFRESHED;i<=REFRESH_FAILS;i++) {
        reset();state.cached=100;state.refresh=i;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && state.checked==12 && !strncmp(state.order,"crl",3) && !strchr(state.order+3,'r'));
        assert(!strcmp(status.lines[2],i?saved:"Scan report: /KUI/media/last-scan.txt"));
        assert(!strcmp(status.message,"Missing-media scan finished.") && !strcmp(state.report_state,"Completed"));
    }
    reset();state.refresh=REFRESH_FAILS;state.absent="/Games";
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.complete && !status.passed && !status.stopped && status.errors==1 && !strcmp(state.order,"cr"));
    assert(!strcmp(status.message,"No /Games folder on this card.") && !state.checked && !state.report_state[0]);
    reset();state.refresh=REFRESH_STOPS;state.absent="/Games";
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.complete && status.stopped && !status.errors && !strcmp(state.order,"cr"));
    assert(!strncmp(status.message,"Stopped.",8) && !state.checked && !state.report_state[0]);
#if KUI_SCI2_SPECIAL_GUI
    reset();state.refresh=REFRESH_FAULTS;state.absent="/Games";
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.complete && !status.passed && !status.stopped && status.errors==1 && !strcmp(state.order,"cr"));
    assert(strstr(status.message,"SCI2 SD read timed out") && !state.checked && !state.report_state[0]);
    memset(&card,0,sizeof(card));
#endif
    /* One game and a disc set. retry_jobs() covers Retry. */
    job=(struct kui_games_media_job){.kinds=KUI_GAMES_MEDIA_ART};
    game(&job.selected,12);
    reset();state.cached=100;state.refresh=REFRESH_FAILS;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==1 && !strchr(state.order,'r'));
    strcpy(job.selected_root,"/Games/Category");strcpy(job.selected.group,"two-discs");
    reset();state.cached=100;state.refresh=REFRESH_FAILS;state.selected_group=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==2 && !strncmp(state.order,"cll",3) && !strchr(state.order,'r'));
    puts("PASS game list refresh: order, saved list after a failure, no folder, Stop and fault; one game and a set do not refresh");
}
/* A scan of every game, and nothing else, goes on without a connection. */
static void offline_jobs(void) {
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.kinds=7};
    /* A set asks once for each shared kind, not once for each disc. */
    reset();state.online=false;state.selected_group=true;
    kui_games_media_run(&(struct kui_games_media_job){.kinds=7,.selected_root="/Games/Category",
        .selected={.path="/Games/Test 10/disc.gdi",.group="two-discs",.media_disc1_key="0123456789abcdef0123456789abcdef"}},
        &status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.opens==1 && state.checked==1);
    assert(!strcmp(status.message,"Adapter link down.") && !strcmp(state.report_state,"Incomplete"));
    /* One game: no connection is an error, as is a failed one. */
    struct kui_games_media_job one={.kinds=7};game(&one.selected,12);
    reset();state.online=false;state.cached=1;
    kui_games_media_run(&one,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.opens==1 && state.checked==2 && state.releases==1);
    assert(!strcmp(status.message,"Adapter link down.") && !strcmp(state.report_state,"Incomplete"));
    assert(state.detail_count==1 && !strcmp(state.details[0].category,"Failed") && !strcmp(state.details[0].reason,"Adapter link down."));
    /* Retry: the first file without a connection and the third failure end it. */
    struct kui_games_media_job again={.all=true,.retry_failed=true,.kinds=7};
    struct kui_media_report_page failed={.total=4,.count=4};
    for(unsigned i=0;i<4;i++) {
        struct kui_media_report_entry *e=&failed.entries[i];
        *e=(struct kui_media_report_entry){.category="Connection failure",.asset="Preview"};
        snprintf(e->path,sizeof(e->path),"/Games/Test %u/disc.gdi",i+2);
        snprintf(e->product,sizeof(e->product),"T-%u",i+2);
    }
    reset();source=failed;state.online=false;
    kui_games_media_run(&again,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.opens==1 && state.checked==1 && !state.report_state[0]);
    assert(!strcmp(status.message,"Adapter link down."));
    reset();source=failed;state.inject=KUI_MEDIA_CONNECT_FAILED;state.inject_at=1;state.inject_count=4;
    kui_games_media_run(&again,&status,NULL,stop,report);
    assert(!status.passed && status.errors==3 && state.requests==3 && state.checked==3 && !state.report_state[0]);
    assert(!strcmp(status.message,"Scan stopped after three connection failures. Retry later."));
    /* Stop while connecting is a stop, not a scan without a connection. */
    reset();state.online=false;state.stop_open=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.stopped && !status.passed && state.opens==1 && state.checked==1 && !strcmp(state.report_state,"Stopped"));
    /* Told not to connect: every game or one, with the card's files kept. */
    job.offline=one.offline=true;
    reset();state.cached=4;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.opens && state.checked==36 && !strcmp(state.report_state,"Completed (discs only)"));
    assert(!strcmp(status.message,"Discs scanned. Connection is Off, so nothing was downloaded."));
    assert(!strcmp(status.lines[2],"Not downloaded, needs a connection: 32 files") && strstr(status.lines[3],"Scan report"));
    reset();state.cached=100;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.opens && !strcmp(status.message,"Missing-media scan finished.") && !strcmp(state.report_state,"Completed"));
    reset();state.cached=1;
    kui_games_media_run(&one,&status,NULL,stop,report);
    assert(status.passed && !state.opens && state.checked==3 && strstr(status.message,"Connection is Off"));
    assert(!strcmp(status.lines[2],"Not downloaded, needs a connection: 2 files"));
    /* Retry only downloads. */
    again.offline=true;
    reset();source=failed;
    kui_games_media_run(&again,&status,NULL,stop,report);
    assert(!status.passed && !state.opens && !state.checked && !strncmp(status.message,"Select a game",13));
    puts("PASS no connection: a scan of every game finishes the discs; one game, a set, Retry and Stop end as before");
}
/* A game that cannot be read is one row of a scan of every game. */
static void unreadable_jobs(void) {
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.kinds=7};
    const char *const three="/Games/Test 3/disc.gdi";
    static const char reason[]="Could not read this game or save its files.";
    reset();state.cached=100;state.unreadable=three;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && !status.stopped && status.errors==1 && state.unread==1 && !state.opens);
    assert(state.checked==33 && state.seen[12][KUI_MEDIA_PREVIEW] && strstr(status.lines[0],"Games checked: 11 "));
    assert(!strcmp(status.message,"Scan finished. 1 game could not be read."));
    assert(!strcmp(status.lines[2],"Failed Artwork: Game 3"));
    assert(!strcmp(status.lines[3],"Could not be read: 1. Start scan tries them again."));
    assert(!strcmp(state.report_state,"Completed with errors") && state.detail_count==1);
    assert(!strcmp(state.details[0].category,"Failed") && !strcmp(state.details[0].path,three) && !strcmp(state.details[0].reason,reason));
    /* With a download that failed as well, Retry comes first. */
    reset();state.unreadable=three;state.inject=KUI_MEDIA_CONNECT_FAILED;state.inject_at=2;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.errors==2 && !strcmp(status.message,"Scan finished. Retry 1 failed connection."));
    assert(state.seen[12][KUI_MEDIA_PREVIEW] && !strcmp(state.report_state,"Completed with errors"));
    /* Without a connection the report still names the errors. */
    for(unsigned i=0;i<2;i++) {
        reset();state.online=false;state.cached=4;state.unreadable=three;job.offline=i;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(!status.passed && status.errors==1 && state.unread==1 && state.detail_count==1);
        assert(!strcmp(state.report_state,"Completed with errors"));
    }
    job.offline=false;
    /* A card that no longer opens ends the scan. */
    reset();state.cached=100;state.unreadable=three;state.lose_card=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.unread==1 && !state.seen[4][0] && state.checked==9);
#if !KUI_SCI2_SPECIAL_GUI
    assert(!strcmp(status.message,"Artwork failed for Game 3. Check diagnostics.") && !strcmp(state.report_state,"Incomplete"));
#else /* The end of the session says so first, and no report is written. */
    assert(!state.report_state[0]);memset(&card,0,sizeof(card));
#endif
    assert(state.detail_count==1);
    /* Disc 1 of a set is gone: its own row, one for Disc 2, and on. */
    reset();state.cached=100;state.linked_set=true;state.absent="/Games/Test 10/disc.gdi";state.gone_from=KUI_MEDIA_MANUAL;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.errors==1 && state.gone_checks==1 && state.unread==1 && state.detail_count==2);
    assert(!strcmp(state.details[0].category,"Not on card") && !strcmp(state.details[1].category,"Failed"));
    assert(!strcmp(state.details[1].path,"/Games/Test 11/disc.gdi") && !strcmp(state.details[1].asset,"Manual"));
    assert(state.seen[13][KUI_MEDIA_PREVIEW] && state.seen[12][KUI_MEDIA_PREVIEW]);
    /* One selected game still ends with its own message. */
    struct kui_games_media_job one={.kinds=7};game(&one.selected,3);
    reset();state.unreadable=three;
    kui_games_media_run(&one,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && !strcmp(state.report_state,"Incomplete"));
    assert(!strncmp(status.lines[3],"Scan report",11));
    assert(!strcmp(status.message,"Artwork failed for Game 3. Check diagnostics."));
    puts("PASS a game that cannot be read is listed once and the scan goes on; a lost card ends it");
}
static struct kui_media_mark mark(unsigned id,unsigned kinds) {
    char path[40];
    snprintf(path,sizeof(path),"/Games/Test %u/disc.gdi",id);
    uint32_t crc=kui_crc32(0,path,strlen(path));
    return (struct kui_media_mark){crc,KUI_MEDIA_MARK_CHECK(crc,kinds)};
}
/* This scan wrote game id once, with these kinds. 0: it did not write it. */
static bool recorded(unsigned id,unsigned kinds) {
    struct kui_media_mark want=mark(id,kinds);
    unsigned found=0,same=0;
    for(unsigned i=0;i<state.added_count;i++) if(state.added[i].path_crc==want.path_crc) {
        ++found;same+=state.added[i].check==want.check;
    }
    return kinds?found==1 && same==1:!found;
}
static void appended(unsigned count,bool restart) {
    assert(state.mark_loads==1 && state.mark_appends==1 && state.append_size[0]==count && state.append_restart[0]==restart);
}
static const unsigned games[]={0,1,2,3,4,6,7,8,10,11,13,12};
/* A scan of every game notes on the card which games it finished. */
static void marks_jobs(void) {
    static struct kui_media_mark before[KUI_MEDIA_MARKS_MAX];
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.kinds=7};
    reset();state.cached=100;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed);appended(12,false);
    for(unsigned i=0;i<12;i++)assert(recorded(games[i],7));
    /* The same scan again adds nothing. */
    memcpy(before,state.added,12*sizeof(*before));
    reset();state.cached=100;state.marks=before;state.mark_count=12;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==36 && state.mark_loads==1 && !state.mark_appends);
    /* Box art first, then manuals as well. */
    for(unsigned i=0;i<12;i++)before[i]=mark(games[i],1);
    reset();state.cached=100;state.marks=before;state.mark_count=12;job.kinds=3;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(12,false);for(unsigned i=0;i<12;i++)assert(recorded(games[i],3));
    job.kinds=7;
    /* No source, no matching release and PDF only are answers. A failed
     * connection, a missing one, a missing game and a read error are not. */
    reset();state.inject_at=2;state.inject=KUI_MEDIA_CONNECT_FAILED;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(11,false);assert(status.errors==1 && recorded(0,0) && recorded(1,7) && recorded(10,7) && recorded(12,7));
    reset();
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(12,false);assert(recorded(0,7));
    /* No decoder on the card and a busy drive are for the owner to end. */
    for(unsigned i=0;i<2;i++) {
        reset();state.inject_at=2;state.inject=KUI_MEDIA_MISSING;
        state.inject_reason=i?KUI_MEDIA_REASON_AVC_BUSY:KUI_MEDIA_REASON_AVC_MODULE;
        kui_games_media_run(&job,&status,NULL,stop,report);
        appended(11,false);assert(recorded(0,0) && recorded(1,7) && recorded(12,7));
    }
    reset();state.online=false;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==36 && state.mark_loads==1 && !state.mark_appends);
    reset();state.online=false;state.cached=4;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(1,false);assert(recorded(0,7) && recorded(1,0));
    job.offline=true;reset();state.cached=4;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(1,false);assert(recorded(0,7) && !state.opens);job.offline=false;
    reset();state.cached=100;state.absent="/Games/Test 3/disc.gdi";
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(11,false);assert(status.passed && recorded(3,0));
    reset();state.cached=100;state.unreadable="/Games/Test 4/disc.gdi";
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(11,false);assert(status.errors==1 && recorded(4,0));
    /* Stop, and an error that ends the scan, keep the games before them. */
    for(unsigned i=0;i<2;i++) {
        reset();state.inject_at=14;state.inject=i?KUI_MEDIA_LIMITED:KUI_MEDIA_STOPPED;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(!status.passed && status.stopped==!i && state.seen[6][0]);appended(5,false);
        for(unsigned n=0;n<5;n++)assert(recorded(n,7));
    }
    /* A damaged list is written again with what could be read of it. */
    for(unsigned i=0;i<4;i++)before[i]=mark(20+i,7);
    reset();state.cached=100;state.marks=before;state.mark_count=4;state.marks_damaged=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(16,true);assert(!memcmp(state.added,before,4*sizeof(*before)) && recorded(12,7));
    /* A full one starts again with the games of this scan. */
    for(unsigned i=0;i<KUI_MEDIA_MARKS_MAX;i++)before[i]=mark(1000+i,7);
    reset();state.cached=100;state.marks=before;state.mark_count=KUI_MEDIA_MARKS_MAX;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(12,true);for(unsigned i=0;i<12;i++)assert(recorded(games[i],7));
    /* A card that takes no list changes nothing else, and is asked once. */
    reset();state.cached=100;state.marks_fail=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    appended(12,false);assert(status.passed && !strcmp(state.report_state,"Completed"));
#if KUI_SCI2_SPECIAL_GUI
    reset();state.marks_damaged=true;state.refresh=REFRESH_FAULTS;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && state.mark_loads==1 && !state.mark_appends);
    memset(&card,0,sizeof(card));
#endif
    /* Every 32 games, so that a power cut costs the last few only. */
    reset();state.large_catalogue=true;job.kinds=KUI_GAMES_MEDIA_ART;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(state.mark_appends==63 && state.added_count==KUI_GAMES_SCAN_MAX && state.append_size[62]==16);
    for(unsigned i=0;i<62;i++)assert(state.append_size[i]==32 && !state.append_restart[i]);
    assert(recorded(0,1) && recorded(31,1) && recorded(32,1) && recorded(1999,1));
    /* One game, a disc set and Retry leave the list alone. */
    job=(struct kui_games_media_job){.kinds=7};game(&job.selected,12);
    reset();state.cached=100;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.mark_loads && !state.mark_appends);
    strcpy(job.selected_root,"/Games/Category");strcpy(job.selected.group,"two-discs");
    reset();state.cached=100;state.selected_group=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.mark_loads && !state.mark_appends);
    reset();job=(struct kui_games_media_job){.all=true,.retry_failed=true,.kinds=7};
    source=(struct kui_media_report_page){.total=1,.count=1,.entries={{.category="Connection failure",
        .asset="Preview",.path="/Games/Test 12/disc.gdi",.product="T-12",.title="Game 12"}}};
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.requests==1 && !state.mark_loads && !state.mark_appends);
    puts("PASS a scan of every game records the finished ones; Stop, failures, damage, a full list; other jobs do not");
}
/* "New or unfinished" leaves out the games that are on the list. */
static void unscanned_jobs(void) {
    static struct kui_media_mark before[KUI_MEDIA_MARKS_MAX];
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.unscanned=true,.kinds=KUI_GAMES_MEDIA_ART};
    static const char finished[]="Finished by an earlier scan, skipped: %u";
    char expected[KUI_APP_LINE_CAP];
    for(unsigned i=0;i<12;i++)before[i]=mark(games[i],1);
    reset();state.cached=100;state.marks=before;state.mark_count=6;
    kui_games_media_run(&job,&status,NULL,stop,report);
    snprintf(expected,sizeof(expected),finished,6u);
    assert(status.passed && state.checked==6 && !strcmp(status.lines[2],expected) && strstr(status.lines[0],"Games checked: 6 "));
    assert(!strcmp(status.message,"Missing-media scan finished.") && !strcmp(state.report_state,"Completed"));
    for(unsigned i=0;i<12;i++)assert(state.seen[games[i]][0]==(i>=6));
    appended(6,false);for(unsigned i=0;i<12;i++)assert(recorded(games[i],i<6?0:1));
    /* Without the list, or in a scan of every game, nothing is left out. */
    reset();state.cached=100;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==12 && !strstr(status.lines[2],"skipped"));appended(12,false);
    job.unscanned=false;reset();state.cached=100;state.marks=before;state.mark_count=6;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==12 && !strstr(status.lines[2],"skipped"));appended(6,false);
    /* Manuals were not finished: every game is checked for both kinds. */
    job.unscanned=true;job.kinds=3;
    reset();state.cached=100;state.marks=before;state.mark_count=12;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==24 && !strstr(status.lines[2],"skipped"));appended(12,false);
    /* Two records of one game add up. */
    before[12]=mark(0,2);
    reset();state.cached=100;state.marks=before;state.mark_count=13;
    kui_games_media_run(&job,&status,NULL,stop,report);
    snprintf(expected,sizeof(expected),finished,1u);
    assert(state.checked==22 && !state.seen[0][0] && !strcmp(status.lines[2],expected));appended(11,false);
    /* Everything is finished. The list of games was still read again. */
    job.kinds=1;reset();state.marks=before;state.mark_count=12;
    kui_games_media_run(&job,&status,NULL,stop,report);
    snprintf(expected,sizeof(expected),finished,12u);
    assert(status.passed && !state.checked && !state.opens && !state.mark_appends && !strncmp(state.order,"crl",3));
    assert(!strcmp(status.message,"No new or unfinished games found.") && !strcmp(status.lines[2],expected));
    assert(!strcmp(state.report_state,"Completed") && !state.detail_count);
    /* A stop, then the rest: no game twice and none left out. */
    unsigned done[14]={0};
    static struct kui_media_mark kept[5];
    job.kinds=7;reset();state.inject_at=14;state.inject=KUI_MEDIA_STOPPED;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.stopped);appended(5,false);memcpy(kept,state.added,sizeof(kept));
    for(unsigned i=0;i<14;i++)done[i]=state.seen[i][KUI_MEDIA_PREVIEW];
    reset();state.cached=100;state.marks=kept;state.mark_count=5;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==21);appended(7,false);
    for(unsigned i=0;i<12;i++) if(games[i]!=1) /* No matching release: only its cover was asked for. */
        assert(state.seen[games[i]][KUI_MEDIA_PREVIEW]+done[games[i]]==1);
    assert(!state.seen[1][0]);
    /* A full list is used and left as it is. */
    for(unsigned i=0;i<KUI_MEDIA_MARKS_MAX;i++)before[i]=mark(i<6?games[i]:1000+i,7);
    reset();state.cached=100;state.marks=before;state.mark_count=KUI_MEDIA_MARKS_MAX;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==18 && !state.mark_appends);
    /* A library over the limit is finished in parts. */
    for(unsigned i=0;i<KUI_GAMES_SCAN_MAX;i++)before[i]=mark(i,1);
    job.kinds=1;reset();state.large_catalogue=true;state.marks=before;state.mark_count=KUI_GAMES_SCAN_MAX;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==1 && recorded(KUI_GAMES_SCAN_MAX,1));appended(1,false);
    /* Jobs that make no sense are refused before the card is opened. */
    for(unsigned i=0;i<3;i++) {
        job=(struct kui_games_media_job){.all=i!=0,.unscanned=true,.kinds=1,.retry_failed=i==1,
            .artwork_mode=i==2?KUI_ART_REDOWNLOAD:KUI_ART_MISSING};
        game(&job.selected,12);reset();
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(!status.passed && !state.checked && !state.mark_loads && !strcmp(status.message,"Select a game and choose a media type."));
    }
    puts("PASS New or unfinished: finished games are skipped, by kind; after a stop it goes on; full list and nothing left");
}
static void gone_row(const struct kui_media_report_entry *e,const char *asset,const char *path) {
    assert(!strcmp(e->category,"Not on card") && !strcmp(e->asset,asset) && !strcmp(e->path,path));
    assert(!strcmp(e->reason,"No longer on the card. Refresh library updates the list."));
}
/* An old list names a game or a folder the card no longer has. */
static void gone_jobs(void) {
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.kinds=7};
    const char *const last="/Games/Test 0/disc.gdi";
    for(unsigned from=KUI_MEDIA_COVER;from<=KUI_MEDIA_PREVIEW;from++) {
        reset();state.cached=100;state.absent=last;state.gone_from=from;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && !status.errors && state.gone_checks==1 && state.checked==33+from);
        assert(state.seen[12][KUI_MEDIA_PREVIEW] && strstr(status.lines[0],"Games checked: 11 "));
        assert(strstr(status.lines[1],"Unavailable assets: 0") && strstr(status.lines[1],"Unmatched games: 0"));
        assert(!strcmp(status.lines[2],"No longer on the card: 1") && !strcmp(state.report_state,"Completed"));
        assert(state.detail_count==1);gone_row(&state.details[0],"Game",last);
    }
    reset();state.cached=100;state.absent="/Games/Category";
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.folder_pages && state.checked==33 && state.seen[12][KUI_MEDIA_PREVIEW]);
    assert(!strcmp(status.lines[2],"No longer on the card: 1") && state.detail_count==1);
    gone_row(&state.details[0],"Folder","/Games/Category");
    /* One game ends with its own message. A disc set names the missing disc. */
    job=(struct kui_games_media_job){.kinds=7};game(&job.selected,12);
    reset();state.absent=job.selected.path;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.complete && !status.passed && !status.stopped && status.errors==1 && state.gone_checks==1);
    assert(!strcmp(status.message,"This game is no longer on the card. Refresh the library."));
    assert(state.detail_count==1 && !strcmp(state.report_state,"Incomplete"));
    gone_row(&state.details[0],"Game",job.selected.path);
    strcpy(job.selected_root,"/Games/Category");
    game(&job.selected,10);strcpy(job.selected.group,"two-discs");
    reset();state.cached=100;state.selected_group=state.independent_media=true;state.absent="/Games/Test 10/disc.gdi";
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==3 && state.seen[11][KUI_MEDIA_PREVIEW] && state.detail_count==1);
    assert(strstr(status.lines[0],"Discs checked: 1 ") && !strcmp(status.lines[2],"No longer on the card: 1"));
    assert(strstr(state.details[0].title,"(Disc 1)"));gone_row(&state.details[0],"Game",state.absent);
    puts("PASS a missing game, folder or disc is listed once and the scan goes on; one missing game says so");
}
static void failed_row(struct kui_media_report_entry *e,unsigned id) {
    *e=(struct kui_media_report_entry){.category="Connection failure",.asset="Preview",.reason="Website returned HTTP 403"};
    snprintf(e->title,sizeof(e->title),"Game %u",id);
    snprintf(e->path,sizeof(e->path),"/Games/Test %u/disc.gdi",id);
    snprintf(e->product,sizeof(e->product),"T-%u",id);
}
/* Retry leaves out what it cannot retry and still asks for the rest. */
static void retry_past_jobs(void) {
    static const char changed[]="Game changed or unavailable. Refresh library and scan again.";
    const char *const two="/Games/Test 2/disc.gdi",*const three="/Games/Test 3/disc.gdi";
    struct kui_app_status status;
    struct kui_games_media_job job={.all=true,.retry_failed=true,.kinds=7};
    struct kui_media_report_page failed={.total=3,.count=3};
    failed_row(&failed.entries[0],2);failed_row(&failed.entries[1],3);failed_row(&failed.entries[2],12);
    for(unsigned i=0;i<2;i++) {
        reset();source=failed;
        state.absent=two;state.unlisted=i?NULL:three;state.replaced=i?three:NULL;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && !strcmp(status.message,"Retry finished.") && !strcmp(state.report_state,"Completed"));
        assert(state.requests==1 && state.checked==1 && state.seen[12][KUI_MEDIA_PREVIEW]==1);
        assert(!strcmp(status.lines[2],"No longer on the card: 1") &&
            !strcmp(status.lines[3],"Changed since the last scan: 1. Use Start scan for them."));
        assert(state.detail_count==2);gone_row(&state.details[0],"Game",two);
        assert(!strcmp(state.details[0].title,"Game 2") && !strcmp(state.details[0].product,"T-2"));
        assert(!memcmp(&state.details[1],&failed.entries[1],sizeof(failed.entries[1])));
        /* The next Retry has only the changed game left. Its report stays. */
        struct kui_media_report_page next={.total=2,.count=2};
        next.entries[0]=state.details[0];next.entries[1]=state.details[1];
        reset();source=next;state.absent=two;state.replaced=three;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(!status.passed && !strcmp(status.message,changed) && !state.requests && !state.checked && !state.report_state[0]);
    }
    /* Nothing to retry, but the report must stop naming the missing game. */
    reset();source=failed;source.total=source.count=1;state.absent=two;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !strcmp(status.message,"Retry finished.") && !state.checked && !state.opens);
    assert(!strcmp(state.report_state,"Completed") && state.detail_count==1);gone_row(&state.details[0],"Game",two);
    /* A missing game and a changed one, nothing to download. The report is
     * saved, so that it stops naming the missing game as a failed download. */
    reset();source=failed;source.total=source.count=2;state.absent=two;state.replaced=three;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !strcmp(status.message,"Retry finished.") && !state.checked && !state.opens);
    assert(!strcmp(state.report_state,"Completed") && state.detail_count==2);gone_row(&state.details[0],"Game",two);
    assert(!memcmp(&state.details[1],&failed.entries[1],sizeof(failed.entries[1])));
    puts("PASS Retry lists a missing game, keeps a changed one, asks for the others and asks for nothing twice");
}
int main(void) {
#if KUI_SCI2_SPECIAL_GUI
    kui_games_storage_hold(true); /* As the I/O worker does. */
    native_cases();
#endif
    retry_jobs();
    refresh_jobs();
    gone_jobs();
    retry_past_jobs();
    offline_jobs();
    unreadable_jobs();
    marks_jobs();
    unscanned_jobs();
    struct kui_games_media_job job={.all=true,.kinds=7};
    struct kui_app_status status;
    reset();assert(!kui_games_media_run(&job,&status,NULL,stop,report));
    assert(status.complete && status.passed && !status.stopped && !status.errors);
    assert(state.route==KUI_INTERNET_AUTO && state.opens==1 && state.ends==1 && state.releases==1);
    assert(state.saw_close && state.saw_save && state.saw_sweep);
#if KUI_SCI2_SPECIAL_GUI
    assert(state.saw_release);
#endif
    assert(state.main_pages==2 && state.group_pages==1 && state.folder_pages==1);
    assert(state.seen[0][KUI_MEDIA_MANUAL] && state.seen[0][KUI_MEDIA_PREVIEW]); /* Missing cover only. */
    assert(!state.seen[1][KUI_MEDIA_MANUAL] && !state.seen[1][KUI_MEDIA_PREVIEW]); /* No game identity. */
    assert(!state.seen[5][0] && !state.seen[9][0]); /* Disabled row and group representative. */
    assert(state.seen[8][0] && state.seen[10][0] && state.seen[11][0] && state.seen[12][0] && state.seen[13][0]);
    assert(state.requests==34 && state.progress_updates==34 && state.saw_page && state.saw_conversion && state.saw_scaling);
    assert(state.saw_burrrn && state.saw_dorimaga);
    assert(strstr(state.at_connect,"Games checked: 0 "));
    assert(strstr(status.lines[0],"Games checked: 12 "));
    assert(strstr(status.lines[0],"Installed: 30") && strstr(status.lines[0],"Already present: 2"));
    assert(strstr(status.lines[1],"Unavailable assets: 1") && strstr(status.lines[1],"Unmatched games: 1"));
    assert(strstr(status.lines[2],"PDF-only manuals: 1"));
    assert(strstr(status.message,"Some media unavailable") && strstr(status.lines[3],"Art 1   Manuals 0   Previews 0"));
    assert(state.detail_count==3 && !strcmp(state.report_state,"Completed"));
    assert(!strcmp(status.lines[status.line_count-2],"Unmatched: Game 1"));
    assert(!strcmp(state.details[0].title,"Game 0") && !strcmp(state.details[0].category,"Unavailable") &&
        !strcmp(state.details[0].asset,"Artwork") && !strcmp(state.details[0].reason,"No source listed for this asset") &&
        !strcmp(state.details[0].product,"T-0") && !strcmp(state.details[0].path,"/Games/Test 0/disc.gdi"));
    assert(!strcmp(state.details[1].title,"Game 1") && !strcmp(state.details[1].category,"Unmatched") &&
        strstr(state.details[1].reason,"No matching release"));
    assert(!strcmp(state.details[2].category,"PDF only") && !strcmp(state.details[2].asset,"Manual"));
    reset();state.report_failed=true;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(strstr(status.lines[status.line_count-1],"Could not save"));
    reset();state.fail_cleanup=true;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed && state.cleanups==2);
    assert(strstr(status.lines[status.line_count-2],"Storage cleanup incomplete") &&
        !strcmp(state.report_state,"Completed"));
    const enum kui_media_result failures[]={KUI_MEDIA_LIMITED,KUI_MEDIA_STOPPED,KUI_MEDIA_ERROR};
    for(size_t i=0;i<sizeof(failures)/sizeof(failures[0]);i++) {
        reset();state.inject_at=2;state.inject=failures[i];kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.complete && !status.passed && status.stopped==(state.inject==KUI_MEDIA_STOPPED));
        assert(state.requests==2 && state.ends==1 && state.releases==1 && state.main_pages==1);
        assert(strstr(status.lines[0],"Games checked: 0 "));
        assert(!strcmp(state.report_state,status.stopped?"Stopped":"Incomplete"));
    }
    reset();state.inject_at=2;state.inject=KUI_MEDIA_CONNECT_FAILED;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.requests==34 && state.main_pages==2);
    assert(strstr(status.message,"Retry 1 failed connection") && strstr(status.lines[2],"Failed Manual: Game 0"));
    assert(strstr(status.lines[3],"media.example.org:443") && state.seen[0][KUI_MEDIA_PREVIEW]);
    /* A clip that needs more memory than there is costs one row as well. */
    reset();state.inject_at=3;state.inject=KUI_MEDIA_MISSING;state.inject_reason=KUI_MEDIA_REASON_PREVIEW_MEMORY;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.requests==34 && !strcmp(state.report_state,"Completed"));
    assert(!strcmp(state.details[1].category,"Unavailable") && !strcmp(state.details[1].asset,"Preview") &&
        !strcmp(state.details[1].reason,"Not enough memory to convert this preview"));
    reset();state.inject_at=1;state.inject_count=3;state.inject=KUI_MEDIA_CONNECT_FAILED;
    kui_games_media_run(&job,&status,NULL,stop,report);
    /* The other games are checked without a connection. Retry has the three. */
    assert(!status.passed && !status.stopped && status.errors==3 && state.requests==3 && state.main_pages==2);
    assert(state.checked==36 && state.opens==1 && state.ends==1 && strstr(status.lines[0],"Games checked: 12 "));
    assert(!strcmp(status.message,"Discs scanned. Connection failed; the rest was not downloaded."));
    assert(strstr(status.lines[2],"Failed Preview: Game 0") && !strcmp(state.report_state,"Completed with errors"));
    assert(!strcmp(status.lines[4],"Not downloaded, needs a connection: 33 files") && !strstr(status.lines[5],"Adapter link"));
    assert(state.detail_count==3);
    for(unsigned i=0;i<3;i++)assert(!strcmp(state.details[i].category,"Connection failure"));
    /* Two failures, an unchanged cover, then another failure. Only a
     * provider reply breaks the streak. Both runs retain the error total. */
    struct kui_games_media_job artwork={.all=true,.kinds=KUI_GAMES_MEDIA_ART,.artwork_mode=KUI_ART_CHECK};
    reset();state.expected_artwork_mode=KUI_ART_CHECK;
    state.inject=KUI_MEDIA_CONNECT_FAILED;state.inject_at=1;state.inject_count=4;state.not_modified_at=3;
    kui_games_media_run(&artwork,&status,NULL,stop,report);
    assert(!status.passed && status.errors==3 && state.seen[12][KUI_MEDIA_COVER]);
    assert(!strcmp(state.report_state,"Completed with errors") && strstr(status.message,"Retry 3 failed connections"));
    reset();state.expected_artwork_mode=KUI_ART_CHECK;
    state.inject=KUI_MEDIA_CONNECT_FAILED;state.inject_at=1;state.inject_count=3;state.cached_at=3;
    kui_games_media_run(&artwork,&status,NULL,stop,report);
    assert(!status.passed && status.errors==3 && state.requests==3 && state.checked==12);
    assert(!strcmp(state.report_state,"Completed with errors") && strstr(status.message,"Connection failed; the rest"));
    assert(!strcmp(status.lines[4],"Not downloaded, needs a connection: 8 files"));
    reset();state.online=false;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !status.errors && state.opens==1 && !state.requests && !state.ends && state.releases==1);
    assert(!strcmp(status.message,"Discs scanned. No internet connection, nothing was downloaded."));
    assert(strstr(state.at_connect,"Games checked: 0 ") && strstr(status.lines[0],"Games checked: 12 ") && state.checked==36);
    assert(!strcmp(status.lines[2],"Not downloaded, needs a connection: 36 files") && !strcmp(status.lines[3],"Adapter link down."));
    assert(!strcmp(state.report_state,"Completed (discs only)") && !state.detail_count);
    reset();state.online=false;state.cached=4;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==36 && state.opens==1 && state.releases==1 && !state.ends);
    assert(strstr(status.lines[0],"Already present: 4") && !strcmp(status.lines[2],"Not downloaded, needs a connection: 32 files"));
    assert(strstr(state.at_connect,"Games checked: 1 ") && strstr(status.lines[0],"Games checked: 12 "));
    reset();state.online=false;state.cached=35;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.opens==1 && !strcmp(status.lines[2],"Not downloaded, needs a connection: 1 file"));
    reset();state.online=false;state.cached=36;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.checked==36 && !state.opens && !state.ends && state.releases==1);
    assert(strstr(status.lines[0],"Games checked: 12 ") && strstr(status.lines[0],"Already present: 36"));
#if KUI_SCI2_SPECIAL_GUI
    assert(state.cleanups==1 && !state.saw_close && !state.saw_sweep && state.saw_save && state.saw_release);
    reset();state.cached=36;state.linked=true;state.slow_last=true;state.ms=UINT32_MAX-500u;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.opens && state.cleanups==2 && state.saw_sweep);
    assert(strstr(status.lines[status.line_count-2],"Last Preview 9s   Finish 0s"));
#endif
    reset();state.stop_close=true;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(state.saw_close && state.ends==1 && !state.saw_sweep && state.cleanups==1);
    assert(!status.passed && status.stopped && !strcmp(state.report_state,"Stopped"));
    reset();state.large_catalogue=true;job.kinds=KUI_GAMES_MEDIA_ART;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && status.errors==1 && state.checked==KUI_GAMES_SCAN_MAX && !state.opens);
    assert(strstr(status.message,"game scan limit") && !strcmp(state.report_state,"Incomplete"));
    reset();state.fail_mount=true;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.errors && !state.opens && !state.requests);
    reset();job.all=false;job.kinds=7;game(&job.selected,12);
    strcpy(job.selected.path,"/Games/Example/extra17.bin");
    strcpy(job.selected.title,"Cached title");
    state.inject_reason=KUI_MEDIA_REASON_LOOSE_BIN;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report));
    assert(status.passed && !status.errors && !state.opens && state.checked==1 && state.detail_count==1);
    assert(strstr(status.lines[0],"Games checked: 0") && strstr(status.lines[1],"Unmatched games: 0"));
    assert(strstr(status.lines[2],"1 possible extra BIN file") && strstr(status.lines[2],"kept"));
    assert(!strcmp(state.details[0].category,"Check folder") && !strcmp(state.details[0].asset,"BIN file"));
    assert(!strcmp(state.details[0].title,"extra17.bin") && !strcmp(state.details[0].path,job.selected.path));
    assert(strstr(state.details[0].reason,"GDI/CUE") && !state.details[0].product[0]);
    reset();job.all=false;job.kinds=KUI_GAMES_MEDIA_ART;job.route=KUI_INTERNET_DREAMPI;game(&job.selected,12);
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.route==KUI_INTERNET_DREAMPI && state.requests==1 && state.seen[12][0]);
    reset();state.online=false;state.cached=1;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && !state.opens && !state.requests && state.checked==1 && state.releases==1);
    reset();state.stopped=true;kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.stopped && !state.opens && !state.requests);
    for(unsigned i=0;i<2;i++) {
        reset();job.kinds=KUI_GAMES_MEDIA_PREVIEW;
        state.inject_at=1;state.inject=KUI_MEDIA_MISSING;
        state.inject_reason=i?KUI_MEDIA_REASON_AVC_LIMIT:KUI_MEDIA_REASON_AVC_MEMORY;
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && state.detail_count==1);
        assert(strstr(state.details[0].reason,i?"decoder limit":"allocation failed"));
        assert(strstr(state.details[0].reason,"peak 3700000 B"));
        assert(strstr(state.details[0].reason,i?"heap 0 B":"heap 554163 B"));
        assert(strstr(state.details[0].reason,"start 5120 KiB"));
    }
    reset();job.kinds=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_PREVIEW;
    state.inject_at=1;state.inject=KUI_MEDIA_OWNER;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(state.requests==2 && state.seen[12][KUI_MEDIA_PREVIEW] && status.passed &&
        strstr(status.lines[1],"Owner art kept: 1") && !strstr(status.message,"Some media unavailable"));
    reset();state.inject_at=1;state.inject_count=2;state.inject=KUI_MEDIA_MISSING;
    state.inject_reason=KUI_MEDIA_REASON_NOT_LISTED;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.detail_count==2 && strstr(status.message,"Some media unavailable"));
    assert(strstr(status.lines[2],"Box art   No source") && strstr(status.lines[3],"Preview   No source"));
    reset();state.cached=1;state.inject_at=1;state.inject=KUI_MEDIA_MISSING;
    state.inject_reason=KUI_MEDIA_REASON_PROVIDER_MISSING;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.detail_count==1 && state.seen[12][KUI_MEDIA_PREVIEW] &&
        strstr(status.lines[2],"Preview   Provider") && strstr(status.lines[2],"404/410"));
    job.kinds=KUI_GAMES_MEDIA_MANUAL;
    reset();state.retry_manual=true;state.inject_at=1;state.inject=KUI_MEDIA_ORIGINAL;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(strstr(state.latest.lines[0],"Games checked: 1 ") && strstr(status.lines[0],"Games checked: 1 "));
    reset();state.copy_manual=true;
    assert(kui_games_media_run(&job,&status,NULL,stop,report) && status.passed && !state.opens);
    assert(strstr(status.lines[0],"Installed: 1") && !strstr(status.lines[0],"Downloaded"));
    reset();state.inject_at=1;state.inject=KUI_MEDIA_INSTALLED;state.us_manual=true;
    assert(kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(strstr(status.lines[3],"US English") && strstr(status.lines[3],"1"));
    reset();state.inject_at=1;state.inject=KUI_MEDIA_CONNECT_FAILED;state.failed_page=11;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(!status.passed && state.detail_count==1 && !strcmp(state.details[0].asset,"Manual page 11"));
    assert(strstr(status.lines[2],"Manual page 11"));
    reset();state.inject_at=1;state.inject=KUI_MEDIA_GUIDE;
    assert(kui_games_media_run(&job,&status,NULL,stop,report));
    assert(status.passed && strstr(status.lines[2],"K-UI quick guide ready"));
    assert(strstr(status.lines[0],"Installed: 0") && strstr(status.lines[0],"Already present: 0"));
    assert(state.detail_count==1 && !strcmp(state.details[0].category,"Quick guide"));
    assert(strstr(state.details[0].reason,"Original manual unavailable"));
    const enum kui_media_result manuals[]={KUI_MEDIA_INSTALLED,KUI_MEDIA_EXISTING,KUI_MEDIA_ORIGINAL,
                                          KUI_MEDIA_ORIGINAL_EXISTING,KUI_MEDIA_MISSING};
    for(unsigned i=0;i<sizeof(manuals)/sizeof(manuals[0]);i++) {
        reset();state.inject_at=1;state.inject=manuals[i];
        bool readable=kui_games_media_run(&job,&status,NULL,stop,report);
        assert(readable==(i<2) && status.passed && status.line_count==5);
        const char *expected=readable?"offline reading":i<4?"Original PDF":"No manual";
        assert(strstr(status.lines[2],expected));
    }
    reset();job.kinds=KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
    state.inject_at=2;state.inject=KUI_MEDIA_STOPPED;
    assert(kui_games_media_run(&job,&status,NULL,stop,report));
    assert(status.stopped && strstr(status.lines[2],"offline reading"));
    assert(strstr(status.lines[0],"Games checked: 0 ") && strstr(status.lines[0],"Installed: 1"));

    /* Selecting the set inside a category checks each disc's cover, across
     * page boundaries. The successful shared assets are fetched once. */
    reset();state.selected_group=true;
    job=(struct kui_games_media_job){.kinds=7};
    strcpy(job.selected_root,"/Games/Category");game(&job.selected,10);
    strcpy(job.selected.group,"two-discs");
    strcpy(job.selected.media_disc1_key,"0123456789abcdef0123456789abcdef");
    state.inject_at=2;state.inject=KUI_MEDIA_INSTALLED;
    assert(kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(state.group_pages==2 && !state.main_pages && !state.folder_pages && state.saw_second_disc);
    assert(state.seen[10][KUI_MEDIA_COVER] && state.seen[11][KUI_MEDIA_COVER]);
    assert(!state.seen[11][KUI_MEDIA_MANUAL] && !state.seen[11][KUI_MEDIA_PREVIEW]);
    assert(state.requests==4 && strstr(status.lines[0],"Discs checked: 2"));
    assert(strstr(status.lines[2],"offline reading"));

    /* A verified set has a single preview. Even a provider 404 must not
     * trigger a second transfer or a second unavailability for Disc 2. */
    reset();state.selected_group=true;
    state.inject_at=3;state.inject=KUI_MEDIA_MISSING;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && state.requests==4 && strstr(status.lines[1],"Unavailable assets: 1"));
    assert(state.seen[10][KUI_MEDIA_PREVIEW] && !state.seen[11][KUI_MEDIA_PREVIEW]);
    assert(state.seen[11][KUI_MEDIA_COVER]);

    /* Independent media stays per disc. The report's manual shortcut opens
     * the parent's own selector, whose manual in this case is PDF-only. */
    reset();state.selected_group=state.independent_media=true;
    job.selected.media_disc1_key[0]=0;job.kinds=KUI_GAMES_MEDIA_MANUAL;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(state.requests==2 && state.seen[11][KUI_MEDIA_MANUAL] && strstr(status.lines[2],"Original PDF"));
    reset();state.selected_group=true;
    job.selected.group[0]=0;game(&job.selected,11);job.selected.disc=2;job.kinds=KUI_GAMES_MEDIA_PREVIEW;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(state.requests==1 && !state.group_pages && state.seen[11][KUI_MEDIA_PREVIEW]);
    reset();state.selected_group=true;state.inject_at=1;state.inject=KUI_MEDIA_UNIDENTIFIED;
    strcpy(job.selected.media_disc1_key,"0123456789abcdef0123456789abcdef");job.kinds=7;
    assert(kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(state.requests==3 && state.seen[11][KUI_MEDIA_MANUAL] && state.seen[11][KUI_MEDIA_PREVIEW]);
    assert(strstr(status.lines[1],"Unmatched games: 1") && strstr(status.lines[2],"offline reading"));
    reset();state.selected_group=true;state.inject_at=1;state.inject_count=3;state.inject=KUI_MEDIA_UNIDENTIFIED;
    assert(!kui_games_media_run(&job,&status,NULL,stop,report) && status.passed);
    assert(state.requests==3 && strstr(status.lines[1],"Unmatched games: 1"));
    for(unsigned all=0;all<=1;all++)for(unsigned mode=KUI_ART_MISSING;mode<KUI_ART_MODE_COUNT;mode++) {
        reset();state.cached=100;
        state.expected_artwork_mode=(enum kui_artwork_mode)mode;
        job=(struct kui_games_media_job){.all=all,.kinds=KUI_GAMES_MEDIA_ART,.artwork_mode=state.expected_artwork_mode};
        game(&job.selected,12);
        kui_games_media_run(&job,&status,NULL,stop,report);
        assert(status.passed && state.checked && (all || state.checked==1));
    }
    reset();state.expected_artwork_mode=KUI_ART_REDOWNLOAD;
    state.inject_at=1;state.inject=KUI_MEDIA_OWNER;
    job=(struct kui_games_media_job){.kinds=KUI_GAMES_MEDIA_ART,.artwork_mode=KUI_ART_REDOWNLOAD};
    game(&job.selected,12);
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && strstr(status.lines[0],"Covers installed: 0") && strstr(status.lines[1],"Owner art kept: 1"));
    reset();state.expected_artwork_mode=KUI_ART_REDOWNLOAD;
    state.inject_at=1;state.inject=KUI_MEDIA_EXISTING;
    kui_games_media_run(&job,&status,NULL,stop,report);
    assert(status.passed && strstr(status.lines[0],"Covers installed: 0") && strstr(status.lines[0],"Already current: 1"));
    reset();state.expected_artwork_mode=KUI_ART_CHECK;state.cached=1;
    job.artwork_mode=KUI_ART_CHECK;job.kinds|=KUI_GAMES_MEDIA_MANUAL;
    assert(kui_games_media_run(&job,&status,NULL,stop,report));
    assert(status.passed && strstr(status.lines[0],"Installed: 1 (covers: 0)") && strstr(status.lines[0],"Already present: 1"));
    puts("PASS paged media batch, manual availability, grouped discs, cleanup and progress");
    return 0;
}
