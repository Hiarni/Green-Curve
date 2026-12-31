// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Closing waits for GPU operations that were already confirmed: ending now would
// drop a queued Reset and leave the overclock it was meant to remove.
static bool g_guiCloseWhenIdle = false;
// A confirmed operation that lost its turn and still has to be reported.
static GuiMutationUiContext g_guiDroppedOperation = GUI_MUTATION_CONTEXT_NONE;
static bool g_guiDroppedOperationShown = false;
// Results that came while another window was open.
static std::string g_guiWaitingResult;
static int g_guiCompletionDepth = 0;

static bool gui_mutation_queue_has_pending() {
    EnterCriticalSection(&g_guiMutationLock);
    const bool pending = g_guiMutationPending;
    LeaveCriticalSection(&g_guiMutationLock);
    return pending;
}

static bool gui_mutation_queue_busy() {
    if (!g_guiMutationLockReady) return false;
    EnterCriticalSection(&g_guiMutationLock);
    const bool busy = g_guiMutationActive || g_guiMutationPending;
    LeaveCriticalSection(&g_guiMutationLock);
    return busy;
}

// Running or waiting.  A finished one that was acknowledged does not count.
static bool gui_mutation_queue_holds(GuiMutationUiContext context) {
    EnterCriticalSection(&g_guiMutationLock);
    const bool holds = (g_guiMutationActive && g_guiMutationActiveWork.context == context) ||
        (g_guiMutationPending && g_guiMutationPendingWork.context == context);
    LeaveCriticalSection(&g_guiMutationLock);
    return holds;
}

#include "gui_keep_settings.cpp"
#include "gui_new_card.cpp"

static bool gui_main_window_can_close() {
    const bool answerMissing = gui_keep_settings_blocks_close();
    if (gui_mutation_queue_busy() || gui_new_card_blocks_close() || answerMissing) {
        if (!g_guiCloseWhenIdle)
            debug_log("GUI close: waiting for the GPU operations that are still queued\n");
        g_guiCloseWhenIdle = true;
        set_profile_status_text("Green Curve closes as soon as the GPU operation is finished.");
        return false;
    }
    return gui_profile_tools_can_exit();
}

static void gui_selected_slot_follow_editor(int slot, bool draftReplaced, const char* source) {
    if (!draftReplaced)
        debug_log("%s: slot %d is applied, the editor keeps its draft and its slot\n", source, slot);
    else if (!set_config_int(g_app.configPath, "profiles", "selected_slot", slot))
        debug_log("%s: applied slot %d but selected_slot persistence failed\n", source, slot);
}

static void gui_finish_deferred_close() {
    if (!gui_deferred_close_due(g_guiCloseWhenIdle, gui_mutation_queue_busy() || gui_new_card_running() || gui_keep_settings_late(),
            g_guiDroppedOperationShown || gc_message_box_open() || gui_keep_settings_open(),
            g_guiDroppedOperation != GUI_MUTATION_CONTEXT_NONE || !g_guiWaitingResult.empty())) return;
    g_guiCloseWhenIdle = false;
    PostMessageW(g_app.hMainWnd, WM_CLOSE, 0, 0);
}

// Says that a confirmed operation did not run, and what came of one that ended
// behind another window.  Waits until none is open and no completion is on the
// stack; the last window to close calls again.
static void gui_present_dropped_operation() {
    gui_keep_settings_return_owner();
    if (g_guiCompletionDepth > 0 || g_guiDroppedOperationShown || gc_message_box_open() ||
        gui_keep_settings_open()) return;
    // Another one may be lost, and the window may be told to close, meanwhile.
    for (;;) {
        std::string waited;
        const char* text = gui_dropped_operation_text(g_guiDroppedOperation);
        if (text) {
            g_guiDroppedOperation = GUI_MUTATION_CONTEXT_NONE;
            set_profile_status_text("%s", text);
        } else {
            if (g_guiWaitingResult.empty()) break;
            waited.swap(g_guiWaitingResult);
            text = waited.c_str();
        }
        g_guiDroppedOperationShown = true;
        gc_message_box(g_app.hMainWnd, text, "Green Curve", MB_OK | MB_ICONWARNING);
        g_guiDroppedOperationShown = false;
    }
    gui_finish_deferred_close();
}

