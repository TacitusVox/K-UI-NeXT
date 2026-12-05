# Study tool (B2): a scratch copy of the production exit check with candidate rules behind a run-time mask.
# Nothing here is a build for delivery: it measures which programs each candidate rule would admit.
# usage: python3 -I make_proto.py REPO OUTDIR
#   mask bit 1  PVR pair with nothing else, as the two-entry pair-only record
#   mask bit 2  either loader body with either non-early pair
#   mask bit 4  early pair with the ordinary or PVR loader body (its body closed to outside entries)
#   mask bit 8  the firmware check body beside one loader (four entries)
#   mask bit 16 a census hit inside the literal pool of a completely bound and closed loader body is data
#   mask bit 32 the loader's alignment halfword may be either canonical fill value (0 or 0xffff), as the pairs' is
#   mask bit 64 with bit 4: the early pair's ordinary/PVR loader is held to the entry-window scan and the census only,
#               as the same loader is beside a non-early pair today (no whole-body closure)
# Environment, for rule_d_question.py only: B2_SAY prints the answer of mask bit 8's question beside one loader;
# B2_NEG_ANY / B2_NEG_COMPACT make a negative answer refuse beside any one loader / beside the compact loader.
import sys, pathlib
repo, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
src = (repo/'src/core/vmu_native_exit.c').read_text()
inc = (repo/'src/core/vmu_native_firmware_exit.inc').read_text()
def rep(text, old, new, count=1):
    assert text.count(old)==count, (old, text.count(old))
    return text.replace(old, new)
src = rep(src, 'struct witness {uint16_t at,word;};',
 'struct witness {uint16_t at,word;};\nstatic unsigned b2_mode;static int b2_reason;static unsigned b2_pvr,b2_early,b2_loader_pvr,b2_loader_kind,b2_discounted;\n'
 'static struct kui_vmu_native_patch_window b2_w[9];static unsigned b2_wn;')
# reasons
g0 = src.index('bool kui_vmu_native_exit_discover_guarded('); g1 = src.index('bool kui_vmu_native_exit_discover(const void *image')
body = src[g0:g1].replace('return false;','return (b2_reason=__LINE__,false);')
src = src[:g0]+body+src[g1:]
# --- generalized closure of a loader body: no encoded outside entry except its start and its thunk
src = rep(src, '/* A second CRT may remain linked beside the active executable loader.',
'''static bool exec_no_external_interiors(const uint8_t *p,size_t bytes,uint32_t load,size_t exec,
    uint32_t span,uint32_t thunk) {
    uint32_t first=physical(load)+(uint32_t)exec,last=first+span;
    for(size_t at=0;at+2u<=bytes;at+=2u) {
        if(at>=exec && at<exec+span) continue;
        uint16_t op=u16(p+at);int32_t displacement=0;bool branch=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {
            displacement=(int32_t)((op&4095u)^2048u)-2048;branch=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            displacement=(int32_t)((op&255u)^128u)-128;branch=true;
        }
        if(branch) {
            uint32_t target=physical(load+(uint32_t)at+4u+(uint32_t)(2*displacement));
            if(target>first && target<last && target!=first+thunk) return false;
        }
        if(!((load+(uint32_t)at)&3u) && at+4u<=bytes) {
            uint32_t value=u32(p+at),target=physical(value);
            if(direct(value) && target>first && target<last && target!=first+thunk) return false;
        }
        uint32_t target;
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            target=((physical(load)+(uint32_t)at+4u)&~3u)+4u*(op&255u);
            if(target>=first && target<last) return false;
        } else if((op&0xf000u)==0x9000u) {
            target=physical(load)+(uint32_t)at+4u+2u*(op&255u);
            if(target>=first && target<last) return false;
        }
    }
    return true;
}
static uint32_t exec_span(const struct exec_shape *s) {
    return s->family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT?0x78u:s->family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR?0xa8u:0x9cu;
}
static uint32_t exec_pool(const struct exec_shape *s) {
    return s->family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT?0x54u:s->family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR?0x7cu:0x74u;
}
/* A second CRT may remain linked beside the active executable loader.''')
# --- early_consumers: the loader's boot load position becomes a parameter
src = rep(src, 'static bool early_consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,\n    size_t exec) {',
               'static bool early_consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,\n    size_t exec,size_t boot_at,size_t pool0,size_t pool1) {')
