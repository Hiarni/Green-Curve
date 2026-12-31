// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Pure intended-vs-actual GPU state comparison shared by the Linux TUI,
// machine-readable live output, and the regression harness.  Active desired
// settings describe Green Curve's last successful write; they are not proof
// that another controller has not subsequently replaced that hardware state.

#ifndef GREEN_CURVE_INTENT_READBACK_STATUS_H
#define GREEN_CURVE_INTENT_READBACK_STATUS_H

#include "gpu_core.h"
#include "control_readback_policy.h"
#include "fan_zero_rpm_policy.h"
#include "service_inert_request_domains.h"
#include "service_scoped_apply_policy.h"

#include <stdio.h>

#define INTENT_VF_READBACK_TOLERANCE_MHZ 30

struct IntentReadbackStatus {
    gc_u32 requestedDomains;
    gc_u32 checkedDomains;
    gc_u32 divergedDomains;
    gc_u32 unavailableDomains;
    // Owned by the intent yet satisfied without a control surface, by the same
    // rule Apply and every mutation gate use (service_inert_request_domains.h):
    // board-default power on a board with no power target, Auto fan on a GPU
    // with no controllable fan.  A saved profile always carries both keys, so
    // reporting them as unavailable left a notebook on "READBACK PARTIAL" after
    // every clean apply.  Never checked, never unavailable, never diverged.
    gc_u32 inertDomains;
    int maxVfDeltaMHz;
    // Diagnostics only: how many owned VF points exceeded the tolerance and
    // the first of them (-1 when none), plus the hard-pin anchor/tail points
    // left out of the comparison because the pin, not the raw table, owns them.
    int vfDivergedPoints;
    int firstVfDivergedCi;
    int hardPinTailPointsSkipped;
};

// A HARD pin owns the frequency at and above its anchor through the driver's
// locked clock range, not through a flat raw VF table. The tail it writes is
// offset-programmed, so the driver's temperature-dependent base curve moves
// the live MHz of those points by tens of MHz without anything having touched
// them, while the pin keeps capping the clock. Same rule as the apply-time
// verifier (gpu_backend_apply_verify.h / linux_curve_targets.h): such a point
// is never compared with the lock frequency.
static inline bool intent_point_is_hard_pin_tail(
    const DesiredSettings* desired, int index) {
    return desired && desired->hasLock &&
        desired->lockMode == LOCK_MODE_HARD &&
        desired->lockCi >= 0 && index >= desired->lockCi &&
        desired->lockMHz > 0;
}

static inline int intent_abs_int(int value) {
    return value < 0 ? -value : value;
}

static inline int intent_point_base_mhz(
    const ServiceSnapshot* snapshot, int index) {
    if (!snapshot || index < 0 || index >= VF_NUM_POINTS) return 0;
    long long base = (long long)snapshot->curve[index].freq_kHz -
                     (long long)snapshot->freqOffsets[index];
    return (int)((base >= 0 ? base + 500 : base - 500) / 1000);
}

static inline int intent_point_live_mhz(
    const ServiceSnapshot* snapshot, int index) {
    if (!snapshot || index < 0 || index >= VF_NUM_POINTS) return 0;
    return (int)((snapshot->curve[index].freq_kHz + 500u) / 1000u);
}

// Where a point's target comes from, for the comparison and for every output
// that names it.
enum IntentPointRule {
    INTENT_POINT_LIVE = 0,    // the intent asks nothing of this point
    INTENT_POINT_HARD_PIN,
    INTENT_POINT_FLATTEN,
    INTENT_POINT_CAPTURED,    // base plus the offset stored for this point
    INTENT_POINT_ABSOLUTE,    // a frequency, whatever the base does
    INTENT_POINT_PROJECTED,   // base plus the GPU offset, stored as MHz
    INTENT_POINT_GPU_OFFSET,
    INTENT_POINT_EXCLUDED,    // left out of the GPU offset
};

static inline const char* intent_point_rule_name(IntentPointRule rule) {
    switch (rule) {
        case INTENT_POINT_HARD_PIN:   return "hard-pin";
        case INTENT_POINT_FLATTEN:    return "flatten-tail";
        case INTENT_POINT_CAPTURED:   return "captured";
        case INTENT_POINT_ABSOLUTE:   return "absolute";
        case INTENT_POINT_PROJECTED:  return "projected";
        case INTENT_POINT_GPU_OFFSET: return "gpu-offset";
        case INTENT_POINT_EXCLUDED:   return "excluded";
        default:                      return "live";
    }
}

