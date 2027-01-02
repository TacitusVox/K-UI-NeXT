/* Sydney 2000's exit rule as tried on the PC (docs/stragglers-for-3.0-study.md, section 2).
 * For src/core/vmu_native_exit.c, after kui_vmu_native_exit_discover_mk_gold(). Not built into any K-UI yet. */
/* A halfword that is part of a 32-bit constant: a PC-relative MOV.L before it
 * loads the word, so it is no instruction. */
static bool leftover_constant(const uint8_t *p,size_t at) {
    const size_t slot=at&~(size_t)3u,from=slot>1028u?slot-1028u:0u;
    for(size_t i=from;i+4u<=slot;i+=2u) {
        const uint16_t op=u16(p+i);
        if((op&0xf000u)==0xd000u && ((i+4u)&~(size_t)3u)+4u*(op&255u)==slot) return true;
    }
    return false;
}
/* No branch and no pointer in the image leads to [crt,crt+0x4c), but for the
 * routine's own halt loop at +48, which its parent's table names. */
static bool leftover_unreached(const uint8_t *p,size_t bytes,uint32_t load,size_t crt) {
    const uint32_t first=physical(load)+(uint32_t)crt,last=first+0x4cu,halt=first+48u;
    for(size_t at=0;at+2u<=bytes;at+=2u) {
        if(at>=crt && at<crt+0x4cu) continue;
        const uint16_t op=u16(p+at);int32_t d=0;bool branch=false;
        if((op&0xe000u)==0xa000u) {d=(int32_t)((op&4095u)^2048u)-2048;branch=true;}
        else if((op&0xf900u)==0x8900u) {d=(int32_t)((op&255u)^128u)-128;branch=true;}
        if(branch) {
            const uint32_t t=physical(load+(uint32_t)at+4u+(uint32_t)(2*d));
            if(t>=first && t<last && t!=halt && !leftover_constant(p,at)) return false;
        }
        if(!(at&3u) && at+4u<=bytes) {
            const uint32_t t=physical(u32(p+at));
            if(t>=first && t<last && t!=halt) return false;
        }
    }
    return true;
}
/* A second start routine that was linked and that nothing reaches (Sydney
 * 2000: GNU start code at 8C01B4A4). Its one load of the boot entry
 * 8C008300 is passed by; everything else is today's check. */
bool kui_vmu_native_exit_discover_leftover(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,uint32_t rules,
    struct kui_vmu_native_exit *out) {
    static const struct witness w[]={
        {0,0x006a},{2,0xc906},{4,0x406a},{8,0x6f02},{14,0xe000},{16,0x6303},{18,0xa002},{20,0x3548},
        {22,0x0434},{24,0x7001},{26,0x3507},{28,0x89fb},{32,0x400b},{34,0x0009},{38,0x400b},{40,0x0009},
        {44,0x400b},{46,0x0009},{48,0xaffe},{50,0x0009}};
    const uint8_t *p=image;size_t crt=SIZE_MAX;unsigned n=0u;
    if(!image || load!=0x8c010000u || bytes<0x100u) return false;
    for(size_t at=0;at+0x4cu<=bytes;at+=4u) {
        if(!crt_prologue(p,bytes,at)) continue;
        if(!WORDS(p,at,w) || !value_at(p,bytes,load,at+36u,0u,at+0x34u,UINT32_C(0x8c008300))) return false;
        crt=at;if(++n>1u) return false;
    }
    if(n!=1u || !leftover_unreached(p,bytes,load,crt)) return false;
    return exit_discover(image,bytes,load,additional,extra_count,out,rules,EXIT_POOLS_ONE,crt+36u);
}
