// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Text half of an atomic section update: the existing file without the
// replaced sections, followed by the new ones.  Pure, so the regression
// harness runs it without the service's secure writer.
#ifndef GREEN_CURVE_CONFIG_SECTION_REPLACE_H
#define GREEN_CURVE_CONFIG_SECTION_REPLACE_H

#include <stdlib.h>
#include <string.h>

// `keepSection(line)` decides for a header line.  Lines before the first
// header always stay.  The caller frees `*textOut`; false means out of memory.
template <typename KeepSection>
static inline bool config_sections_replace_text(const char* existing, const char* added,
    KeepSection keepSection, char** textOut, size_t* lengthOut) {
    *textOut = nullptr;
    *lengthOut = 0;
    const size_t addedLength = strlen(added);
    // Everything kept, everything added, and at most two inserted line breaks.
    char* text = (char*)malloc((existing ? strlen(existing) : 0) + addedLength + 5);
    if (!text) return false;
    size_t used = 0;
    // Without this a last line that has no line break of its own would swallow
    // the header of the section appended after it.
    const auto end_line = [&]() {
        if (used && text[used - 1] != '\n') {
            memcpy(text + used, "\r\n", 2);
            used += 2;
        }
    };
    bool keep = true;
    // Three bytes in front of the first header would hide that section here and
    // from the profile API, which knows no UTF-8 mark at all.
    if (existing && !strncmp(existing, "\xef\xbb\xbf", 3)) existing += 3;
    for (const char* line = existing; line && *line;) {
        const char* end = line + strcspn(line, "\r\n");
        if (*end == '\r') ++end;
        if (*end == '\n') ++end;
        // The profile API accepts an indented header, so it ends a section too.
        const char* header = line + strspn(line, " \t");
        if (*header == '[') keep = keepSection(header);
        if (keep) {
            memcpy(text + used, line, (size_t)(end - line));
            used += (size_t)(end - line);
        }
        line = end;
    }
    if (addedLength) end_line();
    memcpy(text + used, added, addedLength);
    used += addedLength;
    end_line();
    text[used] = 0;
    *textOut = text;
    *lengthOut = used;
    return true;
}

#endif // GREEN_CURVE_CONFIG_SECTION_REPLACE_H
