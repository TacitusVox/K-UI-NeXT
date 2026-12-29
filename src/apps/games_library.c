/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/games_library.h"
#include "kui/games_covers.h"
#include "kui/games_group.h"
#include "kui/games_media_storage.h"
#include "kui/internet_cover.h"
#include "kui/games_storage.h"
#include "kui/games_scan_log.h"
#include "kui/hash.h"
#include "kui/cover_image.h"
#include "kui/media.h"
#include "kui/storage.h"
#include "platform.h"
#include "diskio.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define LIBRARY_FOLDER "0:/KUI/games-library"
#define LIBRARY_HEADER 96u
#define LIBRARY_ROWS 1024u
#define LIBRARY_MAX_BYTES (2u*1024u*1024u)
#define RECORD_HEADER 16u
#define GROUP_EVIDENCE_BYTES (11u+7u+129u+9u)
#define EPOCH_BYTES 64u
#ifndef KUI_BUILD_ID
#define KUI_BUILD_ID "local-unversioned"
#endif
struct library_group {char key[33],name[KUI_DEST_NAME_CAP];unsigned count,first,representative,label_set;uint16_t media_slot;bool valid,metadata;};
struct library_member {unsigned group;uint16_t disc;bool duplicate;};
/* Retain consecutive letter runs in the existing query index. The cache
 * lives and expires with its sorted, filtered folder. No extra allocation
 * or temporary eight-row page is needed to navigate it. */
struct query_row {uint16_t index;char letter;bool start;};
_Static_assert(LIBRARY_ROWS<=UINT16_MAX && sizeof(struct query_row)==sizeof(uint32_t),"query index budget");
struct library {
    uint8_t *wire;
    size_t reserved; /* bytes held at wire while rows are appended; else 0 */
    uint32_t *offsets;
    struct library_group *groups;
    struct library_member *members;
    char (*media_keys)[33];
    unsigned media_groups;
    uint32_t *display,*group_display;
    size_t bytes;
    unsigned count,group_count,display_count,slot;
    uint64_t sequence,epoch,mount_serial;
    uint8_t identity[32];
    char root[KUI_DEST_ROOT_CAP];
    bool resource_error;
    /* library_validate has checked every record and no record byte has
     * changed since: a read copies the fields without checking them again. */
    bool admitted;
    uint32_t filtered[2][KUI_GAMES_ACTIVITY_CAP];
    unsigned filtered_count[2];
    bool filtered_ready;
    unsigned version;
    struct query_row *query_display;
    unsigned query_count;
    struct kui_games_query query;
    char query_group[33];
    bool query_ready;
};
static struct library saved;
/* In addition to the current folder, retain at most two previously visited
 * folders during one live Games mount. Large catalogues still work normally. */
#define RECENT_FOLDER_BYTES (512u*1024u)
static struct library recent_folders[2];
/* Set when a scan refuses a folder for holding more than LIBRARY_ROWS items. */
static bool folder_crowded;
static bool distrust_disk;
/* Read from the card once. Ready without a table means an empty one: a card
 * with no history or no edits keeps no memory for them. */
static struct kui_games_activity *activity;
static bool activity_attempted,activity_ready;
static struct kui_games_metadata *edits;
static bool edits_attempted,edits_ready;
/* Only the sole worker's explicit scan enables these checkpoints. The small
 * persistent record is closed before descending through discovery/parsers. */
static struct {
    bool active,warned;
    kui_log_fn log;
    char root[KUI_DEST_ROOT_CAP],image[KUI_GAMES_FILE_CAP];
    char text[KUI_GAMES_SCAN_LOG_TEXT_MAX+1u];
    const char *last_work;
    unsigned index,count,offset;
} scan_trace;
static void scan_checkpoint(const char *phase,const char *image,unsigned index,unsigned count,unsigned offset,bool terminal) {
    if(!scan_trace.active)return;
    if(image)snprintf(scan_trace.image,sizeof(scan_trace.image),"%s",image);
    if(!terminal)scan_trace.last_work=phase;
    scan_trace.index=index;scan_trace.count=count;scan_trace.offset=offset;
    uintptr_t sp=0;
#if defined(KUI_SH_COMPILER)
    __asm__ __volatile__("mov r15,%0":"=r"(sp));
#endif
    int length=snprintf(scan_trace.text,sizeof(scan_trace.text),
        "build=%s\nphase=%s\nlast_work_phase=%s\nroot=%s\nentry_index=%u\nentry_count=%u\npage_offset=%u\nimage_path=%s\ntransport=%u\nstack_pointer=%08lx\n",
        KUI_BUILD_ID,phase,scan_trace.last_work?scan_trace.last_work:"none",scan_trace.root,
        index,count,offset,scan_trace.image,kui_storage_active(),(unsigned long)sp);
    bool ok=length>0 && (size_t)length<sizeof(scan_trace.text) &&
        kui_games_storage_open(scan_trace.log)==KUI_GAMES_STORAGE_OK &&
        kui_games_scan_log_write(scan_trace.text,(size_t)length,scan_trace.log);
    if(!ok && !scan_trace.warned) {
        scan_trace.warned=true;
        if(scan_trace.log)scan_trace.log("Games scan breadcrumb not saved; prior usable phase retained");
    }
}
static void scan_phase(const char *phase) {
    scan_checkpoint(phase,NULL,scan_trace.index,scan_trace.count,scan_trace.offset,false);
}
static bool stopped(kui_cancel_fn cancel) {return cancel && cancel();}
static uint16_t get16(const uint8_t *p) {return (uint16_t)(p[0]|(unsigned)p[1]<<8);}
static uint32_t get32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint64_t get64(const uint8_t *p) {return get32(p)|(uint64_t)get32(p+4)<<32;}
static void put16(uint8_t *p,unsigned n) {p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8);}
static void put32(uint8_t *p,uint32_t n) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(n>>(8*i));}
static void put64(uint8_t *p,uint64_t n) {put32(p,(uint32_t)n);put32(p+4,(uint32_t)(n>>32));}
static unsigned char folded_byte(unsigned char byte) {
    return byte>='A' && byte<='Z'?(unsigned char)(byte+('a'-'A')):byte;
}
static bool fold_equal(const char *a,const char *b) {
    while(*a && *b) {
        if(folded_byte((unsigned char)*a++)!=folded_byte((unsigned char)*b++))return false;
    }
    return !*a && !*b;
}
static void library_free(struct library *lib) {
    free(lib->media_keys);
    free(lib->wire);free(lib->offsets);free(lib->groups);free(lib->members);free(lib->display);free(lib->group_display);free(lib->query_display);memset(lib,0,sizeof(*lib));
}
static void forget_recent_folders(void) {
    for(unsigned i=0;i<2;i++)library_free(&recent_folders[i]);
}
static size_t folder_bytes(const struct library *folder) {
    if(!folder->wire)return 0;
    size_t rows=folder->count?folder->count:1;
    return folder->bytes+(folder->media_keys?folder->media_groups*sizeof(*folder->media_keys):0)+rows*(sizeof(*folder->members)+sizeof(*folder->groups)+
        sizeof(*folder->offsets)+sizeof(*folder->display)+sizeof(*folder->group_display)+
        (folder->query_display?sizeof(*folder->query_display):0));
}
/* Transfer ownership of the parsed arrays, with no new allocation. */
static void select_folder(struct library *folder) {
    size_t bytes=folder_bytes(&saved);
    if(saved.mount_serial && saved.mount_serial==folder->mount_serial && bytes<=RECENT_FOLDER_BYTES) {
        if(recent_folders[0].wire) {
            library_free(&recent_folders[1]);
            recent_folders[1]=recent_folders[0];
        }
        recent_folders[0]=saved;
        if(bytes+folder_bytes(&recent_folders[1])>RECENT_FOLDER_BYTES)library_free(&recent_folders[1]);
    } else library_free(&saved);
    saved=*folder;memset(folder,0,sizeof(*folder));kui_games_cache_clear();
}
/* Take over a complete table, or let go of the resident one with NULL. */
static void keep_activity(struct kui_games_activity *table) {
    free(activity);activity=table;
    if(table && !table->count && !table->clock) {free(table);activity=NULL;}
}
static void keep_edits(struct kui_games_metadata *table) {
    free(edits);edits=table;
    if(table && !table->count) {free(table);edits=NULL;}
}
static void forget_activity(void) {keep_activity(NULL);activity_attempted=activity_ready=false;}
void kui_games_library_clear(void) {forget_recent_folders();library_free(&saved);forget_activity();keep_edits(NULL);edits_attempted=edits_ready=false;}
static bool ensure_edits(kui_log_fn log) {
    if(edits_attempted)return edits_ready;
    edits_attempted=true;
    struct kui_games_metadata *table=calloc(1,sizeof(*table));
    bool was_mounted=kui_games_storage_active();
    bool ok=table && kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK && kui_games_metadata_load(table,log);
    if(!was_mounted && !kui_games_storage_done(ok))ok=false;
    if(!ok) {
        free(table);table=NULL;
        if(log)log("Games library: custom titles and art are unavailable until the Games data is loaded again");
    }
    keep_edits(table);edits_ready=ok;
    return ok;
}
bool kui_games_library_ready(const char *root) {return root && saved.wire && !strcmp(saved.root,root);}
static bool safe_path(const char *root,const char *path,bool directory) {
    size_t n=strlen(root);
    if(!path[0] || (strcmp(root,"/") && (strncmp(root,path,n) || path[n]!='/')))return false;
    if(directory) {char normalized[KUI_DEST_ROOT_CAP];return kui_destination_normalize(normalized,path) && !strcmp(normalized,path);}
    const char *leaf=strrchr(path,'/');char parent[KUI_DEST_ROOT_CAP],normalized[KUI_DEST_ROOT_CAP];
    if(!leaf || !leaf[1] || !kui_destination_name_valid(leaf+1) || (size_t)(leaf-path)>=sizeof(parent))return false;
    if(leaf==path)strcpy(parent,"/");else {memcpy(parent,path,(size_t)(leaf-path));parent[leaf-path]=0;}
    return kui_destination_normalize(normalized,parent) && !strcmp(parent,normalized);
}
static bool mkdirs(void) {
    FRESULT r=f_mkdir("0:/KUI");if(r!=FR_OK && r!=FR_EXIST)return false;
    r=f_mkdir(LIBRARY_FOLDER);return r==FR_OK || r==FR_EXIST;
}
static void epoch_path(char out[80],unsigned slot) {snprintf(out,80,LIBRARY_FOLDER "/generation-%c.bin",slot?'b':'a');}
static bool epoch_valid(const uint8_t wire[EPOCH_BYTES],const uint8_t identity[32],uint64_t *sequence) {
    if(memcmp(wire,"KUIGGEN1",8) || memcmp(wire+16,identity,32) || get32(wire+60)!=kui_crc32(0,wire,60))return false;
    for(unsigned i=48;i<60;i++)if(wire[i])return false;
    *sequence=get64(wire+8);return *sequence!=0;
}
/* Missing slots establish the initial generation. A damaged generation with
 * no surviving slot is an error, never permission to accept an older index. */
