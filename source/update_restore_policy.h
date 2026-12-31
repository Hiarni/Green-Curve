// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Pure policy for replaying settings captured by an in-app update.
//
// The capture is deliberately written before the install command because the
// GUI must hand its live service state to the future binary.  That means the
// file can outlive a refused or failed install.  It must not turn into an
// unsolicited GPU apply at some later startup: replay is permitted only when
// the running build is exactly the release the user consented to install and
// the capture is still fresh.

#ifndef GREEN_CURVE_UPDATE_RESTORE_POLICY_H
#define GREEN_CURVE_UPDATE_RESTORE_POLICY_H

#include "update_version_policy.h"

#define GC_UPDATE_RESTORE_SECTION "green_curve_update_restore"
#define GC_UPDATE_RESTORE_VERSION_KEY "expected_version"
// Present in every capture whose service keeps an install record (below).
#define GC_UPDATE_RESTORE_RECORD_KEY "needs_install_record"
#define GC_UPDATE_RESTORE_MAX_AGE_SECONDS (24LL * 60LL * 60LL)

// ## The legacy capture, and why it must be accepted
//
// The version binding did not exist in 0.23 -- this header did not exist in
// 0.23.  A 0.23 GUI therefore writes a capture with no `expected_version` key
// at all, and the build it hands that capture to is by definition a NEWER one
// that does have the binding.  Reading a missing key as an invalid version made
// the very first update every shipped copy performs discard the user's settings
// silently.  Observed live 2026-08-17 on the 0.23 -> 0.23.1 hop:
//
//     update handoff: discarding the pending restore
//     (captured for version '<none>', running 0.23.1, age -1s)
//
// It cannot be fixed on the writing side, because the writing side is a binary
// that is already installed.  So the reading side accepts a capture with **no**
// version key as what it is -- one written before the binding existed -- and
// falls back to the only other evidence it has, freshness.
//
// A *present but unparseable* version is still refused.  That is corruption or
// tampering, not history, and the two must not collapse into one case.
//
// The legacy window is an hour rather than a day.  With no version to compare,
// freshness is the entire gate, and the capture is written seconds before the
// installer launches: an hour covers a slow install with room to spare while
// keeping a capture from a *failed* update far away from tomorrow's startup.
// The 24-hour window stays for version-bound captures, where the running build
// already proves the install it was captured for actually completed.
#define GC_UPDATE_RESTORE_LEGACY_MAX_AGE_SECONDS (60LL * 60LL)

enum GcUpdateRestoreDecision {
    GC_UPDATE_RESTORE_APPLY = 0,
    GC_UPDATE_RESTORE_DISCARD = 1,
};

// A capture written by a build that predates the version binding.  Absent, not
// empty-because-something-failed: the writer either writes a valid version or
// deletes the capture, so there is no path that leaves the key blank on purpose.
static inline bool gc_update_restore_is_legacy_capture(const char* expectedVersionText) {
    return !expectedVersionText || !expectedVersionText[0];
}

static inline GcUpdateRestoreDecision gc_update_restore_decide(
    const char* expectedVersionText, const char* runningVersionText,
    long long ageSeconds) {
    GcUpdateVersion running;
    gc_update_version_parse(runningVersionText, &running);
    if (!running.valid) return GC_UPDATE_RESTORE_DISCARD;
    // A negative age means the age could not be measured at all, which is a
    // failure rather than a young file, and is refused in both shapes.
    if (ageSeconds < 0) return GC_UPDATE_RESTORE_DISCARD;

    if (gc_update_restore_is_legacy_capture(expectedVersionText)) {
        return ageSeconds <= GC_UPDATE_RESTORE_LEGACY_MAX_AGE_SECONDS
                   ? GC_UPDATE_RESTORE_APPLY
                   : GC_UPDATE_RESTORE_DISCARD;
    }

    GcUpdateVersion expected;
    gc_update_version_parse(expectedVersionText, &expected);
    if (!expected.valid) return GC_UPDATE_RESTORE_DISCARD;
    if (gc_update_version_compare(&expected, &running) != 0)
        return GC_UPDATE_RESTORE_DISCARD;
    if (ageSeconds > GC_UPDATE_RESTORE_MAX_AGE_SECONDS)
        return GC_UPDATE_RESTORE_DISCARD;
    return GC_UPDATE_RESTORE_APPLY;
}

