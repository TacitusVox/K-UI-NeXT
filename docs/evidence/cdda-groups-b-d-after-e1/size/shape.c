/* SPDX-License-Identifier: GPL-3.0-only */
/* Room estimate: the exit shape check and window as one worker object compiles them. */
#include "kui/vmu_native_exit.h"
bool size_shape(const struct kui_vmu_native_exit *e) {return kui_vmu_native_exit_shape_valid(e);}
uint32_t size_window(const struct kui_vmu_native_exit *e,unsigned i) {return kui_vmu_native_exit_window(e,i);}
