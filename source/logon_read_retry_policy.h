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

#endif
