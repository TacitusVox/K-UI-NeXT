/* SPDX-License-Identifier: GPL-3.0-only */
/* Saved Games catalogue: the production cold-load slot choice, disc grouping
 * and display order against a frozen copy of the implementation they
 * replace, on synthetic catalogues and in-memory slot files. This is a host
 * equivalence check, not a console timing. Unused library functions are
 * discarded by the linker. */
#define _POSIX_C_SOURCE 200809L
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/games_activity.h"
#include "kui/destination.h"

static unsigned activity_lookups;
static const struct kui_games_activity_entry *counted_find(
        const struct kui_games_activity *table,const char *path,const char *group) {
    ++activity_lookups;
    return kui_games_activity_find(table,path,group);
}
#define kui_games_activity_find counted_find
/* The complete record check validates each row's name. Reading a row of an
 * admitted catalogue must not check anything again. */
static unsigned name_checks;
static bool counted_name_valid(const char *name) {
    ++name_checks;
    return kui_destination_name_valid(name);
}
#define kui_destination_name_valid counted_name_valid
/* Every allocation of the library and of the frozen copy can be refused. */
static void *test_malloc(size_t bytes);
static void *test_calloc(size_t count,size_t bytes);
static void *test_realloc(void *old,size_t bytes);
#define malloc(bytes) test_malloc(bytes)
#define calloc(count,bytes) test_calloc(count,bytes)
#define realloc(old,bytes) test_realloc(old,bytes)
#include "../src/apps/games_library.c"
#undef kui_games_activity_find
#undef kui_destination_name_valid

/* Frozen copy of games_library.c at 40ac038, before the header-first cold
 * load, precomputed display keys and grouping changes: decode, validation,
 * grouping, sort and load. Only the names changed. Unchanged helpers are
 * shared. */
static const struct library *old_sorting;
static bool old_decode_record(const struct library *lib,unsigned index,struct kui_games_entry *entry) {
    if(index>=lib->count)return false;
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
    const struct kui_games_metadata_entry *edit=edits?kui_games_metadata_find(edits,entry->path,""):NULL;
    if(edit) {
        if(edit->edit.alias[0]) {strcpy(entry->title,edit->edit.alias);entry->custom_title=true;}
        strcpy(entry->cover_path,edit->edit.cover_path);
        if(edit->region[0])strcpy(entry->region,edit->region);
        if(edit->disc)entry->disc=edit->disc;
    }
    return true;
}
static bool old_library_validate(struct library *lib,const char *root,const uint8_t identity[32],uint64_t epoch) {
    const uint8_t *p=lib->wire;
    if(lib->bytes<LIBRARY_HEADER)return false;
    unsigned version=get32(p+8);
    if((version!=2 && version!=3 && version!=4) ||
       memcmp(p,version==4?"KUIGLIB4":version==3?"KUIGLIB3":"KUIGLIB2",8) || get32(p+12)!=lib->bytes ||
       !get64(p+16) || get64(p+24)!=epoch || memcmp(p+32,identity,32) ||
       get32(p+68)!=kui_crc32(0,p+LIBRARY_HEADER,lib->bytes-LIBRARY_HEADER) || get32(p+72)!=kui_crc32(0,p,72))return false;
    for(unsigned i=76;i<LIBRARY_HEADER;i++)if(p[i])return false;
    lib->version=version;
    unsigned root_bytes=get16(p+64);lib->count=get16(p+66);
    if(root_bytes!=strlen(root) || root_bytes>=sizeof(lib->root) || lib->count>LIBRARY_ROWS ||
       root_bytes>lib->bytes-LIBRARY_HEADER || memcmp(p+LIBRARY_HEADER,root,root_bytes))return false;
    if(lib->root!=root)strcpy(lib->root,root);
    memmove(lib->identity,identity,32);lib->epoch=epoch;lib->sequence=get64(p+16);
    lib->offsets=calloc(lib->count?lib->count:1,sizeof(*lib->offsets));
    if(!lib->offsets) {lib->resource_error=true;return false;}
    size_t at=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<lib->count;i++) {
        unsigned header=record_header(lib);
        if(lib->bytes-at<header)return false;
        lib->offsets[i]=(uint32_t)at;struct kui_games_entry entry;
        if(!old_decode_record(lib,i,&entry))return false;
        at+=record_bytes(lib,p+lib->offsets[i]);
    }
    return at==lib->bytes;
}
static int old_display_order(const void *left,const void *right) {
    unsigned a=*(const uint32_t *)left,b=*(const uint32_t *)right;
    unsigned ag=old_sorting->members[a].group,bg=old_sorting->members[b].group;
    struct kui_games_entry ae,be;
    if(!old_decode_record(old_sorting,a,&ae) || !old_decode_record(old_sorting,b,&be))return 0;
    const char *an=ag && old_sorting->groups[ag-1].valid?group_title(old_sorting,ag):ae.custom_title?ae.title:ae.name;
    const char *bn=bg && old_sorting->groups[bg-1].valid?group_title(old_sorting,bg):be.custom_title?be.title:be.name;
    const unsigned char *x=(const unsigned char *)an,*y=(const unsigned char *)bn;
    while(*x && *y) {unsigned p=*x++,q=*y++;if(p>='A'&&p<='Z')p+='a'-'A';if(q>='A'&&q<='Z')q+='a'-'A';if(p!=q)return p<q?-1:1;}
    if(*x!=*y)return *x?1:-1;
    int cmp=strcmp(an,bn);return cmp?cmp:a<b?-1:a>b?1:0;
}
static int old_member_order(const void *left,const void *right) {
    unsigned a=*(const uint32_t *)left,b=*(const uint32_t *)right;
    const struct library_member *am=&old_sorting->members[a],*bm=&old_sorting->members[b];
    if(am->group!=bm->group)return am->group<bm->group?-1:1;
    return am->disc<bm->disc?-1:am->disc>bm->disc?1:0;
}
static bool old_library_groups(struct library *lib) {
    lib->groups=calloc(lib->count?lib->count:1,sizeof(*lib->groups));
    lib->members=calloc(lib->count?lib->count:1,sizeof(*lib->members));
    if(!lib->groups || !lib->members)return false;
    for(unsigned i=0;i<lib->count;i++) {
        struct kui_games_entry entry;if(!old_decode_record(lib,i,&entry))return false;
        char base[KUI_DEST_NAME_CAP],key[33];unsigned disc=0;
        if(entry.directory || entry.disabled || !kui_games_group_parse(entry.name,base,&disc) || !kui_games_group_key(base,key))continue;
        unsigned g=0;for(;g<lib->group_count;g++)if(fold_equal(base,lib->groups[g].name))break;
        if(g==lib->group_count) {
            strcpy(lib->groups[g].key,key);strcpy(lib->groups[g].name,base);lib->groups[g].representative=i;lib->groups[g].valid=true;++lib->group_count;
            for(unsigned j=0;j<g;j++)if(!strcmp(lib->groups[j].key,key))lib->groups[g].valid=lib->groups[j].valid=false;
        }
        for(unsigned j=0;j<i;j++)if(lib->members[j].group==g+1 && lib->members[j].disc==disc)lib->groups[g].valid=false;
        lib->members[i]=(struct library_member){g+1,disc,false};++lib->groups[g].count;
    }
    for(unsigned i=0;i<lib->count;i++) {
        unsigned previous_group=lib->members[i].group;
        if(previous_group && (lib->groups[previous_group-1u].metadata ||
           lib->groups[previous_group-1u].count!=1u))continue;
        struct kui_games_entry entry;struct kui_games_group_evidence evidence;
        if(!old_decode_record(lib,i,&entry) || !record_evidence(lib,i,&evidence))return false;
        char base[KUI_DEST_NAME_CAP],key[33];unsigned named_disc;
        if(entry.directory || entry.disabled || !evidence.disc ||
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
        for(unsigned j=0;j<i;j++)if(lib->members[j].group==g+1 && lib->members[j].disc==evidence.disc)lib->groups[g].valid=false;
        lib->members[i]=(struct library_member){g+1,evidence.disc,false};++lib->groups[g].count;
    }
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].count<2)lib->groups[i].valid=false;
    /* Distinct proven releases may share a capture title. Give each actual
     * set a release qualifier; unknown/conflicting singleton rows stay real. */
    for(unsigned i=0;i<lib->group_count;i++)if(lib->groups[i].valid && lib->groups[i].metadata) {
        struct kui_games_entry representative;char base[KUI_DEST_NAME_CAP];bool qualify=false;unsigned named_disc;
        if(!old_decode_record(lib,lib->groups[i].representative,&representative) ||
           !group_candidate_base(representative.name,base,&named_disc))return false;
        for(unsigned j=0;j<lib->group_count && !qualify;j++)if(j!=i && lib->groups[j].valid && lib->groups[j].metadata) {
            struct kui_games_entry other;char other_base[KUI_DEST_NAME_CAP];
            if(!old_decode_record(lib,lib->groups[j].representative,&other))return false;
            qualify=group_candidate_base(other.name,other_base,&named_disc) && group_family_equal(base,other_base);
        }
        if(qualify) {
            struct kui_games_group_evidence e;if(!record_evidence(lib,lib->groups[i].representative,&e))return false;
            char suffix[80];snprintf(suffix,sizeof(suffix)," [%s %s %s %u discs]",e.region,e.version,e.product,e.total);
            group_label(lib->groups[i].name,base,suffix);
        }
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
            if(!old_decode_record(lib,lib->groups[i].representative,&entry) ||
               !record_evidence(lib,lib->groups[i].representative,&e) || !group_candidate_base(entry.name,base,&named_disc))return false;
            snprintf(suffix,sizeof(suffix)," [%s %s %s %u discs set %u]",e.region,e.version,e.product,e.total,lib->groups[i].label_set);
            group_label(lib->groups[i].name,base,suffix);
    }
    lib->display=calloc(lib->count?lib->count:1,sizeof(*lib->display));
    lib->group_display=calloc(lib->count?lib->count:1,sizeof(*lib->group_display));
    if(!lib->display || !lib->group_display)return false;
    unsigned member_count=0;
    for(unsigned i=0;i<lib->count;i++) {
        unsigned g=lib->members[i].group;
        if(g && lib->groups[g-1].valid) {
            lib->group_display[member_count++]=i;
            if(lib->groups[g-1].representative!=i)continue;
        }
        lib->display[lib->display_count++]=i;
    }
    old_sorting=lib;qsort(lib->display,lib->display_count,sizeof(*lib->display),old_display_order);
    qsort(lib->group_display,member_count,sizeof(*lib->group_display),old_member_order);old_sorting=NULL;
    for(unsigned i=0;i<member_count;i++) {
        unsigned g=lib->members[lib->group_display[i]].group;
        if(!i || lib->members[lib->group_display[i-1]].group!=g)lib->groups[g-1].first=i;
    }
    return true;
}
static enum load_result old_library_load(struct library *out,const char *root,const uint8_t identity[32],uint64_t epoch,kui_cancel_fn cancel) {
    enum load_result result=LOAD_MISSING;
    for(unsigned slot=0;slot<2;slot++) {
        if(stopped(cancel)) {library_free(out);return LOAD_ERROR;}
        char path[96];library_path(path,root,slot);FIL file;FRESULT r=f_open(&file,path,FA_READ);
        if(r==FR_NO_FILE || r==FR_NO_PATH)continue;
        if(r!=FR_OK) {library_free(out);return LOAD_ERROR;}
        struct library candidate={0};FSIZE_t bytes=f_size(&file);
        bool ok=bytes>=LIBRARY_HEADER && bytes<=LIBRARY_MAX_BYTES;
        bool memory_error=false;
        if(ok) {candidate.bytes=(size_t)bytes;candidate.wire=malloc(candidate.bytes);ok=candidate.wire!=NULL;memory_error=!ok;}
        bool io_error=false;
        for(size_t at=0;ok && at<candidate.bytes;) {
            if(stopped(cancel)) {ok=false;break;}
            UINT got=0,count=(UINT)(candidate.bytes-at>4096?4096:candidate.bytes-at);
            ok=f_read(&file,candidate.wire+at,count,&got)==FR_OK && got==count;
            io_error=!ok;at+=got;
        }
        if(f_close(&file)!=FR_OK) {ok=false;io_error=true;}
        if(stopped(cancel)) {library_free(&candidate);library_free(out);return LOAD_ERROR;}
        if(io_error || memory_error) {library_free(&candidate);library_free(out);return LOAD_ERROR;}
        if(!ok) {library_free(&candidate);continue;}
        if(old_library_validate(&candidate,root,identity,epoch) &&
           (!out->wire || candidate.sequence>out->sequence)) {
            library_free(out);*out=candidate;memset(&candidate,0,sizeof(candidate));out->slot=slot;result=LOAD_OK;
        }
        bool resource_error=candidate.resource_error;library_free(&candidate);
        if(resource_error) {library_free(out);return LOAD_ERROR;}
    }
    if(result==LOAD_OK && !old_library_groups(out)) {library_free(out);return LOAD_ERROR;}
    return result;
}
#undef malloc
#undef calloc
#undef realloc

