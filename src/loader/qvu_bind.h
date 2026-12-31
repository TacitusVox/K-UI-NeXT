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
#if KUI_CE_CDDA_QUARTZ
#if KUI_CE_CDDA_COMPACT
#define QVU_SFD1 0x53464431u
#define QVU_SFD_BYTES 786944u
#endif
/* After the checked CD controller and before its map. The upper 64 KiB
 * belong to the stream worker. No piece may target the music pool. */
#if KUI_CE_CDDA_COMPACT
#define QVU_RAM_LIMIT   0x8cf90000u
#else
#define QVU_RAM_LIMIT   0x8cf50000u
#endif
#define QVU_BEGIN       0x8cfba000u
#define QVU_BIND_ADDR   0x8cfbc000u
#define QVU_STATE_ADDR  0x8cfbcc80u
#define QVU_UNDO_ADDR   0x8cfbd000u
#define QVU_SPACE_END   0x8cfbe000u
#else
#define QVU_RAM_LIMIT   QVU_BEGIN
#define QVU_SPACE_END   QVU_END
/* Top 64 KiB below the verified CE RAM end, external Quartz only.
 * No reservation for ROM installs, other players or the standard reader. */
#define QVU_BEGIN       0x8cfc0000u
#define QVU_BIND_ADDR   0x8cfc2000u
#define QVU_STATE_ADDR  0x8cfc2c80u
#define QVU_UNDO_ADDR   0x8cfc3000u
#endif
#define QVU_END         0x8cfd0000u
_Static_assert(QVU_BIND_ADDR+sizeof(struct qvu_binding)<=QVU_STATE_ADDR,"binding overlaps state");
_Static_assert(QVU_STATE_ADDR+4u<=QVU_UNDO_ADDR,"state overlaps undo");
_Static_assert(offsetof(struct qvu_binding,crc)==sizeof(struct qvu_binding)-4u,"uncovered padding");
