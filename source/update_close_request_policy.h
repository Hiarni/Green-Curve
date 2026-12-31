// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// While an update is installed, every Green Curve window is asked to close.
// The one exception is the window setup itself opens at the end: it may still
// see the request of the run that opened it.
#pragma once

// Startup title setup gives that window.  It is never shown, and a version
// that does not know it ignores it.
#define GC_OPENED_BY_SETUP_TITLE L"Green Curve opened by setup"

struct GcUpdateCloseRequest {
    // Set for a window setup opened, until the service is seen without a request.
    bool ignoreCurrentRun;
};

static inline bool gc_update_close_requested(GcUpdateCloseRequest* state, bool requested) {
    if (!requested) state->ignoreCurrentRun = false;
    return requested && !state->ignoreCurrentRun;
}
