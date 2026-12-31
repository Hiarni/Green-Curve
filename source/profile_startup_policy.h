// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#pragma once

enum StartupEditorSource {
    STARTUP_EDITOR_SOURCE_LIVE_SNAPSHOT = 0,
    STARTUP_EDITOR_SOURCE_APP_LAUNCH_PROFILE = 1,
    STARTUP_EDITOR_SOURCE_LOGON_SERVICE = 2,
};

// A selected profile slot is only a storage/UI selection. It must never decide
// which values the editor presents at startup; loading saved intent requires an
// explicit Load action or an enabled app-launch profile.
// The app-start slot this start may apply.  None while the settings from before
// an update are being restored: two writers would leave whichever came last.
static inline int startup_effective_app_launch_slot(int configuredSlot,
                                                    bool updateRestoreRunning) {
    return updateRestoreRunning ? 0 : configuredSlot;
}

static inline StartupEditorSource startup_editor_source(bool launchedFromLogon,
                                                         int appLaunchSlot,
                                                         int maxProfileSlots) {
    if (launchedFromLogon) return STARTUP_EDITOR_SOURCE_LOGON_SERVICE;
    if (appLaunchSlot >= 1 && appLaunchSlot <= maxProfileSlots) {
        return STARTUP_EDITOR_SOURCE_APP_LAUNCH_PROFILE;
    }
    return STARTUP_EDITOR_SOURCE_LIVE_SNAPSHOT;
}

// Whether a Windows logon launch actually skipped a configured app-start
// auto-load slot (as opposed to app-start auto-load already being disabled).
static inline bool startup_logon_skipped_app_launch_slot(bool launchedFromLogon,
                                                         int appLaunchSlot,
                                                         int maxProfileSlots) {
    return launchedFromLogon && appLaunchSlot >= 1 && appLaunchSlot <= maxProfileSlots;
}
