// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// A plain restart (new driver files on disk, or a driver fault with nothing to
// restore) replays nothing.  A sign-in whose profile was still waiting for the
// GPU is no replay: its write has not happened yet, and no second sign-in will
// ask for it.  So its identity crosses the restart, and nothing else does.
//
// The new process treats it like the sign-in task's own handoff: the profile is
// read again, and the write needs that very login to be the active one.  It is
// removed before it is used, so a restart caused by it cannot repeat it.  The
// key lives below the service's own key, which only administrators can change,
// and is volatile: it never survives a boot.

static const WCHAR* const SERVICE_CARRIED_LOGON_VALUE = L"Identity";

static LSTATUS service_carried_logon_key(HKEY* key, bool create) {
    const WCHAR* const path = L"SYSTEM\\CurrentControlSet\\Services\\GreenCurveService\\PendingLogon";
    if (!create)
        return RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, key);
    return RegCreateKeyExW(HKEY_LOCAL_MACHINE, path, 0, nullptr, REG_OPTION_VOLATILE,
        KEY_SET_VALUE, nullptr, key, nullptr);
}

static void service_carry_pending_logon_over_restart() {
    // A thread the fault handler ended may have taken this lock with it.
    if (!TryEnterCriticalSection(&g_appLock)) {
        debug_log("logon carry-over: state lock is busy; a waiting sign-in is not carried\n");
        return;
    }
    ServiceLifecycleIdentity identity = {};
    if (g_serviceLifecycleState.logonPending)
        identity = g_serviceLifecycleState.pendingLogonIdentity;
    else if (g_serviceLifecycleInbox.taskHandoffs.count != 0)
        identity = g_serviceLifecycleInbox.taskHandoffs.items[g_serviceLifecycleInbox.taskHandoffs.count - 1];
    LeaveCriticalSection(&g_appLock);
    if (!identity.valid) return;
    HKEY key = nullptr;
    LSTATUS status = service_carried_logon_key(&key, true);
    if (status == ERROR_SUCCESS) {
        status = RegSetValueExW(key, SERVICE_CARRIED_LOGON_VALUE, 0, REG_BINARY,
            reinterpret_cast<const BYTE*>(&identity), sizeof(identity));
        RegCloseKey(key);
    }
    debug_log("logon carry-over: sign-in of session %lu waits for the next process (status=%ld)\n",
        (unsigned long)identity.sessionId, (long)status);
}

static void service_resume_carried_logon() {
    HKEY key = nullptr;
    if (service_carried_logon_key(&key, false) != ERROR_SUCCESS) return;
    ServiceLifecycleIdentity identity = {};
    DWORD type = 0, size = sizeof(identity);
    const LSTATUS readStatus = RegQueryValueExW(key, SERVICE_CARRIED_LOGON_VALUE, nullptr,
        &type, reinterpret_cast<BYTE*>(&identity), &size);
    const LSTATUS removeStatus = RegDeleteValueW(key, SERVICE_CARRIED_LOGON_VALUE);
    RegCloseKey(key);
    if (readStatus == ERROR_FILE_NOT_FOUND) return;
    const bool usable = readStatus == ERROR_SUCCESS && removeStatus == ERROR_SUCCESS &&
        type == REG_BINARY && service_carried_logon_is_usable(&identity, size);
    const bool queued = usable && service_lifecycle_post_logon_handoff(&identity);
    debug_log("logon carry-over: sign-in from before the restart %s (read=%ld remove=%ld size=%lu)\n",
        queued ? "is waiting again" : "was not usable", (long)readStatus, (long)removeStatus,
        (unsigned long)size);
}
