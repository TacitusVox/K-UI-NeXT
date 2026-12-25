/* SPDX-License-Identifier: GPL-3.0-only */
/* Reuse the real host FatFs adapter and the test HTTPS stub. All card writes
 * are confined to the seeding process. No original game or save data. */
#define main bba_original_main
#include "bba_media_integration.c"
#undef main
#include "kui/cover_jpeg.h"
#include "kui/media_scan_report.h"
struct expected { const char *key,*folder,*product; unsigned pages; };
static const struct expected discs[]={
#include "expected.inc"
};
enum { DISC_COUNT=sizeof(discs)/sizeof(discs[0]) };
static bool replay;
static void ignore_line(const char *s,...) { (void)s; }
static unsigned reports,detail[DISC_COUNT],decoded;
size_t __real_fwrite(const void *,size_t,size_t,FILE *);
size_t __wrap_fwrite(const void *p,size_t n,size_t count,FILE *stream) {
    assert(!replay || stream!=card);
    return __real_fwrite(p,n,count,stream);
}
/* Capture only the scanner's report events in RAM to keep the entire volume
 * read-only. Leave matching, folder walking, file reads and decoding intact. */
struct kui_media_report_writer *__wrap_kui_media_report_begin(bool all,unsigned kinds,kui_log_fn log) {
    (void)all;(void)log;
    assert(kinds==KUI_GAMES_MEDIA_MANUAL);
    reports++;
    return NULL;
}
void __wrap_kui_media_report_add(struct kui_media_report_writer *w,const struct kui_media_report_entry *row) {
    assert(!w && row);
    if(strcmp(row->category,"Quick guide"))
        fprintf(stderr,"unexpected category for %s: %s / %s\n",row->product,row->category,row->reason);
    assert(!strcmp(row->category,"Quick guide") && !strcmp(row->asset,"Manual"));
    unsigned idx;
    assert(sscanf(row->path,"/Games/fixture%u/",&idx)==1 && idx<DISC_COUNT);
    assert(!strcmp(row->product,discs[idx].product));
    detail[idx]++;
}
/* The list of finished games is the one thing a complete scan would write
 * here. Check its records in RAM for the same reason. */
