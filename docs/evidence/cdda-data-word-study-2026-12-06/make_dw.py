# Study tool (data-word proof): a scratch copy of the production interior scanner (src/core/vmu_native_patch.c)
# with the candidate proof behind run-time switches. Nothing here is a build for delivery.
# usage: python3 -I make_dw.py REPO OUTDIR      (writes OUTDIR/vmu_native_patch.c)
import sys, pathlib
repo, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
def rep(text, old, new):
    assert text.count(old)==1, (old, text.count(old))
    return text.replace(old, new)
c=(repo/'src/core/vmu_native_patch.c').read_text()
c=rep(c,'''bool kui_vmu_native_patch_encode(uint32_t address''',r'''/* ---- Study prototype: the literal island proof -------------------------------------------------------------
 * dw_on: 1 the proof stands behind today's pool proof. Variant bits: 2 a MOVA reference counts as a word's read;
 * 4 only RTS opens an island (no BRA/BRAF/JMP/RTE); 8 no halfword entries (MOV.W constants); 16 the island's own
 * branch-like data may not discharge itself (no cycles), so a proof is one island; 32 only RTS, BRA and JMP open an
 * island (no BRAF/RTE); 64 a live source outside the island refuses at once (no second island). dw_stats collects
 * what the proof saw. */
unsigned dw_on;
struct dw_stats {unsigned calls,proved,scans,nodes,max_bytes,max_nodes,halfwords,mova,transfer[5],cycles;
    unsigned fail_shape,fail_pointer,fail_read,fail_branch,fail_unread,fail_limit,fail_window;} dw_stats;
enum {DW_NODES=8u,DW_MAX=1024u};
struct dw_node {uint32_t t,begin,end,split;};  /* transfer at t, delay at t+2, halfword entries [t+4,split), words to end */
struct dw_set {struct dw_node n[DW_NODES];unsigned count;uint8_t *read;};
static int dw_transfer(uint16_t op) {
    if(op==0x000bu) return 0;                       /* RTS */
    if(dw_on&4u) return -1;
    if((op&0xf000u)==0xa000u) return 1;             /* BRA */
    if((op&0xf0ffu)==0x402bu) return 2;             /* JMP @Rn */
    if(dw_on&32u) return -1;
    if((op&0xf0ffu)==0x0023u) return 3;             /* BRAF Rn */
    if(op==0x002bu) return 4;                       /* RTE */
    return -1;
}
static bool dw_branchlike(uint16_t op) {      /* anything with a delay slot or a branch: not a legal delay slot */
    return (op&0xe000u)==0xa000u || (op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u || (op&0xff00u)==0x8d00u ||
        (op&0xff00u)==0x8f00u || op==0x000bu || op==0x002bu || (op&0xf0ffu)==0x402bu || (op&0xf0ffu)==0x400bu ||
        (op&0xf0ffu)==0x0023u || (op&0xf0ffu)==0x0003u;
}
/* Readers by kind, from every position (live or not): bit0 a MOV.L names this word, bit1 a MOV.W names this
 * halfword, bit2 a MOVA names this word. The island's shape is read from these; the proof then counts live ones. */
static void dw_reads(const uint8_t *p,uint32_t bytes,uint8_t *read) {
    for(uint32_t i=0;i<bytes/2u;i++) read[i]=0u;
    for(uint32_t at=0;at+2u<=bytes;at+=2u) {
        uint16_t op=halfword(p+at);uint32_t t;
        if((op&0xf000u)==0xd000u) {t=((at+4u)&~3u)+4u*(op&255u);if(t+4u<=bytes) read[t/2u]|=1u;}
        else if((op&0xff00u)==0xc700u) {t=((at+4u)&~3u)+4u*(op&255u);if(t+4u<=bytes) read[t/2u]|=4u;}
        else if((op&0xf000u)==0x9000u) {t=at+4u+2u*(op&255u);if(t+2u<=bytes) read[t/2u]|=2u;}
    }
}
/* The island holding `at`: the nearest boundary behind it whose entries reach it. */
static bool dw_shape(const uint8_t *p,uint32_t bytes,const uint8_t *read,uint32_t at,struct dw_node *node) {
    uint32_t low=at>DW_MAX?at-DW_MAX:0u;
    for(uint32_t t=at>=4u?at-4u:0u;t>=low;t-=2u) {
        if(dw_transfer(halfword(p+t))>=0 && !dw_branchlike(halfword(p+t+2u))) {
            uint32_t pos=t+4u;
            if(!(dw_on&8u)) while(pos+2u<=bytes && (read[pos/2u]&2u) && !(read[pos/2u]&5u)) pos+=2u;
            uint32_t split=pos;
            if(pos&3u) {
                uint16_t pad=halfword(p+pos);
                if((pad==0x0009u || pad==0u) && !read[pos/2u]) pos+=2u;
            }
            if(!(pos&3u)) while(pos+4u<=bytes && pos-t<DW_MAX &&
                  ((read[pos/2u]&1u) || ((dw_on&2u) && (read[pos/2u]&4u))) && !(read[pos/2u+1u]&7u)) pos+=4u;
            if(at>=t+4u && at<pos) {*node=(struct dw_node){t,t+4u,pos,split};return true;}
        }
        if(!t) break;
    }
    return false;
}
static int dw_find(const struct dw_set *s,uint32_t at,bool dead) {   /* dead: [begin,end); else [t+2,end) */
    for(unsigned i=0;i<s->count;i++) if(at>=(dead?s->n[i].begin:s->n[i].t+2u) && at<s->n[i].end) return (int)i;
    return -1;
}
static bool dw_add(const uint8_t *p,uint32_t bytes,struct dw_set *s,uint32_t at,const uint32_t *begins,
    const uint32_t *ends,unsigned windows,uint32_t load) {
    struct dw_node node;
    if(!dw_shape(p,bytes,s->read,at,&node)) {dw_stats.fail_shape++;return false;}
    if(s->count==DW_NODES) {dw_stats.fail_limit++;return false;}
    for(unsigned i=0;i<s->count;i++) if(node.t+2u<s->n[i].end && s->n[i].t+2u<node.end) {dw_stats.fail_shape++;return false;}
    for(unsigned i=0;i<windows;i++)
        if(physical(load)+node.t+2u<ends[i] && begins[i]<physical(load)+node.end) {dw_stats.fail_window++;return false;}
    s->n[s->count++]=node;return true;
}
/* One full scan under the set's hypothesis. Returns 1 proved, 0 refused, 2 a node was added (scan again). */
static int dw_scan(const uint8_t *p,uint32_t bytes,uint32_t load,struct dw_set *s,uint32_t *live,
    const uint32_t *begins,const uint32_t *ends,unsigned windows) {
    dw_stats.scans++;
    for(unsigned i=0;i<s->count;i++) live[i]=0u;
    uint32_t marks[DW_NODES][DW_MAX/64u+1u];
    for(unsigned i=0;i<s->count;i++) for(unsigned j=0;j<DW_MAX/64u+1u;j++) marks[i][j]=0u;
    for(uint32_t at=0;at+2u<=bytes;at+=2u) {
        uint16_t op=halfword(p+at);uint32_t t;int k;
        if(!((load+at)&3u) && at+4u<=bytes) {
            uint32_t value=pointer(p+at);
            if(ram(value,1u) && physical(value)>=physical(load) && (k=dw_find(s,physical(value)-physical(load),false))>=0)
                {dw_stats.fail_pointer++;return 0;}
        }
        if(dw_find(s,at,true)>=0) {                               /* a dead source: never executed */
            if((dw_on&16u) && branch_target(op,load+at,&t) && t>=physical(load) &&
               dw_find(s,t-physical(load),false)>=0) {dw_stats.cycles++;return 0;}
            continue;
        }
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            t=((at+4u)&~3u)+4u*(op&255u);
            if((k=dw_find(s,t,false))>=0) {
                const struct dw_node *n=&s->n[k];
                bool mova=(op&0xff00u)==0xc700u;
                if(t<n->split || (t&3u) || t+4u>n->end || (mova && !(dw_on&2u))) {dw_stats.fail_read++;return 0;}
                if(mova) dw_stats.mova++;
                marks[k][(t-n->t)/2u/32u]|=1u<<((t-n->t)/2u%32u);
            }
        } else if((op&0xf000u)==0x9000u) {
            t=at+4u+2u*(op&255u);
            if((k=dw_find(s,t,false))>=0) {
                const struct dw_node *n=&s->n[k];
                if(t<n->begin || t>=n->split) {dw_stats.fail_read++;return 0;}
                marks[k][(t-n->t)/2u/32u]|=1u<<((t-n->t)/2u%32u);
            }
        }
        if(branch_target(op,load+at,&t) && t>=physical(load) && (k=dw_find(s,t-physical(load),false))>=0) {
            if((dw_on&64u) || dw_find(s,at,false)>=0 || !dw_add(p,bytes,s,at,begins,ends,windows,load)) {dw_stats.fail_branch++;return 0;}
            return 2;
        }
    }
    for(unsigned i=0;i<s->count;i++) {
        const struct dw_node *n=&s->n[i];
        for(uint32_t e=n->begin;e<n->end;) {
            bool word=e>=n->split && !(e&3u);
            if(!word && e>=n->split) {e+=2u;continue;}              /* the alignment halfword */
            if(!(marks[i][(e-n->t)/2u/32u]>>((e-n->t)/2u%32u)&1u)) {dw_stats.fail_unread++;return 0;}
            e+=word?4u:2u;
        }
        if(n->split>n->begin) dw_stats.halfwords++;
    }
    return 1;
}
static bool dw_island(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,const uint32_t *begins,
    const uint32_t *ends,unsigned windows,uint32_t *first,uint32_t *last) {
    static uint8_t read[0xc00000u/2u];static uint32_t seen_bytes;static const uint8_t *seen;
    dw_stats.calls++;
    if(seen!=p || seen_bytes!=bytes) {dw_reads(p,bytes,read);seen=p;seen_bytes=bytes;}
    struct dw_set s={.count=0u,.read=read};uint32_t live[DW_NODES];
    if(!dw_add(p,bytes,&s,at,begins,ends,windows,load)) return false;
    for(unsigned round=0;round<DW_NODES+1u;round++) {
        int r=dw_scan(p,bytes,load,&s,live,begins,ends,windows);
        if(r==0) return false;
        if(r==1) {
            dw_stats.proved++;dw_stats.nodes+=s.count;if(s.count>dw_stats.max_nodes) dw_stats.max_nodes=s.count;
            for(unsigned i=0;i<s.count;i++) {
                if(s.n[i].end-s.n[i].t>dw_stats.max_bytes) dw_stats.max_bytes=s.n[i].end-s.n[i].t;
                dw_stats.transfer[dw_transfer(halfword(p+s.n[i].t))]++;
            }
            *first=s.n[0].t+2u;*last=s.n[0].end;return true;
        }
    }
    dw_stats.fail_limit++;return false;
}
bool kui_vmu_native_patch_encode(uint32_t address''')
c=rep(c,'''                    if(!(at>=pool_begin && at<pool_end) &&
                       !pointer_pool(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end)) return false;''','''                    if(!(at>=pool_begin && at<pool_end)) {
                        struct pointer_pool_graph saved=pools;
                        if(!pointer_pool(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end)) {
                            pools=saved;
                            if(!dw_on || !dw_island(data,(uint32_t)bytes,load,at,begins,ends,(unsigned)count,
                                                    &pool_begin,&pool_end)) return false;
                        }
                    }''')
(out/'vmu_native_patch.c').write_text(c)
print('written')
