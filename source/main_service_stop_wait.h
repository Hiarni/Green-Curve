// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once

// Noticing threads that hang, while the service runs and while it goes down.
//
// The watchdog loop has ended once a stop begins, so nothing else would notice
// a thread that is stuck inside the driver: a stop used to wait for it forever
// and the service stayed in STOP_PENDING.  These waits keep telling the SCM
// that the stop is alive and give up by the watchdog's own rule.

#include "service_wedge_watchdog_policy.h"
#include "service_user_file_watch.h"

static void service_report_stop_progress(const char* stage);
static void service_pipe_listener_drop_instances();

// A user's file is no driver: let go of it, and do not blame the driver.
static void service_release_stalled_user_files() {
    const ServiceUserFileCheck check = service_user_file_check();
    if (check.cancelledLabel)
        debug_log("service user file: cancelled a stalled file call during '%s' after %llu ms\n",
            check.cancelledLabel, check.cancelledAgeMs);
    if (check.excusesSilence) service_note_hardware_progress();
}

// While a stop is watched, two threads report its state.  Whoever writes the
// last word keeps this.
static SRWLOCK g_serviceStopStatusLock = SRWLOCK_INIT;

static bool service_driver_call_is_wedged() {
    const ULONGLONG progressAgeMs = service_progress_age_ms(
        service_awake_ms(), g_serviceHardwareProgressMs);
    return service_stop_wait_gives_up(
        InterlockedExchangeAdd(&g_serviceHardwareWorkDepth, 0) > 0,
        InterlockedExchangeAdd(&g_serviceFanPulseInFlight, 0) != 0, progressAgeMs);
}

// The driver cannot be asked for anything any more.  The ownership marker stays
// on disk, so the next start returns what this process still owned.  A stop
// somebody asked for reports success: an error would make Windows start the
// service again seconds later.
[[noreturn]] static void service_exit_with_wedged_driver(const char* stage) {
    const char* label = g_serviceHardwareWorkLabel;
    const bool externalStop =
        InterlockedExchangeAdd(&g_serviceExternalStopRequested, 0) != 0;
    debug_log("service_main: gave up waiting for %s; '%s' is hung inside the driver, the next start returns owned settings\n",
        stage, label ? label : "fan pulse");
    debug_log_writer_stop();
    // A start right after STOPPED needs the pipe name.
    service_pipe_listener_drop_instances();
    AcquireSRWLockExclusive(&g_serviceStopStatusLock);
    g_serviceStatus.dwControlsAccepted = 0;
    g_serviceStatus.dwWin32ExitCode = externalStop ? NO_ERROR : ERROR_SERVICE_SPECIFIC_ERROR;
    g_serviceStatus.dwServiceSpecificExitCode = externalStop ? 0 : ERROR_TIMEOUT;
    g_serviceStatus.dwCheckPoint = 0;
    g_serviceStatus.dwWaitHint = 0;
    g_serviceStatus.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
    // ExitProcess would wait for the loader lock, which a library that hangs
    // while it is unloaded never gives back.
    TerminateProcess(GetCurrentProcess(), ERROR_TIMEOUT);
    ExitProcess(ERROR_TIMEOUT);
}

