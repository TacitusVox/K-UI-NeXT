/* SPDX-License-Identifier: GPL-3.0-only */
/* The boot programs play no sound and leave their picture standing for the
 * program they start. So they do without the library's clearing of 2 MiB of
 * sound memory and 8 MiB of video memory, at their own start and again at
 * the hand-over: 0.38 s each time on the console (25 December 2026). Every
 * program they start is a KallistiOS program that runs its own full start.
 * Linked with --wrap (config/boot5.mk); the library itself is not changed. */
#include <arch/arch.h>
#include <dc/g2bus.h>
#include <dc/pvr.h>
#include <dc/spu.h>
#include <dc/sq.h>
#include <dc/video.h>

/* Set from the rehearsal page only: the hand-over as today's disc makes it. */
bool kui_boot5_library_shutdown;
int __real_spu_shutdown(void);
void __real_vid_shutdown(void);

/* The library's first two steps and no more: the sound memory mode, then
 * the sound processor stopped and all 64 channels silent. */
int __wrap_spu_init(void) {
    g2_write_32(0xa0702800u,hardware_sys_mode(NULL)==HW_TYPE_RETAIL?0u:1u<<9);
    spu_disable();
    return 0;
}

/* One frame, the one the mode about to be set shows first, instead of all
 * video memory; cleared before the mode so that nothing old is shown. */
void __wrap_vid_init(int disp_mode,vid_pixel_mode_t pixel_mode) {
    sq_clr((void *)PVR_RAM_BASE,640u*480u*2u);
    vid_set_mode(disp_mode,pixel_mode);
}

int __wrap_spu_shutdown(void) {
    if(kui_boot5_library_shutdown) return __real_spu_shutdown();
    spu_disable();
    return 0;
}

/* The picture stays up until the next program sets its own mode. */
void __wrap_vid_shutdown(void) {
    if(kui_boot5_library_shutdown) __real_vid_shutdown();
}
