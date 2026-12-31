// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// printf-style formatting whose %ls arguments come out as UTF-8.
//
// The plain functions convert wide text through the current C locale, which is
// "C" here: an umlaut became one byte that is not UTF-8, and any character
// beyond Latin-1 made the whole call fail, so a message naming such a folder
// was shown empty.
#ifndef GREEN_CURVE_UTF8_FORMAT_H
#define GREEN_CURVE_UTF8_FORMAT_H

#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// Returns the length written.  A result that does not fit is cut, never empty.
[[gnu::format(printf, 3, 0)]]
static inline size_t gc_vformat_utf8(char* out, size_t outSize, const char* fmt, va_list args) {
    if (!out || !outSize) return 0;
    memset(out, 0, outSize);
    // Windows before 10 1803 has no UTF-8 locale; null keeps the current one.
    static const _locale_t utf8 = _create_locale(LC_CTYPE, ".UTF-8");
    (void)_vsnprintf_l(out, outSize - 1, fmt, utf8, args);
    out[outSize - 1] = 0;
    return strlen(out);
}

#endif // GREEN_CURVE_UTF8_FORMAT_H
