/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (REEVES) */
/* REEVES' factory programs: made here in code (Presets.cpp), each from the BASIC PROGRAM with what it changes */
#pragma once
#include "Params.h"

namespace rv
{
Program toMeasured(const Program &p);                /* a sound of REEVES up to 2.6, its knobs moved to sound the same now */
constexpr int NSIGNATURE = 10;                       /* the SIGNATURE programs designed for REEVES */
/* the factory: the INIT PATCH and three SIGNATURE sounds to learn from (a pad, a poly, a bass) - the rest is the
 * player's to make. LEGACY: the other seven SIGNATURE programs and the old bank, kept as their own programs for players
 * who had REEVES before (written once to Programs/Legacy) and for the tests. */
constexpr int NFACTORY = 4;
extern const Program FACTORY[NFACTORY];
constexpr int LEGACY_OLD = NSIGNATURE - 3;           /* where the old bank starts in LEGACY */
constexpr int NLEGACY = LEGACY_OLD + 32;
extern const Program LEGACY[NLEGACY];
} // namespace rv