static void gui_mutation_pending_was_dropped(GuiMutationUiContext context, GuiMutationKind kind) {
    if (!gui_dropped_operation_text(context)) return;
    // A lost Reset is the one the user has to know about.
    if (g_guiDroppedOperation != GUI_MUTATION_CONTEXT_MANUAL_RESET) g_guiDroppedOperation = context;
    debug_log("GUI service I/O: confirmed operation kind=%d lost its turn, telling the user\n", (int)kind);
    if (g_app.hMainWnd) PostMessageW(g_app.hMainWnd, APP_WM_OPERATION_DROPPED, 0, 0);
}

// Write the outcome of a finished mutation onto the profile status line, and
// return the severity it was presented at so the caller can decide whether that
// line is enough.  Setting a resident child label is NOT a presentation
// transition: no surface is created, nothing takes activation or focus -- which
// is why the presentation-silent tray/hotkey path is allowed to call it.
static gc_u32 set_mutation_result_status_line(const GuiMutationWork* work,
    const GuiMutationCompletion* completion, bool successForUi) {
    if (!work || !completion) return (gc_u32)SERVICE_OUTCOME_SEVERITY_ERROR;
    gc_u32 severity = gui_mutation_result_severity(successForUi,
        completion->response.outcomeSeverity);
    char label[64] = {};
    gui_mutation_result_profile_label(label, sizeof(label),
        (unsigned int)work->profileSource, work->profileSlot, CONFIG_NUM_SLOTS);
    char status[512] = {};
    gui_mutation_result_status_text(status, sizeof(status), work->kind,
        severity, label, completion->result, completion->outcomeUnknown);
    const bool pausedAuto = successForUi && work->context != GUI_MUTATION_CONTEXT_AUTO_PROFILE &&
        auto_profile_is_manual_pinned();
    set_profile_status_text(pausedAuto ? "%s Auto-switch is paused." : "%s", status);
    debug_log("mutation result: kind=%d context=%d origin=%u source=%u slot=%d "
        "successForUi=%d envelopeSeverity=%s presentedSeverity=%s prompt=%d\n",
        (int)work->kind, (int)work->context, (unsigned int)work->origin,
        (unsigned int)work->profileSource, work->profileSlot,
        successForUi ? 1 : 0,
        service_outcome_severity_name(completion->response.outcomeSeverity),
        service_outcome_severity_name(severity),
        gui_mutation_result_needs_prompt(severity) ? 1 : 0);
    return severity;
}

// Background and tray-selected profile completion is deliberately isolated in
// a presentation-silent operation.  It may update the resident GUI's model,
// controls, tray icon, status line, and deferred paint state, but it must never
// create/show a surface or take activation/focus.  build.py keeps that contract
// guarded against future additions of presentation or process-launch APIs here
// and in the auto-profile apply driver.
static void handle_auto_profile_mutation_completion_presentation_silent(
    const GuiMutationWork* work, const GuiMutationCompletion* completion,
    bool successForUi, bool mayReplaceDraft) {
    if (!work || !completion) return;
    if (successForUi && mayReplaceDraft) {
        populate_desired_into_gui(&work->desired);
        gui_draft_mark_clean();
    }
    // An explicit tray/hotkey pick is a user action, so the window says what
    // came of it exactly as the Apply button does -- it was reported that
    // switching profiles from the tray left the status line describing whatever
    // happened before it.  A rule-driven foreground switch stays silent: the
    // user did not ask for it, and it must not overwrite a line they are
    // reading.  Written BEFORE the completion callback below, which may queue
    // the next pick and set its own "Applying ..." line.
    if (service_apply_origin_is_explicit(work->origin))
        set_mutation_result_status_line(work, completion, successForUi);
    auto_profile_on_mutation_completed(work->profileSlot, work->origin,
        successForUi, completion->result, mayReplaceDraft);
}

