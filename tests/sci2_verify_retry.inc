/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the actual diskio request, transfer lock, music permit and
 * shutdown latch. Only the device and the checksum callback are simulated. */
enum { VERIFY_SECTOR=12345u, VERIFY_LIMIT=256u };
static struct {
    uint32_t count;
    uint8_t *dst;
    unsigned attempts,checks,replays,callbacks;
} replay;

static void verify_step(void *arg,uint32_t blocks) {
    assert(arg==&replay && blocks==15);
    ++replay.callbacks;
}

static void verify_cid(struct kui_vmu_sd_identity *id) {
    /* A live CMD10 inside the original window on either side of the
     * bounded read. A changed card has the same capacity and addressing. */
    assert(s.transfer && s.rx && replay.attempts==1 && replay.checks==replay.replays);
    ++replay.checks;
    if(s.fault==VERIFY_ID_STOP) s.stop=true;
    if(s.fault==VERIFY_ID_PENDING) s.busy=true;
    if((s.fault==VERIFY_SWAP_BEFORE && replay.checks==1) ||
       (s.fault==VERIFY_SWAP_AFTER && replay.checks==2)) id->cid[15]^=1;
}

static enum sci2_result verify_fetch(bool stream,struct sci2_reader *r,struct sci2_card *c,
                                     uint32_t lba,uint32_t count,uint8_t *out) {
    assert(lba==s.start+VERIFY_SECTOR && count==replay.count && out==replay.dst);
    assert(kui_block_range(lba,count,c->blocks));
    if(!stream && replay.attempts) {
        assert(s.job==VERIFY_PASS && s.rx && !s.stop && !s.busy);
        assert(replay.checks==1 && !replay.replays && !c->on_dma);
        ++replay.replays;
        if(s.fault==VERIFY_REPLAY_TIMEOUT) return SCI2_TIMEOUT;
        if(s.fault==VERIFY_REPLAY_CRC) return SCI2_CRC;
        if(s.fault==VERIFY_REPLAY_POISON) {s.port->poisoned=true;return SCI2_POISONED;}
        if(s.fault==VERIFY_REPLAY_FAULT) s.port->fault="DMA short";
        memset(out,0x56,count*512u);
        return SCI2_OK;
    }
    assert(stream==(s.job!=BOUNDED_PASS) && r->burst_blocks==(s.job==VERIFY_PASS ||
           s.job==WRITE_PASS || s.job==EDIT?15u:2u));
    assert(c->on_dma==verify_step && c->arg==&replay);
    ++replay.attempts;
    if(count>=15 && s.rx) c->on_dma(c->arg,15); /* Work on the previous buffer. */
    if(replay.attempts==2 && s.fault==VERIFY_RECOVER) {
        memset(out,0xab,count*512u);
        return SCI2_OK;
    }
    /* A stream can deliver part of the request before the timeout. The
     * bounded read must overwrite that prefix as well as the rest. */
    memset(out,0xe1,count*256u);
    switch(s.fault) {
        case VERIFY_STOP: s.stop=true;break;
        case VERIFY_PENDING: s.busy=true;break;
        case VERIFY_RESET: s.fault=RESET;break;
        case VERIFY_NO_READY:
        case VERIFY_UNREADY: c->ready=false;break;
        case VERIFY_CRC: return SCI2_CRC;
        case VERIFY_DMA: s.port->fault="DMA short";break;
        case VERIFY_SELECTED: s.port->selected=true;break;
        case VERIFY_ACTIVE: s.port->active=true;break;
        case VERIFY_CARD_ACTIVE: c->active=true;break;
        case VERIFY_CARD_POISON: c->poisoned=true;break;
        case VERIFY_PORT_POISON: s.port->poisoned=true;break;
        default: break;
    }
    return SCI2_TIMEOUT;
}

