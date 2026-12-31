// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Windows card detection against a scripted NVML (assertion codes 15303-15306):
// the production fan read, NVML match, family fallback and pending probe.
#include "app_shared.h"
#include "fan_unreturned_gpu.h"
#include "control_readback_policy.h"
#include "fan_request_policy.h"
#include "fan_curve.h"
#include "fan_runtime_policy.h"
#include "gpu_adapter_identity.h"
#include "gpu_capability_policy.h"
#include "gpu_selection_policy.h"
#include "gpu_selection_write_evidence.h"
#include "vf_backends.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace gpu_detection_fixture {
static AppData g_app;
static NvmlApi g_nvml_api;
static bool nvmlReady = true, crashRecovery;
static int refreshes, probes;
static void debug_log(const char*, ...) {}
static void set_last_apply_phase(const char*) {}
static const char* nvml_err_name(int) { return "fixture"; }
static bool nvml_ensure_ready() { return nvmlReady; }
static bool nvml_crash_recovery_active() { return crashRecovery; }
static void set_message(char* out, size_t size, const char* format, ...) {
    if (!out || !size) return;
    va_list args; va_start(args, format); vsnprintf(out, size, format, args); va_end(args);
}
#ifndef _WIN32
#define StringCchPrintfA snprintf
#endif
static void Sleep(unsigned int) {}
static bool refresh_global_state(char*, size_t) { ++refreshes; return true; }
static void gpu_probe_control_surface() {
    ++probes;
    g_app.hardwareProbeState = nvmlReady ? HARDWARE_PROBE_COMPLETE : HARDWARE_PROBE_WITHOUT_NVML;
}
static bool vf_backend_is_best_guess(const VfBackendSpec* backend) { return !backend || backend->bestGuessOnly; }

#include "gpu_detection_fallback.h"
#include "main_runtime_nvml_selection.h"
#include "main_runtime_nvml_fans.cpp"

// --- scripted NVML ---------------------------------------------------------
static unsigned int fanTotal, deviceTotal, architecture;
static nvmlReturn_t architectureStatus = NVML_SUCCESS;
static nvmlPciInfo_t devicePci[2];
static nvmlReturn_t num_fans(nvmlDevice_t, unsigned int* count) { *count = fanTotal; return NVML_SUCCESS; }
static nvmlReturn_t fan_policy(nvmlDevice_t, unsigned int, unsigned int* policy) {
    *policy = NVML_FAN_POLICY_TEMPERATURE_CONTINOUS_SW; return NVML_SUCCESS;
}
static nvmlReturn_t fan_speed(nvmlDevice_t, unsigned int, unsigned int* percent) { *percent = 30; return NVML_SUCCESS; }
static nvmlReturn_t get_architecture(nvmlDevice_t, unsigned int* value) { *value = architecture; return architectureStatus; }
static nvmlReturn_t device_count(unsigned int* count) { *count = deviceTotal; return NVML_SUCCESS; }
static nvmlReturn_t device_by_index(unsigned int index, nvmlDevice_t* device) {
    *device = reinterpret_cast<nvmlDevice_t>(&devicePci[index]); return NVML_SUCCESS;
}
static nvmlReturn_t device_pci(nvmlDevice_t device, nvmlPciInfo_t* pci) {
    *pci = *reinterpret_cast<nvmlPciInfo_t*>(device); return NVML_SUCCESS;
}

static void reset() {
    g_app = {}; g_nvml_api = {};
    nvmlReady = true; crashRecovery = false; refreshes = probes = 0;
    g_app.nvmlDevice = reinterpret_cast<nvmlDevice_t>(&devicePci[0]);
}

