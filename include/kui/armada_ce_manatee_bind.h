/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_MANATEE_BIND_H
#define KUI_ARMADA_CE_MANATEE_BIND_H
/* KUI_CE_CDDA_OUTPUT=manatee (docs/wince-cdda-manatee.md): the process the CD
 * music plays for, and coredll's functions in it, for a game without
 * DirectSound. In place of the two sound DLLs the process is known by
 * mapledev.dll: a game loads it, and no program or driver of the kernel's own
 * does (tools/wince_cdda_bam4_kernels.py checks their imports). It is in these
 * kernels' ROM, where its table entry names it; Super Runabout's discs carry a
 * copy as well (WINCE/MAPLEDEV.DLL, SHA-256 06f0c6da389d...), and the kernel
 * looks for a file first. A module from a file has the file's handle in place
 * of the table entry, so that copy is known by its size and its four sections.
 * The module only tells which process is the game's; no word of it is used.
 * The functions have the signatures of the DirectSound ones in kui/armada_ce_live_sound.h,
 * and the same rules: metadata is read twice, and nothing is published before
 * every word read agrees. */
#include "kui/armada_ce_live_sound.h"
#include "kui/armada_ce_stream_initial_word.h"

#define KUI_ARMADA_CE_MAPLEDEV_FILE_SPAN 0x11000u
#define KUI_ARMADA_CE_MAPLEDEV_FILE_SECTIONS 4u
struct kui_armada_ce_manatee_view {
    struct kui_armada_ce_stream_initial_owner owner;
    uint32_t current,head,low,high,links,game,game_attach,refs[2];
    struct kui_armada_ce_live_module coredll;
};
/* One reading of the module list and the process table, through canonical P1
 * RAM only: the one process with both modules. */
