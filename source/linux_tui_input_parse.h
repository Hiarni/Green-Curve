// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_LINUX_TUI_INPUT_PARSE_H
#define GREEN_CURVE_LINUX_TUI_INPUT_PARSE_H
#include "linux_tui_internal.h"

#include <errno.h>
#include <stdlib.h>
#include <string>

// Terminal bytes to input events.  Without any terminal call, so the tests run it.
inline bool parse_mouse_sequence(const std::string& sequence, TuiInputEvent* event) {
    if (!event || sequence.size() < 6) return false;
    const char* p = sequence.c_str();
    if (p[0] != '\x1b' || p[1] != '[' || p[2] != '<') return false;
    p += 3;
    char* end = nullptr;
    errno = 0;
    long button = strtol(p, &end, 10);
    if (!end || *end != ';' || errno != 0) return false;
    p = end + 1;
    errno = 0;
    long x = strtol(p, &end, 10);
    if (!end || *end != ';' || errno != 0) return false;
    p = end + 1;
    errno = 0;
    long y = strtol(p, &end, 10);
    if (!end || (*end != 'M' && *end != 'm') || errno != 0) return false;
    if (end[1] != '\0') return false;
    // F-04-003: errno catches only values outside long, so on a 64-bit host a
    // terminal reporting a coordinate between INT_MAX and LONG_MAX would be
    // silently truncated into a plausible-looking int. No real terminal does
    // that, but this parses untrusted terminal input, and refusing an
    // unrepresentable sequence is cheaper than reasoning about what the
    // truncated value would hit.
    if (button < 0 || button > 0xFFFF) return false;
    if (x < 0 || x > 0xFFFF) return false;
    if (y < 0 || y > 0xFFFF) return false;
    event->type = TUI_INPUT_MOUSE;
    event->mouseX = (int)x;
    event->mouseY = (int)y;
    event->mouseButton = (int)button;
    event->mousePress = (*end == 'M');
    return true;
}

inline bool tui_parse_next_event(std::string* buffer, TuiInputEvent* event) {
    if (!buffer || !event || buffer->empty()) return false;
    *event = TuiInputEvent{};
    unsigned char first = (unsigned char)(*buffer)[0];
    if (first != 27) {
        buffer->erase(0, 1);
        if (first == '\r' || first == '\n') event->type = TUI_INPUT_ENTER;
        else if (first == '\t') event->type = TUI_INPUT_TAB;
        else if (first == 8 || first == 127) event->type = TUI_INPUT_BACKSPACE;
        else if (first == 3) event->type = TUI_INPUT_ESCAPE;
        else { event->type = TUI_INPUT_CHARACTER; event->character = (char)first; }
        return true;
    }
    if (buffer->size() == 1) {
        return false;
    }
    if (buffer->size() >= 3 && (*buffer)[1] == '[' && (*buffer)[2] == '<') {
        size_t end = buffer->find_first_of("Mm", 3);
        if (end == std::string::npos) return false;
        std::string sequence = buffer->substr(0, end + 1);
        buffer->erase(0, end + 1);
        return parse_mouse_sequence(sequence, event);
    }
    // Only ESC [ and ESC O open a longer sequence.  Alt+key is ESC plus that
    // key, and two ESC are two presses; waiting for more would swallow the
    // start of the next key or click and read its rest as typed digits.
    if ((*buffer)[1] == 27) {
        // Some terminals send Alt+arrow as ESC and the arrow's own sequence.
        // The key counts, not an Esc nobody pressed. A click after ESC does not
        // come from Alt, so there the Esc was real.
        const bool key = buffer->size() >= 3 && ((*buffer)[2] == '[' || (*buffer)[2] == 'O');
        if (key && buffer->size() == 3) return false;
        buffer->erase(0, 1);
        if (!key || (*buffer)[2] == '<') {
            event->type = TUI_INPUT_ESCAPE;
            return true;
        }
    }
    if ((*buffer)[1] != '[' && (*buffer)[1] != 'O') {
        buffer->erase(0, 2);
        event->type = TUI_INPUT_NONE;
        return true;
    }
    size_t end = 2;
    while (end < buffer->size()) {
        unsigned char value = (unsigned char)(*buffer)[end];
        if (value >= 0x40 && value <= 0x7E) break;
        ++end;
    }
    if (end >= buffer->size()) return false;
    std::string sequence = buffer->substr(0, end + 1);
    buffer->erase(0, end + 1);
    if (sequence == "\x1b[A" || sequence == "\x1bOA") event->type = TUI_INPUT_UP;
    else if (sequence == "\x1b[B" || sequence == "\x1bOB") event->type = TUI_INPUT_DOWN;
    else if (sequence == "\x1b[C" || sequence == "\x1bOC") event->type = TUI_INPUT_RIGHT;
    else if (sequence == "\x1b[D" || sequence == "\x1bOD") event->type = TUI_INPUT_LEFT;
    else if (sequence == "\x1b[Z") event->type = TUI_INPUT_SHIFT_TAB;
    else if (sequence == "\x1b[5~") event->type = TUI_INPUT_PAGE_UP;
    else if (sequence == "\x1b[6~") event->type = TUI_INPUT_PAGE_DOWN;
    else if (sequence == "\x1b[5;5~") event->type = TUI_INPUT_CTRL_PAGE_UP;
    else if (sequence == "\x1b[6;5~") event->type = TUI_INPUT_CTRL_PAGE_DOWN;
    else if (sequence == "\x1b[H" || sequence == "\x1b[1~") event->type = TUI_INPUT_HOME;
    else if (sequence == "\x1b[F" || sequence == "\x1b[4~") event->type = TUI_INPUT_END;
    else if (sequence == "\x1bOP" || sequence == "\x1b[11~") event->type = TUI_INPUT_F1;
    else event->type = TUI_INPUT_NONE;
    return true;
}

#endif