#define require(condition) do {if(!(condition)) {fprintf(stderr,"%s:%d: check failed: %s\n",__FILE__,__LINE__,#condition);abort();}} while(0)

/* Refuse exactly one allocation: the nth request of one kind and shape. */
static struct {char kind;size_t count,bytes;unsigned nth,seen;bool hit;} fault;
static void refuse(char kind,size_t count,size_t bytes,unsigned nth) {
    fault.kind=kind;fault.count=count;fault.bytes=bytes;fault.nth=nth;fault.seen=0;fault.hit=false;
}
static bool refused(char kind,size_t count,size_t bytes) {
    if(!fault.nth || fault.hit || kind!=fault.kind || count!=fault.count || bytes!=fault.bytes || ++fault.seen!=fault.nth)return false;
    fault.hit=true;return true;
}
static void *test_malloc(size_t bytes) {return refused('m',1,bytes)?NULL:malloc(bytes);}
static void *test_calloc(size_t count,size_t bytes) {return refused('c',count,bytes)?NULL:calloc(count,bytes);}
/* Counts each request and its bytes; a request above limit is refused. */
static struct {unsigned calls,refused;size_t moved,limit;} grown;
static void *test_realloc(void *old,size_t bytes) {
    ++grown.calls;
    if(grown.limit && bytes>grown.limit) {++grown.refused;return NULL;}
    void *next=realloc(old,bytes);if(next)grown.moved+=bytes;
    return next;
}

#define ROOT "/Games"
static const uint8_t volume_id[32]={0x4b,0x55,0x49,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29};
static const uint64_t generation=3;

/* The two slot files of ROOT. A read reaching bad_from fails; one reaching
 * short_from returns fewer bytes; reported, when set, replaces f_size; the
 * byte at flip_at, when flip is set, reads back changed. */
static struct slot_file {uint8_t *data;size_t size,reported,bad_from,short_from,flip_at;bool present,flip;FRESULT open_result,close_result;} slots[2];
static struct {unsigned opens,reads,writes,open_files;size_t bytes,largest_read,cancel_after;bool cancelled;} io;
static bool cancel(void) {
    if(io.cancel_after && io.bytes>=io.cancel_after)io.cancelled=true;
    return io.cancelled;
}
static unsigned slot_of(const char *path) {
    char a[96],b[96];library_path(a,ROOT,0);library_path(b,ROOT,1);
    require(!strcmp(path,a) || !strcmp(path,b));return !strcmp(path,b);
}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    require(mode==FA_READ || mode==(FA_WRITE|FA_CREATE_ALWAYS));++io.opens;
    unsigned slot=slot_of(path);struct slot_file *s=&slots[slot];
    if(mode!=FA_READ) {
        /* A new file replaces the slot; the faults set for it stay. */
        free(s->data);s->data=NULL;s->size=0;s->present=true;
        memset(file,0,sizeof(*file));file->obj.sclust=slot+1u;file->flag=FA_WRITE;
        ++io.open_files;return FR_OK;
    }
    if(!s->present)return FR_NO_FILE;
    if(s->open_result!=FR_OK)return s->open_result;
    memset(file,0,sizeof(*file));file->obj.sclust=slot+1u;file->obj.objsize=s->reported?s->reported:s->size;
    ++io.open_files;return FR_OK;
}
FRESULT f_read(FIL *file,void *out,UINT count,UINT *got) {
    require(file->obj.sclust==1u || file->obj.sclust==2u);
    const struct slot_file *s=&slots[file->obj.sclust-1u];size_t at=(size_t)file->fptr,end=at+count;
    ++io.reads;*got=0;
    if(s->bad_from && end>s->bad_from)return FR_DISK_ERR;
    if(end>s->size)end=s->size;
    if(s->short_from && end>s->short_from)end=s->short_from;
    size_t n=end>at?end-at:0;
    if(n)memcpy(out,s->data+at,n);
    if(s->flip && s->flip_at>=at && s->flip_at<at+n)((uint8_t *)out)[s->flip_at-at]^=0x40;
    if(count>io.largest_read)io.largest_read=count;
    file->fptr+=n;*got=(UINT)n;io.bytes+=n;return FR_OK;
}
FRESULT f_write(FIL *file,const void *data,UINT count,UINT *put) {
    require((file->obj.sclust==1u || file->obj.sclust==2u) && file->flag==FA_WRITE);
    struct slot_file *s=&slots[file->obj.sclust-1u];
    uint8_t *grown=realloc(s->data,s->size+count+1u);require(grown);
    memcpy(grown+s->size,data,count);s->data=grown;s->size+=count;
    ++io.writes;file->fptr+=count;*put=count;return FR_OK;
}
FRESULT f_sync(FIL *file) {require(file->flag==FA_WRITE);return FR_OK;}
/* A scan's breadcrumbs stay off here, so its card calls are never made. */
unsigned kui_storage_active(void) {abort();}
static unsigned storage_opens,storage_fail_at;
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;return ++storage_opens==storage_fail_at?KUI_GAMES_STORAGE_NO_MOUNT:KUI_GAMES_STORAGE_OK;
}
bool kui_games_scan_log_write(const char *text,size_t bytes,kui_log_fn log) {(void)text;(void)bytes;(void)log;abort();}
FRESULT f_close(FIL *file) {
    require((file->obj.sclust==1u || file->obj.sclust==2u) && io.open_files);
    FRESULT result=slots[file->obj.sclust-1u].close_result;file->obj.sclust=0;--io.open_files;return result;
}
void kui_games_covers_content_clear(void) {}

/* Synthetic catalogues: ordinary rows, explicit disc sets, capture families
 * proved by IP fields (conflicts, duplicates, mixed names, two releases and
 * truncated UTF-8 labels), folders, disabled rows, 2048 pairs, duplicate,
 * case-colliding and prefix names, and ASCII-fold edge characters. */
struct record {
    char name[KUI_DEST_NAME_CAP],path[KUI_GAMES_FILE_CAP],variant[KUI_GAMES_FILE_CAP],title[KUI_COVER_TITLE_CAP],region[9];
    bool directory,disabled;
    struct kui_games_group_evidence evidence;
};
static struct record records[LIBRARY_ROWS];
/* SCATTERED: group-heavy rows in shuffled order, so set members and their
 * duplicates lie far from the row that created the set. */
enum mode {MIXED,SHORT_NAMES,GROUP_HEAVY,SCATTERED};
static uint32_t seed_state;
static unsigned roll(unsigned range) {seed_state=seed_state*1664525u+1013904223u;return (seed_state>>8)%range;}
static const char *const words[]={"Sonic","Adventure","Skies","of","Arcadia","Crazy","Taxi","Jet","Set","Radio",
    "Power","Stone","Soul","Calibur","Grandia","Rez","Ikaruga","Chu","Rocket","Space","Channel","Virtua","Tennis",
    "Fighter","Marvel","Street","Dead","Rising","House","Ecco","Toy","Commander","Hydro","Thunder","Racer",
    "Phantasy","Star","Online","Quake","Legacy","Kain","Rayman","Evolution","Time","Stalkers","Under","Defeat",
    "Border","Down","Zero","Gunner","Giga","Wing","Spike","Project","Justice","Plasma","Sword","Metal","Cop",
    "Fur","Fighters","2","3","II","Ultimate","the","and","Zone","a","A","_","[x]","`q","~z"};
static const char *const tails[]={""," (USA)"," (Japan)"," (Europe)"," [!]"," (Rev 1)",""};
static void recase(char *text,unsigned mode) {
    for(bool first=true;*text;text++,first=false) {
        bool upper=mode==1 || (mode==3 && first);
        if(upper && *text>='a' && *text<='z')*text=(char)(*text-'a'+'A');
        else if((mode==2 || (mode==3 && !first)) && *text>='A' && *text<='Z')*text=(char)(*text-'A'+'a');
    }
}
static void words_title(char out[64]) {
    unsigned count=1u+roll(4);out[0]=0;
    for(unsigned i=0;i<count;i++) {
        const char *word=words[roll(sizeof(words)/sizeof(words[0]))];
        if(strlen(out)+strlen(word)+2u>44u)break;
        if(i)strcat(out," ");
        strcat(out,word);
    }
    strcat(out,tails[roll(sizeof(tails)/sizeof(tails[0]))]);
    unsigned mode=roll(10);recase(out,mode<3?mode:0u);
}
static void short_title(char out[24]) {
    static const char *const glyphs[]={"a","A","b","B","_","[","`","~","1","\xc3\xa9","\xc3\x89"," a"};
    unsigned count=1u+roll(5);out[0]=0;
    for(unsigned i=0;i<count;i++)strcat(out,glyphs[roll(i?12u:11u)]);
}
static struct record *add(unsigned *count) {struct record *r=&records[(*count)++];memset(r,0,sizeof(*r));return r;}
static void as_file(struct record *r,const char *name) {
    snprintf(r->name,sizeof(r->name),"%s",name);snprintf(r->path,sizeof(r->path),ROOT "/%s/disc.gdi",name);
}
static void prove(struct record *r,unsigned disc,unsigned total,unsigned product,unsigned version,const char *region,const char *title) {
    r->evidence.disc=disc;r->evidence.total=total;
    snprintf(r->evidence.product,sizeof(r->evidence.product),"MK-5%04u",product%10000u);
    snprintf(r->evidence.version,sizeof(r->evidence.version),"V1.%03u",version%1000u);
    snprintf(r->evidence.region,sizeof(r->evidence.region),"%s",region);
    snprintf(r->evidence.title,sizeof(r->evidence.title),"%s",title);
}
static void single(unsigned *count) {
    char name[64];words_title(name);struct record *r=add(count);as_file(r,name);unsigned pick=roll(20);
    if(pick<2)snprintf(r->variant,sizeof(r->variant),ROOT "/%s-2048/disc.gdi",name);
    if(pick>=2 && pick<5) {snprintf(r->title,sizeof(r->title),"%s",name);recase(r->title,1);strcpy(r->region,"JUE");}
    if(pick==5)strcpy(r->region,"E");
}
static void disc_set(unsigned *count,unsigned limit) {
    static const char *const markers[]={" Disc %u"," (Disc %u)"," CD%u","_Disc_%u"," (Disc %u of 3)"," Disk %u"," D%u"," disc 0%u"};
    char base[64];words_title(base);const char *marker=markers[roll(8)];
    unsigned discs=2u+roll(3),duplicate=roll(6)?0u:1u+roll(discs);
    for(unsigned d=1;d<=discs && *count<limit;d++) {
        char name[KUI_DEST_NAME_CAP],tail[24];snprintf(tail,sizeof(tail),marker,duplicate==d?1u:d);
        snprintf(name,sizeof(name),"%s%s",base,tail);
        if(!roll(8))recase(name,1u+roll(3));
        struct record *r=add(count);
        if(roll(16))as_file(r,name);
        else {snprintf(r->name,sizeof(r->name),"%s",name);snprintf(r->path,sizeof(r->path),ROOT "/%s",name);r->directory=true;}
    }
}
static void capture_family(unsigned *count,unsigned limit) {
    char base[64],ip_title[64];words_title(base);snprintf(ip_title,sizeof(ip_title),"%s",base);recase(ip_title,1);
    unsigned total=2u+roll(4),discs=total-roll(2),product=roll(10000),version=roll(4);
    unsigned conflict=roll(6)?0u:1u+roll(discs),duplicate=roll(8)?0u:1u+roll(discs),marked=roll(5)?0u:1u+roll(discs);
    const char *region=roll(3)?"JUE":"U";
    for(unsigned d=1;d<=discs && *count<limit;d++) {
        char name[KUI_DEST_NAME_CAP];
        if(marked==d)snprintf(name,sizeof(name),"%s Disc %u",base,roll(4)?d:d+1u);
        else if(d==1)snprintf(name,sizeof(name),"%s",base);
        else snprintf(name,sizeof(name),"%s (%u)",base,d);
        struct record *r=add(count);as_file(r,name);
        prove(r,duplicate==d && d>1u?1u:d,total,product,conflict==d?version+1u:version,region,ip_title);
        if(!roll(6))snprintf(r->variant,sizeof(r->variant),ROOT "/%s-2048/disc.gdi",name);
    }
}
/* Two releases under one capture name: different fields get qualifiers;
 * equal visible fields with different IP titles also get set numbers. */
