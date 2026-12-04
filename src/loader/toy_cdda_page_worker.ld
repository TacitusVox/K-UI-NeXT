/* SPDX-License-Identifier: GPL-3.0-only */
/* Test 103 (PAGE): the compact Background worker with its end, and with it
 * its stack, one 4 KiB page lower (docs/cdda-background-test-103.md). */
__kui_toy_cdda_page_worker_layout = 1;
INCLUDE src/loader/vmu_native_background_compact.ld
