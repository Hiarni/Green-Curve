// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// ============================================================================
// Per-user Windows startup task registration and synchronization
// ============================================================================

static bool xml_escape_wide(const WCHAR* text, WCHAR* out, size_t outCount, bool escapeQuotes) {
    if (!text || !out || outCount == 0) return false;
    size_t pos = 0;
    for (const WCHAR* p = text; *p; ++p) {
        const WCHAR* repl = nullptr;
        switch (*p) {
            case L'&': repl = L"&amp;"; break;
            case L'<': repl = L"&lt;"; break;
            case L'>': repl = L"&gt;"; break;
            case L'\"': repl = escapeQuotes ? L"&quot;" : nullptr; break;
            case L'\'': repl = escapeQuotes ? L"&apos;" : nullptr; break;
            default: break;
        }
        if (repl) {
            size_t replLen = wcslen(repl);
            if (pos + replLen >= outCount) return false;
            memcpy(out + pos, repl, replLen * sizeof(WCHAR));
            pos += replLen;
        } else {
            if (pos + 1 >= outCount) return false;
            out[pos++] = *p;
        }
    }
    out[pos] = 0;
    return true;
}

// Override for the current user's SAM name, used ONLY by the elevated
// startup-task helper so it can register a task scoped to the REQUESTING
// (often standard/restricted) user instead of the approving admin.  Set from
// the --for-user CLI flag in parse_cli_options.  Empty = no override.
static WCHAR g_forcedStartupUserSam[512] = {};

void set_forced_startup_user_sam(const WCHAR* samName) {
    if (samName && samName[0]) {
        StringCchCopyW(g_forcedStartupUserSam, ARRAY_COUNT(g_forcedStartupUserSam), samName);
    } else {
        g_forcedStartupUserSam[0] = 0;
    }
}

static bool get_startup_task_name(WCHAR* out, size_t outCount) {
    if (!out || outCount == 0) return false;
    WCHAR userName[512] = {};
    // g_forcedStartupUserSam is set when the elevated startup-task helper runs
    // on behalf of a standard/restricted user: the helper process runs as the
    // approving admin, so get_current_user_sam_name() would stamp the ADMIN's
    // identity.  The override forces the task to be scoped to the REQUESTING
    // user instead.  Empty = no override (use the real current user).
    if (g_forcedStartupUserSam[0]) {
        StringCchCopyW(userName, ARRAY_COUNT(userName), g_forcedStartupUserSam);
    } else if (!get_current_user_sam_name(userName, ARRAY_COUNT(userName))) {
        return false;
    }
    for (WCHAR* p = userName; *p; ++p) {
        if (*p == L'\\' || *p == L'/' || *p == L':' || *p == L'*' || *p == L'?' ||
            *p == L'"' || *p == L'<' || *p == L'>' || *p == L'|') {
            *p = L'_';
        }
    }
    HRESULT hr = StringCchPrintfW(out, outCount, L"%S%ls", STARTUP_TASK_PREFIX, userName);
    return SUCCEEDED(hr);
}