static void two_releases(unsigned *count,unsigned limit,bool long_name) {
    char base[112]={0},ip_title[64]="SYNTHETIC RELEASE";
    if(long_name)for(unsigned i=0;i<36;i++)strcat(base,"\xe6\xb5\xb7");
    else {words_title(ip_title);strcpy(base,ip_title);recase(ip_title,1);}
    unsigned product=roll(10000);bool same_fields=long_name || roll(2);
    for(unsigned release=0;release<2;release++)for(unsigned d=1;d<=2 && *count<limit;d++) {
        char name[KUI_DEST_NAME_CAP],title[72];unsigned ordinal=release*2u+d;
        if(ordinal==1)snprintf(name,sizeof(name),"%s",base);else snprintf(name,sizeof(name),"%s (%u)",base,ordinal);
        snprintf(title,sizeof(title),"%s%s",ip_title,same_fields && release?" B":"");
        struct record *r=add(count);as_file(r,name);
        prove(r,d,2,product,same_fields?3u:3u+release,same_fields?"JUE":release?"E":"U",title);
    }
}
static void collide(unsigned *count) {
    char name[KUI_DEST_NAME_CAP];snprintf(name,sizeof(name),"%s",records[roll(*count)].name);
    recase(name,roll(4));as_file(add(count),name);
}
static void extend(unsigned *count) {
    const char *old=records[roll(*count)].name;
    if(strlen(old)>100) {single(count);return;}
    char name[KUI_DEST_NAME_CAP];snprintf(name,sizeof(name),"%.100s%s",old,roll(2)?" 2":"x");as_file(add(count),name);
}
static unsigned generate(enum mode mode,unsigned limit,uint32_t seed) {
    seed_state=seed;unsigned count=0;
    while(count<limit) {
        unsigned pick=roll(100);char name[64];
        if(mode==SHORT_NAMES) {
            if(pick<70 || !count) {short_title(name);as_file(add(&count),name);}
            else if(pick<85)collide(&count);
            else if(pick<95)extend(&count);
            else single(&count);
            continue;
        }
        bool heavy=mode==GROUP_HEAVY || mode==SCATTERED;
        unsigned sets=heavy?35u:5u,families=sets+(heavy?30u:4u),releases=families+(heavy?8u:1u);
        if(pick<sets)disc_set(&count,limit);
        else if(pick<families)capture_family(&count,limit);
        else if(pick<releases)two_releases(&count,limit,false);
        else if(pick==releases)two_releases(&count,limit,true);
        else if(!count)single(&count);
        else if(pick<releases+10)collide(&count);
        else if(pick<releases+13)extend(&count);
        else if(pick<releases+18) {short_title(name);as_file(add(&count),name);}
        else if(pick<releases+21) {
            words_title(name);struct record *r=add(&count);
            snprintf(r->name,sizeof(r->name),"%s",name);snprintf(r->path,sizeof(r->path),ROOT "/%s",name);r->directory=true;
        } else if(pick<releases+22) {
            words_title(name);struct record *r=add(&count);
            if(roll(2))as_file(r,name);else snprintf(r->name,sizeof(r->name),"%s",name);
            r->disabled=true;
        } else single(&count);
    }
    for(unsigned i=count;mode==SCATTERED && i>1u;i--) {
        unsigned j=roll(i);struct record swap=records[i-1u];records[i-1u]=records[j];records[j]=swap;
    }
    return count;
}
/* An independent encoder for the v4 card layout. */
static uint8_t *encode(unsigned count,const char *root,uint64_t sequence,size_t *bytes) {
    size_t root_bytes=strlen(root),total=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<count;i++) {
        const struct record *r=&records[i];
        total+=RECORD_HEADER+GROUP_EVIDENCE_BYTES+strlen(r->name)+strlen(r->path)+strlen(r->variant)+strlen(r->title)+strlen(r->region);
    }
    uint8_t *wire=calloc(1,total);require(wire);
    memcpy(wire,"KUIGLIB4",8);put32(wire+8,4);put32(wire+12,(uint32_t)total);put64(wire+16,sequence);put64(wire+24,generation);
    memcpy(wire+32,volume_id,32);put16(wire+64,(unsigned)root_bytes);put16(wire+66,count);memcpy(wire+LIBRARY_HEADER,root,root_bytes);
    size_t at=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<count;i++) {
        const struct record *r=&records[i];const char *fields[]={r->name,r->path,r->variant,r->title,r->region};
        uint8_t *p=wire+at;
        for(unsigned f=0;f<5;f++)put16(p+2u*f,(unsigned)strlen(fields[f]));
        p[10]=(uint8_t)((r->directory?1u:0u)|(r->disabled?2u:0u));
        if(r->evidence.disc) {p[11]=(uint8_t)r->evidence.disc;p[12]=(uint8_t)r->evidence.total;}
        at+=RECORD_HEADER;
        for(unsigned f=0;f<5;f++) {size_t n=strlen(fields[f]);memcpy(wire+at,fields[f],n);at+=n;}
        if(r->evidence.disc) {
            memcpy(wire+at,r->evidence.product,strlen(r->evidence.product));
            memcpy(wire+at+11,r->evidence.version,strlen(r->evidence.version));
            memcpy(wire+at+18,r->evidence.title,strlen(r->evidence.title));
            memcpy(wire+at+147,r->evidence.region,strlen(r->evidence.region));
        }
        at+=GROUP_EVIDENCE_BYTES;
    }
    require(at==total);
    put32(wire+68,kui_crc32(0,wire+LIBRARY_HEADER,total-LIBRARY_HEADER));put32(wire+72,kui_crc32(0,wire,72));
    *bytes=total;return wire;
}
/* Aliases collide with names, group titles and each other. */
static void alias_text(char out[129],unsigned count) {
    static const char *const fixed[]={"AAA","aaa","Aaa","zzz","_alias","[alias]","~tilde","Sonic","sonic adventure","1st"};
    unsigned pick=roll(14);
    if(pick<10 || !count) {strcpy(out,fixed[pick%10u]);return;}
    const char *name=records[roll(count)].name;size_t n=strlen(name);bool printable=n<129 && name[0]!=' ' && name[n-1]!=' ';
    for(size_t i=0;i<n;i++)if((unsigned char)name[i]<32 || (unsigned char)name[i]>126)printable=false;
    strcpy(out,printable?name:"Fallback alias");
    if(printable && roll(2))recase(out,1u+roll(3));
}
static void alias_records(unsigned count,unsigned every) {
    for(unsigned i=roll(every);i<count && edits->count<90u;i+=every) {
        const struct record *r=&records[i];struct kui_games_metadata_entry e={0};struct kui_games_activity_entry key;
        if(r->directory || r->disabled || !kui_games_activity_key(&key,r->path,""))continue;
        strcpy(e.path,key.path);strcpy(e.anchor,key.path);alias_text(e.edit.alias,count);
        require(kui_games_metadata_upsert(edits,&e));
    }
}
static void alias_groups(const struct library *lib,unsigned count) {
    for(unsigned g=roll(2);g<lib->group_count && edits->count<120u;g+=2)if(lib->groups[g].valid) {
        struct kui_games_metadata_entry e={0};struct kui_games_activity_entry key;
        require(kui_games_activity_key(&key,ROOT,lib->groups[g].key));
        strcpy(e.path,key.path);strcpy(e.group,key.group);strcpy(e.anchor,key.path);alias_text(e.edit.alias,count);
        require(kui_games_metadata_upsert(edits,&e));
    }
}
static void same_library(const struct library *a,const struct library *b) {
    require(a->bytes==b->bytes && !memcmp(a->wire,b->wire,a->bytes) && a->count==b->count && a->version==b->version);
    require(a->sequence==b->sequence && a->epoch==b->epoch && a->slot==b->slot && !memcmp(a->identity,b->identity,32) && !strcmp(a->root,b->root));
    require(a->group_count==b->group_count && a->display_count==b->display_count && a->resource_error==b->resource_error);
    for(unsigned i=0;i<a->count;i++)
        require(a->offsets[i]==b->offsets[i] && a->members[i].group==b->members[i].group &&
            a->members[i].disc==b->members[i].disc && a->group_display[i]==b->group_display[i]);
    for(unsigned i=0;i<a->display_count;i++)require(a->display[i]==b->display[i]);
    for(unsigned g=0;g<a->group_count;g++) {
        const struct library_group *x=&a->groups[g],*y=&b->groups[g];
        require(!strcmp(x->key,y->key) && !strcmp(x->name,y->name) && x->count==y->count && x->first==y->first &&
            x->representative==y->representative && x->label_set==y->label_set && x->valid==y->valid && x->metadata==y->metadata);
    }
}
static void admit(struct library *lib,const uint8_t *wire,size_t bytes,bool previous) {
    memset(lib,0,sizeof(*lib));lib->wire=malloc(bytes);require(lib->wire);memcpy(lib->wire,wire,bytes);lib->bytes=bytes;
    if(previous)require(old_library_validate(lib,ROOT,volume_id,generation) && old_library_groups(lib));
    else require(library_validate(lib,ROOT,volume_id,generation) && library_groups(lib));
}
/* The layouts written by earlier builds, which the loader still admits:
 * version 3 has no IP field block; version 2 also has no region field and a
 * 12-byte record header. */
static uint8_t *encode_legacy(unsigned version,unsigned count,const char *root,uint64_t sequence,size_t *bytes) {
    require(version==2u || version==3u);
    unsigned fields=version==2u?4u:5u,header=version==2u?12u:16u;
    size_t root_bytes=strlen(root),total=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<count;i++) {
        const struct record *r=&records[i];const char *text[]={r->name,r->path,r->variant,r->title,r->region};
        total+=header;
        for(unsigned f=0;f<fields;f++)total+=strlen(text[f]);
    }
    uint8_t *wire=calloc(1,total);require(wire);
    memcpy(wire,version==2u?"KUIGLIB2":"KUIGLIB3",8);put32(wire+8,version);put32(wire+12,(uint32_t)total);put64(wire+16,sequence);put64(wire+24,generation);
    memcpy(wire+32,volume_id,32);put16(wire+64,(unsigned)root_bytes);put16(wire+66,count);memcpy(wire+LIBRARY_HEADER,root,root_bytes);
    size_t at=LIBRARY_HEADER+root_bytes;
    for(unsigned i=0;i<count;i++) {
        const struct record *r=&records[i];const char *text[]={r->name,r->path,r->variant,r->title,r->region};
        uint8_t *p=wire+at;
        for(unsigned f=0;f<fields;f++)put16(p+2u*f,(unsigned)strlen(text[f]));
        p[fields*2u]=(uint8_t)((r->directory?1u:0u)|(r->disabled?2u:0u));
        at+=header;
        for(unsigned f=0;f<fields;f++) {size_t n=strlen(text[f]);memcpy(wire+at,text[f],n);at+=n;}
    }
    require(at==total);
    put32(wire+68,kui_crc32(0,wire+LIBRARY_HEADER,total-LIBRARY_HEADER));put32(wire+72,kui_crc32(0,wire,72));
    *bytes=total;return wire;
}
/* Admitted by the frozen copy, then grouped and sorted by the current code.
 * Only the current check lets later reads of a catalogue skip the record
 * checks, so every read of this one still runs all of them. */
static void admit_checked(struct library *lib,const uint8_t *wire,size_t bytes) {
    memset(lib,0,sizeof(*lib));lib->wire=malloc(bytes);require(lib->wire);memcpy(lib->wire,wire,bytes);lib->bytes=bytes;
    require(old_library_validate(lib,ROOT,volume_id,generation) && library_groups(lib));
}
static struct {unsigned rows,views,pages,page_rows;} compared;
/* Each row of an admitted catalogue reads back as the frozen complete
 * decode gives it, edit included, and without checking its name again. */
