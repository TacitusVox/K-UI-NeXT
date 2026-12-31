/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include <stddef.h>
struct qvu_edit { uint32_t offset, length; };
struct qvu_guard { uint32_t offset, before; };
#include "qvu_plan.h"
struct qvu_binding {
    uint32_t lba, mode, movie_bytes;
    uint32_t after[QVU_GUARDS];
    uint8_t code[QVU_SIZE];
    uint32_t crc;
};
/* Top 64 KiB below the verified CE RAM end, external Quartz only.
 * No reservation for ROM installs, other players or the standard reader. */
#define QVU_BEGIN       0x8cfc0000u
#define QVU_BIND_ADDR   0x8cfc2000u
#define QVU_STATE_ADDR  0x8cfc2c80u
#define QVU_UNDO_ADDR   0x8cfc3000u
#define QVU_END         0x8cfd0000u
_Static_assert(QVU_BIND_ADDR+sizeof(struct qvu_binding)<=QVU_STATE_ADDR,"binding overlaps state");
_Static_assert(QVU_STATE_ADDR+4u<=QVU_UNDO_ADDR,"state overlaps undo");
_Static_assert(offsetof(struct qvu_binding,crc)==sizeof(struct qvu_binding)-4u,"uncovered padding");