static bool build_startup_task_xml(std::wstring& xmlOut, const WCHAR* exePath, const WCHAR* cfgPath, char* err, size_t errSize) {
    if (!exePath || !cfgPath) {
        set_message(err, errSize, "Invalid startup task xml arguments");
        return false;
    }

    const WCHAR* description = L"Notify the Green Curve service of an authenticated user logon.";

    // The scheduled task is only a bounded per-user service handoff.  All live GPU
    // control, including automatic logon profiles, belongs to the service, so
    // elevation cannot make the task more reliable and would change its token.
    // Resident tray startup is a separate HKCU Run entry using --tray-start.
    const WCHAR* runLevel = L"LeastPrivilege";

    const WCHAR* xmlFmt =
        L"<?xml version=\"1.0\" encoding=\"UTF-16\"?>\r\n"
        L"<Task version=\"1.3\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">\r\n"
        L"  <RegistrationInfo>\r\n"
        L"    <Author>%ls</Author>\r\n"
        L"    <Description>%ls</Description>\r\n"
        L"  </RegistrationInfo>\r\n"
        L"  <Triggers>\r\n"
        L"    <LogonTrigger>\r\n"
        L"      <Enabled>true</Enabled>\r\n"
        L"      <UserId>%ls</UserId>\r\n"
        L"    </LogonTrigger>\r\n"
        L"  </Triggers>\r\n"
        L"  <Principals>\r\n"
        L"    <Principal id=\"Author\">\r\n"
        L"      <UserId>%ls</UserId>\r\n"
        L"      <LogonType>InteractiveToken</LogonType>\r\n"
        L"      <RunLevel>%ls</RunLevel>\r\n"
        L"    </Principal>\r\n"
        L"  </Principals>\r\n"
        L"  <Settings>\r\n"
        L"    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>\r\n"
        L"    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>\r\n"
        L"    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>\r\n"
        L"    <AllowHardTerminate>true</AllowHardTerminate>\r\n"
        L"    <StartWhenAvailable>true</StartWhenAvailable>\r\n"
        L"    <IdleSettings>\r\n"
        L"      <StopOnIdleEnd>false</StopOnIdleEnd>\r\n"
        L"      <RestartOnIdle>false</RestartOnIdle>\r\n"
        L"    </IdleSettings>\r\n"
        L"    <AllowStartOnDemand>true</AllowStartOnDemand>\r\n"
        L"    <Enabled>true</Enabled>\r\n"
        L"    <Hidden>false</Hidden>\r\n"
        L"    <RunOnlyIfIdle>false</RunOnlyIfIdle>\r\n"
        L"    <WakeToRun>false</WakeToRun>\r\n"
        L"    <ExecutionTimeLimit>%ls</ExecutionTimeLimit>\r\n"
        L"    <Priority>7</Priority>\r\n"
        L"  </Settings>\r\n"
        L"  <Actions Context=\"Author\">\r\n"
        L"    <Exec>\r\n"
        L"      <Command>%ls</Command>\r\n"
        L"      <WorkingDirectory>%ls</WorkingDirectory>\r\n"
        L"      <Arguments>%ls</Arguments>\r\n"
        L"    </Exec>\r\n"
        L"  </Actions>\r\n"
        L"</Task>\r\n";

    WCHAR userName[512] = {};
    // Honor the forced requesting-user override (elevated helper path) so the
    // task UserId/Author reflect the standard user, not the approving admin.
    if (g_forcedStartupUserSam[0]) {
        StringCchCopyW(userName, ARRAY_COUNT(userName), g_forcedStartupUserSam);
    } else if (!get_current_user_sam_name(userName, ARRAY_COUNT(userName))) {
        set_message(err, errSize, "Failed to determine current user");
        return false;
    }

    WCHAR exeEsc[2048] = {};
    WCHAR cfgEsc[2048] = {};
    WCHAR userEsc[1024] = {};
    WCHAR argsEsc[2048] = {};
    WCHAR workDir[MAX_PATH] = {};
    WCHAR workDirEsc[2048] = {};
    // The task can wait up to two minutes for the service to reach RUNNING and
    // deliver its authenticated handoff.  Three minutes leaves a bounded margin
    // for process startup/logging without allowing a stuck task to live forever.
    const WCHAR* executionTimeLimit = L"PT3M";
    StringCchCopyW(workDir, ARRAY_COUNT(workDir), exePath);
    WCHAR* slash = wcsrchr(workDir, L'\\');
    if (!slash) slash = wcsrchr(workDir, L'/');
    if (slash) *slash = 0;
    if (!xml_escape_wide(exePath, exeEsc, ARRAY_COUNT(exeEsc), false) ||
        !xml_escape_wide(cfgPath, cfgEsc, ARRAY_COUNT(cfgEsc), true) ||
        !xml_escape_wide(userName, userEsc, ARRAY_COUNT(userEsc), false) ||
        !xml_escape_wide(workDir, workDirEsc, ARRAY_COUNT(workDirEsc), false)) {
        set_message(err, errSize, "Failed escaping startup task XML");
        return false;
    }

    HRESULT argsHr = StringCchPrintfW(
        argsEsc,
        ARRAY_COUNT(argsEsc),
        L"--logon-start --config &quot;%ls&quot;",
        cfgEsc);
    if (FAILED(argsHr)) {
        set_message(err, errSize, "Startup task arguments too long");
        return false;
    }

    WCHAR xml[8192] = {};
    HRESULT hr = StringCchPrintfW(xml, ARRAY_COUNT(xml), xmlFmt, userEsc, description, userEsc, userEsc, runLevel, executionTimeLimit, exeEsc, workDirEsc, argsEsc);
    if (FAILED(hr)) {
        set_message(err, errSize, "Startup task XML too long");
        return false;
    }

    xmlOut = xml;
    return true;
}

