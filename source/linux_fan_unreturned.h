// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// linux_fan_unreturned.h -- a fan the driver neither took back nor ran at the
// emergency duty (FanUnreturnedState, fan_runtime_policy.h) is tried again until
// one of the two holds, the Linux half of service_retry_unreturned_fan().
// Included at the end of linux_fan_ownership.h; the fan worker calls it.
//
// Every try can hang inside the driver.  The first one of an episode therefore
// counts the marker up, exactly like a startup handback, so a restart loop ends
// after OWNERSHIP_HANDBACK_MAX_ATTEMPTS; an episode that ends normally counts
// back down.  Caller holds the daemon lock throughout.

#ifndef GREEN_CURVE_LINUX_FAN_UNRETURNED_H
#define GREEN_CURVE_LINUX_FAN_UNRETURNED_H

enum LinuxFanRetryResult {
    // Nothing was written: another GPU is selected, or the try could not be
    // recorded.  The next turn asks again.
    LINUX_FAN_RETRY_WAITING = 0,
    LINUX_FAN_RETRY_FAILED,
    LINUX_FAN_RETRY_AT_MAXIMUM,
    LINUX_FAN_RETRY_RETURNED,
};

// Only the GPU whose fan is open may be written.  The cheap comparison comes
// first because a refusal below logs, and this runs every few seconds.
static bool daemon_fan_unreturned_is_selected(LinuxGpuController& ctl) {
    if (!ctl.gpuReady || !ctl.gpu.writeIdentityResolved) return false;
    if (!ctl.fanOwnershipMarkerCommitted)
        return ctl.activeTarget.valid && linux_gpu_identity_matches(&ctl.activeTarget, &ctl.gpu.selectedGpu);
    if (!ctl.fanOwnershipRecord.targetGpu.valid) return ctl.gpu.adapterCount == 1;
    if (!linux_gpu_identity_matches(&ctl.fanOwnershipRecord.targetGpu, &ctl.gpu.selectedGpu)) return false;
    char err[192] = {};
    return daemon_fan_ownership_allows_selected_write(ctl, err, sizeof(err));
}

static bool daemon_fan_unreturned_store_count(LinuxGpuController& ctl, bool up) {
    LinuxFanOwnershipMarker marker = ctl.fanOwnershipRecord;
    // At the limit the next start already keeps away from the driver, whatever
    // happens here; one more would only make the record invalid.
    if (up && marker.handbackAttempts >= OWNERSHIP_HANDBACK_MAX_ATTEMPTS) return true;
    if (up) ++marker.handbackAttempts;
    else if (marker.handbackAttempts) --marker.handbackAttempts;
    char err[256] = {};
    if (!linux_fan_ownership_marker_store(GC_DAEMON_FAN_MARKER_FILE, &marker, err, sizeof(err))) {
        if (ctl.fanUnreturnedFailures++ == 0)
            dlog("daemon fan return: try could not be recorded (%s); not writing\n", err[0] ? err : "unknown");
        return false;
    }
    ctl.fanOwnershipRecord = marker;
    ctl.fanUnreturnedCounted = up;
    return true;
}

// The fan is settled: by a try below, by a committed Apply or Reset, or because
// the daemon stops.  Nothing died in the driver, so the count goes back.
static void daemon_fan_unreturned_end(LinuxGpuController& ctl, FanUnreturnedState state, const char* why) {
    if (ctl.fanUnreturned == FAN_UNRETURNED_UNCOOLED)
        dlog("daemon fan return: open fan settled (%s)\n", why ? why : "unspecified");
    if (ctl.fanUnreturnedCounted && ctl.fanOwnershipMarkerCommitted) daemon_fan_unreturned_store_count(ctl, false);
    ctl.fanUnreturned = state;
    ctl.fanUnreturnedCounted = false;
    ctl.fanUnreturnedFailures = 0;
}

// What a hand-back outside the retry left.  An episode it settles ends here
// too: nothing tries again after it, so nothing else would count back.
static void daemon_fan_unreturned_note(LinuxGpuController& ctl, FanUnreturnedState state, const char* why) {
    if (state == FAN_UNRETURNED_UNCOOLED) ctl.fanUnreturned = state;
    else daemon_fan_unreturned_end(ctl, state, why);
}

static LinuxFanRetryResult daemon_fan_unreturned_try(LinuxGpuController& ctl) {
    if (!daemon_fan_unreturned_is_selected(ctl)) return LINUX_FAN_RETRY_WAITING;
    if (ctl.fanOwnershipMarkerCommitted && !ctl.fanUnreturnedCounted &&
        !daemon_fan_unreturned_store_count(ctl, true)) return LINUX_FAN_RETRY_WAITING;
    const bool autoOk = linux_backend_set_fan_auto(&ctl.gpu);
    const bool emergencyOk = !autoOk && linux_backend_set_curve_fan_percent(
        &ctl.gpu, (unsigned int)FAN_RUNTIME_EMERGENCY_PERCENT);
    if (!autoOk && !emergencyOk) {
        // A line only while it is news.
        const unsigned int failed = ++ctl.fanUnreturnedFailures;
        if (failed <= 3u || failed % 100u == 0)
            dlog("daemon fan return: attempt %u failed, the driver took neither auto nor %d%%\n",
                 failed, FAN_RUNTIME_EMERGENCY_PERCENT);
        return LINUX_FAN_RETRY_FAILED;
    }
    dlog("daemon fan return: %s after %u failed attempt(s)\n",
         autoOk ? "the driver has the fan again" : "every fan runs at maximum", ctl.fanUnreturnedFailures);
    daemon_fan_unreturned_end(ctl, fan_unreturned_after(autoOk, emergencyOk), "retry");
    if (!autoOk) return LINUX_FAN_RETRY_AT_MAXIMUM;
    if (ctl.fanOwnershipMarkerCommitted) daemon_fan_ownership_retire(ctl, "the driver took the fan back on a retry");
    return LINUX_FAN_RETRY_RETURNED;
}

#endif // GREEN_CURVE_LINUX_FAN_UNRETURNED_H
