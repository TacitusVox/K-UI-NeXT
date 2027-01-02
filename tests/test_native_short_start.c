/* SPDX-License-Identifier: GPL-3.0-only */
/* The short start's table (docs/cdda-4-wheel-thunder-study.md, section 5, and
 * docs/stragglers-for-3.0-study.md, section 2): each row is found for its
 * product, version, area, boot file name and size and boot sectors, and not
 * for a disc that differs in any one of them; each row's program check takes
 * exactly its own size and hash. */
#include "../src/core/native_short_start.c"
#include <assert.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(x) do {assert(x);++checks;} while(0)
#include "sha256_text.h"
/* The rows, copied from the evidence folders and not from the table:
 * cdda-4-wheel-thunder-study/outputs/scan.txt, and stragglers-for-3.0/rows.tsv
 * for Ready 2 Rumble Boxing. The hash is the shortened program's. */
static const struct {const char *product,*version,*region,*bootfile;uint32_t ip_crc32,file_bytes,program_bytes;const char *sha;} expected[]={
    {"T-9706D-50","V1.002","E","4WT.BIN",UINT32_C(0x409C7928),3662048u,3629280u,
        "fdde6198901e5ad7a01969d4705bb09d42e2f86bfe2bb051bd8ad4ec9e90509d"},
    {"T-9708N","V1.002","U","4WT.BIN",UINT32_C(0x2674E3CF),3661856u,3629088u,
        "0f5136a1634def8045b2e28b6f6273d7d05e351ed1273aaf1371bddfa6bfb25f"},
    {"T9704D  50","V1.000","E","1ST_READ.BIN",UINT32_C(0xB7C1FA71),2060320u,2052096u,
        "45458f6fc9f54150483c0e91bf80b8bdf655b2c6d12391f6d369aae73cfe4d68"},
    {"T9704D  05","V1.000","E","1ST_READ.BIN",UINT32_C(0x0E4E2821),2060224u,2052000u,
        "da3fd30552cfaef4c607dde03e770999a2f0e874cdb333156a7282a6ba8d85bd"},
    {"T9704N","V1.000","JUE","1ST_READ.BIN",UINT32_C(0x1CB738CA),1935520u,1927296u,
        "144880758f310c6be371980fd47cde90d32d05fca7f1bed8baf469ccf9ff9326"},
    {"T9704N","V1.000","U","1ST_READ.BIN",UINT32_C(0xF709F121),2051040u,2042816u,
        "de1949d6cff9810b527bd3f343f123afc46742b41deabd9fe52b76bcfd8f2c99"},
    {"T9704N","V1.000","U","1ST_READ.BIN",UINT32_C(0xBBCC2910),2060864u,2052640u,
        "18c99f311c82558c2e5621087e8fb64b082a2670c67e8ccfd3e3ebec8ff7b3a9"},
    {"HDR-0051","V1.001","J","1ST_READ.BIN",UINT32_C(0x661F6821),2083808u,2075584u,
        "f50e12371edb4db2e23eae92c35f772bf76fe302d22c59081df29fb4e7ff71e6"},
};
#define ROWS (sizeof(expected)/sizeof(expected[0]))

static struct kui_game_metadata disc(const struct kui_native_short_start *row) {
    struct kui_game_metadata m;memset(&m,0,sizeof(m));
    m.ip_valid=m.boot_valid=m.native_gd=true;
    snprintf(m.product,sizeof(m.product),"%s",row->product);
    snprintf(m.version,sizeof(m.version),"%s",row->version);
    snprintf(m.region,sizeof(m.region),"%s",row->region);
    snprintf(m.bootfile,sizeof(m.bootfile),"%s",row->bootfile);
    m.boot_lba=45021u;m.boot_bytes=row->file_bytes;
    return m;
}
static void row_checks(const struct kui_native_short_start *row,const struct kui_native_short_start *other) {
    struct kui_game_metadata m=disc(row);const uint32_t ip=row->ip_crc32;
#define FOUND(x) kui_native_short_start_candidate(&m,x)
    CHECK(FOUND(ip)==row);
    CHECK(!FOUND(ip^1u));CHECK(!FOUND(other->ip_crc32));CHECK(!FOUND(0u));
    /* Another disc's own field, where it differs: two pressings of Ready 2
     * Rumble Boxing differ in their size and boot sectors only. */
#define OTHERS(field) do {if(strcmp(row->field,other->field)) { \
        m=disc(row);snprintf(m.field,sizeof(m.field),"%s",other->field);CHECK(!FOUND(ip));}} while(0)
    OTHERS(product);OTHERS(version);OTHERS(region);OTHERS(bootfile);