static bool load_startup_enabled_from_config(const char* path, bool* enabled) {
    if (enabled) *enabled = false;
    if (!path || !enabled) return false;

    if (get_config_int(path, "profiles", "logon_slot", 0) > 0 ||
        get_config_int(path, "profiles", "logon_shared_slot", 0) > 0) {
        *enabled = true;
        return true;
    }

    char buf[16] = {};
    gc_GetPrivateProfileStringUtf8("startup", "apply_on_launch", "", buf, sizeof(buf), path);
    trim_ascii(buf);
    if (!buf[0]) return false;

    int value = 0;
    if (!parse_int_strict(buf, &value)) return false;
    *enabled = value != 0;
    return true;
}

#ifndef GREEN_CURVE_SERVICE_BINARY
struct StartupSyncThreadContext {
    HWND hwnd;
    LONG generation;
};

static LONG current_startup_sync_generation() {
    return InterlockedCompareExchange(&g_app.startupSyncGeneration, 0, 0);
}

static void invalidate_startup_sync_generation() {
    LONG generation = InterlockedIncrement(&g_app.startupSyncGeneration);
    debug_log("startup sync: invalidated older asynchronous work (generation=%ld)\n",
        generation);
}

static bool load_normalized_logon_selection(
    int* perUserSlotOut, int* sharedSlotOut) {
    if (perUserSlotOut) *perUserSlotOut = 0;
    if (sharedSlotOut) *sharedSlotOut = 0;
    HANDLE configMutex = nullptr;
    if (!g_app.configPath[0] ||
        !enter_config_storage_lock(&configMutex)) return false;
    DWORD attrs = gc_GetFileAttributesUtf8(g_app.configPath);
    int perUserSlot = 0;
    int sharedSlot = 0;
    bool coherent = attrs != INVALID_FILE_ATTRIBUTES &&
        (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
        read_config_int_strict_locked(g_app.configPath, "profiles",
            "logon_slot", 0, &perUserSlot) &&
        read_config_int_strict_locked(g_app.configPath, "profiles",
            "logon_shared_slot", 0, &sharedSlot) &&
        perUserSlot >= 0 && perUserSlot <= CONFIG_NUM_SLOTS &&
        sharedSlot >= 0 && sharedSlot <= CONFIG_NUM_SLOTS &&
        !(perUserSlot > 0 && sharedSlot > 0);
    leave_config_storage_lock(configMutex);
    if (!coherent) {
        debug_log("logon combo sync: config selection is unavailable/incoherent; preserving the saved assignment and current UI selection\n");
        return false;
    }
    // Slot availability is deliberately not normalization authority.  A bank
    // or profile can be transiently absent during an atomic rewrite/mount; only
    // an explicit clear or profile deletion may erase the saved selector.
    if (perUserSlotOut) *perUserSlotOut = perUserSlot;
    if (sharedSlotOut) *sharedSlotOut = sharedSlot;
    return true;
}

static void synchronize_startup_task_preserving_indeterminate(
    const char* configPath, const char* context) {
    // The setting is read inside the lock: a choice made in the window while
    // this waited is the one that counts.
    StartupTaskLock lock;
    if (!lock.held()) return;
    ConfigEnablementState state = startup_task_config_state(configPath);
    if (state == CONFIG_ENABLEMENT_INDETERMINATE) {
        debug_log("startup task sync: config is indeterminate; preserving existing task (%s)\n",
            context && context[0] ? context : "background reconciliation");
        return;
    }
    bool shouldEnable = state == CONFIG_ENABLEMENT_ENABLED;
    char err[256] = {};
    if (!set_startup_task_enabled(shouldEnable, err, sizeof(err)) && err[0]) {
        debug_log("startup task sync failed (%s): %s\n",
            context && context[0] ? context : "background reconciliation", err);
    }
}

// The same after a choice in the window, where a failure is shown.
static bool update_startup_task_after_choice(const char* path, char* err, size_t errSize) {
    StartupTaskLock lock;
    if (!lock.held()) {
        set_message(err, errSize, "Another change of the startup task is still running");
        return false;
    }
    bool settingsRead = false;
    const ConfigEnablementState state = startup_task_config_state(path, &settingsRead);
    const StartupTaskChange change = startup_task_change_for_choice(settingsRead, state == CONFIG_ENABLEMENT_ENABLED);
    if (change == STARTUP_TASK_KEEP) {
        debug_log("startup task: settings could not be read after a choice; task left as it is\n");
        set_message(err, errSize, "The settings file is in use by another program, so the startup task was left as it is");
        return false;
    }
    return set_startup_task_enabled(change == STARTUP_TASK_SET_UP, err, errSize);
}

static void sync_logon_combo_from_system() {
    if (!g_app.hLogonCombo) return;

    char trayErr[256] = {};
    if (!sync_tray_autostart_from_config(g_app.configPath, trayErr,
            sizeof(trayErr))) {
        debug_log("tray autostart sync failed: %s\n",
            trayErr[0] ? trayErr : "unknown error");
    }
    // An app-owned task may still exist while carrying an old command, user,
    // run level, or fixed trigger delay.  Ask the task helper to verify/repair every
    // enabled task instead of treating existence as proof of a healthy definition.
    synchronize_startup_task_preserving_indeterminate(
        g_app.configPath, "UI-thread reconciliation");

    // Read the selection on the UI thread after synchronization.  Never apply
    // an item-data snapshot captured by background work: the user may have
    // changed the selection while Task Scheduler or UAC was still busy.
    int logonSlot = 0;
    int logonSharedSlot = 0;
    if (load_normalized_logon_selection(&logonSlot, &logonSharedSlot)) {
        LRESULT itemData = logon_combo_item_data_from_slots(
            logonSlot, logonSharedSlot);
        if (!select_logon_combo_item_by_data(g_app.hLogonCombo, itemData)) {
            debug_log("logon combo sync: configured item data %lld is not currently present; keeping the combo unchanged\n",
                (long long)itemData);
        }
    }
    update_profile_state_label();
}

static DWORD WINAPI logon_sync_thread_proc(void* param) {
    StartupSyncThreadContext* context =
        static_cast<StartupSyncThreadContext*>(param);
    if (!context) return 0;
    HWND hwnd = context->hwnd;
    LONG generation = context->generation;
    HeapFree(GetProcessHeap(), 0, context);

    char trayErr[256] = {};
    if (!sync_tray_autostart_from_config(g_app.configPath, trayErr,
            sizeof(trayErr))) {
        debug_log("tray autostart async sync failed (generation=%ld): %s\n",
            generation, trayErr[0] ? trayErr : "unknown error");
    }
    // See sync_logon_combo_from_system(): enabled tasks are definition-checked
    // on every sync so legacy/manual scheduler edits self-heal.
    synchronize_startup_task_preserving_indeterminate(
        g_app.configPath, "asynchronous reconciliation");
    if (!PostMessageA(hwnd, APP_WM_SYNC_STARTUP, (WPARAM)generation, 0)) {
        debug_log("startup sync: could not post completion for generation %ld (error %lu)\n",
            generation, GetLastError());
    }
    return 0;
}

static void schedule_logon_combo_sync() {
    if (!g_app.hMainWnd) return;
    LONG generation = InterlockedIncrement(&g_app.startupSyncGeneration);
    if (g_app.startupSyncInFlight) {
        debug_log("startup sync: queued generation %ld behind in-flight work\n",
            generation);
        return;
    }
    g_app.startupSyncInFlight = true;
    StartupSyncThreadContext* context = static_cast<StartupSyncThreadContext*>(
        HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(StartupSyncThreadContext)));
    if (!context) {
        g_app.startupSyncInFlight = false;
        debug_log("startup sync: context allocation failed; using UI-thread synchronization\n");
        sync_logon_combo_from_system();
        return;
    }
    context->hwnd = g_app.hMainWnd;
    context->generation = generation;
    DWORD threadId = 0;
    HANDLE thread = CreateThread(nullptr, 0, logon_sync_thread_proc, context, 0, &threadId);
    if (!thread) {
        HeapFree(GetProcessHeap(), 0, context);
        g_app.startupSyncInFlight = false;
        close_startup_sync_thread_handle();
        debug_log("startup sync: worker creation failed (error %lu); using UI-thread synchronization\n",
            GetLastError());
        sync_logon_combo_from_system();
        return;
    }
    close_startup_sync_thread_handle();
    g_app.hStartupSyncThread = thread;
}
#endif