static unsigned marked[DISC_COUNT];
bool __wrap_kui_media_marks_append(const struct kui_media_mark *marks,unsigned count,bool restart,kui_log_fn log) {
    (void)log;
    assert(marks && count && count<=DISC_COUNT && !restart);
    for(unsigned i=0;i<count;i++) {
        unsigned game=0;
        for(;game<DISC_COUNT;game++) {
            char path[96];
            snprintf(path,sizeof(path),"/Games/%s/disc.gdi",discs[game].folder);
            if(kui_crc32(0,path,strlen(path))==marks[i].path_crc)break;
        }
        assert(game<DISC_COUNT);
        assert(marks[i].check==KUI_MEDIA_MARK_CHECK(marks[i].path_crc,KUI_GAMES_MEDIA_MANUAL));
        marked[game]++;
    }
    return true;
}
static void prepare(bool edges) {
    static const char *const tracks[]={"disc.gdi","track01.bin","track02.raw","track03.bin"};
    kui_games_storage_hold(true);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_mkdir("0:/KUI")==FR_OK);
    assert(f_mkdir("0:/KUI/assets")==FR_OK);
    assert(f_mkdir("0:/KUI/assets/guides")==FR_OK && f_mkdir("0:/Games")==FR_OK);
    assert(f_mkdir("0:/KUI/media")==FR_OK && f_mkdir("0:/KUI/saves")==FR_OK);
    copy_fixture("sentinel","0:/KUI/saves/probe.vms");
    copy_fixture("sentinel","0:/KUI/media/last-scan.txt");
    for(unsigned i=0;i<DISC_COUNT;i++) {
        char host[96],dest[128];
        const struct expected *d=discs+i;
        snprintf(dest,sizeof(dest),"0:/Games/%s",d->folder);
        assert(f_mkdir(dest)==FR_OK);
        for(unsigned t=0;t<sizeof(tracks)/sizeof(*tracks);t++) {
            snprintf(host,sizeof(host),"%s/%s",d->folder,tracks[t]);
            snprintf(dest,sizeof(dest),"0:/Games/%s",host);
            copy_fixture(host,dest);
        }
        snprintf(host,sizeof(host),"%s.kdm",d->key);
        snprintf(dest,sizeof(dest),"0:/KUI/assets/guides/%s",host);
        if(!edges || i!=0)copy_fixture(edges && i==1 ? "short.kdm":host,dest);
        if(edges && (i==2 || i==3)) {
            struct kui_games_entry game={0};
            char local[KUI_GAMES_FILE_CAP];
            snprintf(game.path,sizeof(game.path),"/Games/%s/disc.gdi",d->folder);
            if(i==2)assert(kui_media_file_path(&game,KUI_MEDIA_MANUAL,local));
            else assert(kui_media_original_path(&game,KUI_MEDIA_MANUAL,local));
            copy_fixture(i==2 ? host:"stored.pdf",local);
        }
    }
    assert(kui_games_storage_release());
    assert(kui_games_library_scan("/Games",true,log_line,cancelled));
    assert(kui_games_storage_release());
}
static void decode_guide(const struct expected *d,const struct kui_games_entry *entry) {
    char manual[KUI_GAMES_FILE_CAP],guide[KUI_GAMES_FILE_CAP],wanted[96];
    snprintf(wanted,sizeof(wanted),"0:/KUI/assets/guides/%s.kdm",d->key);
    assert(kui_media_file_path(entry,KUI_MEDIA_MANUAL,manual));
    assert(kui_media_guide_fallback(entry,manual,guide,ignore_line,cancelled));
    assert(!strcmp(guide,wanted));
    FIL f;
    struct kui_media_index view;
    assert(f_open(&f,guide,FA_READ)==FR_OK);
    assert(kui_media_container_index(&f,true,&view) && view.count==d->pages);
    assert(kui_manual_check_pages(&f,cancelled));
    for(unsigned p=0;p<view.count;p++) {
        UINT got,bytes=view.offsets[p+1]-view.offsets[p];
        uint8_t *raw=malloc(bytes),*pixels=NULL;
        unsigned w=0,h=0,c=0;
        assert(raw && f_lseek(&f,view.offsets[p])==FR_OK);
        assert(f_read(&f,raw,bytes,&got)==FR_OK && got==bytes);
        assert(kui_manual_jpeg_decode(raw,bytes,&pixels,&w,&h,&c)==KUI_COVER_IMAGE_OK);
        assert(pixels && kui_manual_dimensions(w,h) && c>=2 && c<=4);
        kui_cover_image_free(pixels);
        free(raw);
        decoded++;
    }
    assert(f_close(&f)==FR_OK);
    assert(kui_games_storage_release());
    printf("  %s  %s  %u page(s)\n",d->key,d->product,view.count);
}
static void test_read_only(void) {
    unsigned expected_pages=0;
    for(unsigned i=0;i<DISC_COUNT;i++) {
        char path[96];
        struct kui_games_entry entry;
        const struct expected *d=discs+i;
        snprintf(path,sizeof(path),"/Games/%s/disc.gdi",d->folder);
        assert(kui_games_library_retry_entry(path,&entry,ignore_line,cancelled));
        decode_guide(d,&entry);
        expected_pages+=d->pages;
        struct kui_games_media_job selected={.kinds=KUI_GAMES_MEDIA_MANUAL,.selected=entry};
        struct kui_app_status out;
        assert(kui_games_media_run(&selected,&out,ignore_line,cancelled,NULL));
        assert(out.complete && out.passed && !card_open && !mock.online);
        assert(strstr(out.lines[2],"K-UI quick guide ready") && detail[i]==1);
        assert(!marked[i]);
    }
    assert(decoded==expected_pages);
    struct kui_games_media_job all={.kinds=KUI_GAMES_MEDIA_MANUAL,.all=true};
    struct kui_app_status out;
    /* A scan of all games saves a new game list first. This card takes no
     * writes, so the scan has to say so and go on with the saved list. */
    refuse_list=true;
    (void)kui_games_media_run(&all,&out,log_line,cancelled,NULL);
    refuse_list=false;
    assert(out.complete && out.passed && !card_open && !mock.online);
    char checked[48],guides[48];
    snprintf(checked,sizeof(checked),"Games checked: %u ",(unsigned)DISC_COUNT);
    snprintf(guides,sizeof(guides),"K-UI quick guides: %u ",(unsigned)DISC_COUNT);
    assert(strstr(out.lines[0],checked) && strstr(out.lines[0],"Installed: 0") &&
           strstr(out.lines[0],"Already present: 0"));
    assert(strstr(out.lines[1],"Unavailable assets: 0") && strstr(out.lines[1],"Unmatched games: 0"));
    assert(!strcmp(out.lines[2],"Could not update the game list. Used the saved one."));
    assert(strstr(out.lines[3],guides));
    assert(reports==DISC_COUNT+1);
    for(unsigned i=0;i<DISC_COUNT;i++)assert(detail[i]==2 && marked[i]==1);
    assert(!connections && !covers && !clips && !pages && !pdfs);
    printf("PASS %u cold guide lookups, %u JPEG pages decoded, %u single scans, one complete library scan, no network or card writes\n",
           DISC_COUNT,decoded,DISC_COUNT);
}
static void test_edges(void) {
    const enum kui_media_result results[]={
        KUI_MEDIA_MISSING,KUI_MEDIA_MISSING,KUI_MEDIA_EXISTING,KUI_MEDIA_ORIGINAL_EXISTING,KUI_MEDIA_STOPPED
    };
    for(unsigned i=0;i<sizeof(results)/sizeof(*results);i++) {
        char path[96],manual[KUI_GAMES_FILE_CAP],guide[KUI_GAMES_FILE_CAP];
        struct kui_games_entry entry;
        snprintf(path,sizeof(path),"/Games/%s/disc.gdi",discs[i].folder);
        assert(kui_games_library_retry_entry(path,&entry,ignore_line,cancelled));
        assert(kui_media_file_path(&entry,KUI_MEDIA_MANUAL,manual));
        stopping=i==4;
        if(i!=3)assert(!kui_media_guide_fallback(&entry,manual,guide,ignore_line,cancelled));
        assert(kui_games_storage_release());
        struct kui_media_game game={.entry=&entry};
        enum kui_media_result result=kui_media_fetch_internet(&game,KUI_MEDIA_MANUAL,
            unexpected_preview_connection,ignore_line,cancelled,NULL,NULL);
        assert(result==results[i] && !game.provider_responded);
        if(i==0)assert(game.reason==KUI_MEDIA_REASON_NOT_LISTED);
        if(i==1)assert(game.reason==KUI_MEDIA_REASON_INVALID_GUIDE);
        stopping=false;
        if(i==4) {
            strcpy(entry.media_disc1_key,"0123456789abcdef0123456789abcdef");
            assert(!kui_media_guide_fallback(&entry,manual,guide,ignore_line,cancelled));
        }
        assert(kui_games_storage_release());
    }
    assert(!connections && !covers && !clips && !pages && !pdfs);
    puts("PASS missing guide, one-byte truncation, local KDM priority, local PDF scan priority, cancellation and disc-set exclusion");
}
int main(int argc,char **argv) {
    assert(argc==4);
    bool edges=!strcmp(argv[3],"read-edge") || !strcmp(argv[3],"seed-edge");
    replay=!strcmp(argv[3],"read") || !strcmp(argv[3],"read-edge");
    assert(replay || !strcmp(argv[3],"seed") || edges);
    setbuf(stdout,NULL);
    fixtures=argv[2];
    card=fopen(argv[1],replay?"rb":"r+b");
    struct stat st;
    assert(card && !fstat(fileno(card),&st));
    sectors=(uint64_t)st.st_size/512;
    if(!replay)prepare(edges);else if(edges)test_edges();else test_read_only();
    assert(!card_open && !fclose(card));
    return 0;
}
