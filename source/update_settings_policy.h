// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The updater's persisted settings as one section text, and the claim on its
// single worker.  Pure, so both are asserted without a service.
#ifndef GREEN_CURVE_UPDATE_SETTINGS_POLICY_H
#define GREEN_CURVE_UPDATE_SETTINGS_POLICY_H

#include <stdio.h>

#include "update_schedule_policy.h"

#define GC_UPDATE_CONFIG_SECTION "updates"

struct GcUpdateSettings {
    int autoCheck;
    int intervalSeconds;
    int consecutiveFailures;
    long long lastCheckUnix;
    long long lastSuccessUnix;
    const char* highestSeenVersion;  // "" while none was advertised
    // The install the service started last, "" when it did not complete.
    const char* installVersion;
    long long installUnix;
    bool installConfirmed;  // that version has started since
};

// The complete [updates] section.  It is replaced as a whole, so a reader never
// sees one half of the split timestamp next to the other half of an older one.
static inline bool gc_update_format_settings_section(const GcUpdateSettings& s,
                                                     char* out, size_t outSize) {
    if (!out || !outSize) return false;
    int high = 0, low = 0;
    gc_update_split_timestamp(s.lastCheckUnix, &high, &low);
    int successHigh = 0, successLow = 0;
    gc_update_split_timestamp(s.lastSuccessUnix, &successHigh, &successLow);
    const char* version = s.highestSeenVersion ? s.highestSeenVersion : "";
    const char* install = s.installVersion ? s.installVersion : "";
    char record[160] = "";
    if (install[0]) {
        int installHigh = 0, installLow = 0;
        gc_update_split_timestamp(s.installUnix, &installHigh, &installLow);
        const int length = snprintf(record, sizeof(record),
            "install_version=%s\r\ninstall_time_high=%d\r\ninstall_time_low=%d\r\n%s",
            install, installHigh, installLow,
            s.installConfirmed ? "install_confirmed=1\r\n" : "");
        if (length < 0 || (size_t)length >= sizeof(record)) {
            out[0] = 0;
            return false;
        }
    }
    const int written = snprintf(out, outSize,
        "[" GC_UPDATE_CONFIG_SECTION "]\r\nauto_check=%d\r\ninterval_seconds=%d\r\n"
        "consecutive_failures=%d\r\nlast_check_high=%d\r\nlast_check_low=%d\r\n"
        "last_success_high=%d\r\nlast_success_low=%d\r\n%s%s%s%s\r\n",
        s.autoCheck, s.intervalSeconds, s.consecutiveFailures, high, low,
        successHigh, successLow,
        version[0] ? "highest_seen_version=" : "", version, version[0] ? "\r\n" : "", record);
    if (written < 0 || (size_t)written >= outSize) {
        out[0] = 0;
        return false;
    }
    return true;
}

// Take the one worker slot.  The session an install relaunches into belongs to
// the job that holds the slot: a refused request must not touch it, and a check
// has none.  Call with the update-state lock held.
template <class Session>
static inline bool gc_update_claim_worker(bool* workerRunning,
    Session* requestingSession, Session session) {
    if (*workerRunning) return false;
    *workerRunning = true;
    *requestingSession = session;
    return true;
}

#endif // GREEN_CURVE_UPDATE_SETTINGS_POLICY_H
