/* SPDX-License-Identifier: GPL-3.0-only */
/* S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 7). Host check, not a console test. Opens no game file: the
 * images come on stdin from feed_all.py (python3 -I). Built by family_reuse.sh from:
 *   proto   the prototype's native_sdk_sci_route.c with KUI_NATIVE_SDK_SCI_FAMILY_REUSE=1, as the CD music
 *           reader's stage compiles it (KUI_NATIVE_SCI_EARLY_LOOP=1, KUI_NATIVE_SCI_EARLY_UNROLLED=1);
 *   base    the base's native_sdk_sci_route.c with the same early switches (75805fbde542's discovery);
 *   reader  the base's native_sdk_sci_family.c with no early switch, as the reader's stage compiles it today
 *           (the waiting route's second search in 75805fbde542);
 *   flagged the same finder with both early switches (the discovery's image half, as a separate function).
 * For every image and each of three live models (Z: every live word reads 0, an unfilled table, as at a late
 * program's heap call; F: every live read fails; L: a live table copied from the image's own family, as after
 * the SDK has set it up) it checks:
 *   - proto's return and plan equal base's (the switch changes no answer of the discovery);
 *   - proto's record: NOT_RUN only when base refused before its image half; else the record equals flagged's
 *     result and roles; and it is compared with reader's (equal, or the image is listed by kind);
 * and, for the images the late table lists (by size and SHA-256, include/kui/native_sdk_sci_late.h), whether the
 * waiting route's condition on the discovery holds (Z: -1) and what the record is.
 * MUTATE=n adds n mutations per late image (single bytes, words, copied blocks, in the family's own regions and
 * anywhere), each checked under Z as above. Prints ids, results, addresses and counts only. */
#include "kui/native_sdk_sci_route.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/native_sdk_sci_late.h"
#include "kui/hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int base_discover(const void *,size_t,uint32_t,uint32_t,uint32_t,uint32_t,kui_native_sdk_sci_route_read,void *,
    struct kui_native_sdk_sci_route_plan *);