static bool epoch_load(const uint8_t identity[32],uint64_t *sequence,unsigned *slot,bool *corrupt) {
    *sequence=0;*slot=1;bool damaged=false;if(corrupt)*corrupt=false;
    for(unsigned i=0;i<2;i++) {
        char path[80];epoch_path(path,i);FIL file;FRESULT r=f_open(&file,path,FA_READ);
        if(r==FR_NO_FILE || r==FR_NO_PATH)continue;
        if(r!=FR_OK)return false;
        uint8_t wire[EPOCH_BYTES];UINT got=0;
        bool ok=f_size(&file)==sizeof(wire),io_error=false;
        if(ok) {ok=f_read(&file,wire,sizeof(wire),&got)==FR_OK && got==sizeof(wire);io_error=!ok;}
        if(f_close(&file)!=FR_OK)return false;
        if(io_error)return false;
        uint64_t seq=0;
        if(ok && epoch_valid(wire,identity,&seq)) {if(seq>*sequence) {*sequence=seq;*slot=i;}}
        else if(ok && memcmp(wire+16,identity,32)) { /* another filesystem's generation is irrelevant */ }
        else damaged=true;
    }
    if(corrupt)*corrupt=damaged && !*sequence;
    return !damaged || *sequence!=0;
}
#define CHECK_READ_CHUNK (32u*1024u)
static bool write_checked(const char *path,const uint8_t *wire,size_t bytes,kui_cancel_fn cancel) {
    if(stopped(cancel) || bytes>UINT_MAX)return false;
    FIL file;if(f_open(&file,path,FA_WRITE|FA_CREATE_ALWAYS)!=FR_OK)return false;
    bool ok=true;size_t at=0;
    while(ok && at<bytes) {
        if(stopped(cancel)) {ok=false;break;}
        UINT count=(UINT)(bytes-at>4096?4096:bytes-at),done=0;
        ok=f_write(&file,wire+at,count,&done)==FR_OK && done==count;at+=done;
    }
    if(f_sync(&file)!=FR_OK)ok=false;
    if(f_close(&file)!=FR_OK)ok=false;
    if(!ok || stopped(cancel))return false;
    scan_phase("publish-readback");
    if(f_open(&file,path,FA_READ)!=FR_OK)return false;
    /* One read command per piece. Without the memory for a piece the same
     * comparison runs one sector at a time. */
    uint8_t sector[512],*buffer=sector,*piece=NULL;size_t cap=sizeof(sector);
    ok=f_size(&file)==bytes;at=0;
    if(ok && bytes>sizeof(sector)) {
        size_t wanted=bytes<CHECK_READ_CHUNK?bytes:CHECK_READ_CHUNK;
        piece=malloc(wanted);if(piece) {buffer=piece;cap=wanted;}
    }
    while(ok && at<bytes) {
        if(stopped(cancel)) {ok=false;break;}
        UINT count=(UINT)(bytes-at>cap?cap:bytes-at),done=0;
        ok=f_read(&file,buffer,count,&done)==FR_OK && done==count && !memcmp(buffer,wire+at,count);at+=done;
    }
    free(piece);
    if(f_close(&file)!=FR_OK)ok=false;
    return ok && !stopped(cancel);
}
static bool epoch_advance(const uint8_t identity[32],uint64_t sequence,unsigned slot) {
    if(sequence==UINT64_MAX || !mkdirs())return false;
    uint8_t wire[EPOCH_BYTES]={0};char path[80];
    memcpy(wire,"KUIGGEN1",8);put64(wire+8,sequence+1);memcpy(wire+16,identity,32);
    put32(wire+60,kui_crc32(0,wire,60));epoch_path(path,slot^1u);
    return write_checked(path,wire,sizeof(wire),NULL);
}
bool kui_games_library_invalidate_mounted(kui_log_fn log) {
    uint8_t identity[32];uint64_t sequence=0;unsigned slot=0;
    kui_games_library_clear();kui_games_cache_clear();
    bool ok=kui_games_storage_identity(identity) && epoch_load(identity,&sequence,&slot,NULL) && epoch_advance(identity,sequence,slot);
    distrust_disk=!ok;
    if(!ok && log)log("Games library: saved catalogue invalidation could not be confirmed");
    return ok;
}
bool kui_games_library_invalidate(const char *root,kui_log_fn log) {
    (void)root;
    if(kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK) {
        kui_games_library_clear();kui_games_cache_clear();distrust_disk=true;
        if(log)log("Games library: cannot mount card to invalidate saved catalogue");
        return false;
    }
    bool ok=kui_games_library_invalidate_mounted(log);
    if(!kui_games_storage_done(ok))ok=false;
    distrust_disk=!ok;return ok;
}
static void library_path(char out[96],const char *root,unsigned slot) {
    uint32_t hash=kui_crc32(0,root,strlen(root));snprintf(out,96,LIBRARY_FOLDER "/%08lx-%c.bin",(unsigned long)hash,slot?'b':'a');
}
const char *kui_games_library_watch_root_mounted(void) {
    /* Advanced > Browse SD starts at /. A persisted catalogue for that
     * entry point means Games can also have indexed its other folders. */
    if(saved.wire && strncmp(saved.root,KUI_GAMES_SCAN_ROOT "/",sizeof(KUI_GAMES_SCAN_ROOT)) &&
       strcmp(saved.root,KUI_GAMES_SCAN_ROOT))return "/";
    for(unsigned i=0;i<2;i++) {
        char path[96];FILINFO info;library_path(path,"/",i);
        FRESULT r=f_stat(path,&info);
        if(r!=FR_NO_FILE && r!=FR_NO_PATH)return "/";
    }
    return KUI_GAMES_SCAN_ROOT;
}
static bool index_filename(const char *name) {
    if(strlen(name)!=14 || name[8]!='-' || (name[9]!='a' && name[9]!='b' && name[9]!='A' && name[9]!='B') || !fold_equal(name+10,".bin"))return false;
    for(unsigned i=0;i<8;i++)if(!((name[i]>='0' && name[i]<='9') || (name[i]>='a' && name[i]<='f') || (name[i]>='A' && name[i]<='F')))return false;
    return true;
}
/* A damaged generation ledger can be repaired only after every generated
 * root index has been removed. Deletion is restricted to our exact filenames;
 * unknown user files stay untouched. A failed reset leaves the damaged ledger
 * in place, so old indices remain inadmissible. */
static bool epoch_recover(kui_cancel_fn cancel) {
    for(unsigned removed=0;removed<=4096;removed++) {
        if(stopped(cancel))return false;
        DIR dir;FRESULT r=f_opendir(&dir,LIBRARY_FOLDER);if(r!=FR_OK)return false;
        bool ok=true,found=false;char name[32]={0};
        for(unsigned scanned=0;scanned<32768;scanned++) {
            FILINFO info;r=f_readdir(&dir,&info);
            if(r!=FR_OK) {ok=false;break;}
            if(!info.fname[0])break;
            if(!(info.fattrib&AM_DIR) && index_filename(info.fname)) {strcpy(name,info.fname);found=true;break;}
            if(scanned==32767)ok=false;
        }
        if(f_closedir(&dir)!=FR_OK)ok=false;
        if(!ok)return false;
        if(!found) {
            for(unsigned i=0;i<2;i++) {char path[80];epoch_path(path,i);r=f_unlink(path);if(r!=FR_OK && r!=FR_NO_FILE && r!=FR_NO_PATH)return false;}
            return true;
        }
        if(removed==4096)return false;
        char path[96];snprintf(path,sizeof(path),LIBRARY_FOLDER "/%s",name);if(f_unlink(path)!=FR_OK)return false;
    }
    return false;
}
static unsigned record_fields(const struct library *lib) {return lib->version>=3?5u:4u;}
static unsigned record_header(const struct library *lib) {return lib->version>=3?16u:12u;}
static size_t record_bytes(const struct library *lib,const uint8_t *p) {
    size_t bytes=record_header(lib)+(lib->version>=4?GROUP_EVIDENCE_BYTES:0u);
    for(unsigned i=0;i<record_fields(lib);i++)bytes+=get16(p+i*2u);
    return bytes;
}
static bool record_evidence(const struct library *lib,unsigned index,struct kui_games_group_evidence *out) {
    memset(out,0,sizeof(*out));
    if(lib->version<4)return true;
    const uint8_t *p=lib->wire+lib->offsets[index];
    size_t bytes=record_bytes(lib,p);if(bytes>lib->bytes-lib->offsets[index])return false;
    const uint8_t *fields=p+bytes-GROUP_EVIDENCE_BYTES;
    if(!p[11]) {
        if(p[12])return false;
        for(unsigned i=0;i<GROUP_EVIDENCE_BYTES;i++)if(fields[i])return false;
        return true;
    }
    out->disc=p[11];out->total=p[12];
    memcpy(out->product,fields,11);memcpy(out->version,fields+11,7);memcpy(out->title,fields+18,129);memcpy(out->region,fields+147,9);
    char *strings[]={out->product,out->version,out->title,out->region};const size_t caps[]={11,7,129,9};
    for(unsigned i=0;i<4;i++) {
        const char *end=memchr(strings[i],0,caps[i]);if(!end)return false;
        for(size_t j=(size_t)(end-strings[i])+1u;j<caps[i];j++)if(strings[i][j])return false;
    }
    return kui_games_group_evidence_equal(out,out);
}
/* The complete check of one record: its lengths, text, paths and IP fields. */
static bool record_checked(const struct library *lib,unsigned index,struct kui_games_entry *entry) {
    unsigned fields=record_fields(lib),header=record_header(lib),flags=fields*2u;
    size_t at=lib->offsets[index];if(at>lib->bytes || lib->bytes-at<header)return false;
    const uint8_t *p=lib->wire+at;unsigned lengths[5]={0};size_t total=header+(lib->version>=4?GROUP_EVIDENCE_BYTES:0u);
    for(unsigned i=0;i<fields;i++) {lengths[i]=get16(p+2*i);total+=lengths[i];}
    if(total>lib->bytes-at || (p[flags]&~3u))return false;
    for(unsigned i=lib->version>=4?13u:flags+1u;i<header;i++)if(p[i])return false;
    memset(entry,0,sizeof(*entry));char *strings[]={entry->name,entry->path,entry->variant_2048_path,entry->title,entry->region};
    const size_t caps[]={sizeof(entry->name),sizeof(entry->path),sizeof(entry->variant_2048_path),sizeof(entry->title),sizeof(entry->region)};
    p+=header;
    for(unsigned i=0;i<fields;i++) {
        if(lengths[i]>=caps[i] || memchr(p,0,lengths[i]))return false;
        memcpy(strings[i],p,lengths[i]);strings[i][lengths[i]]=0;p+=lengths[i];
    }
    entry->directory=(lib->wire[at+flags]&1u)!=0;entry->disabled=(lib->wire[at+flags]&2u)!=0;
    if(!kui_destination_name_valid(entry->name))return false;
    if(!entry->disabled && !safe_path(lib->root,entry->path,entry->directory))return false;
    if(entry->disabled && entry->path[0] && !safe_path(lib->root,entry->path,entry->directory))return false;
    if(entry->variant_2048_path[0] && (entry->directory || entry->disabled ||
        !safe_path(lib->root,entry->variant_2048_path,false) || !strcmp(entry->path,entry->variant_2048_path)))return false;
    for(const unsigned char *c=(const unsigned char *)entry->title;*c;c++)if(*c<32 || *c==127)return false;
    for(const unsigned char *c=(const unsigned char *)entry->region;*c;c++)if(*c<32 || *c>126)return false;
    struct kui_games_group_evidence evidence;if(!record_evidence(lib,index,&evidence))return false;
    if(evidence.disc) {entry->disc=evidence.disc;if(!entry->region[0])strcpy(entry->region,evidence.region);}
    return true;
}
/* What record_checked gives for a record library_validate has admitted,
 * with no check repeated: the admitted lengths fit their buffers, and an
 * IP region is terminated and zero filled within its nine bytes. */
_Static_assert(sizeof(((struct kui_games_entry *)0)->region)==sizeof(((struct kui_games_group_evidence *)0)->region),"IP region copy");
static void record_copy(const struct library *lib,unsigned index,struct kui_games_entry *entry) {
    unsigned fields=record_fields(lib);
    const uint8_t *record=lib->wire+lib->offsets[index],*p=record+record_header(lib);
    memset(entry,0,sizeof(*entry));char *strings[]={entry->name,entry->path,entry->variant_2048_path,entry->title,entry->region};
    for(unsigned i=0;i<fields;i++) {unsigned length=get16(record+2u*i);memcpy(strings[i],p,length);p+=length;}
    entry->directory=(record[fields*2u]&1u)!=0;entry->disabled=(record[fields*2u]&2u)!=0;
    if(lib->version>=4 && record[11]) {
        entry->disc=record[11];
        if(!entry->region[0])memcpy(entry->region,p+11u+7u+129u,sizeof(entry->region));
    }
}
/* found, when given, receives the edit applied to a decoded record. */
static bool decode_record_edit(const struct library *lib,unsigned index,struct kui_games_entry *entry,
    const struct kui_games_metadata_entry **found) {
    if(index>=lib->count)return false;
    if(lib->admitted)record_copy(lib,index,entry);
    else if(!record_checked(lib,index,entry))return false;
    const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,entry->path,""):NULL;
    if(found)*found=edit;
    if(edit) {
        if(edit->edit.alias[0]) {strcpy(entry->title,edit->edit.alias);entry->custom_title=true;}
        strcpy(entry->cover_path,edit->edit.cover_path);
        if(edit->region[0])strcpy(entry->region,edit->region);
        if(edit->disc)entry->disc=edit->disc;
    }
    return true;
}
static bool decode_record(const struct library *lib,unsigned index,struct kui_games_entry *entry) {
    return decode_record_edit(lib,index,entry,NULL);
}
/* Every check that needs only the fixed header of a file of this size.
 * library_validate starts with the same checks, so a refused header is
 * always a file the complete check would also refuse. */
static bool library_header(const uint8_t *p,size_t bytes,const char *root,const uint8_t identity[32],uint64_t epoch) {
    if(bytes<LIBRARY_HEADER)return false;
    unsigned version=get32(p+8),root_bytes=get16(p+64);
    if((version!=2 && version!=3 && version!=4) ||
       memcmp(p,version==4?"KUIGLIB4":version==3?"KUIGLIB3":"KUIGLIB2",8) || get32(p+12)!=bytes ||
       !get64(p+16) || get64(p+24)!=epoch || memcmp(p+32,identity,32) || get32(p+72)!=kui_crc32(0,p,72))return false;
    for(unsigned i=76;i<LIBRARY_HEADER;i++)if(p[i])return false;
    return root_bytes==strlen(root) && root_bytes<KUI_DEST_ROOT_CAP && get16(p+66)<=LIBRARY_ROWS &&
        root_bytes<=bytes-LIBRARY_HEADER;
}
static bool library_validate(struct library *lib,const char *root,const uint8_t identity[32],uint64_t epoch) {
    const uint8_t *p=lib->wire;
    lib->admitted=false; /* every record below gets the complete check */
    if(!library_header(p,lib->bytes,root,identity,epoch) ||
       get32(p+68)!=kui_crc32(0,p+LIBRARY_HEADER,lib->bytes-LIBRARY_HEADER))return false;
    lib->version=get32(p+8);
    unsigned root_bytes=get16(p+64);lib->count=get16(p+66);
    if(memcmp(p+LIBRARY_HEADER,root,root_bytes))return false;
    if(lib->root!=root)strcpy(lib->root,root);
    memmove(lib->identity,identity,32);lib->epoch=epoch;lib->sequence=get64(p+16);
    lib->offsets=calloc(lib->count?lib->count:1,sizeof(*lib->offsets));
    if(!lib->offsets) {lib->resource_error=true;return false;}
    size_t at=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<lib->count;i++) {
        unsigned header=record_header(lib);
        if(lib->bytes-at<header)return false;
        lib->offsets[i]=(uint32_t)at;struct kui_games_entry entry;
        if(!decode_record(lib,i,&entry))return false;
        at+=record_bytes(lib,p+lib->offsets[i]);
    }
    lib->admitted=at==lib->bytes;return lib->admitted;
}
static const struct library *sorting;
static const char *group_title(const struct library *lib,unsigned group) {
    const struct library_group *g=&lib->groups[group-1u];
    const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,lib->root,g->key):NULL;
    return edit && edit->edit.alias[0]?edit->edit.alias:g->name;
}
static int display_order(const void *left,const void *right) {
    unsigned a=*(const uint32_t *)left,b=*(const uint32_t *)right;
    unsigned ag=sorting->members[a].group,bg=sorting->members[b].group;
    struct kui_games_entry ae,be;
    if(!decode_record(sorting,a,&ae) || !decode_record(sorting,b,&be))return 0;
    const char *an=ag && sorting->groups[ag-1].valid?group_title(sorting,ag):ae.custom_title?ae.title:ae.name;
    const char *bn=bg && sorting->groups[bg-1].valid?group_title(sorting,bg):be.custom_title?be.title:be.name;
    const unsigned char *x=(const unsigned char *)an,*y=(const unsigned char *)bn;
    while(*x && *y) {unsigned p=*x++,q=*y++;if(p>='A'&&p<='Z')p+='a'-'A';if(q>='A'&&q<='Z')q+='a'-'A';if(p!=q)return p<q?-1:1;}
    if(*x!=*y)return *x?1:-1;
    int cmp=strcmp(an,bn);return cmp?cmp:a<b?-1:a>b?1:0;
}
/* The string display_order derives for a row on every comparison, found
 * once per sort: a valid group's title, else the row's alias, else its name.
 * Titles stay in the group and edit tables and names in the checked wire,
 * which no sort changes. text is NULL for a row that does not decode;
 * display_order calls any pair with such a row equal. */
