// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The cached ServiceUpdateState, and the two questions the tray asks of it.
//
// ## One cache, fed from one place
//
// The service stamps ServiceUpdateState onto EVERY response, so this cache is
// refreshed from `gui_update_note_response()`, called from the single place the
// client reads a response back (`service_send_request`).  The tray and the main
// window therefore learn about an available update through polling that already
// happens -- no extra round trip, and no second code path that could go stale
// while the first one keeps working.
//
// ## Why this is separate from the sending half
//
// The tray menu is compiled into both binaries, so the queries below must be
// too.  The commands that ASK the service to do something live in
// gui_update_dialog.cpp, which is GUI-only: putting them here would leave the
// service binary carrying unused senders, and -Werror is on.
//
// ## The GUI decides nothing
//
// Everything on this side is presentation and triggering.  Nothing here
// resolves a URL, sees a digest, names a version or touches the staged file --
// all of that is the service's, because the service is the only participant
// running as SYSTEM and the only one that can be trusted to gate an installer
// launch.  If this code were rewritten by an attacker holding the user's
// account, the worst it could do is ask the service to check, to install
// something the service itself already verified, or to change a preference the
// service re-validates.  That is the point of the split.

struct GuiUpdateCache {
    ServiceUpdateState state;
    bool valid;
};

static GuiUpdateCache g_guiUpdate = {};
static SRWLOCK g_guiUpdateLock = SRWLOCK_INIT;

#ifndef GREEN_CURVE_SERVICE_BINARY
#include "update_close_request_policy.h"
#include "update_restore_policy.h"

static GcUpdateCloseRequest gui_update_initial_close_request() {
    STARTUPINFOW startup = {};
    GetStartupInfoW(&startup);
    const bool bySetup = startup.lpTitle && wcscmp(startup.lpTitle, GC_OPENED_BY_SETUP_TITLE) == 0;
    if (bySetup) debug_log("gui update: opened by setup; the request to close belongs to that run\n");
    return {bySetup};
}
// Completed hardware writes, so a capture can tell that it was overtaken.
static volatile LONG g_guiUpdateWriteSerial = 0;
// gui_update_settings_handoff.cpp, compiled after this shard.
static void gui_update_discard_pending_restore();
static void gui_update_note_write_completed(const ServiceResponse* response,
                                            bool answered, bool succeeded);
#endif

// Called for every successful service response.  Deliberately does not filter
// by command: the state is stamped on all of them, and filtering would mean the
// tray only refreshed when something happened to ask about updates.
static void gui_update_note_response(const ServiceResponse* response) {
    if (!response) return;
    // A refused caller gets no update state: the zeros are not the service's.
    if (!service_response_carries_update_state(response->state.serviceInstanceId)) return;
    ServiceUpdateState received = response->update;
    // Wire strings are terminated defensively before anything renders them; a
    // response that lost its terminator must not walk off the end of a tooltip.
    received.availableVersion[SERVICE_UPDATE_VERSION_CHARS - 1] = '\0';
    received.installedVersion[SERVICE_UPDATE_VERSION_CHARS - 1] = '\0';
    received.detail[ARRAY_COUNT(received.detail) - 1] = '\0';
    {
        AcquireSRWLockExclusive(&g_guiUpdateLock);
        g_guiUpdate.state = received;
        g_guiUpdate.valid = true;
        ReleaseSRWLockExclusive(&g_guiUpdateLock);
    }

#ifndef GREEN_CURVE_SERVICE_BINARY
    // The service is about to run setup and cannot reach across sessions to
    // close us, so it asks here instead.  Run the app's own Exit path rather
    // than exiting abruptly: it releases the tray icon, the single-instance
    // mutex and the service connection, none of which a TerminateProcess from
    // the service would.  Posted, not sent -- this is called from inside the
    // pipe transport and must not re-enter the window procedure.
    //
    // One-shot: the flag stays set for the whole shutdown window, and asking
    // twice would post a second Exit into a window that is already going away.
    static bool s_shutdownPosted = false;
    ServiceUpdateState current = {};
    bool haveCurrent = false;
    {
        AcquireSRWLockShared(&g_guiUpdateLock);
        current = g_guiUpdate.state;
        haveCurrent = g_guiUpdate.valid;
        ReleaseSRWLockShared(&g_guiUpdateLock);
    }
    static GcUpdateCloseRequest s_closeRequest = gui_update_initial_close_request();
    if (haveCurrent && gc_update_close_requested(&s_closeRequest, current.guiShutdownRequested != 0) && !s_shutdownPosted &&
        g_app.hMainWnd) {
        s_shutdownPosted = true;
        debug_log("gui update: service requested shutdown for an install; closing\n");
        PostMessageA(g_app.hMainWnd, WM_COMMAND,
                     MAKEWPARAM((WORD)TRAY_MENU_EXIT_ID, 0), 0);
    }
#endif
}

