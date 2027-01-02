/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SECTOR_CODECS_H
#define KUI_SECTOR_CODECS_H
/* Candidate formats for compressed game sectors, one 2,048-byte sector at a
 * time. Only the timing program (docs/sector-pack-times.md) links these.
 *
 * Packers return the packed size, at most KUI_SECTOR_PACK_BYTES, or 0 when
 * the sector did not shrink. Unpackers return the bytes written, or a
 * negative number for a damaged block. They never write outside OUT and read
 * at most one byte past the input. The LZO fast one trusts its input. */
#include <stdbool.h>
#include <stdint.h>

#define KUI_SECTOR_BYTES 2048u
#define KUI_SECTOR_PACK_BYTES 2560u    /* LZO may grow a sector to 2,243 */

int kui_lz4_pack(const uint8_t *in,uint8_t *out);
int kui_lz4_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room);

/* A block in the manner of ZX0: interlaced Elias gamma numbers, a repeated
 * offset and whole-byte literals. */
int kui_zx_pack(const uint8_t *in,uint8_t *out);
int kui_zx_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room);

#define KUI_LZO_WORK_BYTES (16384u*sizeof(void *))
bool kui_lzo_start(void);
int kui_lzo_pack(const uint8_t *in,uint8_t *out,void *work);
int kui_lzo_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room);
int kui_lzo_unpack_fast(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room);
#endif
