// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The service pipe's access rights, on a real pipe object with the production
// security descriptor.
#include <stdio.h>
#ifdef _WIN32
#include "app_shared.h"
#include "service_pipe_access_policy.h"
#include <sddl.h>

namespace {

struct Pipe {
    HANDLE handle;
    explicit Pipe(HANDLE h) : handle(h) {}
    ~Pipe() { if (valid()) CloseHandle(handle); }
    bool valid() const { return handle != INVALID_HANDLE_VALUE; }
    Pipe(const Pipe&) = delete;
    Pipe& operator=(const Pipe&) = delete;
};

void pipe_name(WCHAR* out, size_t count) {
    StringCchPrintfW(out, count, L"\\\\.\\pipe\\gc-access-test-%lu", GetCurrentProcessId());
}

HANDLE create_server(const WCHAR* name, PSECURITY_DESCRIPTOR sd, bool first) {
    SECURITY_ATTRIBUTES sa = {sizeof(sa), sd, FALSE};
    return CreateNamedPipeW(name,
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | (first ? FILE_FLAG_FIRST_PIPE_INSTANCE : 0),
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
        4, 256, 256, 1000, sd ? &sa : nullptr);
}

HANDLE open_client(const WCHAR* name, DWORD access) {
    return CreateFileW(name, access, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
}

// The mask the descriptor grants to Authenticated Users.
DWORD authenticated_users_mask(PSECURITY_DESCRIPTOR sd) {
    BOOL present = FALSE, defaulted = FALSE;
    PACL dacl = nullptr;
    BYTE sid[SECURITY_MAX_SID_SIZE];
    DWORD sidSize = sizeof(sid);
    if (!GetSecurityDescriptorDacl(sd, &present, &dacl, &defaulted) || !present || !dacl ||
        !CreateWellKnownSid(WinAuthenticatedUserSid, nullptr, sid, &sidSize)) return 0;
    DWORD mask = 0;
    for (DWORD i = 0; i < dacl->AceCount; ++i) {
        ACCESS_ALLOWED_ACE* ace = nullptr;
        if (GetAce(dacl, i, (void**)&ace) && ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE &&
            EqualSid(&ace->SidStart, sid)) mask |= ace->Mask;
    }
    return mask;
}

int run_access_rights() {
    PSECURITY_DESCRIPTOR sd = nullptr;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            SERVICE_PIPE_SDDL, SDDL_REVISION_1, &sd, nullptr)) return 15010;
    const DWORD granted = authenticated_users_mask(sd);
    int result = 0;
    if (granted != SERVICE_PIPE_CLIENT_ACCESS) result = 15011;
    else if (granted & FILE_CREATE_PIPE_INSTANCE) result = 15012;
    WCHAR name[96];
    pipe_name(name, ARRAY_COUNT(name));
    if (!result) {
        Pipe server(create_server(name, sd, true));
        Pipe client(server.valid() ? open_client(name, SERVICE_PIPE_CLIENT_ACCESS) : INVALID_HANDLE_VALUE);
        DWORD mode = PIPE_READMODE_MESSAGE;
        if (!server.valid()) result = 15013;
        else if (!client.valid()) result = 15014;
        // What the client does right after connecting must stay possible.
        else if (!SetNamedPipeHandleState(client.handle, &mode, nullptr, nullptr)) result = 15015;
        else if (!IsUserAnAdmin()) {
            // Elevated runs hold the Administrators entry and may add instances.
            Pipe extra(create_server(name, sd, false));
            if (extra.valid() || GetLastError() != ERROR_ACCESS_DENIED) result = 15016;
        }
    }
    LocalFree(sd);
    return result;
}

// A client that connects and leaves before the listener looks must cost nothing
// but a disconnect: the same instance then serves the next client.
int run_departed_client() {
    WCHAR name[96];
    pipe_name(name, ARRAY_COUNT(name));
    Pipe server(create_server(name, nullptr, true));
    if (!server.valid()) return 15020;
    {
        Pipe client(open_client(name, SERVICE_PIPE_CLIENT_ACCESS));
        if (!client.valid()) return 15021;
    }
    OVERLAPPED ov = {};
    ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!ov.hEvent) return 15022;
    int result = 0;
    if (ConnectNamedPipe(server.handle, &ov) ||
        !service_pipe_connect_error_is_departed_client(GetLastError())) result = 15023;
    else if (!DisconnectNamedPipe(server.handle)) result = 15024;
    else if (ConnectNamedPipe(server.handle, &ov) || GetLastError() != ERROR_IO_PENDING) result = 15025;
    else {
        Pipe next(open_client(name, SERVICE_PIPE_CLIENT_ACCESS));
        DWORD bytes = 0;
        if (!next.valid()) {
            CancelIoEx(server.handle, &ov);
            result = 15026;
        }
        if (!GetOverlappedResult(server.handle, &ov, &bytes, TRUE) && !result) result = 15027;
    }
    CloseHandle(ov.hEvent);
    if (result) return result;
    if (service_pipe_connect_error_is_departed_client(ERROR_PIPE_CONNECTED) ||
        service_pipe_connect_error_is_departed_client(ERROR_INVALID_HANDLE)) return 15028;
    return 0;
}

} // namespace

int run_service_pipe_access_tests() {
    if (int failure = run_access_rights()) return failure;
    return run_departed_client();
}
#else
int run_service_pipe_access_tests() { return 0; }
#endif
#ifdef GC_PIPE_ACCESS_FIXTURE_MAIN
int main() { const int r = run_service_pipe_access_tests(); if (r) fprintf(stderr, "pipe access: %d\n", r); return r != 0; }
#endif
