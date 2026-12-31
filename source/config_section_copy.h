// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Carrying a section over into a whole-file rewrite, key by key.  Include after
// win32_utf8_paths.h.
#ifndef GREEN_CURVE_CONFIG_SECTION_COPY_H
#define GREEN_CURVE_CONFIG_SECTION_COPY_H

#include <stdlib.h>
#include <string.h>

// Largest key list and value a rewrite carries over.  The files themselves are
// bounded at 1 MiB, so a real one never reaches either limit.
enum : DWORD {
    CONFIG_SECTION_COPY_KEYS_BYTES = 1024u * 1024u,
    CONFIG_SECTION_COPY_VALUE_BYTES = 64u * 1024u,
};

// Emits every "key=value" of `section` through emit(key, value).  False when a
// name or value did not fit: the rewrite would otherwise drop the rest of a
// section the user never touched, so the caller must abandon it.
template <class Emit>
static bool config_section_copy_values(const char* path, const char* section,
    Emit&& emit, DWORD keysBytes = CONFIG_SECTION_COPY_KEYS_BYTES,
    DWORD valueBytes = CONFIG_SECTION_COPY_VALUE_BYTES) {
    char* keys = (char*)calloc(1, keysBytes);
    char* value = (char*)calloc(1, valueBytes);
    bool ok = keys && value;
    if (ok) {
        // The profile API reports a cut-off list as size-2, a cut-off value as
        // size-1.
        const DWORD used = gc_GetPrivateProfileStringUtf8(
            section, nullptr, "", keys, keysBytes, path);
        ok = used < keysBytes - 2;
    }
    for (const char* key = keys; ok && *key; key += strlen(key) + 1) {
        const DWORD used = gc_GetPrivateProfileStringUtf8(
            section, key, "", value, valueBytes, path);
        ok = used < valueBytes - 1;
        if (ok) emit(key, value);
    }
    free(value);
    free(keys);
    return ok;
}

#endif // GREEN_CURVE_CONFIG_SECTION_COPY_H
