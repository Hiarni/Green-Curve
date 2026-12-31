// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Stopping the running Green Curve GUI and background service.
//
// A real translation unit in BOTH binaries: the uninstaller needs
// gc_stop_gui_processes() and must not carry the install orchestrator, so this
// can no longer be #included by installer_apply.cpp.  The progress/error
// helpers it uses live in installer_util.cpp.
//
// gc_stop_background_service() is setup-only: the uninstaller delegates service
// removal to `greencurve.exe --service-remove`, which also resets the GPU and
// reverts the hardened DACLs.

#include "installer_common.h"
#include "service_scm_wait_policy.h"
#include "win32_file_identity.h"

#include <tlhelp32.h>

// Bounded waits.  These are not race workarounds: each one waits on a real
// kernel object (process exit) or on an external state machine (the SCM) that
// has no other completion signal, and the bound exists only so a wedged
// third-party state cannot hang an unattended silent update forever.
#define GC_GUI_CLOSE_TIMEOUT_MS 15000
#define GC_SERVICE_STOP_TIMEOUT_MS 20000

// Long enough for a command-line run of the program to end by itself.
#define GC_OTHER_SESSION_EXIT_TIMEOUT_MS 5000

struct GcCloseWindowsContext {
    DWORD processIds[64];
    HANDLE handles[64];
    int count;
    int openFailures;
};

static BOOL CALLBACK gc_collect_app_window(HWND hwnd, LPARAM param) {
    WCHAR className[64] = {};
    if (GetClassNameW(hwnd, className, GC_ARRAY_COUNT(className)) == 0) return TRUE;
    if (lstrcmpW(className, GC_APP_WINDOW_CLASS) != 0) return TRUE;
    auto* context = (GcCloseWindowsContext*)param;
    DWORD processId = 0;
    GetWindowThreadProcessId(hwnd, &processId);
    if (processId == 0) return TRUE;
    for (int i = 0; i < context->count; i++) {
        if (context->processIds[i] == processId) {
            // Already recorded; still ask this extra top-level window to close.
            PostMessageW(hwnd, WM_CLOSE, 0, 0);
            return TRUE;
        }
    }
    if (context->count >= (int)GC_ARRAY_COUNT(context->processIds)) {
        gc_log_step("stop: more Green Curve windows than can be waited for");
        context->openFailures++;
        return TRUE;
    }
    // Opened before the window is asked to close: afterwards the process may
    // be gone already, and its number may name another program.
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, processId);
    if (!process) {
        const DWORD error = GetLastError();
        if (error == ERROR_INVALID_PARAMETER) return TRUE;  // ended meanwhile
        // F-STOP-GUI-OPENFAIL: a process we cannot open cannot be waited
        // on or terminated, so "all exited" would be an assumption rather
        // than a fact -- and a still-running GUI holds the very files the
        // next step replaces.  Fail the stop step and let the user close
        // it, instead of surfacing the same failure later as a file error.
        context->openFailures++;
        gc_log_step("stop: could not open Green Curve process %lu (error %lu); "
                    "failing the stop step so the user can close it",
                    (unsigned long)processId, error);
        return TRUE;
    }
    context->handles[context->count] = process;
    context->processIds[context->count++] = processId;
    // WM_CLOSE reaches the application's normal shutdown path (DestroyWindow ->
    // WM_DESTROY -> PostQuitMessage), which releases the tray icon, the
    // single-instance mutex, and the service connection.  Killing the process
    // outright would leave all three behind.
    PostMessageW(hwnd, WM_CLOSE, 0, 0);
    return TRUE;
}