static bool gui_update_state(ServiceUpdateState* out) {
    if (!out) return false;
    AcquireSRWLockShared(&g_guiUpdateLock);
    bool valid = g_guiUpdate.valid;
    if (valid) *out = g_guiUpdate.state;
    ReleaseSRWLockShared(&g_guiUpdateLock);
    return valid;
}

// What, if anything, the user should be alerted to.  The single source for all
// three passive surfaces -- the orange Updates button, the tray tooltip suffix
// and the tray menu entry -- so they cannot disagree about whether there is
// news.  See update_presentation_policy.h for which decisions qualify and why
// NO_ASSET deliberately does not.
//
// A portable .7z copy is NOT filtered out here even though it cannot install in
// place.  It used to be described as if it were; it never was, and the code was
// right and the comment wrong.  Its user still wants to know a new release
// exists, and both surfaces open the dialog, which explains the portable case
// and offers the releases page.  Suppressing it would make portable users the
// only ones who are never told anything at all.
static GcUpdateAlert gui_update_alert() {
    ServiceUpdateState stateValue = {};
    if (!gui_update_state(&stateValue)) return GC_UPDATE_ALERT_NONE;
    return gc_update_alert_kind((GcUpdateDecision)stateValue.decision,
                                stateValue.availableVersion[0] != '\0');
}

static bool gui_update_is_available() {
    return gui_update_alert() != GC_UPDATE_ALERT_NONE;
}

#ifndef GREEN_CURVE_SERVICE_BINARY
// The update the last window was closed for did not arrive.  Said once, in the
// status line and as a balloon; the Updates dialog alone would have to be
// opened to find out.  True once the balloon was shown.
static bool gui_update_tell_unfinished_install() {
    static bool s_statusTold = false;
    static bool s_balloonTold = false;
    ServiceUpdateState state = {};
    if (s_balloonTold || !gui_update_state(&state) ||
        !gc_update_detail_says_not_completed(state.phase == SERVICE_UPDATE_PHASE_FAILED, state.detail))
        return false;
    if (!s_statusTold) {
        s_statusTold = true;
        debug_log("gui update: %s\n", state.detail);
        set_profile_status_text("%s", state.detail);
    }
    if (!g_app.trayIconAdded) return false;
    NOTIFYICONDATAA nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_app.hMainWnd;
    nid.uID = 1;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_WARNING | NIIF_NOSOUND;
    StringCchCopyA(nid.szInfoTitle, ARRAY_COUNT(nid.szInfoTitle), ui_text_shown_ansi("Green Curve was not updated").c_str());
    StringCchCopyA(nid.szInfo, ARRAY_COUNT(nid.szInfo), ui_text_shown_ansi(state.detail).c_str());
    s_balloonTold = Shell_NotifyIconA(NIM_MODIFY, &nid) != FALSE;
    return s_balloonTold;
}

