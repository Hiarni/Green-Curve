// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_GPU_BACKEND_APPLY_FAILURE_H
#define GREEN_CURVE_GPU_BACKEND_APPLY_FAILURE_H

#include "apply_recovery_text.h"
#include "desired_graphics_surface.h"
#include "graphics_scalar_recovery.h"

// An unverified memory or power write is repaired only by a request that owns
// that domain (or Reset). Any other Apply would succeed while the GPU keeps a
// value nobody proved, which recovery already told the user to Reset first.
static bool apply_write_uncertainty_precheck(const DesiredSettings* desired,
    char* result, size_t resultSize) {
    if (!desired) return true;
    if (g_app.gpuOffsetUncertainSurface && desired_named_graphics_surface(*desired) != g_app.gpuOffsetUncertainSurface) {
        set_message(result, resultSize, "A previous graphics-offset write is still unverified. Run Reset or repair the same graphics control.");
        debug_log("graphics-offset: unrelated Apply refused; uncertain surface=%u\n", (unsigned)g_app.gpuOffsetUncertainSurface);
        return false;
    }
    const gc_u32 unownedGraphics = g_app.gpuOffsetRecoverySurfaces &
        ~graphics_scalar_recovery_bit(g_app.gpuOffsetOwnedSurface);
    const gc_u32 repairedGraphics = graphics_scalar_recovery_bit(desired_named_graphics_surface(*desired));
    if (!graphics_scalar_recovery_mask_valid(g_app.gpuOffsetRecoverySurfaces) ||
        (unownedGraphics & ~repairedGraphics)) {
        set_message(result, resultSize, "Graphics clock controls still need recovery. Run Reset before applying unrelated settings.");
        debug_log("graphics recovery: unrelated Apply refused; unresolved=0x%X repair=0x%X\n",
            (unsigned)unownedGraphics, (unsigned)repairedGraphics);
        return false;
    }
    const bool power = g_app.powerLimitWriteUncertain && !desired->hasPowerLimit;
    const bool memory = g_app.memOffsetWriteUncertain && !desired->hasMemOffset;
    if (!power && !memory) return true;
    set_message(result, resultSize, "%s",
        power && memory
            ? "Previous memory-offset and power-limit writes are still unverified."
              " Run Reset before applying settings that do not repair them."
            : memory
                ? "A previous memory-offset write is still unverified. Run Reset"
                  " before applying settings that do not repair the memory offset."
                : "A previous power-limit write is still unverified. Run Reset before"
                  " applying settings that do not repair the power limit.");
    set_last_apply_phase(power && memory
        ? "apply: refused (unverified memory offset and power limit)"
        : memory ? "apply: refused (unverified memory offset)"
                 : "apply: refused (unverified power limit)");
    debug_log("apply: refused before writes; unverified memory=%d power=%d"
              " (request owns memory=%d power=%d)\n",
        g_app.memOffsetWriteUncertain ? 1 : 0,
        g_app.powerLimitWriteUncertain ? 1 : 0,
        desired->hasMemOffset ? 1 : 0, desired->hasPowerLimit ? 1 : 0);
    return false;
}

// The memory half of the Apply plan: cached equality skips the setter only on
// fresh evidence of this GPU (mem_offset_write_required()). A template so
// fixtures whose app stand-in has no memory state never instantiate it.
template <class AppState>
static bool apply_plan_mem_offset_write(const AppState& app, int targetMemkHz) {
    const bool write = mem_offset_write_required(app.memOffsetWriteUncertain,
        app.readback.memOffset, app.memClockOffsetkHz, targetMemkHz);
    debug_log("apply mem offset plan: target=%d kHz cached=%d kHz readback=%d"
              " uncertain=%d write=%d\n", targetMemkHz, app.memClockOffsetkHz,
        app.readback.memOffset ? 1 : 0, app.memOffsetWriteUncertain ? 1 : 0,
        write ? 1 : 0);
    return write;
}

// All prerequisite failures leave normal finalization immediately. Recovery
// owns the only permitted release; scope destruction cannot release again.
// The recovery verdict and the fan warning must survive a long driver detail:
// shorten the reason, never the end of the message.  512 is the size of
// ServiceResponse::message, which carries it to the clients.
static void apply_write_recovery_message(char* failure, const char* recoveryText,
    const char* fanText, char* result, size_t resultSize) {
    const size_t limit = resultSize < 512 ? resultSize : 512;
    const size_t reserved = strlen(recoveryText) + strlen(fanText) + 4;  // ". " "." NUL
    size_t length = strlen(failure);
    if (reserved + 3 < limit && length > limit - reserved) {
        length = limit - reserved - 3;
        while (length > 0 && ((unsigned char)failure[length] & 0xC0) == 0x80) --length;
        memcpy(failure + length, "...", 4);
        length += 3;
    }
    // Planner refusals are whole sentences; older details are fragments.
    const char* joint = length > 0 && failure[length - 1] == '.' ? " " : ". ";
    set_message(result, resultSize, "%s%s%s.%s", failure, joint, recoveryText, fanText);
}