// What all points of one answer have in common; build it once per answer.
struct IntentPointContext {
    VfFloorTopology floor;
    bool offsetInVf;  // the GPU offset is written per point, not as one scalar
};

static inline bool intent_gpu_offset_in_scalar_readback(const ServiceResponse* response) {
    const ControlState& actual = response->controlState;
    return actual.valid && actual.hasGpuOffset && actual.gpuOffsetReadbackValid && actual.gpuOffsetMHz != 0 &&
        nvml_clock_offset_readback_matches(response->desired.gpuOffsetMHz, actual.gpuOffsetMHz,
                                           nvml_clock_offset_grid_step(NVML_CLOCK_GRAPHICS));
}

static inline IntentPointContext intent_point_context(const ServiceResponse* response) {
    IntentPointContext context = {};
    if (!response) return context;
    const DesiredSettings& desired = response->desired;
    context.floor = vf_floor_topology_compute(
        response->snapshot.curve, response->snapshot.freqOffsets, VF_NUM_POINTS);
    // The writer's own rule.  A later request that did not name the offset leaves
    // it in the scalar although a lock or point joined it; the readback says so.
    // Not with points left out: the scalar moves every point.
    context.offsetInVf = service_scoped_graphics_offset_in_vf(desired, false, true) &&
        ((desired.authoring.graphicsPrecise && desired.authoring.graphicsSurface == DESIRED_GRAPHICS_VF_COMPONENT) ||
         desired.gpuOffsetExcludeLowCount > 0 || !intent_gpu_offset_in_scalar_readback(response));
    return context;
}

// `ordinal` counts the populated points before this one.
static inline bool intent_gpu_offset_covers_point(const DesiredSettings* desired, int index, int ordinal) {
    if (!desired->hasGpuOffset) return false;
    return desired->authoring.identityExclusions ? !desired->authoring.graphicsExcluded[index]
                                                 : ordinal >= desired->gpuOffsetExcludeLowCount;
}

static inline IntentPointRule intent_point_target(const ServiceResponse* response, const IntentPointContext& context,
                                                  int index, int* targetMHz) {
    int unused = 0;
    int& target = targetMHz ? *targetMHz : unused;
    if (!response || index < 0 || index >= VF_NUM_POINTS || response->snapshot.curve[index].freq_kHz == 0) {
        target = 0;
        return INTENT_POINT_LIVE;
    }
    const DesiredSettings* desired = &response->desired;
    target = intent_point_live_mhz(&response->snapshot, index);
    if (!response->state.activeDesiredValid) return INTENT_POINT_LIVE;
    if (desired->hasLock && desired->lockCi >= 0 && index >= desired->lockCi && desired->lockMHz > 0) {
        target = (int)desired->lockMHz;
        return intent_point_is_hard_pin_tail(desired, index) ? INTENT_POINT_HARD_PIN : INTENT_POINT_FLATTEN;
    }
    const int base = intent_point_base_mhz(&response->snapshot, index);
    int ordinal = 0;
    for (int i = 0; i < index; ++i)
        if (response->snapshot.curve[i].freq_kHz != 0) ++ordinal;
    const bool covered = intent_gpu_offset_covers_point(desired, index, ordinal);
    if (desired->curvePointCaptured[index]) {
        target = base + (int)(desired->curvePointCapturedOffsetHz[index] / 1000000);
        return INTENT_POINT_CAPTURED;
    }
    if (desired->hasCurvePoint[index] && desired->curvePointMHz[index] > 0) {
        if (desired->curvePointFromGpuOffset[index]) {
            // The stored MHz belongs to the base of that day.  Only the offset
            // was written, and the base moves with temperature.
            target = base + (covered ? desired->gpuOffsetMHz : 0);
            return INTENT_POINT_PROJECTED;
        }
        target = (int)desired->curvePointMHz[index];
        return INTENT_POINT_ABSOLUTE;
    }
    if (!desired->hasGpuOffset) return INTENT_POINT_LIVE;
    if (!covered) return INTENT_POINT_EXCLUDED;
    // The driver takes no offset for the flat floor, so none was written there.
    if (context.offsetInVf && context.floor.valid &&
        vf_point_target_status(context.floor, response->snapshot.curve, index) != VF_POINT_TARGET_OK)
        return INTENT_POINT_LIVE;
    target = base + desired->gpuOffsetMHz;
    return INTENT_POINT_GPU_OFFSET;
}

