// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once

static bool service_owned_fan_is_non_auto() {
    return g_serviceHasActiveDesired && g_serviceActiveDesired.hasFan &&
        fan_owned_intent_mode(true, g_serviceActiveDesired.fanMode,
            g_serviceActiveDesired.fanAuto != 0) != FAN_MODE_AUTO;
}

// Reset holds the service runtime lock, so the worker cannot reassert its
// duty during handoff. Keep it available if the handoff fails partway.
static bool service_reset_fan_to_driver(char* detail, size_t detailSize) {
    const bool running = g_app.fanCurveRuntimeActive || g_app.fanFixedRuntimeActive;
    const bool ownedNonAuto = service_owned_fan_is_non_auto();
    if (!running && !ownedNonAuto && app_fan_control_known_absent()) {
        debug_log("reset fan: GPU has no controllable fan; no driver handoff needed\n");
        return true;
    }
    if (!running && !ownedNonAuto && g_app.activeFanMode == FAN_MODE_AUTO &&
        live_fan_policy_readback_complete() && g_app.fanIsAuto)
        return true;
    if (!nvml_set_fan_auto(detail, detailSize) ||
        (!live_fan_policy_readback_complete() && !live_fan_policy_readback_unsupported())) {
        if (!detail[0]) set_message(detail, detailSize, "Driver Auto could not be verified");
        debug_log("reset fan: driver handoff failed, runtime retained=%d ownedNonAuto=%d (%s)\n",
            running ? 1 : 0, ownedNonAuto ? 1 : 0, detail);
        return false;
    }
    stop_fan_curve_runtime();
    g_app.activeFanMode = FAN_MODE_AUTO;
    g_app.activeFanFixedPercent = 0;
    debug_log("reset fan: driver handoff verified, previous runtime=%d ownedNonAuto=%d policyReadback=%s\n",
        running ? 1 : 0, ownedNonAuto ? 1 : 0,
        live_fan_policy_readback_complete() ? "verified" : "unsupported");
    return true;
}

// A driver that would not take the fan back leaves it at its last manual duty
// with no runtime raising it: force maximum cooling instead.
static bool service_force_emergency_fan(const char* context, const char* autoDetail) {
    char emergencyDetail[192] = {};
    const bool emergencyOk = nvml_set_fan_manual(FAN_RUNTIME_EMERGENCY_PERCENT,
        nullptr, emergencyDetail, sizeof(emergencyDetail));
    if (emergencyOk) {
        g_app.fanIsAuto = false;
        g_app.activeFanMode = FAN_MODE_FIXED;
        g_app.activeFanFixedPercent = FAN_RUNTIME_EMERGENCY_PERCENT;
    }
    debug_log("%s fan Auto failed (%s); emergency %d%% ok=%d (%s)\n", context,
        autoDetail, FAN_RUNTIME_EMERGENCY_PERCENT, emergencyOk ? 1 : 0, emergencyDetail);
    return emergencyOk;
}

// End the running duty for good.  The write's own result decides: once the
// runtime is stopped, a driver without policy readback reports Auto either way.
static bool service_end_fan_runtime_cooled(const char* context, char* detail,
    size_t detailSize, bool* forcedOut) {
    *forcedOut = false;
    if (service_reset_fan_to_driver(detail, detailSize)) return true;
    stop_fan_curve_runtime();
    *forcedOut = service_force_emergency_fan(context, detail);
    return false;
}

// Called with the runtime lock after the pipe workers have drained. Cooling
// handback is independent of the clock Reset and its VF preflight.
static bool service_shutdown_owned_fan() {
    if (!g_app.fanCurveRuntimeActive && !g_app.fanFixedRuntimeActive &&
        !service_owned_fan_is_non_auto())
        return true;
    char fanDetail[192] = {};
    if (service_reset_fan_to_driver(fanDetail, sizeof(fanDetail))) return true;
    return service_force_emergency_fan("service_main: shutdown", fanDetail);
}

static void service_reset_retain_owned_fan(int fanMode, int fanPercent, const FanCurveConfig* fanCurve) {
    initialize_desired_settings_defaults(&g_serviceActiveDesired);
    g_serviceActiveDesired.lockCi = -1;
    g_serviceActiveDesired.hasFan = true;
    g_serviceActiveDesired.fanAuto = false;
    g_serviceActiveDesired.fanMode = fanMode == FAN_MODE_CURVE ? FAN_MODE_CURVE : FAN_MODE_FIXED;
    g_serviceActiveDesired.fanPercent = fanPercent;
    if (fanCurve) g_serviceActiveDesired.fanCurve = *fanCurve;
    else g_serviceActiveDesired.fanCurve = g_app.activeFanCurve;
    g_serviceHasActiveDesired = true;
    g_serviceActiveDesiredGpu = g_app.selectedGpu;
}

static void service_reset_retain_running_fan() {
    service_reset_retain_owned_fan(
        g_app.fanCurveRuntimeActive ? FAN_MODE_CURVE : FAN_MODE_FIXED,
        g_app.activeFanFixedPercent, &g_app.activeFanCurve);
}

// A failed write retires the clock intent and its profile identity.  An Apply
// that stopped before its rollback still has a live fan runtime: keep that and
// only that, because retiring it too would leave the duty unregulated.
static void service_disable_automatic_restore_keeping_fan(DWORD lockoutReason,
    const char* context) {
    const bool fanRunning = g_app.fanCurveRuntimeActive || g_app.fanFixedRuntimeActive;
    if (fanRunning) {
        service_reset_retain_running_fan();
        g_serviceActiveProfileSource = SERVICE_PROFILE_SOURCE_NONE;
        g_serviceActiveProfileSlot = 0;
        debug_log("automatic restore: failed write left the %s fan runtime live; keeping it\n",
            g_app.fanCurveRuntimeActive ? "curve" : "fixed");
    }
    service_disable_automatic_restore(lockoutReason, context, fanRunning);
}