static inline enum kui_armada_ce_live_status kui_armada_ce_manatee_view(
    struct kui_armada_ce_live_workspace *w,struct kui_armada_ce_manatee_view *v) {
    uint32_t p1,node;
    memset(v,0,sizeof(*v));
    w->links=0;w->failure=KUI_ARMADA_CE_LIVE_READ;
    if(!kui_armada_ce_live_physical(w,KUI_ARMADA_CE_LIVE_CURRENT_PROCESS,&v->current) ||
       !kui_armada_ce_live_physical(w,KUI_ARMADA_CE_LIVE_HEAP_LOW,&v->low) ||
       !kui_armada_ce_live_physical(w,KUI_ARMADA_CE_LIVE_HEAP_HIGH,&v->high) ||
       !kui_armada_ce_live_physical(w,KUI_ARMADA_CE_LIVE_MODULE_HEAD,&v->head)) return w->failure;
    if(!kui_armada_ce_ram_table_p1(v->low,&p1) || v->high<=v->low || v->high>0x8d000000u)
        return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_HEAP,v->head,v->low,v->high,0u);
    if(v->current<KUI_ARMADA_CE_LIVE_PROCESS_BASE ||
       v->current>=KUI_ARMADA_CE_LIVE_PROCESS_BASE+32u*KUI_ARMADA_CE_LIVE_PROCESS_STRIDE ||
       (v->current-KUI_ARMADA_CE_LIVE_PROCESS_BASE)%KUI_ARMADA_CE_LIVE_PROCESS_STRIDE)
        return KUI_ARMADA_CE_LIVE_OWNER;
    for(node=v->head;node;) {
        if(w->links==KUI_ARMADA_CE_LIVE_MODULE_LIMIT) return KUI_ARMADA_CE_LIVE_BUDGET;
        if(!kui_armada_ce_ram_table_p1(node,&p1) || node<v->low || node>=v->high || v->high-node<180u)
            return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_NODE,node,v->low,v->high,w->links);
        for(unsigned i=0;i<w->links;i++) if(w->link[i].node==node)
            return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_CYCLE,node,node,0u,w->links);
        struct kui_armada_ce_live_link *link=&w->link[w->links++];
        uint32_t self;
        link->node=node;
        if(!kui_armada_ce_live_physical(w,node,&self) ||
           !kui_armada_ce_live_physical(w,node+4u,&link->next) ||
           !kui_armada_ce_live_physical(w,node+96u,&link->toc) ||
           !kui_armada_ce_live_physical(w,node+100u,&link->kind)) return w->failure;
        if(self!=node)
            return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_SELF,node,self,node,w->links);
        if((link->kind&255u)==3u && link->toc==KUI_ARMADA_CE_LIVE_COREDLL_TOC) {
            if(v->coredll.node)
                return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_CYCLE,node,v->coredll.node,0u,2u);
            enum kui_armada_ce_live_status status=kui_armada_ce_live_module_fields(w,node,&v->coredll,2u,3u);
            if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
        }
        bool named=(link->kind&255u)==3u && link->toc==KUI_ARMADA_CE_LIVE_MAPLEDEV_TOC;
        if((link->kind&255u)==2u) {
            uint32_t span,count;
            if(!kui_armada_ce_live_physical(w,node+124u,&span) ||
               !kui_armada_ce_live_physical(w,node+112u,&count)) return w->failure;
            named=span==KUI_ARMADA_CE_MAPLEDEV_FILE_SPAN &&
                (count&0xffffu)==KUI_ARMADA_CE_MAPLEDEV_FILE_SECTIONS;
        }
        if(named) {
            if(v->game)
                return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_CYCLE,node,v->game,0u,3u);
            v->game=node;
            if(!kui_armada_ce_live_physical(w,node+12u,&v->game_attach)) return w->failure;
        }
        node=link->next;
    }
    v->links=w->links;
    if(!v->game || !v->coredll.node)
        return kui_armada_ce_live_module_fail(w,KUI_ARMADA_CE_LIVE_FAULT_MISSING,v->game,0u,v->coredll.node,w->links);
    for(unsigned i=0;i<32u;i++) {
        if(!(v->game_attach&v->coredll.attach&(UINT32_C(1)<<i))) continue;
        uint32_t process=KUI_ARMADA_CE_LIVE_PROCESS_BASE+KUI_ARMADA_CE_LIVE_PROCESS_STRIDE*i;
        uint32_t index,slot,handle,refs[2];
        if(!kui_armada_ce_live_physical(w,process,&index) ||
           !kui_armada_ce_live_physical(w,process+12u,&slot) ||
           !kui_armada_ce_live_physical(w,process+8u,&handle) ||
           !kui_armada_ce_live_physical(w,v->game+16u+4u*(i/2u),&refs[0]) ||
           !kui_armada_ce_live_physical(w,v->coredll.node+16u+4u*(i/2u),&refs[1])) return w->failure;
        if((index&255u)!=i || slot!=((i+1u)<<25) || !handle || handle==UINT32_MAX || v->owner.process ||
           !((refs[0]>>(16u*(i&1u)))&0xffffu) || !((refs[1]>>(16u*(i&1u)))&0xffffu)) {
            kui_armada_ce_live_witness(w,KUI_ARMADA_CE_LIVE_FAULT_ATTACH,process,slot,
                (i+1u)<<25,v->game_attach);
            return KUI_ARMADA_CE_LIVE_OWNER;
        }
        v->owner=(struct kui_armada_ce_stream_initial_owner){process,slot,handle,i};
        v->refs[0]=refs[0];v->refs[1]=refs[1];
    }
    return v->owner.process?KUI_ARMADA_CE_LIVE_OK:KUI_ARMADA_CE_LIVE_OWNER;
}
/* The same reading twice. What a view holds is every word that chose it. */
static inline enum kui_armada_ce_live_status kui_armada_ce_manatee_stable_view(
    struct kui_armada_ce_live_workspace *w,struct kui_armada_ce_manatee_view *v) {
    struct kui_armada_ce_manatee_view again;
    enum kui_armada_ce_live_status status=kui_armada_ce_manatee_view(w,v);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    status=kui_armada_ce_manatee_view(w,&again);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    const uint32_t *a=(const uint32_t *)(const void *)v,*b=(const uint32_t *)(const void *)&again;
    for(unsigned i=0;i<sizeof(again)/sizeof(uint32_t);i++) if(a[i]!=b[i]) {
        kui_armada_ce_live_witness(w,KUI_ARMADA_CE_LIVE_FAULT_MAPPING,i,b[i],a[i],0u);
        return KUI_ARMADA_CE_LIVE_CHANGED;
    }
    return KUI_ARMADA_CE_LIVE_OK;
}
static inline bool kui_armada_ce_manatee_workspace(
    uint32_t ttb,uint32_t ccr,kui_armada_ce_ram_read32 read32,void *context,
    struct kui_armada_ce_live_workspace *w) {
    uint32_t p1;
    if(!w || !read32 || !kui_armada_ce_ram_table_p1(ttb,&p1)) return false;
    memset(w,0,sizeof(*w));
    w->read32=read32;w->context=context;w->ttb=ttb;w->ccr=ccr;
    return true;
}
static inline enum kui_armada_ce_live_status kui_armada_ce_manatee_discover_owner(
    uint32_t ttb,uint32_t ccr,kui_armada_ce_ram_read32 read_table,void *context,
    struct kui_armada_ce_live_workspace *w,struct kui_armada_ce_stream_initial_owner *out) {
    struct kui_armada_ce_manatee_view v;
    if(!out) return KUI_ARMADA_CE_LIVE_ARGUMENT;
    memset(out,0,sizeof(*out));
    if(!kui_armada_ce_manatee_workspace(ttb,ccr,read_table,context,w)) return KUI_ARMADA_CE_LIVE_ARGUMENT;
    if((ccr&0xa1u)!=1u) return KUI_ARMADA_CE_LIVE_CACHE;
    enum kui_armada_ce_live_status status=kui_armada_ce_manatee_stable_view(w,&v);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    memset(w->fault,0,sizeof(w->fault));*out=v.owner;
    return KUI_ARMADA_CE_LIVE_OK;
}
/* The owner and coredll, for a caller in the owner's own context: the fields
 * of the sound binding that do not name DirectSound; the others stay 0. */