struct display_key {const char *text;uint16_t index;uint8_t length;bool raw;};
_Static_assert(KUI_COVER_TITLE_CAP<=256 && KUI_DEST_NAME_CAP<=256,"display key length");
static const struct display_key *display_keys;
static int display_key_order(const void *left,const void *right) {
    unsigned a=*(const uint32_t *)left,b=*(const uint32_t *)right;
    const struct display_key *x=&display_keys[a],*y=&display_keys[b];
    if(!x->text || !y->text)return 0;
    size_t n=x->length<y->length?x->length:y->length;
    for(size_t i=0;i<n;i++) {
        unsigned p=(unsigned char)x->text[i],q=(unsigned char)y->text[i];
        if(p>='A'&&p<='Z')p+='a'-'A';
        if(q>='A'&&q<='Z')q+='a'-'A';
        if(p!=q)return p<q?-1:1;
    }
    if(x->length!=y->length)return x->length>y->length?1:-1;
    int cmp=memcmp(x->text,y->text,n);return cmp?cmp:a<b?-1:a>b?1:0;
}
/* Out of line: the scratch record is released before qsort runs. */
static __attribute__((noinline)) void display_keys_fill(const struct library *lib,struct display_key *keys) {
    for(unsigned at=0;at<lib->display_count;at++) {
        unsigned index=lib->display[at],group=lib->members[index].group;struct display_key *key=&keys[index];
        struct kui_games_entry entry;const struct kui_games_metadata_entry *edit=NULL;
        if(!decode_record_edit(lib,index,&entry,&edit)) {key->text=NULL;key->length=0;continue;}
        key->index=(uint16_t)index;
        key->raw=false;
        if(group && lib->groups[group-1u].valid)key->text=group_title(lib,group);
        else if(entry.custom_title)key->text=edit->edit.alias;
        else {
            /* The first record field: what decode_record copied to entry.name. */
            const uint8_t *p=lib->wire+lib->offsets[index];
            key->raw=true;
            key->text=(const char *)p+record_header(lib);key->length=get16(p);continue;
        }
        key->length=strlen(key->text);
    }
}
/* Recognize only whole release tags, not letters in the game's name.
 * World/multi-market names must not get a single market by accident. */
static unsigned release_tags(const char *s,size_t n) {
    static const struct {const char *tag;unsigned mask;} tags[]={
        {"USA",2},{"US",2},{"NTSC-U",2},{"Europe",4},{"PAL",4},{"EUR",4},
        {"Japan",1},{"JPN",1},{"NTSC-J",1},{"World",7},{"NTSC",3}
    };
    unsigned result=0;
    for(size_t i=0;i<n;i++)if(s[i]=='(' || s[i]=='[') {
        size_t first=i+1;char close=s[i]=='('?')':']';
        while(++i<n && s[i]!=close) {}
        if(i==n)break;
        for(size_t j=0;j<sizeof(tags)/sizeof(*tags);j++)
            if(i-first==strlen(tags[j].tag) && !strncasecmp(s+first,tags[j].tag,i-first))
                result|=tags[j].mask;
    }
    return result;
}
static unsigned row_region(const struct kui_games_entry *e) {
    unsigned mask=0;
    for(const char *p=e->region;*p;p++) {
        if(*p=='J' || *p=='j')mask|=1;
        else if(*p=='U' || *p=='u')mask|=2;
        else if(*p=='E' || *p=='e')mask|=4;
        else if(*p!=' ')return 0;
    }
    if(!mask || (mask&(mask-1))) {
        const char *name=strrchr(e->path,'/');
        unsigned tag=release_tags(e->name,strlen(e->name));
        if(name) {
            const char *folder=name;
            while(folder>e->path && folder[-1]!='/')--folder;
            tag|=release_tags(folder,strlen(folder));
        }
        if(mask && !(tag&mask))return 0;
        mask=tag;
    }
    return mask==1?KUI_GAMES_REGION_JAPAN:mask==2?KUI_GAMES_REGION_USA:
           mask==4?KUI_GAMES_REGION_EUROPE:0;
}
static int title_order(const void *left,const void *right) {
    const struct display_key *a=left,*b=right;
    if(a->length!=b->length)return (int)a->length-(int)b->length;
    return strncasecmp(a->text,b->text,a->length);
}
/* Reuse the sort buffer after display order is final. Compare the actual
 * titles across the entire folder, including nonadjacent and off-page rows.
 * The wire holds length-prefixed fields. Keep aliases and set labels. */
static void tag_duplicates(struct library *lib,struct display_key *keys) {
    unsigned used=0;
    for(unsigned i=0;i<lib->count;i++) {
        struct display_key key=keys[i];
        if(!key.text)continue;
        const uint8_t *p=lib->wire+lib->offsets[i];
        if(p[record_fields(lib)*2u]&3u)continue;
        if(key.raw && get16(p+6)) {
            key.text+=key.length+get16(p+2)+get16(p+4);
            key.length=get16(p+6);
        }
        /* An already labelled copy still disambiguates an unlabelled
         * sibling. Trim only a terminal, explicit territory for comparison. */
        if(key.length && (key.text[key.length-1]==')' || key.text[key.length-1]==']')) {
            size_t n=key.length-1u;
            while(n && key.text[n]!='(' && key.text[n]!='[')--n;
            if(n && release_tags(key.text+n,key.length-n)) {
                while(n && key.text[n-1]==' ')--n;
                if(n)key.length=(uint8_t)n;
            }
        }
        keys[used++]=key;
    }
    qsort(keys,used,sizeof(*keys),title_order);
    for(unsigned i=1;i<used;i++)if(!title_order(keys+i-1,keys+i)) {
        lib->members[keys[i-1].index].duplicate=true;
        lib->members[keys[i].index].duplicate=true;
    }
}
/* Without the key table every comparison decodes both rows, in the same order. */
static void display_sort(struct library *lib) {
    struct display_key *keys=lib->display_count>1u?malloc(lib->count*sizeof(*keys)):NULL;
    for(unsigned i=0;i<lib->count;i++)lib->members[i].duplicate=false;
    if(!keys) {sorting=lib;qsort(lib->display,lib->display_count,sizeof(*lib->display),display_order);sorting=NULL;return;}
    memset(keys,0,lib->count*sizeof(*keys));
    display_keys_fill(lib,keys);
    display_keys=keys;qsort(lib->display,lib->display_count,sizeof(*lib->display),display_key_order);display_keys=NULL;
    tag_duplicates(lib,keys);
    free(keys);
}
static int member_order(const void *left,const void *right) {
    unsigned a=*(const uint32_t *)left,b=*(const uint32_t *)right;
    const struct library_member *am=&sorting->members[a],*bm=&sorting->members[b];
    if(am->group!=bm->group)return am->group<bm->group?-1:1;
    return am->disc<bm->disc?-1:am->disc>bm->disc?1:0;
}
/* A rip may leave disc one unnumbered and mark only later discs as D2.
 * Names select the bounded header-read candidates; only their real IP fields
 * establish the disc numbers and release. Keep the original base for keys. */
static bool group_candidate_base(const char *name,char base[KUI_DEST_NAME_CAP],unsigned *disc) {
    *disc=0;
    return kui_games_group_parse(name,base,disc) || kui_games_group_capture_base(name,base);
}
/* One order for family names: ASCII case is folded, and a run of spaces and
 * underscores counts as one space. Zero means the same family. */
static int group_family_order(const char *a,const char *b) {
    while(*a && *b) {
        unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;
        if(x=='_')x=' ';
        if(y=='_')y=' ';
        if(x>='A' && x<='Z')x+='a'-'A';
        if(y>='A' && y<='Z')y+='a'-'A';
        if(x!=y)return x<y?-1:1;
        if(x==' ') {
            while(*a==' ' || *a=='_')++a;
            while(*b==' ' || *b=='_')++b;
        }
    }
    return *a?1:*b?-1:0;
}
static bool group_family_equal(const char *a,const char *b) {return !group_family_order(a,b);}
static void evidence_key(const char *base,const struct kui_games_group_evidence *e,char key[33]) {
    struct kui_sha256 hash;uint8_t digest[32];static const char domain[]="K-UI capture disc group v1";
    const char *fields[]={base,e->title,e->product,e->version,e->region};
    kui_sha256_init(&hash);kui_sha256_update(&hash,domain,sizeof(domain));
    for(unsigned i=0;i<5;i++) {
        for(const unsigned char *p=(const unsigned char *)fields[i];*p;p++) {
            unsigned char c=*p;if(!i && c>='A' && c<='Z')c+='a'-'A';
            kui_sha256_update(&hash,&c,1);
        }
        const uint8_t zero=0;kui_sha256_update(&hash,&zero,1);
    }
    uint8_t total=(uint8_t)e->total;kui_sha256_update(&hash,&total,1);kui_sha256_digest(&hash,digest);
    static const char hex[]="0123456789abcdef";
    for(unsigned i=0;i<16;i++) {key[i*2u]=hex[digest[i]>>4];key[i*2u+1u]=hex[digest[i]&15u];}key[32]=0;
}
static void group_label(char out[KUI_DEST_NAME_CAP],const char *base,const char *suffix) {
    size_t tail=strlen(suffix),bytes=strlen(base),limit=KUI_DEST_NAME_CAP-1u-tail;
    if(bytes>limit) {
        bytes=limit;
        while(bytes && ((unsigned char)base[bytes]&0xc0u)==0x80u)--bytes;
    }
    memmove(out,base,bytes);memcpy(out+bytes,suffix,tail+1u);
}
static bool library_groups(struct library *lib) {
    lib->groups=calloc(lib->count?lib->count:1,sizeof(*lib->groups));
    lib->members=calloc(lib->count?lib->count:1,sizeof(*lib->members));
    if(!lib->groups || !lib->members) {lib->resource_error=true;return false;}
    for(unsigned i=0;i<lib->count;i++) {
        struct kui_games_entry entry;if(!decode_record(lib,i,&entry))return false;
        char base[KUI_DEST_NAME_CAP],key[33];unsigned disc=0;
        if(entry.directory || entry.disabled || !kui_games_group_parse(entry.name,base,&disc) || !kui_games_group_key(base,key))continue;
        unsigned g=0;for(;g<lib->group_count;g++)if(fold_equal(base,lib->groups[g].name))break;
        if(g==lib->group_count) {
            strcpy(lib->groups[g].key,key);strcpy(lib->groups[g].name,base);lib->groups[g].representative=i;lib->groups[g].valid=true;++lib->group_count;
            for(unsigned j=0;j<g;j++)if(!strcmp(lib->groups[j].key,key))lib->groups[g].valid=lib->groups[j].valid=false;
        }
        /* Every member of a group follows the record that created it. */
        for(unsigned j=lib->groups[g].representative;j<i;j++)if(lib->members[j].group==g+1 && lib->members[j].disc==disc)lib->groups[g].valid=false;
        lib->members[i]=(struct library_member){g+1,disc,false};++lib->groups[g].count;
    }
    for(unsigned i=0;i<lib->count;i++) {
        unsigned previous_group=lib->members[i].group;
        if(previous_group && (lib->groups[previous_group-1u].metadata ||
           lib->groups[previous_group-1u].count!=1u))continue;
        /* Only rows with IP evidence can join a proven set; every row of a
         * validated catalogue decodes, so the others need no decode here. */
        struct kui_games_group_evidence evidence;if(!record_evidence(lib,i,&evidence))return false;
        if(!evidence.disc)continue;
        struct kui_games_entry entry;if(!decode_record(lib,i,&entry))return false;
        char base[KUI_DEST_NAME_CAP],key[33];unsigned named_disc;
        if(entry.directory || entry.disabled ||
           !group_candidate_base(entry.name,base,&named_disc) ||
           (named_disc && named_disc!=evidence.disc))continue;
        if(previous_group) {
            lib->members[i].group=0;lib->groups[previous_group-1u].count=0;
            lib->groups[previous_group-1u].valid=false;
        }
        evidence_key(base,&evidence,key);
        unsigned g=0;for(;g<lib->group_count;g++)if(lib->groups[g].metadata && group_family_equal(base,lib->groups[g].name)) {
            struct kui_games_group_evidence previous;
            if(!record_evidence(lib,lib->groups[g].representative,&previous))return false;
            if(kui_games_group_evidence_equal(&previous,&evidence))break;
        }
        if(g==lib->group_count) {
            /* A lone explicit marker reserved one slot above. Reuse that
             * retired slot so conflicting mixed-name releases stay bounded
             * by the number of actual catalogue records. */
            for(g=0;g<lib->group_count;g++)if(!lib->groups[g].count)break;
            if(g==lib->group_count)++lib->group_count;
            lib->groups[g]=(struct library_group){0};
            strcpy(lib->groups[g].key,key);strcpy(lib->groups[g].name,base);lib->groups[g].representative=i;
            lib->groups[g].metadata=lib->groups[g].valid=true;
            for(unsigned j=0;j<lib->group_count;j++)if(j!=g && lib->groups[j].count &&
                !strcmp(lib->groups[j].key,key))lib->groups[g].valid=lib->groups[j].valid=false;
        }
        /* A created or reused slot starts here; a proven set's members follow it. */
        for(unsigned j=lib->groups[g].representative;j<i;j++)if(lib->members[j].group==g+1 && lib->members[j].disc==evidence.disc)lib->groups[g].valid=false;
        lib->members[i]=(struct library_member){g+1,evidence.disc,false};++lib->groups[g].count;
    }
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].count<2)lib->groups[i].valid=false;
    /* Distinct proven releases may share a capture title. Give each actual
     * set a release qualifier; unknown/conflicting singleton rows stay real.
     * Until a label is applied, a proven group's name is its representative's
     * capture base, so decide every qualifier before changing any name. */
    uint8_t qualified[LIBRARY_ROWS/8u]={0};
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].valid && lib->groups[i].metadata)
        for(unsigned j=i+1u;j<lib->group_count;j++)if(lib->groups[j].valid && lib->groups[j].metadata &&
            group_family_equal(lib->groups[i].name,lib->groups[j].name)) {
            qualified[i/8u]|=(uint8_t)(1u<<i%8u);qualified[j/8u]|=(uint8_t)(1u<<j%8u);
        }
    for(unsigned i=0;i<lib->group_count;i++)if(qualified[i/8u]&(1u<<i%8u)) {
        struct kui_games_group_evidence e;if(!record_evidence(lib,lib->groups[i].representative,&e))return false;
        char base[KUI_DEST_NAME_CAP],suffix[80];strcpy(base,lib->groups[i].name);
        snprintf(suffix,sizeof(suffix)," [%s %s %s %u discs]",e.region,e.version,e.product,e.total);
        group_label(lib->groups[i].name,base,suffix);
    }
    /* Equal visible fields, truncated titles and explicit-name groups can
     * still collide. Rank by stable key before changing any labels. */
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].valid && lib->groups[i].metadata) {
        bool collision=false;unsigned rank=1;
        for(unsigned j=0;j<lib->group_count;j++)if(j!=i && lib->groups[j].valid && fold_equal(lib->groups[i].name,lib->groups[j].name)) {
            collision=true;if(strcmp(lib->groups[j].key,lib->groups[i].key)<0)++rank;
        }
        if(collision)lib->groups[i].label_set=rank;
    }
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].label_set) {
            struct kui_games_entry entry;struct kui_games_group_evidence e;char base[KUI_DEST_NAME_CAP],suffix[80];unsigned named_disc;
            if(!decode_record(lib,lib->groups[i].representative,&entry) ||
               !record_evidence(lib,lib->groups[i].representative,&e) || !group_candidate_base(entry.name,base,&named_disc))return false;
            snprintf(suffix,sizeof(suffix)," [%s %s %s %u discs set %u]",e.region,e.version,e.product,e.total,lib->groups[i].label_set);
            group_label(lib->groups[i].name,base,suffix);
    }
    lib->display=calloc(lib->count?lib->count:1,sizeof(*lib->display));
    lib->group_display=calloc(lib->count?lib->count:1,sizeof(*lib->group_display));
    if(!lib->display || !lib->group_display) {lib->resource_error=true;return false;}
    unsigned member_count=0;
    for(unsigned i=0;i<lib->count;i++) {
        unsigned g=lib->members[i].group;
        if(g && lib->groups[g-1].valid) {
            lib->group_display[member_count++]=i;
            if(lib->groups[g-1].representative!=i)continue;
        }
        lib->display[lib->display_count++]=i;
    }
    display_sort(lib);
    sorting=lib;qsort(lib->group_display,member_count,sizeof(*lib->group_display),member_order);sorting=NULL;
    for(unsigned i=0;i<member_count;i++) {
        unsigned g=lib->members[lib->group_display[i]].group;
        if(!i || lib->members[lib->group_display[i-1]].group!=g) {
            lib->groups[g-1].first=i;
            lib->groups[g-1].media_slot=(uint16_t)lib->media_groups++;
        }
    }
    return true;
}
/* A damaged newer slot cannot hide a surviving complete generation. I/O
 * errors are distinguished from malformed files to avoid publishing a fresh
 * scan over an uncertain filesystem. */
