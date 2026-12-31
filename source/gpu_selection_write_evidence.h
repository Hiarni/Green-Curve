// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_GPU_SELECTION_WRITE_EVIDENCE_H
#define GREEN_CURVE_GPU_SELECTION_WRITE_EVIDENCE_H

#include "app_shared.h"
#include "control_readback_policy.h"
#include "gpu_adapter_identity.h"

// Readback and write uncertainty describe the GPU that answered or received
// the write. A newly selected GPU starts from its own reads: a carried-over
// uncertain flag would force writes and report unverified recovery on a GPU
// nothing touched, and a carried-over valid readback could let a setter skip
// a write it believes is already in place.
static inline void reset_selected_gpu_write_evidence(AppData* app) {
    if (!app) return;
    invalidate_scalar_readbacks(&app->readback);
    // The VF point mask and the curve offset range belong to the GPU that
    // reported them: another GPU may offer other points and another range.
    app->vfInfoCached = false;
    app->curveOffsetRangeKnown = false;
    app->memOffsetWriteUncertain = false;
    app->gpuOffsetOwnedSurface = app->gpuOffsetUncertainSurface = 0;
    app->gpuOffsetRecoverySurfaces = 0;
    app->powerLimitPct = POWER_LIMIT_DEFAULT_PCT;
    app->memOffsetSurface = CLOCK_OFFSET_SURFACE_UNSPECIFIED;
    app->powerLimitDefaultmW = 0;
    app->powerLimitCurrentmW = 0;
    app->powerLimitMinmW = 0;
    app->powerLimitMaxmW = 0;
    app->powerLimitSurfaceProven = false;
    app->powerLimitWriteUncertain = false;
    app->powerLimitRecoveryDefaultmW = 0;
    app->powerLimitRecoveryMinmW = 0;
    app->powerLimitRecoveryMaxmW = 0;
}

// Whether a card has a controllable fan is its own fact: kept from the previous
// one, a card without fans would fail every Apply and Reset on a fan request.
static inline void reset_selected_gpu_fan_evidence(AppData* app) {
    if (!app) return;
    app->fanSupported = false;
    app->fanCount = 0;
    app->fanRangeKnown = false;
    app->fanIsAuto = false;
    app->readback.fan = {};
}

// The card the offset limits were last read from.
static inline GpuAdapterInfo& offset_range_gpu() {
    static GpuAdapterInfo gpu = {};
    return gpu;
}

// While recovering from a driver fault the offset limits are not read again.
// Those read from the selected card still hold, those of another one do not.
static inline bool forget_offset_ranges_of_other_gpu(AppData* app, const GpuAdapterInfo& readFrom) {
    if (!app || (!app->gpuOffsetRangeKnown && !app->memOffsetRangeKnown)) return false;
    if (gpu_adapter_is_same_write_target(&readFrom, &app->selectedGpu, app->adapterCount)) return false;
    app->gpuOffsetRangeKnown = app->memOffsetRangeKnown = false;
    return true;
}

#endif