// Ask every running Green Curve GUI to exit, then wait for the processes.
// Returns false whenever shutdown cannot be positively proved, including an
// enumeration/wait API failure or a process still alive after escalation.
bool gc_stop_gui_processes(GcInstallContext* context) {
    GcCloseWindowsContext windows = {};
    SetLastError(ERROR_SUCCESS);
    if (!EnumWindows(gc_collect_app_window, (LPARAM)&windows)) {
        // F-STOP-GUI-ENUMFAIL: enumeration failure is not evidence that no
        // Green Curve window exists.  Proceeding would make the next file
        // replacement race an unobserved running process.
        gc_log_fail("stop: could not enumerate Green Curve windows (error %lu)",
                    GetLastError());
        for (int i = 0; i < windows.count; i++) CloseHandle(windows.handles[i]);
        return false;
    }
    if (windows.count == 0 && windows.openFailures == 0) {
        gc_log_step("stop: no running Green Curve window found");
        return true;
    }
    gc_report(context, 10, "Closing Green Curve...");
    gc_log_step("stop: asked %d Green Curve process(es) to close", windows.count);

    const HANDLE* handles = windows.handles;
    const DWORD handleCount = (DWORD)windows.count;
    if (windows.openFailures > 0) {
        for (DWORD i = 0; i < handleCount; i++) CloseHandle(handles[i]);
        return false;
    }
    bool allExited = true;
    if (handleCount > 0) {
        DWORD wait = WaitForMultipleObjects(handleCount, handles, TRUE, GC_GUI_CLOSE_TIMEOUT_MS);
        if (wait == WAIT_FAILED) {
            // F-STOP-GUI-WAITFAIL: only a positively signaled wait proves all
            // process handles exited.  A wait API failure must not retain the
            // optimistic allExited initializer.
            gc_log_fail("stop: waiting for Green Curve processes failed (error %lu)",
                        GetLastError());
            allExited = false;
        } else if (wait != WAIT_OBJECT_0 && wait != WAIT_TIMEOUT) {
            gc_log_fail("stop: waiting for Green Curve processes returned "
                        "unexpected result 0x%08lx",
                        (unsigned long)wait);
            allExited = false;
        } else if (wait == WAIT_TIMEOUT) {
            // A GUI stuck in a modal dialog would otherwise block the whole
            // update.  The files are about to be replaced anyway, so the
            // process cannot be left running; it is terminated and the fact is
            // recorded rather than hidden.
            gc_log_step("stop: a Green Curve process did not exit within %d ms; terminating it",
                        GC_GUI_CLOSE_TIMEOUT_MS);
            for (DWORD i = 0; i < handleCount; i++) {
                DWORD probe = WaitForSingleObject(handles[i], 0);
                if (probe == WAIT_FAILED) {
                    // F-STOP-GUI-PROBEFAIL: inability to determine whether an
                    // individual process exited is a failed stop proof, not a
                    // reason to skip it.
                    gc_log_fail("stop: probing a Green Curve process failed "
                                "(error %lu)", GetLastError());
                    allExited = false;
                } else if (probe != WAIT_OBJECT_0 && probe != WAIT_TIMEOUT) {
                    gc_log_fail("stop: probing a Green Curve process returned "
                                "unexpected result 0x%08lx",
                                (unsigned long)probe);
                    allExited = false;
                } else if (probe == WAIT_TIMEOUT) {
                    if (!TerminateProcess(handles[i], 0)) {
                        gc_log_fail("stop: could not terminate a Green Curve process (error %lu)",
                                    GetLastError());
                        allExited = false;
                    } else {
                        // F-STOP-TERM-WAIT: termination was requested, not
                        // proven.  A process that still holds its image after
                        // the wait must fail the stop step like any other.
                        DWORD terminatedWait = WaitForSingleObject(handles[i], 5000);
                        if (terminatedWait == WAIT_TIMEOUT) {
                            gc_log_fail("stop: a terminated Green Curve process "
                                        "did not exit within 5 s");
                            allExited = false;
                        } else if (terminatedWait == WAIT_FAILED) {
                            gc_log_fail("stop: waiting for a terminated Green Curve "
                                        "process failed (error %lu)", GetLastError());
                            allExited = false;
                        } else if (terminatedWait != WAIT_OBJECT_0) {
                            gc_log_fail("stop: waiting for a terminated Green Curve "
                                        "process returned unexpected result 0x%08lx",
                                        (unsigned long)terminatedWait);
                            allExited = false;
                        }
                    }
                }
            }
        }
    }
    for (DWORD i = 0; i < handleCount; i++) CloseHandle(handles[i]);
    return allExited;
}

// One installation at a time.  The lock is a file only administrators can
// create, so no other account can hold it; Windows removes it with the last
// handle, also after a crash.
bool gc_acquire_setup_lock(HANDLE* lockOut) {
    *lockOut = INVALID_HANDLE_VALUE;
    PWSTR root = nullptr;
    WCHAR path[GC_INSTALLER_MAX_PATH_CHARS] = {};
    if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramFiles, 0, nullptr, &root)) ||
        !gc_join_path(root, L"greencurve-setup.lock", path, GC_ARRAY_COUNT(path))) {
        CoTaskMemFree(root);
        gc_log_step("setup lock: no place for it; continuing without");
        return true;
    }
    CoTaskMemFree(root);
    *lockOut = CreateFileW(path, GENERIC_WRITE | DELETE, 0, nullptr, OPEN_ALWAYS,
        FILE_ATTRIBUTE_HIDDEN | FILE_FLAG_DELETE_ON_CLOSE | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (*lockOut != INVALID_HANDLE_VALUE) return true;
    const DWORD error = GetLastError();
    gc_log_step("setup lock: not taken (error %lu)", error);
    // Anything but "somebody has it" must not stop an installation.
    return error != ERROR_SHARING_VIOLATION && error != ERROR_DELETE_PENDING;
}