enum load_result {LOAD_MISSING,LOAD_OK,LOAD_ERROR};
#define LIBRARY_READ_CHUNK (64u*1024u)
/* False for an open/read/close error or a stop. An absent, out-of-range or
 * refused header leaves the slot unadmitted without reading further. */
static __attribute__((noinline)) bool slot_header(const char *root,unsigned slot,const uint8_t identity[32],uint64_t epoch,
    kui_cancel_fn cancel,bool *admitted,uint64_t *sequence) {
    *admitted=false;
    char path[96];library_path(path,root,slot);FIL file;FRESULT r=f_open(&file,path,FA_READ);
    if(r==FR_NO_FILE || r==FR_NO_PATH)return true;
    if(r!=FR_OK)return false;
    FSIZE_t bytes=f_size(&file);bool ok=true;
    if(bytes>=LIBRARY_HEADER && bytes<=LIBRARY_MAX_BYTES) {
        uint8_t header[LIBRARY_HEADER];UINT got=0;
        ok=f_read(&file,header,sizeof(header),&got)==FR_OK && got==sizeof(header);
        *admitted=ok && library_header(header,(size_t)bytes,root,identity,epoch);
        if(*admitted)*sequence=get64(header+16);
    }
    if(f_close(&file)!=FR_OK)ok=false;
    return ok && !stopped(cancel);
}
/* A saved folder depends on the published scan of every ancestor, including
 * the optional card-root library. A rescan refreshes descendants on demand
 * even if their immediate parent is unchanged. Only fixed headers are read;
 * paging a resident catalogue needs no ancestor reads. */
static bool catalogue_identity(const char *root,const uint8_t volume[32],uint64_t epoch,
    uint8_t identity[32],kui_cancel_fn cancel) {
    memcpy(identity,volume,32);
    if(!root[1])return true;
    char ancestor[KUI_DEST_ROOT_CAP]="/";
    const char *component=root+1;
    for(;;) {
        uint64_t newest=0;
        for(unsigned slot=0;slot<2;slot++) {
            bool admitted=false;uint64_t sequence=0;
            if(!slot_header(ancestor,slot,identity,epoch,cancel,&admitted,&sequence))return false;
            if(admitted && sequence>newest)newest=sequence;
        }
        if(newest) {
            struct kui_sha256 hash;uint8_t encoded[8];put64(encoded,newest);
            kui_sha256_init(&hash);kui_sha256_update(&hash,identity,32);
            kui_sha256_update(&hash,ancestor,strlen(ancestor)+1u);kui_sha256_update(&hash,encoded,sizeof(encoded));
            kui_sha256_digest(&hash,identity);
        }
        const char *slash=strchr(component,'/');
        if(!slash)break;
        size_t length=(size_t)(slash-root);
        memcpy(ancestor,root,length);ancestor[length]=0;component=slash+1;
    }
    return true;
}
/* Read and check one complete slot. LOAD_MISSING: readable but malformed. */
static __attribute__((noinline)) enum load_result slot_load(struct library *out,const char *root,unsigned slot,
    const uint8_t identity[32],uint64_t epoch,kui_cancel_fn cancel) {
    char path[96];library_path(path,root,slot);FIL file;FRESULT r=f_open(&file,path,FA_READ);
    if(r==FR_NO_FILE || r==FR_NO_PATH)return LOAD_MISSING;
    if(r!=FR_OK)return LOAD_ERROR;
    struct library candidate={0};FSIZE_t bytes=f_size(&file);
    bool ok=bytes>=LIBRARY_HEADER && bytes<=LIBRARY_MAX_BYTES;
    bool memory_error=false;
    if(ok) {candidate.bytes=(size_t)bytes;candidate.wire=malloc(candidate.bytes);ok=candidate.wire!=NULL;memory_error=!ok;}
    bool io_error=false;
    for(size_t at=0;ok && at<candidate.bytes;) {
        if(stopped(cancel)) {ok=false;break;}
        UINT got=0,count=(UINT)(candidate.bytes-at>LIBRARY_READ_CHUNK?LIBRARY_READ_CHUNK:candidate.bytes-at);
        ok=f_read(&file,candidate.wire+at,count,&got)==FR_OK && got==count;
        io_error=!ok;at+=got;
    }
    if(f_close(&file)!=FR_OK) {ok=false;io_error=true;}
    if(stopped(cancel) || io_error || memory_error) {library_free(&candidate);out->resource_error=memory_error;return LOAD_ERROR;}
    if(ok && library_validate(&candidate,root,identity,epoch)) {*out=candidate;out->slot=slot;return LOAD_OK;}
    out->resource_error=candidate.resource_error;
    enum load_result result=candidate.resource_error?LOAD_ERROR:LOAD_MISSING;
    library_free(&candidate);return result;
}
/* Both fixed headers choose the order: the newest admitted slot is read and
 * validated completely, and the other one only if that fails. Equal
 * sequences keep slot a. Every byte read is still checked; an older slot
 * behind a valid newer one is no longer read at all. */
static enum load_result library_load(struct library *out,const char *root,const uint8_t identity[32],uint64_t epoch,kui_cancel_fn cancel) {
    bool admitted[2]={false,false};uint64_t sequence[2]={0,0};
    for(unsigned slot=0;slot<2;slot++)
        if(stopped(cancel) || !slot_header(root,slot,identity,epoch,cancel,&admitted[slot],&sequence[slot])) {
            library_free(out);return LOAD_ERROR;
        }
    unsigned newest=admitted[1] && (!admitted[0] || sequence[1]>sequence[0])?1u:0u;
    enum load_result result=LOAD_MISSING;
    for(unsigned attempt=0;attempt<2 && result==LOAD_MISSING;attempt++) {
        unsigned slot=newest^attempt;
        if(!admitted[slot])continue;
        result=stopped(cancel)?LOAD_ERROR:slot_load(out,root,slot,identity,epoch,cancel);
    }
    if(result==LOAD_ERROR || (result==LOAD_OK && !library_groups(out))) {
        bool exhausted=out->resource_error;library_free(out);out->resource_error=exhausted;return LOAD_ERROR;
    }
    return result;
}
/* Room for more bytes. The buffer grows by a quarter, so a long list is not
 * moved once per row; short of memory it asks for exactly this row. */
#define WIRE_GROW_MIN (16u*1024u)
static bool wire_reserve(struct library *lib,size_t bytes) {
    size_t need=lib->bytes+bytes,wanted=lib->bytes/4u;
    if(need<=lib->reserved)return true;
    wanted=need+(wanted>WIRE_GROW_MIN?wanted:WIRE_GROW_MIN);
    if(wanted>LIBRARY_MAX_BYTES)wanted=LIBRARY_MAX_BYTES;
    uint8_t *grown=realloc(lib->wire,wanted);
    if(!grown) {wanted=need;grown=realloc(lib->wire,wanted);}
    if(!grown)return false;
    lib->wire=grown;lib->reserved=wanted;return true;
}
/* A finished list keeps only its own bytes. */
static void wire_trim(struct library *lib) {
    uint8_t *exact=lib->reserved>lib->bytes?realloc(lib->wire,lib->bytes):NULL;
    if(exact)lib->wire=exact;
    lib->reserved=0;
}
static bool append_record(struct library *lib,const struct kui_games_entry *entry) {
    const char *strings[]={entry->name,entry->path,entry->variant_2048_path,entry->title,entry->region};size_t lengths[5],bytes=RECORD_HEADER+GROUP_EVIDENCE_BYTES;
    for(unsigned i=0;i<5;i++) {lengths[i]=strlen(strings[i]);bytes+=lengths[i];}
    if(bytes>LIBRARY_MAX_BYTES-lib->bytes)return false;
    lib->admitted=false;
    if(!wire_reserve(lib,bytes))return false;
    uint8_t *p=lib->wire+lib->bytes;memset(p,0,RECORD_HEADER);
    for(unsigned i=0;i<5;i++)put16(p+2*i,(unsigned)lengths[i]);
    p[10]=(uint8_t)((entry->directory?1u:0u)|(entry->disabled?2u:0u));p+=RECORD_HEADER;
    for(unsigned i=0;i<5;i++) {memcpy(p,strings[i],lengths[i]);p+=lengths[i];}
    memset(p,0,GROUP_EVIDENCE_BYTES);
    lib->bytes+=bytes;++lib->count;return true;
}
/* size rows from position first of the sorted order share this row's name. */
struct family {char name[KUI_DEST_NAME_CAP];unsigned named_disc;uint16_t first,size;bool unnumbered;};
static const struct family *sorting_families;
static int family_order(const void *left,const void *right) {
    unsigned a=*(const uint16_t *)left,b=*(const uint16_t *)right;
    int cmp=group_family_order(sorting_families[a].name,sorting_families[b].name);
    return cmp?cmp:a<b?-1:a>b?1:0;
}
/* Sort the named rows once: a family is a run of neighbours in row order. */
static void families_sort(struct family *families,uint16_t *order,unsigned count) {
    unsigned used=0;
    for(unsigned i=0;i<count;i++)if(families[i].name[0])order[used++]=(uint16_t)i;
    sorting_families=families;qsort(order,used,sizeof(*order),family_order);sorting_families=NULL;
    for(unsigned first=0,end;first<used;first=end) {
        bool unnumbered=false;
        for(end=first;end<used && group_family_equal(families[order[first]].name,families[order[end]].name);end++)
            if(!families[order[end]].named_disc)unnumbered=true;
        for(unsigned at=first;at<end;at++) {
            struct family *family=&families[order[at]];
            family->first=(uint16_t)first;family->size=(uint16_t)(end-first);family->unnumbered=unnumbered;
        }
    }
}
/* Capture's " (2)" suffix is only a collision counter. Read one real IP
 * header for each matching name family before considering it a disc set. */
