// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once

#include "fan_unreturned_gpu.h"

static bool service_owned_fan_is_non_auto() {
    return g_serviceHasActiveDesired && g_serviceActiveDesired.hasFan &&
        fan_owned_intent_mode(true, g_serviceActiveDesired.fanMode,
            g_serviceActiveDesired.fanAuto != 0) != FAN_MODE_AUTO;
}

// Only a GPU that is gone can own the settings while a fanless one is selected,
// and its fan went with it.  This one has none to hand back or to force.
static bool service_drop_fan_of_gone_gpu() {
    if (!app_fan_control_known_absent() || !g_serviceActiveDesiredGpu.valid || !g_app.selectedGpu.valid ||
        gpu_adapter_is_same_write_target(&g_serviceActiveDesiredGpu, &g_app.selectedGpu, g_app.adapterCount))
        return false;
    debug_log("reset fan: the owned fan was on a GPU that is gone, nothing to hand back here\n");
    stop_fan_curve_runtime();
    g_app.activeFanMode = FAN_MODE_AUTO;
    g_app.activeFanFixedPercent = 0;
    g_app.fanUnreturned = FAN_UNRETURNED_NONE;
    return true;
}

// Reset holds the service runtime lock, so the worker cannot reassert its
// duty during handoff. Keep it available if the handoff fails partway.
static bool service_reset_fan_to_driver(char* detail, size_t detailSize) {
    if (fan_unreturned_forget_gone(g_app)) debug_log("reset fan: the GPU with the open fan is gone\n");
    const bool running = g_app.fanCurveRuntimeActive || g_app.fanFixedRuntimeActive;
    const bool ownedNonAuto = service_owned_fan_is_non_auto();
    if (service_drop_fan_of_gone_gpu()) return true;
    if (!running && !ownedNonAuto && app_fan_control_known_absent()) {
        debug_log("reset fan: GPU has no controllable fan; no driver handoff needed\n");
        return true;
    }
    if (!running && !ownedNonAuto && g_app.activeFanMode == FAN_MODE_AUTO &&
        live_fan_policy_readback_complete() && g_app.fanIsAuto) {
        fan_unreturned_settle(g_app);  // read back, whoever returned it
        return true;
    }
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
    const bool emergencyOk = nvml_force_fans_to_maximum(emergencyDetail, sizeof(emergencyDetail));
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
    if (fan_unreturned_forget_gone(g_app)) debug_log("shutdown: the GPU with the open fan is gone\n");
    if (!g_app.fanCurveRuntimeActive && !g_app.fanFixedRuntimeActive &&
        !service_owned_fan_is_non_auto() && !fan_unreturned_here(g_app))
        return g_app.fanUnreturned != FAN_UNRETURNED_UNCOOLED;  // open on another GPU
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

// Makes a fan nobody controls visible and owned: the record the window warns
// from, and the emergency duty as intent.  Without that a stop would report
// success, and choosing another GPU would replace the only note that this one
// still has a manual fan.  Runtime lock held, g_appLock not.
static void service_publish_unreturned_fan(const char* summary) {
    if (!fan_unreturned_here(g_app)) return;
    EnterCriticalSection(&g_appLock);
    ServiceFanFault fault = g_serviceFanFault;
    LeaveCriticalSection(&g_appLock);
    if (fault.kind == SERVICE_FAN_FAULT_NONE) {
        fault = ServiceFanFault{};
        fault.kind = SERVICE_FAN_FAULT_REPEATED_FAILURES;
        fault.serial = 1;  // publishing numbers it
        StringCchCopyA(fault.detail, ARRAY_COUNT(fault.detail), summary);
    }
    fault.handback = g_app.fanUnreturned == FAN_UNRETURNED_AT_MAXIMUM
        ? SERVICE_FAN_HANDBACK_EMERGENCY_MAX : SERVICE_FAN_HANDBACK_FAILED;
    service_fan_runtime_handback_publish(&fault);
}

// The fan worker's turn while no duty is regulated.  A driver that answered
// nothing for a while took neither Auto nor maximum cooling; without another
// try the fan would keep its last low duty until someone presses Apply.
static void service_retry_unreturned_fan() {
    if (g_app.fanUnreturned != FAN_UNRETURNED_UNCOOLED) return;
    static bool s_waiting = false;
    const bool wait = !fan_unreturned_here(g_app);
    if (wait != s_waiting)
        debug_log("fan return: %s\n", wait ? "waiting, the selected GPU is not the one with the open fan"
                                           : "the GPU with the open fan is selected again");
    s_waiting = wait;
    if (wait) return;
    static unsigned int s_failed = 0;
    char autoDetail[128] = {}, emergencyDetail[192] = {};
    const bool returned = nvml_set_fan_auto(autoDetail, sizeof(autoDetail));
    if (returned) {
        g_app.fanIsAuto = true;
        g_app.activeFanMode = FAN_MODE_AUTO;
        g_app.activeFanFixedPercent = 0;
    } else if (!nvml_force_fans_to_maximum(emergencyDetail, sizeof(emergencyDetail))) {
        // Every try costs a line only while it is news.
        if (++s_failed <= 3 || s_failed % 100 == 0)
            debug_log("fan return: attempt %u failed, auto=%s maximum=%s\n",
                s_failed, autoDetail, emergencyDetail);
        return;
    }
    debug_log("fan return: %s after %u failed attempt(s)\n",
        returned ? "the driver has the fan again" : "every fan runs at maximum", s_failed);
    s_failed = 0;
    EnterCriticalSection(&g_appLock);
    ServiceFanFault fault = g_serviceFanFault;
    LeaveCriticalSection(&g_appLock);
    if (fault.kind == SERVICE_FAN_FAULT_NONE) {
        fault.kind = SERVICE_FAN_FAULT_REPEATED_FAILURES;
        fault.serial = 1;
        StringCchCopyA(fault.detail, ARRAY_COUNT(fault.detail), "the driver answered again");
    }
    fault.handback = returned ? SERVICE_FAN_HANDBACK_DRIVER_AUTO : SERVICE_FAN_HANDBACK_EMERGENCY_MAX;
    service_fan_runtime_handback_publish(&fault);
}

// A failed write retires the clock intent and its profile identity.  An Apply
// that stopped before its rollback still has a live fan runtime: keep that and
// only that, because retiring it too would leave the duty unregulated.  A fan
// the rollback could not return stays owned the same way.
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
    const bool fanUnreturned = !fanRunning && fan_unreturned_here(g_app);
    if (fanUnreturned)
        service_reset_retain_owned_fan(FAN_MODE_FIXED, FAN_RUNTIME_EMERGENCY_PERCENT, nullptr);
    service_disable_automatic_restore(lockoutReason, context, fanRunning || fanUnreturned);
    if (fanUnreturned) service_publish_unreturned_fan("a failed change could not hand the fan back");
}
