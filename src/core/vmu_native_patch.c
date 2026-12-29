/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/vmu_native_patch.h"
#include "kui/native_scan_index.h"
static uint32_t physical(uint32_t a) {return a&0x1fffffffu;}
static bool ram(uint32_t a,uint32_t n) {
    uint32_t p=physical(a),area=a&0xe0000000u;
    return (area==0u || area==0x80000000u || area==0xa0000000u) && n &&
        p>=0x0c010000u && p<0x0d000000u && n<=0x0d000000u-p;
}
static uint16_t halfword(const uint8_t *p) {
    return (uint16_t)(p[0]|(uint16_t)p[1]<<8);
}
static uint32_t pointer(const uint8_t *p) {
    return (uint32_t)halfword(p)|(uint32_t)halfword(p+2u)<<16;
}
static bool branch_target(uint16_t op,uint32_t pc,uint32_t *target) {
    int32_t displacement;
    if((op&0xe000u)==0xa000u) {
        displacement=(int32_t)(op&0xfffu);if(displacement&0x800) displacement-=0x1000;
    } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
              (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
        displacement=(int32_t)(op&255u);if(displacement&128) displacement-=256;
    } else return false;
    *target=physical(pc+4u+(uint32_t)(displacement*2));return true;
}
struct pointer_pool_node {
    uint32_t begin,end,first,cutoff,references,scan,state,height;
    uint32_t mask_word,mask_references;
};
struct pointer_pool_graph {
    struct pointer_pool_node nodes[KUI_VMU_NATIVE_PATCH_POOL_NODES];
    const uint32_t *begins,*ends;
    unsigned count,windows;
};
/* An exact pure dispatcher supplies the second cold root shape. Every arm
 * loads one of four RAM-pointer words and tail-jumps through R3; the final
 * NOP and zero alignment word cannot fall through into the pool. */
static bool pool_dispatcher(const uint8_t *p,uint32_t start,uint32_t count) {
    static const uint16_t code[22]={0x6063u,0x8801u,0x8905u,0x8802u,0x8906u,
        0x8803u,0x8907u,0xa009u,0x0009u,0xd306u,0x432bu,0x0009u,
        0xd305u,0x432bu,0x0009u,0xd305u,0x432bu,0x0009u,
        0xd304u,0x432bu,0x0009u,0x0000u};
    if(count!=4u || start<sizeof(code)) return false;
    for(unsigned i=0;i<22u;i++)
        if(halfword(p+start-sizeof(code)+2u*i)!=code[i]) return false;
    return true;
}
static bool pool_return_delay(uint16_t op) {
    return op==0x0009u || ((op&0xf0ffu)==0x60f6u && (op&0x0f00u)!=0x0f00u);
}
/* This one-way SDK tail veneer shares a halfword IMASK mask with the
 * returning body before it. The veneer loads the final pool word and cannot
 * fall through its JMP/NOP into that mask or the pointer island. */
static bool pool_mask_veneer(const uint8_t *p,uint32_t bytes,uint32_t load,
    uint32_t start,uint32_t end) {
    if(start<12u || halfword(p+start-12u)!=0x000bu || !pool_return_delay(halfword(p+start-10u)) ||
       (halfword(p+start-8u)&0xff00u)!=0xd300u || halfword(p+start-6u)!=0x432bu ||
       halfword(p+start-4u)!=0x0009u || halfword(p+start-2u)!=UINT16_C(0xff0f))return false;
    uint32_t literal=((physical(load)+start-4u)&~3u)+4u*(halfword(p+start-8u)&255u);
    uint32_t target=pointer(p+end-4u);
    return literal==physical(load)+end-4u && !(target&1u) &&
        physical(target)>=physical(load) && physical(target)-physical(load)<=bytes-2u;
}
/* The only permitted partial-word readers of that FF0F mask are complete
 * SDK IMASK restore sequences. Other MOV.W/ADR uses retain the ordinary
 * rejection. Every admitted mask requires exactly two such readers. */
