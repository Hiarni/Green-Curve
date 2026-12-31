// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Which control the mouse is over.  Buttons, input fields and drop-down lists
// answer it with a lighter face or frame, so it is visible what can be clicked.

static HWND s_hotControl = nullptr;

static bool theme_control_is_hot(HWND hwnd) {
    return hwnd && hwnd == s_hotControl && IsWindowEnabled(hwnd);
}

// True when the picture of `hwnd` has to change.
static bool theme_hot_message(HWND hwnd, UINT msg) {
    if (msg == WM_MOUSEMOVE && s_hotControl != hwnd) {
        TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
        if (!TrackMouseEvent(&track)) return false;  // no leave message, so never stay lit
        s_hotControl = hwnd;
        return true;
    }
    if ((msg == WM_MOUSELEAVE || msg == WM_NCDESTROY) && s_hotControl == hwnd) {
        s_hotControl = nullptr;
        return msg == WM_MOUSELEAVE;
    }
    return false;
}

static LRESULT CALLBACK button_hover_subclass_proc(HWND hwnd, UINT msg, WPARAM wParam,
        LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    if (theme_hot_message(hwnd, msg)) InvalidateRect(hwnd, nullptr, FALSE);
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, button_hover_subclass_proc, id);
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// Every themed button passes through its painter, so that is where it joins.
static void theme_button_track_hover(HWND hwnd) {
    if (hwnd) SetWindowSubclass(hwnd, button_hover_subclass_proc, 0x4748, 0);
}
