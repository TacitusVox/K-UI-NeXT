/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_FOLDER_H
#define KUI_BOOTDISC_FOLDER_H
/* The tools program's work on a card's K-UI folder (docs/boot-disc-plan.md
 * 2.9): compare it with a pack, repair or replace it. Over FatFs with the
 * volume mounted as "0:" by the caller, free of the console:
 * tests/test_boot5_folder.c runs it on card images and cuts its writes. */
#include "pack.h"
#include "kui/probe.h"

enum kui_folder_class { KUI_FOLDER_SAME, KUI_FOLDER_MISSING, KUI_FOLDER_DAMAGED, KUI_FOLDER_OTHER, KUI_FOLDER_CLASSES };
enum kui_folder_offer { KUI_FOLDER_NONE, KUI_FOLDER_PUT, KUI_FOLDER_REPAIR, KUI_FOLDER_REPLACE };
enum kui_folder_step { KUI_FOLDER_COMPARE, KUI_FOLDER_COPY, KUI_FOLDER_CHECK, KUI_FOLDER_SWAP };

struct kui_folder {
    struct kui_pack *pack;
    const char *target;         /* "KUI" or "KUITEST" */
    kui_log_fn log;
    kui_cancel_fn cancelled;
    /* Which file of how many; may be NULL. */
    void (*progress)(enum kui_folder_step step, unsigned index, unsigned count, const char *path);
    uint8_t *buffer;            /* at a multiple of 32 */
    uint32_t buffer_bytes;      /* at least 32 KiB, a multiple of 2,048 */
    /* What Compare found. */
    uint8_t class_of[KUI_PACK_MAX_FILES];
    unsigned count[KUI_FOLDER_CLASSES];
    char card_build[13];        /* the card's K-UI; empty: none that is whole */
    enum kui_folder_offer offer;
    unsigned to_write;          /* files of the offer */
    uint64_t need, room;        /* bytes; set by an install that found too little */
    unsigned work;              /* this run's work folder: 0 KUI/from-disc, then from-disc-2, ... */
    uint32_t mark;              /* the card of the compare; an install takes no other */
    unsigned replaced;          /* NN of KUI/replaced-NN when files were moved there */
};
/* Each returns NULL when it did its work, else why not in a few words.
 * Compare writes nothing. */
const char *kui_folder_compare(struct kui_folder *folder);
/* Carries out folder->offer of the compare before it. */
const char *kui_folder_install(struct kui_folder *folder);
/* Rehearsal, in KUITEST only: one file moved away, one byte of another changed. */
const char *kui_folder_spoil(struct kui_folder *folder);
/* Every file of every copy of the pack against its checksum. The number of
 * bad ones; UINT32_MAX when stopped. */
uint32_t kui_folder_check_pack(struct kui_folder *folder, uint64_t *bytes);
#endif
