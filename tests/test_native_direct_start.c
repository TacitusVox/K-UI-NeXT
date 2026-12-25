/* SPDX-License-Identifier: GPL-3.0-only */
/* Direct start's table (docs/cdda-f2-handover-spec.md, 5.6 check 1;
 * docs/cdda-looney-tunes-round-a-spec.md, 2.1; docs/cdda-rogue-spear-study.md
 * 6.3, with KUI_NATIVE_ROGUE_SPEAR=1): each row is found for its
 * product, version, area, boot file name and size, and not for a disc that
 * differs in any one of them, nor for the other row's disc; each row's
 * launcher and target checks take exactly its own CRC, size and hash. */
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
/* One row against its own values and every one-field difference. */
static void row_checks(const struct kui_native_direct_start *row,const struct kui_native_direct_start *other,
    const char *other_product,const char *other_version,const char *other_region) {
    struct kui_game_metadata m=disc(row);
    CHECK(kui_native_direct_start_candidate(&m)==row);
    m=disc(row);snprintf(m.product,sizeof(m.product),"%s",other_product);CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.version,sizeof(m.version),"%s",other_version);CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.region,sizeof(m.region),"%s",other_region);CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.region,sizeof(m.region),"JUE");CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);snprintf(m.bootfile,sizeof(m.bootfile),"%s",row->target);CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_bytes=row->launcher_bytes+1u;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_bytes=row->launcher_bytes-1u;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_bytes=other->launcher_bytes;CHECK(!kui_native_direct_start_candidate(&m));
    /* Nor for an IP that is not a valid native GD-ROM one, or is Windows CE. */
    m=disc(row);m.ip_valid=false;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.boot_valid=false;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.native_gd=false;m.native_cd=true;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(row);m.windows_ce=true;CHECK(!kui_native_direct_start_candidate(&m));
    /* The launcher: the row's boot sector CRC and hash only. */
    uint8_t sha[32];memcpy(sha,row->launcher_sha256,32u);
    CHECK(kui_native_direct_start_launcher(row,row->ip_crc32,sha));
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32^1u,sha));
    CHECK(!kui_native_direct_start_launcher(row,other->ip_crc32,sha));
    CHECK(!kui_native_direct_start_launcher(NULL,row->ip_crc32,sha));
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,NULL));
    for(unsigned i=0;i<32u;i++) {sha[i]^=0x40u;CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,sha));sha[i]^=0x40u;}
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,row->target_sha256));
    CHECK(!kui_native_direct_start_launcher(row,row->ip_crc32,other->launcher_sha256));
    CHECK(!kui_native_direct_start_launcher(row,other->ip_crc32,other->launcher_sha256));
    /* The target: the row's size and hash only. */
    memcpy(sha,row->target_sha256,32u);
    CHECK(kui_native_direct_start_target(row,row->target_bytes,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes+1u,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes-1u,sha));
    CHECK(!kui_native_direct_start_target(row,other->target_bytes,sha));
    CHECK(!kui_native_direct_start_target(NULL,row->target_bytes,sha));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes,NULL));
    for(unsigned i=0;i<32u;i++) {sha[i]^=0x02u;CHECK(!kui_native_direct_start_target(row,row->target_bytes,sha));sha[i]^=0x02u;}
    CHECK(!kui_native_direct_start_target(row,row->target_bytes,row->launcher_sha256));
    CHECK(!kui_native_direct_start_target(row,row->target_bytes,other->target_sha256));
    CHECK(!kui_native_direct_start_target(row,other->target_bytes,other->target_sha256));
}
int main(void) {
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    CHECK(sizeof(rows)/sizeof(rows[0])==3u);
    const struct kui_native_direct_start *rs=&rows[2];
    CHECK(!strcmp(rs->product,"T45002D-05") && !strcmp(rs->version,"V1.001") && !strcmp(rs->region,"E"));
    CHECK(rs->ip_crc32==UINT32_C(0x61798ecf) && rs->launcher_bytes==169120u);
    CHECK(!strcmp(rs->target,"RELEASE.BIN") && rs->target_bytes==3215524u);
    CHECK(rs->launcher_sha256[0]==0x08u && rs->launcher_sha256[31]==0xccu);
    CHECK(rs->target_sha256[0]==0xd9u && rs->target_sha256[31]==0x1du);
    row_checks(rs,&rows[0],"T45002N","V1.000","U");
    row_checks(rs,&rows[1],"T45002D","V1.002","J");
    row_checks(&rows[0],rs,"T45002D-05","V1.001","E");
    row_checks(&rows[1],rs,"T45002D-05","V1.000","U");
#else
    CHECK(sizeof(rows)/sizeof(rows[0])==2u);
    struct kui_game_metadata none=disc(&rows[1]);
    snprintf(none.product,sizeof(none.product),"T45002D-05");none.boot_bytes=169120u;
    CHECK(!kui_native_direct_start_candidate(&none));
#endif
    const struct kui_native_direct_start *ut=&rows[0],*lt=&rows[1];
    /* The F-2 spec's row (5.1) and round A's (2.1), as compiled. */
    CHECK(!strcmp(ut->product,"T15125N") && !strcmp(ut->version,"V1.000") && !strcmp(ut->region,"U"));
    CHECK(ut->ip_crc32==UINT32_C(0xfe2b9b73) && ut->launcher_bytes==170208u);
    CHECK(!strcmp(ut->target,"UTDC.BIN") && ut->target_bytes==2609020u);
    CHECK(!strcmp(lt->product,"T15108D") && !strcmp(lt->version,"V1.001") && !strcmp(lt->region,"E"));
    CHECK(lt->ip_crc32==UINT32_C(0xe52f29a4) && lt->launcher_bytes==108344u);
    CHECK(!strcmp(lt->target,"SPACERACE.BIN") && lt->target_bytes==2217196u);
    CHECK(!kui_native_direct_start_candidate(NULL));
    row_checks(ut,lt,"T15125D","V1.001","E");
    row_checks(lt,ut,"T15108N","V1.000","U");
    /* Neither row is found for the other's disc. */
    struct kui_game_metadata m=disc(ut);
    CHECK(kui_native_direct_start_candidate(&m)!=lt);
    m=disc(lt);CHECK(kui_native_direct_start_candidate(&m)!=ut);
    /* A disc with one row's fields and the other's launcher size: neither. */
    m=disc(ut);m.boot_bytes=lt->launcher_bytes;CHECK(!kui_native_direct_start_candidate(&m));
    m=disc(lt);m.boot_bytes=ut->launcher_bytes;CHECK(!kui_native_direct_start_candidate(&m));
    printf("Direct start table: %u checks passed; each of the %u rows is found for its product, version, area, boot "
        "file name and size only, never for the other's disc; the launcher and target checks take exactly the "
        "row's own CRC, size and hash\n",checks,(unsigned)(sizeof(rows)/sizeof(rows[0])));
    return 0;
}
