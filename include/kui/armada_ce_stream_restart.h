/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_STREAM_RESTART_H
#define KUI_ARMADA_CE_STREAM_RESTART_H

/* The game's sound restart under the CD music player (docs/wince-sound-restart.md).
 *
 * A game that changes its sound set may close every sound user it has, open
 * them again and load the next set. SNDCORE counts its users: at none it shuts
 * down and the next user gets an empty sound memory, so such a game never frees
 * its old banks. The music player holds the game's DirectSound device, SNDCORE
 * keeps that one user, and the old banks stay until the next set is refused.
 *
 * While the player holds the device, the device's method table is therefore a
 * copy with two methods wrapped: AddRef, which is how DirectSoundCreate hands
 * out the device that already exists, and Release. The game's threads run in
 * user mode, so the copy and the way into both wrappers lie in the page that
 * Windows CE gave the player's thread, never in K-UI's own memory
 * (kui_armada_ce_stream_native_table).
 * Whenever only the player still holds the device and SNDCORE has no other
 * user, which is exactly when SNDCORE would have shut down, every piece of its
 * sound memory that is not the device's own is freed through its own method.
 * No instruction of the game or of Windows CE changes, and the music plays on. */
#include "kui/armada_ce_excerpt.h"
#include <stdbool.h>
#include <stdint.h>

#if !defined(KUI_ARMADA_CE_STREAM_RESTART)
#define KUI_ARMADA_CE_STREAM_RESTART 0
#endif
#if KUI_ARMADA_CE_STREAM_RESTART != 0 && KUI_ARMADA_CE_STREAM_RESTART != 1
#error "The sound restart switch must be zero or one"
#endif

struct kui_armada_ce_stream_native;
struct kui_armada_ce_stream_restart_counts {
    uint32_t restarts; /* Times the abandoned sound memory was freed. */
    uint32_t pieces;   /* Pieces freed in all. */
    uint32_t refused;  /* Times the sound memory's list could not be followed. */
};

/* The player's own thread, in the game's process, with the player's AddRef
 * done and its buffer not yet made. False changes nothing: the device keeps
 * its table and the player runs as it did. */
bool kui_armada_ce_stream_restart_install(
    const struct kui_armada_ce_excerpt_binding *binding,uint32_t sndcore_base,
    struct kui_armada_ce_stream_native *native);
/* The player's buffer exists and holds the device as well. */
void kui_armada_ce_stream_restart_buffer(uint32_t buffer);
/* Every visit of the player's thread: the game closed its last sound user
 * without a call of the device (MIDI after DirectSound). */
void kui_armada_ce_stream_restart_visit(void);
/* The table in the device's first word and the word it replaced; zero until
 * the installation. */
uint32_t kui_armada_ce_stream_restart_table(void);
uint32_t kui_armada_ce_stream_restart_original(void);
void kui_armada_ce_stream_restart_counts(struct kui_armada_ce_stream_restart_counts *out);
/* SNDCORE's base in the binding the player runs on (armada_ce_excerpt_entry.c). */
uint32_t kui_armada_ce_stream_sndcore_base(void);

#endif
