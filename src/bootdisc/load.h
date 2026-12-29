/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_LOAD_H
#define KUI_BOOTDISC_LOAD_H
#include "check.h"
#include "pack.h"
#include "kui/boot_image.h"
#include "kui/media.h"

struct kui_boot_hooks {
    kui_log_fn log;
    kui_cancel_fn cancelled;
    /* After each piece of a file; may be NULL. */
    void (*progress)(unsigned transport, const char *path, uint32_t done, uint32_t total);
    /* A file that could not be started, and why; may be NULL. */
    void (*file)(unsigned transport, const char *path, enum kui_boot_fault fault);
};
/* The files to try, in order, each with the kind of program its name
 * stands for; `main` is the one a card without any of them is said to
 * lack. The first `optional` files are tried in passing: whatever is wrong
 * with one of them costs a log line and nothing else. */
#define KUI_BOOT_FILES 4u
struct kui_boot_files {
    const char *path[KUI_BOOT_FILES];
    unsigned main;
    uint8_t role[KUI_BOOT_FILES];
    unsigned optional;
    /* The path is a pack (2.9), and this is the file wanted inside it. */
    const char *inside[KUI_BOOT_FILES];
    /* Only which build stands there: the file's header, nothing kept. */
    bool header_only;
};
bool kui_boot_files_for(enum kui_boot_mode mode, struct kui_boot_files *files);
/* Puts the takeover file (2.8) before the others. False: no room. */
bool kui_boot_files_takeover(struct kui_boot_files *files, const char *path);
struct kui_boot_loaded {
    void *allocation;           /* free() */
    uint8_t *payload;           /* at a multiple of four */
    struct kui_boot_header header;
    const char *path;           /* the file loaded, or the one the fault is about */
    enum kui_boot_role role;    /* what was loaded */
    struct kui_boot_origin *origin;     /* its record in the loaded copy; NULL for K-UI */
    struct kui_pack_info pack;          /* what the pack says of itself, when it came from one */
};
void kui_boot_loaded_free(struct kui_boot_loaded *image);
const char *kui_boot_fault_name(enum kui_boot_fault fault);

/* One card, already open for reading and staying open for the call: choose
 * its volume as version 4 does, then read and check the mode's files in
 * order until one is whole. Mounts and the media view are released before
 * the return. Success owns out->allocation; a fault leaves none. */
enum kui_boot_fault kui_boot_load_volume(const struct kui_media_ops *raw, unsigned transport,
    enum kui_boot_mode mode, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks);
enum kui_boot_fault kui_boot_load_files(const struct kui_media_ops *raw, unsigned transport,
    const struct kui_boot_files *files, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks);

/* One program out of a pack that is open: the disc's. A copy that cannot be
 * read or is wrong is passed over for the other one. transport: the port to
 * tell the program, AUTO for none. */
enum kui_boot_fault kui_boot_load_pack(struct kui_pack *pack, const char *name, enum kui_boot_role role,
    unsigned transport, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks);

/* The console part (session.c): every port in turn. */
enum kui_boot_fault kui_boot_load(unsigned transport_filter, const struct kui_boot_files *files,
    const struct kui_boot_hooks *hooks, struct kui_boot_loaded *out, unsigned *transport);
/* The fault drill of the rehearsal page: the next call of kui_boot_load()
 * has one fault planted in what the card port hands the loader, 300 KiB
 * into a session, which lies inside a program file. Set
 * from that page only; every call of kui_boot_load() ends with none. */
enum kui_boot_plant {
    KUI_BOOT_PLANT_NONE,
    KUI_BOOT_PLANT_READ_ONCE,   /* that read fails in one session */
    KUI_BOOT_PLANT_READ_TWICE,  /* and in the next one too */
    KUI_BOOT_PLANT_WRONG_BIT,   /* that read succeeds with one bit changed */
};
void kui_boot_plant(enum kui_boot_plant what);
/* How often the last kui_boot_load() started a card again after a failed read. */
unsigned kui_boot_restarts(void);
/* Diagnostics: every program file of every port asked for, read with all
 * checks and timed; nothing is kept or started. False: halted. */
bool kui_boot_check_card(unsigned transport_filter, const struct kui_boot_hooks *hooks);
/* Hands over, or returns ADDRESS with the image freed. */
enum kui_boot_fault kui_boot_hand_over(struct kui_boot_loaded *image, kui_log_fn log);
#endif
