/* SPDX-License-Identifier: GPL-3.0-only */
/* Direct start's table (docs/cdda-f2-handover-spec.md, 5.6 check 1): the
 * row is found for its product, version, area, boot file name and size, and
 * not for a disc that differs in any one of them; the launcher and target
 * checks take exactly the row's CRC, size and hash. */
#include "../src/core/native_direct_start.c"
#include <assert.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(x) do {assert(x);++checks;} while(0)

static struct kui_game_metadata disc(const struct kui_native_direct_start *row) {
    struct kui_game_metadata m;memset(&m,0,sizeof(m));
    m.ip_valid=m.boot_valid=m.native_gd=true;
    snprintf(m.product,sizeof(m.product),"%s",row->product);
    snprintf(m.version,sizeof(m.version),"%s",row->version);
    snprintf(m.region,sizeof(m.region),"%s",row->region);
    snprintf(m.bootfile,sizeof(m.bootfile),"%s","1ST_READ.BIN");
    m.boot_lba=45021u;m.boot_bytes=row->launcher_bytes;
    return m;
}
int main(void) {
    CHECK(sizeof(rows)/sizeof(rows[0])==1u);
    const struct kui_native_direct_start *row=&rows[0];
    /* 5.1's row, as compiled. */
    CHECK(!strcmp(row->product,"T15125N") && !strcmp(row->version,"V1.000") && !strcmp(row->region,"U"));
    CHECK(row->ip_crc32==UINT32_C(0xfe2b9b73) && row->launcher_bytes==170208u);
    CHECK(!strcmp(row->target,"UTDC.BIN") && row->target_bytes==2609020u);
    /* Found for its own values. */
    struct kui_game_metadata m=disc(row);
    CHECK(kui_native_direct_start_candidate(&m)==row);
    CHECK(!kui_native_direct_start_candidate(NULL));
    /* Not found when any one of them differs. */
    m=disc(row);snprintf(m.product,sizeof(m.product),"T15125D");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.version,sizeof(m.version),"V1.001");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.region,sizeof(m.region),"E");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.region,sizeof(m.region),"JUE");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.bootfile,sizeof(m.bootfile),"UTDC.BIN");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_bytes=row->launcher_bytes+1u;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_bytes=row->launcher_bytes-1u;CHECK(!kui_native_direct_start_candidate(&m));
    /* Nor for an IP that is not a valid native GD-ROM one, or is Windows CE. */
    m=disc(row);m.ip_valid=false;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_valid=false;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.native_gd=false;m.native_cd=true;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.windows_ce=true;CHECK(!kui_native_direct_start_candidate(&m));
    /* The launcher: the row's boot sector CRC and hash only. */
    uint8_t sha[32];memcpy(sha,row->launcher_sha256,32u);
    CHECK(kui_native_direct_start_launcher(row,row->ip_crc32,sha));
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32^1u,sha));
    CHECK(!kui_native_direct_start_launcher(NULL,row->ip_crc32,sha));
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,NULL));
    for(unsigned i=0;i<32u;i++) {sha[i]^=0x40u;CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,sha));sha[i]^=0x40u;}
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,row->target_sha256));
    /* The target: the row's size and hash only. */
    memcpy(sha,row->target_sha256,32u);
    CHECK(kui_native_direct_start_target(row,row->target_bytes,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes+1u,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes-1u,sha));
    CHECK(!kui_native_direct_start_target(NULL,row->target_bytes,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes,NULL));
    for(unsigned i=0;i<32u;i++) {sha[i]^=0x02u;CHECK(!kui_native_direct_start_target(row,row->target_bytes,sha));sha[i]^=0x02u;}
    CHECK(!kui_native_direct_start_target(row,row->target_bytes,row->launcher_sha256));
    printf("Direct start table: %u checks passed; the row is found for its product, version, area, boot file "
        "name and size only; the launcher and target checks take exactly the row's CRC, size and hash\n",checks);
    return 0;
}
