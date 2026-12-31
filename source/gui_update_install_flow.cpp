// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The Install button of the Updates dialog, from the click to the request.
//
// Three steps, because the middle one waits for the service and must not do so
// on the message thread:
//
//   1. the click: confirm, then ask the command worker for the state the
//      service holds (gui_update_begin_install)
//   2. the worker reads it, for as long as the service's contract allows
//   3. its completion: write the capture and request the install
//      (gui_update_continue_install)
//
// Only step 2 can take long, and the buttons are disabled for as long as a
// command is in flight, so a second click cannot start a second install.
// Closing the dialog in between cancels nothing: the user already confirmed,
// exactly as with an INSTALL that is on the wire.

// Writes counted when the state for the capture was requested.
static LONG g_guiUpdateInstallWriteSerial = 0;

static HWND gui_update_install_owner() {
    return g_updateDialog.hwnd ? g_updateDialog.hwnd : g_app.hMainWnd;
}

static bool gui_update_request_capture_state() {
    g_guiUpdateInstallWriteSerial = InterlockedExchangeAdd(&g_guiUpdateWriteSerial, 0);
    return gui_update_command_begin(SERVICE_CMD_GET_SNAPSHOT, 0, 0, false, false);
}

static void gui_update_begin_install(HWND hwnd) {
    // The service cannot see the user's session, so the fullscreen check lives
    // here.  It warns rather than refuses: the user asked, and a courtesy check
    // is not something to hard-block on.
    const bool unapplied = gui_state_dirty();
    char prompt[768] = {};
    gc_update_install_prompt(prompt, sizeof(prompt),
                             gui_update_foreground_app_active(), unapplied);
    if (gc_message_box(hwnd, prompt, "Green Curve",
                       MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    debug_log("gui update: install confirmed (unapplied changes=%d); reading the active settings\n",
              unapplied ? 1 : 0);
    if (!gui_update_request_capture_state())
        gud_report_error(hwnd, "Installing the update", "Another update request is still running");
}

// Capture the applied settings BEFORE the install is requested.  Setup's own
// capture cannot work here: the updater launches it in session 0, where the
// service refuses its helpers.  This process is in the authorized session and
// already connected, so it does the job itself.  A failed read differs from a
// confirmed empty state: proceeding can lose the user's applied GPU settings.
static void gui_update_continue_install(const GuiUpdateCommandCompletion* completion) {
    if (g_guiUpdateInstallWriteSerial != InterlockedExchangeAdd(&g_guiUpdateWriteSerial, 0)) {
        debug_log("gui update: settings changed while they were being read; reading them again\n");
        if (gui_update_request_capture_state()) return;
    }
    GcSettingsCaptureResult capture = gui_update_capture_settings_for_restore(
        completion->success ? completion->state : nullptr, completion->err);
    if (capture == GC_SETTINGS_CAPTURE_FAILED &&
        gc_message_box(gui_update_install_owner(),
            "Green Curve could not save your currently applied settings "
            "for this update. The GPU will return to stock when the "
            "service stops. Install anyway?",
            "Green Curve", MB_YESNO | MB_ICONWARNING) != IDYES) {
        return;
    }
    const bool captured = capture == GC_SETTINGS_CAPTURE_SAVED;
    // The capture travels with the request: if the service refuses the install,
    // the completion handler discards it again.
    g_guiUpdateInstallRequested = gui_update_request_install(captured);
    if (!g_guiUpdateInstallRequested && captured)
        gui_update_discard_pending_restore();
}
