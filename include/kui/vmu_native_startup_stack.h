/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_STARTUP_STACK_H
#define KUI_VMU_NATIVE_STARTUP_STACK_H
#include "kui/retail_loader_layout.h"
/* The complete retained native reader and its private stack end below IP.
 * Original startup functions may put ordinary frames in the lower IP area;
 * Rayman's original startup reserves 16 KiB before its allocator call. Keep
 * 256 bytes above IP's lower boundary for every inherited 52-byte save frame,
 * while retaining the original upper bound at the boot VBR. No heap/SDK or
 * caller-identity check is changed by this physical stack interval. */
#define KUI_VMU_NATIVE_OWNER_STACK_LOW ((KUI_RETAIL_IP_ADDRESS & 0x1fffffff) + 0x100)
#define KUI_VMU_NATIVE_OWNER_STACK_HIGH (KUI_RETAIL_BOOT_VBR & 0x1fffffff)
/* docs/cdda-unreal-stack.md: the top window, used only with the CD music
 * reader's KUI_NATIVE_TOP_STACK. A game may move its whole stack to the top
 * of RAM before its first heap call (Unreal Tournament). Nothing of the
 * reader is above the relay stack's top at that call; the same 256 bytes
 * keep the hook's 52-byte save frame above it. Physical addresses. */
#define KUI_VMU_NATIVE_TOP_STACK_LOW ((KUI_RETAIL_STAGE_STACK & 0x1fffffff) + 0x100)
#define KUI_VMU_NATIVE_TOP_STACK_HIGH (KUI_RETAIL_RAM_END & 0x1fffffff)
#endif
