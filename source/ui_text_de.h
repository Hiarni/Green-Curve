// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The German table.  Its parts are written by tools/ui_text_build.py from
// source/text/de_*.txt; the Linux build has no setup program.  The uninstaller
// carries only its own words: with those of setup it would look like a program
// that installs something (tools/installer_build.py checks the finished file).

#ifndef GREEN_CURVE_UI_TEXT_DE_H
#define GREEN_CURVE_UI_TEXT_DE_H

#include "ui_text.h"

namespace ui_text {

inline constexpr Entry kGerman[] = {
#if defined(GREEN_CURVE_UNINSTALLER)
#include "text/de_uninstall.inc"
#else
#include "text/de_main.inc"
#include "text/de_dialogs.inc"
#include "text/de_curve.inc"
#include "text/de_details.inc"
#include "text/de_service.inc"
#include "text/de_uninstall.inc"
#if defined(_WIN32)
#include "text/de_setup.inc"
#endif
#endif
};
inline constexpr size_t kGermanCount = sizeof(kGerman) / sizeof(kGerman[0]);

}  // namespace ui_text

#endif // GREEN_CURVE_UI_TEXT_DE_H
