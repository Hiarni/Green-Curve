// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The small "..." button beside the profile list and its dialog.

struct GuiProfileNameDialog {
    HWND hwnd = nullptr, edit = nullptr;
    int slot = 0;
    GuiProfileDialogBrushes brushes;
};
static GuiProfileNameDialog g_profileNameDialog;
enum { PROFILE_NAME_DLG_CAPTION = 100, PROFILE_NAME_DLG_EDIT, PROFILE_NAME_DLG_NOTE };

static void create_profile_name_button(HWND parent, HINSTANCE instance) {
    g_app.hProfileNameBtn = ui_create_window(0, "BUTTON", "...", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        0, 0, dp(28), dp(24), parent, (HMENU)(INT_PTR)PROFILE_NAME_BTN_ID, instance, nullptr);
}

static void gui_profile_name_commit(HWND hwnd) {
    auto& d = g_profileNameDialog;
    wchar_t typed[PROFILE_NAME_MAX_CHARS * 2 + 1] = {};
    GetWindowTextW(d.edit, typed, ARRAY_COUNT(typed));
    const int slot = d.slot;
    const bool saved = profile_name_save(slot, ui_text_narrow(CP_UTF8, typed));
    if (!saved) {
        gc_message_box(hwnd, "The name could not be saved.", "Green Curve", MB_OK | MB_ICONERROR);
        return;
    }
    DestroyWindow(hwnd);
    refresh_profile_controls_selecting(slot);
    invalidate_tray_profile_cache();
    update_tray_icon();
}

static LRESULT CALLBACK gui_profile_name_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto& d = g_profileNameDialog;
    switch (msg) {
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) { gui_profile_name_commit(hwnd); return 0; }
            if (LOWORD(wParam) == IDCANCEL) { DestroyWindow(hwnd); return 0; }
            break;
        case WM_DRAWITEM:
            if (lParam) draw_themed_button((const DRAWITEMSTRUCT*)lParam);
            return TRUE;
        case WM_CTLCOLORSTATIC:
            return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam,
                GetDlgCtrlID((HWND)lParam) == PROFILE_NAME_DLG_CAPTION);
        case WM_CTLCOLOREDIT: case WM_CTLCOLORBTN:
            return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam, true);
        case WM_ERASEBKGND: gui_profile_dialog_paint_background(hwnd, (HDC)wParam); return 1;
        case WM_THEMECHANGED: case WM_SETTINGCHANGE: apply_system_titlebar_theme(hwnd); allow_dark_mode_for_window(hwnd); break;
        case WM_CLOSE: DestroyWindow(hwnd); return 0;
        case WM_DESTROY:
            gui_profile_dialog_release(d.brushes);
            d = GuiProfileNameDialog{};
            gui_profile_dialog_restore_owner();
            return 0;
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void gui_profile_name_begin(int slot) {
    auto& d = g_profileNameDialog;
    if (d.hwnd) { SetForegroundWindow(d.hwnd); return; }
    d.slot = slot;
    d.hwnd = gui_profile_dialog_create(L"GreenCurveProfileNameDialog", "Name profile", gui_profile_name_proc, 420, 176);
    if (!d.hwnd) { debug_log("profile name: dialog could not be created, error=%lu\n", GetLastError()); return; }
    char caption[48] = {};
    StringCchPrintfA(caption, ARRAY_COUNT(caption), "Name for slot %d:", slot);
    HWND label = gui_profile_dialog_label(d.hwnd, caption, PROFILE_NAME_DLG_CAPTION);
    d.edit = ui_create_window_w(0, L"EDIT", ui_text_widen(CP_UTF8, profile_name(slot).c_str()).c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 1, 1, d.hwnd,
        (HMENU)(INT_PTR)PROFILE_NAME_DLG_EDIT, g_app.hInst, nullptr);
    style_input_control(d.edit);
    SendMessageW(d.edit, EM_SETLIMITTEXT, PROFILE_NAME_MAX_CHARS, 0);
    char noteText[160] = {};
    StringCchPrintfA(noteText, ARRAY_COUNT(noteText), "Shown in the window, beside the clock and in automatic switching. "
        "Empty means \"Slot %d\" again.", slot);
    HWND note = gui_profile_dialog_label(d.hwnd, noteText, PROFILE_NAME_DLG_NOTE);
    HWND ok = gui_profile_dialog_button(d.hwnd, "OK", IDOK);
    HWND cancel = gui_profile_dialog_button(d.hwnd, "Cancel", IDCANCEL);
    gui_profile_dialog_place(label, 20, 16, 380, 18);
    gui_profile_dialog_place(d.edit, 20, 40, 380, 24);
    gui_profile_dialog_place(note, 20, 76, 380, 40);
    gui_profile_dialog_place(ok, 204, 130, 94, 28);
    gui_profile_dialog_place(cancel, 306, 130, 94, 28);
    gui_profile_dialog_show(d.hwnd, d.edit);
    SendMessageW(d.edit, EM_SETSEL, 0, -1);
}