static void service_stop_wait_slice_expired(const char* stage) {
    const bool externalStop =
        InterlockedExchangeAdd(&g_serviceExternalStopRequested, 0) != 0;
    if (externalStop) service_report_stop_progress(stage);
    service_release_stalled_user_files();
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

// The last steps of a stop call the driver from the main thread itself, which
// is also the watchdog.  This thread watches those, and what the main thread
// does before the watchdog runs: reading the user's files, asking the driver
// which GPU to watch.
class ServiceStopGuard {
public:
    enum Stretch { STARTUP_FILES, STARTUP_PROBE, STOPPING };
    explicit ServiceStopGuard(Stretch stretch = STOPPING)
        : done_(CreateEventA(nullptr, TRUE, FALSE, nullptr)), thread_(nullptr) {
        if (done_) thread_ = CreateThread(nullptr, 0, stretch == STOPPING ? watch
            : stretch == STARTUP_PROBE ? watch_probe : watch_files, done_, 0, nullptr);
        if (!thread_)
            debug_log("service_main: stretch %d runs unwatched (error=%lu)\n", (int)stretch, GetLastError());
    }
    ~ServiceStopGuard() { finish(); }
    // Before the final status is written: nobody else may touch it then.
    void finish() {
        if (thread_) {
            SetEvent(done_);
            WaitForSingleObject(thread_, INFINITE);
            CloseHandle(thread_);
            thread_ = nullptr;
        }
        if (done_) CloseHandle(done_);
        done_ = nullptr;
    }
    ServiceStopGuard(const ServiceStopGuard&) = delete;
    ServiceStopGuard& operator=(const ServiceStopGuard&) = delete;

private:
    static DWORD WINAPI watch(void* done) {
        while (WaitForSingleObject((HANDLE)done, SERVICE_FAN_WATCHDOG_INTERVAL_MS) == WAIT_TIMEOUT) {
            if (InterlockedExchangeAdd(&g_serviceExternalStopRequested, 0) != 0)
                service_report_stop_progress("driver teardown");
            service_release_stalled_user_files();
            if (service_driver_call_is_wedged()) service_exit_with_wedged_driver("driver teardown");
        }
        return 0;
    }
    // The error it leaves with makes Windows start the service again, with
    // driver libraries of its own.
    static DWORD WINAPI watch_probe(void* done) {
        while (WaitForSingleObject((HANDLE)done, SERVICE_FAN_WATCHDOG_INTERVAL_MS) == WAIT_TIMEOUT) {
            service_release_stalled_user_files();
            if (service_driver_call_is_wedged()) service_exit_with_wedged_driver("the startup driver probe");
        }
        return 0;
    }
    static DWORD WINAPI watch_files(void* done) {
        while (WaitForSingleObject((HANDLE)done, SERVICE_FAN_WATCHDOG_INTERVAL_MS) == WAIT_TIMEOUT)
            service_release_stalled_user_files();
        return 0;
    }
    HANDLE done_;
    HANDLE thread_;
};

// One tick of the running service's watchdog.
static void service_watch_for_hung_work() {
    service_release_stalled_user_files();
    // Wedge watchdog: if a fan pulse has been in-flight far longer than
    // any healthy pulse (a driver restart can HANG a read inside nvml.dll
    // — a hang the VEH cannot catch), the fan thread is stuck inside the
    // stale nvml.dll module.  Recover by restarting the process: a fresh
    // process maps clean driver DLLs, and ExitProcess tears down the
    // wedged thread.  Do NOT TerminateThread / close NVML here — racy and
    // unnecessary right before the process exits.
    // Any other hardware work -- an Apply, a Reset, the crash handback --
    // that stops making progress is the same wedge, fan curve or not.
    // Windows cannot see it (a hung thread in a running service is
    // healthy to the SCM), so a fresh process with fresh driver DLLs is
    // requested exactly as for a wedged fan pulse.
    if (InterlockedExchangeAdd(&g_serviceHardwareWorkDepth, 0) > 0) {
        ULONGLONG workProgressAgeMs = service_progress_age_ms(
            service_awake_ms(), g_serviceHardwareProgressMs);
        if (service_hardware_work_is_wedged(true, workProgressAgeMs)) {
            const char* label = g_serviceHardwareWorkLabel;
            debug_log("service_main: hardware work '%s' made no progress for %llu ms"
                      " (limit %llu ms, phase=%s) -- treating it as wedged inside the"
                      " driver and restarting into a fresh process\n",
                label ? label : "unknown", workProgressAgeMs,
                SERVICE_HARDWARE_WORK_WEDGE_TIMEOUT_MS, g_lastApplyPhase);
            service_emergency_restart_from_poisoned_runtime(
                "hardware work wedged inside the driver", true);
        }
    }
    if (g_serviceFanPulseInFlight && g_serviceFanPulseHeartbeatMs != 0) {
        const ULONGLONG nowMs = service_awake_ms();
        const ULONGLONG stuckMs = service_progress_age_ms(nowMs, g_serviceFanPulseHeartbeatMs);
        // The pulse stamps its heartbeat BEFORE queuing on the runtime
        // lock, so its age alone cannot tell a hang from a wait.  Require
        // that the hardware gate itself has also stopped moving: a wedge
        // inside nvml.dll stops every stamp, while an apply that is merely
        // slow keeps advancing phases.  Without this second test a normal
        // under-load profile switch was destroying a healthy driver
        // session (2026-09-17).
        const ULONGLONG progressAgeMs = service_progress_age_ms(nowMs, g_serviceHardwareProgressMs);
        if (stuckMs > SERVICE_FAN_PULSE_WEDGE_TIMEOUT_MS &&
            progressAgeMs > SERVICE_FAN_PULSE_WEDGE_TIMEOUT_MS) {
            debug_log("service_main: fan pulse wedged for %llu ms and the hardware gate has not moved for %llu ms — closing the hardware gate and using durable controlled recovery\n",
                stuckMs, progressAgeMs);
            service_emergency_restart_from_poisoned_runtime(
                "fan pulse wedged inside nvml.dll", true);
        } else if (stuckMs > SERVICE_FAN_PULSE_WEDGE_TIMEOUT_MS) {
            debug_log("service_main: fan pulse waiting %llu ms, but the hardware gate moved %llu ms ago — the gate holder is working, not wedged; not recovering\n",
                stuckMs, progressAgeMs);
        }
    }
}
