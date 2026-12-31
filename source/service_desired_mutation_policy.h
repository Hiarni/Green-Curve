// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
// Included by service_protocol.h after mutation-domain declarations.

#ifndef GREEN_CURVE_SERVICE_DESIRED_MUTATION_POLICY_H
#define GREEN_CURVE_SERVICE_DESIRED_MUTATION_POLICY_H

static inline int service_desired_curve_point_count(
    const DesiredSettings* desired) {
    if (!desired) return 0;
    int count = 0;
    for (int i = 0; i < VF_NUM_POINTS; ++i)
        if (desired_curve_point_present(desired, i)) ++count;
    return count;
}

// Build an editor-facing projection without inventing mutations in unavailable
// domains. This is not a server filter: the server still rejects every mixed
// request atomically. It lets a degraded client start a genuinely NVML-only
// draft while retaining the full active intent inside the daemon.
static inline void service_project_desired_to_available_domains(
    DesiredSettings* desired, gc_u32 availableDomains) {
    if (!desired) return;
    bool hasCurvePoint = service_desired_has_curve_point(desired);
    bool gpuOffsetUsesCurve = desired->hasGpuOffset &&
        (desired->gpuOffsetExcludeLowCount > 0 || desired->hasLock ||
         hasCurvePoint);
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_RESET_BASELINE) == 0)
        desired->resetOcBeforeApply = false;
    if (gpuOffsetUsesCurve &&
        (availableDomains & SERVICE_MUTATION_DOMAIN_VF_CURVE) == 0) {
        desired->hasGpuOffset = false;
        desired->gpuOffsetExcludeLowCount = 0;
    } else if (!gpuOffsetUsesCurve &&
        (availableDomains & SERVICE_MUTATION_DOMAIN_GPU_OFFSET) == 0) {
        desired->hasGpuOffset = false;
    }
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_MEM_OFFSET) == 0)
        desired->hasMemOffset = false;
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_POWER) == 0)
        desired->hasPowerLimit = false;
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_VF_CURVE) == 0) {
        for (int i = 0; i < VF_NUM_POINTS; ++i) {
            desired->hasCurvePoint[i] = false;
            desired->curvePointMHz[i] = 0;
            desired->curvePointFromGpuOffset[i] = 0;
            desired->curvePointCaptured[i] = 0;
            desired->curvePointCapturedOffsetHz[i] = 0;
        }
        // Every current lock mode composes a VF anchor/tail write.
        desired->hasLock = false;
        desired->lockCi = -1;
        desired->lockMHz = 0;
        desired->lockMode = LOCK_MODE_NONE;
        desired->lockTracksAnchor = false;
    } else if ((availableDomains & SERVICE_MUTATION_DOMAIN_LOCK) == 0) {
        desired->hasLock = false;
        desired->lockCi = -1;
        desired->lockMHz = 0;
        desired->lockMode = LOCK_MODE_NONE;
        desired->lockTracksAnchor = false;
    }
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_FAN) == 0)
        desired->hasFan = false;
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_XBAR) == 0) {
        desired->hasXbarOffsetKhz = false;
        desired->xbarOffsetKhz = 0;
        desired->hasXbarMsvddOffsetUv = false;
        desired->xbarMsvddOffsetUv = 0;
    }
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_SYS_CLK) == 0) {
        desired->hasSysClkOffsetKhz = false;
        desired->sysClkOffsetKhz = 0;
    }
    if ((availableDomains & SERVICE_MUTATION_DOMAIN_VIDEO_CLK) == 0) {
        desired->hasVideoClkOffsetKhz = false;
        desired->videoClkOffsetKhz = 0;
    }
    desired_scalar_intent_canonicalize(desired);
    desired_authoring_canonicalize(desired);
}

