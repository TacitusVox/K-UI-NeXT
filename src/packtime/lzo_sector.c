/* SPDX-License-Identifier: GPL-3.0-only */
#include "sector_codecs.h"
#include "minilzo.h"

_Static_assert(LZO1X_1_MEM_COMPRESS<=KUI_LZO_WORK_BYTES,"LZO work memory");

bool kui_lzo_start(void) {return lzo_init()==LZO_E_OK;}
int kui_lzo_pack(const uint8_t *in,uint8_t *out,void *work) {
    lzo_uint size=KUI_SECTOR_PACK_BYTES;
    if(lzo1x_1_compress(in,KUI_SECTOR_BYTES,out,&size,work)!=LZO_E_OK) return -1;
    return size<KUI_SECTOR_BYTES?(int)size:0;
}
int kui_lzo_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room) {
    lzo_uint size=room;
    return lzo1x_decompress_safe(in,bytes,out,&size,NULL)==LZO_E_OK?(int)size:-1;
}
int kui_lzo_unpack_fast(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room) {
    lzo_uint size=room;
    return lzo1x_decompress(in,bytes,out,&size,NULL)==LZO_E_OK?(int)size:-1;
}
