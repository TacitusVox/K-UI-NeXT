/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI launch-preparation speed-up, check 1 (docs/kui-launch-prep-speed-spec.md 9.1): the S3 spec's s23_route.c
 * (docs/evidence/cdda-s3-zero-tail-store-spec/), changed: VMU=1 runs the Virtual VMU On form (allow_persistent_cache
 * true, the rule switches off, as the diagnosis's kprep_count.c); every K-UI log line of each launch is kept as a
 * digest beside the "Native reader:" lines; the record bytes on the card are digested by name after both launches;
 * with the shadow build the shadow's failure count is printed per program; SCAN_MUTATION selects a mutation.
 * K-UI's launch check (src/apps/games_native_cache.inc through the fixture make_fixture.py makes), twice per program
 * on one card: a first launch on an empty card, the record it leaves published as K-UI publishes it, then a repeat
 * launch. Never program bytes.
 * With the index on, scan_entries is the index size at each launch (0: not built). With KUI_NATIVE_GMCACHE_LIST
 * defined (0 or 1, the K2 tree), the card's opens, record bytes read and f_stat calls; with K2 on, the names skipped.
 * usage: [VMU=1] [SCAN_MUTATION=n] kspeed_route MODULE.kui < "ID<TAB>PATH" lines */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
/* The host's folder type apart from the fixture's FatFs DIR (K2 tree). */
#define DIR HOST_DIR
#include <dirent.h>
#undef DIR
#include "test_games_native_cache.c"
#include "kui/native_scan_index.h"
#if defined(KUI_NATIVE_SCAN_INDEX_TEST)
__attribute__((constructor)) static void scan_mutation(void) {
    if(getenv("SCAN_MUTATION")) kui_native_scan_test_mutation=atoi(getenv("SCAN_MUTATION"));
}
#endif
static bool vmu_route;
#if KUI_NATIVE_SCAN_INDEX
/* The index's entries at each detach (linked with --wrap=kui_native_scan_index_detach). */
static uint32_t scan_entries;
uint32_t __real_kui_native_scan_index_detach(void);
uint32_t __wrap_kui_native_scan_index_detach(void) {return scan_entries=__real_kui_native_scan_index_detach();}
#endif
#include <sys/stat.h>
static const char *result_name(enum native_cache_result r) {
    static const char *names[]={"SKIPPED","READY","CANCELLED","POOL_OVERLAP","READER_TOO_OLD","POOL_SMALL",
        "UNSUPPORTED","UNCHECKED","POOL_STAGE"};
    return (unsigned)r<sizeof(names)/sizeof(names[0])?names[r]:"?";
}
static void hex(const uint8_t *p,size_t n,char *out) {for(size_t i=0;i<n;i++)sprintf(out+2*i,"%02x",p[i]);}
static char preload_names[8][80];static unsigned preloads;
static void launch(const uint8_t *boot,size_t length,const char *tag,bool publish) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=length;io.authored_resolution=false;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Route",vmu_route,logger,cancelled,&proof,&standalone,&pending);
    printf(",\"%s\":{\"result\":\"%s\"",tag,result_name(r));
    if(r==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;char h[65];uint8_t d[32];
        if(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin)) {
            digest(wire,1024u,d);hex(d,32,h);printf(",\"record\":\"%s\",\"named\":%u",h,(unsigned)get32(wire+24u));
        }
    }
    struct kui_sha256 names;kui_sha256_init(&names);
    bool asked_preload=false;
    for(unsigned i=0;i<io.gmcache_stats && i<16u;i++) {
        kui_sha256_update(&names,io.gmcache[i],strlen(io.gmcache[i])+1u);
        for(unsigned k=0;k<preloads;k++) if(strstr(io.gmcache[i],preload_names[k])) asked_preload=true;
    }
    uint8_t nd[32];kui_sha256_digest(&names,nd);char nh[65];hex(nd,32,nh);
    printf(",\"hit\":%s,\"builds\":%u,\"sha_bytes\":%zu,\"asked\":%u,\"asked_digest\":\"%.16s\",\"asked_preload\":%s",
        strstr(log_text,"reused proof")?"true":"false",io.builds,io.source_sha_bytes,io.gmcache_stats,nh,
        asked_preload?"true":"false");
#if defined(KUI_NATIVE_GMCACHE_LIST)
    /* K2's comparison: the card's opens and record bytes read, and its
     * f_stat calls (fewer with the listing by the names it skipped). */
    printf(",\"card_opens\":%u,\"card_read_bytes\":%zu,\"card_stats\":%u",io.opens,io.gmcache_read_bytes,io.stats);