static void rows_same(const struct library *checked,const struct library *current) {
    require(checked->count==current->count);
    for(unsigned i=0;i<current->count;i++) {
        struct kui_games_entry before,after;const struct kui_games_metadata_entry *found=NULL;
        memset(&before,0x5a,sizeof(before));memset(&after,0xa5,sizeof(after));
        require(old_decode_record(checked,i,&before));
        name_checks=0;
        require(decode_record_edit(current,i,&after,&found));
        require(!name_checks);
        require(!memcmp(&before,&after,sizeof(before)));
        require(found==(edits?kui_games_metadata_find(edits,before.path,""):NULL));
        ++compared.rows;
    }
    struct kui_games_entry none;
    require(!decode_record(current,current->count,&none) && !decode_record(current,UINT_MAX,&none));
}
/* Make one catalogue the menu's current folder; its caches travel with it. */
static struct library *selected;
static void select_library(struct library *lib) {
    if(selected)*selected=saved;
    if(lib)saved=*lib;
    else memset(&saved,0,sizeof(saved));
    selected=lib;
}
/* One view of the Games page on both catalogues: every page of it, and the
 * row list that a letter jump, a letter step and a name lookup walk. */
static void view_same(struct library *checked,struct library *current,const char *group,const struct kui_games_query *query) {
    static struct kui_games_page before,after;
    ++compared.views;
    for(unsigned offset=0;;offset+=KUI_GAMES_ROWS) {
        memset(&before,0,sizeof(before));memset(&after,0,sizeof(after));
        select_library(checked);name_checks=0;
        bool was=fill_page_query(group,offset,query,&before,NULL);
        require(name_checks || !before.count);
        select_library(current);name_checks=0;
        bool now=fill_page_query(group,offset,query,&after,NULL);
        require(!name_checks);
        select_library(NULL);
        require(was==now && !memcmp(&before,&after,sizeof(before)));
        require(checked->query_ready==current->query_ready && checked->query_count==current->query_count);
        if(now)require(!memcmp(checked->query_display,current->query_display,current->query_count*sizeof(*current->query_display)));
        ++compared.pages;compared.page_rows+=after.count;
        if(!now || !after.has_more)break;
    }
}
/* Favourites and play times on ordinary rows, on disc sets and on single
 * members of sets, with ties. */
static void activity_table(const struct library *lib) {
    memset(activity,0,sizeof(*activity));
    for(unsigned at=roll(3);at<lib->display_count && activity->count<KUI_GAMES_ACTIVITY_CAP;at+=1u+roll(lib->display_count/60u+2u)) {
        unsigned index=lib->display[at],g=active_group(lib,index);struct kui_games_entry row;
        require(decode_record(lib,index,&row));
        struct kui_games_activity_entry *e=&activity->entries[activity->count];
        memset(e,0,sizeof(*e));
        if(row.directory || row.disabled)continue;
        if(!(g && roll(3)?kui_games_activity_key(e,lib->root,lib->groups[g-1u].key):kui_games_activity_key(e,row.path,"")))continue;
        bool repeated=false;
        for(unsigned i=0;i<activity->count;i++)
            repeated|=!strcmp(activity->entries[i].path,e->path) && !strcmp(activity->entries[i].group,e->group);
        if(repeated) {memset(e,0,sizeof(*e));continue;}
        e->favorite=roll(3)!=0;e->played=e->favorite && roll(3)?0u:1u+roll(40);
        if(e->played>activity->clock)activity->clock=e->played;
        ++activity->count;
    }
}
static void pages_same(struct library *checked,struct library *current) {
    static const char *const texts[]={"","a","taxi","disc","(usa)","zzqq","\xc3\xa9"};
    struct kui_games_query query;
    for(unsigned t=0;t<sizeof(texts)/sizeof(texts[0]);t++) {
        kui_games_query_default(&query);strcpy(query.text,texts[t]);view_same(checked,current,"",&query);
    }
    for(unsigned region=KUI_GAMES_REGION_JAPAN;region<KUI_GAMES_REGION_COUNT;region++) {
        kui_games_query_default(&query);query.region=region;view_same(checked,current,"",&query);
    }
    for(unsigned disc=1;disc<=3u;disc++) {
        kui_games_query_default(&query);query.disc=disc;
        if(disc==2u)strcpy(query.text,"a");
        view_same(checked,current,"",&query);
    }
    for(unsigned filter=KUI_GAMES_FILTER_FAVORITES;filter<KUI_GAMES_FILTER_COUNT;filter++) {
        kui_games_query_default(&query);query.activity=filter;view_same(checked,current,"",&query);
        strcpy(query.text,"a");view_same(checked,current,"",&query);
        query.text[0]=0;query.region=KUI_GAMES_REGION_USA;view_same(checked,current,"",&query);
    }
    /* Disc choosers, and a set that no longer exists. */
    unsigned sets=0;
    for(unsigned g=0;g<current->group_count && sets<24u;g++)if(current->groups[g].valid) {
        char key[33];strcpy(key,current->groups[g].key);
        kui_games_query_default(&query);view_same(checked,current,key,&query);
        if(!(sets++%4u)) {query.disc=1;view_same(checked,current,key,&query);}
    }
    kui_games_query_default(&query);view_same(checked,current,"0123456789abcdef0123456789abcdef",&query);
}
/* The menu's reads of one admitted catalogue against the same catalogue
 * with the complete record check on every read. */
static void reads_same(const uint8_t *wire,size_t bytes) {
    uint32_t keep=seed_state;
    struct library checked,current;admit_checked(&checked,wire,bytes);admit(&current,wire,bytes,false);
    same_library(&checked,&current);require(checked.media_groups==current.media_groups);
    for(unsigned i=0;i<current.count;i++)require(checked.members[i].duplicate==current.members[i].duplicate);
    for(unsigned g=0;g<current.group_count;g++)require(checked.groups[g].media_slot==current.groups[g].media_slot);
    rows_same(&checked,&current);
    activity_table(&current);
    pages_same(&checked,&current);
    library_free(&checked);library_free(&current);
    seed_state=keep;
}
/* Edits that change what a row shows besides its title. */
static void reads_same_edited(const uint8_t *wire,size_t bytes) {
    struct kui_games_metadata *plain=malloc(sizeof(*plain));require(plain);*plain=*edits;
    for(unsigned i=0;i<edits->count;i++) {
        struct kui_games_metadata_entry *e=&edits->entries[i];
        if(!(i%3u))strcpy(e->region,i%2u?"E":"JU");
        if(!(i%4u))e->disc=1u+i%3u;
        if(!(i%5u))strcpy(e->edit.cover_path,"/KUI/art/custom.png");
        if(!(i%7u))e->edit.alias[0]=0;
    }
    reads_same(wire,bytes);
    *edits=*plain;free(plain);
}
static void catalogue_check(enum mode mode,unsigned limit,uint32_t seed) {
    unsigned count=generate(mode,limit,seed);size_t bytes=0;uint8_t *wire=encode(count,ROOT,7,&bytes);
    /* Reads with no edits table and with an empty one. */
    struct kui_games_metadata *table=edits;
    memset(edits,0,sizeof(*edits));edits=NULL;reads_same(wire,bytes);edits=table;reads_same(wire,bytes);
    memset(edits,0,sizeof(*edits));alias_records(count,mode==SHORT_NAMES?7u:13u);
    struct library previous,current;
    admit(&previous,wire,bytes,true);admit(&current,wire,bytes,false);same_library(&previous,&current);
    unsigned record_aliases=edits->count;alias_groups(&previous,count);
    library_free(&previous);library_free(&current);
    admit(&previous,wire,bytes,true);admit(&current,wire,bytes,false);same_library(&previous,&current);
    reads_same_edited(wire,bytes);
    /* Without the key table the sort decodes rows on every comparison. */
    struct library fallback;refuse('m',1,count*sizeof(struct display_key),1);admit(&fallback,wire,bytes,false);
    require(fault.hit || current.display_count<2u);refuse(0,0,0,0);same_library(&previous,&fallback);library_free(&fallback);
    unsigned valid=0,metadata=0,labelled=0;
    for(unsigned g=0;g<current.group_count;g++)if(current.groups[g].valid) {
        ++valid;metadata+=current.groups[g].metadata;labelled+=current.groups[g].label_set!=0;
    }
    /* A saved edit re-sorts the admitted catalogue in place. */
    library_free(&saved);saved=current;memset(&current,0,sizeof(current));
    for(unsigned i=0;i<edits->count;i++) {
        unsigned pick=roll(4);
        if(!pick)edits->entries[i].edit.alias[0]=0;
        else if(pick==1)alias_text(edits->entries[i].edit.alias,count);
    }
    if(seed&1u)refuse('m',1,count*sizeof(struct display_key),1);
    edits_changed();
    require(!(seed&1u) || fault.hit || saved.display_count<2u);refuse(0,0,0,0);
    old_sorting=&previous;qsort(previous.display,previous.display_count,sizeof(*previous.display),old_display_order);old_sorting=NULL;
    same_library(&previous,&saved);
    printf("PASS order %s %u records: %u rows, %u valid groups (%u proven, %u set-labelled), %u record and %u group aliases, re-sort after edits\n",
        mode==MIXED?"mixed":mode==SHORT_NAMES?"short-names":mode==GROUP_HEAVY?"group-heavy":"scattered",count,saved.display_count,valid,metadata,labelled,
        record_aliases,edits->count-record_aliases);
    library_free(&previous);library_free(&saved);free(wire);
}

/* Slot files for the cold-load matrix: catalogue sources of unequal sizes. */
static uint8_t *sources[3];
static size_t source_bytes[3];
static unsigned source_count[3];
static void slot_clear(unsigned slot) {free(slots[slot].data);memset(&slots[slot],0,sizeof(slots[slot]));}
static void slot_copy(unsigned slot,unsigned source,uint64_t sequence) {
    slot_clear(slot);struct slot_file *s=&slots[slot];
    s->data=malloc(source_bytes[source]);require(s->data);memcpy(s->data,sources[source],source_bytes[source]);
    s->size=source_bytes[source];s->present=true;
    put64(s->data+16,sequence);put32(s->data+72,kui_crc32(0,s->data,72));
}
static void slot_reseal(unsigned slot) {
    struct slot_file *s=&slots[slot];
    put32(s->data+68,kui_crc32(0,s->data+LIBRARY_HEADER,s->size-LIBRARY_HEADER));put32(s->data+72,kui_crc32(0,s->data,72));
}
static void older_a_newer_b(void) {slot_copy(0,0,4);slot_copy(1,1,5);}
static void none(void) {slot_clear(0);slot_clear(1);}
static void only_a(void) {slot_copy(0,0,1);slot_clear(1);}
static void only_b(void) {slot_clear(0);slot_copy(1,1,1);}
static void a_newer(void) {slot_copy(0,0,5);slot_copy(1,1,4);}
static void equal_sequence(void) {slot_copy(0,0,3);slot_copy(1,1,3);}
static void newer_magic(void) {older_a_newer_b();memcpy(slots[1].data,"BROKEN!!",8);}
static void newer_pending(void) {older_a_newer_b();memcpy(slots[1].data,"KUIGTMP2",8);put32(slots[1].data+72,kui_crc32(0,slots[1].data,72));}
static void newer_body(void) {older_a_newer_b();slots[1].data[slots[1].size-1u]^=0x5a;}
static void newer_record(void) {older_a_newer_b();slots[1].data[LIBRARY_HEADER+strlen(ROOT)+RECORD_HEADER]='?';slot_reseal(1);}
static void newer_truncated(void) {older_a_newer_b();slots[1].size-=100u;}
static void newer_headerless(void) {older_a_newer_b();slots[1].size=50u;}
static void newer_oversized(void) {older_a_newer_b();slots[1].reported=LIBRARY_MAX_BYTES+1u;}
static void newer_other_root(void) {slot_copy(0,0,4);slot_copy(1,2,5);}
static void newer_other_epoch(void) {older_a_newer_b();put64(slots[1].data+24,generation+1u);slot_reseal(1);}
static void older_corrupt(void) {older_a_newer_b();memcpy(slots[0].data,"BROKEN!!",8);}
static void both_damaged(void) {newer_pending();slots[0].data[slots[0].size-1u]^=0x5a;}
static void other_volume(void) {only_b();slots[1].data[40]^=1u;slot_reseal(1);}
static void open_error_a(void) {older_a_newer_b();slots[0].open_result=FR_DISK_ERR;}
static void open_error_b(void) {older_a_newer_b();slots[1].open_result=FR_INT_ERR;}
static void header_read_error(void) {older_a_newer_b();slots[0].bad_from=1;}
static void newer_read_error(void) {older_a_newer_b();slots[1].bad_from=4096;}
static void newer_short_read(void) {older_a_newer_b();slots[1].short_from=4096;}
static void close_error(void) {older_a_newer_b();slots[1].close_result=FR_DISK_ERR;}
static void fallback_read_error(void) {newer_body();slots[0].bad_from=4096;}
static void older_read_error(void) {older_a_newer_b();slots[0].bad_from=4096;}
static void damaged_read_error(void) {older_corrupt();slots[0].bad_from=4096;}
static void cancel_before(void) {older_a_newer_b();io.cancelled=true;}
static void cancel_during(void) {older_a_newer_b();io.cancel_after=2u*LIBRARY_HEADER+1u;}
static void newer_memory(void) {older_a_newer_b();refuse('m',1,source_bytes[1],1);}
static void older_memory(void) {older_a_newer_b();refuse('m',1,source_bytes[0],1);}
static void offsets_memory(void) {only_b();refuse('c',source_count[1],sizeof(uint32_t),1);}
static void groups_memory(void) {older_a_newer_b();refuse('c',source_count[1],sizeof(struct library_group),1);}

