/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MUSIC_ADPCM_H
#define KUI_MUSIC_ADPCM_H
#include "kui/core.h"
#include "kui/music.h"
#include "kui/wav.h"

/* Only the six packaged Yamaha WAVE files use this path. The per-slot CRC
 * covers the fixed 58-byte header, sample count and complete loop including
 * the predictor reset. Never feed an arbitrary WAV to the ADPCM channel.
 * Pins match resources/music/manifest.json in menu rotation order. */
#define AICA_WAVE_HEADER 58u
static const struct {uint32_t bytes,crc32;} aica_tracks[KUI_MUSIC_TRACKS]={
    {264658u,0xf83c4c51u}, /* After Hours */
    {211738u,0xc378f4adu}, /* Neon Circuit */
    {264658u,0x3c526648u}, /* Orbital Drift */
    {192494u,0x9b0fd9e1u}, /* Midnight Vector */
    {235258u,0xa5f52892u}, /* Chrome Horizon */
    {661558u,0x1f60c960u}, /* Harbor Lights */
};

static bool aica_track(unsigned index,size_t size,uint32_t crc,struct kui_wav *out) {
    if(index>=KUI_MUSIC_TRACKS || size<=AICA_WAVE_HEADER ||
       size!=aica_tracks[index].bytes || crc!=aica_tracks[index].crc32) return false;
    *out=(struct kui_wav){.offset=AICA_WAVE_HEADER,.bytes=size-AICA_WAVE_HEADER,
        .rate=22050,.channels=1,.frame_bytes=1}; /* two samples per byte */
    return true;
}
#endif
