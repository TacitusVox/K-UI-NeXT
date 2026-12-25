/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_TEST_AUDIO_SEM_H
#define KUI_TEST_AUDIO_SEM_H
#include <assert.h>
typedef struct {int count;} semaphore_t;
#define SEM_INITIALIZER(count) {count}
/* Single-threaded fixture. Model an interrupted wait without granting
 * the worker access to a permit owned by a simulated SD read. */
static inline int sem_wait(semaphore_t *s) {
    if(!s->count) return -1;
    s->count=0;
    return 0;
}
static inline int sem_signal(semaphore_t *s) {
    assert(!s->count);
    s->count=1;
    return 0;
}
#endif
