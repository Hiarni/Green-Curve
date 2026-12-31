// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Language of the terminal interface.  Texts stay English everywhere and are
// translated by TuiCanvas when drawn (llm-wiki/ui-translation.md).

#ifndef GREEN_CURVE_LINUX_TUI_TEXT_H
#define GREEN_CURVE_LINUX_TUI_TEXT_H

#include "ui_text.h"

namespace ui_text {
inline constexpr Entry kGermanTui[] = {
#include "text/de_linux.inc"
#include "text/de_service.inc"
#include "text/de_curve.inc"
};
}  // namespace ui_text

inline ui_text::Translator& tui_text() {
    static ui_text::Translator translator(ui_text::kGermanTui,
        sizeof(ui_text::kGermanTui) / sizeof(ui_text::kGermanTui[0]));
    return translator;
}

inline std::string tui_shown(const char* english) { return english ? tui_text()(english) : std::string(); }

// The first of the three that is set decides, as in every POSIX program.
inline bool tui_locale_is_german(const char* lcAll, const char* lcMessages, const char* lang) {
    for (const char* value : { lcAll, lcMessages, lang })
        if (value && value[0]) return strncmp(value, "de", 2) == 0;
    return false;
}

#endif // GREEN_CURVE_LINUX_TUI_TEXT_H
