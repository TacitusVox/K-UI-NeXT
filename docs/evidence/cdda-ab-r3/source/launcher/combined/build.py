# SPDX-License-Identifier: GPL-3.0-only
"""Build the production route fixture from a GUI checkout, retaining real SDK checks.
Usage in the matching GUI checkout: python3 -B build.py A|B OUTPUT_DIRECTORY
Host recipe and SDK fixture adapter from the private CD music launch checks.
"""
import os,sys
from pathlib import Path
kit,out=sys.argv[1:]
wraps=["-Wl,--wrap="+name for name in ("malloc","calloc","free")] if os.getenv("CHECK_PRESSURE") else []
import argparse,json,zlib,sys,shlex,subprocess as sp,hashlib,concurrent.futures as cf,tempfile
from pathlib import Path as P
sys.path.insert(0,str(P('tests').resolve()))
import test_games_native_cdda_route as rt
import test_games_library_images as im
from test_loader_probe_images import partition_image
assert __debug__
def sha(data):return hashlib.sha256(data).hexdigest()
def build(work,kit,cache,adapt=None):
    plan=sp.check_output(['make','-Bn','-f','Makefile.dc','build/kui-runtime.elf','KUI_SCI2_RIPPER=1','KUI_AVC_PREVIEWS=1','KUI_SMASH_LAUNCH_TIMING=1','GUI_HYDRO_US='+('1' if kit=='K' else '0')],text=True)
    native={}
    for line in plan.splitlines():
        if not line.startswith('kos-cc ') or ' -c ' not in line:continue
        parts=shlex.split(line)
        target=parts[parts.index('-c')+1]
        native[target]=[f for f in parts if f.startswith(('-DKUI_NATIVE_','-DKUI_GUI_LONG_MAP','-DKUI_RETAIL_EXTENDED_MAP'))]
    key='src/apps/games_retail.c'
    assert '-DKUI_NATIVE_EARLY_P2_FORM3_ALLOWED=1' in native[key]
    assert ('-DKUI_NATIVE_HYDRO_US=1' in native[key])==(kit=='K')
    # Recover the actual host fixture recipe, using test-only wraps and dependencies.
    recipe=[]
    actual=rt.run
    def capture(args,env=None):
        if args[0]=='make':return actual(args,env)
        recipe.extend(map(str,args))
    rt.run=capture
    binary=rt.build(work,direct=False)
    rt.run=actual
    # Update this fixture's SDK wrapper only to match the production GUI's
    # selected heap signature, preserving the real call before the authored answer.
    original='tests/test_games_native_cdda_route.c'
    fixture=P(original).read_text()
    assert fixture.count('resolution_cache_build_prefixed')==3
    fixture=fixture.replace('resolution_cache_build_prefixed','resolution_cache_build_heap')
    fixture=fixture.replace('struct kui_vmu_native_resolution *,const struct kui_sha256_prefix *);',
        'struct kui_vmu_native_resolution *,const struct kui_sha256_prefix *,uint32_t,bool *,uint32_t *,bool);')
    fixture=fixture.replace('const struct kui_sha256_prefix *marks) {',
        'const struct kui_sha256_prefix *marks,uint32_t rules,bool *proof,uint32_t *layout,bool heap) {')
    fixture=fixture.replace('wire_bytes,out,marks));','wire_bytes,out,marks,rules,proof,layout,heap));')
    test=cache/'test-cdda.c'
    test.write_text(fixture if adapt is None else adapt(fixture))
    recipe=[str(test) if s==original else s.replace('resolution_cache_build_prefixed','resolution_cache_build_heap') for s in recipe]
    srcs=[s for s in recipe if s.endswith('.c')]
    if 'src/core/native_scan_index.c' not in srcs:srcs.append('src/core/native_scan_index.c')
    opts=[s for s in recipe[1:] if s not in srcs and s not in ('-o',str(binary),'-O1','-g') and not s.startswith('-Wl,') and s!='-DKUI_NATIVE_DIRECT_START=1']
    opts+=['-O0','-g0','-DKUI_RETAIL_EXTENDED_MAP=1']
    def obj(f):
        flags=opts+native.get(f,[])
        pp=sp.check_output(['cc',*flags,'-E',f])
        path=cache/(sha((' '.join(flags)).encode()+b'\0'+pp)+'.o')
        if not path.exists():
            tmp=path.with_suffix('.part')
            sp.run(['cc',*flags,'-c',f,'-o',tmp],check=True)
            tmp.replace(path)
        return path
    with cf.ThreadPoolExecutor(max_workers=2) as pool:
        files=list(pool.map(obj,srcs))
    sp.run(['cc','-fno-pie','-no-pie','-fsanitize=address,undefined',*files,*[s for s in recipe if s.startswith('-Wl,')],*wraps,'-o',binary],check=True)
    return binary,native

