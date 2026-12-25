/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/target.h"
#if KUI_ARMADA_CE_STREAM && !defined(KUI_ARMADA_CE_GENERIC_APPLICATION)
/* Full-stream adapters discover the owning native sound singleton. The
 * legacy one-excerpt observer keeps its exact application witnesses. */
#define KUI_ARMADA_CE_GENERIC_APPLICATION 1
#endif
#include "kui/armada_ce_excerpt_entry.h"
#include "kui/armada_ce_excerpt.h"
#include "kui/armada_ce_live_sound.h"
#include "kui/armada_ce_cache_word.h"
#include "kui/gd_service.h"
#include "kui/retail_gd.h"
#if KUI_ARMADA_CE_STREAM
#include "kui/armada_ce_stream_transport.h"
#include "kui/armada_ce_stream_rebind_word.h"
#include "kui/armada_ce_stream_initial_word.h"
#if KUI_ARMADA_CE_STREAM_MANATEE
/* No DirectSound: the process and coredll alone (docs/wince-cdda-manatee.md). */
#include "kui/armada_ce_manatee_bind.h"
#define STREAM_DISCOVER_OWNER kui_armada_ce_manatee_discover_owner
#define STREAM_BIND kui_armada_ce_manatee_bind
#define STREAM_API_BIND kui_armada_ce_manatee_api_bind
#else
#define STREAM_DISCOVER_OWNER kui_armada_ce_stream_discover_owner
#define STREAM_BIND kui_armada_ce_live_sound_bind_with_value_reader
#define STREAM_API_BIND kui_armada_ce_live_stream_api_bind
#endif
#endif

#if !defined(KUI_ARMADA_CE_EXCERPT) || KUI_ARMADA_CE_EXCERPT != 1 || !defined(KUI_RETAIL_CE)
#error "The audible excerpt entry belongs only to its isolated CE controller"
#endif

/* Initial admission is protected by the resident's GD lock/IRQ mask. Fresh
 * admission runs on the restored caller stack with interrupts enabled, so
 * it must not share mutable binder storage with an interrupting GD entry. */
static struct kui_armada_ce_live_workspace workspace,deferred_workspace;
static struct kui_armada_ce_live_sound live,deferred_live;
static struct kui_armada_ce_excerpt_binding fresh;
#if !KUI_ARMADA_CE_STREAM
static struct kui_armada_ce_excerpt_binding binding;
#endif
static struct kui_armada_ce_excerpt_snapshot audio;
static struct kui_armada_ce_excerpt_entry_snapshot snapshot;

static bool read_ram(void *unused,uint32_t address,uint32_t *value) {
    uint32_t p1;
    (void)unused;
    if(!value || !kui_armada_ce_ram_table_p1(address,&p1)) return false;
    *value=*(volatile const uint32_t *)(uintptr_t)p1;
    return true;
}
#if KUI_ARMADA_CE_STREAM
/* Native startup and retained-reference admission happen only after the GD
 * lock/IRQ mask are restored. The masked entry copies scalar commands only. */
int kui_armada_ce_stream_bind_deferred(struct kui_armada_ce_excerpt_binding *out);
int kui_armada_ce_stream_bind_native(struct kui_armada_ce_live_stream_api *out);
int kui_armada_ce_stream_needs_deferred(void);
void kui_armada_ce_stream_progress(uint32_t out[3]);
#endif
static uint32_t cpu_word(uint32_t address) {
    return *(volatile const uint32_t *)(uintptr_t)address;
}
extern uint32_t kui_armada_ce_excerpt_array_read(uint32_t address);
static bool read_cache(void *unused,uint32_t address,uint32_t *value) {
    uint32_t checked;
    (void)unused;
    if((address&3u) || !value) return false;
    if((address&0xffffc01fu)==0xf4000000u ||
       (address&0xffffc003u)==0xf5000000u) {
        /* Only the assembly MOV executes in P2. Its SR mask remains active
         * through eight explicit NOPs before the return to cached C code. */
        uint32_t (*array)(uint32_t)=(uint32_t (*)(uint32_t))
            ((uintptr_t)kui_armada_ce_excerpt_array_read|0x20000000u);
        *value=array(address);return true;
    }
    if((address&0xe0000000u)!=0xa0000000u ||
       !kui_armada_ce_ram_p1(address,&checked)) return false;
    *value=*(volatile const uint32_t *)(uintptr_t)address;
    return true;
}
static enum kui_armada_ce_ram_bind_status read_mapped(
    void *context,uint32_t va,uint32_t p1,uint32_t page,uint32_t ccr,uint32_t *value) {
    enum kui_armada_ce_ram_bind_status status=
        kui_armada_ce_cache_word(va,p1,page,ccr,read_cache,context,value);
    if(cpu_word(0xff00001cu)!=ccr) {*value=0;return KUI_ARMADA_CE_RAM_BIND_CHANGED;}
    return status;
}
static int revalidate(const struct kui_armada_ce_excerpt_binding *expected);
#if KUI_ARMADA_CE_STREAM
static enum kui_armada_ce_live_status bind_initial(void);
#endif
static void make_binding(struct kui_armada_ce_excerpt_binding *dest,
                         const struct kui_armada_ce_live_sound *source) {
    dest->owner_process=source->owner_process;dest->owner_slot=source->owner_slot;
    dest->device=source->device;dest->device_vtable=source->vtable;
    dest->add_ref=source->add_ref;dest->device_release=source->release;
    dest->create_buffer=source->create_sound_buffer;dest->buffer_vtable=source->buffer_vtable;
    dest->buffer_release=source->buffer_release;dest->get_caps=source->buffer_get_caps;
    dest->lock=source->buffer_lock;dest->unlock=source->buffer_unlock;
    dest->play=source->buffer_play;dest->stop=source->buffer_stop;
    dest->get_status=source->buffer_get_status;dest->get_position=source->buffer_get_position;
    dest->enter_cs=source->enter_cs;dest->leave_cs=source->leave_cs;
    dest->revalidate=(uint32_t)(uintptr_t)revalidate;
}
static enum kui_armada_ce_live_status bind_now(bool deferred) {
#if KUI_ARMADA_CE_STREAM
    if(deferred) return bind_initial();
#endif
    struct kui_armada_ce_live_workspace *w=deferred?&deferred_workspace:&workspace;
    struct kui_armada_ce_live_sound *out=deferred?&deferred_live:&live;
    snapshot.context[2]=cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS);
    snapshot.context[3]=snapshot.context[4]=0;
    enum kui_armada_ce_live_status status=kui_armada_ce_live_sound_bind_with_reader(
        cpu_word(0xff000008u),cpu_word(0xff00001cu),read_ram,NULL,read_mapped,w,out);
    for(unsigned i=0;i<5u;i++) snapshot.fault[i]=w->fault[i];
    if(status==KUI_ARMADA_CE_LIVE_OK) {
        snapshot.context[3]=out->owner_process;snapshot.context[4]=out->device;
    }
    return status;
}
/* Called only by the excerpt's restored CE caller context. Native APIs are
 * still absent here. Repeating the live binding prevents use of a stale
 * owner, section mapping, holder, method or loaded-module generation. */