static StartupTaskDefinitionClass startup_task_definition_classify_current(
    const WCHAR* taskName, const WCHAR* exePath, const WCHAR* cfgPath,
    char* detail, size_t detailSize) {
    if (detail && detailSize) detail[0] = 0;
    if (!taskName || !exePath || !cfgPath || !taskName[0] || !exePath[0] || !cfgPath[0]) {
        set_message(detail, detailSize, "Invalid expected startup-task definition");
        return STARTUP_TASK_DEFINITION_BROKEN;
    }

    std::wstring xml;
    const HRESULT read = startup_task_call(STARTUP_TASK_READ, taskName, &xml);
    if (FAILED(read)) {
        set_message(detail, detailSize, "Could not read the registered definition (0x%08lx)", (unsigned long)read);
        return STARTUP_TASK_DEFINITION_BROKEN;
    }

    WCHAR expectedUser[512] = {};
    if (g_forcedStartupUserSam[0]) {
        StringCchCopyW(expectedUser, ARRAY_COUNT(expectedUser), g_forcedStartupUserSam);
    } else if (!get_current_user_sam_name(expectedUser, ARRAY_COUNT(expectedUser))) {
        set_message(detail, detailSize, "Could not resolve expected startup-task user");
        return STARTUP_TASK_DEFINITION_BROKEN;
    }

    WCHAR expectedWorkingDir[MAX_PATH] = {};
    StringCchCopyW(expectedWorkingDir, ARRAY_COUNT(expectedWorkingDir), exePath);
    WCHAR* slash = wcsrchr(expectedWorkingDir, L'\\');
    if (!slash) slash = wcsrchr(expectedWorkingDir, L'/');
    if (!slash) {
        set_message(detail, detailSize, "Could not resolve expected startup-task working directory");
        return STARTUP_TASK_DEFINITION_BROKEN;
    }
    *slash = 0;

    StartupTaskDefinitionClass classification = startup_task_definition_classify_xml(
        xml.c_str(), expectedUser, exePath, cfgPath, expectedWorkingDir, detail, detailSize);
    return classification;
}

