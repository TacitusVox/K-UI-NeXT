/* SPDX-License-Identifier: GPL-3.0-only */
static void relay_stopped(const char *,uint32_t) __attribute__((noreturn));
extern const uint8_t qsk_start[] __asm__("__qsk_start");
extern const uint8_t qsk_end[] __asm__("__qsk_end");
/* Relay only, before entering NK. The complete boot image including the
 * pool limit has already passed the bootstrap CRC. No persistent writes. */
static uint8_t qvu_saved[QVU_SIZE];
static bool qvu_rom_edit(const struct qvu_profile *p) {
    volatile uint8_t *text=(volatile void *)(uintptr_t)p->text;
    const struct qvu_binding *b=&p->binding;
    if(p->text<QVU_BASE+0x10000u || !qvu_inside(p->text,0x7bc00u,p->header) ||
       kui_retail_crc32(0,(const void *)(uintptr_t)p->text,QVU_TEXT)!=p->text_crc ||
       b->lba || b->crc!=kui_retail_crc32(0,b,offsetof(struct qvu_binding,crc)))return false;
    unsigned used=0;
    for(unsigned i=0;i<QVU_COUNT;i++) {
        uint32_t off=qvu_edits[i].offset-1024u,n=qvu_edits[i].length;
        if(off>QVU_TEXT || n>QVU_TEXT-off || n>QVU_SIZE-used)return false;
        for(unsigned j=0;j<n;j++)qvu_saved[used++]=text[off+j];
    }
    if(used!=QVU_SIZE)return false;
    for(unsigned pass=0;pass<2;pass++) {
        const uint8_t *src=pass?qvu_saved:b->code;
        unsigned k=0;
        for(unsigned i=0;i<QVU_COUNT;i++) {
            uint32_t off=qvu_edits[i].offset-1024u;
            for(unsigned j=0;j<qvu_edits[i].length;j++)text[off+j]=src[k++];
        }
        bool ok=true;
        k=0;
        for(unsigned i=0;i<QVU_COUNT;i++) {
            uint32_t off=qvu_edits[i].offset-1024u;
            for(unsigned j=0;j<qvu_edits[i].length;j++)
                if(text[off+j]!=src[k++])ok=false;
        }
        if(ok) {
            if(pass && kui_retail_crc32(0,(const void *)(uintptr_t)p->text,QVU_TEXT)!=p->text_crc)break;
            memset(qvu_saved,0,sizeof(qvu_saved));
            return !pass;
        }
    }
    relay_stopped("QUARTZ RESTORE FAILED",p->text);
    return false;
}
/* The relay has restored and checked the original image and resident.
 * Only a file-backed player gets a runtime helper. Its activation word
 * is zero in the resident blob, even when no pool was ever reserved. */
#if KUI_CE_CDDA_QUARTZ
#define QVU_LBA_SLOT ((volatile uint32_t *)0x8c008338u)
_Static_assert(KUI_RETAIL_CE_STREAM_BUS==0x8c008334u,"music bus moved");
_Static_assert(KUI_ARMADA_CE_EXCERPT_POOL_BEGIN==QVU_RAM_LIMIT &&
               KUI_ARMADA_CE_EXCERPT_POOL_END==QVU_END &&
               KUI_ARMADA_CE_STREAM_MAP_BEGIN>=QVU_SPACE_END,"wrong CD pool");
#else
#define QVU_LBA_SLOT ((volatile uint32_t *)0x8c008334u)
_Static_assert(KUI_RETAIL_CE_POOL_BYTES==QVU_END-QVU_BEGIN,"wrong Quartz pool");
#endif
static void __attribute__((noinline,noclone)) qvu_install(void) {
    const struct qvu_profile *p=qvu_selected;
    if(!p || p!=&qvu_launch || manifest.storage_transport!=KUI_STORAGE_SCI ||
       resident_blob!=__retail_resident_scia_blob_start || *QVU_LBA_SLOT)return;
    const struct qvu_binding *b=&p->binding;
    if(*(volatile const uint32_t *)0x8c0174c8u!=p->table ||
       *(volatile const uint32_t *)0x8c011914u!=0x8c02cc40u ||
       kui_retail_crc32(0,(const void *)0x8c016250u,180u)!=p->relay1 ||
       kui_retail_crc32(0,(const void *)0x8c01734cu,902u)!=p->relay2 ||
       kui_retail_crc32(0,(const void *)0x8c01a974u,108u)!=p->relay3 ||
       b->crc!=kui_retail_crc32(0,b,offsetof(struct qvu_binding,crc)))return;
#if KUI_CE_CDDA_QUARTZ
    /* The relay has checked the intact stream image and attached the bus.
     * Only the already reserved, unused tail may receive the helper. */
    if(p->header!=KUI_ARMADA_CE_EXCERPT_ROMHDR ||
       *(volatile const uint32_t *)(uintptr_t)(p->header+28u)!=QVU_RAM_LIMIT ||
       !armada_stream_controller_valid((size_t)(__armada_bind_blob_end-__armada_bind_blob_start)))return;
#endif
    if(p->text) {
#if KUI_CE_CDDA_QUARTZ
        if(!b->lba && qvu_rom_edit(p))
#else
        if(!ce_pool_reserved && !b->lba && qvu_rom_edit(p))
#endif
            retail_display_line("QUARTZ ROM VERIFIED");
        return;
    }
    size_t len=(uintptr_t)qsk_end-(uintptr_t)qsk_start;
#if KUI_CE_CDDA_QUARTZ
    for(unsigned i=0;i<QVU_SPACE_END-QVU_BEGIN;i+=4)
        if(*(volatile const uint32_t *)(uintptr_t)(QVU_BEGIN+i))return;
    if(b->lba<45000u || b->lba!=p->quartz.lba ||
#else
    if(!ce_pool_reserved || ce_pool.pool_begin!=QVU_BEGIN || ce_pool.pool_end!=QVU_END ||
       ce_pool.header!=p->header || b->lba<45000u || b->lba!=p->quartz.lba ||
       *(volatile const uint32_t *)(uintptr_t)(ce_pool.header+28u)!=QVU_BEGIN ||
#endif
       len<8u || len>QVU_BIND_ADDR-QVU_BEGIN || (len&1u))return;
    uint8_t *dst=(void *)QVU_BEGIN;
    void *binding=(void *)QVU_BIND_ADDR;
    memcpy(dst,qsk_start,len);
    memcpy(binding,b,sizeof(*b));
    if(memcmp(dst,qsk_start,len) || memcmp(binding,b,sizeof(*b)) ||
       *(volatile uint32_t *)QVU_STATE_ADDR)return;
    *QVU_LBA_SLOT=b->lba;
    if(*QVU_LBA_SLOT!=b->lba)relay_stopped("QUARTZ PUBLISH FAILED",b->lba);
#if KUI_CE_CDDA_QUARTZ && KUI_CE_CDDA_COMPACT
    if(b->mode==QVU_SFD1) {retail_display_line("SOFDEC FILE ARMED");return;}
#endif
    retail_display_line("QUARTZ FILE ARMED");
}