// Repaint the Updates button when the alert flips.
//
// The button is owner-drawn from `gui_update_alert()`, and the state behind it
// changes on a service response rather than on any window message, so nothing
// would otherwise invalidate it: the orange outline would appear only when
// something else happened to repaint the button row.  Called from the tray
// refresh, which already runs on every poll tick, so this costs one integer
// compare per second and an InvalidateRect only on the transition.
//
// The last-painted value is the mirror, not the live one -- the same idiom
// ui_checkbox_state.h uses for the owner-drawn checkboxes, and for the same
// reason: an owner-drawn control stores nothing that could be asked instead.
static void gui_update_refresh_alert_presentation() {
    // Per process.  Declared here rather than in g_app because nothing outside
    // this transition may clear it -- a persisted or externally-resettable flag
    // is how a "once" notification becomes a recurring one.
    static bool s_notified = false;
    // "Ready to install" for the same package would replace the reason at once.
    if (gui_update_tell_unfinished_install()) s_notified = true;

    GcUpdateAlert alert = gui_update_alert();

    // Evaluated on every tick, not only when the paint mirror changes: a tick
    // where the alert is already set but no tray icon existed yet, or the shell
    // refused the balloon, must be able to notify later.
    if (gc_update_should_notify(alert, g_app.trayIconAdded, s_notified)) {
        ServiceUpdateState stateValue = {};
        const char* version =
            gui_update_state(&stateValue) ? stateValue.availableVersion : "";
        char title[64] = {};
        char body[256] = {};
        if (gc_update_compose_notification(alert, version, title, sizeof(title),
                                           body, sizeof(body))) {
            NOTIFYICONDATAA nid = {};
            nid.cbSize = sizeof(nid);
            nid.hWnd = g_app.hMainWnd;
            nid.uID = 1;
            nid.uFlags = NIF_INFO;
            // Silent by choice: this app sits in the tray of a machine somebody
            // is usually playing on, and a chime for "there is a new version"
            // is how a tray icon earns a right-click and a Quit.
            nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
            StringCchCopyA(nid.szInfoTitle, ARRAY_COUNT(nid.szInfoTitle), ui_text_shown_ansi(title).c_str());
            StringCchCopyA(nid.szInfo, ARRAY_COUNT(nid.szInfo), ui_text_shown_ansi(body).c_str());
            if (Shell_NotifyIconA(NIM_MODIFY, &nid)) {
                s_notified = true;
                debug_log("gui update: tray notification shown (\"%s\" / \"%s\")\n",
                          title, body);
            } else {
                // Not consumed: the shell can refuse while the notification
                // area is busy, and the next tick is a free retry.
                debug_log("gui update: tray notification refused by the shell "
                          "(error %lu); will retry\n", GetLastError());
            }
        }
    }

    // Independent of the update alert above, and deliberately so: a channel
    // being replayed at us produces alert == NONE, which is the state that
    // would otherwise swallow the only warning the user ever gets about it.
    {
        static bool s_channelNotified = false;
        ServiceUpdateState channelValue = {};
        GcUpdateChannelState channel =
            gui_update_state(&channelValue)
                ? (GcUpdateChannelState)channelValue.channelState
                : GC_UPDATE_CHANNEL_OK;
        if (gc_update_should_notify_channel(channel, g_app.trayIconAdded,
                                            s_channelNotified)) {
            char title[64] = {};
            char body[256] = {};
            if (gc_update_compose_channel_notification(channel, title, sizeof(title),
                                                       body, sizeof(body))) {
                NOTIFYICONDATAA nid = {};
                nid.cbSize = sizeof(nid);
                nid.hWnd = g_app.hMainWnd;
                nid.uID = 1;
                nid.uFlags = NIF_INFO;
                nid.dwInfoFlags = NIIF_WARNING | NIIF_NOSOUND;
                StringCchCopyA(nid.szInfoTitle, ARRAY_COUNT(nid.szInfoTitle), ui_text_shown_ansi(title).c_str());
                StringCchCopyA(nid.szInfo, ARRAY_COUNT(nid.szInfo), ui_text_shown_ansi(body).c_str());
                if (Shell_NotifyIconA(NIM_MODIFY, &nid)) {
                    s_channelNotified = true;
                    debug_log("gui update: channel warning shown (state=%d): %s\n",
                              (int)channel, body);
                }
            }
        }
    }

    if ((int)alert == g_app.updateAlertPainted) return;
    debug_log("gui update: alert changed %d -> %d; repainting the Updates button\n",
              g_app.updateAlertPainted, (int)alert);
    g_app.updateAlertPainted = (int)alert;
    if (g_app.hUpdateBtn) InvalidateRect(g_app.hUpdateBtn, nullptr, TRUE);
}
#endif
