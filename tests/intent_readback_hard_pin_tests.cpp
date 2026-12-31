// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Configured-intent versus hardware readback under a HARD clock pin,
// assertion codes 14500-14509.
//
// A HARD pin owns the anchor and every point above it through the driver's
// locked clock range. The tail it programs is offset-based, so the driver's
// temperature-dependent base curve moves those points' live MHz by tens of MHz
// (observed on Blackwell: +35 MHz at the anchor and +103 MHz at the top point
// after cooling from 69 C to 35 C) while the pin keeps capping the clock.
// compare_intent_to_readback() used to hold each such point to the pin
// frequency and reported "HW OVERRIDDEN" for an untouched profile.

#include "gpu_core.h"
#include "service_protocol.h"
#include "intent_readback_status.h"

#include <string.h>

namespace {

constexpr int kAnchor = 76;
constexpr int kFirst = 68;   // two excluded low points, then offset points
constexpr int kLast = 80;
constexpr unsigned int kPinMHz = 2957;
constexpr int kOffsetMHz = 475;

// Stock base MHz per point, as read cold (35 C) on the reporting machine.
constexpr int kBaseMHz[kLast - kFirst + 1] = {
    2205, 2407, 2322, 2352, 2382, 2397, 2427, 2442,  // 68..75
    2480, 2502, 2517, 2548, 2570,                     // 76..80
};
// The offsets the daemon programmed for the pin's anchor and tail while the
// GPU was hot (69 C); unchanged since, as the exact offset readback shows.
constexpr int kTailOffsetMHz[kLast - kAnchor + 1] = {512, 490, 475, 452, 437};

ServiceResponse slot_like_response(LockMode mode) {
    ServiceResponse r = {};
    r.magic = SERVICE_PROTOCOL_MAGIC;
    r.version = SERVICE_PROTOCOL_VERSION;
    r.status = SERVICE_STATUS_OK;
    r.state.gpuPhase = SERVICE_GPU_PHASE_READY;
    r.state.activeDesiredValid = 1;
    r.snapshot.initialized = 1;
    r.snapshot.loaded = 1;
    r.snapshot.health.vfSnapshotFresh = 1;
    r.snapshot.gpuTemperatureValid = 1;
    r.snapshot.gpuTemperatureC = 35;
    for (int i = kFirst; i <= kLast; ++i) {
        const int base = kBaseMHz[i - kFirst];
        int offset = 0;
        if (i >= kAnchor) offset = kTailOffsetMHz[i - kAnchor];
        else if (i >= kFirst + 2) offset = kOffsetMHz;
        r.snapshot.curve[i].volt_uV = 850000u + (unsigned int)(i - kFirst) * 5000u;
        r.snapshot.curve[i].freq_kHz = (unsigned int)(base + offset) * 1000u;
        r.snapshot.freqOffsets[i] = offset * 1000;
    }
    r.snapshot.numPopulated = kLast - kFirst + 1;
    DesiredSettings& d = r.desired;
    d.hasGpuOffset = 1;
    d.gpuOffsetMHz = kOffsetMHz;
    d.gpuOffsetExcludeLowCount = 2;
    d.hasLock = 1;
    d.lockMode = mode;
    d.lockCi = kAnchor;
    d.lockMHz = kPinMHz;
    return r;
}

constexpr gc_u32 kVfLock =
    SERVICE_MUTATION_DOMAIN_VF_CURVE | SERVICE_MUTATION_DOMAIN_LOCK;

}  // namespace

// Four points of a VF table with a flat, unwritable floor below them.
static ServiceResponse offset_response(gc_u32 surface, int offsetMHz) {
    ServiceResponse r = {};
    r.state.activeDesiredValid = 1;
    r.snapshot.loaded = r.snapshot.initialized = 1;
    r.snapshot.health.vfSnapshotFresh = 1;
    for (int i = 0; i < 40; ++i) {
        const int base = i < 10 ? 210 : 210 + (i - 9) * 60;
        const bool raised = surface == DESIRED_GRAPHICS_VF_COMPONENT && i >= 10;
        r.snapshot.curve[i].volt_uV = 450000u + (unsigned int)i * 6250u;
        r.snapshot.curve[i].freq_kHz = (unsigned int)(base + (raised ? offsetMHz : 0)) * 1000u;
        r.snapshot.freqOffsets[i] = raised ? offsetMHz * 1000 : 0;
    }
    r.controlState.valid = r.controlState.hasGpuOffset = r.controlState.gpuOffsetReadbackValid = 1;
    r.controlState.gpuOffsetMHz = surface == DESIRED_GRAPHICS_VF_COMPONENT ? 0 : offsetMHz;
    DesiredSettings& d = r.desired;
    d.hasGpuOffset = 1;
    d.gpuOffsetMHz = offsetMHz;
    d.authoring.graphicsPrecise = 1;
    d.authoring.graphicsOffsetHz = (long long)offsetMHz * 1000000LL;
    d.authoring.graphicsSurface = surface;
    return r;
}

