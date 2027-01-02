/* SPDX-License-Identifier: GPL-3.0-only */
/* What the launch stage and the calling hook need to find. */
#include "lean.h"
extern void lean_trap_entry(void);
#if LEAN_ACCEPTED
struct kui_vmu_durable lean_durable;
#endif
__attribute__((used,section(".lean_exports"))) const void *const lean_exports[]={
    (const void *)lean_before,(const void *)lean_after,&lean_card,
#if LEAN_ACCEPTED
    (const void *)kui_vmu_durable_init_address,(const void *)kui_vmu_durable_transaction,
#else
    (const void *)lean_read,(const void *)lean_commit,
#endif
#if LEAN_TRAP
    (const void *)lean_trap_entry,
#endif
};
