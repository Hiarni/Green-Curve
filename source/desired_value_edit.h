// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_DESIRED_VALUE_EDIT_H
#define GREEN_CURVE_DESIRED_VALUE_EDIT_H
#include "gpu_core.h"

// A whole-MHz value typed by the user or named on the command line replaces
// everything a profile stored exactly for that control.  Leaving the exact Hz,
// the captured offset or the per-point exclusions behind makes one record name
// two different values, and such a record can neither be applied nor loaded.

// The new offset for the same points as before: a profile that excludes points
// one by one keeps doing so, because the offset may be unstable exactly there.
template <class D> static inline void desired_edit_gpu_offset_mhz(D* d, int mhz) {
    d->hasGpuOffset = 1;
    d->gpuOffsetMHz = mhz;
    if (d->authoring.identityExclusions) {
        d->authoring.graphicsPrecise = 1;
        d->authoring.graphicsOffsetHz = (gc_i64)mhz * 1000000;
    } else {
        desired_graphics_precision_clear(d);
    }
}

// A count of low points replaces exclusions stored point by point.
template <class D> static inline void desired_edit_gpu_excluded_low(D* d, int count) {
    d->hasGpuOffset = 1;
    d->gpuOffsetExcludeLowCount = count;
    desired_graphics_precision_clear(d);
}

template <class D> static inline void desired_edit_curve_point_mhz(D* d, int ci, unsigned int mhz) {
    if (ci < 0 || ci >= VF_NUM_POINTS) return;
    // An absolute target from here on, whatever the point was projected from.
    desired_curve_point_clear(d, ci);
    d->hasCurvePoint[ci] = 1;
    d->curvePointMHz[ci] = mhz;
}

template <class D> static inline void desired_edit_lock_mhz(D* d, unsigned int mhz) {
    d->lockMHz = mhz;
    desired_lock_precision_clear(d);
}

// The lock owns every point from its anchor on, so captured ones end there.
template <class D> static inline void desired_edit_lock_set(D* d, int ci, unsigned int mhz, int mode) {
    if (ci < 0 || ci >= VF_NUM_POINTS) return;
    d->hasLock = 1;
    d->lockCi = ci;
    d->lockMode = (decltype(d->lockMode))mode;
    d->lockTracksAnchor = 1;
    desired_edit_lock_mhz(d, mhz);
    for (int i = ci; i < VF_NUM_POINTS; ++i)
        if (d->curvePointCaptured[i]) desired_curve_point_clear(d, i);
}

template <class D> static inline void desired_edit_lock_release(D* d) {
    d->hasLock = 0;
    d->lockCi = -1;
    d->lockMode = (decltype(d->lockMode))LOCK_MODE_NONE;
    desired_edit_lock_mhz(d, 0);
}

template <class D> static inline bool desired_edit_consistent(const D* d) {
    return desired_curve_intent_valid(d) && desired_scalar_intent_valid(d) && desired_authoring_valid(d);
}

// Command line values over a stored profile.  The offset and the points it
// leaves out are two switches, so the one not named keeps the profile's value.
template <class D, class Merge>
static inline void desired_merge_named_values(D* base, const D& named, bool offsetNamed,
                                              bool exclusionNamed, Merge&& merge) {
    D rest = named;
    rest.hasGpuOffset = 0;
    merge(base, &rest);
    if (exclusionNamed) desired_edit_gpu_excluded_low(base, named.gpuOffsetExcludeLowCount);
    if (offsetNamed) desired_edit_gpu_offset_mhz(base, named.gpuOffsetMHz);
}
#endif