struct outcome {enum load_result result;struct library lib;unsigned opens,reads;size_t bytes;};
static void run(void (*setup)(void),bool previous,struct outcome *out) {
    memset(&io,0,sizeof(io));refuse(0,0,0,0);setup();memset(&out->lib,0,sizeof(out->lib));
    out->result=previous?old_library_load(&out->lib,ROOT,volume_id,generation,cancel):
        library_load(&out->lib,ROOT,volume_id,generation,cancel);
    require(!io.open_files && (out->result==LOAD_OK)==(out->lib.wire!=NULL));
    out->opens=io.opens;out->reads=io.reads;out->bytes=io.bytes;
}
static const char *result_name(enum load_result result) {return result==LOAD_OK?"ok":result==LOAD_MISSING?"missing":"error";}
/* before/after: the previous and current results; slot: the current choice. */
static void load_case(const char *name,void (*setup)(void),enum load_result before,enum load_result after,unsigned slot) {
    struct outcome previous,current;run(setup,true,&previous);run(setup,false,&current);
    require(previous.result==before && current.result==after);
    if(after==LOAD_OK)require(current.lib.slot==slot);
    if(before==LOAD_OK && after==LOAD_OK)same_library(&previous.lib,&current.lib);
    printf("PASS load %s: previous %s after %u opens/%u reads/%zu bytes; current %s",name,result_name(before),
        previous.opens,previous.reads,previous.bytes,result_name(after));
    if(after==LOAD_OK)printf(" slot %c",slot?'b':'a');
    printf(" after %u opens/%u reads/%zu bytes\n",current.opens,current.reads,current.bytes);
    library_free(&previous.lib);library_free(&current.lib);
}
static void read_volume(const char *name,void (*setup)(void),size_t expected) {
    struct outcome previous,current;run(setup,true,&previous);run(setup,false,&current);
    require(previous.result==LOAD_OK && current.result==LOAD_OK && current.bytes==expected);
    printf("EVIDENCE %s: previous load read %zu bytes in %u reads/%u opens; current %zu bytes in %u reads/%u opens\n",
        name,previous.bytes,previous.reads,previous.opens,current.bytes,current.reads,current.opens);
    library_free(&previous.lib);library_free(&current.lib);
}
static void load_checks(void) {
    static const uint32_t seeds[]={101,102,103};
    for(unsigned i=0;i<3;i++) {
        source_count[i]=generate(MIXED,40u+i,seeds[i]);
        sources[i]=encode(source_count[i],i==2?"/Other":ROOT,1,&source_bytes[i]);
    }
    require(source_bytes[0]!=source_bytes[1]);
    memset(edits,0,sizeof(*edits));alias_records(source_count[2],5);
    load_case("none",none,LOAD_MISSING,LOAD_MISSING,0);
    load_case("only-a",only_a,LOAD_OK,LOAD_OK,0);
    load_case("only-b",only_b,LOAD_OK,LOAD_OK,1);
    load_case("a-newer",a_newer,LOAD_OK,LOAD_OK,0);
    load_case("b-newer",older_a_newer_b,LOAD_OK,LOAD_OK,1);
    load_case("equal-sequence",equal_sequence,LOAD_OK,LOAD_OK,0);
    load_case("newer-bad-magic",newer_magic,LOAD_OK,LOAD_OK,0);
    load_case("newer-pending",newer_pending,LOAD_OK,LOAD_OK,0);
    load_case("newer-body-crc",newer_body,LOAD_OK,LOAD_OK,0);
    load_case("newer-bad-record",newer_record,LOAD_OK,LOAD_OK,0);
    load_case("newer-truncated",newer_truncated,LOAD_OK,LOAD_OK,0);
    load_case("newer-headerless",newer_headerless,LOAD_OK,LOAD_OK,0);
    load_case("newer-oversized",newer_oversized,LOAD_OK,LOAD_OK,0);
    load_case("newer-other-root",newer_other_root,LOAD_OK,LOAD_OK,0);
    load_case("newer-other-epoch",newer_other_epoch,LOAD_OK,LOAD_OK,0);
    load_case("older-corrupt",older_corrupt,LOAD_OK,LOAD_OK,1);
    load_case("both-damaged",both_damaged,LOAD_MISSING,LOAD_MISSING,0);
    load_case("other-volume",other_volume,LOAD_MISSING,LOAD_MISSING,0);
    load_case("open-error-a",open_error_a,LOAD_ERROR,LOAD_ERROR,0);
    load_case("open-error-b",open_error_b,LOAD_ERROR,LOAD_ERROR,0);
    load_case("header-read-error",header_read_error,LOAD_ERROR,LOAD_ERROR,0);
    load_case("newer-read-error",newer_read_error,LOAD_ERROR,LOAD_ERROR,0);
    load_case("newer-short-read",newer_short_read,LOAD_ERROR,LOAD_ERROR,0);
    load_case("close-error",close_error,LOAD_ERROR,LOAD_ERROR,0);
    load_case("fallback-read-error",fallback_read_error,LOAD_ERROR,LOAD_ERROR,0);
    load_case("cancel-before",cancel_before,LOAD_ERROR,LOAD_ERROR,0);
    load_case("cancel-during",cancel_during,LOAD_ERROR,LOAD_ERROR,0);
    load_case("newer-memory",newer_memory,LOAD_ERROR,LOAD_ERROR,0);
    load_case("offsets-memory",offsets_memory,LOAD_ERROR,LOAD_ERROR,0);
    load_case("groups-memory",groups_memory,LOAD_ERROR,LOAD_ERROR,0);
    /* Intended difference: the header-first load no longer reads an older
     * slot behind a valid newer one, nor anything after a refused header,
     * so faults confined to those bytes no longer fail the load. */
    load_case("older-read-error",older_read_error,LOAD_ERROR,LOAD_OK,1);
    load_case("damaged-read-error",damaged_read_error,LOAD_ERROR,LOAD_OK,1);
    load_case("older-memory",older_memory,LOAD_ERROR,LOAD_OK,1);
    /* Two fixed headers, then complete slots newest first. */
    read_volume("b-newer",older_a_newer_b,2u*LIBRARY_HEADER+source_bytes[1]);
    read_volume("a-newer",a_newer,2u*LIBRARY_HEADER+source_bytes[0]);
    read_volume("newer-bad-magic",newer_magic,2u*LIBRARY_HEADER+source_bytes[0]);
    read_volume("newer-body-crc",newer_body,2u*LIBRARY_HEADER+source_bytes[1]+source_bytes[0]);
    slot_clear(0);slot_clear(1);
    for(unsigned i=0;i<3;i++)free(sources[i]);
}
/* The representative is Disc 2. Conflicting IP data must prevent sharing
 * even in a filename-only set that the user can still open in the browser. */
static void test_media_family(void) {
    struct library lib;
    for(unsigned mode=0;mode<11;mode++) {
        memset(records,0,2*sizeof(*records));
        as_file(&records[0],"Regional Set Disc 2");
        as_file(&records[1],mode==4 ? "Regional Set Disc 3" : "Regional Set Disc 1");
        prove(&records[0],2,3,1,1,mode==1 ? "J" : "E","REGIONAL SET");
        prove(&records[1],mode==2 || mode==4 ? 3 : 1,3,1,mode==3 ? 2 : 1,"E","REGIONAL SET");
        if(mode==5) strcpy(records[1].region,"U");
        if(mode==6) memset(&records[1].evidence,0,sizeof(records[1].evidence));
        if(mode>=7) {
            strcpy(records[0].evidence.product,mode==10?"KUI-9999":"MK-5105250");
            strcpy(records[1].evidence.product,"MK-51052");
            strcpy(records[0].evidence.region,"E");strcpy(records[1].evidence.region,"E");
            strcpy(records[0].evidence.title,mode==8?"Skies of Arcadia Disc 2":
                mode==9?"Skies of Arcadia Passport":"Skies of Arcadia");
            strcpy(records[1].evidence.title,"Skies of Arcadia");
        }
        size_t bytes;
        uint8_t *wire=encode(2,ROOT,1,&bytes);
        admit(&lib,wire,bytes,false);
        require(lib.display_count==1 && lib.groups[0].valid && lib.groups[0].representative==0);
        const char *key=media_key_for_group(&lib,lib.groups);
        if(!mode || mode==7 || mode==8) {
            char expected[33];
            require(kui_games_media_key(records[1].path,expected) && !strcmp(key,expected));
        } else require(!*key);
        require(media_key_for_group(&lib,lib.groups)==key);
        library_free(&lib);free(wire);
    }
}
/* Playing every game in display order reverses the whole Recent list.
 * Include a tied pair on the next scan and cross the low 32-bit boundary. */
static void test_region_rows(void) {
    struct library lib;
    unsigned count=0;
    for(unsigned i=0;i<13;i++) {
        char name[32];snprintf(name,sizeof(name),"Game %02u",i);
        struct record *r=add(&count);as_file(r,name);
        strcpy(r->title,name);
        strcpy(r->region,"U");
    }
    strcpy(records[7].title,"TOY COMMANDER");
    strcpy(records[8].title,"toy commander");
    strcpy(records[8].region,"E");
    strcpy(records[11].title,"Toy Commander (Japan)");
    strcpy(records[11].region,"J");
    strcpy(records[12].title,"Unique");
    size_t bytes;
    uint8_t *wire=encode(count,ROOT,7,&bytes);
    admit(&lib,wire,bytes,false);free(wire);
    for(unsigned i=0;i<count;i++) {
        struct kui_games_entry row;
        require(lib.display[i]==i && decode_record(&lib,i,&row));
        require(lib.members[i].duplicate==(i==7 || i==8 || i==11));
        require(!strcmp(row.path,records[i].path) && !strcmp(row.title,records[i].title));
        require(row_region(&row)==(i==8?KUI_GAMES_REGION_EUROPE:i==11?KUI_GAMES_REGION_JAPAN:KUI_GAMES_REGION_USA));
    }
    struct kui_games_entry row={.region="JUE",.path=ROOT "/Game (Europe)/disc.gdi"};
    require(row_region(&row)==KUI_GAMES_REGION_EUROPE);
    strcpy(row.path,ROOT "/Game (USA)/Game (Japan).gdi");require(!row_region(&row));
    strcpy(row.path,ROOT "/Game/Palace.gdi");require(!row_region(&row));
    strcpy(row.region,"");strcpy(row.path,ROOT "/Game [NTSC-J].gdi");
    require(row_region(&row)==KUI_GAMES_REGION_JAPAN);
    strcpy(row.region,"UE");require(!row_region(&row));
    library_free(&lib);
    puts("PASS duplicate cached titles across pages, nonadjacent rows and explicit territory tags");
}
static void test_recent_order(void) {
    const unsigned cap=KUI_GAMES_ACTIVITY_CAP;
    unsigned count=0;
    for(unsigned i=0;i<cap;i++) {
        char name[32];
        snprintf(name,sizeof(name),"Recent %03u",i);
        as_file(add(&count),name);
    }
    size_t bytes;
    uint8_t *wire=encode(count,ROOT,7,&bytes);
    admit(&saved,wire,bytes,false);
    free(wire);
    require(saved.display_count==cap);
    activity=calloc(1,sizeof(*activity));require(activity);
    activity->count=cap;
    for(unsigned i=0;i<cap;i++) {
        struct kui_games_entry row;
        require(decode_record(&saved,saved.display[i],&row));
        struct kui_games_activity_entry *entry=&activity->entries[i];
        require(kui_games_activity_key(entry,row.path,""));
        entry->played=(uint64_t)UINT32_MAX-cap/2u+i;
        entry->favorite=(i%2u)==0;
        activity->clock=entry->played;
    }
    activity_lookups=0;
    activity_lists();
    require(saved.filtered_count[0]==cap/2u && saved.filtered_count[1]==cap);
    for(unsigned i=0;i<cap;i++) {
        require(saved.filtered[1][i]==saved.display[cap-1u-i]);
        if(i%2u==0)require(saved.filtered[0][i/2u]==saved.display[i]);
    }
    activity_lists();
    printf("Recent: %u lookups for %u played games and a cached revisit\n",activity_lookups,cap);
    require(activity_lookups==cap);
    saved.filtered_ready=false;
    activity->entries[cap-2u].played=activity->clock;
    activity->entries[0].played=0;
    activity_lists();
    require(saved.filtered_count[0]==cap/2u && saved.filtered_count[1]==cap-1u);
    require(saved.filtered[1][0]==saved.display[cap-2u] && saved.filtered[1][1]==saved.display[cap-1u]);
    require(activity_lookups==2u*cap);
    library_free(&saved);
    free(activity);activity=NULL;
}
/* Catalogues saved by earlier builds read back the same way. */
static void legacy_check(unsigned version,unsigned limit,uint32_t seed) {
    unsigned count=generate(MIXED,limit,seed);size_t bytes=0;uint8_t *wire=encode_legacy(version,count,ROOT,7,&bytes);
    memset(edits,0,sizeof(*edits));
    struct library previous,current;
    admit(&previous,wire,bytes,true);admit(&current,wire,bytes,false);same_library(&previous,&current);
    require(current.version==version);
    library_free(&previous);library_free(&current);
    reads_same(wire,bytes);
    alias_records(count,9u);reads_same_edited(wire,bytes);
    printf("PASS version %u layout, %u records: every row and page reads as the complete check decodes it\n",version,count);
    free(wire);
}