static bool build_group_evidence(struct library *lib,kui_log_fn log,kui_cancel_fn cancel,bool check_numbered) {
    lib->admitted=false; /* IP fields are written into the records below */
    wire_trim(lib);
    /* The rows of the table, then their sorted order. */
    struct family *families=calloc(lib->count?lib->count:1u,sizeof(*families)+sizeof(uint16_t));
    lib->offsets=calloc(lib->count?lib->count:1u,sizeof(*lib->offsets));
    if(!families || !lib->offsets) {free(families);return false;}
    uint16_t *order=(uint16_t *)(families+lib->count);
    size_t at=LIBRARY_HEADER+strlen(lib->root);bool ok=true;
    for(unsigned i=0;i<lib->count;i++) {
        lib->offsets[i]=(uint32_t)at;at+=record_bytes(lib,lib->wire+at);
        struct kui_games_entry entry;
        if(!decode_record(lib,i,&entry)) {ok=false;break;}
        if(!entry.directory && !entry.disabled)
            (void)group_candidate_base(entry.name,families[i].name,&families[i].named_disc);
    }
    if(ok)families_sort(families,order,lib->count);
    for(unsigned i=0;i<lib->count && ok;i++) {
        if(stopped(cancel)) {ok=false;break;}
        if(!families[i].name[0])continue;
        const uint16_t *members=order+families[i].first;bool unnumbered=families[i].unnumbered;
        /* Numbered sets already have a chooser. Only an explicit rescan
         * examines their headers for sharing media across a verified release. */
        if(families[i].size<2u || (!unnumbered && !check_numbered))continue;
        struct kui_games_entry entry;if(!decode_record(lib,i,&entry)) {ok=false;break;}
        if(kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK) {ok=false;break;}
        struct kui_games_group_evidence evidence={0};
        scan_checkpoint("before-image-open",entry.path,i+1u,lib->count,0,false);
        enum kui_games_group_read_result result=kui_games_identity_group(entry.path,&evidence,cancel);
        scan_phase(result==KUI_GAMES_GROUP_READ_OK?"image-open-ok":result==KUI_GAMES_GROUP_READ_CANCELLED?
            "image-open-cancelled":result==KUI_GAMES_GROUP_READ_IO?"image-open-io-error":"image-open-unsupported");
        if(!unnumbered && result==KUI_GAMES_GROUP_READ_IO) {
            if(log)log("Game media: cannot verify %.72s; keeping per-disc media",entry.name);
            continue;
        }
        if(result==KUI_GAMES_GROUP_READ_IO || result==KUI_GAMES_GROUP_READ_CANCELLED) {
            if(log)log("Disc grouping: %.72s: header read failed; previous catalogue retained",entry.name);
            ok=false;break;
        }
        if(result!=KUI_GAMES_GROUP_READ_OK) {
            if(log)log("Disc grouping: %.72s: no usable multi-disc IP header; kept separate",entry.name);
            continue;
        }
        if(families[i].named_disc && families[i].named_disc!=evidence.disc) {
            if(log)log("Disc grouping: %.72s: name says disc %u but IP says %u; kept separate",
                entry.name,families[i].named_disc,evidence.disc);
            continue;
        }
        uint8_t *header=lib->wire+lib->offsets[i],*fields=header+record_bytes(lib,header)-GROUP_EVIDENCE_BYTES;
        header[11]=(uint8_t)evidence.disc;header[12]=(uint8_t)evidence.total;
        memcpy(fields,evidence.product,11);memcpy(fields+11,evidence.version,7);memcpy(fields+18,evidence.title,129);memcpy(fields+147,evidence.region,9);
        if(log)log("Disc grouping: %.72s: IP disc %u/%u product %s version %s region %s title %.72s",
            entry.name,evidence.disc,evidence.total,evidence.product,evidence.version,evidence.region,evidence.title);
        for(;*members<i;members++) {
            unsigned j=*members;
            struct kui_games_group_evidence previous;if(!record_evidence(lib,j,&previous)) {ok=false;break;}
            if(!previous.disc || !kui_games_group_evidence_equal(&previous,&evidence)) {
                if(log)log("Disc grouping: %.72s: incomplete or differing release metadata; separate release bucket",families[i].name);
            } else if(previous.disc==evidence.disc && log)
                log("Disc grouping: %.72s: duplicate IP disc %u; kept separate",families[i].name,evidence.disc);
        }
    }
    free(families);free(lib->offsets);lib->offsets=NULL;return ok;
}
/* Keep empty rip remnants out of the saved launcher after a successful
 * enumeration. They remain reachable in the raw file browser. */
