/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_RETAIL_NATIVE_DISC_H
#define KUI_RETAIL_NATIVE_DISC_H

/* BIOS system E0 function 2 checks whether the boot disc is unchanged.
 * Native games must check the selected image instead of the physical drive,
 * which may hold K-UI's boot disc. Ordinary profiles keep an immutable image
 * and return zero. The optional native session-control profile reports its
 * independently modelled lid/change cycle and acknowledges a newly mounted
 * image only after that complete transition.
 * Keep it separate from CE's existing entry and the Toy pilot experiments. */
#ifndef KUI_RETAIL_NATIVE_DISC_CHECK
#define KUI_RETAIL_NATIVE_DISC_CHECK 0
#endif
#if KUI_RETAIL_NATIVE_DISC_CHECK != 0 && KUI_RETAIL_NATIVE_DISC_CHECK != 1
#error "KUI_RETAIL_NATIVE_DISC_CHECK must be 0 or 1"
#endif
#if KUI_RETAIL_NATIVE_DISC_CHECK && (defined(KUI_RETAIL_CE) || (KUI_RETAIL_TOY_PILOT && !KUI_RETAIL_MDK2_CDDA))
#error "Native disc check is restricted to native general readers"
#endif

/* docs/cdda-deep-fighter-fix-a-spec.md: the function 2 answer also leaves
 * the booted disc's header at 8C008100. The standalone reader, and the SDK
 * low reader of a dual reader (docs/cdda-deep-fighter-build.md). */
#ifndef KUI_RETAIL_NATIVE_DISC_HEADER
#define KUI_RETAIL_NATIVE_DISC_HEADER 0
#endif
#if KUI_RETAIL_NATIVE_DISC_HEADER != 0 && KUI_RETAIL_NATIVE_DISC_HEADER != 1
#error "KUI_RETAIL_NATIVE_DISC_HEADER must be 0 or 1"
#endif
#if KUI_RETAIL_NATIVE_DISC_HEADER && (!KUI_RETAIL_NATIVE_DISC_CHECK || \
    !KUI_RETAIL_LOW_RESIDENT || \
    !(KUI_NATIVE_STANDALONE_READER || (KUI_NATIVE_DUAL_READERS && KUI_RETAIL_NATIVE_HYBRID)) || \
    defined(KUI_RETAIL_CE) || KUI_NATIVE_SESSION_CONTROLS || \
    KUI_SMASH_NATIVE_MENU || KUI_SMASH_CE_CHILD || KUI_VC2_VMU_LATE)
#error "The disc header answer is for the standalone and the SDK low native reader only"
#endif

#endif
