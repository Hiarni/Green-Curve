// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Reads, registers and removes the logon task through the Task Scheduler API.
// Definitions stay UTF-16 in memory: no console code page garbles a name, and no
// file exists that another program could replace before it is registered.

#include <memory>
#include <string>
#include <taskschd.h>
#include "task_scheduler_ids.h"
#include "startup_task_scheduler_policy.h"

static const DWORD STARTUP_TASK_CALL_TIMEOUT_MS = 15000;
// Longer than an administrator prompt stays open.
static const DWORD STARTUP_TASK_LOCK_TIMEOUT_MS = 180000;

enum StartupTaskAction { STARTUP_TASK_READ, STARTUP_TASK_REGISTER, STARTUP_TASK_DELETE };

struct StartupTaskCall {
    StartupTaskAction action = STARTUP_TASK_READ;
    std::wstring name, xml;  // xml: definition to register, or the one that was read
    HRESULT result = E_PENDING;
};

struct StartupTaskBstr {
    BSTR text;
    explicit StartupTaskBstr(const std::wstring& value) : text(SysAllocString(value.c_str())) {}
    ~StartupTaskBstr() { SysFreeString(text); }
    StartupTaskBstr(const StartupTaskBstr&) = delete;
    StartupTaskBstr& operator=(const StartupTaskBstr&) = delete;
};

static HRESULT startup_task_run_in_folder(ITaskFolder* root, StartupTaskCall& call) {
    StartupTaskBstr name(call.name);
    if (!name.text) return E_OUTOFMEMORY;
    if (call.action == STARTUP_TASK_DELETE) return root->DeleteTask(name.text, 0);
    IRegisteredTask* task = nullptr;
    HRESULT hr = E_OUTOFMEMORY;
    if (call.action == STARTUP_TASK_REGISTER) {
        StartupTaskBstr xml(call.xml);
        VARIANT none;
        VariantInit(&none);
        // Account and logon type come from the definition itself.
        if (xml.text) hr = root->RegisterTask(name.text, xml.text, TASK_CREATE_OR_UPDATE,
            none, none, TASK_LOGON_INTERACTIVE_TOKEN, none, &task);
    } else {
        hr = root->GetTask(name.text, &task);
        BSTR text = nullptr;
        if (SUCCEEDED(hr)) hr = task ? task->get_Xml(&text) : E_UNEXPECTED;
        if (SUCCEEDED(hr) && text) call.xml.assign(text, SysStringLen(text));
        SysFreeString(text);
    }
    if (task) task->Release();
    return hr;
}

static HRESULT startup_task_run(StartupTaskCall& call) {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) return hr;
    ITaskService* service = nullptr;
    ITaskFolder* root = nullptr;
    hr = CoCreateInstance(GC_CLSID_TASK_SCHEDULER, nullptr, CLSCTX_INPROC_SERVER,
        GC_IID_TASK_SERVICE, (void**)&service);
    if (SUCCEEDED(hr)) {
        VARIANT none;
        VariantInit(&none);
        hr = service->Connect(none, none, none, none);
    }
    if (SUCCEEDED(hr)) {
        StartupTaskBstr path(L"\\");
        hr = path.text ? service->GetFolder(path.text, &root) : E_OUTOFMEMORY;
    }
    // A failure up to here says nothing about the task, whatever its code is.
    if (startup_task_presence_from_result((unsigned long)hr) == STARTUP_TASK_MISSING) hr = E_FAIL;
    if (SUCCEEDED(hr)) hr = startup_task_run_in_folder(root, call);
    if (root) root->Release();
    if (service) service->Release();
    CoUninitialize();
    return hr;
}

static DWORD WINAPI startup_task_call_thread(void* param) {
    std::unique_ptr<std::shared_ptr<StartupTaskCall>> call(
        static_cast<std::shared_ptr<StartupTaskCall>*>(param));
    (*call)->result = startup_task_run(**call);
    return 0;
}

// The window keeps painting while its thread waits, but takes no input; a short
// wait does not disturb the keyboard focus.
static bool startup_task_wait(HANDLE object, DWORD timeoutMs) {
    if (!g_app.hMainWnd || GetWindowThreadProcessId(g_app.hMainWnd, nullptr) != GetCurrentThreadId())
        return WaitForSingleObject(object, timeoutMs) == WAIT_OBJECT_0;
    if (WaitForSingleObject(object, 250) == WAIT_OBJECT_0) return true;
    UiInputGuard uiGuard;
    return wait_object_pumping_ui(object, timeoutMs);
}

// A scheduler that does not answer is left alone after the timeout; the call
// owns its data and may still finish, so the outcome counts as unknown.
static HRESULT startup_task_call(StartupTaskAction action, const WCHAR* name, std::wstring* xml) {
    std::unique_ptr<std::shared_ptr<StartupTaskCall>> param(
        new std::shared_ptr<StartupTaskCall>(std::make_shared<StartupTaskCall>()));
    const std::shared_ptr<StartupTaskCall> call = *param;
    call->action = action;
    call->name = name ? name : L"";
    if (xml && action == STARTUP_TASK_REGISTER) call->xml = *xml;
    HANDLE thread = CreateThread(nullptr, 0, startup_task_call_thread, param.get(), 0, nullptr);
    if (!thread) return HRESULT_FROM_WIN32(GetLastError());
    (void)param.release();  // owned by the thread now
    const bool finished = startup_task_wait(thread, STARTUP_TASK_CALL_TIMEOUT_MS);
    CloseHandle(thread);
    const HRESULT result = finished ? call->result : HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (xml && action == STARTUP_TASK_READ && SUCCEEDED(result)) *xml = call->xml;
    if (FAILED(result) && startup_task_presence_from_result((unsigned long)result) != STARTUP_TASK_MISSING)
        debug_log("startup task: scheduler call %d failed (0x%08lx)\n", (int)action, (unsigned long)result);
    return result;
}

// One change of the task at a time: the background check reads the setting and
// acts on it inside this, so it cannot undo a choice made meanwhile.
class StartupTaskLock {
    static HANDLE mutex() {
        static HANDLE handle = CreateMutexW(nullptr, FALSE, nullptr);
        return handle;
    }
    bool held_;
public:
    StartupTaskLock() : held_(mutex() && startup_task_wait(mutex(), STARTUP_TASK_LOCK_TIMEOUT_MS)) {
        if (!held_) debug_log("startup task: another change is still running; nothing was changed\n");
    }
    ~StartupTaskLock() { if (held_) ReleaseMutex(mutex()); }
    bool held() const { return held_; }
    StartupTaskLock(const StartupTaskLock&) = delete;
    StartupTaskLock& operator=(const StartupTaskLock&) = delete;
};
