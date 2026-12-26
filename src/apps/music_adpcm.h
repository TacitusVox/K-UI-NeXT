/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MUSIC_ADPCM_H
#define KUI_MUSIC_ADPCM_H
#include "kui/core.h"
#include "kui/music.h"
#include "kui/wav.h"

/* Only the packaged Yamaha WAVE files use this path. The per-slot CRC
 * covers the fixed 58-byte header, sample count and complete loop including
 * the predictor reset. Never feed an arbitrary WAV to the ADPCM channel.
 * Pins match resources/music/manifest.json in menu rotation order. pad: a
 * song with an odd number of sample bytes ends in one RIFF pad byte, which
 * is in the file's size and checksum and is not played. */
#define AICA_WAVE_HEADER 58u
static const struct {uint32_t bytes,crc32,pad;} aica_tracks[KUI_MUSIC_TRACKS]={
    {264658u,0xf83c4c51u,0u}, /* After Hours */
    {211738u,0xc378f4adu,0u}, /* Neon Circuit */
    {264658u,0x3c526648u,0u}, /* Orbital Drift */
    {192494u,0x9b0fd9e1u,0u}, /* Midnight Vector */
    {235258u,0xa5f52892u,0u}, /* Chrome Horizon */
    {661558u,0x1f60c960u,0u}, /* Harbor Lights */
    {1323058u,0x2b77ec7eu,0u}, /* Midnight Express */
    {1212808u,0xb7f2ed0cu,0u}, /* Shibuya Rain */
    {1157682u,0xb5788c0eu,0u}, /* Electric Summer */
    {1323058u,0xea02a4c3u,0u}, /* Last Train Home */
    {1488434u,0xfc2712a0u,0u}, /* Satellite Dreams */
    {1267934u,0x3cb01008u,0u}, /* Neon Coast */
    {1102558u,0xbdd89f1eu,0u}, /* Circuit Breaker */
    {1433308u,0x9203b1cau,0u}, /* Blue Hour */
    {1422284u,0xb46a08adu,1u}, /* Breakwater */
    {1411258u,0x7c69f62eu,0u}, /* Player Two */
    {1378184u,0x746f2101u,1u}, /* Rain Check */
    {1598684u,0x6d2e4a69u,0u}, /* Afterimage */
    {1664834u,0xcbf183ecu,0u}, /* Daybreak Run */
    {1532534u,0xcdaf5b9du,0u}, /* Glass Elevator */
};

static bool aica_track(unsigned index,size_t size,uint32_t crc,struct kui_wav *out) {
    if(index>=KUI_MUSIC_TRACKS || size<=AICA_WAVE_HEADER ||
       size!=aica_tracks[index].bytes || crc!=aica_tracks[index].crc32) return false;
    *out=(struct kui_wav){.offset=AICA_WAVE_HEADER,.bytes=size-AICA_WAVE_HEADER-aica_tracks[index].pad,
        .rate=22050,.channels=1,.frame_bytes=1}; /* two samples per byte */
    return true;
}
#endif