static int run() {
    char detail[160] = {};
    // 15303: after a card with two fans, one without a fan is known to have
    // none; an Auto request asks nothing of it instead of failing every Apply.
    reset();
    g_nvml_api.getNumFans = num_fans; g_nvml_api.getFanControlPolicy = fan_policy;
    g_nvml_api.getFanSpeed = fan_speed;
    fanTotal = 2;
    (void)nvml_read_fans_for_count(detail, sizeof(detail), 0);
    if (!g_app.fanSupported || g_app.fanCount != 2) return 15303;
    reset_selected_gpu_fan_evidence(&g_app);
    fanTotal = 0;
    if (nvml_read_fans_for_count(detail, sizeof(detail), 0) || g_app.fanSupported || !g_app.fanIsAuto ||
        !fan_control_known_absent(g_app.fanSupported, true) ||
        fan_request_disposition(true, FAN_MODE_AUTO, true, g_app.fanSupported, true) !=
            FAN_REQUEST_INERT_NO_FAN) return 15303;

    // 15304: NvAPI names no architecture, NVML says Pascal: Pascal's scale is
    // used. A family NVML does not know either stays unknown and writable.
    reset();
    g_app.adapterCount = 1; g_app.vfBackend = &g_vfBackendFuture;
    g_nvml_api.getArchitecture = get_architecture;
    architecture = 99;
    if (gpu_family_resolve_via_nvml() || g_app.vfBackend != &g_vfBackendFuture ||
        !g_app.vfBackend->writeSupported) return 15304;
    architecture = NVML_DEVICE_ARCH_PASCAL; crashRecovery = true;
    if (gpu_family_resolve_via_nvml()) return 15304;
    crashRecovery = false;
    if (!gpu_family_resolve_via_nvml() || g_app.vfBackend != &g_vfBackendPascal ||
        g_app.gpuFamily != GPU_FAMILY_PASCAL || g_app.adapters[0].family != GPU_FAMILY_PASCAL ||
        g_app.selectedGpu.vfBestGuess) return 15304;
    // A named but unknown architecture is not overruled.
    reset();
    g_nvml_api.getArchitecture = get_architecture;
    g_app.gpuArchInfoValid = true; g_app.gpuArchitecture = 0x1C0; g_app.vfBackend = &g_vfBackendFuture;
    if (gpu_family_resolve_via_nvml() || g_app.vfBackend != &g_vfBackendFuture) return 15304;

    // 15305: the open probe is made up once, repeated only when NVML arrives
    // later, and never while the driver recovers from a fault.
    reset();
    crashRecovery = true; hardware_complete_pending_probe();
    if (probes) return 15305;
    crashRecovery = nvmlReady = false; hardware_complete_pending_probe(); hardware_complete_pending_probe();
    if (probes != 1 || refreshes != 1) return 15305;
    nvmlReady = true; hardware_complete_pending_probe(); hardware_complete_pending_probe();
    if (probes != 2 || refreshes != 2) return 15305;

    // 15306: NvAPI reports no PCI segment. The only matching card is used
    // whatever its segment, two in different segments are ambiguous.
    reset();
    g_nvml_api.getCount = device_count; g_nvml_api.getHandleByIndex = device_by_index;
    g_nvml_api.getPciInfo = device_pci;
    GpuAdapterInfo& card = g_app.selectedGpu;
    card.valid = card.pciInfoValid = true; card.deviceId = 0x2F0410DEu; card.pciBus = 1;
    g_app.adapterCount = deviceTotal = 1; g_app.adapters[0] = card;
    devicePci[0] = {}; devicePci[0].pciDeviceId = 0x2F0410DEu; devicePci[0].domain = 0xF; devicePci[0].bus = 1;
    devicePci[1] = devicePci[0]; devicePci[1].domain = 0;
    if (!nvml_select_device_for_selected_gpu(detail, sizeof(detail)) || g_app.selectedGpu.pciDomain ||
        g_app.adapters[0].pciDomain) return 15306;
    deviceTotal = 2; g_app.selectedGpu = g_app.adapters[0];
    if (nvml_select_device_for_selected_gpu(detail, sizeof(detail))) return 15306;
    devicePci[1].bus = 2;
    if (!nvml_select_device_for_selected_gpu(detail, sizeof(detail)) || g_app.selectedNvmlIndex) return 15306;
    return 0;
}
}

int run_gpu_detection_tests() { return gpu_detection_fixture::run(); }
