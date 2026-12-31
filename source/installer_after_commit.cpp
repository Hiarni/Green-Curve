// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Setup-only housekeeping outside the installation folder.  All of it is best
// effort: the installation is committed by then and is never failed over it.
#include "installer_common.h"
#include "installer_after_commit_policy.h"
#include "installer_move_cleanup.h"

// An uninstall hands files it cannot delete to the next restart by NAME.  A
// program installed again into the same folder before that restart would lose
// exactly those files.
void gc_cancel_pending_deletions(const WCHAR* directory) {
    HKEY key = nullptr;
    LONG status = RegOpenKeyExW(HKEY_LOCAL_MACHINE,
        L"SYSTEM\\CurrentControlSet\\Control\\Session Manager", 0,
        KEY_QUERY_VALUE | KEY_SET_VALUE, &key);
    if (status != ERROR_SUCCESS) {
        gc_log_step("pending deletions: could not be read (error %ld)", status);
        return;
    }
    const WCHAR* name = L"PendingFileRenameOperations";
    DWORD type = 0, bytes = 0;
    status = RegQueryValueExW(key, name, nullptr, &type, nullptr, &bytes);
    std::wstring operations;
    if (status == ERROR_SUCCESS && type == REG_MULTI_SZ && bytes >= sizeof(WCHAR)) {
        operations.resize(bytes / sizeof(WCHAR));
        bytes = (DWORD)(operations.size() * sizeof(WCHAR));
        status = RegQueryValueExW(key, name, nullptr, &type, (LPBYTE)&operations[0], &bytes);
        if (status != ERROR_SUCCESS) operations.clear();
    }
    const wchar_t* const* names = nullptr;
    size_t nameCount = 0;
    gc_setup_owned_leaf_names(&names, &nameCount);
    std::wstring kept;
    const int dropped = operations.empty() ? 0
        : gc_pending_deletions_without(operations, directory, names, nameCount, &kept);
    if (dropped) {
        status = kept.size() <= 1 ? RegDeleteValueW(key, name)
            : RegSetValueExW(key, name, 0, REG_MULTI_SZ, (const BYTE*)kept.data(),
                             (DWORD)(kept.size() * sizeof(WCHAR)));
        gc_log_step("pending deletions: %d left by an earlier uninstall cancelled (result %ld)",
                    dropped, status);
    }
    RegCloseKey(key);
}