// Register/unregister the per-user logon task as the current user.  The task is
// always LeastPrivilege because the service, never the GUI task, owns hardware
// control.  Returns true on success; on failure fills err.
// outNeedsElevation (optional) is set true when the scheduler refused for lack
// of rights (e.g. a task created by an admin / at HighestAvailable), so the
// caller can retry via the elevated helper.  nullptr when already elevated.
static bool set_startup_task_enabled_direct(bool enabled, bool* outNeedsElevation, char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    if (outNeedsElevation) *outNeedsElevation = false;

    WCHAR taskName[256] = {};
    if (!get_startup_task_name(taskName, ARRAY_COUNT(taskName))) {
        set_message(err, errSize, "Failed to determine startup task name");
        return false;
    }
    // F-03-001: the task name is STARTUP_TASK_PREFIX + "<DOMAIN>_<account>", so
    // every log line below names the constant prefix plus this stable token.
    // One token for the whole function so two lines about the same task are
    // still obviously about the same task.
    char taskNameToken[32] = {};
    gc_log_wide_identifier_token(taskName, taskNameToken, sizeof(taskNameToken));

    if (!enabled) {
        const HRESULT hr = startup_task_call(STARTUP_TASK_DELETE, taskName, nullptr);
        debug_log("startup task: delete \"%s%s\" result=0x%08lx elevated=%d\n", STARTUP_TASK_PREFIX,
            taskNameToken, (unsigned long)hr, is_elevated() ? 1 : 0);
        // The API tells "was not there" from "could not", so an unreachable
        // scheduler is never reported as a removed task.
        if (SUCCEEDED(hr) || startup_task_presence_from_result((unsigned long)hr) == STARTUP_TASK_MISSING)
            return true;
        if (startup_task_result_needs_elevation((unsigned long)hr)) {
            if (outNeedsElevation) *outNeedsElevation = true;
            debug_log("startup task: delete refused; needs elevation\n");
            set_message(err, errSize, "Startup task could not be removed without administrator rights");
        } else {
            set_message(err, errSize, "Startup task could not be removed (Task Scheduler error 0x%08lx)",
                (unsigned long)hr);
        }
        return false;
    }

    WCHAR exePath[MAX_PATH] = {};
    WCHAR cfgPath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, ARRAY_COUNT(exePath));
    if (!utf8_to_wide(g_app.configPath, cfgPath, ARRAY_COUNT(cfgPath))) {
        set_message(err, errSize, "Failed converting config path");
        return false;
    }

    // Do not consider a same-named task healthy by existence alone.  Security-
    // relevant identity/action mismatches are broken and require repair.  Older
    // correct-user/correct-action definitions with a delay, elevation, or old
    // execution limit remain functional; we attempt to canonicalize them but do
    // not disable a saved logon choice merely because best-effort cleanup fails.
    const bool taskMissing = startup_task_presence_from_result((unsigned long)
        startup_task_call(STARTUP_TASK_READ, taskName, nullptr)) == STARTUP_TASK_MISSING;
    bool compatibleLegacyTask = false;
    if (!taskMissing) {
        char validation[512] = {};
        StartupTaskDefinitionClass classification = startup_task_definition_classify_current(
            taskName, exePath, cfgPath, validation, sizeof(validation));
        if (classification == STARTUP_TASK_DEFINITION_CANONICAL) {
            debug_log("startup task: definition verified for \"%s%s\": %s\n",
                STARTUP_TASK_PREFIX, taskNameToken,
                validation[0] ? validation : "current");
            return true;
        }
        compatibleLegacyTask = classification == STARTUP_TASK_DEFINITION_COMPATIBLE_LEGACY;
        debug_log("startup task: definition %s for \"%s%s\": %s; canonical repair will be attempted%s\n",
            compatibleLegacyTask ? "compatible legacy" : "broken or unreadable",
            STARTUP_TASK_PREFIX, taskNameToken,
            validation[0] ? validation : "XML validation failed",
            compatibleLegacyTask ? " best-effort" : "");
    } else {
        debug_log("startup task: no existing task named \"%s%s\"; creating expected definition\n",
            STARTUP_TASK_PREFIX, taskNameToken);
    }

    auto accept_still_functional_legacy_task = [&](const char* repairFailure) -> bool {
        if (!compatibleLegacyTask) return false;
        char validation[512] = {};
        StartupTaskDefinitionClass classification = startup_task_definition_classify_current(
            taskName, exePath, cfgPath, validation, sizeof(validation));
        if (classification != STARTUP_TASK_DEFINITION_COMPATIBLE_LEGACY &&
            classification != STARTUP_TASK_DEFINITION_CANONICAL) {
            debug_log("startup task: legacy repair failed and original task is no longer functional: %s (%s)\n",
                repairFailure && repairFailure[0] ? repairFailure : "unknown failure",
                validation[0] ? validation : "definition query failed");
            return false;
        }
        debug_log("startup task: canonical repair was best-effort and failed (%s); preserving functional legacy definition: %s\n",
            repairFailure && repairFailure[0] ? repairFailure : "unknown failure",
            validation[0] ? validation : "compatible legacy task");
        if (err && errSize) err[0] = 0;
        if (outNeedsElevation) *outNeedsElevation = false;
        return true;
    };

    std::wstring xml;
    if (!build_startup_task_xml(xml, exePath, cfgPath, err, errSize)) {
        return accept_still_functional_legacy_task(err && err[0] ? err : "could not build canonical XML");
    }
    const HRESULT registered = startup_task_call(STARTUP_TASK_REGISTER, taskName, &xml);
    debug_log("startup task: register \"%s%s\" result=0x%08lx elevated=%d\n", STARTUP_TASK_PREFIX,
        taskNameToken, (unsigned long)registered, is_elevated() ? 1 : 0);
    if (FAILED(registered)) {
        char repairFailure[64] = {};
        StringCchPrintfA(repairFailure, ARRAY_COUNT(repairFailure), "registration returned 0x%08lx",
            (unsigned long)registered);
        if (accept_still_functional_legacy_task(repairFailure)) return true;
        // A protected task is replaced by the elevated helper, which keeps the
        // requesting user through --for-user.
        if (outNeedsElevation) *outNeedsElevation = startup_task_result_needs_elevation((unsigned long)registered);
        set_message(err, errSize, "Failed creating or replacing startup task (Task Scheduler error 0x%08lx)",
            (unsigned long)registered);
        return false;
    }
    char validation[512] = {};
    StartupTaskDefinitionClass createdClassification = startup_task_definition_classify_current(
        taskName, exePath, cfgPath, validation, sizeof(validation));
    if (createdClassification == STARTUP_TASK_DEFINITION_COMPATIBLE_LEGACY) {
        debug_log("startup task: scheduler retained a functional compatible definition for \"%s%s\": %s\n",
            STARTUP_TASK_PREFIX, taskNameToken,
            validation[0] ? validation : "compatible legacy task");
        return true;
    }
    if (createdClassification != STARTUP_TASK_DEFINITION_CANONICAL) {
        debug_log("startup task: created task \"%s%s\" failed XML verification: %s\n",
            STARTUP_TASK_PREFIX, taskNameToken,
            validation[0] ? validation : "unknown validation error");
        set_message(err, errSize, "Startup task was created but its definition could not be verified: %s",
            validation[0] ? validation : "unknown validation error");
        return false;
    }
    debug_log("startup task: created/repaired and verified \"%s%s\": %s\n",
        STARTUP_TASK_PREFIX, taskNameToken,
        validation[0] ? validation : "current");
    return true;
}