src = rep(src, '            if(exec==SIZE_MAX || at!=exec+78u) return false;\n            ++boots;',
               '            if(at>=pool0 && at<pool1) {++b2_discounted;continue;}\n            if(exec==SIZE_MAX || at!=boot_at) return false;\n            ++boots;')
# --- consumers(): pool discount
src = rep(src, 'static bool consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,size_t exec,\n    const struct exit_shape *pair_shape,const struct exec_shape *exec_shape,size_t crt) {',
               'static bool consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,size_t exec,\n    const struct exit_shape *pair_shape,const struct exec_shape *exec_shape,size_t crt,size_t pool0,size_t pool1) {')
src = rep(src, '''           !literal(p,bytes,load,at,(op>>8)&15u,&address,&value) || !direct(value)) continue;
        if(physical(value)==UINT32_C(0x0c0000e0)) {
            if(at!=pair+pair_shape->vector_loads[0] && at!=pair+pair_shape->vector_loads[1] &&''',
'''           !literal(p,bytes,load,at,(op>>8)&15u,&address,&value) || !direct(value)) continue;
        if(at>=pool0 && at<pool1 && (physical(value)==UINT32_C(0x0c0000e0) || physical(value)==UINT32_C(0x0c008300))) {++b2_discounted;continue;}
        if(physical(value)==UINT32_C(0x0c0000e0)) {
            if(at!=pair+pair_shape->vector_loads[0] && at!=pair+pair_shape->vector_loads[1] &&''')
# --- firmware_exit_extra: one loader's boot load may stand beside the pair's
inc = rep(inc, 'static int firmware_exit_extra(const uint8_t *p,size_t bytes,uint32_t load,\n    size_t pair,bool early,bool pvr,const struct exit_shape *pair_shape,size_t *entry_out) {',
               'static int firmware_exit_extra(const uint8_t *p,size_t bytes,uint32_t load,\n    size_t pair,bool early,bool pvr,const struct exit_shape *pair_shape,size_t *entry_out,size_t loader_boot) {')
inc = rep(inc, '            if(early || at!=pair+pair_shape->boot) return -1;\n            ++boots;',
               '            if(early || (at!=pair+pair_shape->boot && at!=loader_boot)) return -1;\n            ++boots;')
inc = rep(inc, '    if(vectors!=(early?2u:3u) || boots!=(early?0u:1u)) return -1;',
               '    if(vectors!=(early?2u:3u) || boots!=(early?0u:loader_boot==SIZE_MAX?1u:2u)) return -1;')
# --- early flow
src = rep(src, '''            struct exec_shape shape;
            if(exec_compact(p,bytes,load,at,&shape)) {
                selected=at;
                if(++loaders>1u) return (b2_reason=__LINE__,false);
            }''',
'''            struct exec_shape shape;
            if(exec_compact(p,bytes,load,at,&shape) || ((b2_mode&4u) && bytes-at>=0xa8u &&
               (exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape) ||
                exec_loader(p,bytes,load,at,load+(uint32_t)pair,true,&shape)))) {
                selected=at;early_shape=shape;
                if(++loaders>1u) return (b2_reason=__LINE__,false);
            }''')
src = rep(src, '        unsigned loaders=0u,prologues=0u;\n        size_t selected=SIZE_MAX;',
               '        unsigned loaders=0u,prologues=0u;struct exec_shape early_shape={0};\n        size_t selected=SIZE_MAX;')
src = rep(src, '            firmware_exit_extra(p,bytes,load,pair,true,false,NULL,&firmware_entry);',
               '            firmware_exit_extra(p,bytes,load,pair,true,false,NULL,&firmware_entry,SIZE_MAX);')