static bool pool_mask_restore(const uint8_t *p,uint32_t bytes,uint32_t pos) {
    static const uint16_t code[]={0x0202u,0x60c3u,0u,0xc90fu,0x4008u,
        0x2239u,0x4008u,0x202bu,0x400eu};
    if(pos<4u || pos>bytes || bytes-pos<14u || (halfword(p+pos)&0xff00u)!=0x9300u)return false;
    for(unsigned i=0u;i<sizeof(code)/sizeof(code[0]);i++)
        if(i!=2u && halfword(p+pos-4u+2u*i)!=code[i])return false;
    return true;
}
/* One scalar can split an otherwise maximal RAM-pointer island. Its unique
 * return/delay root and the two pointer runs give immutable boundaries; the
 * scalar must be internal, never a guessed end delimiter. The ordinary
 * full-image graph below still requires every word's complete MOV.L reference
 * and rejects every encoded branch/address/partial-word entry to the island. */
static bool pool_mixed_shape(const uint8_t *p,uint32_t bytes,uint32_t at,
    struct pointer_pool_node *node) {
    enum { MAX_POOL_BYTES=128u };
    uint32_t word=at&~3u,minimum=word>=MAX_POOL_BYTES-4u?word-(MAX_POOL_BYTES-4u):0u;
    unsigned found=0u;struct pointer_pool_node selected={0};
    for(uint32_t start=minimum;start<=word;start+=4u) {
        uint32_t first,cutoff;
        if(start>=4u && halfword(p+start-4u)==0x000bu && pool_return_delay(halfword(p+start-2u))) {
            first=start-2u;cutoff=start-4u;
        } else if(start>=6u && halfword(p+start-6u)==0x000bu && pool_return_delay(halfword(p+start-4u)) &&
                  (halfword(p+start-2u)==0u || halfword(p+start-2u)==UINT16_C(0xffff))) {
            first=start-4u;cutoff=start-6u;
        } else continue;
        uint32_t end=start;bool mixed=false,bad=false;
        while(end<=bytes-4u && end-start<MAX_POOL_BYTES) {
            if(ram(pointer(p+end),1u)) {end+=4u;continue;}
            bool internal=end>start && end<=bytes-8u && ram(pointer(p+end+4u),1u);
            if(!internal)break;
            if(mixed) {bad=true;break;}
            mixed=true;end+=4u;
        }
        if(bad || !mixed || end-start<12u || word>=end ||
           (end<=bytes-4u && ram(pointer(p+end),1u)))continue;
        if(++found>1u)return false;
        selected=(struct pointer_pool_node){start,end,first,cutoff,0u,0u,0u,1u,0u,0u};
    }
    if(found)*node=selected;
    return found==1u;
}
/* Classification alone never admits data. The separate full-image scan below
 * must prove every reference and discharge every incoming branch source. */