// Successful sparse Apply operations update only the requested domains of the
// daemon's durable intent. Otherwise a safe degraded power-only Apply would
// accidentally discard an existing fan/VF intent even though it never touched
// that hardware domain.
// A profile that omits XBAR, MSVDD, SYS or video releases the previous one's
// offset. The reset baseline only writes controls the request names, so name
// the released ones with 0. Memory, power and fan stay as they are for requests
// of this form. Returns the domains added; a released control that cannot be
// written now lands in *unavailableOut.
static inline gc_u32 service_release_dropped_tuning_offsets(const DesiredSettings* previous,
    const DesiredSettings& owned, gc_u32 availableDomains, DesiredSettings* request,
    gc_u32* unavailableOut = nullptr) {
    if (unavailableOut) *unavailableOut = 0;
    if (!previous || !request || !request->resetOcBeforeApply) return 0;
    const bool xbar = previous->hasXbarOffsetKhz && !owned.hasXbarOffsetKhz;
    const bool msvdd = previous->hasXbarMsvddOffsetUv && !owned.hasXbarMsvddOffsetUv;
    const bool sys = previous->hasSysClkOffsetKhz && !owned.hasSysClkOffsetKhz;
    const bool video = previous->hasVideoClkOffsetKhz && !owned.hasVideoClkOffsetKhz;
    const gc_u32 dropped = (xbar || msvdd ? SERVICE_MUTATION_DOMAIN_XBAR : 0u) |
        (sys ? SERVICE_MUTATION_DOMAIN_SYS_CLK : 0u) | (video ? SERVICE_MUTATION_DOMAIN_VIDEO_CLK : 0u);
    const gc_u32 released = dropped & availableDomains;
    if (unavailableOut) *unavailableOut = dropped & ~availableDomains;
    if (released & SERVICE_MUTATION_DOMAIN_XBAR) {
        if (xbar) { request->hasXbarOffsetKhz = true; request->xbarOffsetKhz = 0; }
        if (msvdd) { request->hasXbarMsvddOffsetUv = true; request->xbarMsvddOffsetUv = 0; }
    }
    if (released & SERVICE_MUTATION_DOMAIN_SYS_CLK) { request->hasSysClkOffsetKhz = true; request->sysClkOffsetKhz = 0; }
    if (released & SERVICE_MUTATION_DOMAIN_VIDEO_CLK) { request->hasVideoClkOffsetKhz = true; request->videoClkOffsetKhz = 0; }
    return released;
}

