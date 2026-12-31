// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Profile Save's capture source.  The old rule saved live hardware defaults
// whenever the user had not typed anything, which was correct for a stock GPU
// but silently dropped an applied pinned/curved profile from the slot and
// cleared the tray tick.  Applied curve/lock intent is real intent, not drift,
// so it must use the GUI capture too.
//
// The no-edit branch (build_full_live_desired_settings()) stays a documented
// partial live save: it copies the scalar domains (GPU/memory offsets, power,
// fan, auxiliary clocks) from the effective control state and deliberately
// saves NO curve points and NO lock -- a flattened outgoing tail saved as
// points would be re-inferred as a lock on Load.  What it must not do is
// report plain success over a VF curve another writer programmed: the slot
// then silently lacks the curve the editor was showing.  The helpers below
// count what such a save omits, so the handler can say so.

#ifndef GREEN_CURVE_PROFILE_SAVE_POLICY_H
#define GREEN_CURVE_PROFILE_SAVE_POLICY_H

#include "gpu_core.h"
#include "desired_authoring_intent.h"

// The saved record carries curve intent of its own: a lock or any point.
static inline bool profile_save_record_has_curve(const DesiredSettings& saved) {
    if (saved.hasLock && saved.lockMHz > 0) return true;
    for (int ci = 0; ci < VF_NUM_POINTS; ++ci) {
        if ((saved.hasCurvePoint[ci] && saved.curvePointMHz[ci] > 0) ||
            saved.curvePointCaptured[ci] != 0) return true;
    }
    return false;
}

// The GPU offset of `record` as the VF table holds it: exact, not the whole MHz
// a fractional offset is shown as.
static inline int profile_save_gpu_offset_khz(const DesiredSettings& record) {
    return record.hasGpuOffset ? (int)(desired_graphics_hz(record) / 1000) : 0;
}

static inline bool profile_save_uses_gui_capture(
    bool userModified, bool pendingCurveOrLock, bool appliedCurveOrLock) {
    return userModified || pendingCurveOrLock || appliedCurveOrLock;
}

// Populated VF points whose programmed offset the saved request does not
// explain.  `savedComponentKHz[ci]` is the saved GPU offset's per-point
// component (zero where the save carries no GPU offset or excludes the point),
// so a Green Curve GPU offset written through the VF table is not counted.
// `appliedComponentKHz` is the same for the offset Green Curve has applied right
// now, which an edited but not yet applied offset differs from.
static inline int profile_save_count_unsaved_programmed_points(
    const VFCurvePoint* curve, const int* offsetsKHz, const int* savedComponentKHz,
    int* firstCiOut, const int* appliedComponentKHz = nullptr) {
    if (firstCiOut) *firstCiOut = -1;
    if (!curve || !offsetsKHz) return 0;
    int count = 0;
    for (int ci = 0; ci < VF_NUM_POINTS; ++ci) {
        if (curve[ci].freq_kHz == 0) continue;
        const int component = savedComponentKHz ? savedComponentKHz[ci] : 0;
        // Zero is stock (a GPU offset on the separate NVML route leaves the VF
        // table at zero); the saved component explains a VF-table GPU offset.
        if (offsetsKHz[ci] == 0 || offsetsKHz[ci] == component) continue;
        if (appliedComponentKHz && offsetsKHz[ci] == appliedComponentKHz[ci]) continue;
        if (count == 0 && firstCiOut) *firstCiOut = ci;
        ++count;
    }
    return count;
}

// Pre-anchor points a saved lock carries as offsets kept from the curve on
// the GPU rather than typed or projected from the saved GPU offset (the GUI
// capture's pre-tail inference).
static inline int profile_save_count_inferred_pre_anchor_points(
    const DesiredSettings* saved, const int* savedComponentKHz) {
    if (!saved || !saved->hasLock || saved->lockCi < 0 || saved->lockCi >= VF_NUM_POINTS)
        return 0;
    int count = 0;
    for (int ci = 0; ci < saved->lockCi; ++ci) {
        if (!saved->hasCurvePoint[ci] || !saved->curvePointFromGpuOffset[ci]) continue;
        if (savedComponentKHz && savedComponentKHz[ci] != 0) continue;
        ++count;
    }
    return count;
}

