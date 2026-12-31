// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The report about a new card.  Nothing is sent: the user copies the text and
// pastes it into an issue.

struct GuiNewCardReport {
    HWND hwnd = nullptr, parent = nullptr, copy = nullptr;
    HFONT heading = nullptr;
    std::string text;
    GuiProfileDialogBrushes brushes;
};
static GuiNewCardReport g_newCardReport;
static HFONT gui_new_card_heading_font();
enum { NEW_CARD_REPORT_HEADING = 100, NEW_CARD_REPORT_INTRO, NEW_CARD_REPORT_TEXT, NEW_CARD_REPORT_COPY, NEW_CARD_REPORT_GITHUB };

static bool gui_copy_text(HWND owner, const std::string& text) {
    const std::wstring wide = ui_text_widen(CP_UTF8, text.c_str());
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wide.size() + 1) * sizeof(WCHAR));
    if (!memory) return false;
    void* target = GlobalLock(memory);
    if (target) {
        memcpy(target, wide.c_str(), (wide.size() + 1) * sizeof(WCHAR));
        GlobalUnlock(memory);
    }
    bool copied = false;
    if (target && OpenClipboard(owner)) {
        EmptyClipboard();
        copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        CloseClipboard();
    }
    if (!copied) GlobalFree(memory);
    return copied;
}

static LRESULT CALLBACK gui_new_card_report_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto& d = g_newCardReport;
    switch (msg) {
        case WM_COMMAND:
            if (HIWORD(wParam) != BN_CLICKED) break;
            if (LOWORD(wParam) == NEW_CARD_REPORT_COPY) {
                if (gui_copy_text(hwnd, d.text)) gui_profile_dialog_set_text(d.copy, "Copied");
                return 0;
            }
            if (LOWORD(wParam) == NEW_CARD_REPORT_GITHUB) {
                debug_log("new card: opening the page for a new issue\n");
                ShellExecuteA(nullptr, "open", "https://github.com/" GC_UPDATE_REPO_OWNER "/" GC_UPDATE_REPO_NAME "/issues/new",
                    nullptr, nullptr, SW_SHOWNORMAL);
                return 0;
            }
            break;
        case WM_DRAWITEM:
            if (lParam) draw_themed_button((const DRAWITEMSTRUCT*)lParam);
            return TRUE;
        case WM_CTLCOLORSTATIC:  // a read-only text field asks as a static too
            if (GetDlgCtrlID((HWND)lParam) == NEW_CARD_REPORT_TEXT)
                return gui_profile_dialog_color(d.brushes, WM_CTLCOLOREDIT, (HDC)wParam, (HWND)lParam, true);
            return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam,
                GetDlgCtrlID((HWND)lParam) == NEW_CARD_REPORT_HEADING);
        case WM_CTLCOLORBTN: return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam, true);
        case WM_ERASEBKGND: gui_profile_dialog_paint_background(hwnd, (HDC)wParam); return 1;
        case WM_CLOSE: DestroyWindow(hwnd); return 0;
        case WM_DESTROY: {
            HWND parent = d.parent;
            gui_profile_dialog_release(d.brushes);
            if (d.heading) DeleteObject(d.heading);
            d = GuiNewCardReport{};
            if (parent && IsWindow(parent)) { EnableWindow(parent, TRUE); SetForegroundWindow(parent); }
            return 0;
        }
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void gui_new_card_report_open(HWND parent) {
    auto& d = g_newCardReport;
    if (d.hwnd) { SetForegroundWindow(d.hwnd); return; }
    d.text = gui_new_card_report();
    d.hwnd = gui_profile_dialog_create(L"GreenCurveNewCardReportDialog", "Report", gui_new_card_report_proc, 540, 316);
    if (!d.hwnd) return;
    d.parent = parent;
    HWND heading = gui_profile_dialog_label(d.hwnd, "Report for GitHub", NEW_CARD_REPORT_HEADING);
    HWND intro = gui_profile_dialog_label(d.hwnd, "Contains only technical data, no names and no paths.", NEW_CARD_REPORT_INTRO);
    HWND text = ui_create_window_w(0, L"EDIT", ui_text_widen(CP_UTF8, d.text.c_str()).c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY, 0, 0, 1, 1, d.hwnd,
        (HMENU)(INT_PTR)NEW_CARD_REPORT_TEXT, g_app.hInst, nullptr);
    style_input_control(text);
    d.copy = gui_profile_dialog_button(d.hwnd, "Copy", NEW_CARD_REPORT_COPY);
    HWND github = gui_profile_dialog_button(d.hwnd, "Open GitHub", NEW_CARD_REPORT_GITHUB);
    gui_profile_dialog_place(heading, 20, 14, 500, 24);
    gui_profile_dialog_place(intro, 20, 42, 500, 18);
    gui_profile_dialog_place(text, 20, 70, 500, 176);
    gui_profile_dialog_place(d.copy, 20, 264, 130, 30);
    gui_profile_dialog_place(github, 160, 264, 130, 30);
    gui_profile_dialog_show(d.hwnd, d.copy);
    d.heading = gui_new_card_heading_font();
    if (d.heading) SendMessageW(heading, WM_SETFONT, (WPARAM)d.heading, TRUE);
    EnableWindow(parent, FALSE);
    debug_log("new card: report shown, %u bytes\n", (unsigned)d.text.size());
}