static int revalidate(const struct kui_armada_ce_excerpt_binding *expected) {
    if(!expected) return 0;
    enum kui_armada_ce_live_status status=bind_now(true);
    snapshot.binding[1]=(uint32_t)status;snapshot.binding[2]=deferred_live.reads;
    if(status!=KUI_ARMADA_CE_LIVE_OK) return 0;
    make_binding(&fresh,&deferred_live);
    const uint32_t *a=(const uint32_t *)expected,*b=(const uint32_t *)&fresh;
    for(unsigned i=0;i<sizeof(fresh)/sizeof(uint32_t);i++) if(a[i]!=b[i]) return 0;
    return deferred_live.current_process==deferred_live.owner_process;
}
#if KUI_ARMADA_CE_STREAM
struct worker_observer {
    uint32_t process,slot,handle,ttb,ccr;
    uint32_t base[3],span[3];
    struct kui_armada_ce_stream_initial_owner initial;
    const struct kui_armada_ce_live_workspace *bootstrap;
};
static struct worker_observer initial_observer;
static struct kui_armada_ce_stream_initial_owner discovered_owner;
static uint32_t worker_mask_begin(void) {
#if defined(KUI_ON_CONSOLE)
    uint32_t saved,next;
    __asm__ __volatile__("stc sr,%0" : "=r"(saved));next=saved|0xf0u;
    __asm__ __volatile__("ldc %0,sr" : : "r"(next) : "memory");return saved;
#else
    return 0u;
#endif
}
static void worker_mask_end(uint32_t saved) {
#if defined(KUI_ON_CONSOLE)
    __asm__ __volatile__("ldc %0,sr" : : "r"(saved) : "memory");
#else
    (void)saved;
#endif
}
static uint32_t worker_sr(void) {
#if defined(KUI_ON_CONSOLE)
    uint32_t sr;__asm__ __volatile__("stc sr,%0" : "=r"(sr));return sr;
#else
    return 0u;
#endif
}
static bool worker_address(const struct worker_observer *owner,uint32_t va) {
    if(!owner || (va&3u) || va>=0x80000000u || (va&0x01ffffffu)<0x10000u) return false;
    if(owner->bootstrap)
        return kui_armada_ce_stream_initial_address(&owner->initial,owner->bootstrap,va);
    uint32_t slot=va&0xfe000000u;
    if(slot==owner->slot) return true;
    if(slot!=0x02000000u) return false;
    /* A previous complete binder admitted these module spans. This rebind
     * repeats their layout, code CRCs, attachment refs and PFN witnesses. */
    for(unsigned i=0;i<3u;i++)
        if(va>=owner->base[i] && va-owner->base[i]<owner->span[i] &&
           owner->span[i]-(va-owner->base[i])>=4u) return true;
    return false;
}
static bool __attribute__((noinline,noclone)) worker_native_read(
    void *context,uint32_t va,uint32_t *value) {
    const struct worker_observer *owner=context;
    if(!value || !worker_address(owner,va) ||
       cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS)!=owner->process) return false;
    *value=*(volatile const uint32_t *)(uintptr_t)va;return true;
}
static enum kui_armada_ce_ram_bind_status __attribute__((noinline,noclone))
worker_mapped_read(void *context,uint32_t va,uint32_t p1,uint32_t page,
    uint32_t ccr,uint32_t *value) {
    const struct worker_observer *owner=context;
    struct kui_armada_ce_ram_binding observed;
    if(!value) return KUI_ARMADA_CE_RAM_BIND_ARGUMENT;
    *value=0;
    if(!worker_address(owner,va) || ccr!=owner->ccr)
        return KUI_ARMADA_CE_RAM_BIND_ARGUMENT;
    uint32_t saved=worker_mask_begin(),sr=worker_sr();
    enum kui_armada_ce_stream_owner_status status=KUI_ARMADA_CE_STREAM_OWNER_CHANGED;
    if(cpu_word(0xff000008u)==owner->ttb && cpu_word(0xff00001cu)==ccr)
        status=kui_armada_ce_stream_rebind_word(owner->ttb,sr,owner->process,
            owner->slot,owner->handle,va,p1,page,read_ram,worker_native_read,context,&observed);
    uint32_t after=worker_sr();
    if(cpu_word(0xff000008u)!=owner->ttb || cpu_word(0xff00001cu)!=ccr ||
       !kui_armada_ce_stream_owner_sr_stable(sr,after))
        status=KUI_ARMADA_CE_STREAM_OWNER_CHANGED;
    if(status==KUI_ARMADA_CE_STREAM_OWNER_OK) *value=observed.value;
    worker_mask_end(saved);
    if(status==KUI_ARMADA_CE_STREAM_OWNER_OK) return KUI_ARMADA_CE_RAM_BIND_OK;
    if(status==KUI_ARMADA_CE_STREAM_OWNER_READ || status==KUI_ARMADA_CE_STREAM_OWNER_NATIVE_READ)
        return KUI_ARMADA_CE_RAM_BIND_READ;
    return KUI_ARMADA_CE_RAM_BIND_CHANGED;
}
static enum kui_armada_ce_live_status bind_initial(void) {
    struct worker_observer *owner=&initial_observer;
    memset(owner,0,sizeof(*owner));
    snapshot.context[2]=cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS);
    snapshot.context[3]=snapshot.context[4]=0;
    uint32_t saved=worker_mask_begin(),sr=worker_sr();
    owner->ttb=cpu_word(0xff000008u);owner->ccr=cpu_word(0xff00001cu);
    bool valid=kui_armada_ce_stream_initial_owner(owner->ttb,owner->ccr,sr,
        read_ram,NULL,&owner->initial);
    if(cpu_word(0xff000008u)!=owner->ttb || cpu_word(0xff00001cu)!=owner->ccr ||
       !kui_armada_ce_stream_owner_sr_stable(sr,worker_sr())) valid=false;
    worker_mask_end(saved);
    if(!valid) {
        memset(&deferred_live,0,sizeof(deferred_live));
        memset(&deferred_workspace,0,sizeof(deferred_workspace));
        kui_armada_ce_live_witness(&deferred_workspace,KUI_ARMADA_CE_LIVE_FAULT_MAPPING,
            snapshot.context[2],KUI_ARMADA_CE_STREAM_OWNER_PROCESS,
            KUI_ARMADA_CE_STREAM_OWNER_OK,sr);
        for(unsigned i=0;i<5u;i++) snapshot.fault[i]=deferred_workspace.fault[i];
        return KUI_ARMADA_CE_LIVE_OWNER;
    }
    owner->process=owner->initial.process;owner->slot=owner->initial.slot;
    owner->handle=owner->initial.handle;owner->bootstrap=&deferred_workspace;
    enum kui_armada_ce_live_status status=STREAM_BIND(
        owner->ttb,owner->ccr,read_ram,owner,worker_mapped_read,true,
        &deferred_workspace,&deferred_live);
    for(unsigned i=0;i<5u;i++) snapshot.fault[i]=deferred_workspace.fault[i];
    if(status==KUI_ARMADA_CE_LIVE_OK &&
       (deferred_live.current_process!=owner->process || deferred_live.owner_process!=owner->process))
        status=KUI_ARMADA_CE_LIVE_CHANGED;
    if(status==KUI_ARMADA_CE_LIVE_OK) {
        snapshot.context[3]=deferred_live.owner_process;snapshot.context[4]=deferred_live.device;
    }
    /* Static observer storage remains valid for initial API admission. A
     * later revalidation captures the actual restored caller proof afresh. */
    return status;
}
int kui_armada_ce_stream_rebind_owner(const struct kui_armada_ce_excerpt_binding *expected,
    uint32_t owner_handle,struct kui_armada_ce_live_stream_api *out) {
    if(!expected || !out || !owner_handle || owner_handle==UINT32_MAX ||
       deferred_live.current_process!=deferred_live.owner_process ||
       expected->owner_process!=deferred_live.owner_process ||
       expected->owner_slot!=deferred_live.owner_slot ||
       cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS)!=expected->owner_process ||
       cpu_word(expected->owner_process+8u)!=owner_handle) return 0;
    make_binding(&fresh,&deferred_live);
    const uint32_t *a=(const uint32_t *)expected,*b=(const uint32_t *)&fresh;
    for(unsigned i=0;i<sizeof(fresh)/sizeof(uint32_t);i++) if(a[i]!=b[i]) return 0;
    struct worker_observer owner={expected->owner_process,expected->owner_slot,owner_handle,
        cpu_word(0xff000008u),cpu_word(0xff00001cu),
        {deferred_workspace.dsound.base,deferred_workspace.sndcore.base,deferred_workspace.coredll.base},
        {deferred_workspace.dsound.span,deferred_workspace.sndcore.span,deferred_workspace.coredll.span},
        {0},NULL};
    snapshot.context[2]=owner.process;snapshot.context[3]=snapshot.context[4]=0;
    enum kui_armada_ce_live_status status=STREAM_BIND(
        owner.ttb,owner.ccr,read_ram,&owner,worker_mapped_read,true,&deferred_workspace,&deferred_live);
    for(unsigned i=0;i<5u;i++) snapshot.fault[i]=deferred_workspace.fault[i];
    snapshot.binding[1]=(uint32_t)status;snapshot.binding[2]=deferred_live.reads;
    if(status!=KUI_ARMADA_CE_LIVE_OK) goto done;
    make_binding(&fresh,&deferred_live);
    for(unsigned i=0;i<sizeof(fresh)/sizeof(uint32_t);i++)
        if(a[i]!=b[i]) {status=KUI_ARMADA_CE_LIVE_CHANGED;goto done;}
    if(deferred_live.current_process!=owner.process || deferred_live.owner_process!=owner.process) {
        status=KUI_ARMADA_CE_LIVE_CHANGED;goto done;
    }
    status=STREAM_API_BIND(&deferred_workspace,&deferred_live,out);
    for(unsigned i=0;i<5u;i++) snapshot.fault[i]=deferred_workspace.fault[i];
    if(status==KUI_ARMADA_CE_LIVE_OK && out->owner_handle!=owner_handle)
        status=KUI_ARMADA_CE_LIVE_CHANGED;
    if(status==KUI_ARMADA_CE_LIVE_OK) {
        snapshot.context[3]=deferred_live.owner_process;snapshot.context[4]=deferred_live.device;
    }