#undef OTHERS
    m=disc(row);snprintf(m.version,sizeof(m.version),"%s","V1.003");CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.region,sizeof(m.region),"%s",strcmp(row->region,"JUE")?"JUE":"U");CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.bootfile,sizeof(m.bootfile),"%s",strcmp(row->bootfile,"1ST_READ.BIN")?"1ST_READ.BIN":"4WT.BIN");
    CHECK(!FOUND(ip));
    m=disc(row);m.boot_bytes=row->file_bytes+1u;CHECK(!FOUND(ip));
    m=disc(row);m.boot_bytes=row->file_bytes-1u;CHECK(!FOUND(ip));
    m=disc(row);m.boot_bytes=row->program_bytes;CHECK(!FOUND(ip));
    m=disc(row);m.boot_bytes=other->file_bytes;CHECK(!FOUND(ip));
    /* Nor for an IP that is not a valid native GD-ROM one, or is Windows CE. */
    m=disc(row);m.ip_valid=false;CHECK(!FOUND(ip));
    m=disc(row);m.boot_valid=false;CHECK(!FOUND(ip));
    m=disc(row);m.native_gd=false;m.native_cd=true;CHECK(!FOUND(ip));
    m=disc(row);m.windows_ce=true;CHECK(!FOUND(ip));
#undef FOUND
    uint8_t sha[32];memcpy(sha,row->program_sha256,32u);
    CHECK(kui_native_short_start_program(row,row->program_bytes,sha));
    CHECK(!kui_native_short_start_program(row,row->program_bytes+1u,sha));
    CHECK(!kui_native_short_start_program(row,row->file_bytes,sha));
    CHECK(!kui_native_short_start_program(row,other->program_bytes,sha));
    CHECK(!kui_native_short_start_program(NULL,row->program_bytes,sha));
    CHECK(!kui_native_short_start_program(row,row->program_bytes,NULL));
    CHECK(!kui_native_short_start_program(row,row->program_bytes,other->program_sha256));
    CHECK(!kui_native_short_start_program(row,other->program_bytes,other->program_sha256));
    for(unsigned i=0;i<32u;i++) {
        sha[i]^=0x40u;CHECK(!kui_native_short_start_program(row,row->program_bytes,sha));sha[i]^=0x40u;
    }
}
int main(void) {
    CHECK(sizeof(rows)/sizeof(rows[0])==ROWS);
    for(unsigned i=0;i<ROWS;i++) {
        const struct kui_native_short_start *row=&rows[i];
        /* The pages' rows, as compiled. */
        CHECK(!strcmp(row->product,expected[i].product) && !strcmp(row->version,expected[i].version));
        CHECK(!strcmp(row->region,expected[i].region) && !strcmp(row->bootfile,expected[i].bootfile));
        CHECK(row->ip_crc32==expected[i].ip_crc32 && row->file_bytes==expected[i].file_bytes);
        CHECK(row->program_bytes==expected[i].program_bytes && sha256_is(row->program_sha256,expected[i].sha));
        CHECK(!kui_native_short_start_candidate(NULL,row->ip_crc32));
        for(unsigned j=0;j<ROWS;j++)if(j!=i)row_checks(row,&rows[j]);
    }
    printf("Short start table: %u checks passed; each of the %u rows is found for its product, version, area, boot "
        "file name and size and boot sectors only; the program check takes exactly the row's own size and hash\n",checks,
        (unsigned)ROWS);
    return 0;
}