static void set_offset(ServiceResponse* r, int ci, int offsetMHz) {
    r->snapshot.curve[ci].freq_kHz += (unsigned int)(offsetMHz * 1000 - r->snapshot.freqOffsets[ci]);
    r->snapshot.freqOffsets[ci] = offsetMHz * 1000;
}

// 15347-15350: the comparison follows the way the offset was written.
static int offset_surface_tests() {
    constexpr gc_u32 kGpu = SERVICE_MUTATION_DOMAIN_GPU_OFFSET, kVf = SERVICE_MUTATION_DOMAIN_VF_CURVE;
    {
        // 15347: points left out one by one and the flat floor hold no offset.
        ServiceResponse r = offset_response(DESIRED_GRAPHICS_VF_COMPONENT, 75);
        r.desired.authoring.identityExclusions = 1;
        r.desired.authoring.graphicsExcluded[17] = 1;
        set_offset(&r, 17, 0);
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.divergedDomains || s.unavailableDomains || !(s.checkedDomains & kVf) || (s.requestedDomains & kGpu))
            return 15347;
        r.desired.hasCurvePoint[20] = 1;
        r.desired.curvePointMHz[20] = r.snapshot.curve[20].freq_kHz / 1000;
        if (compare_intent_to_readback(&r).divergedDomains) return 15347;
        int target = 0;
        const IntentPointContext points = intent_point_context(&r);
        if (intent_point_target(&r, points, 17, &target) != INTENT_POINT_EXCLUDED ||
            intent_point_target(&r, points, 3, &target) != INTENT_POINT_LIVE ||
            intent_point_target(&r, points, 18, &target) != INTENT_POINT_GPU_OFFSET ||
            target != (int)r.snapshot.curve[18].freq_kHz / 1000) return 15347;
        set_offset(&r, 18, 0);  // another tool took it away
        if (compare_intent_to_readback(&r).divergedDomains != kVf) return 15347;
    }
    {
        // 15348: an offset in the driver's scalar is looked for there.
        ServiceResponse r = offset_response(DESIRED_GRAPHICS_P0, 75);
        r.desired.hasCurvePoint[20] = 1;
        r.desired.curvePointMHz[20] = r.snapshot.curve[20].freq_kHz / 1000;
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.divergedDomains || (s.checkedDomains & (kGpu | kVf)) != (kGpu | kVf)) return 15348;
        r.controlState.gpuOffsetMHz = 0;
        if (compare_intent_to_readback(&r).divergedDomains != kGpu) return 15348;
        // The same without a named surface: a lock joined an offset that stayed.
        r.controlState.gpuOffsetMHz = 75;
        r.desired.authoring = {};
        if (compare_intent_to_readback(&r).divergedDomains) return 15348;
        // With points left out it can only be in the table, whatever the scalar says.
        r.desired.gpuOffsetExcludeLowCount = 12;
        if (compare_intent_to_readback(&r).divergedDomains != kVf) return 15348;
    }
    {
        // 15349: a point stored as base plus offset follows the base; a captured one too.
        ServiceResponse r = offset_response(DESIRED_GRAPHICS_VF_COMPONENT, 100);
        r.desired.hasCurvePoint[21] = 1;
        r.desired.curvePointFromGpuOffset[21] = 1;
        r.desired.curvePointMHz[21] = r.snapshot.curve[21].freq_kHz / 1000;
        r.desired.curvePointCaptured[25] = 1;
        r.desired.curvePointCapturedOffsetHz[25] = 40000000;
        set_offset(&r, 25, 40);
        for (int i = 10; i < 40; ++i) r.snapshot.curve[i].freq_kHz += 45000;  // cooled down
        if (compare_intent_to_readback(&r).divergedDomains) return 15349;
        int target = 0;
        const IntentPointContext points = intent_point_context(&r);
        if (intent_point_target(&r, points, 21, &target) != INTENT_POINT_PROJECTED ||
            target != (int)r.snapshot.curve[21].freq_kHz / 1000 ||
            intent_point_target(&r, points, 25, &target) != INTENT_POINT_CAPTURED ||
            target != (int)r.snapshot.curve[25].freq_kHz / 1000) return 15349;
        set_offset(&r, 21, 0);
        if (compare_intent_to_readback(&r).divergedDomains != kVf) return 15349;
    }
    {
        // 15350: an exact power ratio is compared in mW.
        ServiceResponse r = {};
        r.state.activeDesiredValid = 1;
        r.desired.hasPowerLimit = r.desired.powerLimitRatio = 1;
        r.desired.powerLimitPct = 90;
        r.desired.powerRatioNumerator = 227; r.desired.powerRatioDenominator = 250;
        r.snapshot.powerLimitDefaultmW = 250000;
        r.snapshot.powerLimitCurrentmW = 227000;
        r.controlState.valid = r.controlState.hasPowerLimit = r.controlState.powerLimitReadbackValid = 1;
        r.controlState.powerLimitPct = 91;
        if (compare_intent_to_readback(&r).divergedDomains) return 15350;
        r.snapshot.powerLimitCurrentmW = 225000;
        r.controlState.powerLimitPct = 90;
        if (compare_intent_to_readback(&r).divergedDomains != SERVICE_MUTATION_DOMAIN_POWER) return 15350;
    }
    return 0;
}