done:
    /* The short-lived native observer remains valid through both binders.
     * A later initial admission establishes its own static observer afresh. */
    deferred_workspace.context=NULL;deferred_workspace.mapped32=read_mapped;
    deferred_workspace.native_values=false;
    snapshot.binding[1]=(uint32_t)status;
    return status==KUI_ARMADA_CE_LIVE_OK;
}
#if KUI_ARMADA_CE_STREAM_RESTART
uint32_t kui_armada_ce_stream_sndcore_base(void) { return deferred_live.sndcore_base; }
#endif
int kui_armada_ce_stream_bind_deferred(struct kui_armada_ce_excerpt_binding *out) {
    if(!out) return 0;
    memset(out,0,sizeof(*out));memset(&discovered_owner,0,sizeof(discovered_owner));
    uint32_t saved=worker_mask_begin(),sr=worker_sr();
    uint32_t ttb=cpu_word(0xff000008u),ccr=cpu_word(0xff00001cu);
    snapshot.context[2]=cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS);
    snapshot.context[3]=snapshot.context[4]=0;
    enum kui_armada_ce_live_status status=KUI_ARMADA_CE_LIVE_OWNER;
    if((sr&0x700000f0u)==0x400000f0u)
        status=STREAM_DISCOVER_OWNER(ttb,ccr,read_ram,NULL,
            &deferred_workspace,&discovered_owner);
    else {
        memset(&deferred_workspace,0,sizeof(deferred_workspace));
        kui_armada_ce_live_witness(&deferred_workspace,KUI_ARMADA_CE_LIVE_FAULT_MAPPING,
            snapshot.context[2],KUI_ARMADA_CE_STREAM_OWNER_PROCESS,
            KUI_ARMADA_CE_STREAM_OWNER_OK,sr);
    }
    if(cpu_word(0xff000008u)!=ttb || cpu_word(0xff00001cu)!=ccr ||
       cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS)!=snapshot.context[2] ||
       !kui_armada_ce_stream_owner_sr_stable(sr,worker_sr()))
        status=KUI_ARMADA_CE_LIVE_CHANGED;
    worker_mask_end(saved);
    for(unsigned i=0;i<5u;i++) snapshot.fault[i]=deferred_workspace.fault[i];
    snapshot.binding[1]=(uint32_t)status;snapshot.binding[2]=deferred_workspace.reads;
    kui_armada_ce_stream_trace_event(KUI_ARMADA_CE_STREAM_TRACE_DISCOVERY,0u,0u,0u,status);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return 0;
    /* Only a process/slot is published before the kernel owner callback.
     * DLL values and every callable sound target are admitted inside it. */
    out->owner_process=discovered_owner.process;out->owner_slot=discovered_owner.slot;
    snapshot.context[3]=out->owner_process;
    return 1;
}
int kui_armada_ce_stream_admit_owner(struct kui_armada_ce_excerpt_binding *out) {
    enum kui_armada_ce_live_status status=KUI_ARMADA_CE_LIVE_OWNER;
    if(out && out->owner_process==discovered_owner.process &&
       out->owner_slot==discovered_owner.slot && discovered_owner.handle &&
       cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS)==discovered_owner.process &&
       cpu_word(discovered_owner.process+8u)==discovered_owner.handle) {
        status=bind_now(true);
        if(status==KUI_ARMADA_CE_LIVE_OK &&
           (deferred_live.owner_process!=discovered_owner.process ||
            deferred_live.owner_slot!=discovered_owner.slot ||
            cpu_word(discovered_owner.process+8u)!=discovered_owner.handle))
            status=KUI_ARMADA_CE_LIVE_CHANGED;
        if(status==KUI_ARMADA_CE_LIVE_OK) make_binding(out,&deferred_live);
    }
    snapshot.binding[1]=(uint32_t)status;snapshot.binding[2]=deferred_live.reads;
    kui_armada_ce_stream_trace_event(KUI_ARMADA_CE_STREAM_TRACE_OWNER_BIND,0u,0u,0u,status);
    return status==KUI_ARMADA_CE_LIVE_OK;
}
int kui_armada_ce_stream_bind_native(struct kui_armada_ce_live_stream_api *out) {
    if(!out || deferred_live.current_process!=deferred_live.owner_process ||
       cpu_word(KUI_ARMADA_CE_LIVE_CURRENT_PROCESS)!=deferred_live.owner_process) return 0;
    enum kui_armada_ce_live_status status=STREAM_API_BIND(
        &deferred_workspace,&deferred_live,out);
    snapshot.binding[1]=(uint32_t)status;
    return status==KUI_ARMADA_CE_LIVE_OK;
}
#endif
#if KUI_ARMADA_CE_MOVIE_TIMING_HIGH
#include "kui/armada_ce_movie_timing.h"
#include "sci_stream.h"
#if !KUI_ARMADA_CE_STREAM || KUI_WINCE_CDDA_WORMS || KUI_WINCE_CDDA_BAM4 || KUI_WINCE_CDDA_WWP
#error "Movie timing is an Armada stream diagnostic only"
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
#include "kui/armada_ce_play_timing.h"
#if KUI_ARMADA_CE_HOOK_TIMING
#error "The gameplay timing replaces the movie rows; the hook timing has its own build"
#endif
/* Gameplay timing: the same sources, with the music worker's steps and the
 * game's reads from the low reader's bus events, over the window after the
 * intro movie (include/kui/armada_ce_play_timing.h). */
