/* SPDX-License-Identifier: GPL-3.0-only
 * The GD stop page's check rule (docs/cdda-early-sdk-cart-stop-page-spec.md
 * 3.2 and 5.7): which of the dispatch's three stop checks holds first. */
#include "toy_gd_stop_which.h"
#include <stdio.h>

static const struct {
    const char *name;
    uint32_t error, movie, function, command;
    int32_t result;
    uint32_t expect;
} cases[] = {
    {"I/O after a status poll",       1u, 0u,  1u, 17u, -1, 0xau},
    {"I/O after a request",           1u, 0u,  0u, 17u,  5, 0xau},
    {"I/O masked by a movie",         1u, 1u,  1u, 17u, -1, 0u},
    {"refused request",               0u, 0u,  0u,  0u,  0, 0xbu},
    {"refusal while a command is owned", 0u, 0u, 0u, 17u, 0, 0u},
    {"function 6 refused",            0u, 0u,  6u,  0u, -1, 0xcu},
    {"function 11 refused",           0u, 0u, 11u,  0u, -1, 0xcu},
    {"a failed status poll",          0u, 0u,  1u,  0u, -1, 0u},
    {"I/O and a refusal together",    1u, 0u,  0u,  0u,  0, 0xau},
};

int main(void) {
    unsigned failed = 0u, n = sizeof(cases) / sizeof(cases[0]);
    for(unsigned i = 0u; i < n; ++i) {
        uint32_t got = kui_toy_gd_stop_which(cases[i].error, cases[i].movie, cases[i].function,
                                             cases[i].command, cases[i].result);
        printf("%s %-34s (%u, %u, %u, %u, %d) -> %X, expect %X\n", got == cases[i].expect ? "PASS" : "FAIL",
               cases[i].name, (unsigned)cases[i].error, (unsigned)cases[i].movie, (unsigned)cases[i].function,
               (unsigned)cases[i].command, (int)cases[i].result, (unsigned)got, (unsigned)cases[i].expect);
        failed += got != cases[i].expect;
    }
    printf("%s: %u of %u cases\n", failed ? "FAIL" : "PASS", n - failed, n);
    return failed != 0u;
}
