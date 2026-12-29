/* SPDX-License-Identifier: GPL-3.0-only */
/* The short start's table (docs/cdda-4-wheel-thunder-study.md, section 5):
 * each row is found for its product, version, area, boot file name and size
 * and boot sectors, and not for a disc that differs in any one of them; each
 * row's program check takes exactly its own size and hash. */
#include "../src/core/native_short_start.c"
#include <assert.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(x) do {assert(x);++checks;} while(0)
#include "sha256_text.h"
/* The shortened programs' whole SHA-256, copied from the evidence folder
 * (cdda-4-wheel-thunder-study/outputs/scan.txt) and not from the table. */
#define EU_PROGRAM "fdde6198901e5ad7a01969d4705bb09d42e2f86bfe2bb051bd8ad4ec9e90509d"
#define US_PROGRAM "0f5136a1634def8045b2e28b6f6273d7d05e351ed1273aaf1371bddfa6bfb25f"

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
    snprintf(m.product,sizeof(m.product),"%s",other->product);CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.version,sizeof(m.version),"%s","V1.003");CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.region,sizeof(m.region),"%s",other->region);CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.region,sizeof(m.region),"JUE");CHECK(!FOUND(ip));
    m=disc(row);snprintf(m.bootfile,sizeof(m.bootfile),"1ST_READ.BIN");CHECK(!FOUND(ip));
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
    CHECK(sizeof(rows)/sizeof(rows[0])==2u);
    const struct kui_native_short_start *eu=&rows[0],*us=&rows[1];
    /* The page's rows, as compiled. */
    CHECK(!strcmp(eu->product,"T-9706D-50") && !strcmp(eu->version,"V1.002") && !strcmp(eu->region,"E"));
    CHECK(!strcmp(eu->bootfile,"4WT.BIN") && eu->ip_crc32==UINT32_C(0x409c7928));
    CHECK(eu->file_bytes==3662048u && eu->program_bytes==3629280u && sha256_is(eu->program_sha256,EU_PROGRAM));
    CHECK(!strcmp(us->product,"T-9708N") && !strcmp(us->version,"V1.002") && !strcmp(us->region,"U"));
    CHECK(!strcmp(us->bootfile,"4WT.BIN") && us->ip_crc32==UINT32_C(0x2674e3cf));
    CHECK(us->file_bytes==3661856u && us->program_bytes==3629088u && sha256_is(us->program_sha256,US_PROGRAM));
    CHECK(!kui_native_short_start_candidate(NULL,eu->ip_crc32));
    row_checks(eu,us);row_checks(us,eu);
    printf("Short start table: %u checks passed; each of the 2 rows is found for its product, version, area, boot "
        "file name and size and boot sectors only; the program check takes exactly the row's own size and hash\n",checks);
    return 0;
}
