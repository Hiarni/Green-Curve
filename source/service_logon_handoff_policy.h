// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Admission of settings-free logon handoffs.  They may arrive before their
// session is WTS-active, so the active-session rule does not apply to them;
// these rules keep one session's handoff from displacing another's logon.
#ifndef GREEN_CURVE_SERVICE_LOGON_HANDOFF_POLICY_H
#define GREEN_CURVE_SERVICE_LOGON_HANDOFF_POLICY_H

#include "service_lifecycle_policy.h"

// The caller must be the user the session belongs to.  An unresolved session
// user is not evidence against the caller: early in a logon the token is not
// queryable yet, and the identity is verified again before any write.
static inline bool service_logon_handoff_user_permitted(
    const ServiceLifecycleIdentity* caller, const char* sessionUserSid) {
    if (!caller || !caller->valid || !caller->sid[0]) return false;
    return !sessionUserSid || !sessionUserSid[0] ||
        strcmp(caller->sid, sessionUserSid) == 0;
}

// Handoffs the worker has not drained yet, at most one per session and user.
struct ServiceLogonHandoffQueue {
    enum { CAPACITY = 8 };
    unsigned int count;
    ServiceLifecycleIdentity items[CAPACITY];
};

static inline bool service_logon_handoff_queue_add(
    ServiceLogonHandoffQueue* queue, const ServiceLifecycleIdentity* identity) {
    if (!queue || !identity || !identity->valid) return false;
    for (unsigned int i = 0; i < queue->count; ++i) {
        if (service_lifecycle_identity_equal_session_and_user(
                &queue->items[i], identity)) {
            queue->items[i] = *identity;
            return true;
        }
    }
    if (queue->count >= ServiceLogonHandoffQueue::CAPACITY) return false;
    queue->items[queue->count++] = *identity;
    return true;
}

// The reducer holds one pending logon.  A handoff from a session that is not
// active must not replace the pending logon of the session that is; the WTS
// logon event of a real user switch still does.
static inline bool service_logon_handoff_keeps_pending(
    const ServiceLifecycleState* state, const ServiceLifecycleIdentity* handoff,
    bool activeSessionKnown, gc_u32 activeSessionId) {
    return state && handoff && state->logonPending && activeSessionKnown &&
        state->pendingLogonIdentity.valid &&
        state->pendingLogonIdentity.sessionId == activeSessionId &&
        handoff->sessionId != activeSessionId;
}

#endif // GREEN_CURVE_SERVICE_LOGON_HANDOFF_POLICY_H