static bool folder_member(void *ctx,const char *name,bool directory) {
    (void)name;(void)directory;*(bool *)ctx=true;return true;
}
static bool folder_has_members(const char *root,bool *present,kui_log_fn log,kui_cancel_fn cancel) {
    *present=false;
    if(kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK)return false;
    bool ok=kui_games_visit_images(root,folder_member,present,cancel);
    return kui_games_storage_done(ok || stopped(cancel)) && ok;
}
static bool build_catalogue(struct library *out,const char *root,const uint8_t identity[32],uint64_t epoch,kui_log_fn log,kui_cancel_fn cancel,bool check_numbered) {
    memset(out,0,sizeof(*out));out->version=4;strcpy(out->root,root);memcpy(out->identity,identity,32);out->epoch=epoch;
    out->bytes=LIBRARY_HEADER+strlen(root);out->wire=calloc(1,out->bytes);if(!out->wire)return false;
    memcpy(out->wire+LIBRARY_HEADER,root,strlen(root));
    /* Listing can descend through image discovery and filesystem callbacks.
     * Keep this large page off the bounded storage-worker stack. */
    struct kui_games_page *page=malloc(sizeof(*page));if(!page)return false;
    bool ok=true;
    /* An automatic scan writes nothing before it publishes, so the lookup
     * memo lasts from page to page, but the scanned folder and KUI/covers do
     * not both fit in it. Resolve every folder first: the pass below then
     * finds each page resolved and only reads its titles. A failure or a stop
     * here ends the scan as the same page would below. A crowded folder, and
     * a listing that was not kept, are left to the pass below. An explicit
     * scan saves a breadcrumb for every page, which ends the memo, and keeps
     * the single pass that those breadcrumbs describe. */
    for(unsigned offset=0;ok && !scan_trace.active;offset+=KUI_GAMES_ROWS) {
        if(stopped(cancel) || !kui_games_list_rows(root,offset,KUI_GAMES_VIEW_SAVED,page,log,cancel) ||
           (page->has_more && !page->count))ok=false;
        else if(!page->has_more || page->total>LIBRARY_ROWS || !kui_games_cache_listed(root))break;
    }
    for(unsigned offset=0;ok;offset+=KUI_GAMES_ROWS) {
        scan_checkpoint("before-list-page",NULL,out->count,out->count,offset,false);
        if(stopped(cancel) || !kui_games_list_rows(root,offset,KUI_GAMES_VIEW_SAVED,page,log,cancel) ||
           (page->has_more && !page->count)) {ok=false;break;}
        if(page->total>LIBRARY_ROWS) {
            folder_crowded=true;ok=false;
            if(log)log("Games library: %s holds %u items; the limit is %u per folder",root,page->total,LIBRARY_ROWS);
            break;
        }
        (void)kui_games_prefetch_titles(page,log,cancel);
        if(stopped(cancel) || !kui_games_list_rows(root,offset,KUI_GAMES_VIEW_SAVED,page,log,cancel)) {ok=false;break;}
        for(unsigned i=0;i<page->count;i++) {
            if(page->entries[i].directory && !page->entries[i].disabled) {
                bool present;
                if(!folder_has_members(page->entries[i].path,&present,log,cancel)) {ok=false;break;}
                if(!present)continue;
            }
            (void)kui_games_cached_region(&page->entries[i],page->entries[i].region);
            if(out->count==LIBRARY_ROWS || !append_record(out,&page->entries[i])) {ok=false;break;}
        }
        if(!ok || !page->has_more)break;
    }
    free(page);
    return ok && !stopped(cancel) && kui_games_cache_complete(root) && build_group_evidence(out,log,cancel,check_numbered);
}
static bool prepare_catalogue(struct library *draft,uint64_t sequence,unsigned slot) {
    uint8_t *p=draft->wire;memcpy(p,"KUIGLIB4",8);put32(p+8,4);put32(p+12,(uint32_t)draft->bytes);
    put64(p+16,sequence);put64(p+24,draft->epoch);memcpy(p+32,draft->identity,32);
    put16(p+64,(unsigned)strlen(draft->root));put16(p+66,draft->count);
    put32(p+68,kui_crc32(0,p+LIBRARY_HEADER,draft->bytes-LIBRARY_HEADER));put32(p+72,kui_crc32(0,p,72));
    if(!library_validate(draft,draft->root,draft->identity,draft->epoch))return false;
    scan_phase("before-group-sort");
    if(!library_groups(draft))return false;
    draft->sequence=sequence;draft->slot=slot;return true;
}
static bool publish_catalogue(struct library *draft,kui_cancel_fn cancel) {
    scan_phase("before-publish");
    if(!mkdirs())return false;
    char path[96];library_path(path,draft->root,draft->slot);
    uint8_t header[LIBRARY_HEADER];memcpy(header,draft->wire,sizeof(header));
    memcpy(draft->wire,"KUIGTMP2",8);put32(draft->wire+72,kui_crc32(0,draft->wire,72));
    bool ok=write_checked(path,draft->wire,draft->bytes,cancel);
    memcpy(draft->wire,header,sizeof(header));
    if(!ok || stopped(cancel))return false;
    /* Commit only after the whole pending file was synced and read back.
     * This tiny final header transaction is not cancellable: a stop arriving
     * here observes a complete committed generation and success. */
    scan_phase("before-publish-commit");
    FIL file;if(f_open(&file,path,FA_WRITE)!=FR_OK)return false;UINT done=0;
    ok=f_write(&file,header,sizeof(header),&done)==FR_OK && done==sizeof(header);
    if(f_sync(&file)!=FR_OK)ok=false;
    if(f_close(&file)!=FR_OK)ok=false;
    if(!ok)return false;
    scan_phase("commit-readback");
    if(f_open(&file,path,FA_READ)!=FR_OK)return false;
    uint8_t check[LIBRARY_HEADER];done=0;ok=f_size(&file)==draft->bytes &&
        f_read(&file,check,sizeof(check),&done)==FR_OK && done==sizeof(check) && !memcmp(header,check,sizeof(header));
    if(f_close(&file)!=FR_OK)ok=false;
    return ok;
}
static bool scan_mounted(const char *root,const uint8_t missing_identity[32],const uint8_t volume[32],uint64_t epoch,kui_log_fn log,kui_cancel_fn cancel) {
    forget_recent_folders(); /* discovery and publication need the heap and can supersede descendants */
    struct library previous={0},draft={0};uint8_t identity[32];
    if(missing_identity)memcpy(identity,missing_identity,32);
    else if(!catalogue_identity(root,volume,epoch,identity,cancel))return false;
    scan_phase("before-load-catalogue");
    if(saved.wire && !strcmp(saved.root,root) && !memcmp(saved.identity,identity,32) && saved.epoch==epoch) {
        /* Retain the complete RAM generation until the replacement is saved. */
        previous.sequence=saved.sequence;previous.slot=saved.slot;
    } else if(!missing_identity) {
        enum load_result loaded=library_load(&previous,root,identity,epoch,cancel);
        if(loaded==LOAD_ERROR)return false;
    }
    /* Explicit scans discover host edits, even in a warm session.
     * Saved cover records remain on card; only stale RAM labels are dropped. */
    kui_games_cache_clear();kui_games_covers_cache_clear();
    scan_phase("before-build-catalogue");
    bool built=previous.sequence!=UINT64_MAX && build_catalogue(&draft,root,identity,epoch,log,cancel,missing_identity==NULL);
    uint8_t current_volume[32],current_identity[32];uint64_t current_epoch=0;unsigned current_slot=0;
    bool unchanged=built && kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK &&
        kui_games_storage_identity(current_volume) && !memcmp(volume,current_volume,32) &&
        epoch_load(current_volume,&current_epoch,&current_slot,NULL) && current_epoch==epoch &&
        catalogue_identity(root,current_volume,epoch,current_identity,cancel) && !memcmp(identity,current_identity,32);
    if(unchanged)scan_checkpoint("before-prepare",NULL,draft.count,draft.count,scan_trace.offset,false);
    bool prepared=unchanged && prepare_catalogue(&draft,previous.sequence+1,previous.sequence?previous.slot^1u:0u);
    bool persisted=prepared && publish_catalogue(&draft,cancel);
    bool ok=persisted || (missing_identity && prepared && !stopped(cancel));
    if(!persisted && prepared) (void)kui_games_storage_release();
    library_free(&previous);
    if(ok) {
        draft.mount_serial=persisted?kui_games_storage_session():0;
        /* First entry into a child publishes that child only. A parent from
         * this live mount remains valid and Back can select it immediately. */
        size_t parent_len=strlen(saved.root);
        bool parent=missing_identity && saved.epoch==epoch && parent_len &&
            ((!strcmp(saved.root,"/") && root[1]) ||
             (!strncmp(saved.root,root,parent_len) && root[parent_len]=='/'));
        if(!parent)library_free(&saved);
        select_folder(&draft);
        if(log)log("Games library: %s %u entries (%lu bytes)",persisted?"saved":"using RAM only; could not save",saved.count,(unsigned long)saved.bytes);
    }
    library_free(&draft);return ok;
}
bool kui_games_library_scan(const char *root,bool rebuild,kui_log_fn log,kui_cancel_fn cancel) {
    char normalized[KUI_DEST_ROOT_CAP];
    if(!root || !kui_destination_normalize(normalized,root) || strcmp(root,normalized) || stopped(cancel))return false;
    (void)ensure_edits(log);
    forget_activity();saved.filtered_ready=false;saved.query_ready=false;
    /* Explicit scans must discard old FAT/directory windows after host edits. */
    if(kui_games_storage_refresh(log)!=KUI_GAMES_STORAGE_OK)return false;
    uint8_t identity[32];uint64_t epoch=0;unsigned slot=0;bool corrupt=false;
    bool ok=kui_games_storage_identity(identity);
    if(ok && !epoch_load(identity,&epoch,&slot,&corrupt)) {
        ok=corrupt && rebuild && epoch_recover(cancel);epoch=0;slot=1;
    }
    if(ok && distrust_disk) {
        ok=!stopped(cancel) && epoch_advance(identity,epoch,slot);
        if(ok)++epoch;
    }
    if(ok) {
        memset(&scan_trace,0,sizeof(scan_trace));scan_trace.active=true;scan_trace.log=log;
        strcpy(scan_trace.root,normalized);scan_phase("begin");
        ok=scan_mounted(root,NULL,identity,epoch,log,cancel);
    }
    if(ok)distrust_disk=false;
    scan_checkpoint(ok?"complete":stopped(cancel)?"cancelled":"failed",NULL,scan_trace.index,scan_trace.count,scan_trace.offset,true);
    scan_trace.active=false;
    if(!kui_games_storage_done(ok || stopped(cancel)))ok=false;
    if(!ok && log)log("Games library: %s; previous complete catalogue retained",stopped(cancel)?"scan stopped":"scan failed");
    return ok;
}
bool kui_games_library_refresh(const char *root,kui_log_fn log,kui_cancel_fn cancel) {
    char normalized[KUI_DEST_ROOT_CAP];
    if(!root || !kui_destination_normalize(normalized,root) || strcmp(root,normalized))return false;
    /* Refresh the parent first. Publishing it last would invalidate the
     * saved child immediately. Browsing elsewhere on SD is independent. */
    if(!strncmp(root,KUI_GAMES_SCAN_ROOT "/",sizeof(KUI_GAMES_SCAN_ROOT)) &&
       !kui_games_library_scan(KUI_GAMES_SCAN_ROOT,true,log,cancel))return false;
    return kui_games_library_scan(root,true,log,cancel);
}
static bool use_live_catalogue(const char *root,const uint8_t identity[32],const char *reason,kui_log_fn log,kui_cancel_fn cancel) {
    forget_recent_folders();
    struct library live={0};kui_games_cache_clear();kui_games_covers_cache_clear();
    bool ok=build_catalogue(&live,root,identity,0,log,cancel,false) && prepare_catalogue(&live,1,0);
    if(ok) {
        library_free(&saved);saved=live;memset(&live,0,sizeof(live));kui_games_cache_clear();
        if(log)log("Games library: using fresh RAM list; %s",reason);
    }
    library_free(&live);return ok;
}
static bool load_folder(const char *root,kui_log_fn log,kui_cancel_fn cancel,bool discover) {
    if(stopped(cancel))return false;
    (void)ensure_edits(log);
    if(saved.wire && !strcmp(saved.root,root))return !stopped(cancel);
    char normalized[KUI_DEST_ROOT_CAP];
    if(!kui_destination_normalize(normalized,root) || strcmp(normalized,root))return false;
    if(kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK)return false;
    uint64_t mount=kui_games_storage_session();
    struct library loaded={0};
    for(unsigned i=0;i<2;i++) {
        struct library *folder=&recent_folders[i];
        if(!folder->wire)continue;
        if(!mount || folder->mount_serial!=mount) {library_free(folder);continue;}
        if(!strcmp(folder->root,root)) {
            loaded=*folder;memset(folder,0,sizeof(*folder));select_folder(&loaded);
            return kui_games_storage_done(true) && !stopped(cancel);
        }
    }
    uint8_t identity[32];uint64_t epoch=0;unsigned slot=0;bool corrupt=false;
    bool identity_ok=kui_games_storage_identity(identity);
    if(identity_ok && distrust_disk && !discover)identity_ok=false;
    if(identity_ok && distrust_disk) {
        bool ok=use_live_catalogue(root,identity,"saved catalogue invalidation could not be confirmed",log,cancel);
        if(!kui_games_storage_done(ok || stopped(cancel)))ok=false;
        return ok && !stopped(cancel);
    }
    /* Fuse repeated directory/FAT sectors from the generation, ancestors
     * and index slot lookups. Stop before discovery, repair or any write. */
    kui_games_storage_lookup_begin();
    bool ok=identity_ok && epoch_load(identity,&epoch,&slot,&corrupt);
    if(discover && identity_ok && !ok && corrupt && !stopped(cancel)) {
        kui_games_storage_lookup_end();
        ok=use_live_catalogue(root,identity,"rebuild repairs damaged saved catalogue",log,cancel);
        if(!kui_games_storage_done(ok || stopped(cancel)))ok=false;
        return ok && !stopped(cancel);
    }
    uint8_t index_identity[32];
    if(ok)ok=catalogue_identity(root,identity,epoch,index_identity,cancel);
    enum load_result result=ok?library_load(&loaded,root,index_identity,epoch,cancel):LOAD_ERROR;
    if(result==LOAD_ERROR && loaded.resource_error && !stopped(cancel)) {
        /* Retained navigation data is optional. Retry only allocation
         * failure, leaving real storage errors on their original path. */
        forget_recent_folders();kui_games_storage_lookup_discard();library_free(&loaded);
        result=library_load(&loaded,root,index_identity,epoch,cancel);
    }
    kui_games_storage_lookup_end();
    if(result==LOAD_OK) {loaded.mount_serial=mount;select_folder(&loaded);}
    else if(discover && result==LOAD_MISSING && !stopped(cancel)) {
        kui_games_storage_lookup_discard();
        ok=scan_mounted(root,index_identity,identity,epoch,log,cancel);
    }
    else ok=false;
    library_free(&loaded);
    if(!kui_games_storage_done(ok || stopped(cancel)))ok=false;
    return ok && !stopped(cancel);
}
static bool ensure_library(const char *root,kui_log_fn log,kui_cancel_fn cancel) {
    return load_folder(root,log,cancel,true);
}
static unsigned active_group(const struct library *lib,unsigned index) {
    unsigned group=lib->members[index].group;
    return group && lib->groups[group-1].valid?group:0;
}
static bool ensure_activity(kui_log_fn log) {
    if(activity_attempted)return activity_ready;
    activity_attempted=true;
    struct kui_games_activity *table=calloc(1,sizeof(*table));
    bool ok=table && kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK && kui_games_activity_load(table,log);
    if(!kui_games_storage_done(ok))ok=false;
    if(!ok) {
        free(table);table=NULL;
        if(log)log("Games library: favorites and recent history are unavailable until the Games data is loaded again");
    }
    keep_activity(table);activity_ready=ok;
    return ok;
}
static void merge_activity(struct kui_games_activity_entry *out,const struct kui_games_activity_entry *entry,bool favorite) {
    if(!entry)return;
    if(favorite)out->favorite=out->favorite || entry->favorite;
    if(entry->played>out->played)out->played=entry->played;
}
static void member_activity(const struct kui_games_activity *table,const struct kui_games_entry *entry,
    struct kui_games_activity_entry *out,bool favorite) {
    const char *paths[]={entry->path,entry->variant_2048_path};
    for(unsigned i=0;i<2;i++)if(paths[i][0]) {
        merge_activity(out,kui_games_activity_find(table,paths[i],""),favorite);
        const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,paths[i],""):NULL;
        if(edit)merge_activity(out,kui_games_activity_find(table,edit->anchor,""),favorite);
    }
}
static bool group_activity(const struct kui_games_activity *table,unsigned group,struct kui_games_activity_entry *out) {
    const struct library_group *g=&saved.groups[group-1u];
    if(!kui_games_activity_key(out,saved.root,g->key))return false;
    const struct kui_games_activity_entry *explicit=kui_games_activity_find(table,out->path,out->group);
    if(explicit)*out=*explicit;
    if(g->metadata)for(unsigned i=0;i<g->count;i++) {
        struct kui_games_entry member;
        if(!decode_record(&saved,saved.group_display[g->first+i],&member))return false;
        member_activity(table,&member,out,explicit==NULL);
    }
    return explicit || out->favorite || out->played;
}
static bool row_activity(unsigned index,struct kui_games_activity_entry *out) {
    if(!activity)return false;
    unsigned g=active_group(&saved,index);
    if(g)return group_activity(activity,g,out);
    struct kui_games_entry entry;
    if(!decode_record(&saved,index,&entry) || entry.directory || entry.disabled)return false;
    const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,entry.path,""):NULL;
    const struct kui_games_activity_entry *a=kui_games_activity_find(activity,edit?edit->anchor:entry.path,"");
    if(!a && entry.variant_2048_path[0])a=kui_games_activity_find(activity,entry.variant_2048_path,"");
    if(a)*out=*a;
    return a!=NULL;
}
static bool clear_favorite(struct kui_games_activity *table,const char *path) {
    const struct kui_games_activity_entry *old=kui_games_activity_find(table,path,"");
    return !old || !old->favorite || kui_games_activity_favorite(table,path,"",false);
}
static void activity_lists(void) {
    if(saved.filtered_ready)return;
    /* Resolving activity can decode every disc in a group. Keep each time
     * with its row while sorting, retaining display order for equal times. */
    uint64_t played[KUI_GAMES_ACTIVITY_CAP];
    uint32_t *recent=saved.filtered[1];
    saved.filtered_count[0]=saved.filtered_count[1]=0;
    for(unsigned at=0;at<saved.display_count;at++) {
        unsigned index=saved.display[at];
        struct kui_games_activity_entry a;
        if(!row_activity(index,&a))continue;
        if(a.favorite && saved.filtered_count[0]<KUI_GAMES_ACTIVITY_CAP)
            saved.filtered[0][saved.filtered_count[0]++]=index;
        if(!a.played || saved.filtered_count[1]==KUI_GAMES_ACTIVITY_CAP)continue;
        unsigned position=saved.filtered_count[1]++;
        while(position && played[position-1u]<a.played) {
            played[position]=played[position-1u];
            recent[position]=recent[position-1u];
            --position;
        }
        played[position]=a.played;
        recent[position]=index;
    }
    saved.filtered_ready=true;
}
static bool query_same(const struct kui_games_query *a,const struct kui_games_query *b) {
    return a->activity==b->activity && a->region==b->region && a->disc==b->disc && !strcmp(a->text,b->text);
}
static bool query_member(unsigned index,unsigned group,const struct kui_games_query *query,char *letter) {
    struct kui_games_entry entry;if(!decode_record(&saved,index,&entry))return false;
    if(entry.directory && (query->region!=KUI_GAMES_REGION_ANY || query->disc))return false;
    unsigned disc=entry.disc?entry.disc:saved.members[index].disc;
    if(!kui_games_query_matches(query,entry.title,entry.name,entry.region,disc) &&
       !(group && kui_games_query_matches(query,group_title(&saved,group),entry.name,entry.region,disc)))return false;
    *letter=kui_games_query_letter(group?group_title(&saved,group):entry.title,entry.name);
    return true;
}
static bool build_query(const char *group,unsigned requested_group,const struct kui_games_query *query,kui_cancel_fn cancel) {
    if(saved.query_ready && query_same(&saved.query,query) && !strcmp(saved.query_group,group?group:""))return true;
    if(!saved.query_display) {saved.query_display=malloc((saved.count?saved.count:1u)*sizeof(*saved.query_display));if(!saved.query_display)return false;}
    saved.query_ready=false;saved.query_count=0;
    if(!requested_group && query->activity!=KUI_GAMES_FILTER_ALL)activity_lists();
    unsigned count=requested_group?saved.groups[requested_group-1u].count:
        query->activity==KUI_GAMES_FILTER_ALL?saved.display_count:saved.filtered_count[query->activity-1u];
    for(unsigned at=0;at<count;at++) {
        if(stopped(cancel))return false;
        unsigned index=requested_group?saved.group_display[saved.groups[requested_group-1u].first+at]:
            query->activity==KUI_GAMES_FILTER_ALL?saved.display[at]:saved.filtered[query->activity-1u][at];
        unsigned g=active_group(&saved,index);bool match=false;
        char letter=0;
        if(g && !requested_group) {
            for(unsigned m=0;m<saved.groups[g-1u].count && !match;m++)
                match=query_member(saved.group_display[saved.groups[g-1u].first+m],g,query,&letter);
        } else match=query_member(index,g,query,&letter);
        if(match) {
            if(requested_group)letter='D'; /* Members display "Disc N". */
            bool start=!saved.query_count || saved.query_display[saved.query_count-1u].letter!=letter;
            saved.query_display[saved.query_count++]=(struct query_row){(uint16_t)index,letter,start};
        }
    }
    saved.query=*query;snprintf(saved.query_group,sizeof(saved.query_group),"%s",group?group:"");saved.query_ready=true;return true;
}
static unsigned group_number(const char *group) {
    if(group && group[0])for(unsigned i=0;i<saved.group_count;i++)
        if(saved.groups[i].valid && !strcmp(saved.groups[i].key,group))return i+1u;
    return 0;
}
/* Only admitted, length-checked records reach the sorted per-group array.
 * Read one in-memory field without decoding the whole row or opening a file. */