#if KUI_NATIVE_GMCACHE_LIST
    printf(",\"gmcache_skipped\":%u",io.gmcache_skipped);
#endif
#endif
    if(pending) {char k[65];hex(pending->key,32,k);printf(",\"stored_key\":\"%.16s\"",k);}
    {uint8_t ld[32];char lh[65];digest((const uint8_t *)log_text,strlen(log_text),ld);hex(ld,32,lh);
     printf(",\"log_digest\":\"%.16s\"",lh);}
#if KUI_NATIVE_SCAN_INDEX
    printf(",\"scan_entries\":%u",(unsigned)scan_entries);scan_entries=0;
#endif
    printf(",\"lines\":[");bool first=true;
    for(char *line=strtok(log_text,"\n");line;line=strtok(NULL,"\n"))
        if(!strncmp(line,"Native reader:",14)) {printf("%s\"%s\"",first?"":",",line);first=false;}
    printf("]}");
    if(pending) {if(publish)native_repeat_publish(pending,logger,cancelled);free(pending);}
}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t m[1u<<20];size_t n=fread(m,1,sizeof(m),f);fclose(f);
    const uint32_t published=kui_native_exit_rules_published(m+64,n-64u);
    uint32_t lease=0u;unsigned caps=0u;
    for(size_t at=64u;at+32u<=n;at+=4u)
        if(get32(m+at)==KUI_NATIVE_DUAL_MAGIC0 && get32(m+at+4u)==KUI_NATIVE_DUAL_MAGIC1) {lease=get32(m+at+24u);++caps;}
    if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) return 3;
    vmu_route=getenv("VMU") && !strcmp(getenv("VMU"),"1");
    if(!vmu_route) {
    test_kui_exit_rule_bits=0x3ffu;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    }
    char line[1200];
    while(fgets(line,sizeof(line),stdin)) {
        line[strcspn(line,"\n")]=0;char *tab=strchr(line,'\t');if(!tab)return 2;*tab=0;
        const char *id=line,*path=tab+1;
        FILE *p=fopen(path,"rb");if(!p)return 2;
        fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);
        uint8_t *boot=malloc((size_t)length);
        if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length) return 2;
        fclose(p);
        allocator_clear();rule_module(boot,(size_t)length,true,published);
        preloads=0;
        if(getenv("PRELOAD")) {
            char dir[1200];snprintf(dir,sizeof(dir),"%s/%s",getenv("PRELOAD"),id);
            HOST_DIR *d=opendir(dir);
            if(d) {
                (void)node_add("0:/KUI",true);(void)node_add("0:/KUI/GMCACHE",true);
                for(struct dirent *e;(e=readdir(d))!=NULL;) {
                    if(e->d_name[0]=='.' || preloads>=8u) continue;
                    char from[1400],to[128];snprintf(from,sizeof(from),"%s/%s",dir,e->d_name);
                    snprintf(to,sizeof(to),"0:/KUI/GMCACHE/%s",e->d_name);
                    FILE *g=fopen(from,"rb");if(!g)return 2;
                    unsigned k=node_add(to,false);disk[k].size=fread(disk[k].data,1,sizeof(disk[k].data),g);fclose(g);
                    snprintf(preload_names[preloads++],80,"%s",e->d_name);
                }
                closedir(d);
            }
        }
        printf("{\"id\":\"%s\",\"bytes\":%ld,\"preloaded\":%u",id,length,preloads);
        launch(boot,(size_t)length,"first",true);
        launch(boot,(size_t)length,"repeat",false);
        unsigned files=0;
        for(unsigned i=0;i<20u;i++) if(disk[i].exists && !disk[i].directory && !strncmp(disk[i].path,"0:/KUI/GMCACHE/",15u)) {
            ++files;
            {uint8_t fd[32];char fh[65];digest(disk[i].data,disk[i].size,fd);hex(fd,32,fh);
             printf(",\"file_%u\":\"%s %zu %.16s\"",files,disk[i].path+15,(size_t)disk[i].size,fh);}
            if(getenv("DUMP")) {
                char dir[1200],to[1400];snprintf(dir,sizeof(dir),"%s/%s",getenv("DUMP"),id);mkdir(dir,0755);
                snprintf(to,sizeof(to),"%s/%s",dir,disk[i].path+15);
                FILE *o=fopen(to,"wb");fwrite(disk[i].data,1,disk[i].size,o);fclose(o);
            }
        }
        printf(",\"card_files\":%u",files);
#if KUI_NATIVE_SCAN_INDEX_SHADOW
        printf(",\"shadow_failures\":%lu",kui_native_scan_shadow_failures());
#endif
        printf("}\n");
        fflush(stdout);
        free(boot);
    }
    return 0;
}
