// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// service_process_lock.h — a lock only this process can take.
//
// The service's safety records are written by atomic replacement and every
// read-modify-write of them happens inside the service process, so threads are
// all that needs serializing.  The mutex therefore has no name: an object other
// accounts can open or create must never decide whether the service runs on.
// A mutex rather than a critical section, because it is released when a worker
// thread ends while holding it, and the same thread may take it again.

#ifndef GREEN_CURVE_SERVICE_PROCESS_LOCK_H
#define GREEN_CURVE_SERVICE_PROCESS_LOCK_H

#ifdef _WIN32
#include <windows.h>

static inline HANDLE service_process_lock_acquire(PVOID volatile* slot) {
    HANDLE mutex = (HANDLE)InterlockedCompareExchangePointer(slot, nullptr, nullptr);
    if (!mutex) {
        HANDLE created = CreateMutexW(nullptr, FALSE, nullptr);
        if (!created) return nullptr;
        mutex = (HANDLE)InterlockedCompareExchangePointer(slot, created, nullptr);
        if (mutex) CloseHandle(created);
        else mutex = created;
    }
    const DWORD wait = WaitForSingleObject(mutex, INFINITE);
    return wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED ? mutex : nullptr;
}

// The handle stays open for the life of the process.
static inline void service_process_lock_release(HANDLE mutex) {
    if (mutex) ReleaseMutex(mutex);
}
#endif

#endif  // GREEN_CURVE_SERVICE_PROCESS_LOCK_H
