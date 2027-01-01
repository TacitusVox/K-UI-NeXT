// SPDX-License-Identifier: GPL-2.0-or-later
// Laboratory model of K-UI's card reader inside Flycast (WinCE movies only).
// The costs are parameters measured on the console (docs/wince-performance-study.md):
// a clean 512-byte block takes GOOD us on the card and CPU us of the processor;
// a lost byte adds LOSS us of card time and LOSSCPU us of processor time, and the
// next 16..64 receptions run at half speed (SLOW us more each), as sci3.c does.
// A byte is lost when the processor reads sound memory during a reception.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "types.h"
extern "C" {
void kuiHook(u32 id);          // a marked code address was reached
void kuiSound(u32 reads);      // the sound driver read sound memory
void kuiIdle(u32 cycles);
void reHook(u32 id);
extern int64_t kuiSteal;       // processor time the reader still has to take
}
double kuiParam(const char *name, double dflt);
u64 kuiNow();                  // 200 MHz cycles
struct KuiBlockHook { u32 va; u16 first, second; const char *name; };
extern KuiBlockHook kuiHooks[];
extern const unsigned kuiHookCount;
int kuiHookFor(u32 vaddr, const u16 *code, u32 bytes);
u32 kuiSoundReads(const u16 *code, u32 bytes);
u32 kuiScale(u32 vaddr, u32 cycles);
bool kuiOn();
bool kuiSoundAt(u32 vaddr, const u16 *code);
int reHookFor(u32 vaddr, const u16 *code, u32 bytes);

