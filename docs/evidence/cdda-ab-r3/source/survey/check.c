// SPDX-License-Identifier: GPL-3.0-only
// Host experiment. Reuse the repository's SD model and production cold stage.
#define main baseline_suite_main
#include "test_toy_survey_stage.c"
#undef main

static struct { struct kui_toy_report_wire toy_report; } config;
static struct { unsigned armed,error,pending,submitted,completed; } state={1,0x4f,0,1,1};
static uint8_t issued_chain[1536];
static bool truncate_write;
enum kui_loader_sd_result kui_loader_sd_read(struct kui_loader_sd *sd,uint32_t lba,uint32_t count,void *out) {
    assert(sd==&card.device.sd);
    enum kui_loader_sd_result r=kui_retail_storage_read_run(&card,lba,count,out);
    assert(kui_retail_storage_stop(&card)==KUI_LOADER_SD_OK);
    return r;
}
static enum kui_loader_sd_result injected_write(struct kui_loader_sd *sd,uint32_t lba,uint32_t count,const uint8_t *data) {
    if(truncate_write && io.writes==2) io.write_result=KUI_LOADER_SD_TIMEOUT;
    return kui_sci_sd_write(sd,lba,count,data);
}
#define kui_sci_sd_write injected_write
#include "toy_suite_report_write.inc"
#undef kui_sci_sd_write