// The result of a MANUAL Apply / Reset, i.e. the only two contexts a window is
// allowed to raise a dialog for.  A clean success is confirmed on the profile
// status line and nothing else; anything the user has to acknowledge still gets
// the modal box, with the service's own wording in it.  See
// gui_mutation_result_policy.h for why the severity is not derived here.
static void present_manual_mutation_result(const GuiMutationWork* work,
    const GuiMutationCompletion* completion, bool successForUi,
    bool envelopeAccepted = false, bool contextCurrent = false) {
    if (!work || !completion) return;
    gc_u32 severity = set_mutation_result_status_line(work, completion,
        successForUi);
    if (!gui_mutation_result_needs_prompt(severity)) return;
    // Closing skips the window, except for the last word on a failure: the user
    // confirmed that operation and must learn that it did not happen.
    if (g_guiCloseWhenIdle && (successForUi || gui_mutation_queue_busy())) {
        debug_log("mutation result: no window, Green Curve is closing: %s\n", completion->result);
        return;
    }
    if (gc_message_box_open() || gui_keep_settings_open()) {
        debug_log("mutation result: waits for the window that is open: %s\n", completion->result);
        if (!g_guiWaitingResult.empty()) g_guiWaitingResult += "\n\n";
        g_guiWaitingResult += completion->result;
        return;
    }
    if (!successForUi && !completion->success && !completion->outcomeUnknown &&
        work->kind == GUI_MUTATION_APPLY &&
        work->context == GUI_MUTATION_CONTEXT_MANUAL_APPLY &&
        completion->response.status == SERVICE_STATUS_ERROR &&
        gui_curve_offer_after_apply_failure(&work->desired, completion->result,
            envelopeAccepted, contextCurrent)) {
        return;
    }
    gc_message_box(g_app.hMainWnd, completion->result, "Green Curve",
        MB_OK | MB_ICONWARNING);
}

