// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// When the Windows service's wedge watchdog treats hardware work as hung.
//
// Windows itself cannot tell: the service manager only acts when a service
// process exits or misses a start/stop deadline, and the kernel's GPU timeout
// detection only resets a hung GPU, not a user-mode thread deadlocked inside
// nvml.dll/nvapi64 (a stale handle after a driver update).  The service's main
// thread therefore watches its own hardware work.
//
// It used to watch only a queued fan pulse, so an Apply, a Reset or the
// crash handback that hung while no fan curve was running was never detected
// and the service stayed unresponsive until someone restarted it.  Reads hang
// the same way.  Every such
// section now runs inside a ServiceHardwareWorkScope (service_gate_progress.h)
// and stamps progress as it goes; the watchdog restarts the process through
// the existing controlled-recovery path when a scope stops making progress.
//
// Progress, not duration, is the signal (the 2026-09-17 lesson: a slow
// under-load apply is alive and keeps stamping).  The timeout is well above
// the longest single step that does not stamp -- the reset settle (<= 5 s) or
// one driver setControl (~1 s) -- and tolerant of a short disk stall, because a
// false positive costs the user their Apply.

#ifndef GREEN_CURVE_SERVICE_WEDGE_WATCHDOG_POLICY_H
#define GREEN_CURVE_SERVICE_WEDGE_WATCHDOG_POLICY_H

#define SERVICE_HARDWARE_WORK_WEDGE_TIMEOUT_MS 30000ull

#ifdef _WIN32
// The clock every stamp is made with.  It stands still while the PC sleeps: a
// driver call that was under way when the PC went to standby is not hours old
// after waking up.
static inline unsigned long long service_awake_ms() {
    ULONGLONG awake100ns = 0;
    QueryUnbiasedInterruptTime(&awake100ns);
    return awake100ns / 10000ull;
}
#endif

// A fresh process binds the driver files that are on disk now.  After a plain
// fault that only helps a process that has run for a while: one that faults
// right after its start would do so again, over and over.
#define SERVICE_PLAIN_RESTART_MIN_AWAKE_MS 300000ull
static inline bool service_plain_restart_helps(bool driverFilesChanged,
    unsigned long long processAwakeMs) {
    return driverFilesChanged || processAwakeMs >= SERVICE_PLAIN_RESTART_MIN_AWAKE_MS;
}

// Age of the last progress stamp.  A stamp newer than `nowMs` (written by
// another thread after `nowMs` was read) or no stamp yet is age zero: the
// watchdog may only ever be late, never early.
static inline unsigned long long service_progress_age_ms(
    unsigned long long nowMs, unsigned long long lastProgressMs) {
    if (lastProgressMs == 0 || lastProgressMs >= nowMs) return 0;
    return nowMs - lastProgressMs;
}

static inline bool service_hardware_work_is_wedged(bool workInFlight,
    unsigned long long progressAgeMs) {
    return workInFlight && progressAgeMs > SERVICE_HARDWARE_WORK_WEDGE_TIMEOUT_MS;
}

// Waiting for a thread while the service stops.  A fan pulse has no scope of its
// own; it counts by the same silence, because a pulse that merely queues sits
// behind work that keeps stamping.
static inline bool service_stop_wait_gives_up(bool workInFlight,
    bool fanPulseInFlight, unsigned long long progressAgeMs) {
    return service_hardware_work_is_wedged(workInFlight || fanPulseInFlight, progressAgeMs);
}

// Whether the main thread woke for an internal restart that an explicit Apply or
// Reset has called off since.  Asked again under the runtime lock: the request
// may have won that lock after the first look.
static inline bool service_internal_restart_was_called_off(bool lifecycleWorkerFailed,
    bool externalStopRequested, bool restartRequested) {
    return !lifecycleWorkerFailed && !externalStopRequested && !restartRequested;
}

#endif  // GREEN_CURVE_SERVICE_WEDGE_WATCHDOG_POLICY_H
