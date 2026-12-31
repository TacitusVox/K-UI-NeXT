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
/* In the diagnostic reservation after helper, before the rollback area. */
#define QVU_BIND_ADDR 0x8cfc3c00u
_Static_assert(QVU_BIND_ADDR+sizeof(struct qvu_binding)<=0x8cfc9400u,"binding overlaps undo");
_Static_assert(offsetof(struct qvu_binding,crc)==sizeof(struct qvu_binding)-4u,"uncovered padding");
