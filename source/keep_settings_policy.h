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
    KEEP_SETTINGS_DROP,  // another card is selected: the settings before were not for it
};

static inline int keep_settings_seconds_left(unsigned long long elapsedMs) {
    const unsigned long long total = KEEP_SETTINGS_SECONDS * 1000ull;
    return elapsedMs >= total ? 0 : (int)((total - elapsedMs + 999) / 1000);
}

// `due`: the time is up or the user said no.  A card that is restarting or a
// write that is still running delays going back, it never cancels it.
static inline KeepSettingsStep keep_settings_step(bool due, bool sameGpu, bool ready, bool writeRunning) {
    if (!sameGpu) return KEEP_SETTINGS_DROP;
    return due && ready && !writeRunning ? KEEP_SETTINGS_REVERT : KEEP_SETTINGS_WAIT;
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