static void handle_gui_mutation_completion(GuiMutationCompletion* completion) {
    if (!completion) return;
    ++g_guiCompletionDepth;
    const GuiMutationWork work = completion->work;

    bool contextCurrent = gui_service_completion_context_current(
        (gc_u64)work.gpuEpoch, (gc_u64)gui_mutation_gpu_epoch(),
        (gc_u64)work.presentationEpoch,
        (gc_u64)gui_service_presentation_epoch());
    bool hasEnvelope = completion->response.magic == SERVICE_PROTOCOL_MAGIC &&
        completion->response.version == SERVICE_PROTOCOL_VERSION &&
        completion->response.state.serviceInstanceId != 0;
    bool sameAuthority = hasEnvelope &&
        completion->response.state.serviceInstanceId ==
            g_app.guiServiceModel.serviceInstanceId &&
        completion->response.state.gpuGeneration ==
            g_app.guiServiceModel.gpuGeneration;
    GuiServiceEnvelopeDecision previewDecision =
        GUI_SERVICE_ENVELOPE_REJECTED_INVALID;
    GuiServiceModel previewModel = g_app.guiServiceModel;
    if (hasEnvelope && contextCurrent) {
        previewDecision = gui_service_model_accept(&previewModel,
            completion->connectionEpoch, &completion->response.state);
    }
    bool canCommitSuccess = gui_service_mutation_result_can_commit(
        completion->success, contextCurrent, sameAuthority,
        previewDecision, &previewModel);

    // A running update must carry over what is active after this write.
    gui_update_note_write_completed(&completion->response, hasEnvelope, completion->success);

    // Clear the draft only when a pure reducer preview proves that this
    // successful result belongs to the current presentation and the exact
    // service/GPU generation that authorized the mutation.  A PnP/tray/service
    // transition can otherwise deliver an old successful completion after live
    // authority was invalidated, silently destroying the preserved draft.
    // Input typed while the operation ran is newer than the operation.
    const bool mayReplaceDraft = gui_mutation_may_replace_draft(gui_state_dirty(),
        work.draftEdits, g_app.guiDraftEdits, work.context == GUI_MUTATION_CONTEXT_NEW_CARD_TEST ||
            (work.context == GUI_MUTATION_CONTEXT_AUTO_PROFILE && !service_apply_origin_is_explicit(work.origin)));
    if (canCommitSuccess) gui_editor_undo_clear("a write finished");
    if (canCommitSuccess && !mayReplaceDraft)
        debug_log("GUI draft: kept unsaved input over a finished operation=%llu context=%d edits=%u/%u\n",
            (unsigned long long)work.request.operationId, (int)work.context, work.draftEdits, g_app.guiDraftEdits);
    if (canCommitSuccess && mayReplaceDraft) {
        set_gui_state_dirty(false);
        if (work.kind == GUI_MUTATION_RESET) {
            g_app.guiFanMode = FAN_MODE_AUTO;
            g_app.guiFanFixedPercent = 0;
            fan_curve_set_default(&g_app.guiFanCurve);
            g_app.lockedVi = -1;
            g_app.lockedCi = -1;
            g_app.lockedFreq = 0;
            g_app.lockMode = LOCK_MODE_NONE;
            applied_clear_curve_point_origins();
            // The editor holds stock values now, not the profile loaded before.
            g_app.loadedSharedSlot = 0;
            g_app.guiHasUserModifiedValues = false;
            g_app.guiLockEditedSinceLoad = false;
        }
    }

    bool envelopeAccepted = false;
    if (hasEnvelope && contextCurrent) {
        envelopeAccepted = gui_service_accept_response_on_main_thread(
            &completion->response,
            completion->connectionEpoch, GUI_SERVICE_IO_FULL_SYNC, true,
            work.kind == GUI_MUTATION_RESET
                ? "reset result" : "apply result");
    } else if (hasEnvelope) {
        debug_log("GUI service state: dropped mutation completion operation=%llu gpuEpoch=%ld/%ld presentationEpoch=%ld/%ld instance=%llu revision=%llu generation=%llu\n",
            (unsigned long long)work.request.operationId,
            work.gpuEpoch, gui_mutation_gpu_epoch(),
            work.presentationEpoch, gui_service_presentation_epoch(),
            (unsigned long long)completion->response.state.serviceInstanceId,
            (unsigned long long)completion->response.state.stateRevision,
            (unsigned long long)completion->response.state.gpuGeneration);
    } else if (completion->transportAttempted && contextCurrent) {
        const GuiMutationAnswer answer = gui_mutation_answer(
            completion->response.magic == SERVICE_PROTOCOL_MAGIC &&
                completion->response.version == SERVICE_PROTOCOL_VERSION, false,
            service_client_read_miss_preserves_presentation(completion->sendOutcome));
        if (answer == GUI_MUTATION_ANSWER_LOST) {
            gui_service_handle_transport_failure(completion->connectionEpoch,
                completion->result, "mutation transport",
                completion->serviceInstalled, completion->serviceRunning);
        } else {
            // The full read queued after every operation brings the state up to date.
            debug_log("GUI service state: operation=%llu answered without state (%s), the live presentation is kept: %s\n",
                (unsigned long long)work.request.operationId,
                answer == GUI_MUTATION_ANSWER_REFUSED ? "refused" : "still busy", completion->result);
        }
    }

    bool successForUi = canCommitSuccess && envelopeAccepted &&
        gui_service_completion_context_current(
            (gc_u64)work.gpuEpoch, (gc_u64)gui_mutation_gpu_epoch(),
            (gc_u64)work.presentationEpoch,
            (gc_u64)gui_service_presentation_epoch()) &&
        gui_service_model_ready(&g_app.guiServiceModel);
    if (successForUi) {
        if (mayReplaceDraft) gui_draft_mark_clean();
    } else if (completion->success) {
        set_message(completion->result, sizeof(completion->result),
            "GPU operation completed, but the service or selected-GPU presentation changed before its result could be adopted. Unsaved draft preserved; synchronizing current state.");
    }

    // The accepted FULL_SYNC envelope above can run the editor-enable pass while
    // this mutation still owns the queue's in-flight state. That pass predates
    // the hardware-write gate and can overwrite the Apply enable that
    // gui_apply_in_flight_presentation_changed() asserted when the write began.
    // Re-assert the canonical pending/actionability gate before any result
    // presentation (which may run a nested modal message loop) and before a
    // queued Reset/Apply is dispatched. The final queue acknowledgement below
    // performs the opposite transition when the mutation lane actually drains.
    gui_pending_changes_refresh();

    // Hand the queue on before a result window may wait for a click: a Reset
    // behind this operation starts now, not after OK.
    const bool manual = work.context == GUI_MUTATION_CONTEXT_MANUAL_APPLY ||
        work.context == GUI_MUTATION_CONTEXT_MANUAL_RESET;
    // Before the queue moves on: a pick waiting there is newer than this write.
    if (manual && completion->success)
        auto_profile_on_manual_write(work.kind == GUI_MUTATION_APPLY &&
            work.profileSource == SERVICE_PROFILE_SOURCE_USER_SLOT ? work.profileSlot : 0);
    const bool notReached = gui_mutation_not_reached(contextCurrent, completion->transportAttempted,
        completion->success || hasEnvelope, completion->outcomeUnknown || service_client_mutation_may_have_run(completion->sendOutcome),
        !completion->success && hasEnvelope && completion->response.status == SERVICE_STATUS_STALE_STATE);
    // Restoring twice does no harm, so an unknown outcome is repeated as well.
    const bool testRestored = gui_new_card_on_write(work, successForUi,
        notReached || completion->outcomeUnknown || completion->success, completion->result);
    if (manual) gui_mutation_acknowledge_and_dispatch_next();
    const bool wayBack = gui_keep_settings_on_write(work, successForUi, completion->success,
        completion->outcomeUnknown, notReached);
    if ((wayBack || testRestored) && successForUi && mayReplaceDraft && work.kind == GUI_MUTATION_APPLY) {
        populate_desired_into_gui(&work.desired);
        gui_draft_mark_clean();
    }

    if (work.context == GUI_MUTATION_CONTEXT_MANUAL_APPLY) {
        if (successForUi) {
            if (work.profileSource == SERVICE_PROFILE_SOURCE_SHARED_SLOT)
                g_app.loadedSharedSlot = work.profileSlot;
            sync_applied_profile_from_service_metadata();
        }
        present_manual_mutation_result(&work, completion, successForUi,
            envelopeAccepted, contextCurrent);
    } else if (work.context == GUI_MUTATION_CONTEXT_MANUAL_RESET) {
        present_manual_mutation_result(&work, completion, successForUi,
            envelopeAccepted, contextCurrent);
    } else if (work.context == GUI_MUTATION_CONTEXT_AUTO_PROFILE) {
        handle_auto_profile_mutation_completion_presentation_silent(
            &work, completion, successForUi, mayReplaceDraft);
    } else if (work.context == GUI_MUTATION_CONTEXT_APP_LAUNCH) {
        if (successForUi && mayReplaceDraft) {
            populate_desired_into_gui(&work.desired);
            gui_draft_mark_clean();
        }
        app_launch_on_mutation_completed(work.profileSlot,
            successForUi, completion->result, mayReplaceDraft);
    }

    if (wayBack && successForUi) set_profile_status_text("The settings from before apply again.");
    HeapFree(GetProcessHeap(), 0, completion);
    if (!manual) gui_mutation_acknowledge_and_dispatch_next();
    --g_guiCompletionDepth;
    gui_present_dropped_operation();
    gui_finish_deferred_close();
}

static void gui_mutation_pending_was_superseded(
    GuiMutationUiContext context, int profileSlot,
    ServiceApplyOrigin origin, gc_u64 operationId) {
    (void)origin;
    debug_log("GUI service I/O: pending operation=%llu context=%d slot=%d superseded before dispatch\n",
        (unsigned long long)operationId, (int)context, profileSlot);
    if (context == GUI_MUTATION_CONTEXT_NEW_CARD_TEST) gui_new_card_on_superseded();
    if (context == GUI_MUTATION_CONTEXT_AUTO_PROFILE) {
        auto_profile_on_mutation_superseded(profileSlot);
    } else if (context == GUI_MUTATION_CONTEXT_APP_LAUNCH) {
        set_profile_status_text(
            "App-start profile %d was superseded by a newer GPU operation.",
            profileSlot);
    }
}