// What a starting service makes of the install recorded last.  A completed one
// stays recorded, marked as such: the settings carried over are checked against
// it, and a version put here by hand later is no failed update.
enum GcUpdateInstallRecordFate {
    GC_UPDATE_RECORD_KEEP = 0,
    GC_UPDATE_RECORD_CONFIRM,
    GC_UPDATE_RECORD_FORGET,
    GC_UPDATE_RECORD_FAILED
};

static inline GcUpdateInstallRecordFate gc_update_install_record_fate(
    const char* recordVersionText, bool confirmed, const char* runningVersionText) {
    if (!recordVersionText || !recordVersionText[0]) return GC_UPDATE_RECORD_KEEP;
    GcUpdateVersion record, running;
    gc_update_version_parse(recordVersionText, &record);
    gc_update_version_parse(runningVersionText, &running);
    if (!record.valid || !running.valid) return GC_UPDATE_RECORD_FORGET;
    const int order = gc_update_version_compare(&running, &record);
    if (order == 0) return confirmed ? GC_UPDATE_RECORD_KEEP : GC_UPDATE_RECORD_CONFIRM;
    // A newer build than the one recorded was installed since; nothing about
    // the older attempt concerns the user any more.
    return confirmed || order > 0 ? GC_UPDATE_RECORD_FORGET : GC_UPDATE_RECORD_FAILED;
}

// How far before the install record a capture may have been written: the GUI
// captures first, and the service proves the package before it records.
#define GC_UPDATE_RESTORE_RECORD_SLACK_SECONDS (10LL * 60LL)

// Whether the install a capture was made for is the one that put this build
// here.
//
// The version and age gates above cannot tell: the same version installed by
// hand after a failed update passes both, and the capture would then replace
// what the user has set since.  Nobody can be relied on to delete the capture
// at that moment, because the updater closed the GUI.  So the service records
// the install it starts and removes the record when that install does not
// complete, and a capture without its record is inert.
//
// `needsRecord` is false for captures from builds that knew no record.
static inline bool gc_update_restore_install_confirmed(
    bool needsRecord, const char* recordVersionText, long long recordUnix,
    const char* runningVersionText, long long captureUnix) {
    if (!needsRecord) return true;
    GcUpdateVersion record, running;
    gc_update_version_parse(recordVersionText ? recordVersionText : "", &record);
    gc_update_version_parse(runningVersionText, &running);
    if (!record.valid || !running.valid || recordUnix <= 0) return false;
    return gc_update_version_compare(&record, &running) == 0 &&
           captureUnix >= recordUnix - GC_UPDATE_RESTORE_RECORD_SLACK_SECONDS;
}

// What a finished Apply or Reset means for a capture whose install was already
// requested.  The settings carried over must be the ones active at the end.
enum GcUpdateCaptureRefresh {
    GC_UPDATE_CAPTURE_KEEP = 0,     // nothing is known to have changed
    GC_UPDATE_CAPTURE_REWRITE = 1,  // take the state the answer carries
    GC_UPDATE_CAPTURE_DISCARD = 2,  // the service holds no settings any more
};
static inline GcUpdateCaptureRefresh gc_update_capture_after_write(
    bool installRequested, bool answered, bool succeeded, bool intentActive) {
    if (!installRequested || !answered) return GC_UPDATE_CAPTURE_KEEP;
    if (!intentActive) return GC_UPDATE_CAPTURE_DISCARD;
    return succeeded ? GC_UPDATE_CAPTURE_REWRITE : GC_UPDATE_CAPTURE_KEEP;
}

// Whether the end of one INSTALL request leaves its capture without a use.
// Only the service's answer counts; an answer that could not be delivered to a
// closing window belongs to an install that is running.
static inline bool gc_update_capture_refused(bool captured, bool accepted) {
    return captured && !accepted;
}

#endif  // GREEN_CURVE_UPDATE_RESTORE_POLICY_H
