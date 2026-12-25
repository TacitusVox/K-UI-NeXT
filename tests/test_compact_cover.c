/* SPDX-License-Identifier: GPL-3.0-only */
/* Exercise the verifier at real KCT1 plane boundaries, including the two
 * shared by adjacent planes in the middle of a single card transfer. */
#include "kui/compact_cover.h"
#include "kui/hash.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint8_t cover[KUI_COMPACT_COVER_BYTES], expected[32];
static bool low_memory, fail_seek;
static unsigned reads, bad_read, short_read, polls, cancel_poll, cancel_read;
static void *scratch;

void *__real_aligned_alloc(size_t alignment,size_t bytes);
void __real_free(void *p);
void *__wrap_aligned_alloc(size_t alignment,size_t bytes) {
    assert(!scratch && alignment == 32 && bytes == 8192);
    if(low_memory) return NULL;
    scratch = __real_aligned_alloc(alignment,bytes);
    assert(scratch);
    return scratch;
}
void __wrap_free(void *p) {
    assert(scratch && p == scratch);
    scratch = NULL;
    __real_free(p);
}
FRESULT f_lseek(FIL *file,FSIZE_t offset) {
    assert(!offset);
    file->fptr = offset;
    return fail_seek ? FR_DISK_ERR : FR_OK;
}
FRESULT f_read(FIL *file,void *out,UINT n,UINT *got) {
    unsigned left = sizeof(cover) - f_tell(file);
    unsigned limit = low_memory ? 2048 : 8192;
    assert(f_tell(file)%512 == 0 && (uintptr_t)out%32 == 0);
    assert(low_memory ? !scratch : out == scratch);
    assert(n && n == (left < limit ? left : limit));
    ++reads;
    if(reads == bad_read) return FR_DISK_ERR;
    if(reads == short_read) --n;
    memcpy(out,cover+f_tell(file),n);
    file->fptr += n;
    *got = n;
    return FR_OK;
}
static bool cancel(void) {
    ++polls;
    return polls == cancel_poll || (cancel_read && reads == cancel_read);
}
static void check(enum kui_compact_result want) {
    FIL file = {0};
    file.obj.objsize = sizeof(cover);
    file.fptr = 7;
    uint8_t digest[32] = {0}, unchanged[32] = {0};
    reads = polls = 0;
    assert(kui_compact_cover_verify_digest(&file,cancel,digest) == want);
    assert(!scratch && !memcmp(digest,want == KUI_COMPACT_OK ? expected : unchanged,32));
    if(want == KUI_COMPACT_OK) {
        assert(f_tell(&file) == sizeof(cover) && reads == (low_memory ? 39 : 10));
        assert(polls >= sizeof(cover)/2048);
    }
}
static void exercise(void) {
    check(KUI_COMPACT_OK);
    unsigned total = reads;
    FIL file = {0};
    file.obj.objsize = sizeof(cover)-1;
    assert(kui_compact_cover_verify(&file,NULL) == KUI_COMPACT_INVALID);
    file.obj.objsize++;
    assert(kui_compact_cover_verify(&file,NULL) == KUI_COMPACT_OK && !scratch);
    const unsigned corrupt[] = {0,4,8,12,16,8191,8192,51215,51216,72847,72848,sizeof(cover)-1};
    for(unsigned i=0; i<sizeof(corrupt)/sizeof(*corrupt); ++i) {
        cover[corrupt[i]] ^= 1;
        check(KUI_COMPACT_INVALID);
        cover[corrupt[i]] ^= 1;
    }
    fail_seek = true;
    check(KUI_COMPACT_ERROR);
    fail_seek = false;
    cancel_poll = 1;
    check(KUI_COMPACT_ERROR);
    assert(!reads);
    cancel_poll = 3;
    check(KUI_COMPACT_ERROR);
    assert(reads == 1);
    cancel_poll = 0;
    for(unsigned i=1; i<=total; ++i) {
        bad_read = i;
        check(KUI_COMPACT_ERROR);
        bad_read = 0;
        short_read = i;
        check(KUI_COMPACT_ERROR);
        short_read = 0;
        cancel_read = i;
        check(KUI_COMPACT_ERROR);
        assert(reads == i);
        cancel_read = 0;
    }
}
int main(void) {
    memcpy(cover,"KCT1",4);
    for(unsigned i=16; i<sizeof(cover); ++i) cover[i] = (uint8_t)(i ^ (i >> 8));
    const unsigned offsets[] = {16,51216,72848,sizeof(cover)};
    for(unsigned i=0; i<3; ++i) {
        uint32_t crc = kui_crc32(0,cover+offsets[i],offsets[i+1]-offsets[i]);
        for(unsigned j=0; j<4; ++j) cover[4+i*4+j] = (uint8_t)(crc >> (j*8));
    }
    struct kui_sha256 sha;
    kui_sha256_init(&sha);
    kui_sha256_update(&sha,cover,sizeof(cover));
    kui_sha256_digest(&sha,expected);
    exercise();
    low_memory = true;
    exercise();
    puts("Compact cover aligned reads, CRCs, SHA-256, fallback and interruptions passed");
    return 0;
}
