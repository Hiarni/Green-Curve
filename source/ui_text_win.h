// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_UI_TEXT_WIN_H
#define GREEN_CURVE_UI_TEXT_WIN_H

#include <windows.h>

#include <string>
#include <unordered_map>
#include <vector>

#include "ui_text.h"
#include "ui_text_de.h"

// Every place of the Windows program that shows text goes through one of these
// functions.  A window keeps its English text on record, so the language can
// change while the program runs and a comparison still sees the English text.

inline bool ui_text_system_is_german() {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN;
}

// One per program.  English until the program says otherwise, so a command line
// run or a test reads the same everywhere.
inline ui_text::Translator& ui_text_translator() {
    static ui_text::Translator translator(ui_text::kGerman, ui_text::kGermanCount);
    return translator;
}

inline std::wstring ui_text_widen(UINT page, const char* text) {
    const int length = MultiByteToWideChar(page, 0, text, -1, nullptr, 0);
    std::wstring wide(length > 0 ? (size_t)length : 1, L'\0');
    if (length > 0) MultiByteToWideChar(page, 0, text, -1, &wide[0], length);
    wide.resize(wide.size() - 1);
    return wide;
}

// Texts of the program are UTF-8; one from Windows may be in the code page.
inline std::wstring ui_text_widen_source(const char* text) {
    return ui_text_widen(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, nullptr, 0) > 0
        ? CP_UTF8 : CP_ACP, text);
}

inline std::string ui_text_narrow(UINT page, const wchar_t* text) {
    const int length = WideCharToMultiByte(page, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string narrow(length > 0 ? (size_t)length : 1, '\0');
    if (length > 0) WideCharToMultiByte(page, 0, text, -1, &narrow[0], length, nullptr, nullptr);
    narrow.resize(narrow.size() - 1);
    return narrow;
}

inline std::string ui_text_shown_utf8(const char* english) {
    return ui_text_translator()(english ? english : "");
}

inline std::wstring ui_text_shown_w(const wchar_t* english) {
    if (!english) return std::wstring();
    if (ui_text_translator().language() == ui_text::ENGLISH) return english;
    return ui_text_widen(CP_UTF8, ui_text_translator()(ui_text_narrow(CP_UTF8, english)).c_str());
}

// Shown through Unicode calls only: the umlauts must not depend on the code page.
inline std::wstring ui_text_shown(const char* english) {
    return english ? ui_text_shown_w(ui_text_widen_source(english).c_str()) : std::wstring();
}

// For the notification area and the tooltips, which still take bytes.
inline std::string ui_text_shown_ansi(const char* english) {
    return ui_text_translator().language() == ui_text::ENGLISH ? std::string(english ? english : "")
        : ui_text_narrow(CP_ACP, ui_text_shown(english).c_str());
}

// An entry in UTF-8: a name typed by the user does not depend on the code page.
inline LRESULT ui_combo_add(HWND combo, const char* english) {
    return SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)ui_text_widen_source(english ? english : "").c_str());
}

// Lists keep their English entries; the painter asks here.
inline std::wstring ui_combo_item_shown(HWND combo, int index) {
    const LRESULT length = index < 0 ? CB_ERR : SendMessageW(combo, CB_GETLBTEXTLEN, (WPARAM)index, 0);
    if (length <= 0) return std::wstring();
    std::wstring text((size_t)length + 1, L'\0');
    if (SendMessageW(combo, CB_GETLBTEXT, (WPARAM)index, (LPARAM)&text[0]) == CB_ERR) return std::wstring();
    return ui_text_shown_w(text.c_str());
}

inline std::unordered_map<HWND, std::wstring>& ui_text_originals() {
    static std::unordered_map<HWND, std::wstring> originals;
    return originals;
}

inline bool ui_text_is_user_content(HWND hwnd) {
    char name[16] = {};
    GetClassNameA(hwnd, name, (int)sizeof(name));
    return lstrcmpiA(name, "Edit") == 0 || lstrcmpiA(name, "ComboBox") == 0 || lstrcmpiA(name, "ListBox") == 0;
}

inline BOOL ui_text_set_w(HWND hwnd, const wchar_t* english) {
    if (!hwnd || ui_text_is_user_content(hwnd)) return SetWindowTextW(hwnd, english);
    ui_text_originals()[hwnd] = english ? english : L"";
    return SetWindowTextW(hwnd, ui_text_shown_w(english).c_str());
}

