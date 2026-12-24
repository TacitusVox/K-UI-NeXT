/* SPDX-License-Identifier: GPL-3.0-only */
/* Runs for the CD music reader (docs/cdda-run-spec.md): a plain read into
 * main memory that no window serves is received many blocks at a time,
 * straight into the part of its destination it has not reached yet, and
 * sorted out from there at each visit. docs/background-run-spec.md 3 is the
 * stand-alone reader's run, console-run there; the rules are its rules.
 *
 * This is the worker's part, called by the auxiliary through the player's
 * entry (src/loader/toy_cdda_player.c): who gets a run and when, as
 * src/loader/retail_async.c's run_plain, run_take and run_end are for the
 * stand-alone reader. The reception and its sorting are the auxiliary's
 * (src/loader/toy_cdda_run_aux.inc) and reach this code as the call's
 * port. The low reader is not changed.
 *
 * The call rule (docs/background-call-spec.md 5): no visit waits for a run
 * in flight. */
enum { RUN_MIN=4096u, RUN_MAX=65536u, RUN_LINE=32u, RUN_VISIT_BLOCKS=64u, RUN_SHORT=4u,
       RUN_BACKOFF=64u, RUN_WIRE_BLOCK=516u, RUN_SLACK=1024u, RUN_RETRIES=8u };
/* The report's four counts first: runs armed, runs that ended with fewer
 * than four blocks taken, blocks taken from runs, runs that ended on a
 * block that failed its check. Then the receiver of the run that is held,
 * copied from the call that armed it, and its reception (not idle: a run is
 * held); resume: no run before this card block (the rate rule); token: the
 * read the rate rule and the run belong to; taken: blocks this run has
 * brought, up to four; short_once: the run before this one, of the same
 * read, was short; looks: calls since a run was last armed that found
 * the low reader's own block still coming. */
static struct toy_run {
    uint32_t arms, shorts, blocks, returned;
    struct kui_toy_cdda_run_port port;
    struct kui_toy_cdda_run run;
    uint32_t resume, token;
    uint8_t taken, short_once;
#if KUI_TOY_CDDA_RUN_FIX
    uint8_t looks;
#endif
} toy_run;
/* The run is over: its reception ended if it still went, and the rate
 * rule's count (two runs in a row that brought fewer than four blocks: no
 * run for the next 64 card blocks). */
static void toy_run_end(kui_retail_async_region_type *r) {
    struct toy_run *n=&toy_run;
    n->port.stop(&n->run,r);
    if(n->taken<RUN_SHORT) {
        ++n->shorts;
        if(n->short_once)n->resume=r->engine.cursor.block+RUN_BACKOFF;
        n->short_once^=1u;
    } else n->short_once=0u;
    n->taken=0u;
}
/* One block into the game's read, as the low reader's delivery counts it. */
static void toy_run_feed(kui_retail_async_region_type *r,const struct kui_native_ra_low_ops *ops,
    const uint8_t *block) {
    struct kui_retail_async *e=&r->engine;
    e->retries=0u;
    if(ops->feed(&e->cursor,block)!=KUI_GAME_OK)e->failed=KUI_GD_ERROR_IO;
    ++e->since;
    if(e->in_irq)++e->stats.irq_blocks;
    else ++e->stats.call_blocks;
    /* No run and no block taken before one ends a read (the region lies
     * above the output still to come): the read's last block is the low
     * reader's, with its own account of the end. Were it otherwise, the
     * read must still not go on. */
    if(e->cursor.done==e->cursor.count)e->active=0u;
}
/* A plain read into main memory that takes more blocks, on a bus the low
 * reader holds. */
static bool toy_run_plain(const kui_retail_async_region_type *r) {
    const struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    return e->active && !e->failed && s->pending && s->token==e->token &&
        (s->command==KUI_GD_DMAREAD || s->command==KUI_GD_PIOREAD) &&
        (e->destination>>24)==0x8cu && !r->shared.stream.toy_suite_active &&
        e->native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&
        r->shared.port.acquired && !r->shared.port.fault;
}
/* Every visit, before anything else looks at the card: a run whose read is
 * no longer the one it was armed for, or takes no more blocks, is ended.
 * The game has its destination back before the call that ended the read
 * returns (the low reader visits after an abort, an initialisation and a
 * reset, and at every delivery). No run outlives a visit that quiesces or
 * resets the reader. */
