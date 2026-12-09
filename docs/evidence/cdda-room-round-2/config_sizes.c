/* Room round 2 (measurement aid): sizes and offsets of the worker's config, compiled by
 * config_sizes.sh with the build's own flags for vmu_native_passive.o; read by readconst.py. */
#include <stddef.h>
#include <stdint.h>
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_lifetime.h"
#include "kui/vmu_native_live.h"
#define S(name,expr) const unsigned name = (expr);
S(cfg, sizeof(struct kui_vmu_native_passive_config))
S(cfg_driver, sizeof(((struct kui_vmu_native_passive_config*)0)->driver))
S(cfg_lease, sizeof(((struct kui_vmu_native_passive_config*)0)->lease))
S(cfg_layout, sizeof(((struct kui_vmu_native_passive_config*)0)->layout))
S(cfg_runtime, sizeof(((struct kui_vmu_native_passive_config*)0)->runtime))
S(cfg_display, sizeof(((struct kui_vmu_native_passive_config*)0)->display))
S(cfg_durable, sizeof(((struct kui_vmu_native_passive_config*)0)->durable))
S(cfg_exits, sizeof(((struct kui_vmu_native_passive_config*)0)->exits))
S(cfg_toy_report, sizeof(((struct kui_vmu_native_passive_config*)0)->toy_report))
S(off_durable, offsetof(struct kui_vmu_native_passive_config,durable))
S(off_exits, offsetof(struct kui_vmu_native_passive_config,exits))
S(off_runtime, offsetof(struct kui_vmu_native_passive_config,runtime))
S(off_layout, offsetof(struct kui_vmu_native_passive_config,layout))
