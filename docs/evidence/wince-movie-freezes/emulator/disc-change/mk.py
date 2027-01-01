# mk.py : the stage's search and the controller's change over a real disc's file list, program and raw sectors (host).
import re
s=open('/home/user/work/tests/test_ce_program_change.c').read().replace('"../src/','"/home/user/work/src/')
i=s.index('int main(int argc,char **argv) {');j=s.index('#else\n#include "/home/user/work/src/loader/armada_ce_stream_transport.c"')
k=s.index('int main(int argc,char **argv) {',j)
stage='''#include <unistd.h>
#include <fcntl.h>
/* real OUT track3.iso start end track6.iso start end : raw sectors made from the cooked tracks as they are asked for */
static int fd[2];static uint32_t from[2],to[2],card_at[2];
static int real_block(uint32_t lba,uint8_t out[512]) {
    for(unsigned k=0;k<2u;k++) {
        uint64_t size=(uint64_t)(to[k]-from[k])*2352u;
        if(lba<card_at[k] || (uint64_t)(lba-card_at[k])*512u>=size) continue;
        uint64_t at=(uint64_t)(lba-card_at[k])*512u;
        for(unsigned n=0;n<512u;) {
            uint32_t s=(uint32_t)((at+n)/2352u),p=(uint32_t)((at+n)%2352u);static uint8_t raw[2352];static uint32_t have=~0u;static unsigned which=9u;
            if(have!=s || which!=k) {
                memset(raw,0,sizeof(raw));memset(raw+1,255,10);raw[15]=1u;
                uint32_t a=from[k]+s+150u;raw[12]=(uint8_t)(a/4500u/10u<<4|a/4500u%10u);raw[13]=(uint8_t)(a/75u%60u/10u<<4|a/75u%60u%10u);raw[14]=(uint8_t)(a%75u/10u<<4|a%75u%10u);
                if(s<to[k]-from[k]) assert(pread(fd[k],raw+16,2048u,(off_t)s*2048)>=0);
                have=s;which=k;
            }
            unsigned take=2352u-p<512u-n?2352u-p:512u-n;memcpy(out+n,raw+p,take);n+=take;
        }
        return 0;
    }
    return -1;
}
static int real_read(void *c,uint32_t lba,uint8_t out[512]) {(void)c;return real_block(lba,out);}
int main(int argc,char **argv) {
    assert(argc==8);
    memset(&manifest,0,sizeof(manifest));
    manifest.partition_start=10u;manifest.storage_transport=KUI_STORAGE_SCI;manifest.reader=KUI_RETAIL_READER_ASYNC;
    manifest.track_count=2u;manifest.session_lba=45000u;strcpy(manifest.title,"Real");strcpy(manifest.bootfile,"0WINCEOS.BIN");
    uint32_t at=5000u;
    for(unsigned k=0;k<2u;k++) {
        fd[k]=open(argv[2+3*k],O_RDONLY);assert(fd[k]>=0);from[k]=(uint32_t)atoi(argv[3+3*k]);to[k]=(uint32_t)atoi(argv[4+3*k]);
        uint32_t blocks=(uint32_t)(((uint64_t)(to[k]-from[k])*2352u+511u)/512u);card_at[k]=at;
        manifest.slots[k].track=(struct kui_retail_track){.start_lba=from[k],.end_lba=to[k],.first_extent=(uint16_t)(2u+k),.extent_count=1u,.control=4u};
        manifest.slots[2u+k].extent=(struct kui_retail_extent){0u,at,blocks};at+=blocks+333u;
    }
    manifest.extent_count=2u;manifest.card_sectors=manifest.partition_end=at;manifest.boot_lba=from[1];manifest.boot_bytes=2048u;
    enum kui_game_result r=kui_retail_image_init(&image,&manifest,real_read,NULL);
    if(r!=KUI_GAME_OK) {printf("image %d\\n",(int)r);return 1;}
    program_stage_prepare();const struct kui_ce_program_seed *s=(const void *)gap;
    printf("places %u, found %u, files %u, KiB %u: %s\\n",s->count,s->found,s->files,s->kib,shown[1]);
    FILE *f=fopen(argv[1],"wb");assert(f);assert(fwrite(gap,64u,1u,f)==1u);
    for(unsigned i=0;i<s->count;i++) {
        uint8_t b[512];assert(!real_block(s->place[i].card_lba,b));assert(fwrite(b,512u,1u,f)==1u);
        unsigned k=s->place[i].card_lba>=card_at[1];
        printf("  change %u at card block %u byte %u: track %u, its block %u\\n",s->place[i].change,s->place[i].card_lba,s->place[i].at,k?6u:3u,s->place[i].card_lba-card_at[k]);
    }
    fclose(f);return 0;
}
'''
s2=s[:i]+stage+s[j:k]+'''int main(int argc,char **argv) {
    assert(argc==3);uint8_t block[3][512];memset(block,0,sizeof(block));
    FILE *f=fopen(argv[1],"rb");assert(f && fread(&seed,64u,1u,f)==1u && fread(block,512u,3u,f)>=seed.count && !fclose(f));
    attach();f=fopen(argv[2],"wb");assert(f);
    for(unsigned i=0;i<seed.count;i++) {
        memcpy(area,block[i],512u);answer=KUI_SCI_STREAM_OK;
        struct kui_armada_ce_stream_data_take q=visit(seed.place[i].card_lba);assert(q.copied && q.result==KUI_SCI_STREAM_OK);
        assert(fwrite(q.block,512u,1u,f)==1u);
    }
    uint32_t c[5];kui_armada_ce_stream_transport_program(c);printf("controller: known %u changed %u refused %u\\n",c[0],c[1],c[2]);
    return fclose(f);
}
#endif
'''
# the card read of the stage's proof goes to the same blocks
a='    memcpy(out,disk+(size_t)lba*512u,512u);return KUI_LOADER_SD_OK;\n'
assert s2.count(a)==1
s2=s2.replace(a,'    return real_block(lba,out)?KUI_LOADER_SD_TIMEOUT:KUI_LOADER_SD_OK;\n').replace('assert(s==&card && owned && n==1u && lba<BLOCKS);','assert(s==&card && owned && n==1u);')
s2=s2.replace('static uint32_t gap[16];','static uint32_t gap[16];\nstatic int real_block(uint32_t lba,uint8_t out[512]);',1)
open('/tmp/real/real.c','w').write(s2)
