/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOT_ORIGIN_H
#define KUI_BOOT_ORIGIN_H
/* The origin record of boot disc 5 (docs/boot-disc-plan.md 2.3): one in
 * each of its two programs, none in K-UI. It says which of the two a file
 * is, and the loader writes into the loaded copy in memory, never into a
 * file, who started the program and what for. */
#include <stdbool.h>
#include <stdint.h>

#define KUI_BOOT_ORIGIN_MAGIC1 0x4249554bu  /* "KUIB" */
#define KUI_BOOT_ORIGIN_MAGIC2 0x4749524fu  /* "ORIG" */
#define KUI_BOOT_ORIGIN_WORDS 13u
/* 2: the programs that know the pack and the target. The programs of visit 1
 * (version 1) are not taken for them. */
#define KUI_BOOT_ORIGIN_VERSION 2u

enum kui_boot_role { KUI_BOOT_ROLE_KUI, KUI_BOOT_ROLE_DISC, KUI_BOOT_ROLE_TOOLS };
enum kui_boot_origin_kind { KUI_BOOT_ORIGIN_NONE, KUI_BOOT_ORIGIN_TAKEOVER, KUI_BOOT_ORIGIN_MENU };
enum kui_boot_request {
    KUI_BOOT_REQUEST_NONE,
    KUI_BOOT_REQUEST_INSTALL,       /* put K-UI on the card */
    KUI_BOOT_REQUEST_COMPARE,
    KUI_BOOT_REQUEST_CHECK_DISC,
    KUI_BOOT_REQUEST_SAVE_LOG,
    KUI_BOOT_REQUEST_TOOLS_MENU,
    KUI_BOOT_REQUEST_STOP_AT_MENU,
    KUI_BOOT_REQUEST_COUNT
};
/* Where the K-UI folder is read from, and where it goes. */
enum kui_boot_pack { KUI_BOOT_PACK_NONE, KUI_BOOT_PACK_DISC, KUI_BOOT_PACK_FILE };
enum kui_boot_target { KUI_BOOT_TARGET_KUI, KUI_BOOT_TARGET_TEST };
enum { KUI_BOOT_ORIGIN_B = 1u, KUI_BOOT_ORIGIN_X = 2u, KUI_BOOT_ORIGIN_Y = 4u };

struct kui_boot_origin {
    uint32_t magic1, magic2, version, role;
    uint32_t origin, request, pack, target, buttons;
    uint32_t log_address, log_bytes, log_crc;
    uint32_t check;     /* the complement of the sum of the twelve words above */
};
#define KUI_BOOT_ORIGIN_INITIALIZER(role_) { \
    KUI_BOOT_ORIGIN_MAGIC1, KUI_BOOT_ORIGIN_MAGIC2, KUI_BOOT_ORIGIN_VERSION, (role_), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, \
    ~(KUI_BOOT_ORIGIN_MAGIC1 + KUI_BOOT_ORIGIN_MAGIC2 + KUI_BOOT_ORIGIN_VERSION + (uint32_t)(role_)) }

static inline uint32_t kui_boot_origin_check(const uint32_t words[KUI_BOOT_ORIGIN_WORDS]) {
    uint32_t sum = 0;
    for(unsigned i = 0; i + 1u < KUI_BOOT_ORIGIN_WORDS; i++) sum += words[i];
    return ~sum;
}
/* A record of this version with a role and a right check word. */
static inline bool kui_boot_origin_valid(const uint32_t words[KUI_BOOT_ORIGIN_WORDS]) {
    return words[0] == KUI_BOOT_ORIGIN_MAGIC1 && words[1] == KUI_BOOT_ORIGIN_MAGIC2 && words[2] == KUI_BOOT_ORIGIN_VERSION &&
        (words[3] == KUI_BOOT_ROLE_DISC || words[3] == KUI_BOOT_ROLE_TOOLS) &&
        words[12] == kui_boot_origin_check(words);
}
/* The record as a file carries it: nothing filled in. */
static inline bool kui_boot_origin_blank(const uint32_t words[KUI_BOOT_ORIGIN_WORDS]) {
    if(!kui_boot_origin_valid(words)) return false;
    for(unsigned i = 4; i + 1u < KUI_BOOT_ORIGIN_WORDS; i++) if(words[i]) return false;
    return true;
}
#endif