src = rep(src, '''        if(firmware<0 || (firmware && !firmware_exit_no_crt(p,bytes)) || prologues!=loaders ||
           (!firmware && !early_consumers(p,bytes,load,pair,selected)) ||
           (loaders && !exec_compact_no_external_interiors(p,bytes,load,selected))) return (b2_reason=__LINE__,false);''',
'''        if(firmware<0) return (b2_reason=9001,false);
        if(firmware && !firmware_exit_no_crt(p,bytes)) return (b2_reason=9002,false);
        if(prologues!=loaders) return (b2_reason=9003,false);
        bool early_compact=loaders && early_shape.family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT;
        if(loaders && (early_compact?!exec_compact_no_external_interiors(p,bytes,load,selected):
           !exec_no_external_interiors(p,bytes,load,selected,exec_span(&early_shape),early_shape.thunk)))
            return (b2_reason=9005,false);
        size_t epool0=SIZE_MAX,epool1=SIZE_MAX;
        if(loaders && (b2_mode&16u)) {epool0=selected+exec_pool(&early_shape);epool1=selected+exec_span(&early_shape);}
        if(!firmware && !early_consumers(p,bytes,load,pair,selected,
           loaders?selected+early_shape.boot:SIZE_MAX,epool0,epool1)) return (b2_reason=9004,false);
        b2_early=1u;b2_loader_kind=loaders?early_shape.family:0u;''')
src = rep(src, '        b2_wn_placeholder','        b2_wn_placeholder',0)
src = rep(src, '''        for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
        if(!kui_vmu_native_patch_no_interiors(image,bytes,load,windows,entries+extra_count)) return (b2_reason=__LINE__,false);
        *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
            .family=firmware==2?KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL:''',
'''        for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
        b2_wn=entries+(unsigned)extra_count;memcpy(b2_w,windows,sizeof(windows[0])*b2_wn);
        if(!kui_vmu_native_patch_no_interiors(image,bytes,load,windows,entries+extra_count)) return (b2_reason=__LINE__,false);
        *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
            .family=firmware==2?KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL:''')
src = rep(src, '            .exec_thunk=loaders?load+(uint32_t)selected+76u:0u,.cleanup=cleanup};',
               '            .exec_thunk=loaders?load+(uint32_t)selected+early_shape.thunk:0u,.cleanup=cleanup};')
# --- non-early flow
src = rep(src, '''            matched=exec_loader(p,bytes,load,at,load+(uint32_t)pair,pvr,&shape);
        else if(pvr && u16(p+at+2u)==UINT16_C(0x4f22) && u16(p+at+4u)==UINT16_C(0x7ff4))''',
'''            matched=exec_loader(p,bytes,load,at,load+(uint32_t)pair,pvr,&shape) ||
                ((b2_mode&2u) && bytes-at>=0xa8u && exec_loader(p,bytes,load,at,load+(uint32_t)pair,!pvr,&shape));
        else if((pvr || (b2_mode&2u)) && u16(p+at+2u)==UINT16_C(0x4f22) && u16(p+at+4u)==UINT16_C(0x7ff4))''')
src = rep(src, '''    uint32_t entries=3u;bool firmware=false;
    if(!count && !loader_prologue) {
        size_t firmware_entry=SIZE_MAX;
        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry);''',
'''    uint32_t entries=3u;bool firmware=false;size_t fourth=SIZE_MAX;
    size_t pool0=SIZE_MAX,pool1=SIZE_MAX;
    if(count==1u && (b2_mode&16u) &&
       exec_no_external_interiors(p,bytes,load,exec,exec_span(&exec_shape),exec_shape.thunk)) {
        pool0=exec+exec_pool(&exec_shape);pool1=exec+exec_span(&exec_shape);
    }
    if(count==1u && (b2_mode&8u)) {
        size_t firmware_entry=SIZE_MAX;
        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry,exec+exec_shape.boot);
        if(capability>0) {
            if(!firmware_exit_no_crt(p,bytes)) return (b2_reason=9021,false);
            fourth=firmware_entry;
        } else if(capability<0 && getenv("B2_NEG_ANY")) return (b2_reason=9022,false); else if(capability<0 && getenv("B2_NEG_COMPACT") && exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT) return (b2_reason=9023,false); if(getenv("B2_SAY")) fprintf(stderr,"%u %d\\n",(unsigned)exec_shape.family,capability);
    }
    if(!count && !loader_prologue) {
        size_t firmware_entry=SIZE_MAX;
        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry,SIZE_MAX);''')