inline BOOL ui_text_set(HWND hwnd, const char* english) {
    if (!hwnd || ui_text_is_user_content(hwnd)) return SetWindowTextA(hwnd, english);
    return ui_text_set_w(hwnd, ui_text_widen_source(english ? english : "").c_str());
}

// The English text of a window, as it was set.
inline std::wstring ui_text_original(HWND hwnd) {
    const auto known = ui_text_originals().find(hwnd);
    if (known != ui_text_originals().end()) return known->second;
    WCHAR text[1024] = {};
    GetWindowTextW(hwnd, text, (int)(sizeof(text) / sizeof(text[0])));
    return text;
}

// Drop windows that are gone: Windows gives their handles out again.
inline void ui_text_forget_closed() {
    auto& originals = ui_text_originals();
    for (auto it = originals.begin(); it != originals.end();)
        it = IsWindow(it->first) ? std::next(it) : originals.erase(it);
}

inline HWND ui_text_adopt(HWND hwnd, const wchar_t* english) {
    if (hwnd && english && english[0] && !ui_text_is_user_content(hwnd)) ui_text_set_w(hwnd, english);
    else if (hwnd) ui_text_originals().erase(hwnd);
    return hwnd;
}

inline HWND ui_create_window(DWORD exStyle, LPCSTR windowClass, LPCSTR english, DWORD style,
        int x, int y, int w, int h, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param) {
    return ui_text_adopt(CreateWindowExA(exStyle, windowClass, english, style, x, y, w, h, parent, menu, instance, param),
        english ? ui_text_widen_source(english).c_str() : nullptr);
}

inline HWND ui_create_window_w(DWORD exStyle, LPCWSTR windowClass, LPCWSTR english, DWORD style,
        int x, int y, int w, int h, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param) {
    return ui_text_adopt(CreateWindowExW(exStyle, windowClass, english, style, x, y, w, h, parent, menu, instance, param),
        english);
}

inline BOOL CALLBACK ui_text_refresh_one(HWND hwnd, LPARAM) {
    const auto known = ui_text_originals().find(hwnd);
    if (known != ui_text_originals().end())
        SetWindowTextW(hwnd, ui_text_shown_w(known->second.c_str()).c_str());
    return TRUE;
}

// After a change of language: the window itself and everything in it.
inline void ui_text_refresh(HWND window) {
    ui_text_forget_closed();
    ui_text_refresh_one(window, 0);
    EnumChildWindows(window, ui_text_refresh_one, 0);
}

inline void ui_text_out(HDC dc, int x, int y, const char* english) {
    const std::wstring text = ui_text_shown(english);
    TextOutW(dc, x, y, text.c_str(), (int)text.size());
}

inline SIZE ui_text_extent(HDC dc, const char* english) {
    const std::wstring text = ui_text_shown(english);
    SIZE size = {};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    return size;
}

inline int ui_text_draw(HDC dc, const char* english, RECT* rc, UINT format) {
    return DrawTextW(dc, ui_text_shown(english).c_str(), -1, rc, format | DT_NOPREFIX);
}

// A menu takes "&" for an underline.  No text of ours has one, so each is part
// of a name: "R&D".
inline BOOL ui_append_menu(HMENU menu, UINT flags, UINT_PTR id, const char* english) {
    if (!english) return AppendMenuW(menu, flags, id, nullptr);
    return AppendMenuW(menu, flags, id, ui_text::menu_escape(ui_text_shown(english)).c_str());
}

// `config` is a TASKDIALOGCONFIG with English texts.
template <class Dialog, class Config>
inline HRESULT ui_text_task_dialog(Dialog dialog, const Config& english, int* button, BOOL* checked) {
    Config config = english;
    const std::wstring title = ui_text_shown_w(english.pszWindowTitle);
    const std::wstring heading = ui_text_shown_w(english.pszMainInstruction);
    const std::wstring content = ui_text_shown_w(english.pszContent);
    const std::wstring check = ui_text_shown_w(english.pszVerificationText);
    config.pszWindowTitle = title.c_str();
    config.pszMainInstruction = heading.c_str();
    config.pszContent = content.c_str();
    config.pszVerificationText = check.c_str();
    return dialog(&config, button, nullptr, checked);
}

#endif // GREEN_CURVE_UI_TEXT_WIN_H