static struct kui_armada_play_timing play;
static const char play_labels[KUI_ARMADA_PLAY_ROWS][40]={
    "PLAY-MS SECTORS KB/S READS STATUS", "CALL-MS IRQ-MS WORK-MS BUSY% PEAK%",
    "SOLO SOLO-MS SHARED SHARED-MS MAX-MS", "MUSICBLK GAMEBLK GRANTS PREEMPT PEND%",
    "DMA-OK POLLED OVERRUN RESTART SLOW-OK", "STEPS MAX-US OVER8MS URGENT LOW-MS"};
#else
static struct kui_armada_movie_timing movie;
/* File scope keeps the audited terminal label tables' local names. */
static const char movie_labels[KUI_ARMADA_MOVIE_ROWS][40]={
    "MOVIE-MS SECTORS KB/S READS STATUS", "CALL-MS IRQ-MS BUSY% PEND% PEAK%",
    "DMA-OK POLLED OVERRUN RESTART CRC-ERR", "SLOW-OK SLOWOVR TOKBYTES YIELDS REPAIR",
    "OVRTICKS MAXTICK RUN-MS GAPMAX LOWKB/S",
#if KUI_ARMADA_CE_HOOK_TIMING
    "HOOK-MS HOOK% HOOKS HOOKMAX-US STEADY"};