from games_fixture import DATA,SESSION,raw_sector
def adapt(fixture):
    # Use the complete original file and real SDK check for every original run.
    # Only synthetic CART and SSR controls use the upstream authored SDK answer.
    # The stock synthetic route asserts that every disc lacks a real SDK
    # family. Keep the real routine's result for original near misses.
    wrapper=P('tests/games_retail.c').read_text()
    k='assert(!result && test.active);++test.family_calls;'
    assert wrapper.count(k)==1
    fixture=fixture.replace('#include "games_retail.c"',wrapper.replace(k,'assert(test.active);++test.family_calls;'))
    check='assert(marks && marks->source==source && marks->bytes==bytes);'
    assert fixture.count(check)==1
    return fixture.replace(check,'''if(!strcmp(answer,"original")) {
        ++builds;
        return __real_kui_vmu_native_resolution_cache_build_heap(source,bytes,address,wire,wire_bytes,out,marks,rules,proof,layout,heap);
    }
    '''+check)
cache=Path(out).resolve()
cache.mkdir(parents=True,exist_ok=True)
def switch(fixture):
    fixture=adapt(fixture)
    fixture=fixture.replace('static const char *const selected =','static const char *selected =')
    fixture=fixture.replace('if(!large)return malloc(bytes);','printf("BOOT-ALLOC %zu\\n",bytes);if(!large)return malloc(bytes);')
    if os.getenv('CHECK_PRESSURE'):
        hook=Path(__file__).with_name('pressure.inc').read_text()
        marker='static void cdda_check(uint32_t reader,const char *out) {'
        assert fixture.count(marker)==1
        fixture=fixture.replace(marker,hook+'\n'+marker)
        old='const bool prepared=kui_games_retail_prepare_launch(selected,reader,&patches,&staged,log_line,cancel);'
        assert fixture.count(old)==1
        fixture=fixture.replace(old,r"""struct kui_vmu_game_selection selection={0};
    struct kui_native_session_request session={.count=1};
    assert(snprintf(session.paths[0],sizeof(session.paths[0]),"%s",selected)>0);
    limit_bytes=getenv("HEAP_BUDGET")?strtoul(getenv("HEAP_BUDGET"),NULL,10):SIZE_MAX;
    tracking=true;
    const bool prepared=kui_games_retail_prepare_launch_session_card(selected,reader,&patches,&selection,&session,&staged,log_line,cancel);
    tracking=false;
    printf("HOST-HEAP peak=%zu remaining=%zu short_at=%zu requested=%zu denied=%zu\n",peak_bytes,live_bytes,first_short,first_request,refused_bytes);""")
        fixture=fixture.replace('    kui_runtime_free(&staged);\n    cdda_export_reports(out);',
            '    kui_runtime_free(&staged);assert(live_bytes==0u);\n    cdda_export_reports(out);')
    # Observe logical-sector reads in the optional cooked-data fixture.
    marker='for(FSIZE_t sector=before/2352u;sector<=(before+*got-1u)/2352u;sector++) {'
    assert fixture.count(marker)==1
    fixture=fixture.replace(marker,"""const unsigned stride=getenv("COOKED")?2048u:2352u;
        for(FSIZE_t sector=before/stride;sector<=(before+*got-1u)/stride;sector++) {""")
    marker='FRESULT result = __real_f_read(file, buffer, bytes, got);'
    assert fixture.count(marker)==1
    fixture=fixture.replace(marker,marker+"""
    if(test.active && file==test.track && test.hash_phase==2u && cdda_reader_case() &&
       getenv("CANCEL_ON_EXEC") && before>=21u*2048u) test.cancelled=true;""")
    # Setup extra selected games on a single volume. Reuse the fixture's unmodified data-track writer.
    install=fixture[fixture.index('    size_t bytes;uint8_t *data=host_file(directory,"disc.gdi",&bytes);'):fixture.index('    assert(kui_vmu_emulation_settings_save(virtual_vmu,log_line));')]
    install=install.replace('write_file("0:/Games/Reader Test/disc.gdi",data,bytes);','write_file(disc_path,data,bytes);')
    install=install.replace('"0:/Games/Reader Test/%s",entry.name','"%s/%s",folder,entry.name')
    assert '0:/Games/Reader Test/' not in install
    marker='    if(!strcmp(argv[3],"seed")) {'
    assert fixture.count(marker)==1
    return fixture.replace(marker,'''    static char disc_path[512],folder[512];
    const char *directory=argv[2],*name=strrchr(directory,'/');
    assert(name && strlen(name+1)<80 && !strstr(name,".."));
    assert(snprintf(folder,sizeof(folder),"0:/Games/%s",name+1)>0);
    assert(snprintf(disc_path,sizeof(disc_path),"%s/disc.gdi",folder)>0);
    if(!getenv("HEAP_BUDGET"))selected=disc_path+2;
    if(!strcmp(argv[3],"install") || !strcmp(argv[3],"verify")) {
        const int verify=!strcmp(argv[3],"verify");
        kui_media_set(&media);assert(kui_mount(&fs,log_line));
        for(int i=5;i<argc;i++) {
            char *sep=strchr(argv[i],'=');assert(sep && (!strncmp(argv[i],"0:/KUI/",7) || (!strncmp(argv[i],"0:/Games/",9) && strstr(argv[i],"/track03.bin="))));
            *sep=0;
            if(!sep[1]) {
                assert(!verify && f_unlink(argv[i])==FR_OK);continue;
            }
            size_t bytes;uint8_t *data=cdda_host_read(sep+1,&bytes);
            if(verify){
                FIL f;UINT n=0;
                uint8_t *copy=malloc(bytes);
                assert(copy && f_open(&f,argv[i],FA_READ)==FR_OK && f_size(&f)==bytes &&
                    f_read(&f,copy,bytes,&n)==FR_OK && n==bytes && f_close(&f)==FR_OK && !memcmp(data,copy,bytes));
                free(copy);
            }else write_file(argv[i],data,bytes);
            free(data);
        }
        assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    } else if(!strcmp(argv[3],"aux")) {
        kui_media_set(&media);assert(kui_mount(&fs,log_line));
        if(!strcmp(argv[5],"vmu-on"))assert(kui_vmu_emulation_settings_save(true,log_line));
        else if(!strcmp(argv[5],"vmu-off"))assert(kui_vmu_emulation_settings_save(false,log_line));
        else if(!strcmp(argv[5],"folders")) {
            const char *dirs[]={"0:/KUI/VMU","0:/KUI/SURVEY","0:/KUI/USER","0:/KUI/system"};
            for(unsigned i=0;i<4;i++){FRESULT result=f_mkdir(dirs[i]);assert(result==FR_OK || result==FR_EXIST);}
        } else assert(false);
        assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    } else if(!strcmp(argv[3],"add")) {
        kui_media_set(&media);assert(kui_mount(&fs,log_line));
        assert(f_mkdir(folder)==FR_OK);
'''+install+'''
        assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    } else if(!strcmp(argv[3],"seed")) {''')
binary,native=build(cache,kit,cache,switch)
print(kit,binary)
