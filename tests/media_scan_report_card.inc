/* SPDX-License-Identifier: GPL-3.0-only */
/* Runs on a newly seeded FAT32/exFAT image, before the first media scan. */
#include "kui/media_scan_report.h"

static void report_test_entry(unsigned i,struct kui_media_report_entry *row) {
    static const char *const assets[]={"Artwork","Manual","Preview"};
    memset(row,0,sizeof(*row));
    snprintf(row->title,sizeof(row->title),"Report Game [%02u]",i);
    snprintf(row->path,sizeof(row->path),"/Games/Series %u/Disc 1/image.gdi",i);
    snprintf(row->category,sizeof(row->category),"%s",i==48?"Unmatched":"Unavailable");
    snprintf(row->asset,sizeof(row->asset),"%s",i==48?"Game":assets[i%3]);
    snprintf(row->reason,sizeof(row->reason),"%s",i==48?"Unknown disc identity":"No media listed for this release");
    if(i!=48) snprintf(row->product,sizeof(row->product),"FAT-%02u",i);
}

static void report_check_page(unsigned cursor,unsigned first,unsigned total,const char *status,
        struct kui_media_report_page *out) {
    assert(kui_media_report_read_page(cursor,out,log_line)==KUI_MEDIA_REPORT_OK);
    assert(out->total==total && out->first==first && !strcmp(out->status,status));
    assert(!strcmp(out->scope,total?"All games":"Selected game or set"));
    assert(!strcmp(out->kinds,total?"Artwork Manual Preview":"Preview"));
    unsigned expected=total-first;
    if(expected>4) expected=4;
    assert(out->count==expected);
    for(unsigned i=0;i<expected;i++) {
        struct kui_media_report_entry row;
        report_test_entry(first+i,&row);
        assert(!strcmp(out->entries[i].category,row.category) && !strcmp(out->entries[i].asset,row.asset));
        assert(!strcmp(out->entries[i].title,row.title) && !strcmp(out->entries[i].product,row.product));
        assert(!strcmp(out->entries[i].reason,row.reason) && !strcmp(out->entries[i].path,row.path));
    }
}