bool gc_program_folder_is_idle(const WCHAR* directory) {
    WCHAR wanted[GC_INSTALLER_MAX_PATH_CHARS] = {};
    if (!directory || !directory[0]) return true;
    if (!gc_join_path(directory, GC_SETUP_GUI_EXE_W, wanted, GC_ARRAY_COUNT(wanted))) return false;
    GcScopedHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    PROCESSENTRY32W entry = {};
    entry.dwSize = sizeof(entry);
    if (!snapshot.valid() || !Process32FirstW(snapshot.get(), &entry)) {
        gc_log_fail("stop: the process list could not be read (error %lu)", GetLastError());
        return false;
    }
    bool idle = true;
    do {
        if (lstrcmpiW(entry.szExeFile, GC_SETUP_GUI_EXE_W) != 0) continue;
        GcScopedHandle process(OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION,
                                           FALSE, entry.th32ProcessID));
        if (!process.valid()) {
            const DWORD error = GetLastError();
            if (error == ERROR_INVALID_PARAMETER) continue;  // ended meanwhile
            gc_log_fail("stop: Green Curve process %lu could not be checked (error %lu)",
                        (unsigned long)entry.th32ProcessID, error);
            idle = false;
            continue;
        }
        WCHAR image[GC_INSTALLER_MAX_PATH_CHARS] = {};
        DWORD imageChars = GC_ARRAY_COUNT(image);
        const bool named = QueryFullProcessImageNameW(process.get(), 0, image, &imageChars) != 0;
        if (named && lstrcmpiW(image, wanted) != 0 && !win32_paths_name_same_file(image, wanted))
            continue;  // another copy, which holds none of these files
        if (WaitForSingleObject(process.get(), GC_OTHER_SESSION_EXIT_TIMEOUT_MS) == WAIT_OBJECT_0)
            continue;
        DWORD session = 0;
        ProcessIdToSessionId(entry.th32ProcessID, &session);
        gc_log_fail("stop: Green Curve still runs in session %lu (process %lu, named=%d)",
                    (unsigned long)session, (unsigned long)entry.th32ProcessID, named ? 1 : 0);
        idle = false;
    } while (Process32NextW(snapshot.get(), &entry));
    return idle;
}

