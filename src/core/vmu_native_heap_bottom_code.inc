/* SPDX-License-Identifier: GPL-3.0-only */
/* Cold-only structural contract for the existing tail32 SDK allocator.
 * Before retaining its first chunk, the installer temporarily calls the
 * original allocator twice and then releases the upper placeholder. Bind
 * every instruction in both complete entry bodies, not just the displaced
 * entry windows. Decoded pointer literals retain the discovered owner roles.
 * This grants no allocation, release, placement or lifetime authority alone.
 *
 * The allocator's +0x42 mask word shares an unreferenced padding halfword
 * at +0x44 (observed as0000 orffff). Fixed branches skip the literal pool;
 * that padding has no executed consumer. All seven pointer words are checked
 * separately below, including the shared initializer/dispatch literal roles.
 * Reads preserve the caller's original alias and use aligned32-bit words. */
static const uint16_t heap_bottom_allocate_words[103]={
    0x2fe6u,0x7ffcu,0x0002u,0x931cu,0x4009u,0x4009u,0xc90fu,0x2f01u,
    0x0002u,0x2039u,0xcbf0u,0x400eu,0xde0fu,0x6543u,0x751fu,0x67f1u,
    0x61e2u,0x4509u,0x4509u,0x6613u,0x6462u,0x4501u,0x677du,0x7501u,
    0x5241u,0x3252u,0x8b2cu,0x5141u,0x3150u,0x8b12u,0x6242u,0xa018u,
    0x2622u,0xff0fu,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,
    0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,
    0x0000u,0x3158u,0x6313u,0x4308u,0x4308u,0x1411u,0x4300u,0x343cu,
    0x1451u,0x6073u,0x9382u,0x0202u,0xc90fu,0x2e62u,0x4008u,0x2239u,
    0x4008u,0x202bu,0x400eu,0x6043u,0x7020u,0x7f04u,0x000bu,0x6ef6u,
    0x3410u,0x8b0cu,0x0302u,0x6073u,0x9270u,0xc90fu,0x4008u,0x2329u,
    0x4008u,0x203bu,0x400eu,0xe000u,0x7f04u,0x000bu,0x6ef6u,0x6643u,
    0xafbeu,0x6442u,0x7f04u,0x000bu,0x6ef6u,0xd030u,0x6102u,0x5311u,
    0x432bu,0x0009u,0xd22eu,0x6322u,0x5131u,0x412bu,0x0009u,
};

static const uint16_t heap_bottom_release_words[77]={
    0x0002u,0x9354u,0x4009u,0x4009u,0xc90fu,0x6703u,0x0002u,0x2039u,
    0xcbf0u,0x400eu,0x2448u,0x8935u,0xd326u,0x6543u,0x75e0u,0xa008u,
    0x6432u,0x6642u,0x3462u,0x8b03u,0x3546u,0x8907u,0x3562u,0x8b05u,
    0x6442u,0x3546u,0x8bf5u,0x6242u,0x3522u,0x89f2u,0x5151u,0x6342u,
    0x4108u,0x4108u,0x4100u,0x315cu,0x3130u,0x8b08u,0x6142u,0x5251u,
    0x5311u,0x323cu,0x1521u,0x6142u,0x6312u,0xa002u,0x2532u,0x6142u,
    0x2512u,0x5341u,0x4308u,0x4308u,0x4300u,0x334cu,0x3350u,0x8b06u,
    0x5241u,0x5351u,0x323cu,0x1421u,0x6152u,0xa001u,0x2412u,0x2452u,
    0xd20cu,0x2242u,0x0302u,0x607du,0x9211u,0xc90fu,0x4008u,0x2329u,
    0x4008u,0x203bu,0x400eu,0x000bu,0x0009u,
};

#if KUI_NATIVE_HEAP_V201
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 1.2): the same heap, in its
 * own code shape, from docs/evidence/cdda-e1-spec-2026-12-09/v2-canonical.txt.
 * Allocate is 0xCC bytes: its fixed words run +0x00 to +0x43 (the mask
 * 0xFF0F at +0x42) and +0x60 to +0xCB. Its seven literals at +0x44 to +0x5F
 * (zero here) are checked as roles, in the reviewed order. Release is fixed
 * from +0x00 to +0xB5 (the mask at +0xB4); its pad at +0xB6 (0000 or FFFF)
 * has no reader; the dispatch cell is at +0xB8 and the cursor cell at +0xBC.
 * PC-relative consumers: allocate+06 -> +42, +18 -> +54, +72 and +96 ->
 * release+B4, +B8 and +C2 -> release+B8; release+02, +20 and +A2 -> +B4,
 * +2A and +9C -> +BC. The mov r0,r5 at release+0A keeps the saved mask. */
