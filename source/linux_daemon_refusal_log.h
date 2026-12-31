// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Repeat suppression for refused connections and failed accepts.  Keyed by
// account (or errno), never by pid: a client that forks gets a new pid each
// time.  The first event logs in full, later ones are counted and reported once
// per interval, and a pending count is reported when the key goes quiet.
// The daemon's single accept loop owns it; it holds no lock.
#ifndef GREEN_CURVE_LINUX_DAEMON_REFUSAL_LOG_H
#define GREEN_CURVE_LINUX_DAEMON_REFUSAL_LOG_H

#include <stdio.h>
#include <string.h>

enum : unsigned long long { DAEMON_REFUSAL_LOG_INTERVAL_MS = 60ull * 1000ull };
enum { DAEMON_REFUSAL_LOG_SLOTS = 8 };

struct DaemonRefusalLogSlot {
    bool used;
    long key;
    unsigned long long windowStartMs;
    unsigned long long count;  // since the last line for this key
};

struct DaemonRefusalLog {
    const char* what;  // "refused uid", "accept error"
    DaemonRefusalLogSlot slots[DAEMON_REFUSAL_LOG_SLOTS];
    // Keys that found every slot busy; reported as one count.
    DaemonRefusalLogSlot overflow;
};

typedef void (*DaemonRefusalLogEmit)(void* ctx, const char* line);

static inline void daemon_refusal_log_summary(const DaemonRefusalLog* log,
    DaemonRefusalLogSlot* slot, unsigned long long nowMs,
    DaemonRefusalLogEmit emit, void* ctx) {
    if (slot->count) {
        char line[160];
        if (slot == &log->overflow)
            snprintf(line, sizeof(line), "daemon: %s (others): %llu more in %llu s\n",
                     log->what, slot->count, (nowMs - slot->windowStartMs) / 1000ull);
        else
            snprintf(line, sizeof(line), "daemon: %s=%ld: %llu more in %llu s\n",
                     log->what, slot->key, slot->count, (nowMs - slot->windowStartMs) / 1000ull);
        emit(ctx, line);
    }
    slot->count = 0;
    slot->windowStartMs = nowMs;
}

// Report and retire what is due.  Called on every loop wakeup; `final` reports
// every pending count at shutdown.
static inline void daemon_refusal_log_sweep(DaemonRefusalLog* log,
    unsigned long long nowMs, DaemonRefusalLogEmit emit, void* ctx, bool final = false) {
    for (int i = 0; i <= DAEMON_REFUSAL_LOG_SLOTS; ++i) {
        DaemonRefusalLogSlot* slot = i < DAEMON_REFUSAL_LOG_SLOTS ? &log->slots[i] : &log->overflow;
        if (!slot->used || (!final && nowMs - slot->windowStartMs < DAEMON_REFUSAL_LOG_INTERVAL_MS)) continue;
        const bool quiet = slot->count == 0;
        daemon_refusal_log_summary(log, slot, nowMs, emit, ctx);
        if (quiet || final) slot->used = false;
    }
}

// Record one event.  True when the caller should log its full line now.
static inline bool daemon_refusal_log_note(DaemonRefusalLog* log, long key,
    unsigned long long nowMs, DaemonRefusalLogEmit emit, void* ctx) {
    daemon_refusal_log_sweep(log, nowMs, emit, ctx);
    DaemonRefusalLogSlot* slot = nullptr;
    for (DaemonRefusalLogSlot& candidate : log->slots) {
        if (candidate.used && candidate.key == key) {
            ++candidate.count;
            return false;
        }
        if (!candidate.used && !slot) slot = &candidate;
    }
    if (!slot) {
        if (!log->overflow.used) {
            log->overflow.used = true;
            log->overflow.windowStartMs = nowMs;
        }
        ++log->overflow.count;
        return false;
    }
    slot->used = true;
    slot->key = key;
    slot->windowStartMs = nowMs;
    slot->count = 0;
    return true;
}

#endif // GREEN_CURVE_LINUX_DAEMON_REFUSAL_LOG_H