static void toy_run_guard(kui_retail_async_region_type *r,uint32_t event) {
    const struct toy_run *n=&toy_run;
    /* The stream's timer visit reads no request state, with a run as
     * without one. */
    if(!n->run.state || event==KUI_NATIVE_RA_WIRE_TIMER)return;
    if(event==KUI_NATIVE_RA_QUIESCE || event==KUI_NATIVE_RA_RESET ||
       !toy_run_plain(r) || n->token!=r->engine.token)toy_run_end(r);
}
/* A delivery visit with a run held: its blocks into the read, in their
 * order, at most 64 a visit. True: the visit is done (the next block has
 * not arrived and the run still goes: no visit waits for it). False: no
 * run is held, or it is over and the visit goes on as one without a run,
 * with what it still waits for in the call. */
static bool toy_run_harvest(kui_retail_async_region_type *r,const struct kui_native_ra_low_ops *ops,
    struct kui_toy_cdda_run_call *call) {
    struct kui_retail_async *e=&r->engine;
    struct toy_run *n=&toy_run;
    enum kui_sci_stream_result result=KUI_SCI_STREAM_OK;
    uint32_t fed=0u;
    if(!n->run.state)return false;
    for(;;) {
        uint32_t at=0u;
        if(fed>=RUN_VISIT_BLOCKS)return true;
        const uint8_t *block=n->port.next(&n->run,r,&at,&result);
        if(!block && result==KUI_SCI_STREAM_PENDING)return true;
        if(!block || at!=e->cursor.block)break;
        toy_run_feed(r,ops,block);
        ++fed;++n->blocks;
        if(n->taken<RUN_SHORT)++n->taken;
        if(!e->active || e->failed) {
            toy_run_end(r);
            return true;
        }
        /* The read goes on at a card block the run does not bring next
         * (its extent ended): nothing more of the run is of use. */
        if(e->cursor.block!=n->run.lba)break;
    }
    toy_run_end(r);
    /* A bad block is read again by the low reader's stream, which counts
     * its own failures. */
    if(result==KUI_SCI_STREAM_CRC)++n->returned;
    call->wait=call->wait>fed?call->wait-fed:0u;
    return false;
}
/* The region a run armed now would have: the destination above the output
 * already delivered and one block's margin, as far as the blocks this
 * extent still has for the read can reach, in whole lines. Its length, at
 * most RUN_MAX; 0: too little is left for a run (the read's tail). */
static uint32_t toy_run_region(const kui_retail_async_region_type *r,uint32_t *base_out) {
    const struct kui_retail_async *e=&r->engine;
    const struct kui_retail_cursor *c=&e->cursor;
    const uint32_t sector=c->raw?KUI_GAME_RAW_BYTES:KUI_GAME_DATA_BYTES;
#if KUI_TOY_CDDA_RUN_FIX
    /* The sector's header counts as output: at most 24 bytes further up
     * than the output goes, and nothing else of the rule moves. */
    const uint32_t from=e->destination+c->done*sector+c->offset;
#else
    const uint32_t header=c->raw?0u:kui_retail_track_header_bytes(&c->manifest->slots[c->track].track);
    const uint32_t from=e->destination+c->done*sector+(c->offset>header?c->offset-header:0u);
#endif
#if KUI_TOY_CDDA_RUN_FIX
    /* The window had delivered further into this read before it gave the
     * read back (toy_ahead_restart): what it delivered is the game's
     * already, and no raw byte may go over it. The low reader's single
     * blocks write the same bytes again until the read is past them. */
    if(r->shared.service.completed_bytes>c->done*sector)return 0u;
#endif
    uint32_t end=e->destination+c->count*sector;
    const uint32_t room=c->run*RUN_WIRE_BLOCK+RUN_SLACK;
#if KUI_TOY_CDDA_RUN_FIX
    /* First whether anything is left at all: with a header counted, the
     * last sector's end can lie above the destination's. */
    const uint32_t base=(from+512u+RUN_LINE-1u)&~(uint32_t)(RUN_LINE-1u);
    if(base>=end)return 0u;
    if(end-from>room)end=from+room;
    end&=~(uint32_t)(RUN_LINE-1u);
    if(end-base<RUN_MIN)return 0u;
#else
    if(end-from>room)end=from+room;
    const uint32_t base=(from+512u+RUN_LINE-1u)&~(uint32_t)(RUN_LINE-1u);
    end&=~(uint32_t)(RUN_LINE-1u);
    if(end<=base || end-base<RUN_MIN)return 0u;
#endif
    *base_out=base;
    return end-base>RUN_MAX?RUN_MAX:end-base;
}
/* A delivery visit with no run held, for a read the window and the movie
 * path have left to the low reader. A plain read with room for a run waits
 * for no single block: the low reader's own block, begun by an earlier
 * visit, is taken here when it has arrived, and with its stream paused in
 * front of the read's next block the run is armed. True: the visit is done.
 * False: the low reader delivers, with what it waits for in the call. */
