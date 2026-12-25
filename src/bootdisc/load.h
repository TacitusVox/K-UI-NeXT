/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_LOAD_H
#define KUI_BOOTDISC_LOAD_H
#include "check.h"
#include "kui/boot_image.h"
#include "kui/media.h"

struct kui_boot_hooks {
    kui_log_fn log;
    kui_cancel_fn cancelled;
    /* After each piece of a file; may be NULL. */
    void (*progress)(const char *path, uint32_t done, uint32_t total);
};
struct kui_boot_loaded {
    void *allocation;           /* free() */
    uint8_t *payload;           /* at a multiple of four */
    struct kui_boot_header header;
    const char *path;           /* the file loaded, or the one the fault is about */
};
void kui_boot_loaded_free(struct kui_boot_loaded *image);
const char *kui_boot_fault_name(enum kui_boot_fault fault);

/* One card, already open for reading and staying open for the call: choose
 * its volume as version 4 does, then read and check the mode's files in
 * order until one is whole. Mounts and the media view are released before
 * the return. Success owns out->allocation; a fault leaves none. */
enum kui_boot_fault kui_boot_load_volume(const struct kui_media_ops *raw, unsigned transport,
    enum kui_boot_mode mode, struct kui_boot_loaded *out, const struct kui_boot_hooks *hooks);

/* The console part (session.c): every port in turn. */
enum kui_boot_fault kui_boot_load(unsigned transport_filter, enum kui_boot_mode mode,
    const struct kui_boot_hooks *hooks, struct kui_boot_loaded *out, unsigned *transport);
/* Hands over, or returns ADDRESS with the image freed. */
enum kui_boot_fault kui_boot_hand_over(struct kui_boot_loaded *image, kui_log_fn log);
#endif
