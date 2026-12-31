// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Reads a configuration file once and answers from that text.  The profile API
// reports a file it could not open as an empty one, so a writer that asks it
// key by key cannot tell "no setting" from "not readable just now".
#ifndef GREEN_CURVE_CONFIG_PROFILE_TEXT_H
#define GREEN_CURVE_CONFIG_PROFILE_TEXT_H

#include <string>
#include "profile_config_encoding.h"
#include "profile_file_read.h"

namespace config_profile_text {

using profile_codec::View;

// A missing file is empty text; every other failure is false.
static inline bool read(const char* path, std::string& text, char* why, size_t whySize) {
    ProfileCodecError error{};
    std::string bytes;
    if (profile_file_read(path, bytes, profile_slot::MAX_CONFIG_BYTES, true, error) &&
        profile_config::decode(bytes, text, &error)) return true;
    if (why && whySize) snprintf(why, whySize, "The configuration file could not be read: %s", error.message);
    return false;
}

static inline int integer(View text, View section, View key, int fallback);

// For a key the profile API reported as empty: false when the file could not be
// read, so "not set" is only ever said of a file that was.
static inline bool unset_integer(const char* path, View section, View key, int fallback, int& value) {
    std::string text;
    if (!read(path, text, nullptr, 0)) return false;
    value = integer(text, section, key, fallback);
    return true;
}

// Like the profile API: the first section and key of that name count, a value
// that is no plain number is the fallback.
static inline int integer(View text, View section, View key, int fallback) {
    if (text.substr(0, 3) == "\xef\xbb\xbf") text.remove_prefix(3);
    bool inside = false;
    View line;
    while (profile_slot::next_line(text, line)) {
        if (!line.empty() && line.front() == '[') {
            if (inside) return fallback;
            const size_t end = line.find(']');
            inside = end != View::npos &&
                profile_slot::ascii_equal(profile_codec::trim(line.substr(1, end - 1)), section);
            continue;
        }
        const size_t equals = inside ? line.find('=') : View::npos;
        if (equals == View::npos ||
            !profile_slot::ascii_equal(profile_codec::trim(line.substr(0, equals)), key)) continue;
        View value = profile_codec::trim(line.substr(equals + 1));
        if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
            value = profile_codec::trim(value.substr(1, value.size() - 2));
        const bool negative = !value.empty() && value.front() == '-';
        if (!value.empty() && (negative || value.front() == '+')) value.remove_prefix(1);
        if (value.empty() || value.size() > 9) return fallback;
        int number = 0;
        for (char c : value) {
            if (c < '0' || c > '9') return fallback;
            number = number * 10 + (c - '0');
        }
        return negative ? -number : number;
    }
    return fallback;
}

// The key=value lines of the first section of that name, one per line.
static inline std::string section_lines(View text, View section) {
    if (text.substr(0, 3) == "\xef\xbb\xbf") text.remove_prefix(3);
    std::string lines;
    bool inside = false;
    View line;
    while (profile_slot::next_line(text, line)) {
        if (!line.empty() && line.front() == '[') {
            if (inside) break;
            const size_t end = line.find(']');
            inside = end != View::npos &&
                profile_slot::ascii_equal(profile_codec::trim(line.substr(1, end - 1)), section);
        } else if (inside && !line.empty() && line.front() != ';' && line.find('=') != View::npos) {
            lines.append(line.data(), line.size());
            lines += '\n';
        }
    }
    return lines;
}

static inline bool has_section(View text, View section) {
    if (text.substr(0, 3) == "\xef\xbb\xbf") text.remove_prefix(3);
    View line;
    while (profile_slot::next_line(text, line)) {
        const size_t end = !line.empty() && line.front() == '[' ? line.find(']') : View::npos;
        if (end != View::npos &&
            profile_slot::ascii_equal(profile_codec::trim(line.substr(1, end - 1)), section)) return true;
    }
    return false;
}

// The file was read and holds nothing of this slot, not even an unfinished
// publication.  Anything else may still become readable.
static inline bool slot_absent(View text, int slot) {
    const std::string name = "profile" + std::to_string(slot);
    for (const char* suffix : {"", "_curve", "_fan_curve", "_publish"})
        if (has_section(text, name + suffix)) return false;
    if (slot != 1) return true;
    for (const char* older : {"controls", "curve", "fan_curve"})
        if (has_section(text, older)) return false;
    return true;
}

// The section as it should be written with `key` set, every other line kept.
// Without a value the key goes, and an empty section with it.
static inline std::string section_with_value(View text, View section, View key, const char* value) {
    if (text.substr(0, 3) == "\xef\xbb\xbf") text.remove_prefix(3);
    std::string lines;
    bool inside = false, placed = false;
    const std::string wanted = value ? std::string(key) + "=" + value + "\r\n" : std::string();
    View line;
    while (profile_slot::next_line(text, line)) {
        if (!line.empty() && line.front() == '[') {
            if (inside) break;
            const size_t end = line.find(']');
            inside = end != View::npos &&
                profile_slot::ascii_equal(profile_codec::trim(line.substr(1, end - 1)), section);
            continue;
        }
        if (!inside || line.empty()) continue;
        const size_t equals = line.front() == ';' ? View::npos : line.find('=');
        if (equals != View::npos &&
            profile_slot::ascii_equal(profile_codec::trim(line.substr(0, equals)), key)) {
            if (!placed) lines += wanted;
            placed = true;
            continue;
        }
        lines.append(line.data(), line.size());
        lines += "\r\n";
    }
    if (!placed) lines += wanted;
    return lines.empty() ? lines : "[" + std::string(section) + "]\r\n" + lines + "\r\n";
}

// The stored sections of one slot under their slot names, values untouched.
// Slot 1 falls back to the unnumbered sections of older files, as loading does.
// Only key=value lines are taken over: a line the profile API could read as
// another section's header must not reach the destination file.
static inline bool slot_sections(View text, int slot, std::string& output, char* why, size_t whySize) {
    static constexpr const char* suffixes[] = {"", "_curve", "_fan_curve"};
    static constexpr const char* unnumbered[] = {"controls", "curve", "fan_curve"};
    const std::string name = "profile" + std::to_string(slot);
    ProfileCodecError error{};
    for (int pass = 0; pass < (slot == 1 ? 2 : 1); ++pass) {
        std::string result;
        bool any = false;
        for (int i = 0; i < 3; ++i) {
            std::string body;
            bool found = false;
            if (!profile_slot::extract_named(text, pass ? std::string(unnumbered[i]) : name + suffixes[i],
                    body, found, &error)) {
                if (why && whySize) snprintf(why, whySize, "%s", error.message);
                return false;
            }
            if (!found) continue;
            std::string lines;
            View rest = body, line;
            while (profile_slot::next_line(rest, line)) {
                if (line.empty() || line.front() == ';' || line.front() == '[' ||
                    line.find('=') == View::npos || line.find('\r') != View::npos) continue;
                lines.append(line.data(), line.size());
                lines += "\r\n";
            }
            if (lines.empty()) continue;
            any = true;
            result += "[" + name + suffixes[i] + "]\r\n" + lines + "\r\n";
        }
        if (any) { output.swap(result); return true; }
    }
    if (why && whySize) snprintf(why, whySize, "Profile %d is empty", slot);
    return false;
}

} // namespace config_profile_text
#endif // GREEN_CURVE_CONFIG_PROFILE_TEXT_H