#define SIZE ((1u+3u*100u)*512u)
static uint8_t original[SIZE],actual[SIZE],expected[SIZE];
static struct kui_toy_survey_file header;
struct trial {const char *id,*product,*region,*name; uint32_t bytes,crc,reports;};
static const struct trial trials[]={
    {"1523735084fd","T2204M","J","Marionette",1650382,0x0c19faea,2},
    {"1523735084fd","T40208N","U","MagForce",535880,0xff1143d5,0},
    {"1ad3ccc4bb61","T15104N","U","Expendable",4936230,0x593bb9e7,1},
    {"1ad3ccc4bb61","T15101D-50","E","Millennium",4936198,0xbe13080c,2},
    {"65376f42d237","9D-0800-50","E","Rush beta",1131300,0x4567201c,0},
    {"65376f42d237","MK-5109505","E","UEFA",1670980,0x8f9e3f5f,2}
};
static void write_survey(const uint8_t *input,bool fragmented) {
    FATFS fs; FIL f,spacer; UINT n;
    uint8_t fill[4096]; memset(fill,0xa5,sizeof fill);
    assert(f_mount(&fs,"0:",1)==FR_OK);
    assert(f_open(&f,PATH,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK);
    if(fragmented) assert(f_open(&spacer,"0:/space.bin",FA_WRITE|FA_CREATE_ALWAYS)==FR_OK);
    for(unsigned pos=0;pos<SIZE;pos+=4096) {
        unsigned len=SIZE-pos<4096?SIZE-pos:4096;
        assert(f_write(&f,input+pos,len,&n)==FR_OK && n==len);
        if(fragmented) {
            assert(f_sync(&f)==FR_OK && f_write(&spacer,fill,sizeof fill,&n)==FR_OK && n==sizeof fill && f_sync(&spacer)==FR_OK);
        }
    }
    if(fragmented) assert(f_close(&spacer)==FR_OK);
    assert(f_close(&f)==FR_OK && f_mount(NULL,"0:",0)==FR_OK);
}
static void read_back(void) {
    FATFS fs; FIL f; UINT n;
    assert(f_mount(&fs,"0:",1)==FR_OK && f_open(&f,PATH,FA_READ)==FR_OK);
    assert(f_size(&f)==SIZE && f_read(&f,actual,SIZE,&n)==FR_OK && n==SIZE);
    assert(f_close(&f)==FR_OK && f_mount(NULL,"0:",0)==FR_OK);
    assert(!memcmp(actual,expected,SIZE));
}
static void prepare(void) {
    memset(&io,0,sizeof io); plain();
    memcpy(before,disk,(size_t)BLOCKS*512u);
}
static void run(unsigned index) {
    const struct trial *t=&trials[index];
    reader_tag=t->id;
    prepare();
    snprintf(manifest.title,sizeof manifest.title,"%s",t->name);
    snprintf(manifest.product,sizeof manifest.product,"%s",t->product);
    snprintf(manifest.region,sizeof manifest.region,"%s",t->region);
    manifest.boot_bytes=exec_bytes=t->bytes;
    manifest.boot_crc32=boot_crc=t->crc;
    scan();
    assert(lines==1 && io.writes==1 && io.identities==1 && changed()==1);
    assert(toy_survey_claim.slot==index && toy_survey_claim.used==index);
    uint8_t *record=disk+512ul*io.written[0];
    assert(launch_record(&header,index,record));
    uint8_t *dst=expected+512ul*(1+3*index);
    memcpy(dst,record,512);
    struct kui_toy_report_wire *seed=&config.toy_report;
    toy_suite_report_prepare(seed);
    assert(seed->test==66 && !memcmp(seed,&toy_survey_seed,sizeof *seed));
    assert(kui_retail_crc32(0,seed,KUI_TOY_REPORT_CRC_OFFSET)==seed->crc32);
    for(unsigned i=0;i<2;i++) {
        uint8_t *sector=disk+512ul*seed->lba[i];
        assert(!memcmp(sector,dst+512*(1+i),512));
        assert(kui_retail_crc32(0,sector,512)==seed->placeholder_crc[i]);
    }
    if(t->reports) {
        static const char tail[]="\nEND REPORT\n";
        memset(issued_chain,' ',1024);
        int n=snprintf((char *)issued_chain,512,"K-UI TOY COMMANDER REPORT\nTEST SYNTHETIC %s\n",t->product);
        issued_chain[n]=' ';
        memcpy(issued_chain+1024-(sizeof tail-1),tail,sizeof tail-1);
        truncate_write=t->reports==1;
        assert(kui_retail_storage_acquire(&card)==KUI_LOADER_SD_OK);
        int result=toy_suite_report_write(&card.device.sd);
        kui_retail_storage_release(&card);
        assert(result==(truncate_write?-1:0) && io.writes==3 && io.syncs==!truncate_write);
        memcpy(dst+512,issued_chain,512*t->reports);
    }
    if(t->reports==2) {
        // Completed reports cannot be written twice using the same seed.
        assert(kui_retail_storage_acquire(&card)==KUI_LOADER_SD_OK);
        assert(toy_suite_report_write(&card.device.sd)==-1 && io.writes==3);
        kui_retail_storage_release(&card);
    }
    assert(changed()==1+t->reports);
    read_back();
}
static void scenario(unsigned kind) {
    bool exfat=kind&1,partitioned=kind&2,fragmented=kind&4;
    card_make(exfat,partitioned,false);
    prepare(); off("SURVEY OFF / NO KUI/SURVEY/STREAM.TXT",0); assert(!changed());
    memcpy(expected,original,SIZE);
    write_survey(expected,fragmented);
    for(unsigned i=0;i<6;i++) {
        run(i);
        assert(fragmented ? toy_survey_layout.run_count>1 : toy_survey_layout.run_count==1);
    }
    // A spurious game extent pointing at either report sector, or the
    // launch sector, must leave the slot untouched.
    for(unsigned part=0;part<3;part++) {
        uint32_t lba=kui_wce_probe_lba(&toy_survey_layout,19+part);
        assert(lba);
        char message[80];
        snprintf(message,sizeof message,"SURVEY OFF / FILE PLACE %08X",lba);
        prepare();
        manifest.slots[manifest.track_count].extent.card_lba=lba;
        manifest.slots[manifest.track_count].extent.blocks=1;
        off(message,0);
        assert(!changed());
    }
    char name[32]; snprintf(name,sizeof name,"result-%u.txt",kind);
    FILE *f=fopen(name,"wb"); assert(f && fwrite(actual,1,SIZE,f)==SIZE && !fclose(f));
    // Fill all remaining launch sectors with synthetic records, no reports.
    struct kui_toy_survey_launch filler={
        .build="host",.title="filler",.product="test",.bootfile="example",.region="E"
    };
    for(unsigned i=6;i<100;i++)
        kui_toy_survey_launch_sector(&header,i,&filler,expected+512*(1+3*i));
    write_survey(expected,false);
    prepare(); off("SURVEY OFF / FILE FULL - COPY A BLANK ONE",0); assert(!changed());
    memcpy(expected,original,SIZE);
    expected[0]='!'; write_survey(expected,false);
    prepare(); off("SURVEY OFF / FILE CHECK 00000002",0); assert(!changed());
    printf("PASS %s %s %s, 6 claims + remounts, 3 complete, 2 skipped, 1 interrupted. No writes for missing/full/bad header, game extent overlap or duplicate report.\n",
           exfat?"exFAT":"FAT32",partitioned?"MBR":"SFD",fragmented?"fragmented":"sequential");
}
int main(int argc,char **argv) {
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f && fread(original,1,SIZE,f)==SIZE && fgetc(f)==EOF && !fclose(f));
    assert(!kui_toy_survey_file_parse(original,&header) && header.slots==100);
    disk=calloc(BLOCKS,512u);before=calloc(BLOCKS,512u);
    assert(disk && before);
    for(unsigned kind=0;kind<8;kind++) scenario(kind);
    free(disk); free(before);
    return 0;
}
