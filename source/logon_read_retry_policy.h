// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// A configuration file another program holds open gives no sign when it is let
// go, unlike a changed one.  So a pending logon asks again on its own a few
// times, further apart each time, and then waits for a real event as before.
#ifndef GREEN_CURVE_LOGON_READ_RETRY_POLICY_H
#define GREEN_CURVE_LOGON_READ_RETRY_POLICY_H

#define LOGON_READ_RETRY_LIMIT 5
#define LOGON_READ_RETRY_FIRST_MS 1000u

// 0: no further attempt of its own.
static inline unsigned int logon_read_retry_delay_ms(unsigned int attemptsMade) {
    return attemptsMade >= LOGON_READ_RETRY_LIMIT ? 0u : LOGON_READ_RETRY_FIRST_MS << attemptsMade;
}

struct LogonReadRetry {
    unsigned long long dueMs;  // 0: none
    unsigned int made;
};

static inline unsigned int logon_read_retry_arm(LogonReadRetry* retry, unsigned long long nowMs) {
    const unsigned int delay = logon_read_retry_delay_ms(retry->made);
    if (!delay) return 0u;
    ++retry->made;
    retry->dueMs = nowMs + delay;
    return delay;
}

// Asked on every wake.  Only a due retry is taken; any other wake leaves it, for
// the watched folder reports every write in it, our own log's included.
static inline bool logon_read_retry_take_due(LogonReadRetry* retry, unsigned long long nowMs) {
    if (!retry->dueMs || nowMs < retry->dueMs) return false;
    retry->dueMs = 0;
    return true;
}

// A real event is about to be acted on: it replaces the retry and starts over.
static inline void logon_read_retry_restart(LogonReadRetry* retry) {
    retry->dueMs = 0;
    retry->made = 0;
}

#endif
