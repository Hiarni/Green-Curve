// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// How the daemon keeps a stalled fan across its own restart
// (fan_stall_record.h).  Included by linux_fan_runtime.h; callers hold g_lock.
#ifndef GREEN_CURVE_LINUX_FAN_STALL_MEMORY_H
#define GREEN_CURVE_LINUX_FAN_STALL_MEMORY_H

#include "fan_stall_record.h"

// The file follows ctl.fanFault.
static void daemon_fan_stall_store(LinuxGpuController& ctl, bool wasStall) {
    char err[256] = {};
    if (ctl.fanFault.kind == SERVICE_FAN_FAULT_STALL) {
        char bootId[FAN_STALL_BOOT_ID_CHARS] = {};
        linux_read_boot_id(bootId, sizeof(bootId));
        const FanStallRecord record = fan_stall_record_make(ctl.fanFault, ctl.fanFaultGpu, bootId);
        const bool ok = linux_fan_stall_record_store(GC_DAEMON_FAN_STALL_FILE, &record, err, sizeof(err));
        dlog("daemon fan stall memory: serial=%u kept until reboot ok=%d%s%s\n",
             (unsigned int)ctl.fanFault.serial, ok ? 1 : 0, err[0] ? ": " : "", err);
    } else if (wasStall) {
        const bool ok = linux_daemon_state_remove(GC_DAEMON_FAN_STALL_FILE, err, sizeof(err));
        dlog("daemon fan stall memory: removed ok=%d%s%s\n", ok ? 1 : 0, err[0] ? ": " : "", err);
    }
}

// Before any startup write.
static void daemon_fan_stall_load_at_boot(LinuxGpuController& ctl) {
    FanStallRecord record;
    char err[256] = {};
    const int loaded = linux_fan_stall_record_load(GC_DAEMON_FAN_STALL_FILE, &record, err, sizeof(err));
    if (loaded == 0) return;
    char bootId[FAN_STALL_BOOT_ID_CHARS] = {};
    linux_read_boot_id(bootId, sizeof(bootId));
    const bool usable = loaded == 1 && fan_stall_record_usable(&record, sizeof(record), bootId);
    dlog("daemon fan stall memory: record from an earlier daemon %s%s%s\n",
         usable ? "is in force again" : "is from another boot or not usable", err[0] ? ": " : "", err);
    if (usable) {
        ctl.fanFault = record.fault;
        ctl.fanFaultGpu = record.gpu;
        g_daemonFanFaultSerial = record.fault.serial;
    } else {
        linux_daemon_state_remove(GC_DAEMON_FAN_STALL_FILE, err, sizeof(err));
    }
}

// A startup profile or a resume is not the decision to use that fan again.
static bool daemon_fan_stall_withhold(LinuxGpuController& ctl, DesiredSettings* intent,
                                      const DesiredSettings* previous, const char* origin) {
    if (!fan_stall_concerns(ctl.fanFault, ctl.fanFaultGpu, ctl.gpu.selectedGpu, ctl.gpu.adapterCount) ||
        !fan_stall_strip_restored_fan(intent, previous)) return false;
    dlog("daemon fan fault: %s leaves the stalled fan alone (emergency duty=%d)\n",
         origin, intent->hasFan ? 1 : 0);
    return true;
}

#endif // GREEN_CURVE_LINUX_FAN_STALL_MEMORY_H