static inline enum kui_armada_ce_live_status kui_armada_ce_manatee_bind(
    uint32_t ttb,uint32_t ccr,kui_armada_ce_ram_read32 read32,void *context,
    kui_armada_ce_ram_read_mapped mapped32,bool native_values,
    struct kui_armada_ce_live_workspace *w,struct kui_armada_ce_live_sound *out) {
    struct kui_armada_ce_manatee_view v;
    if(!out) return KUI_ARMADA_CE_LIVE_ARGUMENT;
    memset(out,0,sizeof(*out));
    if((native_values && !mapped32) || !kui_armada_ce_manatee_workspace(ttb,ccr,read32,context,w))
        return KUI_ARMADA_CE_LIVE_ARGUMENT;
    w->mapped32=mapped32;w->native_values=native_values;
    if((ccr&0xa1u)!=1u) return KUI_ARMADA_CE_LIVE_CACHE;
    enum kui_armada_ce_live_status status=kui_armada_ce_manatee_stable_view(w,&v);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    w->coredll=v.coredll;
    uint32_t code=v.owner.slot|(v.coredll.base&0x01ffffffu);
    if((status=kui_armada_ce_live_sections(w,&w->coredll,2u,false))!=KUI_ARMADA_CE_LIVE_OK ||
       (status=kui_armada_ce_live_crc_range(w,code+KUI_ARMADA_CE_LIVE_ENTER_RVA,32u,KUI_ARMADA_CE_LIVE_ENTER_CRC))!=
           KUI_ARMADA_CE_LIVE_OK ||
       (status=kui_armada_ce_live_crc_range(w,code+KUI_ARMADA_CE_LIVE_LEAVE_RVA,32u,KUI_ARMADA_CE_LIVE_LEAVE_CRC))!=
           KUI_ARMADA_CE_LIVE_OK ||
       (status=kui_armada_ce_live_sections(w,&w->coredll,2u,true))!=KUI_ARMADA_CE_LIVE_OK) return status;
    memset(w->fault,0,sizeof(w->fault));
    out->current_process=v.current;out->owner_process=v.owner.process;
    out->owner_index=v.owner.index;out->owner_slot=v.owner.slot;
    out->coredll_module=v.coredll.node;out->coredll_base=v.coredll.base;
    out->enter_cs=code+KUI_ARMADA_CE_LIVE_ENTER_RVA;out->leave_cs=code+KUI_ARMADA_CE_LIVE_LEAVE_RVA;
    out->reads=w->reads;
    return KUI_ARMADA_CE_LIVE_OK;
}
/* coredll's functions for the worker thread, as the DirectSound binding admits
 * them: the same RVAs and code CRCs, in the owner's slot. */
