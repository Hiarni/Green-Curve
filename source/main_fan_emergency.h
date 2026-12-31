// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Maximum cooling for a fan the driver would not take back.  Included by
// main_runtime_nvml_fans.cpp.
//
// Not nvml_set_fan_manual(): that one serves an Apply, where a fan that refuses
// undoes the others.  Here every fan counts for itself.  One that refuses must
// not keep the rest at a low duty, and nothing is ever taken back to a driver
// that just declined.
#ifndef GREEN_CURVE_MAIN_FAN_EMERGENCY_H
#define GREEN_CURVE_MAIN_FAN_EMERGENCY_H

// Records in g_app.fanUnreturned what the fans were left with, so the service
// can try again (main_service_reset_fan.h) and nobody forgets a fan that is
// neither the driver's nor regulated.
static bool nvml_force_fans_to_maximum(char* detail, size_t detailSize) {
    if (g_app.fanUnreturned == FAN_UNRETURNED_UNCOOLED && !fan_unreturned_here(g_app))
        debug_log("fan emergency: replaces the note about an open fan on another GPU\n");
    fan_unreturned_record(g_app, FAN_UNRETURNED_UNCOOLED);
    if (detail && detailSize) detail[0] = 0;
    if (!nvml_ensure_ready() || !g_nvml_api.setFanSpeed) {
        set_message(detail, detailSize, "Fan manual unsupported");
        return false;
    }
    unsigned int count = 0;
    if (!nvml_read_controllable_fan_count(&count, detail, detailSize)) return false;
    bool accepted[MAX_GPU_FANS] = {}, secured[MAX_GPU_FANS] = {};
    unsigned int acceptedCount = 0;
    for (unsigned int fan = 0; fan < count; fan++) {
        char phase[128] = {};
        StringCchPrintfA(phase, ARRAY_COUNT(phase), "Fan emergency write: fan=%u", fan);
        set_last_apply_phase(phase);
        nvmlReturn_t policy = NVML_ERROR_NOT_SUPPORTED;
        if (g_nvml_api.setFanControlPolicy)
            policy = g_nvml_api.setFanControlPolicy(g_app.nvmlDevice, fan, NVML_FAN_POLICY_MANUAL);
        const nvmlReturn_t speed = g_nvml_api.setFanSpeed(
            g_app.nvmlDevice, fan, (unsigned int)FAN_RUNTIME_EMERGENCY_PERCENT);
        accepted[fan] = speed == NVML_SUCCESS;
        if (accepted[fan]) acceptedCount++;
        debug_log("fan emergency: fan=%u policy=%s speed=%s\n", fan,
            nvml_err_name(policy), nvml_err_name(speed));
    }
    if (acceptedCount) {
        g_app.fanIsAuto = false;
        g_app.activeFanMode = FAN_MODE_FIXED;
        g_app.activeFanFixedPercent = FAN_RUNTIME_EMERGENCY_PERCENT;
    }
    // The commanded value decides; the fan itself needs seconds to get there.
    unsigned int securedCount = 0;
    for (int attempt = 0; attempt < 8 && securedCount < acceptedCount; attempt++) {
        if (attempt > 0) Sleep(10);
        for (unsigned int fan = 0; fan < count; fan++) {
            if (!accepted[fan] || secured[fan]) continue;
            unsigned int target = 0;
            const nvmlReturn_t read = g_nvml_api.getTargetFanSpeed
                ? g_nvml_api.getTargetFanSpeed(g_app.nvmlDevice, fan, &target) : NVML_ERROR_NOT_SUPPORTED;
            // Without a way to read it back the accepted write has to do.
            secured[fan] = read == NVML_ERROR_NOT_SUPPORTED ||
                (read == NVML_SUCCESS && target >= (unsigned int)FAN_RUNTIME_EMERGENCY_PERCENT);
            if (secured[fan]) securedCount++;
        }
    }
    char refresh[128] = {};
    nvml_read_fans(refresh, sizeof(refresh));
    if (securedCount == count) {
        fan_unreturned_record(g_app, FAN_UNRETURNED_AT_MAXIMUM);
        return true;
    }
    for (unsigned int fan = 0; fan < count; fan++) {
        if (secured[fan]) continue;
        set_message(detail, detailSize, "fan %u of %u %s (%u at %d%%)", fan + 1, count,
            accepted[fan] ? "did not confirm it" : "refused it", securedCount,
            FAN_RUNTIME_EMERGENCY_PERCENT);
        break;
    }
    return false;
}

#endif
