// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once
// Included after the daemon state store; preserves pending recovery before a new journal.

// The record on disk before PREPARED replaces it, for the unattended path.
struct LinuxDurablePriorRecord {
    LinuxDaemonStateRecord record;
    bool present;
};

static bool daemon_prior_record_load(LinuxDurablePriorRecord* prior, char* err, size_t errSize) {
    bool migrated = false;
    const LinuxDaemonStateLoadResult result = linux_daemon_state_load(
        GC_DAEMON_STATE_FILE, &prior->record, err, errSize, &migrated);
    prior->present = result == LINUX_DAEMON_STATE_LOADED;
    return result != LINUX_DAEMON_STATE_IO_ERROR;
}

static bool daemon_prior_record_put_back(const LinuxDurablePriorRecord& prior, char* err, size_t errSize) {
    return prior.present
        ? linux_daemon_state_store(GC_DAEMON_STATE_FILE, &prior.record, err, errSize)
        : linux_daemon_state_remove(GC_DAEMON_STATE_FILE, err, errSize);
}

// The uncertainty belongs to the GPU its record names. A success elsewhere
// would clear it and forget what may still be active there. A record without a
// target, or whose GPU is gone or ambiguous, must not block the others.
static bool daemon_uncertain_record_allows_selected_gpu(LinuxGpuController& ctl,
    const LinuxDaemonStateRecord& record, char* err, size_t errSize) {
    if (!record.targetGpu.valid) return true;
    const auto recorded = linux_gpu_restore_selection(&record.targetGpu,
        (GpuLocationRole)record.targetLocationRole, ctl.gpu.adapters, ctl.gpu.adapterCount,
        &record.targetUuid, ctl.gpu.adapterUuids, nullptr);
    const bool other = recorded.index >= 0 && recorded.writeResolved &&
        (unsigned int)recorded.index != ctl.gpu.selectedAdapterIndex;
    dlog("daemon state: uncertain record names adapter %d (resolved=%d), selected=%u -> %s\n",
         recorded.index, recorded.writeResolved ? 1 : 0, ctl.gpu.selectedAdapterIndex,
         other ? "write refused" : "write allowed");
    if (!other) return true;
    const GpuAdapterInfo& gpu = ctl.gpu.adapters[recorded.index];
    gc_snprintf(err, errSize, "the last change on GPU %04x:%02x:%02x.%u did not finish and may "
        "still be active; Apply or Reset that GPU first",
        gpu.pciDomain, gpu.pciBus, gpu.pciDevice, gpu.pciFunction);
    return false;
}

// Capture before PREPARED replaces the durable record. An I/O failure does
// not justify discarding evidence; abort the operation before a hardware write.
// Without uncertainty, saved settings this start did not load are captured
// too: a request that changes nothing must not delete them.
static bool capture_prior_record(LinuxGpuController& ctl, bool uncertain, LinuxDaemonStateRecord* record,
                                     bool* captured, char* err, size_t errSize, bool forReset = false) {
    *captured = false;
    if (!uncertain && ctl.hasActiveDesired) return true;
    bool migrated = false;
    const LinuxDaemonStateLoadResult result = linux_daemon_state_load(
        GC_DAEMON_STATE_FILE, record, err, errSize, &migrated);
    if (result == LINUX_DAEMON_STATE_IO_ERROR) {
        dlog("daemon state: cannot preserve the saved intent before mutation: %s\n",
             err[0] ? err : "state read failed");
        return false;
    }
    if (!uncertain) {
        *captured = result == LINUX_DAEMON_STATE_LOADED && record->state == LINUX_DAEMON_RECORD_ACTIVE;
        dlog("daemon state: saved intent not loaded at start captured=%d load=%d\n",
             *captured ? 1 : 0, (int)result);
        // Boot settings still waiting for the GPU: their named controls may be
        // active on the card and nobody has taken them over yet.
        if (!ctl.bootRestoreDeferred) return true;
    } else {
        *captured = result == LINUX_DAEMON_STATE_LOADED;
        if (*captured && !daemon_uncertain_record_allows_selected_gpu(ctl, *record, err, errSize)) return false;
    }
    if (*captured && record->graphicsControlSurfaces) {
        if (!linux_graphics_adopt_pending_record(&ctl.gpu, record, forReset)) {
            gc_strlcpy(err, errSize, "Pending named graphics recovery requires Reset on its bound GPU");
            dlog("graphics-offset: recovery adoption refused reset=%d mask=%u\n",
                forReset ? 1 : 0, record->graphicsControlSurfaces);
            return false;
        }
    }
    if (uncertain) dlog("daemon state: prior uncertain intent captured=%d load=%d\n",
         *captured ? 1 : 0, (int)result);
    return true;
}
