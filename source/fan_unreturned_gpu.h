// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Which GPU has the open fan (AppData::fanUnreturned).  Another one can be
// selected meanwhile: its fan must not be written for it, and what happens to
// that fan settles nothing here.
#ifndef GREEN_CURVE_FAN_UNRETURNED_GPU_H
#define GREEN_CURVE_FAN_UNRETURNED_GPU_H

#include "app_shared.h"
#include "fan_curve.h"
#include "fan_runtime_policy.h"
#include "gpu_adapter_identity.h"

static inline void fan_unreturned_record(AppData& app, int state) {
    app.fanUnreturned = state;
    app.fanUnreturnedGpu = app.selectedGpu;
}

// The selected GPU has an open fan.
static inline bool fan_unreturned_here(const AppData& app) {
    return app.fanUnreturned != FAN_UNRETURNED_NONE &&
        (!app.fanUnreturnedGpu.valid || !app.selectedGpu.valid ||
         gpu_adapter_is_same_write_target(&app.fanUnreturnedGpu, &app.selectedGpu, app.adapterCount));
}

// A GPU that is no longer listed took its fan along.  An empty list only says
// that the GPUs could not be read, and without PCI data none can be ruled out.
static inline bool fan_unreturned_forget_gone(AppData& app) {
    if (app.fanUnreturned == FAN_UNRETURNED_NONE || !app.fanUnreturnedGpu.valid ||
        !app.fanUnreturnedGpu.pciInfoValid || !app.adapterCount) return false;
    for (unsigned int i = 0; i < app.adapterCount && i < MAX_GPU_ADAPTERS; ++i)
        if (!app.adapters[i].pciInfoValid ||
            gpu_adapter_is_same_write_target(&app.fanUnreturnedGpu, &app.adapters[i], app.adapterCount)) return false;
    app.fanUnreturned = FAN_UNRETURNED_NONE;
    return true;
}

// The selected GPU's fan is regulated or the driver's again.
static inline void fan_unreturned_settle(AppData& app) {
    if (fan_unreturned_here(app)) app.fanUnreturned = FAN_UNRETURNED_NONE;
}

#endif // GREEN_CURVE_FAN_UNRETURNED_GPU_H