static inline enum kui_armada_ce_live_status kui_armada_ce_manatee_api_bind(
    struct kui_armada_ce_live_workspace *w,const struct kui_armada_ce_live_sound *sound,
    struct kui_armada_ce_live_stream_api *out) {
#if defined(KUI_WINCE_CDDA_WORMS) && KUI_WINCE_CDDA_WORMS == 1
    static const uint32_t rva[11]={KUI_WORMS_CE_COREDLL_CREATE_THREAD_RVA,KUI_WORMS_CE_COREDLL_RESUME_THREAD_RVA,
        KUI_WORMS_CE_COREDLL_SLEEP_RVA,KUI_WORMS_CE_COREDLL_SET_THREAD_PRIORITY_RVA,KUI_WORMS_CE_COREDLL_WAIT_SINGLE_RVA,
        KUI_WORMS_CE_COREDLL_CLOSE_HANDLE_RVA,KUI_WORMS_CE_COREDLL_VIRTUAL_ALLOC_RVA,KUI_WORMS_CE_COREDLL_VIRTUAL_FREE_RVA,
        KUI_WORMS_CE_COREDLL_SET_KMODE_RVA,KUI_WORMS_CE_COREDLL_FLUSH_CACHE_RVA,KUI_WORMS_CE_COREDLL_TICK_COUNT_RVA};
#else
    static const uint32_t rva[11]={0x8d20u,0x8814u,0x8708u,0x8834u,0x877cu,0x852cu,
        0x88acu,0x88b4u,0x8c44u,0x8cd8u,0x890cu};
#endif
    static const uint32_t bytes[11]={8u,8u,32u,8u,32u,8u,8u,8u,20u,8u,8u};
    static const uint32_t crc[11]={0xc1eabb03u,0xd3f7581fu,0xa6a3bf77u,0xe1c13a9du,
        0xddf88da0u,0x4dcea5a7u,0x3a94fd2au,0x08a29fa8u,0x7ae32575u,0x914c763fu,0xdce3a077u};
    if(!out) return KUI_ARMADA_CE_LIVE_ARGUMENT;
    memset(out,0,sizeof(*out));
    if(!w || !sound || !w->read32 || !sound->owner_process || !sound->coredll_module ||
       sound->coredll_module!=w->coredll.node || sound->coredll_base!=w->coredll.base) return KUI_ARMADA_CE_LIVE_ARGUMENT;
    struct kui_armada_ce_live_stream_api result={0};
    uint32_t *target[11]={&result.create_thread,&result.resume_thread,&result.sleep,&result.set_thread_priority,
        &result.wait_single,&result.close_handle,&result.virtual_alloc,&result.virtual_free,
        &result.set_kmode,&result.flush_instruction_cache,&result.get_tick_count};
    const uint32_t code=sound->owner_slot|(sound->coredll_base&0x01ffffffu);
    for(unsigned i=0;i<11u;i++) {
        *target[i]=code+rva[i];
        enum kui_armada_ce_live_status status=kui_armada_ce_live_crc_range(w,*target[i],bytes[i],crc[i]);
        if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    }
    result.owner_process=sound->owner_process;result.owner_slot=sound->owner_slot;
    result.coredll_module=sound->coredll_module;
    result.enter_cs=sound->enter_cs;result.leave_cs=sound->leave_cs;
    /* No sound buffer: the word stays a proven address, and is never called. */
    result.buffer_set_position=result.get_tick_count;
    struct kui_armada_ce_manatee_view v;
    enum kui_armada_ce_live_status status=kui_armada_ce_manatee_view(w,&v);
    if(status!=KUI_ARMADA_CE_LIVE_OK) return status;
    if(v.owner.process!=sound->owner_process || v.owner.slot!=sound->owner_slot ||
       v.current!=sound->current_process || v.coredll.node!=w->coredll.node || v.coredll.base!=w->coredll.base ||
       v.coredll.sections!=w->coredll.sections) return KUI_ARMADA_CE_LIVE_CHANGED;
    if((status=kui_armada_ce_live_sections(w,&w->coredll,2u,true))!=KUI_ARMADA_CE_LIVE_OK) return status;
    result.owner_handle=v.owner.handle;
    *out=result;
    return KUI_ARMADA_CE_LIVE_OK;
}
#endif