#else
    "CALLS IRQS SAMPLES HOT>50 1S-WINS"};
#endif
#endif
#if KUI_ARMADA_CE_HOOK_TIMING
#include "kui/armada_ce_vmu_layout.h"
/* Virtual VMU On timing: the Maple hook's own words (ticks, phases, longest
 * phase, steady polls; armada_ce_maple_traffic.c), read over the same movie
 * window as the reader's totals. The longest phase restarts at the window. */
static uint32_t hook_base[3],hook_end[3],hook_max;
#endif
/* CE async resident: kui_retail_ce_kernel is pinned at 0x8c008324 by its
 * linker script; word 2 is KData, whose millisecond count follows at +4. */
#define MOVIE_CE_KERNEL_DATA 0x8c00832cu
static void movie_sample(void) {
    const struct kui_retail_gd *s=kui_armada_ce_stream_transport_service();
    const volatile uint32_t *acc=kui_armada_ce_stream_transport_movie_timing();
    const volatile struct kui_sci_stream_stats *st=kui_armada_ce_stream_transport_stream_stats();
    uint32_t kdata=*(volatile const uint32_t *)(uintptr_t)MOVIE_CE_KERNEL_DATA;
    if(!s || !acc || !st || !kdata) return;
    struct kui_armada_movie_input in={
        *(volatile const uint32_t *)(uintptr_t)(kdata+4u),s->diag.last_lba,s->token,s->pending,
        s->diag.sectors_read,{acc[0],acc[1],acc[2],acc[3]},
        kui_armada_movie_ticks_per_ms(*(volatile const uint16_t *)(uintptr_t)0xffd80010u),
        {st->blocks,st->polled,st->overruns,st->starts,st->crc_errors,st->token_bytes,
         st->token_yields,st->repaired,
#if KUI_CE_SCI_SLOW_AFTER_OVERRUN
         st->slow_blocks,st->slow_overruns
#else
         0u,0u
#endif
        }};
#if KUI_ARMADA_CE_HOOK_TIMING
    volatile uint32_t *hook=(volatile uint32_t *)(uintptr_t)KUI_ARMADA_CE_HOOK_TIMING_P2;
    bool opened=(movie.flags&KUI_ARMADA_MOVIE_STARTED)!=0;
#endif
#if KUI_ARMADA_CE_PLAY_TIMING
    uint32_t transport[KUI_ARMADA_PLAY_TRANSPORT];
    kui_armada_ce_stream_transport_play_counts(transport);
    kui_armada_play_sample(&play,&in,transport);
#else
    kui_armada_movie_sample(&movie,&in);
#endif
#if KUI_ARMADA_CE_HOOK_TIMING
    if(!(movie.flags&KUI_ARMADA_MOVIE_STARTED)) return;
    if(!opened) {
        hook_base[0]=hook_end[0]=hook[0];hook_base[1]=hook_end[1]=hook[1];
        hook_base[2]=hook_end[2]=hook[3];hook[2]=0;hook_max=0;
    } else if(kui_armada_movie_lba(in.lba)) {
        hook_end[0]=hook[0];hook_end[1]=hook[1];hook_end[2]=hook[3];hook_max=hook[2];
    }
#endif
}
#if KUI_ARMADA_CE_PLAY_TIMING
#define PLAY_TCOR0 0xffd80008u
#define PLAY_TCNT0 0xffd8000cu
#define PLAY_TCR0 0xffd80010u
#define PLAY_TCR0_UNF 0x100u
/* CE's count and TMU0's, with no tick of CE's between them; an underflow
 * CE has not counted leaves the count after the reload (as the WinCE data
 * probe reads them, wce_probe_reader.inc). Read only. */
