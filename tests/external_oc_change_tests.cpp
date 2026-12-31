// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
// Clock settings changed outside Green Curve: Reset decides from a live
// readback, and the GUI re-reads on activation without ever polling.
#include "gui_activation_resync_policy.h"
#include "control_readback_policy.h"
#include "reset_live_readback_policy.h"
#include "gui_mutation_result_policy.h"
#include "service_profile_identity_policy.h"

namespace {

int reset_live_readback_cases() {
    // Another tool raised the memory offset after the last snapshot: the
    // snapshot says stock, the live read does not, so Reset writes.
    if (!reset_scalar_domain_needs_write(false, true, false, true)) return 12380;
    // The other tool already returned it to stock: no redundant write.
    if (reset_scalar_domain_needs_write(false, true, true, false)) return 12381;
    // The live read failed (a failed power read publishes the default): the
    // snapshot decides, so a raised target is still reset ...
    if (!reset_scalar_domain_needs_write(false, false, true, false)) return 12382;
    // ... and a snapshot at stock is not written on a failed read.
    if (reset_scalar_domain_needs_write(false, false, true, true)) return 12383;
    // An uncertain earlier write is always repeated, whatever the reads say.
    if (!reset_scalar_domain_needs_write(true, true, true, true)) return 12384;
    if (__builtin_strcmp(reset_scalar_decision_source(false, false), "cached") != 0 ||
        __builtin_strcmp(reset_scalar_decision_source(false, true), "live") != 0 ||
        __builtin_strcmp(reset_scalar_decision_source(true, false), "uncertain") != 0) return 12385;
    // A real milliwatt difference can round to the same displayed percentage.
    constexpr int boardMw = 250000;
    constexpr int targetMw = 250500;
    if (power_limit_pct_from_mw(targetMw, boardMw) != POWER_LIMIT_DEFAULT_PCT ||
        !reset_power_target_differs(targetMw, boardMw) ||
        !reset_power_target_differs(boardMw - 500, boardMw) ||
        reset_power_target_differs(boardMw, boardMw) ||
        reset_power_target_differs(0, boardMw)) return 12680;
    return 0;
}

GuiActivationResyncInput ready_input() {
    GuiActivationResyncInput in;
    in.serviceClient = true;
    in.windowShown = true;
    in.modelReady = true;
    in.liveAuthority = true;
    in.nowMs = 100000;
    return in;
}

int activation_resync_cases() {
    GuiActivationResyncInput in = ready_input();
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_QUEUE) return 12386;

    in = ready_input(); in.serviceClient = false;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_NO_SERVICE) return 12387;
    // Tray-resident or minimized: never a read, so no background cost.
    in = ready_input(); in.windowShown = false;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_NOT_SHOWN) return 12388;
    in = ready_input(); in.modalActive = true;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_MODAL) return 12397;
    // Not READY: a preserve-presentation read is impossible, and the visible
    // transition must not be triggered by focus alone.
    in = ready_input(); in.modelReady = false;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_NOT_READY) return 12389;
    in = ready_input(); in.liveAuthority = false;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_NOT_READY) return 12390;
    // A queued or running write (or sync) owns the next fresh state.
    in = ready_input(); in.serviceWorkOutstanding = true;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_BUSY) return 12391;
    in = ready_input(); in.draftDetached = true;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_DETACHED_DRAFT) return 12392;

    // Fast switching reads once per interval; the boundary reads again.
    in = ready_input(); in.lastQueuedMs = in.nowMs - 1;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_SKIP_RECENT) return 12393;
    in.lastQueuedMs = in.nowMs - GUI_ACTIVATION_RESYNC_MIN_INTERVAL_MS;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_QUEUE) return 12394;
    // A tick source that went backwards cannot prove recency.
    in.lastQueuedMs = in.nowMs + 5;
    if (gui_activation_resync_decide(in) != GUI_ACTIVATION_RESYNC_QUEUE) return 12395;

    for (int d = GUI_ACTIVATION_RESYNC_QUEUE; d <= GUI_ACTIVATION_RESYNC_SKIP_RECENT; ++d)
        if (__builtin_strcmp(gui_activation_resync_decision_name(
                (GuiActivationResyncDecision)d), "unknown") == 0) return 12396;
    return 0;
}

// A write whose check failed keeps the ownership mark over an old offset.
int reset_advanced_cases() {
    if (!reset_advanced_domain_needs_write(0, true)) return 15353;
    if (!reset_advanced_domain_needs_write(100000, false)) return 15353;
    if (reset_advanced_domain_needs_write(0, false)) return 15353;
    return 0;
}

