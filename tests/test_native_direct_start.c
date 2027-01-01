/* SPDX-License-Identifier: GPL-3.0-only */
/* Direct start's table (docs/cdda-f2-handover-spec.md, 5.6 check 1;
 * docs/cdda-looney-tunes-round-a-spec.md, 2.1; docs/cdda-rogue-spear-study.md
 * 6.3, with KUI_NATIVE_ROGUE_SPEAR=1; docs/pack-quake3-cdda-spec.md, 5.1,
 * with KUI_NATIVE_QUAKE3=1; docs/cdda-speed-devils-online-study.md,
 * 9.2 and 9.5): each row is found for its
 * product, version, area, boot file name and size, and not for a disc that
 * differs in any one of them, nor for another row's disc; each row's
 * launcher and target checks take exactly its own CRC, size and hash. */
#include "../src/core/native_direct_start.c"
#include <assert.h>
#include <stdio.h>

static unsigned checks;
#define CHECK(x) do {assert(x);++checks;} while(0)
#include "sha256_text.h"
/* The files' whole SHA-256, copied from the evidence folders and not from the
 * table: cdda-unreal-study/README.md, cdda-looney-tunes-study-2026-12-19/
 * README.md, cdda-b1-lease-home-study/README.md (Rogue Spear) and
 * cdda-speed-devils-online-study/outputs/facts.txt; the European SDO.BIN's is
 * in cdda-speed-devils-online-europe-build/README.md and the US SPACERACE.BIN's
 * in cdda-us-twins-build/README.md; Quake III's two are in pack-quake3-cdda-
 * study/outputs/facts.txt and docs/pack-quake3-cdda-spec.md. */