static uint32_t play_now_us(void) {
    uint32_t kdata=*(volatile const uint32_t *)(uintptr_t)MOVIE_CE_KERNEL_DATA;
    if(!kdata) return 0u;
    volatile const uint32_t *ms_word=(volatile const uint32_t *)(uintptr_t)(kdata+4u);
    uint32_t ms,count;uint16_t tcr;unsigned tries=0;
    do {
        ms=*ms_word;
        count=*(volatile const uint32_t *)(uintptr_t)PLAY_TCNT0;
        tcr=*(volatile const uint16_t *)(uintptr_t)PLAY_TCR0;
        if(tcr&PLAY_TCR0_UNF) {
            uint32_t again=*(volatile const uint32_t *)(uintptr_t)PLAY_TCNT0;
            if(again>count) count=again;
        }
    } while(ms!=*ms_word && ++tries<4u);
    return kui_armada_play_us(ms,count,(tcr&PLAY_TCR0_UNF)!=0u,
        *(volatile const uint32_t *)(uintptr_t)PLAY_TCOR0,kui_armada_movie_ticks_per_ms(tcr));
}
/* From the transport's bus events (masked GD calls and the SCI interrupt). */
void kui_armada_ce_play_read(uint32_t token,bool pending,bool reading,uint32_t sectors,
    bool produced,uint32_t grants) {
    if(!kui_armada_play_read_due(&play,token,pending,reading,produced)) return;
    kui_armada_play_read(&play,play_now_us(),token,pending,reading,sectors,produced,grants);
}
/* From the music worker, which runs with interrupts enabled: the clock and
 * K-UI's call and interrupt ticks before a step, then the step's time less
 * those of K-UI's GD calls and interrupts within it, recorded masked. */
void kui_armada_ce_play_step_begin(uint32_t mark[3]) {
    const volatile uint32_t *acc=kui_armada_ce_stream_transport_movie_timing();
    mark[0]=play_now_us();mark[1]=acc?acc[0]:0u;mark[2]=acc?acc[2]:0u;
}
void kui_armada_ce_play_step_end(const uint32_t mark[3],uint32_t reserve_bytes,bool urgent) {
    const volatile uint32_t *acc=kui_armada_ce_stream_transport_movie_timing();
    uint32_t now=play_now_us();
    uint32_t per_ms=kui_armada_movie_ticks_per_ms(*(volatile const uint16_t *)(uintptr_t)PLAY_TCR0);
    uint32_t ticks=acc?(acc[0]-mark[1])+(acc[2]-mark[2]):0u;
    uint32_t kui_us=per_ms?ticks/per_ms*1000u+ticks%per_ms*1000u/per_ms:0u;
    uint32_t elapsed=now-mark[0];
    uint32_t saved=worker_mask_begin();
    kui_armada_play_step(&play,elapsed>kui_us?elapsed-kui_us:0u,urgent,reserve_bytes);
    worker_mask_end(saved);
}
#endif
/* The audited entry's bytes are unchanged: its existing calls to these two
 * functions reach same-named wrappers. The poll wrapper samples before the
 * player's unchanged answer; the terminal wrapper rewrites all six rows of
 * the first page after the frozen history copy. */