static void verify_scenario(enum job job,enum fault f,unsigned offset) {
    struct kui_storage_session card={0};
    FATFS fs;
    assert(!kui_sci2_native_verify_reads(true));
    s.start=offset;
    s.job=job==EDIT || job==MEDIA_READ?job:BROWSE;
    assert(!(guarded()?kui_storage_session_open_media(&card,false):
                       kui_storage_session_open(&card,writable())));
    if(s.job!=job) {
        s.next=job;
        assert(!(job==BOUNDED_PASS?kui_storage_session_reopen_bounded(&card):
                 kui_storage_session_reopen(&card,job==WRITE_PASS)));
    }
    s.caller=true;
    assert(s.job==job && card.sci2 && f_mount(&fs,"0:",1)==FR_OK);
    if(job!=VERIFY_PASS) assert(!kui_sci2_native_verify_reads(true));
    else if(f!=VERIFY_ORDINARY) assert(kui_sci2_native_verify_reads(true));
    if(f==VERIFY_DISABLED) assert(kui_sci2_native_verify_reads(false));
    assert(!kui_sci2_native_verify_recovered());
    _Alignas(32) uint8_t buffer[(VERIFY_LIMIT+1u)*512u]={0};
    replay.dst=buffer;
    replay.count=f==VERIFY_SINGLE || f==VERIFY_UNREADY?1u:
        f==VERIFY_TOO_LARGE?VERIFY_LIMIT+1u:f==VERIFY_RECOVER?VERIFY_LIMIT:32u;
    unsigned opens=s.opens;
    uint64_t epoch=kui_media_mutation_epoch();
    s.fault=f;
    kui_sci2_schedule(verify_step,&replay);
    DRESULT result=disk_read(0,buffer,VERIFY_SECTOR,replay.count);
    assert(!s.rx && !s.transfer && replay.attempts==1);
    if(f==VERIFY_RECOVER || f==VERIFY_TWICE) {
        assert(result==RES_OK && !*kui_sci2_failure() && !s.error.total);
        assert(!*kui_sci2_failed_request());
        assert(kui_sci2_native_verify_recovered() && kui_media_mutation_epoch()==epoch);
        assert(replay.callbacks==1 && replay.checks==2 && replay.replays==1);
        for(size_t i=0;i<replay.count*512u;i++) assert(buffer[i]==0x56);
        /* The following request must be streaming again with its DMA
         * callback restored. It cannot get a second replay. */
        if(f==VERIFY_TWICE) {
            assert(kui_sci2_native_verify_reads(false));
            assert(kui_sci2_native_verify_reads(true));
        }
        result=disk_read(0,buffer,VERIFY_SECTOR,replay.count);
        assert(replay.attempts==2 && replay.callbacks==2);
        assert(replay.replays==1 && replay.checks==2);
    } else if(f==VERIFY_SWAP_BEFORE || f==VERIFY_ID_STOP || f==VERIFY_ID_PENDING)
        assert(replay.checks==1 && !replay.replays);
    else if(f==VERIFY_SWAP_AFTER) assert(replay.checks==2 && replay.replays==1);
    else if((f>=VERIFY_REPLAY_TIMEOUT && f<=VERIFY_REPLAY_POISON) || f==VERIFY_REPLAY_FAULT)
        assert(replay.checks==1 && replay.replays==1);
    else assert(!replay.checks && !replay.replays);
    kui_sci2_schedule(NULL,NULL);
    if(f==VERIFY_RECOVER) {
        assert(result==RES_OK && buffer[0]==0xab && !s.error.total);
        assert(kui_media_mutation_epoch()==epoch && disk_status(0)==STA_PROTECT);
    } else {
        assert(result==RES_ERROR && (disk_status(0)&STA_NOINIT));
        assert(kui_media_mutation_epoch()==epoch+1u && *kui_sci2_failure());
        const char *problem=kui_sci2_failure();
        char request[KUI_SCI2_REQUEST_CAP];
        snprintf(request,sizeof(request),"Read LBA %u  blocks %u",s.start+VERIFY_SECTOR,replay.count);
        assert(!strcmp(kui_sci2_failed_request(),request));
        if(f==VERIFY_ORDINARY || f==VERIFY_DISABLED) assert(!strcmp(problem,"SCI2 read / timeout"));
        else if(f!=VERIFY_DMA && f!=VERIFY_REPLAY_FAULT && f!=VERIFY_CRC) {
            /* The physical location must survive even if no SD log can be written. */
            char range[32];
            snprintf(range,sizeof(range)," L%u n%u",s.start+VERIFY_SECTOR,replay.count);
            assert(strlen(problem)<=38 && strstr(problem,range));
            if(f==VERIFY_TWICE) assert(strstr(problem,"timeout 2"));
            if(f==VERIFY_REPLAY_TIMEOUT) assert(strstr(problem,"retry timeout"));
            if(f==VERIFY_REPLAY_CRC) assert(strstr(problem,"retry CRC"));
        }
        assert(disk_read(0,buffer,VERIFY_SECTOR,replay.count)!=RES_OK);
    }
    assert(!s.rx && !s.transfer && !s.writes && !s.syncs && s.opens==opens);
    assert(kui_sci2_native_verify_reads(false));
    s.fault=OK; /* Normal close can perform a final live CID check. */
    assert((!kui_storage_session_close(&card))==(f==VERIFY_RECOVER));
    assert(!s.writes && !s.syncs && !s.port && !s.mounted && s.opens==s.closes);
    assert(!kui_storage_session_owned() && !kui_sci2_active());
    assert(kui_sci2_storage_blocked()==(f!=VERIFY_RECOVER));
}

static bool verify_cases(const char *fmt) {
    static const enum job other[]={BROWSE,EDIT,MEDIA_READ,BOUNDED_PASS,WRITE_PASS};
    unsigned cases=0;
    for(unsigned layout=0;layout<2;layout++) {
        for(enum fault f=VERIFY_RECOVER;f<=VERIFY_ORDINARY;f++) {
            if(!run_case(fmt,VERIFY_PASS,f,layout,verify_scenario)) return false;
            ++cases;
        }
        for(size_t i=0;i<sizeof(other)/sizeof(*other);i++) {
            if(!run_case(fmt,other[i],VERIFY_ORDINARY,layout,verify_scenario)) return false;
            ++cases;
        }
    }
    printf("PASS SCI2 standalone Verify read retry on %s, %u cases\n",fmt,cases);
    return true;
}
