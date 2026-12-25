/* SPDX-License-Identifier: GPL-3.0-only */
/* Host harness for tests/test_native_heap_restart.py: the heap restart's
 * worker checks (src/loader/native_heap_restart_worker.inc) and stage checks
 * (src/loader/native_heap_restart_stage.inc), compiled from their sources
 * with the worker's and stage's surroundings replaced by host stand-ins. The
 * lease check is the production one (src/core/vmu_native_heap.c); words are
 * read through the test's callback (the SH model's memory), and the identity
 * witnesses and ordinary release check are the production lifetime plan's
 * (src/core/vmu_native_lifetime.c). A stop returns
 * its code with AT, VALUE and EXPECT. K-UI's reviewed rows and call proof are
 * compiled from the same source for the table test. */
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_passive.h"
#if HARNESS_DIRECT_LOAD_MOVED
/* tests/test_native_heap_direct.py test_proof: K-UI's table with Roadsters
 * (PAL)'s row load moved by 2, so that the row's load is not the routine +
 * 26 (host only; no other word of the file is that value). */
#undef UINT32_C
#define UINT32_C(c) ((c##U)==0x8c01568aU?0x8c01568cU:(c##U))
#endif
#include "../../src/core/vmu_native_heap.c"
#if HARNESS_DIRECT_LOAD_MOVED
#undef UINT32_C
#define UINT32_C(c) c##U
#endif
#include "../../src/core/vmu_native_lifetime.c"
#include "kui/vmu_native_patch.h"

typedef bool (*harness_read)(uint32_t,uint32_t *);
static harness_read reader;
static jmp_buf stop_point;
static uint32_t stop_code;
static struct {uint32_t fault_at,fault_value,fault_expect,armed,error;} state;
static struct {struct kui_vmu_native_heap_lease lease;} config;
static struct kui_vmu_native_lifetime_plan lifetime_plan;
static uint32_t harness_return,harness_slot,harness_entry,harness_stack_ok=1;
static void __attribute__((noreturn)) fail(uint32_t code) {stop_code=code;longjmp(stop_point,1);}
static bool read_heap_proved(void *unused,uint32_t a,uint32_t *v) {(void)unused;return reader(a,v);}
static bool heap_read(void *unused,uint32_t a,uint32_t *v) {(void)unused;return reader(a,v);}
/* The one witness this change adds: the second slot holds the handler. */
static bool installed_hooks_valid(void) {
    uint32_t v;return !harness_slot || (reader(harness_slot,&v) && v==harness_entry);
}
/* lease_valid as vmu_native_passive.c has it under the switch
 * (docs/cdda-unreal-round-3.md 2.3): once armed, UT's rows check the
 * identity words as the maple polls do (poll_lease_valid's predicate is the
 * prepared identity check); otherwise the full check with the walk. */