// True only for a point the active intent owns in the VF table.  Unowned curve
// points are telemetry and must not be compared with themselves or treated as
// drift.  A hard pin's tail is not owned for comparison: the pin's tail write
// replaced the other targets there (intent_point_is_hard_pin_tail).
static inline bool intent_owned_point_target_mhz(const ServiceResponse* response, const IntentPointContext& context,
                                                 int index, int* targetMHz) {
    int target = 0;
    const IntentPointRule rule = intent_point_target(response, context, index, &target);
    const bool owned = rule == INTENT_POINT_FLATTEN || rule == INTENT_POINT_CAPTURED ||
        rule == INTENT_POINT_ABSOLUTE || rule == INTENT_POINT_PROJECTED ||
        (rule == INTENT_POINT_GPU_OFFSET && context.offsetInVf);
    if (owned && targetMHz) *targetMHz = target;
    return owned;
}

static inline bool intent_owned_point_target_mhz(const ServiceResponse* response, int index, int* targetMHz) {
    return intent_owned_point_target_mhz(response, intent_point_context(response), index, targetMHz);
}

// An exact ratio is compared as the limit it was written as.  The two percent
// values are rounded differently and would differ for good.
static inline bool intent_power_matches(const DesiredSettings* desired, const ServiceSnapshot* snapshot,
                                        const ControlState* actual) {
    if (!desired->powerLimitRatio || snapshot->powerLimitDefaultmW <= 0 || snapshot->powerLimitCurrentmW <= 0)
        return desired->powerLimitPct == actual->powerLimitPct;
    const TuningPowerRatioResolution wanted =
        tuning_power_ratio_resolve(desired_power_ratio(*desired), (long long)snapshot->powerLimitDefaultmW);
    return wanted.exact && wanted.resolvedMw == (long long)snapshot->powerLimitCurrentmW;
}