/* Damaged catalogues. Each case changes one thing in a small catalogue and,
 * unless the case is about them, repairs the size field and both checksums,
 * so only the record and structure checks can refuse it. */
enum {PLAIN,PAIRED,TITLED,FOLDER,DISABLED,PROVEN,PROVEN_TWO,LAST,DAMAGE_ROWS};
static unsigned damage_records(void) {
    unsigned count=0;struct record *r;
    as_file(add(&count),"Alpha");
    r=add(&count);as_file(r,"Beta");strcpy(r->variant,ROOT "/Beta-2048/disc.gdi");
    r=add(&count);as_file(r,"Gamma");strcpy(r->title,"GAMMA QUEST");strcpy(r->region,"JUE");
    r=add(&count);strcpy(r->name,"Shelf");strcpy(r->path,ROOT "/Shelf");r->directory=true;
    r=add(&count);strcpy(r->name,"Broken");r->disabled=true;
    r=add(&count);as_file(r,"Delta");prove(r,1,2,1234,1,"JUE","DELTA FORCE");
    r=add(&count);as_file(r,"Delta (2)");prove(r,2,2,1234,1,"JUE","DELTA FORCE");
    as_file(add(&count),"Omega");
    require(count==DAMAGE_ROWS);return count;
}
struct damaged {uint8_t *wire;size_t bytes;const uint32_t *offsets;unsigned header;};
static uint8_t *damaged_record(const struct damaged *d,unsigned row) {return d->wire+d->offsets[row];}
static uint8_t *damaged_field(const struct damaged *d,unsigned row,unsigned field) {
    uint8_t *record=damaged_record(d,row),*value=record+d->header;
    for(unsigned i=0;i<field;i++)value+=get16(record+2u*i);
    return value;
}
/* Replace remove bytes at value with insert bytes: content, or fill. Rows
 * after the change move, so a case splices once, in the row it damages. */
static void damaged_splice(struct damaged *d,const uint8_t *value,size_t remove,size_t insert,const void *content,int fill) {
    size_t at=(size_t)(value-d->wire),tail=d->bytes-at-remove;
    uint8_t *wire=malloc(d->bytes-remove+insert);require(wire);
    memcpy(wire,d->wire,at);
    if(content)memcpy(wire+at,content,insert);else memset(wire+at,fill,insert);
    memcpy(wire+at+insert,d->wire+at+remove,tail);
    free(d->wire);d->wire=wire;d->bytes=d->bytes-remove+insert;
}
/* Grow a field to exactly bytes, the size of the buffer it is copied into. */
static void damaged_fill(struct damaged *d,unsigned row,unsigned field,unsigned bytes) {
    unsigned old=get16(damaged_record(d,row)+2u*field);require(old<bytes);
    damaged_splice(d,damaged_field(d,row,field)+old,0,bytes-old,NULL,'a');
    put16(damaged_record(d,row)+2u*field,bytes);
}
static void damaged_seal(struct damaged *d) {
    put32(d->wire+12,(uint32_t)d->bytes);
    put32(d->wire+68,kui_crc32(0,d->wire+LIBRARY_HEADER,d->bytes-LIBRARY_HEADER));put32(d->wire+72,kui_crc32(0,d->wire,72));
}
/* The IP field block that ends a version 4 record. */
static uint8_t *damaged_evidence(const struct damaged *d,unsigned row) {return damaged_field(d,row,5);}
/* NULL after the last case. row: the damaged row, when one row is. */
static const char *damage(unsigned kind,struct damaged *d,unsigned *row,bool *seal) {
    uint8_t *w=d->wire;unsigned n;char copy[KUI_GAMES_FILE_CAP];
    switch(kind) {
    case 0:*row=PLAIN;put16(damaged_record(d,PLAIN),get16(damaged_record(d,PLAIN))+1u);return "name one byte longer than stored";
    case 1:*row=TITLED;put16(damaged_record(d,TITLED)+6,0xffffu);return "title length past the end of the file";
    case 2:*row=PLAIN;damaged_fill(d,PLAIN,0,KUI_DEST_NAME_CAP);return "name as long as its buffer";
    case 3:*row=PLAIN;damaged_fill(d,PLAIN,1,KUI_GAMES_FILE_CAP);return "image path as long as its buffer";
    case 4:*row=PAIRED;damaged_fill(d,PAIRED,2,KUI_GAMES_FILE_CAP);return "2048 path as long as its buffer";
    case 5:*row=TITLED;damaged_fill(d,TITLED,3,KUI_COVER_TITLE_CAP);return "title as long as its buffer";
    case 6:*row=TITLED;damaged_fill(d,TITLED,4,9);return "region as long as its buffer";
    case 7:*row=LAST;damaged_field(d,LAST,0)[0]='?';return "name with a reserved character";
    case 8:*row=LAST;damaged_field(d,LAST,0)[4]='.';return "name ending in a dot";
    case 9:*row=PLAIN;damaged_field(d,PLAIN,0)[2]=0;return "name with a NUL inside";
    case 10:*row=PLAIN;damaged_field(d,PLAIN,1)[9]=0;return "image path with a NUL inside";
    case 11:*row=LAST;damaged_splice(d,damaged_field(d,LAST,0),5,2,"..",0);put16(damaged_record(d,LAST),2);return "name that is a parent reference";
    case 12:*row=PLAIN;damaged_field(d,PLAIN,1)[1]='X';return "image path outside the catalogue folder";
    case 13:*row=PLAIN;damaged_field(d,PLAIN,1)[7]='/';return "image path with an empty folder name";
    case 14:*row=PLAIN;n=get16(damaged_record(d,PLAIN)+2);damaged_field(d,PLAIN,1)[n-1u]='/';return "image path ending in a slash";
    case 15:*row=FOLDER;damaged_field(d,FOLDER,1)[7]='/';return "folder path that is not normalised";
    case 16:*row=FOLDER;damaged_splice(d,damaged_field(d,FOLDER,1)+7,5,2,"..",0);put16(damaged_record(d,FOLDER)+2,9);return "folder path through a parent reference";
    case 17:*row=PLAIN;n=get16(damaged_record(d,PLAIN)+2);damaged_splice(d,damaged_field(d,PLAIN,1),n,0,NULL,0);put16(damaged_record(d,PLAIN)+2,0);return "enabled row without a path";
    case 18:*row=PLAIN;damaged_record(d,PLAIN)[10]|=4u;return "unknown flag bit";
    case 19:*row=TITLED;damaged_record(d,TITLED)[13]=1;return "reserved record byte";
    case 20:*row=LAST;damaged_record(d,LAST)[15]=0x80;return "last reserved record byte";
    case 21:*row=PAIRED;damaged_record(d,PAIRED)[10]=1;return "2048 path on a folder row";
    case 22:*row=PAIRED;damaged_record(d,PAIRED)[10]=2;return "2048 path on a disabled row";
    case 23:*row=PAIRED;n=get16(damaged_record(d,PAIRED)+2);memcpy(copy,damaged_field(d,PAIRED,1),n);
        damaged_splice(d,damaged_field(d,PAIRED,2),get16(damaged_record(d,PAIRED)+4),n,copy,0);put16(damaged_record(d,PAIRED)+4,n);
        return "2048 path equal to the image path";
    case 24:*row=PAIRED;damaged_field(d,PAIRED,2)[1]='X';return "2048 path outside the catalogue folder";
    case 25:*row=TITLED;damaged_field(d,TITLED,3)[3]=0x1f;return "control character in the title";
    case 26:*row=TITLED;damaged_field(d,TITLED,3)[0]=0x7f;return "DEL in the title";
    case 27:*row=TITLED;damaged_field(d,TITLED,4)[1]=0x80;return "region byte outside ASCII";
    case 28:*row=TITLED;damaged_field(d,TITLED,4)[0]=9;return "control character in the region";
    case 29:*row=PLAIN;damaged_record(d,PLAIN)[12]=2;return "disc total without a disc number";
    case 30:*row=LAST;damaged_evidence(d,LAST)[40]='x';return "IP fields without a disc number";
    case 31:*row=PROVEN;damaged_record(d,PROVEN)[11]=3;return "disc number above its set's total";
    case 32:*row=PROVEN_TWO;damaged_record(d,PROVEN_TWO)[11]=1;damaged_record(d,PROVEN_TWO)[12]=1;return "set of one disc";
    case 33:*row=PROVEN;damaged_record(d,PROVEN)[12]=10;return "set of ten discs";
    case 34:*row=PROVEN;memset(damaged_evidence(d,PROVEN),'A',11);return "IP product without a terminator";
    case 35:*row=PROVEN;damaged_evidence(d,PROVEN)[10]='x';return "byte after an IP field's terminator";
    case 36:*row=PROVEN;memcpy(damaged_evidence(d,PROVEN),"MK-ABCDE",8);return "IP product without a digit";
    case 37:*row=PROVEN;memset(damaged_evidence(d,PROVEN)+18,0,129);return "empty IP title";
    case 38:*row=PROVEN;damaged_evidence(d,PROVEN)[11]=' ';return "IP version starting with a space";
    case 39:*row=PROVEN_TWO;damaged_evidence(d,PROVEN_TWO)[147]=0x1f;return "control character in the IP region";
    case 40:d->bytes-=20u;return "last row cut short";
    case 41:d->bytes=d->offsets[LAST];return "last row missing";
    case 42:d->bytes=d->offsets[LAST]+8u;return "half a record header at the end";
    case 43:damaged_splice(d,w+d->bytes,0,16,NULL,0);return "bytes after the last row";
    case 44:put16(w+66,DAMAGE_ROWS-1u);return "one row fewer than the file holds";
    case 45:put16(w+66,DAMAGE_ROWS+1u);return "one row more than the file holds";
    case 46:put16(w+66,LIBRARY_ROWS+1u);return "more rows than a catalogue may hold";
    case 47:*seal=false;put32(w+12,(uint32_t)d->bytes+1u);put32(w+72,kui_crc32(0,w,72));return "size field one more than the file";
    case 48:*seal=false;w[d->bytes-1u]^=0x5a;return "body checksum";
    case 49:*seal=false;w[20]^=1u;return "header checksum";
    case 50:w[80]=1;return "reserved byte in the file header";
    case 51:w[LIBRARY_HEADER+1u]^=0x20;return "catalogue of another folder";
    case 52:put64(w+16,0);return "sequence zero";
    case 53:put64(w+24,generation+1u);return "generation of an earlier scan";
    case 54:w[40]^=1u;return "another card's identity";
    case 55:put32(w+8,5);return "unknown layout version";
    case 56:put32(w+8,3);return "layout version that disagrees with its magic";
    case 57:put16(w+64,(unsigned)strlen(ROOT)+1u);return "root length field";
    default:return NULL;
    }
}
static enum load_result load_slots(bool previous,struct library *lib) {
    memset(&io,0,sizeof(io));refuse(0,0,0,0);memset(lib,0,sizeof(*lib));
    enum load_result result=previous?old_library_load(lib,ROOT,volume_id,generation,cancel):
        library_load(lib,ROOT,volume_id,generation,cancel);
    require(!io.open_files && (result==LOAD_OK)==(lib->wire!=NULL));return result;
}
static void slot_set(unsigned slot,const uint8_t *data,size_t bytes) {
    slot_clear(slot);struct slot_file *s=&slots[slot];
    s->data=malloc(bytes);require(s->data);memcpy(s->data,data,bytes);s->size=bytes;s->present=true;
}
/* intact: the same catalogue undamaged, saved with a later sequence than 4. */
static void refused_everywhere(const uint8_t *intact,size_t intact_bytes,unsigned count,const struct damaged *d,unsigned row) {
    /* The frozen check and the current check both refuse the file. */
    struct library before={0},after={0};struct kui_games_entry entry;
    before.wire=malloc(d->bytes);after.wire=malloc(d->bytes);require(before.wire && after.wire);
    memcpy(before.wire,d->wire,d->bytes);memcpy(after.wire,d->wire,d->bytes);before.bytes=after.bytes=d->bytes;
    require(!old_library_validate(&before,ROOT,volume_id,generation) && !before.resource_error);
    require(!library_validate(&after,ROOT,volume_id,generation) && !after.resource_error);
    /* A refused file keeps the complete check on its rows. */
    if(row<DAMAGE_ROWS) {
        require(after.offsets && after.offsets[row] && !decode_record(&after,row,&entry));
        for(unsigned i=0;i<row;i++)require(decode_record(&after,i,&entry));
    }
    library_free(&before);library_free(&after);
    /* As the newer slot it is passed over for the older complete one, and
     * alone it is no catalogue. */
    for(unsigned previous=0;previous<2;previous++) {
        struct library lib;
        slot_set(0,intact,intact_bytes);put64(slots[0].data+16,4);put32(slots[0].data+72,kui_crc32(0,slots[0].data,72));
        slot_set(1,d->wire,d->bytes);
        require(load_slots(previous!=0,&lib)==LOAD_OK && lib.slot==0 && lib.count==count && lib.sequence==4);library_free(&lib);
        slot_clear(0);
        require(load_slots(previous!=0,&lib)==LOAD_MISSING);library_free(&lib);
        slot_clear(1);
    }
    /* An admitted catalogue whose bytes then change is refused when it is
     * checked again, and the damaged row no longer reads. */
    struct library again;admit(&again,intact,intact_bytes,false);
    free(again.wire);again.wire=malloc(d->bytes);require(again.wire);memcpy(again.wire,d->wire,d->bytes);again.bytes=d->bytes;
    free(again.offsets);again.offsets=NULL;
    require(!library_validate(&again,ROOT,volume_id,generation));
    if(row<DAMAGE_ROWS)require(again.offsets && again.offsets[row] && !decode_record(&again,row,&entry));
    library_free(&again);
}
static void damage_checks(void) {
    unsigned count=damage_records(),cases=0;size_t bytes=0;uint8_t *wire=encode(count,ROOT,9,&bytes);
    memset(edits,0,sizeof(*edits));
    struct library intact;admit(&intact,wire,bytes,false);
    reads_same(wire,bytes);
    for(unsigned kind=0;;kind++) {
        struct damaged d={malloc(bytes),bytes,intact.offsets,RECORD_HEADER};require(d.wire);memcpy(d.wire,wire,bytes);
        unsigned row=DAMAGE_ROWS;bool seal=true;
        const char *name=damage(kind,&d,&row,&seal);
        if(!name) {free(d.wire);break;}
        if(seal)damaged_seal(&d);
        refused_everywhere(wire,bytes,count,&d,row);
        printf("PASS refused: %s\n",name);
        free(d.wire);++cases;
    }
    library_free(&intact);free(wire);
    /* Earlier layouts: a version 3 record has no disc number byte and a
     * version 2 record ends four bytes sooner. */
    static const struct {unsigned version,row,field,at,value;bool header;const char *name;} legacy[]={
        {3,PROVEN,0,11,1,true,"version 3 record with a disc number byte"},
        {3,TITLED,4,0,0x80,false,"version 3 region byte outside ASCII"},
        {3,PLAIN,0,0,'?',false,"version 3 name with a reserved character"},
        {2,PLAIN,0,9,1,true,"version 2 reserved record byte"},
        {2,TITLED,3,0,0x1f,false,"version 2 control character in the title"},
        {2,LAST,1,1,'X',false,"version 2 image path outside the catalogue folder"}};
    for(unsigned i=0;i<sizeof(legacy)/sizeof(legacy[0]);i++) {
        count=damage_records();wire=encode_legacy(legacy[i].version,count,ROOT,9,&bytes);
        admit(&intact,wire,bytes,false);reads_same(wire,bytes);
        struct damaged d={malloc(bytes),bytes,intact.offsets,legacy[i].version==2u?12u:16u};require(d.wire);memcpy(d.wire,wire,bytes);
        (legacy[i].header?damaged_record(&d,legacy[i].row):damaged_field(&d,legacy[i].row,legacy[i].field))[legacy[i].at]=(uint8_t)legacy[i].value;
        damaged_seal(&d);
        refused_everywhere(wire,bytes,count,&d,legacy[i].row);
        printf("PASS refused: %s\n",legacy[i].name);
        free(d.wire);library_free(&intact);free(wire);++cases;
    }
    printf("PASS %u damaged catalogues refused by the check, by the loader and on a second check of an admitted catalogue\n",cases);
}
/* The publish step writes a file and reads all of it back. The reads now
 * come in large pieces, and every fault is still seen wherever it falls. */
