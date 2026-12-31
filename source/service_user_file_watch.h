// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_SERVICE_USER_FILE_WATCH_H
#define GREEN_CURVE_SERVICE_USER_FILE_WATCH_H

#include "service_wedge_watchdog_policy.h"

// Files in a user's own folder can make the service wait for as long as that
// folder likes: a stalled disk or share, or another program holding the file.
// The service reads and writes them while it serves everybody else, so each
// such stretch is registered here and the main thread cancels the file call
// once it is overdue.  Only the request that named the file fails.

static const unsigned long long SERVICE_USER_FILE_DEADLINE_MS = 5000ull;
// A call that ignores its cancellation stops counting as harmless waiting.
static const unsigned long long SERVICE_USER_FILE_EXCUSE_MS = 60000ull;

static inline bool service_user_file_is_overdue(unsigned long long ageMs,
    unsigned long long deadlineMs = SERVICE_USER_FILE_DEADLINE_MS) {
    return ageMs > deadlineMs;
}

// Only for a stretch that holds the runtime lock: nothing else moves then, and
// that silence is not the driver's.
static inline bool service_user_file_excuses_silence(unsigned long long ageMs) {
    return ageMs <= SERVICE_USER_FILE_EXCUSE_MS;
}

#ifdef _WIN32
// Fixed slots, not stack objects: a thread the driver-fault handler ends never
// runs its destructors.
struct ServiceUserFileSlot {
    HANDLE thread;
    unsigned long long startedMs;
    const char* label;
    bool holdsGate;
};
static ServiceUserFileSlot g_serviceUserFileSlots[8] = {};
static SRWLOCK g_serviceUserFileLock = SRWLOCK_INIT;

class ServiceUserFileScope {
public:
    explicit ServiceUserFileScope(const char* label, bool holdsGate = false) : slot_(nullptr) {
        HANDLE thread = nullptr;
        if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                &thread, THREAD_TERMINATE, FALSE, 0)) return;
        AcquireSRWLockExclusive(&g_serviceUserFileLock);
        for (ServiceUserFileSlot& slot : g_serviceUserFileSlots) {
            if (slot.thread) continue;
            slot = { thread, service_awake_ms(), label, holdsGate };
            slot_ = &slot;
            break;
        }
        ReleaseSRWLockExclusive(&g_serviceUserFileLock);
        if (!slot_) CloseHandle(thread);
    }
    ~ServiceUserFileScope() {
        if (!slot_) return;
        // Taken together with the cancellation, so none can reach a file call
        // this thread makes after the stretch has ended.
        AcquireSRWLockExclusive(&g_serviceUserFileLock);
        HANDLE thread = slot_->thread;
        *slot_ = {};
        ReleaseSRWLockExclusive(&g_serviceUserFileLock);
        CloseHandle(thread);
    }
    ServiceUserFileScope(const ServiceUserFileScope&) = delete;
    ServiceUserFileScope& operator=(const ServiceUserFileScope&) = delete;

private:
    ServiceUserFileSlot* slot_;
};

struct ServiceUserFileCheck {
    bool excusesSilence;         // a user's file explains why the hardware gate has not moved
    const char* cancelledLabel;  // the stretch whose file call was cancelled, if any
    unsigned long long cancelledAgeMs;
};

static inline ServiceUserFileCheck service_user_file_check(
    unsigned long long deadlineMs = SERVICE_USER_FILE_DEADLINE_MS) {
    ServiceUserFileCheck check = {};
    AcquireSRWLockExclusive(&g_serviceUserFileLock);
    const unsigned long long nowMs = service_awake_ms();
    for (ServiceUserFileSlot& slot : g_serviceUserFileSlots) {
        if (!slot.thread) continue;
        const unsigned long long ageMs = nowMs > slot.startedMs ? nowMs - slot.startedMs : 0;
        if (slot.holdsGate && service_user_file_excuses_silence(ageMs)) check.excusesSilence = true;
        if (service_user_file_is_overdue(ageMs, deadlineMs) && CancelSynchronousIo(slot.thread)) {
            check.cancelledLabel = slot.label;
            check.cancelledAgeMs = ageMs;
        }
    }
    ReleaseSRWLockExclusive(&g_serviceUserFileLock);
    return check;
}
#endif

#endif