int kui_armada_ce_stream_needs_deferred_core(void);
void kui_armada_ce_stream_underrun_snapshot_core(struct kui_armada_ce_stream_underrun_snapshot *);
__attribute__((noipa)) int kui_armada_ce_stream_needs_deferred(void) {
    movie_sample();
    return kui_armada_ce_stream_needs_deferred_core();
}
__attribute__((noipa)) void kui_armada_ce_stream_underrun_snapshot(
        struct kui_armada_ce_stream_underrun_snapshot *out) {
    kui_armada_ce_stream_underrun_snapshot_core(out);
    uint32_t rows[KUI_ARMADA_MOVIE_ROWS][5];
    uint32_t per_ms=kui_armada_movie_ticks_per_ms(*(volatile const uint16_t *)(uintptr_t)0xffd80010u);
#if KUI_ARMADA_CE_PLAY_TIMING
    _Static_assert(KUI_ARMADA_PLAY_ROWS==KUI_ARMADA_MOVIE_ROWS,"the report has six timing rows");
    kui_armada_play_rows(&play,per_ms,rows);
#else
    kui_armada_movie_rows(&movie,per_ms,rows);
#endif
#if KUI_ARMADA_CE_HOOK_TIMING
    uint32_t elapsed=movie.end_ms-movie.start_ms;
    uint32_t hook_ms=per_ms?(hook_end[0]-hook_base[0])/per_ms:0u;
    uint32_t hook_values[5]={hook_ms,elapsed?hook_ms*100u/elapsed:0u,hook_end[1]-hook_base[1],
        per_ms?(uint32_t)((uint64_t)hook_max*1000u/per_ms):0u,hook_end[2]-hook_base[2]};
    for(unsigned c=0;c<5u;c++) rows[KUI_ARMADA_MOVIE_ROWS-1u][c]=kui_armada_movie_decimal(hook_values[c]);
#endif
    /* The low reader prints label i with these arrays in this order. */
    uint32_t *targets[KUI_ARMADA_MOVIE_ROWS]={snapshot.binding,snapshot.fault,snapshot.context,
        snapshot.playback,snapshot.buffer,snapshot.cursor};
    for(unsigned r=0;r<KUI_ARMADA_MOVIE_ROWS;r++) {
        for(unsigned c=0;c<5u;c++) targets[r][c]=rows[r][c];
#if KUI_ARMADA_CE_PLAY_TIMING
        snapshot.report_labels[r]=(uint32_t)(uintptr_t)play_labels[r];
#else
        snapshot.report_labels[r]=(uint32_t)(uintptr_t)movie_labels[r];
#endif
    }
}
#endif
static void capture_audio(void) {
    kui_armada_ce_excerpt_snapshot(&audio);
    snapshot.context[0]=audio.caller_sr;snapshot.context[1]=audio.caller_fpscr;
    if(audio.attempts) {
        snapshot.context[2]=audio.current_process;
        snapshot.context[3]=audio.owner_process;snapshot.context[4]=audio.device;
    }
    snapshot.playback[0]=audio.status;snapshot.playback[1]=audio.attempts;
    snapshot.playback[2]=audio.play_ok;snapshot.playback[3]=audio.refused;
    snapshot.playback[4]=audio.last_hresult;
    snapshot.buffer[0]=audio.buffer;snapshot.buffer[1]=audio.caps_flags;
    snapshot.buffer[2]=audio.caps_bytes;snapshot.buffer[3]=audio.free_voices;
    snapshot.buffer[4]=audio.pcm_crc32;
    snapshot.cursor[0]=audio.command;snapshot.cursor[1]=audio.first;
    snapshot.cursor[2]=audio.last;snapshot.cursor[3]=audio.play_cursor;
    snapshot.cursor[4]=audio.write_cursor;
#if KUI_ARMADA_CE_STREAM
    uint32_t progress[3];
    kui_armada_ce_stream_progress(progress);
    snapshot.binding[2]=progress[0];snapshot.binding[3]=progress[1];snapshot.binding[4]=progress[2];
    uint32_t fault[5];
    kui_armada_ce_stream_fault(fault);
    if(fault[0]) for(unsigned i=0;i<5u;i++) snapshot.fault[i]=fault[i];
    kui_armada_ce_stream_trace_snapshot(&snapshot.trace);
    static const char labels[11][40]={
        "GD BIND SOURCE GAPS WORKER", "AUDIO WHY NODE VALUE EXPECT DETAIL",
#if KUI_ARMADA_CE_STREAM_RESTART
        "RESTARTS FREED CURRENT OWNER DEVICE", /* kui_armada_ce_excerpt_snapshot */
#else
        "SR FPSCR CURRENT OWNER DEVICE",
#endif
        "STREAM ATTEMPT PLAY REFUSED HR",
#if KUI_ARMADA_CE_STREAM_MANATEE
        "DRIVER PHASE GAP EVENTS MORE", /* kui_armada_ce_excerpt_snapshot */
#else
        "BUFFER CAPS BYTES VOICES CRC",
#endif
        "CMD FIRST LAST PLAYCUR WRITECUR",
        "EVENTS SAMPLES VISIT-MS JOB-MS JOBS", "LAST SIX AUDIO EVENTS",
        "LAST SIX ONE-SECOND SAMPLES", "CODE MS SOURCE READY AUX",
        "5S PER PAGE - POWER OFF TO EXIT"};
    for(unsigned i=0;i<11u;i++) snapshot.report_labels[i]=(uint32_t)(uintptr_t)labels[i];
    kui_armada_ce_stream_underrun_snapshot(&snapshot.underrun);
    static const char underrun_labels[8][40]={
        "LAST UNDERRUN - FROZEN CONTEXT",
        "MS READY DELTA STAGED READ-MS",
        "ENTRY-GAP SLEEP OBS-MS SRCAGE RINGAGE",
        "STATUS OWNER READ-BYTES TOTAL RETRIES",
        "DATA-D AUDIO-D PRE-D YIELD-D COPY-D",
        "MS SOURCE READY STAGED FLAGS",
        "MS SOURCE READY STAGED FLAGS",
        "MS SOURCE READY STAGED FLAGS"};
    for(unsigned i=0;i<8u;i++)
        snapshot.underrun_labels[i]=(uint32_t)(uintptr_t)underrun_labels[i];
#endif
}
const struct kui_armada_ce_excerpt_entry_snapshot *kui_armada_ce_bind_probe(
    uint32_t function,uint32_t command,int32_t result,uint32_t request_address)
    __attribute__((section(".entry")));