static bool readback(const uint8_t *data,size_t bytes) {
    char path[96];library_path(path,ROOT,1);memset(&io,0,sizeof(io));
    bool ok=write_checked(path,data,bytes,cancel);
    require(!io.open_files);
    return ok;
}
#ifndef CHECK_READ_CHUNK
#define CHECK_READ_CHUNK 512u
#endif
static void readback_checks(void) {
    static const size_t sizes[]={0,1,64,511,512,513,4096,16384,32767,32768,32769,65536,100000,305000,LIBRARY_MAX_BYTES};
    uint8_t *data=malloc(LIBRARY_MAX_BYTES);require(data);
    seed_state=77;for(size_t i=0;i<LIBRARY_MAX_BYTES;i++)data[i]=(uint8_t)roll(256);
    unsigned cases=0,reads=0,sector_reads=0;
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++) {
        size_t bytes=sizes[i];
        /* Intact: accepted, in pieces of at least 16 KiB once the file is larger than a sector. */
        slot_clear(1);refuse(0,0,0,0);
        require(readback(data,bytes) && slots[1].size==bytes && (!bytes || !memcmp(slots[1].data,data,bytes)) && io.bytes==bytes);
        if(bytes>512u)require(io.reads<=(bytes+16383u)/16384u && io.largest_read<=65536u);
        else require(io.reads==(bytes?1u:0u));
        reads+=io.reads;sector_reads+=(unsigned)((bytes+511u)/512u);
        if(!bytes)continue;
        /* One changed byte anywhere is seen: first, last, and around the piece boundaries. */
        const size_t marks[]={0,bytes-1u,bytes/2u,511,512,16383,16384,32767,32768,65535,65536,bytes>600u?bytes-513u:0};
        for(unsigned m=0;m<sizeof(marks)/sizeof(marks[0]);m++)if(marks[m]<bytes) {
            slot_clear(1);slots[1].flip=true;slots[1].flip_at=marks[m];
            require(!readback(data,bytes));++cases;
        }
        /* A short read, a read error, a wrong size and a stop all fail it. */
        if(bytes>1u) {
            slot_clear(1);slots[1].short_from=bytes-1u;require(!readback(data,bytes) && io.reads);
            slot_clear(1);slots[1].bad_from=bytes-1u;require(!readback(data,bytes) && io.reads);
            cases+=2;
        }
        slot_clear(1);slots[1].reported=bytes+1u;require(!readback(data,bytes) && !io.reads);
        slot_clear(1);slots[1].close_result=FR_DISK_ERR;require(!readback(data,bytes));
        slot_clear(1);io.cancelled=false;
        {char path[96];library_path(path,ROOT,1);memset(&io,0,sizeof(io));io.cancel_after=1;
         require(!write_checked(path,data,bytes,cancel) && !io.open_files && (bytes<=CHECK_READ_CHUNK || io.bytes<bytes));}
        cases+=3;
        /* With no heap for the large piece it falls back to one sector at a time, with the same verdicts. */
        if(bytes>512u) {
            size_t piece=bytes<CHECK_READ_CHUNK?bytes:CHECK_READ_CHUNK;
            slot_clear(1);refuse('m',1,piece,1);
            require(readback(data,bytes) && fault.hit && io.reads==(bytes+511u)/512u && io.largest_read==512u);
            slot_clear(1);slots[1].flip=true;slots[1].flip_at=bytes-1u;refuse('m',1,piece,1);
            require(!readback(data,bytes) && fault.hit);
            refuse(0,0,0,0);cases+=2;
        }
    }
    slot_clear(1);free(data);
    printf("PASS publish readback: %u files read back in %u reads where one sector at a time takes %u; %u faulted readbacks refused\n",
        (unsigned)(sizeof(sizes)/sizeof(sizes[0])),reads,sector_reads,cases);
}
/* A scan appends one record per game. The list must be the same bytes as
 * one exact reallocation per row gives, with far fewer reallocations. */
static bool old_append_record(struct library *lib,const struct kui_games_entry *entry) {
    const char *strings[]={entry->name,entry->path,entry->variant_2048_path,entry->title,entry->region};size_t lengths[5],bytes=RECORD_HEADER+GROUP_EVIDENCE_BYTES;
    for(unsigned i=0;i<5;i++) {lengths[i]=strlen(strings[i]);bytes+=lengths[i];}
    if(bytes>LIBRARY_MAX_BYTES-lib->bytes)return false;
    uint8_t *next=realloc(lib->wire,lib->bytes+bytes);if(!next)return false;
    lib->wire=next;
    uint8_t *p=next+lib->bytes;memset(p,0,RECORD_HEADER);
    for(unsigned i=0;i<5;i++)put16(p+2*i,(unsigned)lengths[i]);
    p[10]=(uint8_t)((entry->directory?1u:0u)|(entry->disabled?2u:0u));p+=RECORD_HEADER;
    for(unsigned i=0;i<5;i++) {memcpy(p,strings[i],lengths[i]);p+=lengths[i];}
    memset(p,0,GROUP_EVIDENCE_BYTES);
    lib->bytes+=bytes;++lib->count;return true;
}
static void growth_start(struct library *lib) {
    memset(lib,0,sizeof(*lib));lib->version=4;strcpy(lib->root,ROOT);
    lib->bytes=LIBRARY_HEADER+strlen(ROOT);lib->wire=calloc(1,lib->bytes);require(lib->wire);
    memcpy(lib->wire+LIBRARY_HEADER,ROOT,strlen(ROOT));
}
static void growth_entry(struct kui_games_entry *entry,const struct record *r) {
    memset(entry,0,sizeof(*entry));strcpy(entry->name,r->name);strcpy(entry->path,r->path);strcpy(entry->variant_2048_path,r->variant);
    strcpy(entry->title,r->title);strcpy(entry->region,r->region);entry->directory=r->directory;entry->disabled=r->disabled;
}
static void growth_checks(void) {
    static const unsigned rows[]={0,1,2,30,300,1000,LIBRARY_ROWS};
    for(unsigned at=0;at<sizeof(rows)/sizeof(rows[0]);at++) {
        unsigned count=generate(MIXED,rows[at],600u+at);struct library lib,exact;growth_start(&lib);growth_start(&exact);
        memset(&grown,0,sizeof(grown));struct kui_games_entry entry;
        for(unsigned i=0;i<count;i++) {
            growth_entry(&entry,&records[i]);
            require(append_record(&lib,&entry) && old_append_record(&exact,&entry));
            require(lib.bytes==exact.bytes && lib.count==exact.count);
        }
        unsigned calls=grown.calls;
        require(calls<=16u && calls<=count);
        require(!memcmp(lib.wire,exact.wire,exact.bytes));
        wire_trim(&lib);
        require(!lib.reserved && lib.bytes==exact.bytes && !memcmp(lib.wire,exact.wire,exact.bytes));
        printf("PASS growth: %u rows, %lu bytes in %u reallocations, %lu bytes requested\n",count,(unsigned long)lib.bytes,calls,(unsigned long)grown.moved);
        library_free(&lib);library_free(&exact);
    }
    /* Short of memory for the spare room, exactly this row is still added;
     * short of memory for the row, nothing changes. */
    unsigned count=generate(MIXED,300,640);struct library lib,exact;growth_start(&lib);growth_start(&exact);struct kui_games_entry entry;
    for(unsigned i=0;i<count;i++) {
        growth_entry(&entry,&records[i]);size_t before=exact.bytes;require(old_append_record(&exact,&entry));
        memset(&grown,0,sizeof(grown));grown.limit=exact.bytes-1u;
        require(!append_record(&lib,&entry) && lib.count==i && lib.bytes==before && !memcmp(lib.wire,exact.wire,before));
        grown.limit=exact.bytes;require(append_record(&lib,&entry) && lib.reserved==lib.bytes);
    }
    require(lib.bytes==exact.bytes && !memcmp(lib.wire,exact.wire,exact.bytes));
    library_free(&lib);library_free(&exact);
    /* The size limit is where it was, and the buffer never passes it. */
    growth_start(&lib);growth_start(&exact);memset(&grown,0,sizeof(grown));
    memset(&entry,0,sizeof(entry));memset(entry.path,'x',sizeof(entry.path)-1u);memcpy(entry.path,ROOT "/",sizeof(ROOT));strcpy(entry.name,"Long");
    while(old_append_record(&exact,&entry))require(append_record(&lib,&entry) && lib.reserved<=LIBRARY_MAX_BYTES);
    require(!append_record(&lib,&entry) && lib.bytes==exact.bytes && lib.count==exact.count && !memcmp(lib.wire,exact.wire,exact.bytes));
    printf("PASS growth: %u refused spare rooms fall back to the exact size; the %u byte limit holds after %u rows and %u reallocations\n",
        count,LIBRARY_MAX_BYTES,lib.count,grown.calls);
    library_free(&lib);library_free(&exact);memset(&grown,0,sizeof(grown));
}
/* The all-pairs family search of the disc header step, before the names were
 * sorted once: frozen from the previous commit, only the names changed. */
