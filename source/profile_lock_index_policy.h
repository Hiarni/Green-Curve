// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_PROFILE_LOCK_INDEX_POLICY_H
#define GREEN_CURVE_PROFILE_LOCK_INDEX_POLICY_H

#include "gpu_core.h"

// A stored lock_ci: -1 for "no lock", otherwise a curve point.  Anything else is
// a damaged or mistyped file; clamping it would lock a point nobody chose.
static inline bool profile_lock_index_valid(int value) {
    return value >= -1 && value < VF_NUM_POINTS;
}

#endif // GREEN_CURVE_PROFILE_LOCK_INDEX_POLICY_H
