// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_WIN32_FILE_IDENTITY_H
#define GREEN_CURVE_WIN32_FILE_IDENTITY_H

#include <windows.h>

// Whether two paths name the same file on disk, whatever their spelling: slash
// direction, short names, substituted drives.  False when either cannot be
// opened, so callers keep their text comparison for that case.
static inline bool win32_paths_name_same_file(const WCHAR* a, const WCHAR* b) {
    BY_HANDLE_FILE_INFORMATION info[2] = {};
    const WCHAR* paths[2] = {a, b};
    for (int i = 0; i < 2; ++i) {
        HANDLE file = CreateFileW(paths[i], FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
        const BOOL ok = GetFileInformationByHandle(file, &info[i]);
        CloseHandle(file);
        if (!ok) return false;
    }
    return info[0].dwVolumeSerialNumber == info[1].dwVolumeSerialNumber &&
        info[0].nFileIndexHigh == info[1].nFileIndexHigh &&
        info[0].nFileIndexLow == info[1].nFileIndexLow;
}

// Whether `file` is the file of its own name inside `directory`, whatever the
// spelling of either.
static inline bool win32_directory_holds_file(const WCHAR* directory, const WCHAR* file) {
    const WCHAR* name = file;
    for (const WCHAR* p = file; *p; ++p)
        if (*p == L'\\' || *p == L'/') name = p + 1;
    WCHAR inside[MAX_PATH] = {};
    const int directoryLength = lstrlenW(directory), nameLength = lstrlenW(name);
    if (!directoryLength || !nameLength || directoryLength + 1 + nameLength >= MAX_PATH) return false;
    CopyMemory(inside, directory, (SIZE_T)directoryLength * sizeof(WCHAR));
    inside[directoryLength] = L'\\';
    CopyMemory(inside + directoryLength + 1, name, (SIZE_T)(nameLength + 1) * sizeof(WCHAR));
    return win32_paths_name_same_file(inside, file);
}

#endif // GREEN_CURVE_WIN32_FILE_IDENTITY_H
