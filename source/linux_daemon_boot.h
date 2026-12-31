// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#pragma once

static void daemon_apply_boot_policy(LinuxGpuController& ctl, bool deferred = false) {
    LinuxDaemonStateRecord saved = {};
    char err[256] = {};
    bool migrated = false;
    const LinuxDaemonStateLoadResult load = linux_daemon_state_load(
        GC_DAEMON_STATE_FILE, &saved, err, sizeof(err), &migrated);
    if (load == LINUX_DAEMON_STATE_LOADED) {
        if (err[0]) dlog("daemon: %s\n", err);
        // Once per start: a later run must not replace a newer operation.
        if (saved.operationId != 0 && !deferred) {
            const gc_u32 state = saved.state != LINUX_DAEMON_RECORD_ACTIVE ||
                saved.operationState == SERVICE_OPERATION_IN_PROGRESS
                ? (gc_u32)SERVICE_OPERATION_OUTCOME_UNKNOWN : saved.operationState;
            const gc_u32 status = state == SERVICE_OPERATION_SUCCEEDED
                ? (gc_u32)SERVICE_STATUS_OK : (gc_u32)SERVICE_STATUS_ERROR;
            service_operation_restore(&ctl.operationTracker, saved.operationId, state, status,
                service_response_resolve_outcome_severity(status, SERVICE_OUTCOME_SEVERITY_SUCCESS),
                state == SERVICE_OPERATION_SUCCEEDED
                    ? "operation restored from committed daemon state"
                    : "operation outcome became uncertain across daemon restart");
        }
    }
    switch (linux_daemon_boot_action(ctl.startupPolicy.mode, load, saved)) {
        case LINUX_DAEMON_BOOT_RECOVERY:
            ctl.stateUncertain = true;
            ++ctl.uncertainSerial;
            dlog("daemon: startup journal requires explicit recovery (load=%d state=%u named=%u): %s\n",
                 (int)load, saved.state, saved.graphicsControlSurfaces,
                 err[0] ? err : "automatic write withheld");
            break;
        case LINUX_DAEMON_BOOT_PROFILE:
            if (!apply_startup_profile_policy(ctl, load == LINUX_DAEMON_STATE_LOADED ? &saved : nullptr) &&
                saved.graphicsControlSurfaces && !ctl.stateUncertain && !ctl.bootRestoreDeferred)
                daemon_enter_uncertain_state(ctl, "saved named graphics controls were not transitioned");
            break;
        case LINUX_DAEMON_BOOT_RESTORE_LAST: {
            const LinuxAutoRestoreOutcome outcome = daemon_automatic_restore_write(ctl,
                LINUX_AUTO_RESTORE_TRIGGER_BOOT_RESTORE_LAST,
                &saved.targetGpu, &saved.desired, (GpuLocationRole)saved.targetLocationRole,
                &saved.targetUuid, &saved);
            if (!outcome.success) {
                // Deferred: not refused, only waiting for the GPU.
                if (saved.graphicsControlSurfaces && !ctl.stateUncertain && !ctl.bootRestoreDeferred)
                    daemon_enter_uncertain_state(ctl, "saved named graphics controls were not restored");
                dlog("daemon: startup reapply did not commit -> %s\n",
                     outcome.message[0] ? outcome.message : "unknown reason");
            }
            break;
        }
        case LINUX_DAEMON_BOOT_IDLE:
            if (load == LINUX_DAEMON_STATE_LOADED)
                dlog("daemon: committed intent present; startup replay disabled\n");
            break;
    }
}

// The boot settings that found no usable GPU at start, once one is there.  Same
// authorization and attempt count as at start; a run that finds the GPU gone
// again sets the flag again.  Caller holds g_lock.
static void daemon_boot_restore_resume_deferred(LinuxGpuController& ctl, const char* why) {
    if (!ctl.bootRestoreDeferred) return;
    ctl.bootRestoreDeferred = false;
    if (ctl.hasActiveDesired || ctl.stateUncertain) {
        dlog("daemon: deferred boot settings dropped, the state is already decided (owned=%d uncertain=%d)\n",
             ctl.hasActiveDesired ? 1 : 0, ctl.stateUncertain ? 1 : 0);
        return;
    }
    dlog("daemon: running the deferred boot settings (%s)\n", why ? why : "unspecified");
    const GpuAdapterInfo before = ctl.gpu.selectedGpu;
    daemon_apply_boot_policy(ctl, true);
    const GpuAdapterInfo& after = ctl.gpu.selectedGpu;
    if ((before.valid || after.valid) &&
        linux_gpu_generation_rebind(&ctl.gpuGenerations, before, after, &ctl.gpuGeneration))
        dlog("daemon: deferred boot settings changed the selected GPU; generation=%llu\n",
             (unsigned long long)ctl.gpuGeneration);
}