#define UT_LAUNCHER "3bc993b6b480feebbc83d1d6c928758cd6ee0db829f552dd0eb658c02aa86c90"
#define UT_TARGET "7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3"
#define LT_LAUNCHER "b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7"
#define LT_TARGET "9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10"
#define RS_LAUNCHER "0854775733e5b0e5824c382291d8e34c1abf95c6cda482fc2594d1897ee322cc"
#define RS_TARGET "d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d"
#define Q3_LAUNCHER "5c7506857fdea9062ae322dd20bb4691ca5bcee1e066e90029666eb5c994f088"
#define Q3_TARGET "42b40b4f2e94b56f16d81fbb132987a48f231a5d02962d0498e8e5a917cdd5ae"
#define SDO_LAUNCHER "6c71116a39ce475d3082f05191fb7aaf454e1ac9afff6b18a2d31e48ce4cfbfb"
#define SDO_TARGET "af48ce1ff6d7c982c5d628bf7e9a81a4ac25e8e4a87001f58102fe8aa7c808d5"
#define SDO_EU_TARGET_SHA "c4c8dfec6e89fc4ec4a368e91bfac2a4a2009f634754a38e73c1d53003e31d7a"
#define LT_US_TARGET_SHA "c2d6f81fd816f621eccada7a99a8b3a3f78c4f41087620faeda9545ddbc42465"
#define ROWS (sizeof(rows)/sizeof(rows[0]))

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
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
#define QUAKE 1u
#else
#define QUAKE 0u
#endif
int main(void) {
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
    CHECK(ROWS==6u+QUAKE);
    const struct kui_native_direct_start *rs=&rows[2];
    CHECK(!strcmp(rs->product,"T45002D-05") && !strcmp(rs->version,"V1.001") && !strcmp(rs->region,"E"));
    CHECK(rs->ip_crc32==UINT32_C(0x61798ecf) && rs->launcher_bytes==169120u);
    CHECK(!strcmp(rs->target,"RELEASE.BIN") && rs->target_bytes==3215524u);
    CHECK(sha256_is(rs->launcher_sha256,RS_LAUNCHER) && sha256_is(rs->target_sha256,RS_TARGET));
    row_checks(rs,&rows[0],"T45002N","V1.000","U");
    row_checks(rs,&rows[1],"T45002D","V1.002","J");
    row_checks(&rows[0],rs,"T45002D-05","V1.001","E");
    row_checks(&rows[1],rs,"T45002D-05","V1.000","U");
#else
    CHECK(ROWS==5u+QUAKE);
    struct kui_game_metadata none=disc(&rows[1]);
    snprintf(none.product,sizeof(none.product),"T45002D-05");none.boot_bytes=169120u;
    CHECK(!kui_native_direct_start_candidate(&none));
#endif
    const struct kui_native_direct_start *ut=&rows[0],*lt=&rows[1],*sdo=&rows[ROWS-3u],*sde=&rows[ROWS-2u],
        *ltu=&rows[ROWS-1u];
    /* The F-2 spec's row (5.1), round A's (2.1) and Speed Devils Online's
     * (its study, 9.2), as compiled. */
    CHECK(!strcmp(ut->product,"T15125N") && !strcmp(ut->version,"V1.000") && !strcmp(ut->region,"U"));
    CHECK(ut->ip_crc32==UINT32_C(0xfe2b9b73) && ut->launcher_bytes==170208u);
    CHECK(!strcmp(ut->target,"UTDC.BIN") && ut->target_bytes==2609020u);
    CHECK(sha256_is(ut->launcher_sha256,UT_LAUNCHER) && sha256_is(ut->target_sha256,UT_TARGET));
    CHECK(!strcmp(lt->product,"T15108D") && !strcmp(lt->version,"V1.001") && !strcmp(lt->region,"E"));
    CHECK(lt->ip_crc32==UINT32_C(0xe52f29a4) && lt->launcher_bytes==108344u);
    CHECK(!strcmp(lt->target,"SPACERACE.BIN") && lt->target_bytes==2217196u);
    CHECK(sha256_is(lt->launcher_sha256,LT_LAUNCHER) && sha256_is(lt->target_sha256,LT_TARGET));
    CHECK(!strcmp(sdo->product,"T17718N") && !strcmp(sdo->version,"V1.002") && !strcmp(sdo->region,"U"));
    CHECK(sdo->ip_crc32==UINT32_C(0xa42e7ba7) && sdo->launcher_bytes==506932u);
    CHECK(!strcmp(sdo->target,"SDO.BIN") && sdo->target_bytes==1523980u);
    CHECK(sha256_is(sdo->launcher_sha256,SDO_LAUNCHER) && sha256_is(sdo->target_sha256,SDO_TARGET));
    CHECK(!strcmp(sde->product,"T17713D 50") && !strcmp(sde->version,"V1.003") && !strcmp(sde->region,"E"));
    CHECK(sde->ip_crc32==UINT32_C(0xe37fd8cd) && sde->launcher_bytes==506932u);
    CHECK(!strcmp(sde->target,"SDO.BIN") && sde->target_bytes==1524332u);
    CHECK(sha256_is(sde->launcher_sha256,SDO_LAUNCHER) && sha256_is(sde->target_sha256,SDO_EU_TARGET_SHA));
    CHECK(!strcmp(ltu->product,"T15116N") && !strcmp(ltu->version,"V1.000") && !strcmp(ltu->region,"U"));
    CHECK(ltu->ip_crc32==UINT32_C(0x6a9b68b1) && ltu->launcher_bytes==108344u);
    CHECK(!strcmp(ltu->target,"SPACERACE.BIN") && ltu->target_bytes==2225388u);
    CHECK(sha256_is(ltu->launcher_sha256,LT_LAUNCHER) && sha256_is(ltu->target_sha256,LT_US_TARGET_SHA));
    /* The folder (docs/pack-quake3-cdda-spec.md, 5.1): Quake III's alone. */
    for(size_t i=0;i<ROWS;i++)CHECK(!rows[i].folder==!!strcmp(rows[i].product,"MK-51061"));
#if QUAKE
    const struct kui_native_direct_start *q3=&rows[ROWS-4u];
    CHECK(!strcmp(q3->product,"MK-51061") && !strcmp(q3->version,"V0.800") && !strcmp(q3->region,"U"));
    CHECK(q3->ip_crc32==UINT32_C(0x6fda226e) && q3->launcher_bytes==98692u);
    CHECK(!strcmp(q3->folder,"QUAKE3") && !strcmp(q3->target,"Q3_USA.BIN") && q3->target_bytes==1316164u);
    CHECK(sha256_is(q3->launcher_sha256,Q3_LAUNCHER) && sha256_is(q3->target_sha256,Q3_TARGET));
    row_checks(q3,ut,"MK-5106150","V1.000","E");
    row_checks(ut,q3,"MK-51061","V0.800","E");
#else
    struct kui_game_metadata quake=disc(ut);
    snprintf(quake.product,sizeof(quake.product),"MK-51061");snprintf(quake.version,sizeof(quake.version),"V0.800");
    quake.boot_bytes=98692u;CHECK(!kui_native_direct_start_candidate(&quake));
#endif
    CHECK(!kui_native_direct_start_candidate(NULL));
    row_checks(ut,lt,"T15125D","V1.001","E");
    row_checks(lt,ut,"T15108N","V1.000","U");
    /* Speed Devils Online's two discs have the same launcher. Each has its own
     * boot sector and game program: neither row takes the other's. */
    row_checks(sdo,ut,"T17713D 50","V1.003","E");
    row_checks(sde,ut,"T17718N","V1.002","U");
    CHECK(!memcmp(sdo->launcher_sha256,sde->launcher_sha256,32u) && sdo->launcher_bytes==sde->launcher_bytes);
    CHECK(!kui_native_direct_start_launcher(sde,sdo->ip_crc32,sdo->launcher_sha256));
    CHECK(!kui_native_direct_start_launcher(sdo,sde->ip_crc32,sde->launcher_sha256));
    CHECK(!kui_native_direct_start_target(sde,sdo->target_bytes,sdo->target_sha256));
    CHECK(!kui_native_direct_start_target(sdo,sde->target_bytes,sde->target_sha256));
    /* Looney Tunes' two discs likewise. */
    row_checks(ltu,ut,"T15108D","V1.001","E");
    CHECK(!memcmp(lt->launcher_sha256,ltu->launcher_sha256,32u) && lt->launcher_bytes==ltu->launcher_bytes);
    CHECK(!kui_native_direct_start_launcher(ltu,lt->ip_crc32,lt->launcher_sha256));
    CHECK(!kui_native_direct_start_launcher(lt,ltu->ip_crc32,ltu->launcher_sha256));
    CHECK(!kui_native_direct_start_target(ltu,lt->target_bytes,lt->target_sha256));
    CHECK(!kui_native_direct_start_target(lt,ltu->target_bytes,ltu->target_sha256));
    struct kui_game_metadata m;
    /* No row is found for another's disc, and a disc with one row's fields
     * and another's launcher size has none. */
    for(size_t i=0;i<ROWS;i++)for(size_t k=0;k<ROWS;k++) {
        m=disc(&rows[i]);CHECK((kui_native_direct_start_candidate(&m)==&rows[k])==(i==k));
        m.boot_bytes=rows[k].launcher_bytes;
        CHECK(kui_native_direct_start_candidate(&m)==
            (rows[i].launcher_bytes==rows[k].launcher_bytes?&rows[i]:NULL));
    }
    printf("Direct start table: %u checks passed; each of the %u rows is found for its product, version, area, boot "
        "file name and size only, never for another's disc; the launcher and target checks take exactly the "
        "row's own CRC, size and hash\n",checks,(unsigned)ROWS);
    return 0;
}
