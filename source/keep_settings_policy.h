// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// "Keep these settings?" after an Apply from the window.  No answer means no:
// with too much overclock the screen may be unreadable or the PC frozen.
#ifndef GREEN_CURVE_KEEP_SETTINGS_POLICY_H
#define GREEN_CURVE_KEEP_SETTINGS_POLICY_H

#include <memory>

enum { KEEP_SETTINGS_SECONDS = 20 };

enum KeepSettingsStep {
    KEEP_SETTINGS_WAIT = 0,
    KEEP_SETTINGS_REVERT,
    KEEP_SETTINGS_DROP,  // another card, or something newer applies than what was asked about
};

static inline int keep_settings_seconds_left(unsigned long long elapsedMs) {
    const unsigned long long total = KEEP_SETTINGS_SECONDS * 1000ull;
    return elapsedMs >= total ? 0 : (int)((total - elapsedMs + 999) / 1000);
}

// `due`: the time is up or the user said no.  A card that is restarting or a
// write that is still running delays going back, it never cancels it.
// newerActive: the command line or another user session applied something since.
static inline KeepSettingsStep keep_settings_step(bool due, bool sameGpu, bool ready, bool writeRunning, bool newerActive) {
    if (!sameGpu) return KEEP_SETTINGS_DROP;
    if (!due || !ready || writeRunning) return KEEP_SETTINGS_WAIT;
    return newerActive ? KEEP_SETTINGS_DROP : KEEP_SETTINGS_REVERT;
}

// An Apply whose result this window could not take over, because the driver
// restarted during it for example, may still be what runs now.  That is the
// case the question is for, so it follows as soon as the state is read again.
// A way back that never reached the card counts the same.
static inline bool keep_settings_ask_later(bool taken, bool written, bool unknown, bool wayBackLost) {
    return !taken && (written || unknown || wayBackLost);
}
// Afterwards a change is somebody else's: two minutes for the card to come back,
// then only until the service had time to put the settings on it again.
enum { KEEP_SETTINGS_LATE_MS = 120000, KEEP_SETTINGS_LATE_READY_MS = 15000 };
static inline bool keep_settings_late_over(unsigned long long sinceMs, bool ready, unsigned long long readyMs) {
    return sinceMs > KEEP_SETTINGS_LATE_MS || (ready && readyMs > KEEP_SETTINGS_LATE_READY_MS);
}

// Whether what runs is no longer what was asked about.  A Reset from elsewhere
// counts; settings the service gave up after a crash do not.
static inline bool keep_settings_newer(bool active, bool differs, bool lockedOut) {
    return active ? differs : !lockedOut;
}

// A fan change cannot freeze the picture, and the same settings once more were
// already running.
template <class Desired, class Equal>
static inline bool keep_settings_worth_asking(const Desired* before, const Desired& now,
                                              bool tunesMoreThanFan, Equal equal) {
    if (!before) return tunesMoreThanFan;
    auto old = std::make_unique<Desired>(*before);
    old->hasFan = now.hasFan;
    old->fanAuto = now.fanAuto;
    old->fanMode = now.fanMode;
    old->fanPercent = now.fanPercent;
    old->fanCurve = now.fanCurve;
    old->resetOcBeforeApply = now.resetOcBeforeApply;
    old->applicationScope = now.applicationScope;
    return !equal(old.get(), &now);
}

#endif
