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
// The replay of the settings from before an in-app update, for this start.
enum UpdateRestoreState {
    UPDATE_RESTORE_NONE = 0,
    UPDATE_RESTORE_RUNNING = 1,
    UPDATE_RESTORE_DONE = 2,    // or its end cannot be observed
    UPDATE_RESTORE_FAILED = 3,
};

// The app-start slot this start may apply.  None while the settings from before
// an update are being restored, and none after they were: the restore can end
// before this process sees its first READY, and the slot would replace them.
static inline int startup_effective_app_launch_slot(int configuredSlot, int updateRestoreState) {
    return updateRestoreState == UPDATE_RESTORE_RUNNING ||
           updateRestoreState == UPDATE_RESTORE_DONE ? 0 : configuredSlot;
}

// A failed restore leaves no second writer, so a slot that stood back for it is
// applied after all.
static inline bool startup_app_launch_due_after_restore(int updateRestoreState,
                                                        bool stoodBack) {
    return stoodBack && updateRestoreState == UPDATE_RESTORE_FAILED;
}

// A start profile that could not be read is tried again only while the user has
// left the editor alone: whatever they entered since is newer.
static inline bool startup_app_launch_retry_due(unsigned int failures, unsigned int editsAtFailure,
                                                unsigned int editsNow) {
    return !failures || editsAtFailure == editsNow;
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
