// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// A fan that stood still under a custom duty, kept until the PC restarts: a
// restarted service would otherwise start the same curve on the same fan, from
// a profile nobody pressed Apply for.  Windows keeps it in a volatile registry
// key, Linux in a state file that names the boot it belongs to.
#ifndef GREEN_CURVE_FAN_STALL_RECORD_H
#define GREEN_CURVE_FAN_STALL_RECORD_H

#include "gpu_core.h"
#include "fan_curve.h"
#include "fan_runtime_policy.h"
#include "gpu_adapter_identity.h"
#include "service_protocol.h"
#include <string.h>

enum : gc_u32 { FAN_STALL_RECORD_MAGIC = 0x54534647u, FAN_STALL_RECORD_VERSION = 1u };
enum { FAN_STALL_BOOT_ID_CHARS = 40 };

struct FanStallRecord {
    gc_u32 magic;
    gc_u32 version;
    gc_u32 size;
    char bootId[FAN_STALL_BOOT_ID_CHARS];  // empty where the store itself ends with the boot
    GpuAdapterInfo gpu;
    ServiceFanFault fault;
};

static inline FanStallRecord fan_stall_record_make(const ServiceFanFault& fault,
    const GpuAdapterInfo& gpu, const char* bootId) {
    FanStallRecord record;
    memset(&record, 0, sizeof(record));
    record.magic = FAN_STALL_RECORD_MAGIC;
    record.version = FAN_STALL_RECORD_VERSION;
    record.size = (gc_u32)sizeof(record);
    record.gpu = gpu;
    record.fault = fault;
    const size_t length = bootId ? strlen(bootId) : 0;
    if (length < sizeof(record.bootId)) memcpy(record.bootId, bootId ? bootId : "", length);
    return record;
}

// Ours, complete, and from this boot.  An unknown boot proves nothing, and a
// warning too many is the harmless side.
static inline bool fan_stall_record_usable(const FanStallRecord* record, size_t size, const char* bootId) {
    if (!record || size != sizeof(*record) || record->magic != FAN_STALL_RECORD_MAGIC ||
        record->version != FAN_STALL_RECORD_VERSION || record->size != (gc_u32)sizeof(*record) ||
        record->bootId[sizeof(record->bootId) - 1] || record->gpu.name[sizeof(record->gpu.name) - 1] ||
        record->fault.kind != SERVICE_FAN_FAULT_STALL || !service_fan_fault_wire_valid(&record->fault))
        return false;
    return !bootId || !bootId[0] || strcmp(record->bootId, bootId) == 0;
}

// The recorded stall concerns the selected GPU; unknown counts as yes.
static inline bool fan_stall_concerns(const ServiceFanFault& fault, const GpuAdapterInfo& stalled,
    const GpuAdapterInfo& selected, unsigned int adapterCount) {
    return fault.kind == SERVICE_FAN_FAULT_STALL && (!stalled.valid || !selected.valid ||
        gpu_adapter_is_same_write_target(&stalled, &selected, adapterCount));
}

static inline bool fan_is_emergency_duty(const DesiredSettings& d) {
    return d.hasFan && d.fanMode == FAN_MODE_FIXED && d.fanPercent == FAN_RUNTIME_EMERGENCY_PERCENT;
}

// For a restore nobody pressed Apply for: no fan regulation from `intent`.  The
// emergency duty the driver left us with (`previous`) stays instead.
static inline bool fan_stall_strip_restored_fan(DesiredSettings* intent, const DesiredSettings* previous) {
    if (!intent->hasFan || fan_is_emergency_duty(*intent)) return false;
    const bool emergency = previous && fan_is_emergency_duty(*previous);
    intent->hasFan = emergency;
    intent->fanAuto = !emergency;
    intent->fanMode = emergency ? FAN_MODE_FIXED : FAN_MODE_AUTO;
    intent->fanPercent = emergency ? FAN_RUNTIME_EMERGENCY_PERCENT : 0;
    return true;
}

#endif // GREEN_CURVE_FAN_STALL_RECORD_H
