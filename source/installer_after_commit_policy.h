// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Pure decisions about what a finished install still has to put right outside
// its own folder: deletions an earlier uninstall left for the next restart, and
// startup entries that name the folder the program moved away from.
#ifndef GREEN_CURVE_INSTALLER_AFTER_COMMIT_POLICY_H
#define GREEN_CURVE_INSTALLER_AFTER_COMMIT_POLICY_H

// Needs <stddef.h> and <string>; installer_common.h brings both in the order
// the Windows headers require.

static inline wchar_t gc_path_fold(wchar_t c) {
    if (c == L'/') return L'\\';
    return c >= L'A' && c <= L'Z' ? (wchar_t)(c - L'A' + L'a') : c;
}

static inline bool gc_wide_path_equals(const std::wstring& a, const std::wstring& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (gc_path_fold(a[i]) != gc_path_fold(b[i])) return false;
    return true;
}

// `operations` is the raw value: source and target strings in turn, each ended
// by a zero, the list by one more.  An empty target means "delete".  Returns
// how many deletions of `directory` itself or of a file in `names` directly
// inside it were dropped; everything else is kept byte for byte.
static inline int gc_pending_deletions_without(const std::wstring& operations,
                                               const std::wstring& directory,
                                               const wchar_t* const* names, size_t nameCount,
                                               std::wstring* out) {
    out->clear();
    int dropped = 0;
    size_t at = 0;
    while (at < operations.size() && operations[at]) {
        const size_t sourceEnd = operations.find(L'\0', at);
        if (sourceEnd == std::wstring::npos) break;
        const size_t targetEnd = operations.find(L'\0', sourceEnd + 1);
        if (targetEnd == std::wstring::npos) break;
        std::wstring source = operations.substr(at, sourceEnd - at);
        if (source.compare(0, 4, L"\\??\\") == 0) source.erase(0, 4);
        bool ours = targetEnd == sourceEnd + 1 && gc_wide_path_equals(source, directory);
        for (size_t i = 0; !ours && targetEnd == sourceEnd + 1 && i < nameCount; ++i)
            ours = gc_wide_path_equals(source, directory + L"\\" + names[i]);
        if (ours) ++dropped;
        else out->append(operations, at, targetEnd + 1 - at);
        at = targetEnd + 1;
    }
    // A list this reader does not understand to its end is left alone.
    if (at < operations.size() && operations[at]) { *out = operations; return 0; }
    out->push_back(L'\0');
    return dropped;
}

// The command line with its program replaced when that is exactly `previousExe`.
static inline bool gc_retarget_startup_command(const std::wstring& command,
                                               const std::wstring& previousExe,
                                               const std::wstring& newExe,
                                               std::wstring* out) {
    if (command.empty() || command[0] != L'"') return false;
    const size_t end = command.find(L'"', 1);
    if (end == std::wstring::npos ||
        !gc_wide_path_equals(command.substr(1, end - 1), previousExe)) return false;
    *out = L"\"" + newExe + command.substr(end);
    return true;
}

// The next install repeats the previous choice, except that an icon the user
// has deleted since then stays deleted.
static inline bool gc_shortcut_choice_still_stands(bool recorded, bool linkProvenMissing) {
    return recorded && !linkProvenMissing;
}

#endif  // GREEN_CURVE_INSTALLER_AFTER_COMMIT_POLICY_H