static bool pool_shape(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,
    struct pointer_pool_node *node) {
    enum { MAX_POOL_BYTES=128u };
    uint32_t word=at&~3u,start=word,end=word+4u;
    if((load&3u) || bytes-word<4u || !ram(pointer(p+word),1u)) return false;
    while(start>=4u && word-start<MAX_POOL_BYTES && ram(pointer(p+start-4u),1u)) start-=4u;
    while(end<=bytes-4u && end-start<MAX_POOL_BYTES && ram(pointer(p+end),1u)) end+=4u;
    uint32_t count=(end-start)/4u;
    if(start<4u || count<2u || end-start>MAX_POOL_BYTES ||
       (start>=4u && ram(pointer(p+start-4u),1u)) ||
       (end<=bytes-4u && ram(pointer(p+end),1u))) return pool_mixed_shape(p,bytes,at,node);
    uint16_t delay=halfword(p+start-2u);
    uint32_t first,cutoff,mask_word=0u;
    if(halfword(p+start-4u)==0x000bu &&
       (delay==0x0009u || ((delay&0xf0ffu)==0x60f6u && (delay&0x0f00u)!=0x0f00u))) {
        first=start-2u;cutoff=start-4u;
    } else if(pool_dispatcher(p,start,count)) {
        first=start-4u;cutoff=start-6u;
    } else if(pool_mask_veneer(p,bytes,load,start,end)) {
        first=start-4u;cutoff=start-6u;mask_word=start-2u;
    } else return pool_mixed_shape(p,bytes,at,node);
    *node=(struct pointer_pool_node){start,end,first,cutoff,0u,0u,0u,1u,mask_word,0u};return true;
}
static int pool_node(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,
    struct pointer_pool_graph *graph) {
    for(unsigned i=0;i<graph->count;i++)
        if(at>=graph->nodes[i].begin && at<graph->nodes[i].end) return (int)i;
    struct pointer_pool_node node;
    if(!pool_shape(p,bytes,load,at,&node) || graph->count==KUI_VMU_NATIVE_PATCH_POOL_NODES) return -1;
    for(unsigned i=0;i<graph->count;i++)
        if(node.begin<graph->nodes[i].end && graph->nodes[i].begin<node.end) return -1;
    for(unsigned i=0;i<graph->windows;i++)
        if(physical(load)+node.begin<graph->ends[i] &&
           graph->begins[i]<physical(load)+node.end) return -1;
    graph->nodes[graph->count]=node;return (int)graph->count++;
}
/* Iterative depth-first admission: VISITING is never evidence. A source may
 * be ignored only after its complete independent node becomes DONE. Raw RAM
 * pointers and PC-relative address/partial-word transports are never ignored,
 * even inside DONE pools. No recursion, allocation or image mutation occurs. */
static bool pointer_pool(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,
    struct pointer_pool_graph *graph,uint32_t *pool_begin,uint32_t *pool_end) {
    int root=pool_node(p,bytes,load,at,graph);
    if(root<0) return false;
    unsigned pending[KUI_VMU_NATIVE_PATCH_POOL_DEPTH],depth=1u;
    pending[0]=(unsigned)root;
    if(!graph->nodes[root].state) graph->nodes[root].state=1u;
    while(depth) {
        struct pointer_pool_node *node=&graph->nodes[pending[depth-1u]];
        if(node->state==2u) {
            if(depth>1u) {
                struct pointer_pool_node *parent=&graph->nodes[pending[depth-2u]];
                if(node->height>=KUI_VMU_NATIVE_PATCH_POOL_DEPTH) return false;
                if(parent->height<=node->height) parent->height=node->height+1u;
            }
            --depth;continue;
        }
        if(node->scan+2u>bytes) {
            unsigned count=(node->end-node->begin)/4u;
            uint32_t mask=count==32u?UINT32_MAX:(UINT32_C(1)<<count)-1u;
            if(node->references!=mask || (node->mask_word && node->mask_references!=2u)) return false;
            node->state=2u;continue;
        }
        uint32_t pos=node->scan,first=physical(load)+node->first,last=physical(load)+node->end;
        node->scan+=2u;
        uint16_t op=halfword(p+pos);uint32_t target;
        /* Check all non-branch properties before descending, so resuming a
         * parent can never skip the raw pointer at a dependency's source. */
        if(!((load+pos)&3u) && pos+4u<=bytes) {
            uint32_t value=pointer(p+pos);target=physical(value);
            if(ram(value,1u) && target>=first && target<last) return false;
        }
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            target=((physical(load)+pos+4u)&~3u)+4u*(op&255u);
            if(target>=first && target<last) {
                if((op&0xf000u)!=0xd000u || target<physical(load)+node->begin ||
                   pos>=node->cutoff || target+4u>last) return false;
                node->references|=UINT32_C(1)<<((target-physical(load)-node->begin)/4u);
            }
        } else if((op&0xf000u)==0x9000u) {
            target=physical(load)+pos+4u+2u*(op&255u);
            if(target>=first && target<last) {
                if(!node->mask_word || target!=physical(load)+node->mask_word ||
                   pos>=node->cutoff || !pool_mask_restore(p,bytes,pos) ||
                   ++node->mask_references>2u)return false;
            }
        }
        if(branch_target(op,load+pos,&target) && target>=first && target<last) {
            int dependency=pool_node(p,bytes,load,pos,graph);
            if(dependency<0 || graph->nodes[dependency].state==1u) return false;
            if(graph->nodes[dependency].state==2u) {
                uint32_t height=graph->nodes[dependency].height;
                if(height>=KUI_VMU_NATIVE_PATCH_POOL_DEPTH) return false;
                if(node->height<=height) node->height=height+1u;
                continue;
            }
            if(depth==KUI_VMU_NATIVE_PATCH_POOL_DEPTH) return false;
            graph->nodes[dependency].state=1u;pending[depth++]=(unsigned)dependency;
        }
    }
    *pool_begin=graph->nodes[root].begin;*pool_end=graph->nodes[root].end;return true;
}
#if KUI_VMU_NATIVE_PATCH_ISLANDS
/* The literal island proof (docs/cdda-data-word-proof.md, "The rule,
 * exactly"). K-UI's builds and host tests only; every other build has none
 * of this text. After the pool proof above refuses an apparent branch S, S
 * is data when it lies in one island: the halfwords after an opener T (RTS,
 * BRA or JMP @Rn) and its non-branch delay slot, first 2-byte constants
 * each read by a MOV.W, then at most one alignment halfword (0009 or 0000)
 * nothing reads, then 4-byte words each read whole by a MOV.L or a MOVA.
 * One pass over the program, the island's own halfwords skipped as
 * sources: no RAM word anywhere names the guarded range [T+2,end), no load
 * reads it except whole constants of the island, no direct branch enters
 * it, and every constant is read. Nothing outside can then reach a halfword
 * of the island, so none of it runs. A second island never vouches for a
 * source; no window may overlap the range. */
