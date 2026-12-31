// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The three client-requested file writes (log snapshot, JSON snapshot, probe
// report).  Split out of main_service_pipe.cpp, which had reached its size
// ratchet, and included from the position that case body occupied so the
// amalgamated ordering -- and therefore every symbol it depends on -- is
// unchanged.
//
// The text is built as the service: reading the driver, and loading it if need
// be, is never done with the caller's identity.  Only the file itself is
// written under the caller's own token.  The service runs as SYSTEM and would
// happily write anywhere; impersonating means the path is resolved and the file
// created with exactly the rights the requesting user has.  The path is
// validated under that impersonation, and the written file is verified
// afterwards, because validation and creation are two separate moments.
//
// By then the runtime lock and the dispatch queue are released: how long that
// folder takes concerns this request alone (service_user_file_watch.h).

static bool service_build_requested_report(unsigned int command, HeapBuffer* report,
    char* err, size_t errSize) {
    if (command == SERVICE_CMD_WRITE_LOG_SNAPSHOT) return build_log_snapshot(report, err, errSize);
    if (command == SERVICE_CMD_WRITE_JSON_SNAPSHOT) return build_json_snapshot(report, err, errSize);
    return build_probe_report(report, err, errSize);
}

static bool service_write_report_as_caller(const ServiceRequest& request, const HeapBuffer& report,
    HANDLE callerToken, DWORD callerPid, char* err, size_t errSize) {
    ServiceUserFileScope userFile("report file");
    ScopedServiceClientImpersonation impersonation(callerToken);
    if (!impersonation.active()) {
        set_message(err, errSize,
            "Failed impersonating the authenticated client for output write (error %lu)",
            GetLastError());
        return false;
    }
    if (!service_validate_file_write_path(request.path, err, errSize)) {
        debug_log("service file command: caller-scoped path validation failed command=%u pid=%lu: %s\n",
            (unsigned int)request.command, (unsigned long)callerPid, err[0] ? err : "unknown");
        return false;
    }
    return write_text_file_atomic(request.path, (const char*)report.ptr, report.size(), err, errSize) &&
        service_verify_written_file_path(request.path, err, errSize);
}

// True if `report` is ready and still has to be written.
static bool service_handle_file_write_command(const ServiceRequest& request,
    ServiceResponse& response, HeapBuffer& report) {
    char detail[256] = {};
    char fileErr[256] = {};
    bool ok = false;
    lock_service_runtime();
    {
    ServiceHardwareWorkScope hardwareWork("file command");
    ok = hardware_initialize(detail, sizeof(detail));
    service_note_hardware_progress();
    // A probe report is the diagnostic for a machine where hardware init is
    // exactly what fails, so it is the one command still written without it.
    if (!ok && request.command != SERVICE_CMD_WRITE_PROBE_REPORT) {
        response.status = SERVICE_STATUS_ERROR;
        StringCchCopyA(response.message, ARRAY_COUNT(response.message), detail[0] ? detail : "Hardware initialization failed");
        unlock_service_runtime();
        return false;
    }
    bool offsetsOk = false;
    if (ok && !read_live_curve_snapshot_settled(4, 40, &offsetsOk)) {
        debug_log("service file command: live curve refresh failed before file write\n");
    }
    if (ok) {
        refresh_global_state(detail, sizeof(detail));
        // The window's telemetry normally keeps these current; without an open
        // window nothing has read them since the service started.
        if (!nvml_crash_recovery_active()) service_refresh_live_sensors();
    }
    ok = service_build_requested_report(request.command, &report, fileErr, sizeof(fileErr));
    populate_service_snapshot(&response.snapshot);
    if (g_serviceControlStateValid) response.controlState = g_serviceControlState;
    }
    unlock_service_runtime();
    response.status = ok ? SERVICE_STATUS_OK : SERVICE_STATUS_ERROR;
    if (!ok) {
        StringCchCopyA(response.message, ARRAY_COUNT(response.message), fileErr[0] ? fileErr : "Failed building requested file");
    }
    return ok;
}

// The rest of the answer is complete by now; only its outcome is still open.
static void service_finish_file_write_command(const ServiceRequest& request,
    ServiceResponse& response, const HeapBuffer& report, HANDLE callerToken, DWORD callerPid) {
    char fileErr[256] = {};
    const bool writeOk = service_write_report_as_caller(request, report,
        callerToken, callerPid, fileErr, sizeof(fileErr));
    if (writeOk) {
        StringCchPrintfA(response.message, ARRAY_COUNT(response.message), "Wrote %s", request.path[0] ? request.path : "requested output file");
    } else {
        response.status = SERVICE_STATUS_ERROR;
        response.outcomeSeverity = service_response_resolve_outcome_severity(
            response.status, response.outcomeSeverity);
        StringCchCopyA(response.message, ARRAY_COUNT(response.message), fileErr[0] ? fileErr : "Failed writing requested file");
    }
}