static bool toy_run_begin(kui_retail_async_region_type *r,const struct kui_native_ra_low_ops *ops,
    struct kui_toy_cdda_run_call *call) {
    struct kui_retail_async *e=&r->engine;
    struct toy_run *n=&toy_run;
    enum kui_sci_stream_result result=KUI_SCI_STREAM_OK;
    uint32_t base=0u,bytes;
    if(n->run.state || !toy_run_plain(r))return false;
    if(n->token!=e->token) {
        /* The rate rule starts afresh with every read. */
        n->token=e->token;
        n->resume=e->cursor.block;
        n->short_once=0u;
    }
#if KUI_TOY_CDDA_RUN_FIX
    /* Only the 64 card blocks before `resume` are held off. A file that
     * goes on lower on the card than where the read began is not. */
    if(n->resume-e->cursor.block-1u<RUN_BACKOFF || !toy_run_region(r,&base))return false;
#else
    if((int32_t)(e->cursor.block-n->resume)<0 || !toy_run_region(r,&base))return false;
#endif
    call->wait=0u;
    if(ops->busy()) {
        result=ops->poll(e->in_irq!=0u);
#if KUI_TOY_CDDA_RUN_FIX
        /* A block whose reception has stopped would be looked at for ever.
         * Every 256th call that finds one still coming, with no run armed
         * in between, goes to the low reader with a wait for one block: that wait has a limit, and
         * the block then counts as failed. No interrupt ever waits. */
        if(result==KUI_SCI_STREAM_PENDING) {
            if(e->in_irq || ++n->looks)return true;
            call->wait=1u;
            return false;
        }
#else
        if(result==KUI_SCI_STREAM_PENDING)return true;
#endif
        if(result!=KUI_SCI_STREAM_OK)goto failed;
    }
    if(r->shared.stream.arrived==e->cursor.block+1u) {
        const uint8_t *block=ops->take(e->cursor.block,&result);
        if(block) {
            toy_run_feed(r,ops,block);
            if(!e->active || e->failed)return true;
        } else if(result==KUI_SCI_STREAM_CRC)goto failed;
        /* Otherwise it was not there after all: the low reader fetches. */
    }
    /* The fed block moved the output: the region is taken again. */
    bytes=toy_run_region(r,&base);
    if(!bytes)return false;
    n->port=call->port;
    const int armed=n->port.arm(&n->run,r,base,bytes,e->cursor.block);
    if(armed>0) {
        n->taken=0u;
#if KUI_TOY_CDDA_RUN_FIX
        n->looks=0u;
#endif
        ++n->arms;
        return true;
    }
    /* Not armed. Zero: the stream is not paused in front of the read's
     * block; the low reader starts it and a later visit arms. Less: the
     * channel or the port refused; single blocks for a while. */
    if(armed<0)n->resume=e->cursor.block+RUN_BACKOFF;
    return false;
failed:
    /* An overrun, a bad block, a channel someone else took: one of the
     * read's retries as the low reader counts them, and single blocks for
     * a while. */
    if(++e->retries>RUN_RETRIES || result==KUI_SCI_STREAM_RESET)e->failed=KUI_GD_ERROR_IO;
    n->resume=e->cursor.block+RUN_BACKOFF;
    return false;
}