static void group_record_field(const struct library *lib,unsigned index,unsigned field,char *out) {
    if(field>=record_fields(lib)) {out[0]=0;return;}
    const uint8_t *record=lib->wire+lib->offsets[index];
    const uint8_t *value=record+record_header(lib);
    for(unsigned i=0;i<field;i++) value+=get16(record+2u*i);
    unsigned bytes=get16(record+2u*field);
    memcpy(out,value,bytes);out[bytes]=0;
}
static const char *serial_release(const struct kui_games_group_evidence *e) {
    /* An empty title rules out the provider's title-only fallback. */
    struct kui_games_disc_identity id={0};
    strcpy(id.product,e->product);strcpy(id.region,e->region);
    return kui_internet_cover_name(&id);
}
static bool same_media_release(const struct kui_games_group_evidence *a,const struct kui_games_group_evidence *b) {
    if(kui_games_group_evidence_equal(a,b)) return true;
    if(a->total!=b->total || strcmp(a->region,b->region) || strcmp(a->version,b->version)) return false;
    if(strcmp(a->title,b->title)) {
        char first[KUI_DEST_NAME_CAP],second[KUI_DEST_NAME_CAP];
        unsigned adisc=0,bdisc=0;
        const char *aname=kui_games_group_parse(a->title,first,&adisc)?first:a->title;
        const char *bname=kui_games_group_parse(b->title,second,&bdisc)?second:b->title;
        if((adisc && adisc!=a->disc) || (bdisc && bdisc!=b->disc) || !group_family_equal(aname,bname)) return false;
    }
    const char *release=serial_release(a);
    return release && release==serial_release(b);
}
static bool group_media_key(const struct library *lib,const struct library_group *group,char key[33]) {
    unsigned first=lib->group_display[group->first];
    if(lib->members[first].disc!=1) return false;
    unsigned last=lib->group_display[group->first+group->count-1u];
    struct kui_games_group_evidence release={0};
    /* Filename grouping can predate IP evidence. Keep that group browsable
     * even when positive disc, region or release evidence forbids sharing. */
    for(unsigned i=0;i<group->count;i++) {
        unsigned index=lib->group_display[group->first+i];
        struct kui_games_group_evidence e;
        if(!record_evidence(lib,index,&e) || e.disc!=lib->members[index].disc || !e.disc ||
           e.total<lib->members[last].disc || (release.disc && !same_media_release(&release,&e))) return false;
        char tag[9];
        group_record_field(lib,index,4,tag);
        if(tag[0] && strcmp(tag,e.region)) return false;
        release=e;
    }
    char path[KUI_GAMES_FILE_CAP];
    group_record_field(lib,first,1,path);
    return kui_games_media_key(path,key);
}
static const char *media_key_for_group(struct library *lib,const struct library_group *group) {
    if(!lib->media_keys) lib->media_keys=calloc(lib->media_groups,sizeof(*lib->media_keys));
    if(!lib->media_keys) return "";
    char *key=lib->media_keys[group->media_slot];
    /* '-' is outside the hexadecimal filename alphabet; remember refusals. */
    if(!key[0] && !group_media_key(lib,group,key)) key[0]='-';
    return key[0]=='-' ? "" : key;
}
bool kui_games_library_retry_entry(const char *path,struct kui_games_entry *entry,
        kui_log_fn log,kui_cancel_fn cancel) {
    if(!path || !entry || !safe_path(KUI_GAMES_SCAN_ROOT,path,false))return false;
    char parent[KUI_DEST_ROOT_CAP]={0},outer[KUI_DEST_ROOT_CAP];
    memcpy(parent,path,(size_t)(strrchr(path,'/')-path));
    /* Single-image folders appear in the containing list. Loose images
     * appear directly in the parent. Never admit a name-only match. */
    for(unsigned pass=0;pass<2 && !stopped(cancel);pass++) {
        const char *root=parent;
        if(!pass) {
            if(!strcmp(parent,KUI_GAMES_SCAN_ROOT) || !kui_destination_parent(outer,parent))continue;
            root=outer;
        }
        if(!load_folder(root,log,cancel,false))continue;
        for(unsigned i=0;i<saved.count;i++) {
            if(stopped(cancel) || !decode_record(&saved,i,entry))return false;
            if(entry->directory || entry->disabled || strcmp(entry->path,path))continue;
            unsigned g=active_group(&saved,i);
            if(g) {
                const struct library_group *group=&saved.groups[g-1];
                strcpy(entry->media_disc1_key,media_key_for_group(&saved,group));
                entry->disc=saved.members[i].disc;
                const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,root,group->key):NULL;
                if(edit && !entry->cover_path[0])strcpy(entry->cover_path,edit->edit.cover_path);
            }
            return true;
        }
    }
    return false;
}
bool kui_games_library_media_member(const struct kui_games_entry *entry,unsigned member,char path[KUI_GAMES_FILE_CAP]) {
    if(!entry || !path || !entry->media_disc1_key[0] || entry->disabled || entry->directory ||
       !memchr(entry->path,0,sizeof(entry->path))) return false;
    struct library *folders[]={&saved,&recent_folders[0],&recent_folders[1]};
    for(unsigned f=0;f<sizeof(folders)/sizeof(*folders);f++) {
        struct library *lib=folders[f];
        if(!lib->media_keys) continue;
        for(unsigned i=0;i<lib->group_count;i++) {
            const struct library_group *group=&lib->groups[i];
            if(!group->valid || member>=group->count) continue;
            const char *key=lib->media_keys[group->media_slot];
            if(!key[0] || key[0]=='-' || memcmp(key,entry->media_disc1_key,33)) continue;
            for(unsigned j=0;j<group->count;j++) {
                unsigned index=lib->group_display[group->first+j];
                char selector[KUI_GAMES_FILE_CAP];
                group_record_field(lib,index,1,selector);
                if(strcmp(entry->path,selector)) continue;
                group_record_field(lib,lib->group_display[group->first+member],1,path);
                return true;
            }
        }
    }
    return false;
}
bool kui_games_library_media_disc1(const struct kui_games_entry *entry,char path[KUI_GAMES_FILE_CAP]) {
    return kui_games_library_media_member(entry,0,path);
}
static bool fill_page_query(const char *group,unsigned offset,const struct kui_games_query *query,struct kui_games_page *out,kui_cancel_fn cancel) {
    unsigned requested_group=group_number(group);
    if(group && group[0]) {
        if(!requested_group) {snprintf(out->message,sizeof(out->message),"Disc group changed; return to Games and scan again.");return false;}
        strcpy(out->group,group);snprintf(out->group_name,sizeof(out->group_name),"%.*s",
            (int)sizeof(out->group_name)-1,group_title(&saved,requested_group));
    }
    unsigned filter=query->activity;
    if(filter>=KUI_GAMES_FILTER_COUNT)return false;
    out->filter=filter;out->query=*query;
    if(!build_query(group,requested_group,query,cancel))return false;
    unsigned total=saved.query_count;
    /* Group members are sorted once when the catalogue is admitted. */
    for(unsigned at=offset;at<total && at-offset<KUI_GAMES_ROWS;at++) {
        if(stopped(cancel))return false;
        unsigned index=saved.query_display[at].index;
        unsigned g=active_group(&saved,index);
        struct kui_games_entry *entry=&out->entries[out->count++];if(!decode_record(&saved,index,entry))return false;
        struct kui_games_activity_entry a;entry->favorite=row_activity(index,&a) && a.favorite;
        if(g) strcpy(entry->media_disc1_key,media_key_for_group(&saved,&saved.groups[g-1u]));
        if(requested_group) {
            entry->disc=saved.members[index].disc;
            snprintf(entry->title,sizeof(entry->title),"Disc %u",entry->disc);
        } else if(g) {
            strcpy(entry->group,saved.groups[g-1].key);
            strcpy(entry->title,group_title(&saved,g));entry->variant_2048_path[0]=0;entry->disc=saved.groups[g-1].count;
            const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,saved.root,entry->group):NULL;
            if(edit) {entry->custom_title=edit->edit.alias[0]!=0;strcpy(entry->cover_path,edit->edit.cover_path);}
        }
        if(!requested_group && saved.members[index].duplicate) {
            const char *label=entry->title[0]?entry->title:entry->name;
            entry->display_region=row_region(entry);
            entry->region_in_title=release_tags(label,strlen(label))!=0;
        }
    }
    out->total=total;out->has_more=offset<total && total-offset>out->count;
    snprintf(out->message,sizeof(out->message),"%s",requested_group?"Choose a disc.":
        !total && filter==KUI_GAMES_FILTER_FAVORITES?"No favorites here. START opens library options.":
        !total && filter==KUI_GAMES_FILTER_RECENT?"No recent launches here yet.":
        filter==KUI_GAMES_FILTER_RECENT?"Recent prepared launches, newest first.":"Select a game. START opens library options.");return true;
}
bool kui_games_library_rows(const char *root,const char *group,unsigned offset,unsigned view,
    struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel) {
    return kui_games_library_rows_filter(root,group,offset,view,KUI_GAMES_FILTER_ALL,out,log,cancel);
}
bool kui_games_library_rows_filter(const char *root,const char *group,unsigned offset,unsigned view,unsigned filter,
    struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel) {
    struct kui_games_query query;kui_games_query_default(&query);query.activity=filter;
    return kui_games_library_rows_query(root,group,offset,view,&query,out,log,cancel);
}
bool kui_games_library_rows_query(const char *root,const char *group,unsigned offset,unsigned view,const struct kui_games_query *query,
    struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel) {
    if(!out)return false;
    memset(out,0,sizeof(*out));
    if(!kui_games_query_valid(query))return false;
    unsigned filter=query->activity;out->filter=filter;out->query=*query;
    if(!root || !kui_destination_normalize(out->root,root) || strcmp(root,out->root) || offset>LIBRARY_ROWS ||
       (group && strlen(group)>32) || filter>=KUI_GAMES_FILTER_COUNT)return false;
    if(group)strcpy(out->group,group);
    if(stopped(cancel)) {snprintf(out->message,sizeof(out->message),"Games library stopped.");return false;}
    folder_crowded=false;
    if(!ensure_library(root,log,cancel)) {
        /* The first request scans the folder, and that scan can be stopped.
         * The folder comes last, so a long path cannot push out the advice. */
        if(!stopped(cancel) && folder_crowded)snprintf(out->message,sizeof(out->message),
            "More than %u items. Move some into subfolders of %.70s.",LIBRARY_ROWS,root);
        else snprintf(out->message,sizeof(out->message),"%s",stopped(cancel)?
            "Games library stopped.":"Cannot load Games library; scan or check storage.");
        return false;
    }
    if(!ensure_activity(log) && filter!=KUI_GAMES_FILTER_ALL) {snprintf(out->message,sizeof(out->message),"Favorites/recent history unavailable. Use Game library for all games.");return false;}
    out->view=kui_games_library_view(view,log,cancel);out->artwork=true;
    return out->view<KUI_GAMES_VIEW_COUNT && fill_page_query(group,offset,query,out,cancel);
}
bool kui_games_library_find(const char *root,const char *group,const char *name,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    return kui_games_library_find_filter(root,group,name,KUI_GAMES_FILTER_ALL,offset,log,cancel);
}
bool kui_games_library_find_filter(const char *root,const char *group,const char *name,unsigned filter,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    struct kui_games_query query;kui_games_query_default(&query);query.activity=filter;
    return kui_games_library_find_query(root,group,name,&query,offset,log,cancel);
}
/* Admission checked every record and offset. The first length-prefixed
 * field is the physical name; display edits change only title and artwork. */
static bool record_name_matches(unsigned index,const char *name,size_t length) {
    const uint8_t *record=saved.wire+saved.offsets[index];
    if(get16(record)!=length)return false;
    const uint8_t *field=record+record_header(&saved);
    for(size_t i=0;i<length;i++)
        if(folded_byte(field[i])!=folded_byte((unsigned char)name[i]))return false;
    return true;
}
static bool prepare_query(const char *root,const char *group,const struct kui_games_query *query,kui_log_fn log,kui_cancel_fn cancel) {
    char normalized[KUI_DEST_ROOT_CAP];
    if(!kui_games_query_valid(query) || stopped(cancel) || !root ||
       !kui_destination_normalize(normalized,root) || strcmp(root,normalized) ||
       (group && strlen(group)>32) || !ensure_library(root,log,cancel))return false;
    if(!ensure_activity(log) && query->activity!=KUI_GAMES_FILTER_ALL)return false;
    unsigned requested_group=group_number(group);
    return (!group || !group[0] || requested_group) && build_query(group,requested_group,query,cancel);
}
bool kui_games_library_find_query(const char *root,const char *group,const char *name,const struct kui_games_query *query,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    if(!name || !offset || !kui_destination_name_valid(name) || !prepare_query(root,group,query,log,cancel))return false;
    size_t length=strlen(name);
    for(unsigned at=0;at<saved.query_count;at++) {
        if(stopped(cancel))return false;
        unsigned index=saved.query_display[at].index;
        if(record_name_matches(index,name,length)) {*offset=at;return true;}
        unsigned g=saved.query_group[0]?0:active_group(&saved,index);
        if(g) {
            const struct library_group *set=&saved.groups[g-1u];
            for(unsigned i=0;i<set->count;i++) {
                if(stopped(cancel))return false;
                unsigned member=saved.group_display[set->first+i];
                if(member!=index && record_name_matches(member,name,length)) {*offset=at;return true;}
            }
        }
    }
    return false;
}
bool kui_games_library_jump_query(const char *root,const char *group,char letter,const struct kui_games_query *query,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    if(!offset || (letter!='#' && !(letter>='A' && letter<='Z')) || !prepare_query(root,group,query,log,cancel))return false;
    for(unsigned at=0;at<saved.query_count;at++) {
        if(!(at%64u) && stopped(cancel))return false;
        if(saved.query_display[at].letter==letter) {*offset=at;return true;}
    }
    return false;
}
/* R advances to the next run. L finds the start of this run, or of the
 * previous run if already at its start. Neither direction wraps. */