static const uint16_t heap_v201_allocate_words[102]={
    0x2fe6u,0x7ffcu,0x0002u,0x931cu,0x4009u,0x4009u,0xc90fu,0x2f01u,
    0x0002u,0x2039u,0xcbf0u,0x400eu,0xde0eu,0x6543u,0x751fu,0x67f1u,
    0x61e2u,0x4509u,0x4509u,0x6613u,0x6462u,0x4501u,0x677du,0x7501u,
    0x5341u,0x3352u,0x8b2bu,0x5141u,0x3150u,0x8b11u,0x6242u,0xa017u,
    0x2622u,0xff0fu,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,
    0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,0x0000u,
    0x3158u,0x6313u,0x4308u,0x4308u,0x1411u,0x4300u,0x343cu,0x1451u,
    0x6073u,0x9385u,0x0202u,0xc90fu,0x2e62u,0x4008u,0x2239u,0x4008u,
    0x202bu,0x400eu,0x6043u,0x7020u,0x7f04u,0x000bu,0x6ef6u,0x3410u,
    0x8b0cu,0x0302u,0x6073u,0x9273u,0xc90fu,0x4008u,0x2329u,0x4008u,
    0x203bu,0x400eu,0xe000u,0x7f04u,0x000bu,0x6ef6u,0x6643u,0xafbfu,
    0x6442u,0x7f04u,0x000bu,0x6ef6u,0xd032u,0x6102u,0x5311u,0x432bu,
    0x0009u,0xd230u,0x6322u,0x5131u,0x412bu,0x0009u,
};

static const uint16_t heap_v201_release_words[91]={
    0x0002u,0x9357u,0x4009u,0x4009u,0xc90fu,0x6503u,0x0002u,0x2039u,
    0xcbf0u,0x400eu,0x2448u,0x8f08u,0x665du,0x6063u,0xc90fu,0x0302u,
    0x9248u,0x4008u,0x4008u,0xa041u,0x2329u,0xd324u,0x6543u,0x75e0u,
    0x6432u,0x3546u,0x8b02u,0x6142u,0x3512u,0x8b0cu,0x6742u,0x3472u,
    0x8b03u,0x3546u,0x8907u,0x3572u,0x8b05u,0x6442u,0x3546u,0x8bf5u,
    0x6242u,0x3522u,0x89f2u,0x5151u,0x6342u,0x4108u,0x4108u,0x4100u,
    0x315cu,0x3130u,0x8b08u,0x6142u,0x5251u,0x5311u,0x323cu,0x1521u,
    0x6142u,0x6312u,0xa002u,0x2532u,0x6142u,0x2512u,0x5341u,0x4308u,
    0x4308u,0x4300u,0x334cu,0x3350u,0x8b06u,0x5241u,0x5351u,0x323cu,
    0x1421u,0x6152u,0xa001u,0x2412u,0x2452u,0x6063u,0xd207u,0x0302u,
    0xc90fu,0x9107u,0x4008u,0x2242u,0x2319u,0x4008u,0x203bu,0x400eu,
    0x000bu,0x0009u,0xff0fu,
};
#endif