static inline DesiredSettings service_merge_desired_after_mutation(
    const DesiredSettings* previous, const DesiredSettings* requested) {
    DesiredSettings merged = {};
    if (previous) merged = *previous;
    if (!requested) return merged;
    gc_u32 domains = service_desired_mutation_domains(requested);
    if (domains & SERVICE_MUTATION_DOMAIN_RESET_BASELINE) {
        merged.hasGpuOffset = false;
        merged.gpuOffsetMHz = 0;
        merged.gpuOffsetExcludeLowCount = 0;
        merged.authoring = {};
        // Baseline preparation leaves memory untouched, including ownership.
        for (int i = 0; i < VF_NUM_POINTS; ++i) {
            merged.hasCurvePoint[i] = false;
            merged.curvePointMHz[i] = 0;
            merged.curvePointFromGpuOffset[i] = 0;
            merged.curvePointCaptured[i] = 0;
            merged.curvePointCapturedOffsetHz[i] = 0;
        }
        merged.hasLock = false;
        merged.lockCi = -1;
        merged.lockMHz = 0;
        merged.lockMode = LOCK_MODE_NONE;
        merged.lockTracksAnchor = false;
        merged.hasXbarOffsetKhz = false;
        merged.xbarOffsetKhz = 0;
        merged.hasXbarMsvddOffsetUv = false;
        merged.xbarMsvddOffsetUv = 0;
        merged.hasSysClkOffsetKhz = false;
        merged.sysClkOffsetKhz = 0;
        merged.hasVideoClkOffsetKhz = false;
        merged.videoClkOffsetKhz = 0;
    }
    if (requested->hasGpuOffset) {
        merged.hasGpuOffset = true;
        merged.gpuOffsetMHz = requested->gpuOffsetMHz;
        merged.gpuOffsetExcludeLowCount =
            requested->gpuOffsetExcludeLowCount;
        desired_graphics_precision_copy(&merged, *requested);
    }
    if (domains & SERVICE_MUTATION_DOMAIN_MEM_OFFSET) {
        merged.hasMemOffset = requested->hasMemOffset;
        merged.memOffsetMHz = requested->memOffsetMHz;
        desired_memory_intent_copy(&merged, requested);
    }
    if (domains & SERVICE_MUTATION_DOMAIN_POWER) {
        merged.hasPowerLimit = requested->hasPowerLimit;
        merged.powerLimitPct = requested->powerLimitPct;
        desired_power_intent_copy(&merged, requested);
    }
    if (domains & SERVICE_MUTATION_DOMAIN_VF_CURVE) {
        for (int i = 0; i < VF_NUM_POINTS; ++i) {
            merged.hasCurvePoint[i] = requested->hasCurvePoint[i];
            merged.curvePointMHz[i] = requested->curvePointMHz[i];
            // Durable intent must preserve how the point is to be applied;
            // losing the flag here turns every projected profile point back
            // into a typed absolute on the next replay.
            merged.curvePointFromGpuOffset[i] = requested->curvePointFromGpuOffset[i];
            merged.curvePointCaptured[i] = requested->curvePointCaptured[i];
            merged.curvePointCapturedOffsetHz[i] = requested->curvePointCapturedOffsetHz[i];
            merged.authoring.pointFrequencyPrecise[i] = requested->authoring.pointFrequencyPrecise[i];
            merged.authoring.pointFrequencyHz[i] = requested->authoring.pointFrequencyHz[i];
        }
    }
    if (domains & SERVICE_MUTATION_DOMAIN_LOCK) {
        merged.hasLock = requested->hasLock;
        merged.lockCi = requested->lockCi;
        merged.lockMHz = requested->lockMHz;
        merged.lockMode = requested->lockMode;
        merged.lockTracksAnchor = requested->lockTracksAnchor;
        desired_lock_precision_copy(&merged, *requested);
    }
    if (domains & SERVICE_MUTATION_DOMAIN_FAN) {
        merged.hasFan = requested->hasFan;
        merged.fanAuto = requested->fanAuto;
        merged.fanMode = requested->fanMode;
        merged.fanPercent = requested->fanPercent;
        merged.fanCurve = requested->fanCurve;
    }
    if (domains & SERVICE_MUTATION_DOMAIN_XBAR) {
        merged.hasXbarOffsetKhz = requested->hasXbarOffsetKhz;
        merged.xbarOffsetKhz = requested->xbarOffsetKhz;
        merged.hasXbarMsvddOffsetUv = requested->hasXbarMsvddOffsetUv;
        merged.xbarMsvddOffsetUv = requested->xbarMsvddOffsetUv;
    }
    if (domains & SERVICE_MUTATION_DOMAIN_SYS_CLK) {
        merged.hasSysClkOffsetKhz = requested->hasSysClkOffsetKhz;
        merged.sysClkOffsetKhz = requested->sysClkOffsetKhz;
    }
    if (domains & SERVICE_MUTATION_DOMAIN_VIDEO_CLK) {
        merged.hasVideoClkOffsetKhz = requested->hasVideoClkOffsetKhz;
        merged.videoClkOffsetKhz = requested->videoClkOffsetKhz;
    }
    // This is a one-shot transaction instruction, never durable intent.
    merged.resetOcBeforeApply = false;
    if (requested->authoring.topologyBound) desired_topology_copy(&merged, *requested);
    return merged;
}

#endif // GREEN_CURVE_SERVICE_DESIRED_MUTATION_POLICY_H
