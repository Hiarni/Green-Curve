// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_LINUX_TUI_LAYOUT_INTERNAL_H
#define GREEN_CURVE_LINUX_TUI_LAYOUT_INTERNAL_H

#include "linux_tui_layout.h"
#include "linux_tui_text.h"

#include <string>

class TuiCanvas {
public:
    TuiCanvas(const TuiViewModel& vm, TuiLayout* layout);
    void clear(TuiStyle style = TUI_STYLE_DEFAULT);
    void cell(int x, int y, const char* glyph, TuiStyle style);
    void text(int x, int y, int width, const char* value, TuiStyle style,
              bool right = false);
    // As it is: typed values and texts that are translated already.
    void raw(int x, int y, int width, const char* value, TuiStyle style,
             bool right = false);
    void fill(int x, int y, int width, int height, TuiStyle style);
    void hline(int x, int y, int width, TuiStyle style);
    void vline(int x, int y, int height, TuiStyle style);
    void box(const TuiRect& rect, const char* title, const char* meta = nullptr);
    int button(const TuiRect& rect, const char* label, ActionType type,
               int index = 0, int value = 0, bool selected = false);
    int field(const TuiRect& rect, const char* value, TuiField field,
              int index = 0);
    void checkbox(int x, int y, int state, TuiStyle style);
    void register_action(const TuiRect& rect, ActionType type,
                         int index = 0, int value = 0, int context = 0);
    bool editing(TuiField field, int index) const;
    const TuiViewModel& view() const { return vm_; }
    TuiLayout* layout() const { return layout_; }

private:
    const TuiViewModel& vm_;
    TuiLayout* layout_;
};

// Word-wraps `value` into `area`; text that does not fit ends in an ellipsis.
inline void tui_draw_wrapped(TuiCanvas* c, const TuiRect& area, const char* value, TuiStyle style) {
    std::string rest = tui_shown(value);
    for (int row = 0; row < area.height && !rest.empty(); ++row) {
        std::string line = rest;
        if (tui_display_columns(rest) > area.width) {
            const int limit = tui_column_to_byte_offset(rest, area.width + 1);
            const size_t space = rest.rfind(' ', (size_t)limit);
            const size_t cut = space != std::string::npos && space > 0 ? space : (size_t)limit;
            line = rest.substr(0, cut);
            rest.erase(0, cut + (cut < rest.size() && rest[cut] == ' ' ? 1 : 0));
            if (row + 1 == area.height) {
                if (tui_display_columns(line) >= area.width)
                    line.resize((size_t)tui_column_to_byte_offset(line, area.width));
                line += "…";
            }
        } else {
            rest.clear();
        }
        c->raw(area.x, area.y + row, area.width, line.c_str(), style);
    }
}

void tui_draw_vf_tab(TuiCanvas* canvas, const TuiRect& content);
void tui_draw_fan_tab(TuiCanvas* canvas, const TuiRect& content);
void tui_draw_profiles_tab(TuiCanvas* canvas, const TuiRect& content);
void tui_draw_advanced_tab(TuiCanvas* canvas, const TuiRect& content);
void tui_draw_capture_dialog(TuiCanvas* canvas);
void tui_draw_startup_picker(TuiCanvas* canvas);

void tui_format_int(char* buffer, size_t size, int value, bool sign = false);
void tui_format_gpu_summary(const TuiViewModel& vm, char* buffer, size_t size);

#endif