static bool heap_bottom_code_span(const struct kui_vmu_native_heap *h,
    uint32_t address,uint32_t bytes) {
    uint32_t at=phys(address),begin=phys(h->load);
    return span(address,bytes) && at>=begin && at-begin<=h->image_bytes &&
        bytes<=h->image_bytes-(at-begin);
}
static bool heap_bottom_halfword(kui_vmu_native_heap_read read,void *context,
    uint32_t address,uint16_t expected) {
    uint32_t value;
    return read(context,address&~UINT32_C(3),&value) &&
        (uint16_t)(value>>((address&2u)*8u))==expected;
}
#if KUI_NATIVE_HEAP_V201
static bool heap_v201_code_valid(const struct kui_vmu_native_heap *h,
    kui_vmu_native_heap_read read,void *context) {
    if(!metadata(h) || (h->initializer&3u) ||
       !heap_bottom_code_span(h,h->allocate,0xccu) ||
       !heap_bottom_code_span(h,h->release,0xc0u)) return false;
    for(unsigned i=0u;i<sizeof(heap_v201_allocate_words)/sizeof(heap_v201_allocate_words[0]);i++) {
        unsigned offset=2u*i;
        if(offset>=0x44u && offset<0x60u) continue;
        if(!heap_bottom_halfword(read,context,h->allocate+offset,heap_v201_allocate_words[i])) return false;
    }
    const uint32_t roles[7]={h->begin_cell,h->begin_copy_cell,h->bytes_cell,
        h->sentinel,h->cursor_cell,h->dispatch_cell,h->dispatch_table};
    for(unsigned i=0u;i<7u;i++)
        if(!read_is(read,context,h->allocate+0x44u+4u*i,roles[i])) return false;
    for(unsigned i=0u;i<sizeof(heap_v201_release_words)/sizeof(heap_v201_release_words[0]);i++)
        if(!heap_bottom_halfword(read,context,h->release+2u*i,heap_v201_release_words[i])) return false;
    return read_is(read,context,h->release+0xb8u,h->dispatch_cell) &&
        read_is(read,context,h->release+0xbcu,h->cursor_cell);
}
#endif
bool kui_vmu_native_heap_bottom_code_valid(const struct kui_vmu_native_heap *h,
    kui_vmu_native_heap_read read,void *context) {
#if KUI_NATIVE_HEAP_V201
    if(h && h->family==KUI_VMU_NATIVE_HEAP_V201) return read && heap_v201_code_valid(h,read,context);
#endif
    bool direct=h && h->family==KUI_VMU_NATIVE_HEAP_DIRECT32;
    if(!h || !read || !metadata(h) || (h->initializer&3u) ||
       !heap_bottom_code_span(h,h->allocate,direct?0xb2u:0xceu) ||
       !heap_bottom_code_span(h,h->release,direct?0x108u:0xb8u)) return false;
    unsigned allocate_words=direct?77u:sizeof(heap_bottom_allocate_words)/sizeof(heap_bottom_allocate_words[0]);
    for(unsigned i=0u;i<allocate_words;i++) {
        unsigned offset=2u*i;
        uint16_t expected;
        if(direct) {
            /* The direct body omits the later family's inline pool and two
             * dispatch thunks. Its arithmetic/free-list operations match;
             * these exact branch and PC-relative operands bind its layout. */
            expected=heap_bottom_allocate_words[i<33u?i:i+16u];
            switch(offset) {
            case 0x06u:expected=0x9348u;break;
            case 0x18u:expected=0xde25u;break;
            case 0x34u:expected=0x8b1cu;break;
            case 0x3au:expected=0x8b02u;break;
            case 0x3eu:expected=0xa008u;break;
            case 0x54u:expected=0x9321u;break;
            case 0x78u:expected=0x920fu;break;
            case 0x90u:expected=0xafceu;break;
            default:break;
            }
        } else {
            if(offset==0x44u || (offset>=0x46u && offset<0x62u)) continue;
            expected=heap_bottom_allocate_words[i];
        }
        if(!heap_bottom_halfword(read,context,h->allocate+offset,expected)) return false;
    }
    const uint32_t roles[7]={h->begin_cell,h->begin_copy_cell,h->bytes_cell,
        h->sentinel,h->cursor_cell,h->dispatch_cell,h->dispatch_table};
    for(unsigned i=0u;i<(direct?5u:7u);i++)
        if(!read_is(read,context,h->allocate+(direct?0x9eu:0x46u)+4u*i,roles[i])) return false;
    for(unsigned i=0u;i<sizeof(heap_bottom_release_words)/sizeof(heap_bottom_release_words[0]);i++) {
        uint16_t expected=heap_bottom_release_words[i];
        if(direct) switch(2u*i) {
        case 0x02u:expected=0x937eu;break;
        case 0x18u:expected=0xd33au;break;
        case 0x80u:expected=0xd220u;break;
        case 0x88u:expected=0x923bu;break;
        default:break;
        }
        if(!heap_bottom_halfword(read,context,h->release+2u*i,expected)) return false;
    }
    if(direct) {
        /* The shared direct pool follows allocate, with the release mask
         * and cursor literal in its original later pool. No dispatch exists. */
        return heap_bottom_halfword(read,context,h->allocate+0x9au,0xff0fu) &&
            heap_bottom_halfword(read,context,h->release+0x102u,0xff0fu) &&
            read_is(read,context,h->release+0x104u,h->cursor_cell);
    }
    /* Exact PC-relative consumers are already pinned by the complete bodies:
     * allocate+06 -> allocate+42; allocate+74/+98 -> release+AE;
     * release+02/+88 -> release+AE; release+18/+80 -> release+B4.
     * The two fixed dispatch thunks at the end of the allocator body also
     * reference release+B0; they cannot introduce another mutable target. */
    return heap_bottom_halfword(read,context,h->release+0xaeu,0xff0fu) &&
        read_is(read,context,h->release+0xb0u,h->dispatch_cell) &&
        read_is(read,context,h->release+0xb4u,h->cursor_cell);
}