static bool set_startup_task_enabled(bool enabled, char* err, size_t errSize) {
    StartupTaskLock lock;
    if (!lock.held()) {
        set_message(err, errSize, "Another change of the startup task is still running; try again");
        return false;
    }
    if (!is_elevated()) {
        // The logon task is a per-user InteractiveToken task scoped to the
        // current user.  Windows lets a user register this LeastPrivilege task
        // in their own context without elevation.  Bouncing through UAC would
        // stamp the approving admin's identity into the task name/UserId/
        // Principal, so it could fire at the wrong account's logon.  Direct
        // registration is therefore the normal path; elevation only repairs a
        // protected legacy task or a direct access-denied failure.
        bool needsElevation = false;
        if (set_startup_task_enabled_direct(enabled, &needsElevation, err, errSize)) {
            debug_log("startup task: registered via direct (non-elevated) path for the current user\n");
            return true;
        }
        if (!needsElevation) {
            return false;
        }
        set_message(err, errSize, "");
        debug_log("startup task: direct path needs elevation to repair a legacy task; falling back to elevated helper\n");
        return launch_startup_task_admin_helper(enabled, err, errSize);
    }

    // Elevated: register directly as the current (admin) user.  When invoked
    // via the elevated helper, the helper must stamp the REQUESTING user, not
    // the approver — handled by launch_startup_task_admin_helper forwarding the
    // original user identity (see build_startup_task_xml override path).
    return set_startup_task_enabled_direct(enabled, nullptr, err, errSize);
}
