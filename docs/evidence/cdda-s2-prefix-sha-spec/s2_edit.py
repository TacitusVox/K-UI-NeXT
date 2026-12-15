# S2 prototype edits (docs/cdda-s2-prefix-sha-spec.md 3), applied by text to a tree at 04cab01c, with or without S3's.
import sys, os
os.chdir(sys.argv[1])
def sub(path, old, new):
    s = open(path).read(); assert s.count(old) == 1, (path, old[:70], s.count(old)); open(path, 'w').write(s.replace(old, new))
M = 'defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS'
sub('include/kui/vmu_native_heap.h',
'''bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,size_t *out);
''', '''#if %s
/* docs/cdda-s2-prefix-sha-spec.md 3.2: the same answer, with the prefix's
 * SHA-256 resumed from the whole-file pass's 64 KiB states (marks, made
 * from this image by kui_sha256_prefix_hash). */
struct kui_sha256_prefix;
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,
    const struct kui_sha256_prefix *marks,size_t *out);
#else
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,size_t *out);
#endif
''' % M)
sub('src/core/vmu_native_heap.c', '''#include "kui/vmu_native_program.h"
#endif
''', '''#include "kui/vmu_native_program.h"
#endif
#if %s && !(defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL)
#error "S2 takes a zero-tail row's prefix SHA-256 from the marks (docs/cdda-s2-prefix-sha-spec.md 3.2)"
#endif
''' % M)
sub('src/core/vmu_native_heap.c',
'''static bool start_row_extent(const struct start_row *row,const void *image,size_t n,uint32_t load) {
    if(!row->whole || row->whole!=n || row->bytes>=n ||
       phys(load)+row->bytes!=phys(row->begin) ||
       !kui_vmu_native_program_zero_tail(image,n,load,row->bytes)) return false;
    uint8_t digest[32];struct kui_sha256 s;
    kui_sha256_init(&s);kui_sha256_update(&s,image,row->bytes);kui_sha256_digest(&s,digest);
    return !memcmp(digest,row->sha256,32u);
}
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load,size_t *out) {
    if(!image || !out || n>UINT32_MAX) return false;
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_row_extent(&start_rows[i],image,n,load)) {*out=start_rows[i].bytes;return true;}
    return false;
}''',
'''#if %s
/* docs/cdda-s2-prefix-sha-spec.md 3.2: the prefix's SHA-256 resumes from the
 * whole-file pass's nearest 64 KiB state at or below the prefix. */
#include "kui/sha256_prefix.h"
#define START_ROW_MARKS(x) ,x
#else
#define START_ROW_MARKS(x)
#endif
static bool start_row_extent(const struct start_row *row,const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks)) {
    if(!row->whole || row->whole!=n || row->bytes>=n ||
       phys(load)+row->bytes!=phys(row->begin) ||
       !kui_vmu_native_program_zero_tail(image,n,load,row->bytes)) return false;
#if %s
    uint8_t digest[32];
    if(!kui_sha256_prefix_digest(marks,image,row->bytes,digest,NULL)) return false;
#else
    uint8_t digest[32];struct kui_sha256 s;
    kui_sha256_init(&s);kui_sha256_update(&s,image,row->bytes);kui_sha256_digest(&s,digest);
#endif
    return !memcmp(digest,row->sha256,32u);
}
bool kui_vmu_native_heap_start_row_extent(const void *image,size_t n,uint32_t load
    START_ROW_MARKS(const struct kui_sha256_prefix *marks),size_t *out) {
    if(!image || !out || n>UINT32_MAX) return false;
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_row_extent(&start_rows[i],image,n,load START_ROW_MARKS(marks))) {*out=start_rows[i].bytes;return true;}
    return false;
}
#undef START_ROW_MARKS''' % (M, M))
sub('src/apps/games_native_cache.inc',
'''        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&cut)) {''',
'''#if %s
        /* docs/cdda-s2-prefix-sha-spec.md 3.3: the prefix's SHA-256 from
         * the marks of the pass above, at most 64 KiB more. */
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&image_marks,&cut)) {
#else
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&cut)) {
#endif''' % M)
sub('tests/test_games_native_cache.c',
'''static bool fixture_start_row_extent(const void *image,size_t n,uint32_t address,size_t *out) {
    ++io.zero_tail_lookups;
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_extent(image,n,address,out);''',
'''#if %s
static bool fixture_start_row_extent(const void *image,size_t n,uint32_t address,
    const struct kui_sha256_prefix *marks,size_t *out) {
    ++io.zero_tail_lookups;
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_extent(image,n,address,marks,out);
    (void)marks;
#else
static bool fixture_start_row_extent(const void *image,size_t n,uint32_t address,size_t *out) {
    ++io.zero_tail_lookups;
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_extent(image,n,address,out);
#endif''' % M)
sub('Makefile.dc',
'''build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1
''',
'''build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1
# S2 (docs/cdda-s2-prefix-sha-spec.md 3.4): a zero-tail row's prefix SHA-256
# from the whole-file pass's 64 KiB states. GUI_ZERO_TAIL_MARKS=0 builds the
# K-UI without it (the switch-off check).
GUI_ZERO_TAIL_MARKS ?= 1
ifeq ($(GUI_ZERO_TAIL_MARKS),1)
GUI_ZERO_TAIL_MARKS_OBJECTS := build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o
$(GUI_ZERO_TAIL_MARKS_OBJECTS): CPPFLAGS += -DKUI_NATIVE_ZERO_TAIL_MARKS=1
else ifneq ($(GUI_ZERO_TAIL_MARKS),0)
$(error GUI_ZERO_TAIL_MARKS is 0 or 1)
endif
''')
