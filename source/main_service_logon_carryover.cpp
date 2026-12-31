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
// removed before it is used, and a driver failure never carries the same one a
// second time, so a sign-in that hangs the driver cannot repeat itself.  The key
// lives below the service's own key, which only administrators can change,
// and is volatile: it never survives a boot.

static const WCHAR* const SERVICE_CARRIED_LOGON_VALUE = L"Identity";

static LSTATUS service_carried_logon_key(HKEY* key, bool create) {
    const WCHAR* const path = L"SYSTEM\\CurrentControlSet\\Services\\GreenCurveService\\PendingLogon";
    if (!create)
        return RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, key);
    return RegCreateKeyExW(HKEY_LOCAL_MACHINE, path, 0, nullptr, REG_OPTION_VOLATILE,
        KEY_SET_VALUE, nullptr, key, nullptr);
}

// The sign-in this process was started with, if any.  Only the main thread
// writes it, before clients are served.
static ServiceLifecycleIdentity g_serviceResumedLogonIdentity = {};

static void service_carry_pending_logon_over_restart(bool afterDriverFailure) {
    DWORD activeSessionId = (DWORD)-1;
    const bool activeKnown = get_active_interactive_session_id(&activeSessionId);
    // A thread the fault handler ended may have taken this lock with it.  A
    // healthy process only has to wait for whoever holds it for a moment.
    if (!afterDriverFailure) {
        EnterCriticalSection(&g_appLock);
    } else if (!TryEnterCriticalSection(&g_appLock)) {
        debug_log("logon carry-over: state lock is busy; a waiting sign-in is not carried\n");
        return;
    }
    ServiceLifecycleIdentity identity = service_logon_to_carry(&g_serviceLifecycleState,
        &g_serviceLifecycleInbox.taskHandoffs, activeKnown, activeSessionId);
    const bool unresolved = activeKnown &&
        ((g_serviceLifecycleInbox.unresolvedLogonPending &&
          g_serviceLifecycleInbox.unresolvedLogonSessionId == activeSessionId) ||
         (g_serviceLifecycleInbox.logonSessionEventPending &&
          g_serviceLifecycleInbox.logonSessionEventSessionId == activeSessionId));
    LeaveCriticalSection(&g_appLock);
    if (unresolved && (!identity.valid || identity.sessionId != activeSessionId)) {
        // Only the event is here so far; the next process will not see it again.
        char why[160] = {};
        ServiceLifecycleIdentity resolved = {};
        if (service_resolve_session_identity(activeSessionId, &resolved, why, sizeof(why)))
            identity = resolved;
        else
            debug_log("logon carry-over: sign-in of session %lu has no identity yet: %s\n",
                (unsigned long)activeSessionId, why);
    }
    if (!identity.valid) return;
    if (!service_logon_may_cross_restart(&identity, &g_serviceResumedLogonIdentity, afterDriverFailure)) {
        debug_log("logon carry-over: sign-in of session %lu already crossed a restart and the driver failed again; given up\n",
            (unsigned long)identity.sessionId);
        return;
    }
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

static bool service_start_reason(DWORD* reason) {
    typedef BOOL (WINAPI *QueryFn)(SERVICE_STATUS_HANDLE, DWORD, PVOID*);
    const HMODULE library = GetModuleHandleW(L"advapi32.dll");
    const QueryFn query = library ? reinterpret_cast<QueryFn>(reinterpret_cast<void*>(
        GetProcAddress(library, "QueryServiceDynamicInformation"))) : nullptr;
    PVOID info = nullptr;
    const DWORD startReasonLevel = 1;  // SERVICE_DYNAMIC_INFORMATION_LEVEL_START_REASON
    if (!query || !query(g_serviceStatusHandle, startReasonLevel, &info) || !info) return false;
    *reason = *static_cast<const DWORD*>(info);  // SERVICE_START_REASON::dwReason
    LocalFree(info);
    return true;
}

// Called once RUNNING, so every later sign-in raises an event of its own; the
// same one twice is coalesced by its identity.
static void service_adopt_logon_from_before_boot_start() {
    DWORD reason = 0;
    const bool known = service_start_reason(&reason);
    if (!service_start_is_boot(known, reason)) {
        debug_log("logon before start: not a start at boot (known=%d reason=0x%lx); nothing adopted\n",
            known ? 1 : 0, (unsigned long)reason);
        return;
    }
    DWORD sessionId = (DWORD)-1;
    ServiceLifecycleIdentity identity = {};
    char why[160] = {};
    if (!get_active_interactive_session_id(&sessionId) ||
        !service_resolve_session_identity(sessionId, &identity, why, sizeof(why))) {
        debug_log("logon before start: nobody is signed in yet%s%s\n", why[0] ? ": " : "", why);
        return;
    }
    const bool queued = service_lifecycle_post_logon_handoff(&identity);
    debug_log("logon before start: session %lu was signed in first; queued=%d\n",
        (unsigned long)sessionId, queued ? 1 : 0);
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
    if (usable) g_serviceResumedLogonIdentity = identity;
    const bool queued = usable && service_lifecycle_post_logon_handoff(&identity);
    debug_log("logon carry-over: sign-in from before the restart %s (read=%ld remove=%ld size=%lu)\n",
        queued ? "is waiting again" : "was not usable", (long)readStatus, (long)removeStatus,
        (unsigned long)size);
}
