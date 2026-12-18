/* SPDX-License-Identifier: GPL-3.0-only */
/* Include before ff.h in every translation unit of the read-only image.
 * Do not alter the shared FatFs config or its ABI in any other build. */
#include <ffconf.h>
#undef FF_FS_READONLY
#define FF_FS_READONLY 1
#undef FF_USE_CHMOD
#define FF_USE_CHMOD 0
#undef FF_USE_EXPAND
#define FF_USE_EXPAND 0
