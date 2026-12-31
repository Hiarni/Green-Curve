// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// What detection still owes after the first reads: a family NvAPI did not name
// and a control-surface probe an interrupted initialization never reached.
// Read-only; included by main_state_sync.cpp.
#ifndef GREEN_CURVE_GPU_DETECTION_FALLBACK_H
#define GREEN_CURVE_GPU_DETECTION_FALLBACK_H

#include "app_shared.h"
#include "linux_architecture_policy.h"  // the NVML family mapping both platforms use
#include "vf_backends.h"

// NvAPI's architecture query can fail while the driver starts. The unknown
// family then gets the default frequency scale, which is wrong for Pascal, and
// keeps it for the whole session. NVML names the family too, as on Linux. A
// family both leave open stays unknown: writes remain available there.
static bool gpu_family_resolve_via_nvml() {
    if (g_app.gpuArchInfoValid || g_app.gpuFamily != GPU_FAMILY_UNKNOWN) return false;
    if (nvml_crash_recovery_active() || !nvml_ensure_ready() || !g_app.nvmlDevice ||
        !g_nvml_api.getArchitecture) {
        debug_log("gpu detection: NvAPI named no architecture and NVML cannot be asked; family stays unknown\n");
        return false;
    }
    unsigned int architecture = NVML_DEVICE_ARCH_UNKNOWN;
    const nvmlReturn_t rc = g_nvml_api.getArchitecture(g_app.nvmlDevice, &architecture);
    const GpuFamily family = rc == NVML_SUCCESS
        ? linux_family_from_nvml_architecture(architecture) : GPU_FAMILY_UNKNOWN;
    debug_log("gpu detection: NvAPI named no architecture; NVML status=%d architecture=%u family=%d\n",
              (int)rc, architecture, (int)family);
    const VfBackendSpec* backend = family == GPU_FAMILY_UNKNOWN ? nullptr : vf_backend_for_family(family);
    if (!backend) return false;
    g_app.gpuArchitecture = linux_nvapi_architecture_for_family(family);
    g_app.gpuArchInfoValid = true;
    g_app.gpuFamily = family;
    g_app.vfBackend = backend;
    const auto describe = [&](GpuAdapterInfo& adapter) {
        adapter.family = family;
        adapter.vfReadSupported = backend->readSupported;
        adapter.vfWriteSupported = backend->writeSupported;
        adapter.vfBestGuess = vf_backend_is_best_guess(backend);
    };
    describe(g_app.selectedGpu);
    if (g_app.selectedGpuIndex < g_app.adapterCount) describe(g_app.adapters[g_app.selectedGpuIndex]);
    return true;
}

// hardware_initialize() returns early once a card is loaded. An attempt that
// failed after loading the curve, or one without NVML, left the probe open:
// make it up now instead of treating the card as fully known.
static bool hardware_probe_is_due() {
    if (g_app.hardwareProbeState == HARDWARE_PROBE_COMPLETE || nvml_crash_recovery_active()) return false;
    return g_app.hardwareProbeState == HARDWARE_PROBE_PENDING || nvml_ensure_ready();
}

static void hardware_complete_pending_probe() {
    if (!hardware_probe_is_due()) return;
    debug_log("hardware_initialize: completing the capability probe an earlier attempt left open (state=%u)\n",
              (unsigned)g_app.hardwareProbeState);
    char detail[256] = {};
    refresh_global_state(detail, sizeof(detail));
    gpu_probe_control_surface();
}

#endif // GREEN_CURVE_GPU_DETECTION_FALLBACK_H