bool kui_games_library_step_query(const char *root,const char *group,const struct kui_games_query *query,
        unsigned from,bool forward,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    if(!offset || !prepare_query(root,group,query,log,cancel) || from>=saved.query_count)return false;
    unsigned at=from;
    while(forward?at+1u<saved.query_count:at>0u) {
        if(!(at%64u) && stopped(cancel))return false;
        if(forward)++at;else --at;
        if(saved.query_display[at].start) {*offset=at;return true;}
    }
    return false;
}
static bool editor_key(const char *root,const char *group,const char *path,struct kui_games_activity_entry *key,kui_log_fn log) {
    if(!root || !group || !path || !ensure_library(root,log,NULL))return false;
    if(group[0]) {
        for(unsigned i=0;i<saved.group_count;i++)if(saved.groups[i].valid && !strcmp(saved.groups[i].key,group))return kui_games_activity_key(key,root,group);
        return false;
    }
    for(unsigned i=0;i<saved.count;i++) {
        struct kui_games_entry entry;if(!decode_record(&saved,i,&entry))return false;
        if(!entry.directory && !entry.disabled && (fold_equal(entry.path,path) ||
           (entry.variant_2048_path[0] && fold_equal(entry.variant_2048_path,path))))return kui_games_activity_key(key,entry.path,"");
    }
    return false;
}
bool kui_games_library_get_edit(const char *root,const char *group,const char *path,struct kui_games_library_edit *out,kui_log_fn log) {
    struct kui_games_activity_entry key;
    if(!out || !editor_key(root,group,path,&key,log) || !ensure_edits(log))return false;
    const struct kui_games_metadata_entry *e=kui_games_metadata_find(edits,key.path,key.group);
    *out=e?e->edit:(struct kui_games_library_edit){0};return true;
}
static void edits_changed(void) {
    forget_recent_folders();
    saved.filtered_ready=false;saved.query_ready=false;
    if(saved.display)display_sort(&saved);
    kui_games_covers_content_clear();
}
static bool checked_cover(const char *path,kui_cancel_fn cancel) {
    if(!path[0])return true;
    char file_path[KUI_GAMES_FILE_CAP+3u];snprintf(file_path,sizeof(file_path),"0:%s",path);FIL file;
    if(stopped(cancel) || f_open(&file,file_path,FA_READ)!=FR_OK)return false;
    size_t bytes=(size_t)f_size(&file);uint8_t *data=bytes && bytes<=KUI_COVER_IMAGE_MAX_BYTES?malloc(bytes):NULL;
    UINT got=0;bool ok=data && f_read(&file,data,(UINT)bytes,&got)==FR_OK && got==bytes;
    if(f_close(&file)!=FR_OK)ok=false;
    uint8_t *pixels=NULL;unsigned width=0,height=0,channels=0;
    if(ok && !stopped(cancel))ok=kui_cover_image_decode(data,bytes,&pixels,&width,&height,&channels)==KUI_COVER_IMAGE_OK;
    else ok=false;
    kui_cover_image_free(pixels);free(data);return ok && !stopped(cancel);
}
bool kui_games_library_save_edit(const char *root,const char *group,const char *path,const struct kui_games_library_edit *edit,kui_log_fn log,kui_cancel_fn cancel,bool *full) {
    if(full)*full=false;
    struct kui_games_activity_entry key;
    if(!edit || stopped(cancel) || !editor_key(root,group,path,&key,log) || !ensure_edits(log))return false;
    struct kui_games_library_edit normalized=*edit;
    if(!memchr(normalized.cover_path,0,sizeof(normalized.cover_path)))return false;
    if(normalized.cover_path[0]) {
        struct kui_games_activity_entry cover;
        if(!kui_games_activity_key(&cover,normalized.cover_path,""))return false;
        strcpy(normalized.cover_path,cover.path);
    }
    if(!kui_games_library_edit_valid(&normalized))return false;
    if(!normalized.alias[0] && !normalized.cover_path[0] && !kui_games_metadata_find(edits,key.path,key.group))return true;
    struct kui_games_metadata *draft=calloc(1,sizeof(*draft));if(!draft)return false;
    if(edits)*draft=*edits;
    const struct kui_games_metadata_entry *old=kui_games_metadata_find(draft,key.path,key.group);
    struct kui_games_metadata_entry record={0};if(old)record=*old;
    else {strcpy(record.path,key.path);strcpy(record.group,key.group);strcpy(record.anchor,key.path);}
    record.edit=normalized;
    if(!kui_games_metadata_upsert(draft,&record)) {
        if(full)*full=!old && draft->count==KUI_GAMES_METADATA_CAP;
        free(draft);
        return false;
    }
    bool ok=kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK && checked_cover(normalized.cover_path,cancel) &&
        !stopped(cancel) && kui_games_metadata_save(draft,log);
    if(!kui_games_storage_done(ok))ok=false;
    if(ok) {keep_edits(draft);edits_changed();}
    else free(draft);
    return ok;
}
bool kui_games_library_set_edit(const char *root,const char *group,const char *path,const struct kui_games_library_edit *edit,kui_log_fn log,kui_cancel_fn cancel) {
    return kui_games_library_save_edit(root,group,path,edit,log,cancel,NULL);
}
bool kui_games_library_settings_path(const char *path,char out[KUI_GAMES_FILE_CAP],kui_log_fn log) {
    struct kui_games_activity_entry key;
    if(!out || !kui_games_activity_key(&key,path,"") || !ensure_edits(log))return false;
    const struct kui_games_metadata_entry *e=kui_games_metadata_find(edits,key.path,"");
    if(e) {strcpy(out,e->anchor);return true;}
    for(unsigned i=0;edits && i<edits->count;i++)if(!edits->entries[i].group[0] &&
        !strcmp(edits->entries[i].anchor,key.path) && strcmp(edits->entries[i].path,key.path))return false;
    strcpy(out,key.path);return true;
}
bool kui_games_library_verify_identity(const char *root,const char *path,enum kui_zso_codec codec,char anchor[KUI_GAMES_FILE_CAP],kui_log_fn log,kui_cancel_fn cancel) {
    struct kui_games_activity_entry key;
    if(!anchor || stopped(cancel) || !editor_key(root,"",path,&key,log) ||
       !kui_games_activity_key(&key,path,"") || !ensure_edits(log))return false;
    struct kui_games_identity identity;
    if(!kui_games_identity_verify(path,codec,&identity,log,cancel) || stopped(cancel))return false;
    if(kui_games_storage_open(log)!=KUI_GAMES_STORAGE_OK)return false;
    struct kui_games_metadata *draft=calloc(1,sizeof(*draft));if(!draft) {(void)kui_games_storage_done(false);return false;}
    if(edits)*draft=*edits;
    const struct kui_games_metadata_entry *present=kui_games_metadata_find(draft,key.path,"");
    bool ok=!(present && present->verified && (memcmp(present->identity,identity.digest,32) ||
        (present->representation && present->representation!=identity.representation)));
    unsigned matches=0,match=0;
    for(unsigned i=0;ok && i<draft->count;i++) {
        const struct kui_games_metadata_entry *e=&draft->entries[i];
        if(e->verified && e->representation && e->representation==identity.representation && !e->group[0] &&
           strcmp(e->path,key.path) && !memcmp(e->identity,identity.digest,32)) {++matches;match=i;}
    }
    struct kui_games_metadata_entry record={0};if(present)record=*present;
    bool migrated=false;
    if(ok && matches==1 && !present) {
        char old_path[KUI_GAMES_FILE_CAP+3u];snprintf(old_path,sizeof(old_path),"0:%s",draft->entries[match].path);FILINFO info;
        FRESULT r=f_stat(old_path,&info);
        if(r==FR_NO_FILE || r==FR_NO_PATH) {record=draft->entries[match];migrated=true;}
        else if(r!=FR_OK)ok=false;
    }
    if(ok && migrated) {
        /* Do not hide choices already made for the new path. A future
         * conflict editor may merge these; identity proof alone cannot pick
         * which activity record the owner meant to retain. */
        struct kui_games_activity *current=malloc(sizeof(*current));
        ok=current && kui_games_activity_load(current,log) && !kui_games_activity_find(current,key.path,"");
        free(current);
        if(!ok && log)log("Verified move has independent destination activity or unreadable history; resolve explicitly before rebinding");
    }
    if(!record.anchor[0])strcpy(record.anchor,key.path);
    strcpy(record.path,key.path);record.group[0]=0;record.verified=true;record.disc=identity.disc;record.representation=identity.representation;
    memcpy(record.identity,identity.digest,32);strcpy(record.product,identity.product);strcpy(record.version,identity.version);strcpy(record.region,identity.region);
    if(migrated)draft->entries[match]=record;
    else if(ok)ok=kui_games_metadata_upsert(draft,&record);
    ok=ok && !stopped(cancel) && kui_games_metadata_save(draft,log);
    if(!kui_games_storage_done(ok))ok=false;
    if(ok) {keep_edits(draft);strcpy(anchor,record.anchor);edits_changed();if(log)log("Game identity %s; preferences anchor %s",migrated?"followed verified move":"verified",record.anchor);}
    else {
        free(draft);
        if(log)log("Game identity not changed; previous library metadata retained");
    }
    return ok;
}
bool kui_games_library_activity_key(const char *root,const char *path,struct kui_games_activity_entry *out,kui_log_fn log) {
    if(!root || !path || !out || !ensure_library(root,log,NULL))return false;
    for(unsigned i=0;i<saved.count;i++) {
        struct kui_games_entry entry;if(!decode_record(&saved,i,&entry))return false;
        if(entry.directory || entry.disabled || (!fold_equal(entry.path,path) &&
           (!entry.variant_2048_path[0] || !fold_equal(entry.variant_2048_path,path))))continue;
        unsigned group=active_group(&saved,i);
        const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,entry.path,""):NULL;
        bool ok=kui_games_activity_key(out,group?root:edit?edit->anchor:entry.path,group?saved.groups[group-1u].key:"");
        if(ok && group && saved.groups[group-1u].metadata) {
            if(!ensure_activity(log))return false;
            struct kui_games_activity_entry effective;
            if(group_activity(activity,group,&effective))out->favorite=effective.favorite;
        }
        return ok;
    }
    /* A File Manager launch may be outside this immediate catalogue. Keep
     * its exact path without inventing a disc-set identity. */
    char anchor[KUI_GAMES_FILE_CAP];
    return kui_games_library_settings_path(path,anchor,log) && kui_games_activity_key(out,anchor,"");
}
bool kui_games_library_favorite_toggle(const char *root,const char *group,const char *path,kui_log_fn log) {
    if(!root || !group || !path || !ensure_library(root,log,NULL) || !ensure_activity(log))return false;
    struct kui_games_activity_entry key;
    if(group[0]) {
        bool found=false;
        for(unsigned i=0;i<saved.group_count;i++)if(saved.groups[i].valid && !strcmp(saved.groups[i].key,group))found=true;
        if(!found || !kui_games_activity_key(&key,root,group))return false;
    } else if(!kui_games_library_activity_key(root,path,&key,log))return false;
    struct kui_games_activity *draft=calloc(1,sizeof(*draft));if(!draft)return false;
    if(activity)*draft=*activity;
    const struct kui_games_activity_entry *old=kui_games_activity_find(draft,key.path,key.group);
    unsigned inherited_group=0;
    for(unsigned i=0;i<saved.group_count;i++)if(saved.groups[i].valid && saved.groups[i].metadata && !strcmp(saved.groups[i].key,key.group))inherited_group=i+1u;
    struct kui_games_activity_entry effective={0};
    if(inherited_group)(void)group_activity(draft,inherited_group,&effective);
    else if(old)effective=*old;
    bool enabled=!effective.favorite,ok=true;
    if(inherited_group && !enabled) {
        const struct library_group *g=&saved.groups[inherited_group-1u];
        for(unsigned i=0;i<g->count && ok;i++) {
            struct kui_games_entry member;
            if(!decode_record(&saved,saved.group_display[g->first+i],&member)) {ok=false;break;}
            const char *paths[]={member.path,member.variant_2048_path};
            for(unsigned p=0;p<2 && ok;p++)if(paths[p][0]) {
                ok=clear_favorite(draft,paths[p]);
                const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,paths[p],""):NULL;
                if(ok && edit)ok=clear_favorite(draft,edit->anchor);
            }
        }
    }
    ok=ok && kui_games_activity_favorite(draft,key.path,key.group,enabled) &&
        kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK && kui_games_activity_save(draft,log);
    if(!kui_games_storage_done(ok))ok=false;
    if(ok) {keep_activity(draft);forget_recent_folders();saved.filtered_ready=false;saved.query_ready=false;}
    else free(draft);
    return ok;
}
bool kui_games_library_record_played(const struct kui_games_activity_entry *key,kui_log_fn log) {
    if(!key)return false;
    struct kui_games_activity *draft=calloc(1,sizeof(*draft));if(!draft)return false;
    bool ok=kui_games_storage_open(log)==KUI_GAMES_STORAGE_OK && kui_games_activity_load(draft,log);
    /* A first group launch must not replace an inherited favorite with the
     * implicit false flag of a newly allocated recent-launch record. */
    if(ok && key->group[0] && key->favorite && !kui_games_activity_find(draft,key->path,key->group))
        ok=kui_games_activity_favorite(draft,key->path,key->group,true);
    if(ok && saved.wire && key->group[0] && fold_equal(saved.root,key->path) &&
       !kui_games_activity_find(draft,key->path,key->group)) {
        for(unsigned i=0;i<saved.group_count;i++)if(saved.groups[i].valid && saved.groups[i].metadata && !strcmp(saved.groups[i].key,key->group)) {
            struct kui_games_activity_entry inherited;
            if(group_activity(draft,i+1u,&inherited) && inherited.favorite)
                ok=kui_games_activity_favorite(draft,key->path,key->group,true);
            break;
        }
    }
    ok=ok && kui_games_activity_played(draft,key->path,key->group) && kui_games_activity_save(draft,log);
    if(!kui_games_storage_done(ok))ok=false;
    if(ok && activity_ready) {keep_activity(draft);forget_recent_folders();saved.filtered_ready=false;saved.query_ready=false;}
    else free(draft);
    return ok;
}
bool kui_games_library_session_request(const char *root,const char *path,
    struct kui_native_session_request *out,kui_log_fn log,kui_cancel_fn cancel) {
    char normalized[KUI_DEST_ROOT_CAP];size_t path_bytes=0;
    if(!root || !path || !out || !kui_destination_normalize(normalized,root) || strcmp(root,normalized))return false;
    while(path_bytes<KUI_GAMES_FILE_CAP && path[path_bytes])++path_bytes;
    if(!path_bytes || path_bytes==KUI_GAMES_FILE_CAP || stopped(cancel) || !ensure_library(root,log,cancel))return false;
    struct kui_native_session_request result={0};
    for(unsigned i=0;i<saved.count;i++) {
        struct kui_games_entry selected;
        if(!decode_record(&saved,i,&selected))return false;
        bool original=fold_equal(selected.path,path);
        bool cooked=selected.variant_2048_path[0] && fold_equal(selected.variant_2048_path,path);
        if(selected.directory || selected.disabled || (!original && !cooked))continue;
        unsigned group=active_group(&saved,i);
        if(!group) {
            snprintf(result.paths[0],sizeof(result.paths[0]),"%s",path);
            if(stopped(cancel))return false;
            result.count=1u;*out=result;return true;
        }
        const struct library_group *g=&saved.groups[group-1u];
        if(g->count<2u || g->count>KUI_NATIVE_SESSION_DISC_MAX)return false;
        bool found=false;
        for(unsigned disc=0;disc<g->count;disc++) {
            if(stopped(cancel))return false;
            unsigned index=saved.group_display[g->first+disc];
            struct kui_games_entry entry;
            if(!decode_record(&saved,index,&entry) || entry.directory || entry.disabled ||
               active_group(&saved,index)!=group)return false;
            const char *member=cooked && entry.variant_2048_path[0]?entry.variant_2048_path:entry.path;
            snprintf(result.paths[disc],sizeof(result.paths[disc]),"%s",member);
            if(index==i) {result.selected=disc;found=true;}
        }
        if(!found || stopped(cancel))return false;
        result.count=g->count;*out=result;return true;
    }
    /* Non-catalogue launches do not invent a family from names or titles. */
    struct kui_games_activity_entry key;
    if(!kui_games_activity_key(&key,path,""))return false;
    snprintf(result.paths[0],sizeof(result.paths[0]),"%s",path);
    if(stopped(cancel))return false;
    result.count=1u;*out=result;return true;
}