int finder_reader(const void *,size_t,uint32_t,struct kui_native_sdk_sci_family *);
int finder_flagged(const void *,size_t,uint32_t,struct kui_native_sdk_sci_family *);
#define LOAD UINT32_C(0x8c010000)
#define VBR UINT32_C(0x8c00f400)
#define SR UINT32_C(0x400000f0)
#define CALLBACK UINT32_C(0x8c004000)
struct live {const uint8_t *image;size_t n;int model;struct kui_native_sdk_sci_family f;bool early;};
static uint32_t le(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static bool image_word(const struct live *l,uint32_t a,uint32_t *w) {
    uint32_t p=(a&UINT32_C(0x1fffffff))|UINT32_C(0x80000000);
    if(p<LOAD || p-LOAD>l->n || l->n-(p-LOAD)<4u)return false;
    *w=le(l->image+(p-LOAD));return true;
}
static bool live_read(void *context,uint32_t a,uint32_t *w) {
    const struct live *l=context;
    if(l->model=='Z'){*w=0u;return true;}
    if(l->model=='F')return false;
    /* L: the copied vector at VBR+0x600 (its common word the image's), both SCI slots the original default,
     * every other address the image's own word. */
    unsigned words=l->early?13u:24u,common=l->early?12u:22u;
    if(a>=VBR+0x600u && a<VBR+0x600u+4u*words) {
        unsigned i=(a-VBR-0x600u)/4u;
        if(i==common){*w=l->f.normal;return true;}
        return image_word(l,l->f.vector+4u*i,w);
    }
    if(a==VBR+0x25cu || a==VBR+0x260u){*w=l->f.original;return true;}
    if(image_word(l,a,w))return true;
    *w=0u;return true;
}
static unsigned long total,cases,ret_same,plan_same,notrun,rec_flagged,rec_reader,rec_reader_differs,bad;
static bool same_roles(const struct kui_native_sdk_sci_family *a,const struct kui_native_sdk_sci_family *b) {
    return !memcmp(a,b,sizeof(*a));
}
/* One case: returns the proto record's result. */
static int one(const char *id,const uint8_t *img,size_t n,int model,const struct kui_native_sdk_sci_family *lf,
    bool early,int fr,const struct kui_native_sdk_sci_family *rf,int ff,const struct kui_native_sdk_sci_family *flf,
    bool quiet,struct kui_native_sdk_sci_route_family *out_rec,int *out_ret) {
    struct live l={img,n,model,{0u,0u,0u,0u},early};
    if(lf)l.f=*lf;
    struct kui_native_sdk_sci_route_plan pb,pp;struct kui_native_sdk_sci_route_family rec;
    memset(&rec,0x5a,sizeof(rec));
    int rb=base_discover(img,n,LOAD,VBR,SR,CALLBACK,live_read,&l,&pb);
    int rp=kui_native_sdk_sci_route_discover_family(img,n,LOAD,VBR,SR,CALLBACK,live_read,&l,&pp,&rec);
    cases++;
    bool ok=true;
    if(rb==rp)ret_same++;else ok=false;
    if(!memcmp(&pb,&pp,sizeof(pb)))plan_same++;else ok=false;
    if(rec.result==KUI_NATIVE_SDK_SCI_FAMILY_NOT_RUN)notrun++;
    else {
        if(rec.result==ff && same_roles(&rec.roles,flf))rec_flagged++;else ok=false;
        if(rec.result==fr && same_roles(&rec.roles,rf))rec_reader++;
        else {rec_reader_differs++;
            if(!quiet)printf("%s %c record %d differs from the reader's finder %d\n",id,model,rec.result,fr);}
    }
    if(!ok){bad++;printf("%s %c MISMATCH base %d proto %d record %d flagged %d\n",id,model,rb,rp,rec.result,ff);}
    if(out_rec)*out_rec=rec;
    if(out_ret)*out_ret=rp;
    return rec.result;
}
static uint64_t rng=UINT64_C(0x9e3779b97f4a7c15);
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return (uint32_t)rng;}
int main(void) {
    const char *m=getenv("MUTATE");unsigned mutate=m?(unsigned)strtoul(m,NULL,10):0u;
    char id[32];unsigned long fn,en;
    unsigned long late_seen=0,mut_cases=0,mut_same_reader=0,mut_differs=0,mut_answer[3]={0,0,0};
    unsigned long kinds[4][3]={{0}}; /* [result of reader+1][...] unused */
    (void)kinds;
    while(scanf("%31s %lu %lu",id,&fn,&en)==3 && getchar()=='\n') {
        uint8_t *buf=malloc(fn?fn:1);
        if(!buf || fread(buf,1,fn,stdin)!=fn){fprintf(stderr,"short read %s\n",id);return 2;}
        total++;
        struct kui_native_sdk_sci_family rf,flf;
        int fr=finder_reader(buf,en,LOAD,&rf),ff=finder_flagged(buf,en,LOAD,&flf);
        bool early=ff==1 && kui_native_sdk_sci_late_early(flf.vector,flf.normal);
        uint8_t sha[32];struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,buf,en);kui_sha256_digest(&h,sha);
        bool late=kui_native_sdk_sci_late_row(sha,(uint32_t)en);
        if(fr!=ff)printf("%s finders differ: reader %d flagged %d (flagged vector %08x)\n",id,fr,ff,(unsigned)flf.vector);
        else if(fr==1 && !same_roles(&rf,&flf))printf("%s finders differ in roles\n",id);
        for(const char *mo="ZFL";*mo;mo++) {
            struct kui_native_sdk_sci_route_family rec;int ret;
            one(id,buf,en,*mo,ff==1?&flf:NULL,early,fr,&rf,ff,&flf,false,&rec,&ret);
            if(late)printf("%s LATE %c: discovery %d (waiting route %s), record %d vector %08x normal %08x fpu %08x original %08x; "
                "reader's finder %d vector %08x normal %08x fpu %08x original %08x; %s\n",id,*mo,ret,
                ret==-1?"taken":"not taken",rec.result,(unsigned)rec.roles.vector,(unsigned)rec.roles.normal,
                (unsigned)rec.roles.fpu,(unsigned)rec.roles.original,fr,(unsigned)rf.vector,(unsigned)rf.normal,
                (unsigned)rf.fpu,(unsigned)rf.original,
                rec.result==fr && same_roles(&rec.roles,&rf)?"SAME":"DIFFERENT");
        }
        if(late)late_seen++;
        if(late && mutate && ff==1) {
            uint8_t *mu=malloc(en);
            uint32_t base_at=flf.vector-LOAD,def_at=(flf.original&UINT32_C(0x1fffffff))-(LOAD&UINT32_C(0x1fffffff));
            for(unsigned k=0;k<mutate;k++) {
                memcpy(mu,buf,en);
                uint32_t kind=rnd()%6u,at;
                switch(kind) {
                case 0: at=base_at-0x40u+rnd()%0x400u; if(at<en)mu[at]=(uint8_t)rnd(); break;   /* stubs/vector, common */
                case 1: at=def_at+rnd()%0x100u; if(at<en)mu[at]=(uint8_t)rnd(); break;           /* the default */
                case 2: at=rnd()%en; mu[at]=(uint8_t)rnd(); break;                               /* anywhere */
                case 3: at=(rnd()%(en-4u))&~3u; {uint32_t w=rnd();memcpy(mu+at,&w,4);} break;   /* a word anywhere */
                case 4: { /* copy the vector/stub's 0x40 bytes to another 4-aligned place: a second candidate */
                    uint32_t from=base_at;at=(rnd()%(en-0x80u))&~3u;
                    if(from+0x40u<=en)memmove(mu+at,buf+from,0x40u);} break;
                default: { /* copy 0x60 bytes around the default */
                    at=(rnd()%(en-0x100u))&~1u; if(def_at+0x60u<=en)memmove(mu+at,buf+def_at,0x60u);} break;
                }
                struct kui_native_sdk_sci_family mr,mf;
                int mfr=finder_reader(mu,en,LOAD,&mr),mff=finder_flagged(mu,en,LOAD,&mf);
                struct kui_native_sdk_sci_route_family rec;int ret;
                one(id,mu,en,'Z',NULL,early,mfr,&mr,mff,&mf,true,&rec,&ret);
                mut_cases++;if(mfr>=-1 && mfr<=1)mut_answer[mfr+1]++;
                if(rec.result==mfr && same_roles(&rec.roles,&mr))mut_same_reader++;
                else {mut_differs++;printf("%s mutation %u kind %u at %08x: record %d, reader's finder %d\n",id,k,(unsigned)kind,(unsigned)at,rec.result,mfr);}
            }
            free(mu);
        }
        free(buf);
    }
    printf("images %lu (late rows %lu); cases %lu: return equal %lu, plan equal %lu, record NOT_RUN %lu, "
        "record equal to the flagged finder %lu, to the reader's finder %lu, differs from the reader's %lu; mismatches %lu\n",
        total,late_seen,cases,ret_same,plan_same,notrun,rec_flagged,rec_reader,rec_reader_differs,bad);
    if(mutate)printf("mutations of late images %lu (the reader's finder answers -1: %lu, 0: %lu, 1: %lu): "
        "record equal to the reader's finder %lu, differs %lu\n",
        mut_cases,mut_answer[0],mut_answer[1],mut_answer[2],mut_same_reader,mut_differs);
    return bad?1:0;
}