enum {ISLAND_REACH=1024u,ISLAND_MAP=2u*ISLAND_REACH/2u};
enum {ISLAND_LONG=1u,ISLAND_WORD=2u,ISLAND_ADDRESS=4u};
struct island {uint32_t t,split,end;uint32_t low;uint8_t read[ISLAND_MAP];};
static bool island_opener(uint16_t op) {
    return op==0x000bu || (op&0xf000u)==0xa000u || (op&0xf0ffu)==0x402bu;
}
/* A legal delay slot is none of: BRA, BSR, BT, BF, BT/S, BF/S, RTS, RTE,
 * JMP, JSR, BRAF, BSRF. */
static bool island_branchlike(uint16_t op) {
    return (op&0xe000u)==0xa000u || (op&0xf900u)==0x8900u || op==0x000bu || op==0x002bu ||
        (op&0xf0dfu)==0x400bu || (op&0xf0dfu)==0x0003u;
}
static uint32_t island_literal(uint32_t load,uint32_t at,uint16_t op) {
    return ((physical(load)+at+4u)&~3u)+4u*(op&255u)-physical(load);
}
/* Which halfwords of [low,low+2*ISLAND_REACH) some load names, from any
 * position: a load reaches at most 1,024 bytes ahead of itself. */
static void island_reads(const uint8_t *p,uint32_t bytes,uint32_t load,struct island *s) {
    for(unsigned i=0;i<ISLAND_MAP;i++) s->read[i]=0u;
    uint32_t from=s->low>ISLAND_REACH?s->low-ISLAND_REACH:0u,to=s->low+2u*ISLAND_REACH;
    if(to>bytes) to=bytes;
    for(uint32_t at=from;at+2u<=to;at+=2u) {
        uint16_t op=halfword(p+at);uint32_t target,width;uint8_t kind;
        if((op&0xf000u)==0xd000u) {target=island_literal(load,at,op);width=4u;kind=ISLAND_LONG;}
        else if((op&0xff00u)==0xc700u) {target=island_literal(load,at,op);width=4u;kind=ISLAND_ADDRESS;}
        else if((op&0xf000u)==0x9000u) {target=at+4u+2u*(op&255u);width=2u;kind=ISLAND_WORD;}
        else continue;
        if(target>=s->low && target-s->low<2u*ISLAND_REACH && target+width<=bytes)
            s->read[(target-s->low)/2u]|=kind;
    }
}
static uint8_t island_read(const struct island *s,uint32_t at) {
    return at>=s->low && at-s->low<2u*ISLAND_REACH?s->read[(at-s->low)/2u]:0u;
}
/* The nearest opener behind `at` whose island holds it. `fill`: the census
 * question, whose alignment halfword may also be 0xffff. */
