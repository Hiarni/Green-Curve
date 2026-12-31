// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
// Included by clock_transition_tests.cpp after the production Linux ceiling,
// rollback and baseline shards (assertion codes 14220-14227).
//
// F-APPLY-CEILING state is one explicit LinuxApplyCeilingTransaction per
// apply/reset. Two transactions -- here on two GPUs sharing one fake driver --
// must never observe each other's clamp. With the former file-scope state,
// GPU B's baseline kept GPU A's ceiling instead of releasing its own stale pin
// (14222) and B's rollback armed A's bound (14224).
static int linux_ceiling_transaction_cases() {
    LinuxGpuState a{}, b{};
    a.nvml.setGpuLockedClocks = b.nvml.setGpuLockedClocks = setCap;
    a.nvml.resetGpuLockedClocks = b.nvml.resetGpuLockedClocks = resetCap;
    a.curve[0].freq_kHz = b.curve[0].freq_kHz = 3600000;
    DesiredSettings old{}, next{};
    old.hasLock = next.hasLock = true;
    old.lockMode = next.lockMode = LOCK_MODE_HARD;
    old.lockMHz = 2500; next.lockMHz = 3000; next.resetOcBeforeApply = true;
    refuseArm = refuseReset = false; resetCap(0);

    LinuxApplyCeilingTransaction ta = {}, tb = {};
    linux_apply_ceiling_begin(ta, &old);
    ta.outgoingCeilingMHz = linux_outgoing_ceiling_mhz(&a, &old);
    if (!linux_apply_arm_transition_ceiling(&a, ta, &next, &old) || !ta.armed ||
        ta.armResult != APPLY_CEILING_ARM_INSTALLED || cap != 2500) return 14220;
    linux_apply_ceiling_begin(tb, nullptr);
    if (tb.armed || tb.plan.ceilingMHz || tb.outgoingHadHardPin ||
        tb.armResult != APPLY_CEILING_ARM_NOT_NEEDED) return 14221;

    // B never armed: its baseline releases B's locked clocks instead of
    // keeping the clamp that belongs to A's transaction.
    unsigned int before = resets;
    if (!linux_apply_reset_baseline_locked_clocks(&b, tb, &next) || resets != before + 1) return 14222;
    resetCap(0); cap = 2500;  // A's clamp is still physically installed.
    before = resets;
    if (!linux_apply_reset_baseline_locked_clocks(&a, ta, &next) || resets != before || cap != 2500) return 14223;

    // A rollback of B's clock phases has no bound of its own, so it refuses
    // rather than installing A's 2500 MHz ceiling on B.
    LinuxHardwareSnapshot snapshot{}; snapshot.valid = snapshot.curveValid = true;
    char err[160]{};
    before = armCalls;
    if (linux_backend_restore_snapshot(&b, tb, &snapshot, LINUX_MUTATION_LOCK, err, sizeof(err)) ||
        armCalls != before || tb.armed || b.retainedTransitionCeilingMHz) return 14224;
    // A's own rollback re-establishes protection at A's bound.
    before = armCalls;
    (void)linux_backend_restore_snapshot(&a, ta, &snapshot, LINUX_MUTATION_LOCK, err, sizeof(err));
    if (armCalls != before + 1 || cap != 2500 || a.retainedTransitionCeilingMHz != 2500) return 14225;

    // Reusing a value for a new transaction starts clean and records only the
    // new outgoing state.
    linux_apply_ceiling_begin(ta, &old);
    if (ta.armed || ta.writeAttempted || ta.plan.ceilingMHz || ta.outgoingCeilingMHz ||
        ta.armResult != APPLY_CEILING_ARM_NOT_NEEDED || !ta.outgoingHadHardPin) return 14226;
    linux_apply_ceiling_begin(ta, nullptr);
    if (ta.outgoingHadHardPin || linux_snapshot_curve_needs_a_pin(ta, &snapshot)) return 14227;
    resetCap(0);

    // 15299: a card that is not known to lack locked clocks but answers
    // NOT_SUPPORTED to every form. FLATTEN goes through, and a later failure
    // restores the snapshot instead of leaving the new curve in place.
    LinuxGpuState c{};
    c.nvml = a.nvml; c.curve[0].freq_kHz = 3600000; c.freqOffsets[0] = -200000;
    DesiredSettings flat{}; flat.hasLock = true; flat.lockMode = LOCK_MODE_FLATTEN; flat.lockMHz = 1000;
    flat.resetOcBeforeApply = true;
    refuseArm = refuseReset = true; armRefusalCode = resetRefusalCode = NVML_ERROR_NOT_SUPPORTED;
    LinuxApplyCeilingTransaction tc = {};
    linux_apply_ceiling_begin(tc, nullptr);
    if (!linux_apply_arm_transition_ceiling(&c, tc, &flat, nullptr) ||
        !linux_apply_reset_baseline(&c, tc, &flat) || !tc.clockControlAbsent) return 15299;
    snapshot.gpuOffsetValid = true;
    int offsets = clockOffsetWrites, curves = curveOffsetWrites;
    if (!linux_backend_restore_snapshot(&c, tc, &snapshot,
            LINUX_MUTATION_GPU_OFFSET | LINUX_MUTATION_CURVE, err, sizeof(err)) ||
        clockOffsetWrites != offsets + 1 || curveOffsetWrites != curves + 1) return 15299;
    // 15308: the same card when nothing had asked for a release yet. A hard pin
    // that was there before still refuses.
    linux_apply_ceiling_begin(tc, nullptr);
    tc.outgoingCeilingMHz = 2000; tc.outgoingHadHardPin = true;
    if (linux_backend_restore_snapshot(&c, tc, &snapshot, LINUX_MUTATION_GPU_OFFSET, err, sizeof(err))) return 15308;
    tc.outgoingHadHardPin = false;
    offsets = clockOffsetWrites;
    if (!linux_backend_restore_snapshot(&c, tc, &snapshot, LINUX_MUTATION_GPU_OFFSET, err, sizeof(err)) ||
        !tc.clockControlAbsent || clockOffsetWrites != offsets + 1) return 15308;
    // Learned from the release alone, as for a request that names no lock.
    linux_apply_ceiling_begin(tc, nullptr);
    if (tc.clockControlAbsent || !linux_apply_write_final_lock(&c, tc, &flat) || !tc.clockControlAbsent) return 15299;
    // Anything of ours that may be installed, or another answer, stays a failure.
    linux_apply_ceiling_begin(tc, &old);
    if (linux_apply_write_final_lock(&c, tc, &flat) || tc.clockControlAbsent) return 15299;
    linux_apply_ceiling_begin(tc, nullptr); c.retainedTransitionCeilingMHz = 2300;
    if (linux_apply_write_final_lock(&c, tc, &flat)) return 15299;
    c.retainedTransitionCeilingMHz = 0; resetRefusalCode = 1;
    if (linux_apply_write_final_lock(&c, tc, &flat) || tc.clockControlAbsent) return 15299;
    refuseArm = refuseReset = false; armRefusalCode = resetRefusalCode = NVML_ERROR_NOT_SUPPORTED;
    resetCap(0);
    // 15387: the driver takes N..N but not 0..N. A rollback keeps the clamp the
    // Apply installed, and the pin that was there before it.
    refuseOpen = true;
    for (int hadPin = 0; hadPin < 2; ++hadPin) {
        LinuxGpuState s{};
        s.nvml = a.nvml; s.curve[0].freq_kHz = 3600000;
        LinuxApplyCeilingTransaction ts = {};
        linux_apply_ceiling_begin(ts, hadPin ? &old : nullptr);
        ts.outgoingCeilingMHz = 2500;
        cap = 2500;
        if (!hadPin) { ts.armed = true; ts.plan.ceilingMHz = 2500; s.retainedTransitionCeilingMHz = 2500; }
        before = resets;
        (void)linux_backend_restore_snapshot(&s, ts, &snapshot, LINUX_MUTATION_LOCK, err, sizeof(err));
        if (resets != before || cap != 2500 || !ts.armed || s.retainedTransitionCeilingMHz != 2500) return 15387;
    }
    refuseOpen = false;
    resetCap(0);
    return 0;
}
