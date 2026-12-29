/* SPDX-License-Identifier: GPL-3.0-only */
/* Boot disc 5's use of the drive (src/bootdisc/disc_pack.c). The drive here
 * keeps the console's rule of 26 December 2026: after a read it is playing, and
 * a CD that plays is refused until it was stopped (tests/test_disc.c,
 * launch-ready-cd-playing). */
#include "../src/bootdisc/disc_pack.h"
#include "platform.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static bool playing, reset_required;
static unsigned stops, readies, refused;
uint64_t timer_us_gettime64(void) { return 0; }
bool kui_disc_reset_required(void) { return reset_required; }
bool kui_disc_stop(void) { assert(!reset_required); stops++; playing = false; return true; }
bool kui_disc_measure_begin(void) { return true; }
bool kui_disc_measure_read(uint32_t fad, unsigned sectors, void *out) {
    (void)fad;
    playing = true;
    memset(out, 0, sectors * 2048u);
    return true;
}
enum kui_disc_launch_prepare_result kui_disc_prepare_launch(struct kui_toc sessions[2], bool *is_cd, kui_cancel_fn cancel) {
    (void)cancel;
    readies++;
    if(playing) { refused++; return KUI_DISC_LAUNCH_IO_FAILED; }
    memset(sessions, 0, 2u * sizeof(*sessions));
    sessions[0].count = 1;
    sessions[0].tracks[0] = (struct kui_track){.number = 2, .control = 4, .start = 11852, .end = 78951};
    *is_cd = true;
    return KUI_DISC_LAUNCH_PREPARED;
}
static bool never(void) { return false; }
static void quiet(const char *format, ...) { (void)format; }

int main(void) {
    struct kui_disc_place place;
    static struct kui_pack pack;
    /* A first use needs no stop. */
    assert(!kui_boot_disc_ready(&place, never) && place.track == 11852u && !stops);
    /* The check, again and again without leaving the page: the copies and the
     * folder are read, then the drive is asked for once more. */
    for(unsigned i = 1; i <= 3; i++) {
        (void)kui_boot_disc_copies(&place, quiet, never);
        assert(kui_boot_disc_pack(&place, &pack) && playing);
        assert(!kui_boot_disc_ready(&place, never) && stops == i);
    }
    /* Leaving the page stops it once, not again at the next use. */
    kui_boot_disc_stop();
    assert(stops == 4 && !kui_boot_disc_ready(&place, never) && stops == 4 && !refused);
    /* A drive that needs a reset gets no command. */
    reset_required = true;
    unsigned before = readies;
    kui_boot_disc_stop();
    assert(kui_boot_disc_ready(&place, never) && readies == before && stops == 4);
    puts("PASS the drive: stopped before it is made ready again; no command after a failed one");
    return 0;
}