static bool old_family_equal(const char *a,const char *b) {
    while(*a && *b) {
        unsigned char x=(unsigned char)*a++,y=(unsigned char)*b++;
        if(x=='_')x=' ';
        if(y=='_')y=' ';
        if(x>='A' && x<='Z')x+='a'-'A';
        if(y>='A' && y<='Z')y+='a'-'A';
        if(x!=y)return false;
        if(x==' ') {
            while(*a==' ' || *a=='_')++a;
            while(*b==' ' || *b=='_')++b;
        }
    }
    return !*a && !*b;
}
static bool old_build_group_evidence(struct library *lib,kui_log_fn log,kui_cancel_fn cancel,bool check_numbered) {
    struct old_family {char name[KUI_DEST_NAME_CAP];unsigned named_disc;};
    struct old_family *families=calloc(lib->count?lib->count:1u,sizeof(*families));
    lib->offsets=calloc(lib->count?lib->count:1u,sizeof(*lib->offsets));
    if(!families || !lib->offsets) {free(families);return false;}
    size_t at=LIBRARY_HEADER+strlen(lib->root);bool ok=true;
    for(unsigned i=0;i<lib->count;i++) {
        lib->offsets[i]=(uint32_t)at;at+=record_bytes(lib,lib->wire+at);
        struct kui_games_entry entry;
        if(!decode_record(lib,i,&entry)) {ok=false;break;}
        if(!entry.directory && !entry.disabled)
            (void)group_candidate_base(entry.name,families[i].name,&families[i].named_disc);
    }
    for(unsigned i=0;i<lib->count && ok;i++) {
        if(stopped(cancel)) {ok=false;break;}
        if(!families[i].name[0])continue;
        unsigned matches=0;bool unnumbered=false;
        for(unsigned j=0;j<lib->count;j++)if(families[j].name[0] && old_family_equal(families[i].name,families[j].name)) {
            ++matches;if(!families[j].named_disc)unnumbered=true;
        }
        /* Numbered sets already have a chooser. Only an explicit rescan
         * examines their headers for sharing media across a verified release. */
        if(matches<2u || (!unnumbered && !check_numbered))continue;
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
        for(unsigned j=0;j<i;j++)if(families[j].name[0] && old_family_equal(families[i].name,families[j].name)) {
            struct kui_games_group_evidence previous;if(!record_evidence(lib,j,&previous)) {ok=false;break;}
            if(!previous.disc || !kui_games_group_evidence_equal(&previous,&evidence)) {
                if(log)log("Disc grouping: %.72s: incomplete or differing release metadata; separate release bucket",families[i].name);
            } else if(previous.disc==evidence.disc && log)
                log("Disc grouping: %.72s: duplicate IP disc %u; kept separate",families[i].name,evidence.disc);
        }
    }
    free(families);free(lib->offsets);lib->offsets=NULL;return ok;
}
/* What the header step did: every card read, stop check and log line. */
static struct {uint32_t crc;unsigned reads,lines,checks,stop_at;uint32_t salt;} step;
static void step_note(const char *text) {step.crc=kui_crc32(step.crc,text,strlen(text)+1u);}
static void step_log(const char *format,...) {
    char line[512];va_list args;va_start(args,format);vsnprintf(line,sizeof(line),format,args);va_end(args);
    ++step.lines;step_note(line);
}
static bool step_cancel(void) {return ++step.checks==step.stop_at;}
/* Most images answer with their record's IP fields; the salt makes a few
 * unreadable, unsupported or stopped, the same ones for both versions. */
enum kui_games_group_read_result kui_games_identity_group(const char *path,struct kui_games_group_evidence *out,kui_cancel_fn cancel) {
    (void)cancel;++step.reads;step_note(path);
    uint32_t draw=kui_crc32(step.salt,path,strlen(path));
    if(step.salt && draw%97u==0)return KUI_GAMES_GROUP_READ_IO;
    if(step.salt && draw%389u==1)return KUI_GAMES_GROUP_READ_CANCELLED;
    for(unsigned i=0;i<LIBRARY_ROWS;i++)if(!strcmp(records[i].path,path)) {
        if(!records[i].evidence.disc)break;
        *out=records[i].evidence;return KUI_GAMES_GROUP_READ_OK;
    }
    return KUI_GAMES_GROUP_READ_UNSUPPORTED;
}
/* A row as a scan appends it: the disc fields are still empty. */
static void family_library(struct library *lib,unsigned count) {
    growth_start(lib);struct kui_games_entry entry;
    for(unsigned i=0;i<count;i++) {growth_entry(&entry,&records[i]);require(append_record(lib,&entry));}
}
static unsigned family_case(unsigned count,bool check_numbered,uint32_t salt,unsigned stop_at,unsigned fail_at,unsigned *reads) {
    struct library lib,old;family_library(&lib,count);family_library(&old,count);wire_trim(&old);
    memset(&step,0,sizeof(step));step.salt=salt;step.stop_at=stop_at;storage_opens=0;storage_fail_at=fail_at;
    bool expected=old_build_group_evidence(&old,step_log,step_cancel,check_numbered);
    uint32_t crc=step.crc;unsigned lines=step.lines,checks=step.checks,opens=storage_opens;*reads=step.reads;
    memset(&step,0,sizeof(step));step.salt=salt;step.stop_at=stop_at;storage_opens=0;
    bool ok=build_group_evidence(&lib,step_log,step_cancel,check_numbered);
    require(ok==expected && step.crc==crc && step.lines==lines && step.checks==checks && step.reads==*reads && storage_opens==opens);
    require(lib.bytes==old.bytes && lib.count==old.count && !memcmp(lib.wire,old.wire,old.bytes) && !lib.offsets && !lib.reserved);
    library_free(&lib);library_free(&old);storage_fail_at=0;
    return ok;
}
/* The same words written another way: underscores and runs of spaces. */
static void respace(char *name) {
    char out[KUI_DEST_NAME_CAP];size_t used=0;
    for(const char *p=name;*p && used+4u<sizeof(out);p++) {
        if(*p!=' ' || roll(3)) {out[used++]=*p;continue;}
        for(unsigned n=1u+roll(3);n;n--)out[used++]=roll(2)?' ':'_';
    }
    out[used]=0;
    if(kui_destination_name_valid(out))strcpy(name,out);
}
static void family_checks(void) {
    unsigned cases=0,finished=0,total_reads=0;
    static const unsigned rows[]={0,1,2,3,40,300,1000,LIBRARY_ROWS};
    for(unsigned mode=MIXED;mode<=SCATTERED;mode++)for(unsigned at=0;at<sizeof(rows)/sizeof(rows[0]);at++) {
        unsigned count=generate((enum mode)mode,rows[at],900u+16u*mode+at);
        /* Repeats, other case and other spacing of names already there. */
        for(unsigned i=1;i<count;i++)if(!roll(4)) {
            const struct record *from=&records[roll(i)];struct record *to=&records[i];
            if(roll(2)) {snprintf(to->name,sizeof(to->name),"%s",from->name);recase(to->name,roll(4));}
            respace(to->name);
        }
        unsigned reads;
        for(unsigned numbered=0;numbered<2;numbered++) {
            finished+=family_case(count,numbered!=0,0,0,0,&reads);total_reads+=reads;++cases;
            for(unsigned salt=1;salt<=6;salt++) {finished+=family_case(count,numbered!=0,salt,0,0,&reads);++cases;}
            finished+=family_case(count,numbered!=0,0,count/2u+1u,0,&reads);++cases;
            finished+=family_case(count,numbered!=0,0,0,3,&reads);++cases;
        }
    }
    /* Names around the edges of the folding, every pair both ways. */
    static const char *const names[]={"a","A","a b","a_b","A  B","a _b","a__b","ab","a b c","a  b c","a-b","B","b a","`a","_a"," a","a[b","A{b","a\xc3\xa9","A\xc3\xa9","a\xc3\x89","[","_","a (2)"};
    for(unsigned a=0;a<sizeof(names)/sizeof(names[0]);a++)for(unsigned b=0;b<sizeof(names)/sizeof(names[0]);b++) {
        bool same=old_family_equal(names[a],names[b]);int order=group_family_order(names[a],names[b]);
        require(same==group_family_equal(names[a],names[b]) && same==!order && (order<0)==(group_family_order(names[b],names[a])>0));
        for(unsigned c=0;c<sizeof(names)/sizeof(names[0]);c++)
            require(!(order<=0 && group_family_order(names[b],names[c])<=0) || group_family_order(names[a],names[c])<=0);
    }
    printf("PASS disc families: %u header steps (%u completed, %u header reads) with the same records, card reads, stop checks and log lines as comparing all pairs\n",
        cases,finished,total_reads);
}
int main(void) {
    setvbuf(stdout,NULL,_IONBF,0);
    edits=calloc(1,sizeof(*edits));require(edits);
    test_region_rows();
    test_recent_order();
    test_media_family();
    readback_checks();
    growth_checks();
    family_checks();
    activity=calloc(1,sizeof(*activity));require(activity);
    damage_checks();
    legacy_check(3,300,51);legacy_check(2,300,52);legacy_check(2,LIBRARY_ROWS,53);
    static const struct {enum mode mode;unsigned count;uint32_t seed;} catalogues[]={
        {MIXED,0,1},{MIXED,1,2},{MIXED,2,3},{MIXED,3,4},{MIXED,7,5},{MIXED,41,6},{MIXED,300,7},{MIXED,300,8},
        {MIXED,1000,9},{MIXED,LIBRARY_ROWS,10},{SHORT_NAMES,64,21},{SHORT_NAMES,300,22},{SHORT_NAMES,LIBRARY_ROWS,23},
        {GROUP_HEAVY,40,31},{GROUP_HEAVY,300,32},{GROUP_HEAVY,LIBRARY_ROWS,33},
        {SCATTERED,40,41},{SCATTERED,300,42},{SCATTERED,300,43},{SCATTERED,LIBRARY_ROWS,44}};
    for(unsigned i=0;i<sizeof(catalogues)/sizeof(catalogues[0]);i++)catalogue_check(catalogues[i].mode,catalogues[i].count,catalogues[i].seed);
    load_checks();
    printf("PASS reads of admitted catalogues: %u rows, and %u views (%u pages, %u page rows) equal to the complete check with no name checked again\n",
        compared.rows,compared.views,compared.pages,compared.page_rows);
    free(activity);activity=NULL;
    free(edits);edits=NULL;
    puts("PASS saved Games catalogue load, grouping and order match the frozen previous implementation");
    return 0;
}
