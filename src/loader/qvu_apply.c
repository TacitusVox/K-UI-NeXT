/* SPDX-License-Identifier: GPL-3.0-only */
/* Isolated, pre-publication Quartz transform. No hooks or disc I/O. */
#include "qvu_apply.h"

struct qvu_edit { uint32_t offset, length; };
struct qvu_guard { uint32_t offset, before, after[3]; };
struct qvu_fix { uint16_t offset; uint8_t eu, evo; };
#include "qvu_plan.h"

enum { BLOCK = 512, FILE_BYTES = 573522 };
_Static_assert(QVU_COUNT == 39 && QVU_GUARDS == 22, "expected Quartz plan");
_Static_assert(sizeof(struct qvu_backup) == QVU_SIZE, "incorrect scratch size");
_Static_assert(sizeof(qvu_code) == QVU_SIZE, "incorrect payload size");

#ifdef QVU_HOST_TEST
#ifdef __sh__
#error Never include the host fault injector on the target
#endif
extern void qvu_fault(unsigned phase, volatile uint8_t *window,
                      volatile uint8_t *undo);
#define INJECT(p) qvu_fault((p),window,undo->data)
#else
#define INJECT(p) ((void)0)
#endif

static int address_ok(uintptr_t p, uint32_t n) {
#if defined(__sh__)
    /* One alias only, uncached P2 in 16 MiB of main RAM. */
    return p >= 0xac000000u && p <= 0xad000000u - n;
#else
    return p && p <= UINTPTR_MAX - n;
#endif
}

/* Reject missing, repeated, overlapping or out-of-range regions. Each
 * destination byte must be inside a checked block, including split rows. */
static int layout(uint32_t first, uint32_t bytes) {
    if (first > FILE_BYTES || bytes > FILE_BYTES - first) return 0;
    uint32_t previous = first;
    for (unsigned i=0; i<QVU_GUARDS; ++i) {
        const struct qvu_guard *g = &qvu_guards[i];
        if ((g->offset & (BLOCK-1)) || g->offset < previous ||
            g->offset > FILE_BYTES - BLOCK || g->before == g->after[0] ||
            g->before == g->after[1] || g->before == g->after[2]) return 0;
        previous = g->offset + BLOCK;
    }
    if (previous > first + bytes) return 0;
    previous = first;
    uint32_t used = 0;
    unsigned block = 0;
    for (unsigned i=0; i<QVU_COUNT; ++i) {
        const struct qvu_edit *e = &qvu_edits[i];
        if (((e->offset | e->length) & 1) || e->offset < previous ||
            e->offset > FILE_BYTES || !e->length || e->length > QVU_SIZE - used)
            return 0;
        used += e->length;
        previous = e->offset + e->length;
        for (uint32_t p = e->offset & ~(BLOCK-1u); p < previous; p += BLOCK) {
            while (block < QVU_GUARDS && p > qvu_guards[block].offset) ++block;
            if (block == QVU_GUARDS || p != qvu_guards[block].offset) return 0;
        }
    }
    return used == QVU_SIZE;
}

static uint32_t crc512(volatile const uint8_t *p) {
    static const uint32_t lut[16] = {
        0,0x1db71064u,0x3b6e20c8u,0x26d930acu,
        0x76dc4190u,0x6b6b51f4u,0x4db26158u,0x5005713cu,
        0xedb88320u,0xf00f9344u,0xd6d6a3e8u,0xcb61b38cu,
        0x9b64c2b0u,0x86d3d2d4u,0xa00ae278u,0xbdbdf21cu
    };
    uint32_t c = ~0u;
    for (unsigned i=0; i<BLOCK; ++i) {
        c ^= p[i];
        c = (c>>4) ^ lut[c & 15u];
        c = (c>>4) ^ lut[c & 15u];
    }
    return ~c;
}
static int guards(volatile const uint8_t *window, uint32_t first, int after) {
    for (unsigned i=0; i<QVU_GUARDS; ++i) {
        const struct qvu_guard *g = &qvu_guards[i];
        if (crc512(window + (g->offset - first)) != (after ? g->after[after-1] : g->before))
            return 0;
    }
    return 1;
}
enum action { SAVE, WRITE, VERIFY };
static int visit(volatile uint8_t *window, uint32_t first,
                 volatile const uint8_t *source, volatile uint8_t *save,
                 enum action op, unsigned profile) {
    const struct qvu_fix *fix = qvu_fixes;
    /* The sorted override list ends at QVU_SIZE. It never indexes the
     * destination. Profile 0 reads the unmodified US data, as does rollback
     * from its own snapshot. */
    uint32_t n = 0;
    for (unsigned i=0; i<QVU_COUNT; ++i) {
        const struct qvu_edit *e = &qvu_edits[i];
        volatile uint8_t *p = window + (e->offset - first);
        for (uint32_t j=0; j<e->length; ++j, ++n) {
            if (op == SAVE) { save[n] = p[j]; continue; }
            uint8_t value = source[n];
            if (profile && n == fix->offset) {
                value = profile == 1 ? fix->eu : fix->evo;
                ++fix;
            }
            if (op == WRITE) p[j] = value;
            else if (p[j] != value) return 0;
        }
    }
    return 1;
}
enum qvu_result qvu_apply(volatile uint8_t *window, uint32_t first,
                          uint32_t bytes, volatile struct qvu_backup *undo, unsigned profile) {
    uintptr_t w = (uintptr_t)window, b = (uintptr_t)undo;
    if (profile > 2 || !layout(first,bytes) || !address_ok(w,bytes) || !address_ok(b,QVU_SIZE) ||
        (b < w + bytes && w < b + QVU_SIZE) || !guards(window,first,0))
        return QVU_REJECTED;
    visit(window,first,0,undo->data,SAVE,0);
    INJECT(1);
    enum qvu_result result = QVU_REJECTED;
    if (visit(window,first,undo->data,0,VERIFY,0)) {
        visit(window,first,qvu_code,0,WRITE,profile);
        INJECT(2);
        if (visit(window,first,qvu_code,0,VERIFY,profile) && guards(window,first,1+profile)) {
            result = QVU_APPLIED;
        } else {
            visit(window,first,undo->data,0,WRITE,0);
            INJECT(3);
            result = visit(window,first,undo->data,0,VERIFY,0) &&
                     guards(window,first,0) ? QVU_RESTORED : QVU_DISCARD;
        }
    }
    for (uint32_t n=0; n<QVU_SIZE; ++n) undo->data[n] = 0;
    return result;
}
