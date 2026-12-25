/* SPDX-License-Identifier: GPL-3.0-only */
/* Cleopatra Fortune study: the prototype witnesses. No program word is stored here: a part of another program is
 * compared with the same part of program 156, read in place, with every PC-relative long literal as a hole; the
 * literals are then read and checked by meaning. cleo_on is the harness's switch (0: K-UI's answers of today). */
#ifndef CLEO_PROTO_H
#define CLEO_PROTO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define CLEO_BASE UINT32_C(0x8c010000)
extern int cleo_on;extern const uint8_t *cleo_ref;extern size_t cleo_ref_bytes;
bool cleo_same(const uint8_t *p,size_t n,size_t at,uint32_t first,uint32_t end);   /* p+at against [first,end) of 156 */
uint32_t cleo_lit(const uint8_t *p,size_t at,uint32_t first,uint32_t load);        /* the literal 156 loads at `load` */
size_t cleo_only(const uint8_t *p,size_t n,uint32_t first,uint32_t end);           /* its one place, or SIZE_MAX */
bool cleo_exit_pair(const uint8_t *p,size_t n,size_t at,uint32_t *cleanup);
#endif
