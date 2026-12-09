/* SPDX-License-Identifier: GPL-3.0-only */
/* Room estimate: the stage's restart pre-arm today (family 6, entry 3) and generalized to the study's
 * restart families (19: entry 2; 20: entry 3). Mocked externals; only the function's own size matters. */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
extern struct kui_vmu_native_exit native_exits;
extern uint16_t persistent_exit_windows[4][6];
extern bool kui_vmu_native_patch_encode(uint32_t,uint32_t,uint16_t *);
extern void readonly_patch_entry(uint32_t,uint32_t);
#define NATIVE_LOW_RETURN_HOOK 0x8c004000u
#ifndef GENERAL
bool __attribute__((noipa)) native_crt_bootstrap_prearm(void) {
    if(native_exits.family!=KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP) return true;
    if(!kui_vmu_native_exit_shape_valid(&native_exits) || native_exits.image_bytes<12u)
        return false;
    uint32_t entry=native_exits.entries[3];
#else
bool __attribute__((noipa)) native_crt_bootstrap_prearm(void) {
    unsigned index=native_exits.family==KUI_VMU_NATIVE_EXIT_PAIR_RESTART?2u:3u;
    if(native_exits.family!=KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP &&
       native_exits.family!=KUI_VMU_NATIVE_EXIT_PAIR_RESTART &&
       native_exits.family!=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART) return true;
    if(!kui_vmu_native_exit_shape_valid(&native_exits) || native_exits.image_bytes<12u)
        return false;
    uint32_t entry=native_exits.entries[index];
#endif
    uint32_t at=entry&UINT32_C(0x1fffffff),begin=native_exits.load&UINT32_C(0x1fffffff);
    uint16_t patch[6];
#ifndef GENERAL
    if(at<begin || at-begin>native_exits.image_bytes-12u ||
       !kui_vmu_native_patch_encode(entry,NATIVE_LOW_RETURN_HOOK,patch) ||
       memcmp((const void *)(uintptr_t)entry,persistent_exit_windows[3],sizeof(patch))) return false;
    readonly_patch_entry(entry,NATIVE_LOW_RETURN_HOOK);
    if(memcmp((const void *)(uintptr_t)entry,patch,sizeof(patch))) return false;
    memcpy(persistent_exit_windows[3],patch,sizeof(patch));
#else
    if(at<begin || at-begin>native_exits.image_bytes-12u ||
       !kui_vmu_native_patch_encode(entry,NATIVE_LOW_RETURN_HOOK,patch) ||
       memcmp((const void *)(uintptr_t)entry,persistent_exit_windows[index],sizeof(patch))) return false;
    readonly_patch_entry(entry,NATIVE_LOW_RETURN_HOOK);
    if(memcmp((const void *)(uintptr_t)entry,patch,sizeof(patch))) return false;
    memcpy(persistent_exit_windows[index],patch,sizeof(patch));
#endif
    return true;
}
