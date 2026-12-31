// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// One explicit edge tells a duplicate launch that first-window creation has
// completed (successfully or not).  This replaces polling for a window class.
#ifndef GREEN_CURVE_SINGLE_INSTANCE_READY_H
#define GREEN_CURVE_SINGLE_INSTANCE_READY_H

static void signal_single_instance_window_ready() {
    // A second start without administrator rights may ask an elevated window to
    // come to the front, and nothing else.
    if (g_app.hMainWnd && !ChangeWindowMessageFilterEx(g_app.hMainWnd,
            APP_WM_ACTIVATE_EXISTING_INSTANCE, MSGFLT_ALLOW, nullptr))
        debug_log("single instance: activation by a normal start not allowed (error %lu)\n", GetLastError());
    // Explorer runs without those rights too.  Its news about a new taskbar only
    // makes the window add its own icon again.
    if (g_app.hMainWnd && g_taskbarCreatedMessage &&
        !ChangeWindowMessageFilterEx(g_app.hMainWnd, g_taskbarCreatedMessage, MSGFLT_ALLOW, nullptr))
        debug_log("tray icon: news about a new taskbar not allowed (error %lu)\n", GetLastError());
    HANDLE ready = OpenEventA(EVENT_MODIFY_STATE, FALSE,
                              APP_SINGLE_INSTANCE_READY_NAME);
    if (!ready) return;
    SetEvent(ready);
    CloseHandle(ready);
}

#endif
