/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_STOP_STEP_H
#define KUI_NATIVE_STOP_STEP_H

/* docs/cdda-deep-fighter-diag-a-spec.md (Deep Fighter diag A): when a read
 * of the disc image ends with KUI_GD_ERROR_IO, the standalone reader keeps
 * one word, STEP, naming the step that ended it, and its GD STOP page shows
 * STEP and the card stream's totals. Standalone native reader only. */
#include "kui/toy_test_build.h"
#ifndef KUI_NATIVE_STOP_STEP
#define KUI_NATIVE_STOP_STEP 0
#endif
#if KUI_NATIVE_STOP_STEP != 0 && KUI_NATIVE_STOP_STEP != 1
#error "KUI_NATIVE_STOP_STEP must be 0 or 1"
#endif
#if KUI_NATIVE_STOP_STEP && !defined(KUI_RETAIL_ASYNC_TEST) && \
    (!defined(KUI_RETAIL_ASYNC) || !defined(KUI_RETAIL_GD_ASYNC) || defined(KUI_RETAIL_CE) || \
     !KUI_NATIVE_STANDALONE_READER || !KUI_NATIVE_STANDALONE_STRUCTURAL || \
     !KUI_NATIVE_STANDALONE_MAP128 || !KUI_NATIVE_STREAM_REPORT || \
     KUI_VMU_NATIVE_BACKGROUND || KUI_NATIVE_STANDALONE_FOREGROUND || \
     KUI_NATIVE_RAM_MAP || KUI_NATIVE_OCRAM_BOOTSTRAP || KUI_TOY_TEST_BUILD || \
     KUI_NATIVE_GD_DMA_STREAM || KUI_NATIVE_GD_LEGACY_STREAM || KUI_NATIVE_GD_VRAM_DMA || \
     KUI_RETAIL_GD_REJECTION_DETAILS || KUI_NATIVE_GD_SOUND_READ)
#error "The stop step page is for the standalone native reader only"
#endif
/* STEP's S digit (bits 4-7); R (bits 0-3) is the step's result. */
#define KUI_STOP_STEP_OPEN    0x10u
#define KUI_STOP_STEP_LOCATE  0x20u
#define KUI_STOP_STEP_FAILURE 0x30u
#define KUI_STOP_STEP_FEED    0x40u

#endif
