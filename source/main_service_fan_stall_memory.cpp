// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Where the service keeps a stalled fan across its own restart
// (fan_stall_record.h).  The key lies below the service's own key, which only
// administrators can change, and is volatile: it never survives a boot.

static const WCHAR* const SERVICE_FAN_STALL_VALUE = L"Record";

static LSTATUS service_fan_stall_key(HKEY* key, bool create) {
    const WCHAR* const path = L"SYSTEM\\CurrentControlSet\\Services\\GreenCurveService\\FanStall";
    if (!create)
        return RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_QUERY_VALUE | KEY_SET_VALUE, key);
    return RegCreateKeyExW(HKEY_LOCAL_MACHINE, path, 0, nullptr, REG_OPTION_VOLATILE,
        KEY_SET_VALUE, nullptr, key, nullptr);
}

static void service_fan_stall_remember(const ServiceFanFault& fault, const GpuAdapterInfo& gpu) {
    const FanStallRecord record = fan_stall_record_make(fault, gpu, nullptr);
    HKEY key = nullptr;
    LSTATUS status = service_fan_stall_key(&key, true);
    if (status == ERROR_SUCCESS) {
        status = RegSetValueExW(key, SERVICE_FAN_STALL_VALUE, 0, REG_BINARY,
            reinterpret_cast<const BYTE*>(&record), sizeof(record));
        RegCloseKey(key);
    }
    debug_log("fan stall memory: serial=%u kept until the PC restarts (status=%ld)\n",
        (unsigned int)fault.serial, (long)status);
}

static void service_fan_stall_forget() {
    HKEY key = nullptr;
    LSTATUS status = service_fan_stall_key(&key, false);
    if (status == ERROR_FILE_NOT_FOUND) return;
    if (status == ERROR_SUCCESS) {
        status = RegDeleteValueW(key, SERVICE_FAN_STALL_VALUE);
        RegCloseKey(key);
    }
    if (status != ERROR_FILE_NOT_FOUND)
        debug_log("fan stall memory: removed (status=%ld)\n", (long)status);
}

// Before the lifecycle worker and the clients.
static void service_fan_stall_load_at_start() {
    HKEY key = nullptr;
    if (service_fan_stall_key(&key, false) != ERROR_SUCCESS) return;
    FanStallRecord record = {};
    DWORD type = 0, size = sizeof(record);
    const LSTATUS status = RegQueryValueExW(key, SERVICE_FAN_STALL_VALUE, nullptr, &type,
        reinterpret_cast<BYTE*>(&record), &size);
    RegCloseKey(key);
    if (status == ERROR_FILE_NOT_FOUND) return;
    const bool adopted = status == ERROR_SUCCESS && type == REG_BINARY &&
        service_fan_stall_adopt(&record, size);
    debug_log("fan stall memory: record from before the service start %s (status=%ld size=%lu)\n",
        adopted ? "is in force again" : "was not usable", (long)status, (unsigned long)size);
}
