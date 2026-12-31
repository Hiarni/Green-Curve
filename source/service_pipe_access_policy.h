// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Who may do what with the service pipe object, and how a listener reads a
// failed ConnectNamedPipe.  Shared by the service, its client and the tests so
// the granted and the requested rights cannot drift apart.
#ifndef GREEN_CURVE_SERVICE_PIPE_ACCESS_POLICY_H
#define GREEN_CURVE_SERVICE_PIPE_ACCESS_POLICY_H

#include <windows.h>

// A client talks over an instance; only the service adds instances.  The
// generic write right contains FILE_CREATE_PIPE_INSTANCE (the pipe meaning of
// FILE_APPEND_DATA), so clients are granted, and ask for, everything else.
static constexpr DWORD SERVICE_PIPE_CLIENT_ACCESS =
    (FILE_GENERIC_READ | FILE_GENERIC_WRITE) & ~(DWORD)FILE_CREATE_PIPE_INSTANCE;
static_assert(SERVICE_PIPE_CLIENT_ACCESS == 0x12019B,
    "the AU entry below spells this mask");

// SYSTEM and Administrators full, authenticated users the client rights.  WHICH
// session may control the GPU is decided per request, not here.
static const WCHAR SERVICE_PIPE_SDDL[] =
    L"D:(A;;GA;;;SY)(A;;GA;;;BA)(A;;0x12019b;;;AU)";

// ERROR_NO_DATA: a client connected and left before the listener looked.  The
// instance is healthy and only needs a DisconnectNamedPipe; ending the worker
// for it would let any short-lived client shrink the pool.
static inline bool service_pipe_connect_error_is_departed_client(DWORD error) {
    return error == ERROR_NO_DATA;
}

#endif // GREEN_CURVE_SERVICE_PIPE_ACCESS_POLICY_H