src = rep(src, '''        } else if(!pvr) {
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_ONLY,0u,0u};entries=2u;
        } else return (b2_reason=__LINE__,false);''',
'''        } else if(!pvr || (b2_mode&1u)) {
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_ONLY,0u,0u};entries=2u;
        } else return (b2_reason=__LINE__,false);''')
src = rep(src, '    bool ordinary_consumers=firmware || consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,SIZE_MAX);',
               '    bool ordinary_consumers=firmware || fourth!=SIZE_MAX || consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,SIZE_MAX,pool0,pool1);\n    b2_pvr=pvr;b2_loader_kind=count?exec_shape.family:0u;')
src = rep(src, '    if(exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR) {',
               '    if(exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR && fourth==SIZE_MAX) {')
src = rep(src, '               !consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,crt)) return (b2_reason=__LINE__,false);',
               '               !consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,crt,pool0,pool1)) return (b2_reason=__LINE__,false);')
src = rep(src, '''    if(entries==4u) windows[3]=(struct kui_vmu_native_patch_window){load+(uint32_t)crt,12u};
    for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
    if(!kui_vmu_native_patch_no_interiors(image,bytes,load,windows,entries+extra_count)) return (b2_reason=__LINE__,false);''',
'''    if(fourth!=SIZE_MAX) {entries=4u;crt=fourth;exec_shape.family=100u+exec_shape.family;}
    if(entries==4u) windows[3]=(struct kui_vmu_native_patch_window){load+(uint32_t)crt,12u};
    for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
    b2_wn=entries+(unsigned)extra_count;memcpy(b2_w,windows,sizeof(windows[0])*b2_wn);
    if(!kui_vmu_native_patch_no_interiors(image,bytes,load,windows,entries+extra_count)) return (b2_reason=__LINE__,false);''')
src = rep(src, '''        {100,0x6df6},{102,0x000b},{104,0x6ef6},{110,0xafc7},{112,0xe601},{114,0x0000}''',
               '''        {100,0x6df6},{102,0x000b},{104,0x6ef6},{110,0xafc7},{112,0xe601}''')
src = rep(src, '''        {116,0xafc4},{118,0xe601},{122,0x0000}''', '''        {116,0xafc4},{118,0xe601}''')
src = rep(src, '''    if(bytes-at<(pvr?0xa8u:0x9cu) || !WORDS(p,at,w) ||
       (pvr?!WORDS(p,at,pvr_tail):!WORDS(p,at,tail))) return false;''',
'''    if(bytes-at<(pvr?0xa8u:0x9cu) || !WORDS(p,at,w) ||
       (pvr?!WORDS(p,at,pvr_tail):!WORDS(p,at,tail))) return false;
    {uint16_t fill=u16(p+at+(pvr?122u:114u));if(fill && !((b2_mode&32u) && fill==UINT16_C(0xffff))) return false;}''')
src = rep(src, '''        if(loaders && (early_compact?!exec_compact_no_external_interiors(p,bytes,load,selected):
           !exec_no_external_interiors(p,bytes,load,selected,exec_span(&early_shape),early_shape.thunk)))''',
'''        if(loaders && (early_compact?!exec_compact_no_external_interiors(p,bytes,load,selected):
           (!(b2_mode&64u) && !exec_no_external_interiors(p,bytes,load,selected,exec_span(&early_shape),early_shape.thunk))))''')
# The two headers are for the variants of mask bit 8 (each on one generated line); #line keeps the step codes
# (__LINE__ of the generated file) the recorded ones.
(out/'vmu_native_exit.c').write_text('#include <stdlib.h>\n#include <stdio.h>\n#line 1\n' + src)
(out/'vmu_native_firmware_exit.inc').write_text(inc)
print('written')