static bool island_shape(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,struct island *s,
    bool fill,bool canonical) {
    if(at<4u) return false;
    s->low=at>ISLAND_REACH?at-ISLAND_REACH:0u;
    island_reads(p,bytes,load,s);
    for(uint32_t t=at-4u;;t-=2u) {
        /* A pointer in the pool itself can look like BRA. For paired
         * pools, never open on a literal, including its upper half. */
        bool literal=canonical && (island_read(s,t) || island_read(s,t+2u) ||
            (t>=2u && (island_read(s,t-2u)&(ISLAND_LONG|ISLAND_ADDRESS))));
        if(!literal && island_opener(halfword(p+t)) && !island_branchlike(halfword(p+t+2u))) {
            uint32_t pos=t+4u;
            while(pos+2u<=bytes && pos+2u-t<=ISLAND_REACH && island_read(s,pos)==ISLAND_WORD) pos+=2u;
            uint32_t split=pos;
            if(((physical(load)+pos)&3u) && pos+2u<=bytes && pos+2u-t<=ISLAND_REACH &&
               (halfword(p+pos)==0x0009u || !halfword(p+pos) || (fill && halfword(p+pos)==0xffffu)) &&
               !island_read(s,pos)) pos+=2u;
            if(!((physical(load)+pos)&3u))
                while(pos+4u<=bytes && pos+4u-t<=ISLAND_REACH &&
                      (island_read(s,pos)&(ISLAND_LONG|ISLAND_ADDRESS)) && !island_read(s,pos+2u)) pos+=4u;
            if(at<pos) {s->t=t;s->split=split;s->end=pos;return true;}
        }
        if(t<s->low+2u) return false;
    }
}
static bool island_proof(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,
    const uint32_t *begins,const uint32_t *ends,size_t windows,uint32_t *first,uint32_t *last,unsigned mode,uint32_t *prior) {
    struct island s;
    if(!island_shape(p,bytes,load,at,&s,mode==1u,prior!=NULL)) return false;
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    /* Only the second attempt for Viva. End after the complete literal.
     * Every discarded halfword becomes an external source for all the
     * branch, pointer and literal checks below. */
    if(mode==2u) {
        uint32_t end=(at&~3u)+4u;
        if((s.split&3u) || at<s.split || end>=s.end) return false;
        s.end=end;
    }
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    /* Mode 3, Virtual-On (US) alone (docs/cdda-b2-build.md). Both pools open
     * after an RTS, and the apparent instruction is the low half of a
     * complete, aligned, in-image pointer loaded with MOV.L. */
    if(mode==3u && (halfword(p+s.t)!=0x000bu || ((load+at)&3u) || at<s.split || at+4u>s.end ||
       island_read(&s,at)!=ISLAND_LONG || !ram(pointer(p+at),2u) || (pointer(p+at)&1u) ||
       physical(pointer(p+at))-physical(load)>bytes-2u)) return false;
#endif
#if KUI_NATIVE_ISLAND_PAIR
    if(prior && mode!=3u) {
        /* In both pools the apparent branch is the low half of a
         * complete, aligned, in-image pointer loaded with MOV.L. */
        if(((load+at)&3u) || at<s.split || at+4u>s.end ||
           island_read(&s,at)!=ISLAND_LONG || !ram(pointer(p+at),2u) ||
           (pointer(p+at)&1u) || physical(pointer(p+at))-physical(load)>bytes-2u) return false;
        uint32_t target;
        if(*prior) {
            /* The earlier pool opens with BRA/NOP, landing exactly
             * after its constants. No further dependency is permitted. */
            if((halfword(p+s.t)&0xf000u)!=0xa000u || halfword(p+s.t+2u)!=9u ||
               !branch_target(halfword(p+s.t),load+s.t,&target) || target!=physical(load)+s.end)
                return false;
        } else if(halfword(p+s.t)!=0x000bu || s.split!=s.t+4u) return false;
    }
#endif
    const uint32_t guard=s.t+2u,begin=s.t+4u;
    for(size_t i=0;i<windows;i++)
        if(physical(load)+guard<ends[i] && begins[i]<physical(load)+s.end) return false;
    uint32_t marks[ISLAND_REACH/64u]={0};
    KUI_SCAN_FOR(uint32_t,pos,0,pos+2u<=bytes,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL|KUI_SCAN_MOVW|KUI_SCAN_TRANS,p,bytes,(!((physical(load)+pos)&3u) && pos+4u<=bytes && ram(pointer(p+pos),1u)) || (halfword(p+pos)&0xf000u)==0xd000u || (halfword(p+pos)&0xff00u)==0xc700u || (halfword(p+pos)&0xf000u)==0x9000u || (halfword(p+pos)&0xe000u)==0xa000u || (halfword(p+pos)&0xff00u)==0x8900u || (halfword(p+pos)&0xff00u)==0x8b00u || (halfword(p+pos)&0xff00u)==0x8d00u || (halfword(p+pos)&0xff00u)==0x8f00u) {
        uint16_t op=halfword(p+pos);uint32_t target;
        if(!((physical(load)+pos)&3u) && pos+4u<=bytes) {
            uint32_t value=pointer(p+pos);
            if(ram(value,1u) && physical(value)>=physical(load)+guard &&
               physical(value)<physical(load)+s.end) return false;
        }
        if(pos>=begin && pos<s.end) continue;   /* the island's own halfwords never run */
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            target=island_literal(load,pos,op);
            if(target>=guard && target<s.end) {
                if(target<s.split || ((physical(load)+target)&3u) || target+4u>s.end) return false;
                marks[(target-s.t)/64u]|=UINT32_C(1)<<((target-s.t)/2u%32u);
            }
        } else if((op&0xf000u)==0x9000u) {
            target=pos+4u+2u*(op&255u);
            if(target>=guard && target<s.end) {
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
                /* Mode 3: one apparent MOV.W from earlier in the image may
                 * name half of a whole word. Its own pool is proved next. */
                if(mode==3u && target>=s.split && !*prior && pos && pos<s.t) {*prior=pos;continue;}
#endif
                if(target<begin || target>=s.split) return false;
                marks[(target-s.t)/64u]|=UINT32_C(1)<<((target-s.t)/2u%32u);
            }
        }
        if(branch_target(op,load+pos,&target) && target>=physical(load)+guard &&
           target<physical(load)+s.end) {
#if KUI_NATIVE_ISLAND_PAIR
            /* Only one apparent BRA from earlier in the image, to a
             * whole word. Defer it until the independent scan below. */
            if(!prior || mode==3u || *prior || !pos || pos>=s.t || (op&0xf000u)!=0xa000u ||
               (target&3u) || target<physical(load)+s.split || target+4u>physical(load)+s.end)
                return false;
            *prior=pos;
#else
            return false;
#endif
        }
    }
    for(uint32_t e=begin;e<s.end;) {
        bool word=e>=s.split && !((physical(load)+e)&3u);
        if(!word && e>=s.split) {e+=2u;continue;}   /* the alignment halfword */
        if(!(marks[(e-s.t)/64u]>>((e-s.t)/2u%32u)&1u)) return false;
        e+=word?4u:2u;
    }
    *first=guard;*last=s.end;return true;
}
/* Today's pool proof, then the island proof where it refuses. A refused
 * pool attempt leaves no node of its own behind. */