// What the window concludes from an answer to Apply or Reset.
int mutation_answer_cases() {
    if (gui_mutation_answer(true, true, false) != GUI_MUTATION_ANSWER_STATE) return 15354;
    // A refusal carries no state and is still an answer.
    if (gui_mutation_answer(true, false, false) != GUI_MUTATION_ANSWER_REFUSED) return 15354;
    if (gui_mutation_answer(false, false, true) != GUI_MUTATION_ANSWER_SLOW) return 15354;
    if (gui_mutation_answer(false, false, false) != GUI_MUTATION_ANSWER_LOST) return 15354;

    // An unknown result is not reported as a failure.
    char text[256] = {};
    gui_mutation_result_status_text(text, sizeof(text), GUI_MUTATION_APPLY,
        SERVICE_OUTCOME_SEVERITY_ERROR, "Profile 3", "detail", true);
    if (__builtin_strcmp(text, "Profile 3: result unknown, the GPU is being read again. detail") != 0) return 15355;
    gui_mutation_result_status_text(text, sizeof(text), GUI_MUTATION_RESET,
        SERVICE_OUTCOME_SEVERITY_ERROR, "", "", true);
    if (__builtin_strcmp(text, "GPU reset: result unknown, the GPU is being read again.") != 0) return 15355;

    // A confirmed operation that lost its turn is named; the others are not.
    if (!gui_dropped_operation_text(GUI_MUTATION_CONTEXT_MANUAL_RESET)) return 15356;
    if (!gui_dropped_operation_text(GUI_MUTATION_CONTEXT_MANUAL_APPLY)) return 15356;
    if (gui_dropped_operation_text(GUI_MUTATION_CONTEXT_AUTO_PROFILE)) return 15356;
    if (gui_dropped_operation_text(GUI_MUTATION_CONTEXT_NONE)) return 15356;

    // Lock edits make a loaded shared profile an edited one.
    const auto shared = [](ServiceProfileSource source, int slot, int loaded, bool edited) {
        return service_client_names_shared_profile(source, slot, 5, loaded, edited);
    };
    if (shared(SERVICE_PROFILE_SOURCE_SHARED_SLOT, 2, 2, true) || !shared(SERVICE_PROFILE_SOURCE_SHARED_SLOT, 2, 2, false)) return 15357;
    // Shared profile 3 is only loaded: a pick of slot 2 stays that slot, and going back to shared 1 names 1.
    if (shared(SERVICE_PROFILE_SOURCE_USER_SLOT, 2, 3, false) || shared(SERVICE_PROFILE_SOURCE_AD_HOC, 0, 3, false) ||
        !shared(SERVICE_PROFILE_SOURCE_SHARED_SLOT, 1, 3, true) || shared(SERVICE_PROFILE_SOURCE_SHARED_SLOT, 6, 3, false)) return 15357;
    // 15420: going back names the machine default as the shared profile it is; an
    // account limited to shared profiles resets where it could not apply.
    const auto back = [](ServiceProfileSource source, int slot, bool only) { return service_way_back(true, source, slot, 5, only); };
    const ServiceWayBack machine = back(SERVICE_PROFILE_SOURCE_MACHINE_SLOT, 1, true);
    if (machine.reset || machine.source != SERVICE_PROFILE_SOURCE_SHARED_SLOT || machine.slot != 1) return 15420;
    if (!back(SERVICE_PROFILE_SOURCE_AD_HOC, 0, true).reset || !back(SERVICE_PROFILE_SOURCE_USER_SLOT, 2, true).reset ||
        back(SERVICE_PROFILE_SOURCE_SHARED_SLOT, 3, true).reset || !service_way_back(false, SERVICE_PROFILE_SOURCE_NONE, 0, 5, false).reset) return 15420;
    const ServiceWayBack own = back(SERVICE_PROFILE_SOURCE_USER_SLOT, 2, false), typed = back(SERVICE_PROFILE_SOURCE_AD_HOC, 0, false);
    if (own.reset || own.source != SERVICE_PROFILE_SOURCE_USER_SLOT || own.slot != 2 || typed.reset ||
        typed.source != SERVICE_PROFILE_SOURCE_AD_HOC || typed.slot != 0) return 15420;
    return 0;
}

}  // namespace

int run_external_oc_change_tests() {
    if (int failure = reset_live_readback_cases()) return failure;
    if (int failure = reset_advanced_cases()) return failure;
    if (int failure = mutation_answer_cases()) return failure;
    return activation_resync_cases();
}