// Resets the XBAR, MSVDD, SYS and VIDEO offsets Green Curve wrote and names the
// ones that stayed (gpu_backend_apply_advanced.h).
static void apply_recover_owned_advanced_clocks(char* leftText, size_t leftTextSize);

// The user has to know why the clocks stay limited after a successful Apply.
static void apply_note_clock_cap_kept(char* summary, size_t summarySize) {
    const size_t used = strlen(summary);
    if (used < summarySize) set_message(summary + used, summarySize - used,
        " The clock limit left by an earlier failed Apply is still active; run Reset to remove it.");
    debug_log("apply: keeping the retained clock cap; this request does not prove the VF curve\n");
}

static bool apply_recover_clock_failure(ApplyClockCeilingGuard& ceiling,
    const char* reason, char* result, size_t resultSize) {
    char failure[512] = {};
    StringCchCopyA(failure, ARRAY_COUNT(failure), reason);
    // Planner refusals are whole sentences; older details are fragments.
    const size_t failureLen = strlen(failure);
    const char* joint = failureLen > 0 && failure[failureLen - 1] == '.' ? " " : ". ";
    // Finalization may have released/raised the cap, even if its setter failed
    // after partial side effects. Re-establish protection before recovery.
    if (ceiling.plan.required) {
        ceiling.armed = false;
        ceiling.arm();
        if (ceiling.must_refuse_transition()) {
            set_message(result, resultSize, "%s%sRecovery stopped: clock protection could not be established.",
                failure, joint);
            return false;
        }
    }
    ceiling.retain("clock prerequisite failed; recovering under protection");
    char tail[320] = {};
    apply_recover_owned_advanced_clocks(tail, sizeof(tail));
    const bool advancedLeft = tail[0] != 0;
    ApplyRecoveryResult recovery = rollback_to_safe_defaults();
    if (recovery.restrictionReleased) ceiling.adopt("verified recovery released cap");
    invalidate_scalar_readbacks(&g_app.readback);
    char refreshDetail[128] = {};
    refresh_global_state(refreshDetail, sizeof(refreshDetail));
    // GC_APPLY_RECOVERY_VERIFIED_TEXT is matched by the service to tell the
    // user the clocks are back at stock (auto_apply_failure_notice_policy.h).
    // Both outcomes are reported.  An unverified memory offset withholds the
    // verified marker (the clocks are not all back at stock), but must not
    // hide whether core protection is still holding.
    const bool coreReleased =
        apply_recovery_permits_release(recovery) && recovery.restrictionReleased;
    const bool memoryUncertain =
        apply_recovery_domain_is_uncertain(recovery.memory);
    const bool powerUncertain =
        apply_recovery_domain_is_uncertain(recovery.power);
    const char* recoveryText = nullptr;
    if (memoryUncertain || powerUncertain) {
        if (coreReleased) {
            recoveryText = memoryUncertain && powerUncertain
                ? "Recovery restored core clocks but could not verify memory or"
                  " power defaults; run Reset before applying again"
                : memoryUncertain
                    ? "Recovery restored core clocks but could not verify memory"
                      " defaults; run Reset before applying again"
                    : "Recovery restored core clocks but could not verify the"
                      " power limit; run Reset before applying again";
        } else {
            recoveryText = memoryUncertain && powerUncertain
                ? "Recovery could not verify core, memory or power defaults;"
                  " clock protection retained; run Reset before applying again"
                : memoryUncertain
                    ? "Recovery could not verify core or memory defaults; clock"
                      " protection retained; run Reset before applying again"
                    : "Recovery could not verify core clocks or the power limit;"
                      " clock protection retained; run Reset before applying again";
        }
    } else {
        recoveryText = coreReleased
            ? advancedLeft ? "Recovery restored core clocks" : GC_APPLY_RECOVERY_VERIFIED_TEXT
            : "Recovery could not verify core defaults; clock protection retained; run Reset";
    }
    // Independent of the clock verdict: a fan the driver would not take back
    // must never hide behind "recovery verified".
    const char* fanText = !apply_recovery_domain_is_uncertain(recovery.fan) ? ""
        : recovery.fanForcedToMaximum
            ? " The driver did not take the fan back, so it was forced to 100%; run Reset."
            : " The driver did not take the fan back and forcing it to 100% failed;"
              " check GPU cooling now and run Reset.";
    set_message(tail + strlen(tail), sizeof(tail) - strlen(tail), "%s", fanText);
    debug_log("apply prerequisite failed: %s; recovery scalar=%d curve=%d released=%d"
              " memoryAttempted=%d memoryVerified=%d powerAttempted=%d"
              " powerVerified=%d fanAttempted=%d fanVerified=%d fanForcedMax=%d advancedLeft=%d\n",
        failure, recovery.gpuOffset.verified, recovery.curve.verified,
        recovery.restrictionReleased, recovery.memory.attempted,
        recovery.memory.verified, recovery.power.attempted,
        recovery.power.verified, recovery.fan.attempted, recovery.fan.verified,
        recovery.fanForcedToMaximum, advancedLeft ? 1 : 0);
    apply_write_recovery_message(failure, recoveryText, tail, result, resultSize);
    return false;
}
#endif