#include "kui/native_heap_restart.h"
extern struct kui_native_heap_restart_block kui_native_heap_restart_block;
static unsigned lease_checks_full,lease_checks_identity;
static bool poll_lease_valid(void) {
    lease_checks_identity++;
    return kui_vmu_native_lifetime_identity_prepared_inline(&lifetime_plan,heap_read,NULL,1u);
}
static bool lease_valid(void) {
    if(state.armed && kui_native_heap_restart_block.slot) return poll_lease_valid();
    lease_checks_full++;
    return kui_vmu_native_heap_lease_valid(&config.lease,heap_read,NULL,1u);
}
static bool stack_valid(void) {return harness_stack_ok;}
/* The release hook's resume word (the worker's data); setup makes it right. */
uint32_t kui_vmu_native_readonly_release_resume;
#define HEAP_RESTART_RETURN harness_return
#if KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.5: the DIRECT32 replay's return
 * point (the handler's kui_native_heap_restart_direct_return). */
static uint32_t harness_direct_return;
#define HEAP_RESTART_DIRECT_RETURN harness_direct_return
void harness_set_direct_return(uint32_t v) {harness_direct_return=v;}
#endif
static uint32_t harness_frame_word(uint32_t a) {uint32_t v=UINT32_MAX;if(!reader(a,&v)) v=UINT32_MAX;return v;}
#define HEAP_RESTART_FRAME_WORD(frame,index) harness_frame_word((frame)+4u*(index))
#include "../../src/loader/native_heap_restart_worker.inc"

/* Prepares the production lifetime plan from the live lease (as the worker
 * does at arm); -1 if it refuses. Gives the plan's eight identity words. */
int harness_setup(harness_read r,const struct kui_vmu_native_heap_lease *lease,uint32_t identity[16],
    uint32_t ret,uint32_t slot,uint32_t entry,uint32_t armed,uint32_t error,uint32_t stack_ok) {
    reader=r;config.lease=*lease;memset(&lifetime_plan,0,sizeof(lifetime_plan));
    if(!kui_vmu_native_lifetime_prepare(&lifetime_plan,&config.lease,heap_read,NULL,1u,NULL,0u)) return -1;
    for(unsigned i=0;i<8u;i++) {identity[2*i]=lifetime_plan.identity[i].address;identity[2*i+1]=lifetime_plan.identity[i].value;}
    harness_return=ret;harness_slot=slot;harness_entry=entry;state.armed=armed;state.error=error;
    harness_stack_ok=stack_ok;kui_vmu_native_readonly_release_resume=lease->owner.release+20u;
    return (int)sizeof(struct kui_native_heap_restart_block);
}
/* The plan again, with protected spans (begin, bytes pairs). */
int harness_prepare_ranges(const uint32_t *pairs,unsigned count) {
    struct kui_vmu_native_lifetime_range r[KUI_VMU_NATIVE_LIFETIME_RANGES];
    if(count>KUI_VMU_NATIVE_LIFETIME_RANGES) return -1;
    for(unsigned i=0;i<count;i++) {r[i].begin=pairs[2*i];r[i].bytes=pairs[2*i+1];}
    memset(&lifetime_plan,0,sizeof(lifetime_plan));
    return kui_vmu_native_lifetime_prepare(&lifetime_plan,&config.lease,heap_read,NULL,1u,count?r:NULL,count)?0:-1;
}
void harness_set_armed(uint32_t armed) {state.armed=armed;}
void harness_set_resume(uint32_t v) {kui_vmu_native_readonly_release_resume=v;}
void harness_set_stack(uint32_t ok) {harness_stack_ok=ok;}
void harness_lease_counts(uint32_t out[2]) {out[0]=lease_checks_full;out[1]=lease_checks_identity;}
uint32_t harness_lease_valid(void) {return lease_valid();}
/* The copy (walk and no walk) beside the canonical body, on one free. */
void harness_free_compare(uint32_t payload,uint32_t out[3]) {
    out[0]=heap_restart_free_body(&lifetime_plan,read_heap_proved,NULL,1u,payload,true);
    out[1]=heap_restart_free_body(&lifetime_plan,read_heap_proved,NULL,1u,payload,false);
    out[2]=kui_vmu_native_lifetime_release_prepared_inline(&lifetime_plan,read_heap_proved,NULL,1u,payload);
}
struct kui_native_heap_restart_block *harness_block(void) {return &kui_native_heap_restart_block;}
/* 0 and the step's answer, or the stop's code and its three words. */
uint32_t harness_step(uint32_t step,uint32_t a,uint32_t b,uint32_t c,uint32_t out[4]) {
    if(setjmp(stop_point)) {out[0]=state.fault_at;out[1]=state.fault_value;out[2]=state.fault_expect;return stop_code;}
    out[3]=kui_native_heap_restart_step(step,a,b,c);return 0u;
}
uint32_t harness_release(uint32_t r4,uint32_t pr,uint32_t out[4]) {
    if(setjmp(stop_point)) {out[0]=state.fault_at;out[1]=state.fault_value;out[2]=state.fault_expect;return stop_code;}
    struct kui_vmu_native_passive_frame f;memset(&f,0,sizeof(f));f.r4=r4;f.pr=pr;
    out[3]=heap_restart_release(&f);return 0u;
}
/* The release check's order (vmu_native_passive.c): the exception while
 * armed, otherwise the production admission heap_restart_free_admitted
 * (0x30 when it refuses). out[3] is 1 for the exception, 2 for an ordinary
 * admission. */
uint32_t harness_release_check(uint32_t r4,uint32_t pr,uint32_t out[4]) {
    uint32_t code=harness_release(r4,pr,out);
    if(code || out[3]) return code;
    struct kui_vmu_native_passive_frame f;memset(&f,0,sizeof(f));f.r4=r4;f.pr=pr;
    if(!heap_restart_free_admitted(&f)) {
        out[0]=out[1]=r4;out[2]=config.lease.payload;return 0x30u;
    }
    out[3]=2u;return 0u;
}

/* The stage's side over a host RAM image (physical 0C000000-0D000000). */
static uint8_t ram[0x1000000];
uint8_t *harness_ram(void) {return ram;}
static void *ram_at(uint32_t a) {return &ram[(a&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000)];}
#define NATIVE_RESTART_POINTER(a) ram_at(a)
static uint32_t native_word(uint32_t a) {uint32_t v;memcpy(&v,ram_at(a),4);return v;}
/* A dropped publish leaves the P2 read-back on the old word (0x59). */
static uint32_t drop_publish,publish_old;
void harness_drop_publish(uint32_t on) {drop_publish=on;}
static void native_publish(uint32_t a) {
    if(drop_publish) memcpy(ram_at(a|UINT32_C(0x20000000)),&publish_old,4);
}
static uint32_t report_phase,report_code;
static void __attribute__((noreturn)) native_report(uint32_t phase,uint32_t code) {
    report_phase=phase;report_code=code;longjmp(stop_point,1);
}
static struct {uint32_t image_bytes;uint8_t image_sha256[32];} native_driver;
static struct kui_vmu_native_heap native_heap;
static uint32_t native_arena;
static uint16_t readonly_init_window[6];
/* K-UI's first call's pool (the routine rows' proof compares with it). */
static struct kui_vmu_native_heap_call native_call;
void harness_set_call(uint32_t begin,uint32_t bytes) {native_call.entry_begin=begin;native_call.entry_bytes=bytes;}
static bool passive_entry(uint32_t entry,uint32_t begin,uint32_t bytes) {
    begin-=UINT32_C(0x20000000);
    return !(entry&1u) && entry>=begin+sizeof(struct kui_vmu_native_passive_exports) && entry<begin+bytes;
}
#if KUI_NATIVE_HEAP_RESTART_START
/* docs/cdda-h2-spec.md 5.4 (fix H2-A): the word the start row's proof
 * expects in the startup slot before install. */
static uint32_t harness_low_heap_hook;
void harness_set_low_hook(uint32_t v) {harness_low_heap_hook=v;}
#define NATIVE_LOW_HEAP_HOOK harness_low_heap_hook
#endif
#include "../../src/loader/native_heap_restart_stage.inc"
/* Bind (before arm) then install (after the patches). Returns 0, or the
 * page's phase<<8|code; *selected says whether a row was chosen. */
uint32_t harness_stage(uint32_t bytes,const uint8_t sha[32],const struct kui_vmu_native_heap *heap,uint32_t arena,
    const uint16_t window[6],const struct kui_vmu_native_passive_exports *e,uint32_t dest,uint32_t worker_bytes,
    uint32_t *selected) {
    native_driver.image_bytes=bytes;memcpy(native_driver.image_sha256,sha,32);native_heap=*heap;
    native_arena=arena;memcpy(readonly_init_window,window,12);*selected=0u;
    if(setjmp(stop_point)) return report_phase<<8|report_code;
    native_restart_bind(e,dest,worker_bytes);
    *selected=native_restart_slot!=0u;
    if(native_restart_slot) publish_old=native_word(native_restart_slot);
    native_restart_install();
    return 0u;
}

/* K-UI's rows and proof (src/core/vmu_native_heap.c), for the table test. */
unsigned harness_kui_rows(uint32_t out[][6],uint8_t sha[][32]) {
    unsigned n=sizeof(reviewed_reinits)/sizeof(reviewed_reinits[0]);
    for(unsigned i=0;i<n;i++) {
        const struct reviewed_reinit *r=&reviewed_reinits[i];
        out[i][0]=r->bytes;out[i][1]=r->slot;out[i][2]=r->data;out[i][3]=r->again;out[i][4]=r->again_data;
        out[i][5]=r->data_value;memcpy(sha[i],r->sha256,32);
    }
    return n;
}
unsigned harness_rows(uint32_t out[][5],uint8_t sha[][32]) {
    for(unsigned i=0;i<2u;i++) {
        const struct kui_native_heap_restart_row *r=&kui_native_heap_restart_rows[i];
        out[i][0]=r->bytes;out[i][1]=r->startup_slot;out[i][2]=r->slot;out[i][3]=r->data;out[i][4]=r->pr;
        memcpy(sha[i],r->sha256,32);
    }
    return 2u;
}
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
/* docs/cdda-d1-spec-s-h1.md 3.2: the routine rows, for the H1 tests. */
unsigned harness_routine_rows(uint32_t out[][9],uint8_t sha[][32]) {
    for(unsigned i=0;i<KUI_NATIVE_HEAP_ROUTINE_ROWS;i++) {
        const struct kui_native_heap_routine_row *r=&kui_native_heap_routine_rows[i];
        const uint32_t w[9]={r->bytes,r->startup_slot,r->slot,r->routine,r->cell,r->load[0],r->load[1],r->pr[0],r->pr[1]};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return KUI_NATIVE_HEAP_ROUTINE_ROWS;
}
unsigned harness_routine_ops(uint16_t out[26]) {memcpy(out,kui_native_heap_routine_ops,52);return 26u;}
#endif
#if KUI_NATIVE_HEAP_RESTART_START
/* docs/cdda-h2-spec.md 5.3: the start rows, for the H2-A tests. */
unsigned harness_start_rows(uint32_t out[][5],uint8_t sha[][32]) {
    for(unsigned i=0;i<KUI_NATIVE_HEAP_START_ROWS;i++) {
        const struct kui_native_heap_start_row *r=&kui_native_heap_start_rows[i];
        const uint32_t w[5]={r->bytes,r->startup_slot,r->load,r->pr,r->reg};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return KUI_NATIVE_HEAP_START_ROWS;
}
unsigned harness_start_r2(uint16_t out[5]) {memcpy(out,kui_native_heap_start_r2,10);return 5u;}
#endif
#if KUI_NATIVE_HEAP_RESTART_CALL
/* docs/cdda-f1-later-round-2-spec.md 3.5: the call rows, for the call tests. */
unsigned harness_call_rows(uint32_t out[][7],uint8_t sha[][32]) {
    for(unsigned i=0;i<3u;i++) {
        const struct kui_native_heap_call_row *r=&kui_native_heap_call_rows[i];
        const uint32_t w[7]={r->bytes,r->startup_slot,r->slot,r->load,r->pr,r->reg,r->delay};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return 3u;
}
unsigned harness_call_r3(uint16_t out[4]) {memcpy(out,kui_native_heap_call_r3,8);return 4u;}
/* Every call row, with docs/cdda-f1-later-round-2b-spec.md 3.4's fourth
 * (Cool Boarders Burrrn) under its switch; the first three are the rows
 * harness_call_rows gives. */
unsigned harness_call_rows_all(uint32_t out[][7],uint8_t sha[][32]) {
    for(unsigned i=0;i<KUI_NATIVE_HEAP_CALL_ROWS;i++) {
        const struct kui_native_heap_call_row *r=&kui_native_heap_call_rows[i];
        const uint32_t w[7]={r->bytes,r->startup_slot,r->slot,r->load,r->pr,r->reg,r->delay};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return KUI_NATIVE_HEAP_CALL_ROWS;
}
/* K-UI's query (spec 3.3). */
uint32_t harness_kui_call_image(const uint8_t sha[32],uint32_t bytes) {
    return kui_vmu_native_heap_restart_call_image(sha,bytes);
}
/* The reviewed proof's parts, for an image read under the plan of SHA (the
 * test's edited copies keep the original's size and plan): out[0] the plain
 * discovery's answer (-100 for no plan); out[1] the TAIL32 allocators found; out[2] the pointer
 * copies of its initializer; out[3] and out[4] each slot's reviewed_slot();
 * out[5] and out[6] call_discover() for each slot; out[7] whether both calls
 * name the same pool; out[8..11] the two calls' begin and bytes. As
 * kui_vmu_native_heap_reviewed_reinit() reads them, every part is taken. */
void harness_kui_proof_parts(const void *image,size_t n,uint32_t base,const uint8_t sha[32],int32_t out[12]) {
    const struct reviewed_reinit *plan=reviewed_plan(sha,(uint32_t)n);
    struct kui_vmu_native_heap ordinary,found={0},first,second;
    struct kui_vmu_native_heap_call a={0},b={0};
    memset(out,0,12u*sizeof(out[0]));
    out[0]=(int32_t)kui_vmu_native_heap_discover(image,n,base,&ordinary);
    if(!plan) {out[0]=-100;return;}
    const uint8_t *p=image;unsigned count=0;
    for(size_t at=0;at<n && n-at>=0x1d0u;at+=2u) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h)) continue;
        if(!count++) found=h;
    }
    out[1]=(int32_t)(count==1u && found.family==KUI_VMU_NATIVE_HEAP_TAIL32?1u:count?2u+count:0u);
    for(size_t at=0;at<n && n-at>=4u;at+=4u) {
        uint32_t value=h32(p+at);
        if(span(value,2u) && phys(value)==phys(found.initializer)) ++out[2];
    }
    out[3]=reviewed_slot(p,n,base,&found,plan->slot,plan->data,plan->data_value,&first);
    out[4]=reviewed_slot(p,n,base,&found,plan->again,plan->again_data,plan->data_value,&second);
    if(out[3]) out[5]=call_discover(image,n,&first,&a,plan->data);
    if(out[4]) out[6]=call_discover(image,n,&second,&b,plan->again_data);
    out[7]=out[5]==1 && out[6]==1 && a.entry_begin==b.entry_begin && a.entry_bytes==b.entry_bytes;
    out[8]=(int32_t)a.entry_begin;out[9]=(int32_t)a.entry_bytes;out[10]=(int32_t)b.entry_begin;out[11]=(int32_t)b.entry_bytes;
}
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.4: the direct rows and the
 * routine's instructions, for tests/test_native_heap_direct.py. */
unsigned harness_direct_rows(uint32_t out[][10],uint8_t sha[][32]) {
    for(unsigned i=0;i<2u;i++) {
        const struct kui_native_heap_direct_row *r=&kui_native_heap_direct_rows[i];
        const uint32_t w[10]={r->bytes,r->slot,r->routine,r->cell,r->load,r->reg,r->pr[0],r->pr[1],r->pr[2],0u};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return 2u;
}
unsigned harness_direct_ops(uint16_t out[21]) {memcpy(out,kui_native_heap_direct_ops,42);return 21u;}
/* K-UI's side (docs/cdda-f1-later-round-2b-spec.md 3.2, 3.3): its DIRECT32
 * restart rows, its query, and Roadsters' routine proof on the record K-UI's
 * own discovery gives (0, or -1 where discovery finds no one record, -2
 * where the proof refuses). */
unsigned harness_kui_direct_rows(uint32_t out[][4],uint8_t sha[][32]) {
    for(unsigned i=0;i<3u;i++) {
        const struct direct_restart_row *r=&direct_restart_rows[i];
        const uint32_t w[4]={r->bytes,r->slot,r->routine,r->routine_load};
        memcpy(out[i],w,sizeof(w));memcpy(sha[i],r->sha256,32);
    }
    return 3u;
}
uint32_t harness_kui_direct_image(const uint8_t sha[32],uint32_t bytes) {
    return kui_vmu_native_heap_restart_direct_image(sha,bytes);
}
int harness_kui_routine(const void *image,size_t n,uint32_t base,const uint8_t sha[32],
    struct kui_vmu_native_heap *record,struct kui_vmu_native_heap_call *call) {
    if(kui_vmu_native_heap_discover(image,n,base,record)!=KUI_VMU_NATIVE_HEAP_FOUND) return -1;
    return kui_vmu_native_heap_restart_routine(image,n,sha,record,call)?0:-2;
}
/* A DIRECT32 program's record and call from K-UI's own pieces
 * (src/core/vmu_native_heap.c), as its reviewed proof finds them: the one
 * allocator in the image (which must be DIRECT32), SLOT holding its
 * initializer, and the ordinary call proof through that slot with the load
 * EXCUSED (0 for none). 0, or the part that refused (-1 to -3). */
int harness_direct_record(const void *image,size_t n,uint32_t base,uint32_t slot,uint32_t excused,
    struct kui_vmu_native_heap *record,struct kui_vmu_native_heap_call *call) {
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    for(size_t at=0;at<n && n-at>=0x1d0u;at+=2u) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return -1;
        found=h;
    }
    size_t at;
    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_DIRECT32 || !index(slot,base,n,4u,&at) ||
       phys(h32(p+at))!=phys(found.initializer)) return -2;
    found.initializer_slot=slot;found.initializer_target=h32(p+at);
    if(call_discover(image,n,&found,call,excused)!=1) return -3;
    *record=found;return 0;
}
#endif
/* K-UI's own discovery for an image with no reviewed plan (Heisei Mahjong,
 * Spec Ops): the record and the first call. */
int harness_kui_first(const void *image,size_t n,uint32_t base,struct kui_vmu_native_heap *record,
    struct kui_vmu_native_heap_call *first) {
    if(kui_vmu_native_heap_discover(image,n,base,record)!=KUI_VMU_NATIVE_HEAP_FOUND) return -1;
    return kui_vmu_native_heap_call_discover(image,n,record,first)?0:-2;
}
/* K-UI's reviewed proof for the image; then the second slot's call, as the
 * proof finds it. Gives the record and both calls. */
int harness_kui_calls(const void *image,size_t n,uint32_t base,const uint8_t sha[32],
    struct kui_vmu_native_heap *record,struct kui_vmu_native_heap_call *first,
    struct kui_vmu_native_heap_call *second) {
    if(!kui_vmu_native_heap_reviewed_reinit(image,n,base,sha,record,first)) return -1;
    const struct reviewed_reinit *plan=reviewed_plan(sha,(uint32_t)n);
    struct kui_vmu_native_heap again;
    if(!plan || !reviewed_slot(image,n,base,record,plan->again,plan->again_data,plan->data_value,&again) ||
       call_discover(image,n,&again,second,plan->again_data)!=1) return -2;
    return 0;
}

/* The record's words in declaration order (struct kui_vmu_native_heap). */
unsigned harness_heap_words(const struct kui_vmu_native_heap *h,uint32_t out[18]) {
    _Static_assert(sizeof(*h)==18u*4u,"Heap record layout");
    memcpy(out,h,sizeof(*h));return 18u;
}
/* The first install's bottom transaction, in the stage's order
 * (vmu_native_heap_probe_stage.c native_allocate_bottom), with the game's
 * allocate and release run by the test's model through call. 0 when the
 * lease is ready, else the number of the check that refused. */
typedef uint32_t (*harness_call)(uint32_t entry,uint32_t argument);
uint32_t harness_bottom(harness_read r,harness_call call,const struct kui_vmu_native_heap *heap,
    uint32_t begin,uint32_t bytes,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *lease) {
    reader=r;uint32_t release_bytes=0u;
    if(!kui_vmu_native_heap_bottom_fresh(heap,heap_read,NULL,begin,bytes,1u,lease_bytes,lease)) return 1u;
    if(!kui_vmu_native_heap_bottom_code_valid(heap,heap_read,NULL)) return 2u;
    uint32_t temporary=call(heap->allocate,lease->heap_bytes-lease->lease_bytes-64u);
    if(!kui_vmu_native_heap_bottom_placeholder(lease,heap_read,NULL,1u,temporary)) return 3u;
    uint32_t payload=call(heap->allocate,lease->lease_bytes);
    if(!kui_vmu_native_heap_bottom_allocated(lease,heap_read,NULL,1u,payload) ||
       !kui_vmu_native_heap_lease_valid_with_release(lease,heap_read,NULL,1u,temporary,&release_bytes) ||
       release_bytes!=lease->remaining*32u) return 4u;
    call(heap->release,temporary);
    if(!kui_vmu_native_heap_bottom_ready(lease,heap_read,NULL,1u) ||
       !kui_vmu_native_heap_lease_valid(lease,heap_read,NULL,1u)) return 5u;
    return 0u;
}
/* The production twelve-byte entry patch (src/core/vmu_native_patch.c,
 * compiled beside this file). */
int harness_patch(uint32_t address,uint32_t target,uint16_t out[6]) {
    return kui_vmu_native_patch_encode(address,target,out);
}