int run_intent_readback_hard_pin_tests() {
    if (int failure = offset_surface_tests()) return failure;
    // Cooled GPU, untouched hard-pin profile: the tail sits 35..50 MHz above
    // the pin here (103 MHz at the real top point), yet nothing diverged. The
    // offset-owned prefix is still compared exactly.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_HARD);
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.divergedDomains != 0 || s.unavailableDomains != 0 ||
            (s.checkedDomains & kVfLock) != kVfLock ||
            !intent_readback_matches(&s)) return 14500;
        if (s.maxVfDeltaMHz != 0 || s.vfDivergedPoints != 0 ||
            s.firstVfDivergedCi != -1 ||
            s.hardPinTailPointsSkipped != kLast - kAnchor + 1) return 14501;
        for (int i = kAnchor; i <= kLast; ++i) {
            int target = -1;
            if (intent_owned_point_target_mhz(&r, i, &target) || target != -1)
                return 14502;
        }
        int target = 0;
        if (!intent_owned_point_target_mhz(&r, kAnchor - 1, &target) ||
            target != kBaseMHz[kAnchor - 1 - kFirst] + kOffsetMHz) return 14503;
    }

    // The same live table under a FLATTEN lock keeps today's contract: the
    // flat tail is the frequency intent, so a drift past tolerance is shown.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_FLATTEN);
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if ((s.divergedDomains & kVfLock) != kVfLock ||
            s.hardPinTailPointsSkipped != 0 || s.firstVfDivergedCi != kAnchor ||
            s.maxVfDeltaMHz != kBaseMHz[kLast - kFirst] +
                kTailOffsetMHz[kLast - kAnchor] - (int)kPinMHz) return 14504;
    }

    // Another tool zeroing one offset-owned point below the anchor is still
    // reported, and the diagnostics name that point.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_HARD);
        const int ci = 72;
        r.snapshot.freqOffsets[ci] = 0;
        r.snapshot.curve[ci].freq_kHz = (unsigned int)kBaseMHz[ci - kFirst] * 1000u;
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if ((s.divergedDomains & kVfLock) != kVfLock ||
            s.vfDivergedPoints != 1 || s.firstVfDivergedCi != ci ||
            s.maxVfDeltaMHz != kOffsetMHz || intent_readback_matches(&s))
            return 14505;
    }

    // A tail point that also carries captured or explicit intent does not fall
    // through to those rules: the pin's tail write replaced them.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_HARD);
        r.desired.curvePointCaptured[78] = 1;
        r.desired.curvePointCapturedOffsetHz[78] = (long long)kOffsetMHz * 1000000LL;
        r.desired.hasCurvePoint[79] = 1;
        r.desired.curvePointMHz[79] = 2000;
        int target = -1;
        if (intent_owned_point_target_mhz(&r, 78, &target) ||
            intent_owned_point_target_mhz(&r, 79, &target)) return 14506;
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.divergedDomains != 0 || !intent_readback_matches(&s)) return 14507;
    }

    // A pin with nothing else owned on the curve has no comparable VF point.
    // NVML has no locked-clock getter, so that is partial readback, never a
    // fabricated match and never an override.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_HARD);
        r.desired.hasGpuOffset = 0;
        r.desired.gpuOffsetExcludeLowCount = 0;
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.divergedDomains != 0 || (s.unavailableDomains & kVfLock) != kVfLock ||
            intent_readback_matches(&s)) return 14508;
    }

    // No active intent: nothing is compared and the diagnostics stay neutral.
    {
        ServiceResponse r = slot_like_response(LOCK_MODE_HARD);
        r.state.activeDesiredValid = 0;
        IntentReadbackStatus s = compare_intent_to_readback(&r);
        if (s.requestedDomains || s.hardPinTailPointsSkipped ||
            s.vfDivergedPoints || s.firstVfDivergedCi != -1) return 14509;
    }
    return 0;
}