// Stop the background service and wait for its process to actually exit.
//
// The wait is on the service PROCESS handle rather than on repeated SCM status
// queries: process exit is a real, signalable event, and it is also the
// condition that matters here, because a still-running process keeps a lock on
// the binary that is about to be overwritten.
//
// Setup-only (GREEN_CURVE_UNINSTALLER unset).  The uninstaller must not carry
// the SCM stop path: it runs --service-remove so the GPU reset and DACL revert
// happen in one place.
#if !defined(GREEN_CURVE_UNINSTALLER)
bool gc_stop_background_service(GcInstallContext* context, bool* wasRunningOut) {
    if (wasRunningOut) *wasRunningOut = false;
    GcScopedServiceHandle scm(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
    if (!scm.valid()) {
        gc_set_error(context, "Could not open the service manager (error %lu). Run setup as an administrator.",
                     GetLastError());
        return false;
    }
    GcScopedServiceHandle service(OpenServiceW(scm.get(), GC_SETUP_SERVICE_NAME,
                                               SERVICE_STOP | SERVICE_QUERY_STATUS));
    if (!service.valid()) {
        DWORD error = GetLastError();
        if (error == ERROR_SERVICE_DOES_NOT_EXIST) {
            gc_log_step("stop: no background service is registered");
            return true;
        }
        gc_set_error(context, "Could not open the Green Curve service (error %lu).", error);
        return false;
    }

    SERVICE_STATUS_PROCESS status = {};
    GcScopedHandle serviceProcess;
    DWORD serviceProcessId = 0;
    bool stopAccepted = false;
    bool sawRunning = false;
    GcScmWaitTracker tracker = {};
    gc_scm_wait_begin(&tracker, GetTickCount64());
    for (;;) {
        DWORD needed = 0;
        if (!QueryServiceStatusEx(service.get(), SC_STATUS_PROCESS_INFO, (LPBYTE)&status,
                                  sizeof(status), &needed)) {
            gc_set_error(context, "Could not query the Green Curve service state (error %lu).", GetLastError());
            return false;
        }
        GcServiceStopStep step = gc_service_stop_step(status.dwCurrentState, stopAccepted);
        if (step == GC_SERVICE_STOP_DONE) break;
        if (!sawRunning) {
            sawRunning = true;
            if (wasRunningOut) *wasRunningOut = true;
            gc_report(context, 15, "Stopping the background service...");
        }
        // Started again meanwhile: the process to wait for is the new one.
        if (status.dwProcessId != 0 && status.dwProcessId != serviceProcessId) {
            if (serviceProcessId != 0) stopAccepted = false;
            serviceProcessId = status.dwProcessId;
            serviceProcess.reset(OpenProcess(SYNCHRONIZE, FALSE, status.dwProcessId));
            if (!serviceProcess.valid()) {
                DWORD error = GetLastError();
                // F-STOP-SVC-OPENFAIL: without the process handle the exit wait
                // below cannot run, so "stopped" would be the SCM's word while the
                // binary may still be mapped.  A PID that is already gone is the
                // one legitimate exception: there is nothing left to wait for.
                if (error != ERROR_INVALID_PARAMETER) {
                    gc_set_error(context,
                                 "Could not open the Green Curve service process "
                                 "(error %lu) to wait for it to stop.",
                                 error);
                    return false;
                }
                gc_log_step("stop: service process %lu exited before its handle "
                            "was taken; nothing left to wait for",
                            (unsigned long)status.dwProcessId);
            }
        }
        if (step == GC_SERVICE_STOP_SEND) {
            SERVICE_STATUS control = {};
            if (ControlService(service.get(), SERVICE_CONTROL_STOP, &control)) {
                stopAccepted = true;
                gc_scm_wait_begin(&tracker, GetTickCount64());
                continue;
            }
            DWORD error = GetLastError();
            // Both mean the state changed since it was read; the next reading
            // decides, within the same bound.
            if (error != ERROR_SERVICE_NOT_ACTIVE && error != ERROR_SERVICE_CANNOT_ACCEPT_CTRL) {
                gc_set_error(context, "Could not stop the Green Curve service (error %lu).", error);
                return false;
            }
            gc_log_step("stop: request refused in state %lu (error %lu); reading the state again",
                        (unsigned long)status.dwCurrentState, error);
        }
        // Running although asked to stop, or refusing for now, is a change
        // under way like any other.
        const DWORD waitState = gc_scm_state_is_pending(status.dwCurrentState)
            ? status.dwCurrentState : SERVICE_STOP_PENDING;
        int verdict = gc_scm_wait_step(&tracker, GetTickCount64(), waitState,
            status.dwCheckPoint, status.dwWaitHint, SERVICE_STOPPED);
        if (verdict != GC_SCM_WAIT_CONTINUE) {
            gc_log_step("stop: gave up waiting (%s, state %lu, stop accepted=%d)",
                        gc_scm_wait_verdict_name(verdict), (unsigned long)status.dwCurrentState,
                        stopAccepted ? 1 : 0);
            gc_set_error(context, "The Green Curve service did not stop in time. "
                                  "Stop it manually and run setup again.");
            return false;
        }
        Sleep(gc_scm_wait_poll_interval_ms(status.dwWaitHint));
    }
    if (!sawRunning) {
        gc_log_step("stop: background service was already stopped");
        return true;
    }

    if (serviceProcess.valid()) {
        DWORD wait = WaitForSingleObject(serviceProcess.get(), GC_SERVICE_STOP_TIMEOUT_MS);
        if (wait == WAIT_TIMEOUT) {
            gc_set_error(context,
                         "The Green Curve service did not stop within %d seconds. "
                         "Stop it manually and run setup again.",
                         GC_SERVICE_STOP_TIMEOUT_MS / 1000);
            return false;
        }
        if (wait == WAIT_FAILED) {
            gc_set_error(context,
                         "Could not wait for the Green Curve service process "
                         "to stop (error %lu).",
                         GetLastError());
            return false;
        }
        if (wait != WAIT_OBJECT_0) {
            gc_set_error(context,
                         "Waiting for the Green Curve service process returned "
                         "unexpected result 0x%08lx.",
                         (unsigned long)wait);
            return false;
        }
    }
    gc_log_step("stop: background service stopped");
    return true;
}
#endif  // !GREEN_CURVE_UNINSTALLER