static bool pool_or_island(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,
    struct pointer_pool_graph *graph,uint32_t *pool_begin,uint32_t *pool_end,unsigned islands) {
    if(!islands) return pointer_pool(p,bytes,load,at,graph,pool_begin,pool_end);
    struct pointer_pool_graph saved=*graph;
    if(pointer_pool(p,bytes,load,at,graph,pool_begin,pool_end)) return true;
    *graph=saved;
    if(island_proof(p,bytes,load,at,graph->begins,graph->ends,graph->windows,pool_begin,pool_end,0u,NULL))
        return true;
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
    if(load==0x8c010000u && bytes==1581356u && (at==0x27858u || at==0x2785cu) &&
            island_proof(p,bytes,load,at,graph->begins,graph->ends,graph->windows,pool_begin,pool_end,2u,NULL)) return true;
#endif
#if KUI_NATIVE_ISLAND_PAIR
    /* Two sequential passes use one stack frame at a time. The supporting
     * pool must end before the primary opener, cannot depend on it (or
     * another pool), and sees the same complete set of guarded windows. */
    uint32_t prior=0u,first,last;
    if(islands==2u &&
       island_proof(p,bytes,load,at,graph->begins,graph->ends,graph->windows,pool_begin,pool_end,0u,&prior) &&
       prior && island_proof(p,bytes,load,prior,graph->begins,graph->ends,graph->windows,&first,&last,0u,&prior) &&
       last<=*pool_begin-2u) return true;
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    /* The same order for mode 3: the pool that holds the put-aside MOV.W sees
     * the same windows, may put nothing aside, and ends before the opener. */
    uint32_t aside=0u,low,high;
    if(islands==3u &&
       island_proof(p,bytes,load,at,graph->begins,graph->ends,graph->windows,pool_begin,pool_end,3u,&aside) &&
       aside && island_proof(p,bytes,load,aside,graph->begins,graph->ends,graph->windows,&low,&high,3u,&aside) &&
       high<=*pool_begin-2u) return true;
#endif
    return false;
}
#endif
bool kui_vmu_native_patch_encode(uint32_t address,uint32_t target,uint16_t out[6]) {
    uint32_t area=target&UINT32_C(0xe0000000);
    if(!out || (address&1u) || (target&1u) || !ram(address,12u) ||
       (area!=UINT32_C(0x80000000) && area!=UINT32_C(0xa0000000)) ||
       physical(target)<UINT32_C(0x0c000000) || physical(target)>UINT32_C(0x0cfffffe)) return false;
    uint16_t patch[6]={UINT16_C(0xd001),UINT16_C(0x402b),9u,9u,9u,9u};
    unsigned literal=(address&2u)?3u:4u;
    patch[literal]=(uint16_t)target;patch[literal+1u]=(uint16_t)(target>>16);
    for(unsigned i=0;i<6u;i++) out[i]=patch[i];
    return true;
}
bool kui_vmu_native_patch_encode_head(uint32_t address,uint16_t out[4]) {
    if(!out || (address&1u) || !ram(address,20u)) return false;
    const uint16_t head[4]=KUI_VMU_NATIVE_PATCH_HEAD;
    for(unsigned i=0;i<4u;i++) out[i]=head[i];
    return true;
}
#if KUI_VMU_NATIVE_PATCH_ISLANDS
static bool interiors(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count,unsigned islands) {
#else
bool kui_vmu_native_patch_no_interiors(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count) {
#endif
    if(!image || bytes>0xc00000u || bytes<2u ||
       bytes>UINTPTR_MAX-(uintptr_t)image || !ram(load,(uint32_t)bytes) ||
       !windows || !count || count>9u || (load&1u)) return false;
    uint32_t begins[9],ends[9],first=UINT32_MAX,last=0u;
    for(size_t i=0;i<count;i++) {
        uint32_t begin=windows[i].begin,span=windows[i].bytes;
        if(!ram(begin,span) || ((begin|span)&1u) || span<2u ||
           physical(begin)<physical(load) || physical(begin)-physical(load)>bytes ||
           span>bytes-(physical(begin)-physical(load))) return false;
        begins[i]=physical(begin);ends[i]=begins[i]+span;
        for(size_t j=0;j<i;j++) if(begins[i]<ends[j] && begins[j]<ends[i]) return false;
        if(begins[i]<first) first=begins[i];
        if(ends[i]>last) last=ends[i];
    }
    const uint8_t *data=image;uint32_t pool_begin=0u,pool_end=0u;
    struct pointer_pool_graph pools;
    pools.count=0u;pools.windows=(unsigned)count;pools.begins=begins;pools.ends=ends;
    KUI_SCAN_FOR(uint32_t,at,0,at+2u<=bytes,2u,KUI_SCAN_TRANS|KUI_SCAN_WORD,data,bytes,(halfword(data+at)&0xe000u)==0xa000u || (halfword(data+at)&0xff00u)==0x8900u || (halfword(data+at)&0xff00u)==0x8b00u || (halfword(data+at)&0xff00u)==0x8d00u || (halfword(data+at)&0xff00u)==0x8f00u || (!((load+at)&3u) && at+4u<=bytes && ram(pointer(data+at),1u))) {
        uint32_t op=(uint32_t)data[at]|(uint32_t)data[at+1u]<<8;
        int32_t displacement=0;bool branch=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {
            displacement=(int32_t)(op&0xfffu);if(displacement&0x800) displacement-=0x1000;
            branch=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            displacement=(int32_t)(op&0xffu);if(displacement&0x80) displacement-=0x100;
            branch=true;
        }
        /* The admitted windows are usually clustered in a small SDK region.
         * Most executable/data halfwords cannot reach it. Do not reread and
         * normalize every window for each unrelated branch or RAM literal. */
        uint32_t target;
        if(branch) {
            target=physical(load+at+4u+(uint32_t)(displacement*2));
            if(target>first && target<last)
                for(size_t i=0;i<count;i++) if(target>begins[i] && target<ends[i]) {
                    if(!(at>=pool_begin && at<pool_end) &&
#if KUI_VMU_NATIVE_PATCH_ISLANDS
                       !pool_or_island(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end,islands)) return false;
#else
                       !pointer_pool(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end)) return false;
#endif
                    for(size_t j=0;j<count;j++)
                        if(physical(load)+pool_begin<ends[j] &&
                           begins[j]<physical(load)+pool_end) return false;
                    break;
                }
        }
        if(!((load+at)&3u) && at+4u<=bytes) {
            uint32_t pointer=op|(uint32_t)data[at+2u]<<16|(uint32_t)data[at+3u]<<24;
            target=physical(pointer);
            if(target>first && target<last && ram(pointer,1u))
                for(size_t i=0;i<count;i++) if(target>begins[i] && target<ends[i]) return false;
        }
    }
    return true;
}
#if KUI_VMU_NATIVE_PATCH_ISLANDS
bool kui_vmu_native_patch_no_interiors(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count) {
    return interiors(image,bytes,load,windows,count,false);
}
#if KUI_NATIVE_ISLAND_PAIR
bool kui_vmu_native_patch_no_interiors_pair(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count) {
    return interiors(image,bytes,load,windows,count,2u);
}
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
bool kui_vmu_native_patch_no_interiors_half(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count) {
    return interiors(image,bytes,load,windows,count,3u);
}
#endif
bool kui_vmu_native_patch_no_interiors_islands(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *windows,size_t count) {
    return interiors(image,bytes,load,windows,count,true);
}
bool kui_vmu_native_patch_no_interior_islands(const void *image,size_t bytes,uint32_t load,
    uint32_t begin,uint32_t span) {
    const struct kui_vmu_native_patch_window window={begin,span};
    return interiors(image,bytes,load,&window,1u,true);
}
bool kui_vmu_native_patch_island_data(const void *image,size_t bytes,uint32_t load,uint32_t at) {
    uint32_t first,last;
    if(!image || bytes>UINT32_C(0xc00000) || at>=bytes || (at&1u)) return false;
    return island_proof(image,(uint32_t)bytes,load,at,NULL,NULL,0u,&first,&last,1u,NULL);
}
#endif
bool kui_vmu_native_patch_no_interior(const void *image,size_t bytes,uint32_t load,
    uint32_t begin,uint32_t span) {
    const struct kui_vmu_native_patch_window window={begin,span};
    return kui_vmu_native_patch_no_interiors(image,bytes,load,&window,1u);
}
