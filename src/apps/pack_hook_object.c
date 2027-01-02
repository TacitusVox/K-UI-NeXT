/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's object for src/core/pack_hook.c. Makefile.dc links every C
 * file of src/apps by wildcard. Naming the core file there instead would change
 * Makefile.dc, which counts whole as a reader input (reader_inputs_sha256),
 * and this module is in no reader. */
#include "../core/pack_hook.c"
