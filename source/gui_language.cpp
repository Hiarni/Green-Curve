// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The language switch beside "Advanced...".  Until someone picks a language the
// program follows Windows (config.ini [ui] language = auto).  Changing it takes
// effect at once: every window keeps its English text (ui_text_win.h).

static void gui_language_load() {
    char setting[16] = {};
    get_config_string(g_app.configPath, "ui", "language", "auto", setting, sizeof(setting));
    ui_text_translator().set(ui_text::choose(setting, ui_text_system_is_german()));
    debug_log("gui language: setting=%s german=%d\n", setting,
              ui_text_translator().language() == ui_text::GERMAN ? 1 : 0);
}

static void create_language_combo(HWND parent, HINSTANCE instance) {
    g_app.hLanguageLabel = ui_create_window(
        0, "STATIC", "Language:", WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, dp(58), dp(18), parent, (HMENU)(INT_PTR)LANGUAGE_LABEL_ID, instance, nullptr);
    g_app.hLanguageCombo = ui_create_window(
        0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
        0, 0, dp(104), dp(220), parent, (HMENU)(INT_PTR)LANGUAGE_COMBO_ID, instance, nullptr);
    SendMessageA(g_app.hLanguageCombo, CB_ADDSTRING, 0, (LPARAM)"Deutsch");
    SendMessageA(g_app.hLanguageCombo, CB_ADDSTRING, 0, (LPARAM)"English");
    SendMessageA(g_app.hLanguageCombo, CB_SETCURSEL,
        ui_text_translator().language() == ui_text::GERMAN ? 0 : 1, 0);
}

static BOOL CALLBACK gui_language_refresh_window(HWND window, LPARAM) {
    ui_text_refresh(window);
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    return TRUE;
}

static void gui_language_selected() {
    const LRESULT selection = SendMessageA(g_app.hLanguageCombo, CB_GETCURSEL, 0, 0);
    if (selection == CB_ERR) return;
    const ui_text::Language language = selection == 0 ? ui_text::GERMAN : ui_text::ENGLISH;
    if (language == ui_text_translator().language()) return;
    ui_text_translator().set(language);
    const bool saved = set_config_string(g_app.configPath, "ui", "language",
                                         language == ui_text::GERMAN ? "de" : "en");
    debug_log("gui language: german=%d saved=%d\n", language == ui_text::GERMAN ? 1 : 0, saved ? 1 : 0);
    if (!saved) set_profile_status_text("The language could not be saved.");
    EnumThreadWindows(GetCurrentThreadId(), gui_language_refresh_window, 0);
    // What follows the length of a text, and what Windows keeps a copy of.
    fit_themed_checkbox_to_label(g_app.hServiceEnableCheck);
    fit_themed_checkbox_to_label(g_app.hShareAllUsersCheck);
    layout_main_window(g_app.hMainWnd);
    service_status_tooltip_refresh();
    oc_range_hints_invalidate();
    refresh_oc_range_hints();
    update_tray_icon();
}
