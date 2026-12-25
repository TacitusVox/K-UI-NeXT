/* SPDX-License-Identifier: GPL-3.0-only */
/* A table's SHA-256 against a copy written as text, as the tools print it. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static bool sha256_is(const uint8_t sha256[32],const char *expected) {
    char text[65];
    for(unsigned i=0;i<32u;i++)snprintf(text+2u*i,3u,"%02x",sha256[i]);
    return !strcmp(text,expected);
}
