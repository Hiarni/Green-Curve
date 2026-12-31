// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once

// Waiting while the service goes down.
//
// The watchdog loop has ended by then, so nothing else would notice a thread
// that is stuck inside the driver: a stop used to wait for it forever and the
// service stayed in STOP_PENDING.  These waits keep telling the SCM that the
// stop is alive and give up once the watchdog's own rule calls the driver hung.

#include "service_wedge_watchdog_policy.h"

static void service_report_stop_progress(const char* stage);

static bool service_driver_call_is_wedged() {
    const ULONGLONG progressAgeMs = service_progress_age_ms(
        GetTickCount64(), g_serviceHardwareProgressMs);
    return service_stop_wait_gives_up(
        InterlockedExchangeAdd(&g_serviceHardwareWorkDepth, 0) > 0,
        InterlockedExchangeAdd(&g_serviceFanPulseInFlight, 0) != 0, progressAgeMs);
}

// The driver cannot be asked for anything any more.  The ownership marker stays
// on disk, so the next start returns what this process still owned.
[[noreturn]] static void service_exit_with_wedged_driver(const char* stage) {
    const char* label = g_serviceHardwareWorkLabel;
    debug_log("service_main: stop gave up waiting for %s; '%s' is hung inside the driver, the next start returns owned settings\n",
        stage, label ? label : "fan pulse");
    debug_log_writer_stop();
    g_serviceStatus.dwControlsAccepted = 0;
    g_serviceStatus.dwWin32ExitCode = ERROR_SERVICE_SPECIFIC_ERROR;
    g_serviceStatus.dwServiceSpecificExitCode = ERROR_TIMEOUT;
    g_serviceStatus.dwCheckPoint = 0;
    g_serviceStatus.dwWaitHint = 0;
    g_serviceStatus.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
    ExitProcess(ERROR_TIMEOUT);
}

static void service_stop_wait_slice_expired(const char* stage) {
    const bool externalStop =
        InterlockedExchangeAdd(&g_serviceExternalStopRequested, 0) != 0;
    if (externalStop) service_report_stop_progress(stage);
    if (!service_driver_call_is_wedged()) return;
    if (externalStop) service_exit_with_wedged_driver(stage);
    service_emergency_restart_from_poisoned_runtime(
        "driver call hung while the service was winding down", true);
}

static void service_join_for_stop(HANDLE thread, const char* stage) {
    while (WaitForSingleObject(thread, SERVICE_FAN_WATCHDOG_INTERVAL_MS) == WAIT_TIMEOUT)
        service_stop_wait_slice_expired(stage);
}

static void service_lock_runtime_for_stop(const char* stage) {
    if (!g_serviceRuntimeLock) {
        lock_service_runtime();
        return;
    }
    while (!try_lock_service_runtime(SERVICE_FAN_WATCHDOG_INTERVAL_MS))
        service_stop_wait_slice_expired(stage);
}