static void media_scan_report_card(void) {
    static const char final[]="0:/KUI/media/last-scan.txt";
    const unsigned kinds=KUI_GAMES_MEDIA_ART|KUI_GAMES_MEDIA_MANUAL|KUI_GAMES_MEDIA_PREVIEW;
    struct kui_media_report_page page;
    assert(kui_media_report_read_page(0,&page,log_line)==KUI_MEDIA_REPORT_NONE);
    struct kui_media_report_writer *writer=kui_media_report_begin(true,kinds,log_line);
    assert(writer);
    for(unsigned i=0;i<49;i++) {
        struct kui_media_report_entry row;
        report_test_entry(i,&row);
        kui_media_report_add(writer,&row);
        /* An asset fetch or cold catalogue can release the mounted FatFs
         * work area. A report writer must not keep a live FIL across it. */
        if(i%7==3) assert(kui_games_storage_release());
    }
    assert(kui_media_report_finish(writer,"Completed",true) && kui_media_report_saved());
    assert(kui_games_storage_release());
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    FIL f;
    UINT bytes;
    char header[145]={0};
    assert(f_open(&f,final,FA_READ)==FR_OK && f_read(&f,header,144,&bytes)==FR_OK && bytes==144);
    assert(f_close(&f)==FR_OK && kui_games_storage_release());
    assert(header[143]=='\n' && strstr(header," | Artwork Manual Preview | Build ") && strstr(header,"ms"));
    puts("PASS build and elapsed time in fixed v1 scan header");
    unsigned cursor=0,previous=0;
    for(unsigned first=0;first<49;first+=4) {
        report_check_page(cursor,first,49,"Completed",&page);
        unsigned next=page.next;
        if(first) {
            assert(page.previous==previous);
            report_check_page(page.previous,first-4,49,"Completed",&page);
        }
        if(first+4<49) assert(next && next!=cursor);
        else assert(next==0);
        previous=cursor;
        cursor=next;
    }

    /* A torn temporary report is never offered in place of the completed scan. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    art_write("0:/KUI/media/last-scan.tmp","incomplete",10);
    assert(kui_games_storage_release());
    report_check_page(0,0,49,"Completed",&page);

    /* Refuse the final rename. The existing report remains readable across
     * a remount even after its directory entry was moved to a backup. */
    writer=kui_media_report_begin(false,KUI_GAMES_MEDIA_PREVIEW,log_line);
    assert(writer);
    art_fault.kind=ART_RENAME_ERROR;art_fault.path=final;art_fault.touched=false;
    assert(!kui_media_report_finish(writer,"Completed",true));
    assert(art_fault.touched);
    memset(&art_fault,0,sizeof(art_fault));
    assert(kui_games_storage_release());
    report_check_page(0,0,49,"Previous: Completed",&page);

    /* A later good scan with zero failures must replace the old 49 rows. */
    writer=kui_media_report_begin(false,KUI_GAMES_MEDIA_PREVIEW,log_line);
    assert(writer && kui_media_report_finish(writer,"Completed",true));
    assert(kui_games_storage_release());
    report_check_page(0,0,0,"Completed",&page);
    assert(page.next==0 && page.previous==0);
    assert(kui_media_report_read_page(1,&page,log_line)==KUI_MEDIA_REPORT_ERROR);
    /* A corrupt final header can never hide the complete backup. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    art_write(final,"truncated final",15);
    assert(kui_games_storage_release());
    report_check_page(0,0,49,"Previous: Completed",&page);
    assert(page.next);
    report_check_page(page.next,4,49,"Previous: Completed",&page);
    report_check_page(page.previous,0,49,"Previous: Completed",&page);
    assert(kui_games_storage_release());
    puts("PASS 48 unavailable assets and one unmatched game, offline paging, interrupted report, failed publication, and zero-result replacement");
}

static void marks_file_size(unsigned expected) {
    FILINFO info;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_stat(KUI_MEDIA_MARKS_PATH,&info)==FR_OK && info.fsize==expected);
    assert(kui_games_storage_release());
}
static void marks_file_write(unsigned offset,const void *data,unsigned bytes) {
    FIL f;
    UINT n;
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_open(&f,KUI_MEDIA_MARKS_PATH,FA_WRITE|FA_OPEN_EXISTING)==FR_OK && f_lseek(&f,offset)==FR_OK);
    assert(f_write(&f,data,bytes,&n)==FR_OK && n==bytes && f_close(&f)==FR_OK);
    assert(kui_games_storage_release());
}
/* Every load starts from a new mount: only what is on the card counts. */
static void marks_expect(const struct kui_media_mark *marks,unsigned count,bool damaged) {
    static struct kui_media_mark found[KUI_MEDIA_MARKS_MAX];
    bool bad=!damaged;
    assert(kui_games_storage_release());
    assert(kui_media_marks_load(found,&bad,log_line)==count && bad==damaged);
    assert(!count || !memcmp(found,marks,count*sizeof(*marks)));
}
static void media_scan_marks_card(void) {
    static struct kui_media_mark m[KUI_MEDIA_MARKS_MAX];
    for(unsigned i=0;i<KUI_MEDIA_MARKS_MAX;i++) {
        uint32_t crc=0x9e3779b9u*(i+1u);
        m[i]=(struct kui_media_mark){crc,KUI_MEDIA_MARK_CHECK(crc,1u+i%7u)};
    }
    marks_expect(NULL,0,false); /* No file yet. */
    assert(kui_media_marks_append(m,3,false,log_line));marks_expect(m,3,false);marks_file_size(32);
    assert(kui_media_marks_append(m+3,2,false,log_line));marks_expect(m,5,false);marks_file_size(48);
    /* A torn record at the end is not read, and the next record replaces it. */
    marks_file_write(48,"torn!",5);marks_file_size(53);marks_expect(m,5,false);
    assert(kui_media_marks_append(m+5,1,false,log_line));marks_expect(m,6,false);marks_file_size(56);
    struct kui_media_mark wrong[2]={{m[1].path_crc,m[1].check^0x100u},{m[2].path_crc,KUI_MEDIA_MARK_CHECK(m[2].path_crc,0)}};
    marks_file_write(16,wrong,sizeof(wrong));
    struct kui_media_mark kept[4]={m[0],m[3],m[4],m[5]};
    marks_expect(kept,4,false);
    marks_file_write(0,"X",1);marks_expect(NULL,0,true);
    assert(kui_media_marks_append(m+7,2,true,log_line));marks_expect(m+7,2,false);marks_file_size(24);
    /* Three bytes, as after a card that filled up. The next write repairs it. */
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK);
    assert(f_unlink(KUI_MEDIA_MARKS_PATH)==FR_OK);art_write(KUI_MEDIA_MARKS_PATH,"KUI",3);
    marks_expect(NULL,0,true);
    assert(kui_media_marks_append(m+9,1,false,log_line));marks_expect(m+9,1,false);marks_file_size(16);
    /* The largest list. It takes no more, and nothing in it changes. */
    assert(kui_media_marks_append(m,KUI_MEDIA_MARKS_MAX,true,log_line));
    marks_expect(m,KUI_MEDIA_MARKS_MAX,false);marks_file_size(8u+8u*KUI_MEDIA_MARKS_MAX);
    assert(kui_media_marks_append(m+4,1,false,log_line));
    marks_expect(m,KUI_MEDIA_MARKS_MAX,false);marks_file_size(8u+8u*KUI_MEDIA_MARKS_MAX);
    assert(kui_games_storage_open(log_line)==KUI_GAMES_STORAGE_OK && f_unlink(KUI_MEDIA_MARKS_PATH)==FR_OK);
    marks_expect(NULL,0,false);
    assert(kui_games_storage_release());
    puts("PASS finished games list: append, torn end, damaged records, another version, a short file and the full list");
}
