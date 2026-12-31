// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Names the user gives the profile slots (config.ini [profile_names]).  They
// are only shown: every file, log line and request keeps the slot number.
#ifndef GREEN_CURVE_PROFILE_NAME_POLICY_H
#define GREEN_CURVE_PROFILE_NAME_POLICY_H

#include <stddef.h>

#include <string>

enum { PROFILE_NAME_MAX_CHARS = 24 };

// Bytes of the UTF-8 character at `at`, 0 when it is none.
static inline size_t profile_name_char_bytes(const std::string& text, size_t at) {
    const unsigned char lead = (unsigned char)text[at];
    const size_t bytes = lead < 0x80 ? 1 : lead >= 0xC2 && lead < 0xE0 ? 2 : lead >= 0xE0 && lead < 0xF0 ? 3
        : lead >= 0xF0 && lead < 0xF5 ? 4 : 0;
    if (!bytes || at + bytes > text.size()) return 0;
    for (size_t i = 1; i < bytes; ++i) if (((unsigned char)text[at + i] & 0xC0) != 0x80) return 0;
    return bytes;
}

// What is stored and shown.  Quotes at the ends would be taken off by the INI
// reader, and "|" separates the parts of a status text.
static inline std::string profile_name_clean(const std::string& typed) {
    std::string name;
    size_t chars = 0;
    for (size_t at = 0; at < typed.size() && chars < PROFILE_NAME_MAX_CHARS;) {
        const size_t bytes = profile_name_char_bytes(typed, at);
        if (!bytes) { ++at; continue; }
        const unsigned char c = (unsigned char)typed[at];
        if (bytes > 1) name.append(typed, at, bytes);
        else if (c < 0x20 || c == 0x7F) name += ' ';
        else name += c == '|' ? '/' : c == '"' ? '\'' : (char)c;
        at += bytes;
        if (name.size() == 1 && (name[0] == ' ' || name[0] == '\'')) name.clear();
        else ++chars;
    }
    while (!name.empty() && (name.back() == ' ' || name.back() == '\'')) name.pop_back();
    return name;
}

// "Slot 2" or "2 · Quiet"
static inline std::string profile_name_label(int slot, const std::string& name) {
    return name.empty() ? "Slot " + std::to_string(slot) : std::to_string(slot) + " \xC2\xB7 " + name;
}

// An entry of the slot lists.  A named slot only says so when it is empty.
static inline std::string profile_name_list_label(int slot, const std::string& name, bool saved) {
    const std::string label = profile_name_label(slot, name);
    return name.empty() ? label + (saved ? " - Saved" : " - Empty") : saved ? label : label + " - Empty";
}

#endif