const struct kui_armada_ce_excerpt_entry_snapshot *kui_armada_ce_bind_probe(
    uint32_t function,uint32_t command,int32_t result,uint32_t request_address) {
#if KUI_ARMADA_CE_STREAM
    if(function==KUI_ARMADA_CE_STREAM_BUS_EVENT)
        return (const struct kui_armada_ce_excerpt_entry_snapshot *)(uintptr_t)
            kui_armada_ce_stream_transport_event(command,request_address);
    /* Bootstrap may issue INIT/RESET, audio controls, EXEC or a terminal
     * report. None may change controller state before the relay's zero-state
     * proof. The stage attaches the immutable low bus only after all checks.
     * This return precedes even the deferred-field clear or snapshot read. */
    if(!kui_armada_ce_stream_transport_attached()) return &snapshot;
#endif
    snapshot.deferred=0;
    if(function==UINT32_MAX) {capture_audio();return &snapshot;}
#if KUI_ARMADA_CE_STREAM
    if((function==KUI_GD_EXEC || function==KUI_GD_CHECK) && !request_address) {
        if(kui_armada_ce_stream_needs_deferred())
            snapshot.deferred=(uint32_t)(uintptr_t)kui_armada_ce_excerpt_deferred;
        return &snapshot;
    }
#endif
    if(function!=KUI_GD_REQUEST || result<=0 ||
       (command!=KUI_RETAIL_GD_PLAY && command!=KUI_RETAIL_GD_PLAY2 &&
        command!=KUI_RETAIL_GD_PAUSE && command!=KUI_RETAIL_GD_RELEASE && command!=KUI_GD_STOP))
        return &snapshot;
    if(snapshot.binding[0]!=UINT32_MAX) ++snapshot.binding[0];
    /* The resident's own static request is admitted only as aligned direct
     * RAM. Neither caller parameters nor a CE virtual pointer are followed. */
    if((request_address&3u) || request_address<0x8c008300u ||
       request_address>0x8c00d800u-sizeof(struct kui_armada_ce_excerpt_request)) {
        snapshot.binding[1]=KUI_ARMADA_CE_LIVE_ARGUMENT;return &snapshot;
    }
    const struct kui_armada_ce_excerpt_request *request=
        (const struct kui_armada_ce_excerpt_request *)(uintptr_t)request_address;
    if(request->deferred_available!=1u) {
        if(snapshot.binding[4]!=UINT32_MAX) ++snapshot.binding[4];
#if !KUI_ARMADA_CE_STREAM
        return &snapshot;
#endif
    }
#if KUI_ARMADA_CE_STREAM
    if(kui_armada_ce_excerpt_queue(NULL,command,request->first,request->last,request->repeat)) {
        if(snapshot.binding[3]!=UINT32_MAX) ++snapshot.binding[3];
        if(request->deferred_available==1u)
            snapshot.deferred=(uint32_t)(uintptr_t)kui_armada_ce_excerpt_deferred;
    }
#else
    enum kui_armada_ce_live_status status=bind_now(false);
    snapshot.binding[1]=(uint32_t)status;snapshot.binding[2]=live.reads;
    if(status!=KUI_ARMADA_CE_LIVE_OK) return &snapshot;
    make_binding(&binding,&live);
    if(kui_armada_ce_excerpt_queue(&binding,command,request->first,request->last,request->repeat)) {
        if(snapshot.binding[3]!=UINT32_MAX) ++snapshot.binding[3];
        snapshot.deferred=(uint32_t)(uintptr_t)kui_armada_ce_excerpt_deferred;
    }
#endif
    return &snapshot;
}