// Programmed points below a saved lock that the saved request does not carry
// (no typed, projected or captured point there): what a Save of a flatten
// another tool set leaves on the GPU.
static inline int profile_save_count_unsaved_pre_anchor_points(
    const VFCurvePoint* curve, const int* offsetsKHz, const int* savedComponentKHz,
    const DesiredSettings* saved, int* firstCiOut) {
    if (firstCiOut) *firstCiOut = -1;
    if (!curve || !offsetsKHz || !saved || !saved->hasLock || saved->lockCi <= 0 ||
        saved->lockCi >= VF_NUM_POINTS)
        return 0;
    int count = 0;
    for (int ci = 0; ci < saved->lockCi; ++ci) {
        if (curve[ci].freq_kHz == 0) continue;
        if (saved->hasCurvePoint[ci] || saved->curvePointCaptured[ci]) continue;
        const int component = savedComponentKHz ? savedComponentKHz[ci] : 0;
        if (offsetsKHz[ci] == 0 || offsetsKHz[ci] == component) continue;
        if (count == 0 && firstCiOut) *firstCiOut = ci;
        ++count;
    }
    return count;
}

// A power limit set elsewhere can lie outside what a profile can be loaded
// with.  Nobody entered it here, so it is left out instead of refusing the save.
static inline bool profile_save_leaves_power_out(bool hasPowerLimit, int powerLimitPct, int livePct) {
    return hasPowerLimit && powerLimitPct == livePct && powerLimitPct != clamp_power_limit_pct(powerLimitPct);
}

enum ProfileSaveNotice {
    PROFILE_SAVE_NOTICE_NONE = 0,
    // Save without curve intent over a curve Green Curve did not set: the slot
    // omits it, whether or not another field was edited.
    PROFILE_SAVE_NOTICE_OMITTED_EXTERNAL_CURVE = 1,
    // The saved lock came from live flat-tail detection over a curve Green
    // Curve does not own, with pre-anchor offsets inferred from the GPU: a
    // detected approximation, not a reviewed capture.
    PROFILE_SAVE_NOTICE_DETECTED_APPROXIMATION = 2,
    // The saved lock is the editor's projection of a flatten another tool set
    // (gui_observed_lock_policy.h); its lower points stay with that tool.
    PROFILE_SAVE_NOTICE_OBSERVED_FLATTEN = 3,
};

// `lockOwnedByGreenCurve`: the service's active intent holds this lock.
// `lockFromUserEdit`: the editor holds a lock (any editor lock counts).
// `lockObservedExternal`: the saved lock is the editor's projection of a
// flatten another tool set, which the editor also holds, so it is checked
// before `lockFromUserEdit`.
static inline ProfileSaveNotice profile_save_notice(bool usedGuiCapture,
    int unsavedProgrammedPoints, const DesiredSettings* saved,
    bool lockOwnedByGreenCurve, bool lockFromUserEdit, int inferredPreAnchorPoints,
    bool lockObservedExternal = false) {
    if (unsavedProgrammedPoints > 0 &&
        (!usedGuiCapture || (saved && !profile_save_record_has_curve(*saved))))
        return PROFILE_SAVE_NOTICE_OMITTED_EXTERNAL_CURVE;
    if (!usedGuiCapture) return PROFILE_SAVE_NOTICE_NONE;
    if (saved && saved->hasLock && lockObservedExternal && !lockOwnedByGreenCurve)
        return PROFILE_SAVE_NOTICE_OBSERVED_FLATTEN;
    if (saved && saved->hasLock && !lockOwnedByGreenCurve && !lockFromUserEdit &&
        inferredPreAnchorPoints > 0)
        return PROFILE_SAVE_NOTICE_DETECTED_APPROXIMATION;
    return PROFILE_SAVE_NOTICE_NONE;
}

static inline const char* profile_save_notice_name(ProfileSaveNotice notice) {
    switch (notice) {
        case PROFILE_SAVE_NOTICE_NONE: return "none";
        case PROFILE_SAVE_NOTICE_OMITTED_EXTERNAL_CURVE: return "omitted-external-curve";
        case PROFILE_SAVE_NOTICE_DETECTED_APPROXIMATION: return "detected-approximation";
        case PROFILE_SAVE_NOTICE_OBSERVED_FLATTEN: return "observed-flatten";
        default: return "unknown";
    }
}

#endif  // GREEN_CURVE_PROFILE_SAVE_POLICY_H