static inline IntentReadbackStatus compare_intent_to_readback(
    const ServiceResponse* response) {
    IntentReadbackStatus status = {};
    status.firstVfDivergedCi = -1;
    if (!response || !response->state.activeDesiredValid) return status;
    const DesiredSettings* desired = &response->desired;
    const ServiceSnapshot* snapshot = &response->snapshot;
    const ControlState* actual = &response->controlState;
    status.requestedDomains =
        service_desired_mutation_domains(desired) &
        ~((gc_u32)SERVICE_MUTATION_DOMAIN_RESET_BASELINE);
    // The domains above gate writes and know no surface.  Compare the offset
    // where it was written: in the VF table or in the driver's scalar.
    const IntentPointContext points = intent_point_context(response);
    if (desired->hasGpuOffset) {
        if (points.offsetInVf) {
            status.requestedDomains &= ~(gc_u32)SERVICE_MUTATION_DOMAIN_GPU_OFFSET;
            status.requestedDomains |= SERVICE_MUTATION_DOMAIN_VF_CURVE;
        } else {
            status.requestedDomains |= SERVICE_MUTATION_DOMAIN_GPU_OFFSET;
        }
    }

    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_GPU_OFFSET) {
        if (actual->valid && actual->hasGpuOffset &&
            actual->gpuOffsetReadbackValid) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_GPU_OFFSET;
            if (!nvml_clock_offset_readback_matches(
                    desired->gpuOffsetMHz, actual->gpuOffsetMHz,
                    nvml_clock_offset_grid_step(NVML_CLOCK_GRAPHICS))) {
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_GPU_OFFSET;
            }
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_GPU_OFFSET;
        }
    }

    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_MEM_OFFSET) {
        if (actual->valid && actual->hasMemOffset &&
            actual->memOffsetReadbackValid) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_MEM_OFFSET;
            if (!nvml_clock_offset_readback_matches(
                    desired->memOffsetMHz, actual->memOffsetMHz,
                    nvml_clock_offset_grid_step(NVML_CLOCK_MEM))) {
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_MEM_OFFSET;
            }
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_MEM_OFFSET;
        }
    }

    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_POWER) {
        // A readable power target is compared FIRST, even when the power
        // domain is not writable: a board that refuses our writes can still
        // report a limit another tool changed, and that is an override, not
        // an inert request.  Inert applies only when nothing can be read.
        if (actual->valid && actual->hasPowerLimit &&
            power_limit_surface_available(actual->powerLimitReadbackValid != 0,
                                          snapshot->powerLimitDefaultmW,
                                          snapshot->powerLimitCurrentmW)) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_POWER;
            if (!intent_power_matches(desired, snapshot, actual))
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_POWER;
        } else if (service_snapshot_power_request_is_inert(desired, snapshot)) {
            status.inertDomains |= SERVICE_MUTATION_DOMAIN_POWER;
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_POWER;
        }
    }

    gc_u32 vfRequested = status.requestedDomains &
        (SERVICE_MUTATION_DOMAIN_VF_CURVE | SERVICE_MUTATION_DOMAIN_LOCK);
    if (vfRequested) {
        if (snapshot->loaded && snapshot->health.vfSnapshotFresh) {
            bool ownedPointFound = false;
            bool diverged = false;
            for (int i = 0; i < VF_NUM_POINTS; ++i) {
                if (snapshot->curve[i].freq_kHz != 0 &&
                    intent_point_is_hard_pin_tail(desired, i)) {
                    ++status.hardPinTailPointsSkipped;
                    continue;
                }
                int target = 0;
                if (!intent_owned_point_target_mhz(response, points, i, &target))
                    continue;
                ownedPointFound = true;
                int delta = intent_abs_int(
                    intent_point_live_mhz(snapshot, i) - target);
                if (delta > status.maxVfDeltaMHz)
                    status.maxVfDeltaMHz = delta;
                if (delta > INTENT_VF_READBACK_TOLERANCE_MHZ) {
                    diverged = true;
                    if (status.vfDivergedPoints++ == 0)
                        status.firstVfDivergedCi = i;
                }
            }
            if (ownedPointFound) {
                status.checkedDomains |= vfRequested;
                if (diverged) status.divergedDomains |= vfRequested;
            } else {
                status.unavailableDomains |= vfRequested;
            }
        } else {
            status.unavailableDomains |= vfRequested;
        }
    }

    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_FAN) {
        // Only Auto is inert on a fanless GPU; Fixed/Curve there stays
        // unavailable, because nothing can hold it.  Inert needs fanCount == 0
        // (fan_control_known_absent()), and the readback branch below needs
        // fanCount > 0, so checking inert first can never hide a fan override.
        if (service_snapshot_fan_request_disposition(desired, snapshot) ==
                FAN_REQUEST_INERT_NO_FAN) {
            status.inertDomains |= SERVICE_MUTATION_DOMAIN_FAN;
        } else if (snapshot->fanSupported && snapshot->fanCount > 0 &&
            actual->fanPolicyReadbackValid) {
            bool diverged = false;
            bool targetUnreadable = false;
            for (unsigned int i = 0;
                 i < snapshot->fanCount && i < MAX_GPU_FANS; ++i) {
                bool expectAuto = desired->fanMode == FAN_MODE_AUTO ||
                                  desired->fanAuto;
                bool isAuto = snapshot->fanPolicy[i] ==
                    NVML_FAN_POLICY_TEMPERATURE_CONTINOUS_SW;
                bool policyExpectationKnown = true;
                bool policyMatches = expectAuto == isAuto;
                if (desired->fanMode == FAN_MODE_CURVE &&
                    desired->fanCurve.zeroRpmEnabled) {
                    if (!snapshot->gpuTemperatureValid) {
                        policyExpectationKnown = false;
                    } else {
                        int startC = fan_curve_first_enabled_temperature(
                            &desired->fanCurve);
                        int stopC = startC - fan_curve_zero_rpm_hysteresis(
                            &desired->fanCurve);
                        if (stopC < 0) stopC = 0;
                        // Both policies are valid inside the hysteresis band:
                        // auto stays auto until startC, while a running manual
                        // fan stays manual until stopC.
                        policyMatches = isAuto
                            ? snapshot->gpuTemperatureC < startC
                            : snapshot->gpuTemperatureC > stopC;
                    }
                }
                if (!policyExpectationKnown) {
                    targetUnreadable = true;
                    continue;
                }
                if (!policyMatches) {
                    // The policy itself was taken over.  Some drivers stop
                    // answering the target getter once a fan is back on the
                    // automatic curve, so demanding a duty readback here would
                    // downgrade a detected override into "unknown".
                    diverged = true;
                    continue;
                }
                if (desired->fanMode != FAN_MODE_FIXED || expectAuto) continue;
                if (!actual->fanTargetReadbackValid) {
                    targetUnreadable = true;
                    continue;
                }
                int expected = desired->fanPercent;
                if (snapshot->fanRangeKnown) {
                    if (expected < (int)snapshot->fanMinPct)
                        expected = (int)snapshot->fanMinPct;
                    if (expected > (int)snapshot->fanMaxPct)
                        expected = (int)snapshot->fanMaxPct;
                }
                if ((int)snapshot->fanTargetPercent[i] != expected)
                    diverged = true;
            }
            if (diverged) {
                status.checkedDomains |= SERVICE_MUTATION_DOMAIN_FAN;
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_FAN;
            } else if (targetUnreadable) {
                status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_FAN;
            } else {
                status.checkedDomains |= SERVICE_MUTATION_DOMAIN_FAN;
            }
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_FAN;
        }
    }
    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_XBAR) {
        bool freqReadable = !desired->hasXbarOffsetKhz ||
            (actual->valid && actual->hasXbarOffset &&
             actual->xbarOffsetReadbackValid);
        bool voltageReadable = !desired->hasXbarMsvddOffsetUv ||
            (actual->valid && actual->hasXbarMsvddOffset &&
             actual->xbarMsvddOffsetReadbackValid);
        if (freqReadable && voltageReadable) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_XBAR;
            if ((desired->hasXbarOffsetKhz &&
                 desired->xbarOffsetKhz != actual->xbarOffsetKhz) ||
                (desired->hasXbarMsvddOffsetUv &&
                 desired->xbarMsvddOffsetUv !=
                    actual->xbarMsvddOffsetUv)) {
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_XBAR;
            }
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_XBAR;
        }
    }
    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_SYS_CLK) {
        if (actual->valid && actual->hasSysClkOffset &&
            actual->sysClkOffsetReadbackValid) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_SYS_CLK;
            if (desired->sysClkOffsetKhz != actual->sysClkOffsetKhz)
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_SYS_CLK;
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_SYS_CLK;
        }
    }
    if (status.requestedDomains & SERVICE_MUTATION_DOMAIN_VIDEO_CLK) {
        if (actual->valid && actual->hasVideoClkOffset &&
            actual->videoClkOffsetReadbackValid) {
            status.checkedDomains |= SERVICE_MUTATION_DOMAIN_VIDEO_CLK;
            if (desired->videoClkOffsetKhz != actual->videoClkOffsetKhz)
                status.divergedDomains |= SERVICE_MUTATION_DOMAIN_VIDEO_CLK;
        } else {
            status.unavailableDomains |= SERVICE_MUTATION_DOMAIN_VIDEO_CLK;
        }
    }
    return status;
}

static inline bool intent_readback_matches(
    const IntentReadbackStatus* status) {
    return status && status->requestedDomains != 0 &&
           status->divergedDomains == 0 &&
           status->unavailableDomains == 0;
}

// Comma-separated domain names for a mask ("power-limit,fan"), using the
// self-test's names so a status line, a log line and a probe report agree.
// Truncates to `size` and returns the number of names written.
static inline int intent_readback_domain_list(gc_u32 mask, char* out,
                                              size_t size) {
    if (!out || size == 0) return 0;
    out[0] = 0;
    int written = 0;
    size_t used = 0;
    for (int bit = 0; bit < 32 && used + 1 < size; ++bit) {
        if ((mask & (1u << bit)) == 0) continue;
        int n = snprintf(out + used, size - used, "%s%s",
                         written ? "," : "", gpu_capability_domain_name(bit));
        if (n < 0) break;
        if ((size_t)n >= size - used) {
            out[size - 1] = 0;
            ++written;
            break;
        }
        used += (size_t)n;
        ++written;
    }
    return written;
}

#endif  // GREEN_CURVE_INTENT_READBACK_STATUS_H
