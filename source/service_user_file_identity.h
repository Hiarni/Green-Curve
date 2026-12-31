// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The one way the service changes a file in a user's own folder.
#ifndef GREEN_CURVE_SERVICE_USER_FILE_IDENTITY_H
#define GREEN_CURVE_SERVICE_USER_FILE_IDENTITY_H

#include "debug_log_identity.h"
#include "service_user_file_watch.h"

static bool service_runtime_lock_held_by_current_thread();

// A stretch that may be part of an Apply or Reset.  Only then does the hardware
// gate stand still because of it; elsewhere it must not excuse a hung driver.
class ServiceUserFileAccess : public ServiceUserFileScope {
public:
    explicit ServiceUserFileAccess(const char* what)
        : ServiceUserFileScope(what, service_runtime_lock_held_by_current_thread()) {}
};

// main_debug_log_writer.cpp: the destination and user identity in force now.
static bool debug_log_capture_current_route(GcDebugLogRoute* out);

// Runs `write` with the rights of the user whose folder it touches.  The user
// controls every folder on such a path, so it is never followed with the
// service's own rights.  A client command already runs under its caller and
// keeps that identity; without any user identity nothing is written.
template <typename Write>
static bool with_service_user_file_identity(const char* what, Write write) {
    if (!app_is_service_process()) return write();
    ServiceUserFileAccess userFile(what);
    HANDLE current = nullptr;
    if (OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &current)) {
        CloseHandle(current);
        return write();
    }
    const DWORD tokenError = GetLastError();
    GcDebugLogRoute route;
    if (tokenError == ERROR_NO_TOKEN) debug_log_capture_current_route(&route);
    GcDebugLogIdentity identity(route.userToken, true);
    if (!identity.valid()) {
        debug_log("user file: %s not written, no user identity (error %lu)\n", what, tokenError);
        return false;
    }
    return write();
}

#endif // GREEN_CURVE_SERVICE_USER_FILE_IDENTITY_H
