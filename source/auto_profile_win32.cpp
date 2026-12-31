// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// auto_profile_win32.cpp — the auto-profile driver.  Ties the pure resolver +
// controller (coalescing/hysteresis/manual-pin) to Win32 foreground detection
// (an OUTOFCONTEXT WinEvent hook — no injection), global hotkeys, the debounce +
// backstop timers, and the existing profile-apply path.  Runs entirely on the
// GUI message thread, so applies are naturally serialized and the coalescing is
// "latest-wins" without touching the single-instance service pipe.
//
// Included late in the main.cpp unity chain so every profile-apply/UI static it
// calls (load_profile_from_config, apply_desired_settings,
// populate_desired_into_gui, refresh_*, update_tray_icon, ...) is already
// defined.

#include "app_shared.h"
#include "auto_profile.h"
#include "hotkeys.h"
#include "log_redaction_policy.h"

#define AUTO_PROFILE_BACKSTOP_INTERVAL_MS 3000

static AutoProfileConfig g_apConfig;
static AutoProfileController g_apCtrl;
static HWINEVENTHOOK g_apForegroundHook = nullptr;
static bool g_apInitialized = false;
static bool g_apBackstopRunning = false;
static bool g_apApplyInFlight = false;
// Non-zero = a hotkey/tray-pick arrived while g_apApplyInFlight was true.
// Drained in ap_execute after the current apply completes (latest-wins: only
// the most recent is kept, earlier queued picks are overwritten).
static volatile int g_apPendingPickSlot = 0;
static volatile LONG g_apPendingPickOrigin = SERVICE_APPLY_ORIGIN_UNSPECIFIED;
static unsigned int g_apPendingPickEdits = 0;  // guiDraftEdits when it was made
static HotkeyBinding g_apHotkeys[CONFIG_NUM_SLOTS + 1] = {};      // 1-based by slot
static bool g_apHotkeyRegistered[CONFIG_NUM_SLOTS + 1] = {};

static long long ap_now_ms() { return (long long)GetTickCount64(); }

// Do not auto-switch while the main window is open/being edited (would clobber
// live edits) or while an apply is already running (defensive re-entrancy guard).
static bool ap_suppressed() {
    if (g_apApplyInFlight) return true;
    // Two writers would leave the controller tracking a profile that is not active.
    if (g_app.updateRestoreState == UPDATE_RESTORE_RUNNING) return true;
    if (g_apConfig.suppressWhenWindowOpen && g_app.hMainWnd && IsWindowVisible(g_app.hMainWnd)) return true;
    return false;
}

// Why auto is not switching, in one idempotent line.  Logged on change only, so
// a steady desktop costs one line instead of one per 3s backstop tick, while the
// moment a gate starts or stops blocking is recorded exactly.  This is the line
// that answers "auto-profiles are enabled but nothing happens": it names the
// gate (disabled / manual pin / window suppression / apply in flight).
static void ap_log_not_driving(bool suppressed) {
    debug_log_on_change(
        "auto-profile: not driving (enabled=%d mode=%s pinned=%d suppressed=%d inFlight=%d windowVisible=%d suppressWhenOpen=%d)\n",
        g_apConfig.enabled ? 1 : 0,
        g_apCtrl.mode == AP_MODE_MANUAL ? "manual-pin" : "auto",
        g_apCtrl.pinnedSlot,
        suppressed ? 1 : 0,
        g_apApplyInFlight ? 1 : 0,
        (g_app.hMainWnd && IsWindowVisible(g_app.hMainWnd)) ? 1 : 0,
        g_apConfig.suppressWhenWindowOpen ? 1 : 0);
}

static int ap_resolve_current_target() {
    ForegroundInfo fg = {};
    auto_profile_get_foreground_info(g_app.hMainWnd, &fg);   // leaves fg.valid=false on desktop/shell
    ProcessPresence pres = {};
    auto_profile_compute_presence(&g_apConfig, &pres);
    int target = resolve_auto_profile_slot(&g_apConfig, &fg, &pres);

    // What detection actually saw and what the rules made of it — again on
    // change only, so alt-tabbing logs one line per distinct app rather than
    // per event, and a focus-optional rule's presence bit is visible even when
    // the matching process never comes to the foreground.
    char presenceBits[AUTO_PROFILE_MAX_RULES + 1] = {};
    int ruleCount = g_apConfig.ruleCount;
    if (ruleCount < 0) ruleCount = 0;
    if (ruleCount > AUTO_PROFILE_MAX_RULES) ruleCount = AUTO_PROFILE_MAX_RULES;
    for (int i = 0; i < ruleCount; i++) presenceBits[i] = pres.rulePresent[i] ? '1' : '0';
    char exeToken[32] = {};
    char classToken[32] = {};
    gc_log_identifier_token(fg.exeName, exeToken, sizeof(exeToken));
    gc_log_identifier_token(fg.className, classToken, sizeof(classToken));
    debug_log_on_change(
        "auto-profile: resolved target=%d applied=%d fgValid=%d exe=%s class=%s "
        "fullscreen=%d present=%s\n",
        target, g_apCtrl.appliedSlot, fg.valid ? 1 : 0, exeToken, classToken,
        fg.isFullscreen ? 1 : 0, presenceBits[0] ? presenceBits : "-");
    return target;
}

// The actual apply: reuse the same TDR-safe path + idempotency skip the app-start
// auto-load uses (maybe_load_app_launch_profile_to_gui).
// What starting an apply achieved.  FAILED is the only outcome that arms the
// controller's failure backoff: a skip (another write in flight) and a no-op
// (the service already owns this slot's intent) are not failures.
enum ApApplyStart {
    AP_APPLY_QUEUED = 0,
    AP_APPLY_SKIPPED = 1,
    AP_APPLY_ALREADY_APPLIED = 2,
    AP_APPLY_FAILED = 3,
};

static ApApplyStart ap_do_apply_slot(int slot, ServiceApplyOrigin origin, unsigned int draftEdits) {
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return AP_APPLY_FAILED;
    if (g_apApplyInFlight) {
        debug_log("auto-profile: apply slot %d SKIPPED (apply in flight)\n", slot);
        return AP_APPLY_SKIPPED;
    }
    char gpuSelectionErr[256] = {};
    if (!validate_configured_gpu_selection_for_client(
            gpuSelectionErr, sizeof(gpuSelectionErr))) {
        debug_log("auto-profile: blocked slot %d because durable GPU identity is unresolved: %s\n",
            slot, gpuSelectionErr[0] ? gpuSelectionErr : "unknown error");
        return AP_APPLY_FAILED;
    }
    if (!is_profile_slot_saved(g_app.configPath, slot)) {
        debug_log("auto-profile: target slot %d is empty; skipping apply\n", slot);
        return AP_APPLY_FAILED;
    }
    DesiredSettings desired = {};
    char err[256] = {};
    if (!load_profile_from_config(g_app.configPath, slot, &desired, err, sizeof(err))) {
        debug_log("auto-profile: load slot %d failed: %s\n", slot, err);
        if (service_apply_origin_is_explicit(origin))
            set_profile_status_text("Profile %d could not be loaded: %s", slot, err);
        return AP_APPLY_FAILED;
    }

    // "Don't needlessly re-apply": if the service already owns this exact intent,
    // skip the disruptive reset+reapply and just reflect the slot in the GUI.
    // (Uses the cached service-availability flags — apply_desired_settings() does
    // its own refresh, so we avoid an extra blocking ping on the message thread.)
    if (gui_service_model_ready(&g_app.guiServiceModel) &&
        g_app.serviceActiveDesiredValid) {
        char detail[256] = {};
        if (desired_settings_match_active_service_intent(&desired,
                &g_app.serviceActiveDesired, detail, sizeof(detail))) {
            debug_log("auto-profile: slot %d already active in service; skipping apply (%s)\n",
                      slot, detail[0] ? detail : "match");
            // An explicit pick that turns out to be a no-op still needs an
            // answer: the user asked for slot N and nothing visibly happened.
            if (service_apply_origin_is_explicit(origin))
                set_profile_status_text("Profile %d is already applied.", slot);
            const bool replace = gui_mutation_may_replace_draft(gui_state_dirty(), draftEdits,
                g_app.guiDraftEdits, !service_apply_origin_is_explicit(origin));
            if (replace) {
                populate_desired_into_gui(&desired);
                gui_editor_base_attach(&desired, slot, "tray pick already active");
            }
            gui_selected_slot_follow_editor(slot, replace, "auto-profile");
            sync_applied_profile_from_service_metadata();
            refresh_profile_controls_from_config();
            ap_on_applied(&g_apCtrl, slot, ap_now_ms());
            update_tray_icon();
            invalidate_main_window();
            return AP_APPLY_ALREADY_APPLIED;
        }
    }

    // Hardware mutation is serialized by the GUI worker; the foreground hook,
    // timers, and window remain responsive while the service writes the curve.
    desired_prepare_replacement_request(&desired);
    char queueStatus[512] = {};
    g_apApplyInFlight = true;
    if (!gui_mutation_queue_apply(&desired, false, origin,
            SERVICE_PROFILE_SOURCE_USER_SLOT, slot,
            GUI_MUTATION_CONTEXT_AUTO_PROFILE, "auto-profile apply",
            queueStatus, sizeof(queueStatus), 0, &draftEdits)) {
        g_apApplyInFlight = false;
        debug_log("auto-profile: queue slot %d FAILED: %s\n", slot,
            queueStatus[0] ? queueStatus : "unknown");
        // A refused explicit pick is reported where the user is looking, not
        // only in the log.  Still no dialog: this path stays surface-free.
        if (service_apply_origin_is_explicit(origin) && queueStatus[0])
            set_profile_status_text("%s", queueStatus);
        return AP_APPLY_FAILED;
    }
    // The same "Applying Profile N to the GPU..." line the Apply button shows;
    // the completion replaces it with the outcome.  Only for an explicit pick,
    // so a rule-driven foreground switch cannot overwrite what the user is
    // reading.
    if (service_apply_origin_is_explicit(origin) && queueStatus[0])
        set_profile_status_text("%s", queueStatus);
    ap_on_apply_started(&g_apCtrl, slot);
    debug_log("auto-profile: queued slot %d operation (%s)\n", slot,
        queueStatus[0] ? queueStatus : "started");
    return AP_APPLY_QUEUED;
}

// Arms the controller's backoff for a switch that did not happen, and says in
// the log when the next automatic attempt may run (the retry used to be
// silent and immediate).
static void ap_note_apply_failed(int slot, const char* why) {
    long long now = ap_now_ms();
    ap_on_apply_failed(&g_apCtrl, slot, now);
    debug_log("auto-profile: slot %d switch failed (%s); consecutive=%d, next automatic"
              " attempt in %lld ms\n", slot, why && why[0] ? why : "unknown",
        g_apCtrl.consecutiveFailures,
        ap_failure_backoff_remaining_ms(&g_apCtrl, slot, now));
}

static void ap_arm_debounce(HWND hwnd, int delayMs) {
    if (SetTimer(hwnd, AUTO_PROFILE_DEBOUNCE_TIMER_ID, (UINT)(delayMs > 0 ? delayMs : 1), nullptr)) return;
    debug_log("auto-profile: debounce SetTimer FAILED (err=%lu)\n", (unsigned long)GetLastError());
    ap_on_arm_failed(&g_apCtrl);
}

static void ap_execute(HWND hwnd, AutoProfileAction a,
    ServiceApplyOrigin origin = SERVICE_APPLY_ORIGIN_FOREGROUND,
    const unsigned int* draftEditsAtPick = nullptr);

// An explicit pick, from a hotkey, the tray or one that waited for a write.  An
// empty slot is refused before it can pin anything and hold automatic switching;
// false then, and whatever was due before the pick is still due.
// `draftEditsAtPick`: a pick that waited replaces only the input it was made over.
static bool ap_run_pick(HWND hwnd, int slot, ServiceApplyOrigin origin,
    const unsigned int* draftEditsAtPick = nullptr) {
    const bool releasesPin = g_apCtrl.mode == AP_MODE_MANUAL && g_apCtrl.pinnedSlot == slot;
    if (!releasesPin && !is_profile_slot_saved(g_app.configPath, slot)) {
        debug_log("auto-profile: pick of empty slot %d ignored\n", slot);
        set_profile_status_text("Profile %d is empty; nothing was changed.", slot);
        return false;
    }
    g_app.appLaunchEvaluationPending = false;  // the user decided by now
    ap_execute(hwnd, ap_on_hotkey(&g_apCtrl, slot), origin, draftEditsAtPick);
    update_tray_icon();
    return true;
}

static int ap_take_deferred_pick(ServiceApplyOrigin* origin) {
    const int slot = g_apPendingPickSlot;
    const ServiceApplyOrigin waited = (ServiceApplyOrigin)InterlockedExchange(
        &g_apPendingPickOrigin, SERVICE_APPLY_ORIGIN_UNSPECIFIED);
    g_apPendingPickSlot = 0;
    *origin = service_apply_origin_is_explicit(waited) ? waited : SERVICE_APPLY_ORIGIN_TRAY;
    return slot;
}

// Turning automatic switching on or off is the newer wish.
static void ap_drop_deferred_pick(const char* why) {
    ServiceApplyOrigin ignored = SERVICE_APPLY_ORIGIN_UNSPECIFIED;
    if (const int slot = ap_take_deferred_pick(&ignored))
        debug_log("auto-profile: dropped the waiting pick of slot %d (%s)\n", slot, why);
}

// Dispatch a controller action.  Recursion is bounded: RESUME_AUTO re-resolves
// and dispatches a follow-up action that is only ever ARM_DEBOUNCE or NONE.
// The typed origin keeps hotkey and tray actions distinct while both remain
// explicit user actions permitted to clear a sticky lockout after success.
static void ap_execute(HWND hwnd, AutoProfileAction a, ServiceApplyOrigin origin,
    const unsigned int* draftEditsAtPick) {
    switch (a.kind) {
        case AP_ACTION_ARM_DEBOUNCE:
            ap_arm_debounce(hwnd, a.delayMs);
            break;
        case AP_ACTION_APPLY_SLOT: {
            KillTimer(hwnd, AUTO_PROFILE_DEBOUNCE_TIMER_ID);
            ApApplyStart started = ap_do_apply_slot(a.slot, origin,
                draftEditsAtPick ? *draftEditsAtPick : g_app.guiDraftEdits);
            // While a write runs, its completion decides what is next; a pick
            // that waits for it stays where it is.
            if (started == AP_APPLY_QUEUED || started == AP_APPLY_SKIPPED) break;
            if (started == AP_APPLY_FAILED) ap_note_apply_failed(a.slot, "not started");
            // Latest-wins: the ~3s apply blocked the pump; re-check the current
            // foreground once and arm a follow-up switch if it moved on.
            int t = ap_resolve_current_target();
            AutoProfileAction re = ap_on_target_resolved(&g_apCtrl, t, ap_now_ms(), ap_suppressed());
            if (re.kind == AP_ACTION_ARM_DEBOUNCE) ap_arm_debounce(hwnd, re.delayMs);
            break;
        }
        case AP_ACTION_RESUME_AUTO: {
            int t = ap_resolve_current_target();
            AutoProfileAction re = ap_on_target_resolved(&g_apCtrl, t, ap_now_ms(), ap_suppressed());
            ap_execute(hwnd, re, SERVICE_APPLY_ORIGIN_FOREGROUND);
            break;
        }
        case AP_ACTION_NONE:
        default:
            break;
    }
}

static void auto_profile_on_mutation_completed(int slot,
    ServiceApplyOrigin origin, bool success, const char* result, bool draftReplaced) {
    bool manual = service_apply_origin_is_explicit(origin);
    g_apApplyInFlight = false;
    if (success) {
        gui_selected_slot_follow_editor(slot, draftReplaced, "auto-profile");
        sync_applied_profile_from_service_metadata();
        refresh_profile_controls_from_config();
        ap_on_applied(&g_apCtrl, slot, ap_now_ms());
        update_tray_icon();
        invalidate_main_window();
        debug_log("auto-profile: applied slot %d (%s)\n", slot,
            manual ? "manual" : "auto");
    } else {
        debug_log("auto-profile: apply slot %d FAILED: %s\n", slot,
            result && result[0] ? result : "unknown");
        ap_note_apply_failed(slot, "service reported failure");
    }

    ServiceApplyOrigin pendingOrigin = SERVICE_APPLY_ORIGIN_UNSPECIFIED;
    const unsigned int pendingEdits = g_apPendingPickEdits;
    const int pending = ap_take_deferred_pick(&pendingOrigin);
    // The same slot again still means something while automatic switching is on:
    // it pins an automatic switch, or releases the pin it just set.
    if (pending && (pending != slot || !success || g_apCtrl.autoEnabled)) {
        debug_log("auto-profile: draining deferred pick of slot %d\n", pending);
        if (ap_run_pick(g_app.hMainWnd, pending, pendingOrigin, &pendingEdits)) return;
    }
    const AutoProfileAction due = ap_on_idle(&g_apCtrl);
    if (due.kind != AP_ACTION_NONE) {
        debug_log("auto-profile: disabled during the write; returning to default slot %d\n", due.slot);
        ap_execute(g_app.hMainWnd, due, SERVICE_APPLY_ORIGIN_FOREGROUND);
        return;
    }
    int target = ap_resolve_current_target();
    AutoProfileAction next = ap_on_target_resolved(&g_apCtrl, target,
        ap_now_ms(), ap_suppressed());
    if (next.kind == AP_ACTION_ARM_DEBOUNCE)
        ap_arm_debounce(g_app.hMainWnd, next.delayMs);
}

static void auto_profile_on_mutation_superseded(int slot) {
    g_apApplyInFlight = false;
    // The user's newer operation replaces every wish that waited before it.
    ap_drop_deferred_pick("a newer operation");
    ap_on_apply_superseded(&g_apCtrl);
    debug_log("auto-profile: pending slot %d superseded before hardware dispatch\n",
        slot);
}

// ---- Event entry points ----------------------------------------------------

void auto_profile_on_foreground_changed(HWND hwnd) {
    if (!g_apInitialized) return;
    // One suppression snapshot per decision: the gate check and the controller
    // must not see different values within the same event.
    bool suppressed = ap_suppressed();
    if (!ap_controller_is_driving(&g_apCtrl, suppressed)) { ap_log_not_driving(suppressed); return; }
    int t = ap_resolve_current_target();
    ap_execute(hwnd, ap_on_target_resolved(&g_apCtrl, t, ap_now_ms(), suppressed));
}

void auto_profile_on_debounce_timer(HWND hwnd) {
    KillTimer(hwnd, AUTO_PROFILE_DEBOUNCE_TIMER_ID);
    if (!g_apInitialized) return;
    int t = ap_resolve_current_target();
    ap_execute(hwnd, ap_on_debounce_fire(&g_apCtrl, t, ap_now_ms(), ap_suppressed()));
}

void auto_profile_on_backstop_timer(HWND hwnd) {
    if (!g_apInitialized) return;
    bool suppressed = ap_suppressed();
    if (!ap_controller_is_driving(&g_apCtrl, suppressed)) { ap_log_not_driving(suppressed); return; }
    // Catches game exits and focus-optional presence changes that fired no
    // foreground event.  Feeds the resolver like a foreground change (arms the
    // debounce only when the target actually differs).
    int t = ap_resolve_current_target();
    ap_execute(hwnd, ap_on_target_resolved(&g_apCtrl, t, ap_now_ms(), suppressed));
}

void auto_profile_on_hotkey(HWND hwnd, int hotkeyId) {
    int slot = hotkeyId - AUTO_PROFILE_HOTKEY_ID_BASE;
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return;
    if (g_apApplyInFlight) {
        g_apPendingPickSlot = slot;
        g_apPendingPickEdits = g_app.guiDraftEdits;
        InterlockedExchange(&g_apPendingPickOrigin,
            SERVICE_APPLY_ORIGIN_HOTKEY);
        debug_log("auto-profile: deferred hotkey slot %d (apply in flight)\n", slot);
        return;
    }
    ap_run_pick(hwnd, slot, SERVICE_APPLY_ORIGIN_HOTKEY);
}

void auto_profile_pick_slot(HWND hwnd, int slot) {
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return;
    if (g_apApplyInFlight) {
        g_apPendingPickSlot = slot;
        g_apPendingPickEdits = g_app.guiDraftEdits;
        InterlockedExchange(&g_apPendingPickOrigin,
            SERVICE_APPLY_ORIGIN_TRAY);
        debug_log("auto-profile: deferred tray pick of slot %d (apply in flight)\n", slot);
        return;
    }
    ap_run_pick(hwnd, slot, SERVICE_APPLY_ORIGIN_TRAY);
}

// ---- WinEvent foreground hook ---------------------------------------------

static void CALLBACK ap_winevent_proc(HWINEVENTHOOK, DWORD event, HWND, LONG idObject,
                                      LONG idChild, DWORD, DWORD) {
    if (event != EVENT_SYSTEM_FOREGROUND) return;
    if (idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    if (g_app.hMainWnd) auto_profile_on_foreground_changed(g_app.hMainWnd);
}

static void ap_apply_runtime_state(HWND hwnd) {
    if (g_apConfig.enabled) {
        if (!g_apForegroundHook) {
            g_apForegroundHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
                nullptr, ap_winevent_proc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
            if (!g_apForegroundHook) {
                // Not fatal — the backstop tick still converges — but it must
                // never fail silently, because the symptom (switches only every
                // few seconds) looks like a rule problem.
                debug_log("auto-profile: SetWinEventHook FAILED (err=%lu); relying on the %d ms backstop only\n",
                    (unsigned long)GetLastError(), AUTO_PROFILE_BACKSTOP_INTERVAL_MS);
            }
        }
        if (!g_apBackstopRunning) {
            if (SetTimer(hwnd, AUTO_PROFILE_BACKSTOP_TIMER_ID, AUTO_PROFILE_BACKSTOP_INTERVAL_MS, nullptr)) {
                g_apBackstopRunning = true;
            } else {
                // Recording it as running would strand the flag: the next
                // reload would skip the retry that could still succeed.
                debug_log("auto-profile: backstop SetTimer FAILED (err=%lu)\n",
                    (unsigned long)GetLastError());
            }
        }
    } else {
        if (g_apForegroundHook) { UnhookWinEvent(g_apForegroundHook); g_apForegroundHook = nullptr; }
        if (g_apBackstopRunning) { KillTimer(hwnd, AUTO_PROFILE_BACKSTOP_TIMER_ID); g_apBackstopRunning = false; }
        KillTimer(hwnd, AUTO_PROFILE_DEBOUNCE_TIMER_ID);
    }
    debug_log_on_change("auto-profile: runtime state enabled=%d foregroundHook=%d backstop=%d\n",
        g_apConfig.enabled ? 1 : 0, g_apForegroundHook ? 1 : 0, g_apBackstopRunning ? 1 : 0);
}

// ---- Hotkeys ---------------------------------------------------------------

static void ap_load_hotkeys() {
    for (int s = 1; s <= CONFIG_NUM_SLOTS; s++) {
        g_apHotkeys[s].mods = 0;
        g_apHotkeys[s].vk = 0;
        char key[16] = {};
        StringCchPrintfA(key, sizeof(key), "slot%d", s);
        char val[64] = {};
        if (get_config_string(g_app.configPath, "hotkeys", key, "", val, sizeof(val)) && val[0]) {
            HotkeyBinding b = {};
            if (hotkey_parse(val, &b)) g_apHotkeys[s] = b;
            else debug_log("auto-profile: unparseable hotkey for slot %d: '%s'\n", s, val);
        }
    }
}

static void ap_unregister_hotkeys(HWND hwnd) {
    for (int s = 1; s <= CONFIG_NUM_SLOTS; s++) {
        if (g_apHotkeyRegistered[s]) {
            hotkey_unregister(hwnd, AUTO_PROFILE_HOTKEY_ID_BASE + s);
            g_apHotkeyRegistered[s] = false;
        }
    }
}

// While the dialog edits them, nothing may register them again.
static bool g_apHotkeysHeld = false;

static void ap_register_hotkeys(HWND hwnd) {
    // All old ones first: a combination that moves to another slot is free then.
    ap_unregister_hotkeys(hwnd);
    if (g_apHotkeysHeld) return;
    for (int s = 1; s <= CONFIG_NUM_SLOTS; s++) {
        if (g_apHotkeys[s].vk) {
            if (hotkey_register(hwnd, AUTO_PROFILE_HOTKEY_ID_BASE + s, &g_apHotkeys[s])) {
                g_apHotkeyRegistered[s] = true;
            } else {
                debug_log("auto-profile: hotkey for slot %d failed to register (already in use?)\n", s);
            }
        }
    }
}

// Windows hands a registered combination to the main window, never to the field
// that is meant to capture it.
void auto_profile_hold_hotkeys(HWND hwnd, bool hold) {
    if (!g_apInitialized) return;
    g_apHotkeysHeld = hold;
    ap_register_hotkeys(hwnd);
}

// ---- Lifecycle -------------------------------------------------------------

static void ap_converge_now(HWND hwnd) {
    if (!g_apConfig.enabled) return;
    int t = ap_resolve_current_target();
    ap_execute(hwnd, ap_on_target_resolved(&g_apCtrl, t, ap_now_ms(), ap_suppressed()));
}

void auto_profile_init(HWND hwnd) {
    if (g_apInitialized) return;
    HANDLE configMutex = nullptr;
    bool configLocked = enter_config_storage_lock(&configMutex);
    const bool loaded = configLocked && auto_profile_config_load(g_app.configPath, &g_apConfig);
    if (loaded) ap_load_hotkeys();
    if (configLocked) leave_config_storage_lock(configMutex);
    if (!loaded) {
        // A mixed-generation rules/hotkeys view could register a shortcut for
        // the wrong profile.  Initialization therefore fails closed to the
        // disabled defaults if the one coherent read transaction is unavailable.
        auto_profile_config_set_defaults(&g_apConfig);
        memset(g_apHotkeys, 0, sizeof(g_apHotkeys));
        debug_log("auto-profile: coherent config read unavailable during init (locked=%d); starting disabled\n",
            configLocked ? 1 : 0);
    }
    ap_controller_init(&g_apCtrl, &g_apConfig);
    ap_register_hotkeys(hwnd);
    ap_apply_runtime_state(hwnd);
    g_apInitialized = true;
    debug_log("auto-profile: init (enabled=%d rules=%d default_slot=%d debounce=%d cooldown=%d)\n",
              g_apConfig.enabled ? 1 : 0, g_apConfig.ruleCount, g_apConfig.defaultSlot,
              g_apConfig.switchDebounceMs, g_apConfig.minSwitchIntervalMs);
    // Do NOT converge here: auto_profile_init runs from the main window's
    // WM_CREATE, before entry.cpp finishes creating the child controls, so an
    // apply + populate_desired_into_gui now would touch not-yet-created controls.
    // The backstop timer (armed above when enabled) performs the first
    // convergence within ~3s, by which point the GUI is fully built and shown
    // (and, when visible, suppression correctly holds auto off anyway).
}

void auto_profile_shutdown(HWND hwnd) {
    if (!g_apInitialized) return;
    ap_unregister_hotkeys(hwnd);
    if (g_apForegroundHook) { UnhookWinEvent(g_apForegroundHook); g_apForegroundHook = nullptr; }
    if (g_apBackstopRunning) { KillTimer(hwnd, AUTO_PROFILE_BACKSTOP_TIMER_ID); g_apBackstopRunning = false; }
    KillTimer(hwnd, AUTO_PROFILE_DEBOUNCE_TIMER_ID);
    g_apInitialized = false;
}

void auto_profile_reload_config(HWND hwnd) {
    if (!g_apInitialized) { auto_profile_init(hwnd); return; }
    HANDLE configMutex = nullptr;
    bool configLocked = enter_config_storage_lock(&configMutex);
    if (!configLocked) {
        // Keep the last coherent runtime generation rather than partially
        // replacing it with defaults or independently-read hotkeys.
        debug_log("auto-profile: coherent config lock unavailable during reload; preserving current runtime generation\n");
        return;
    }
    AutoProfileConfig fresh = {};
    if (!auto_profile_config_load(g_app.configPath, &fresh)) {
        leave_config_storage_lock(configMutex);
        return;
    }
    if (fresh.enabled != g_apConfig.enabled) ap_drop_deferred_pick("automatic switching changed");
    g_apConfig = fresh;
    // The dialog's enable checkbox is the same master switch as the tray toggle
    // and must perform the same TRANSITION, not merely a value sync: a slot
    // picked from the tray/menu earlier could otherwise leave the controller
    // pinned, ap_controller_is_driving() false, and auto silently dead for the
    // rest of the session.  Disabling likewise reverts to the default slot here
    // instead of stranding whatever profile a rule last switched to.
    AutoProfileAction transition = ap_apply_config_change(&g_apCtrl, &g_apConfig);
    ap_load_hotkeys();
    leave_config_storage_lock(configMutex);
    ap_register_hotkeys(hwnd);
    ap_apply_runtime_state(hwnd);
    update_tray_icon();
    debug_log("auto-profile: config reloaded (enabled=%d rules=%d defaultSlot=%d mode=%s pinned=%d applied=%d transition=%d)\n",
              g_apConfig.enabled ? 1 : 0, g_apConfig.ruleCount, g_apConfig.defaultSlot,
              g_apCtrl.mode == AP_MODE_MANUAL ? "manual-pin" : "auto",
              g_apCtrl.pinnedSlot, g_apCtrl.appliedSlot, (int)transition.kind);
    if (transition.kind != AP_ACTION_NONE) {
        ap_execute(hwnd, transition, SERVICE_APPLY_ORIGIN_FOREGROUND);   // RESUME_AUTO re-resolves and converges itself
        return;
    }
    ap_converge_now(hwnd);
}

void auto_profile_on_card_replaced(HWND hwnd) {
    ap_drop_deferred_pick("another graphics card");
    g_apConfig.enabled = false;
    // From scratch: even the default slot belongs to the old card.
    ap_controller_init(&g_apCtrl, &g_apConfig);
    ap_apply_runtime_state(hwnd);
    update_tray_icon();
}

static void auto_profile_on_manual_write(int slot) {
    if (!g_apInitialized) return;
    ap_on_manual_write(&g_apCtrl, slot, ap_now_ms());
    debug_log("auto-profile: Apply or Reset from the window, slot=%d; switching %s\n", slot,
        !g_apCtrl.autoEnabled ? "is off" : g_apCtrl.mode == AP_MODE_MANUAL ? "paused" : "continues with a newer pick");
}

void auto_profile_toggle_enabled(HWND hwnd) {
    // Paused by a pick or by the window: the menu item says that it resumes.
    if (auto_profile_is_manual_pinned() && g_apCtrl.autoEnabled) {
        ap_drop_deferred_pick("automatic switching resumed");
        debug_log("auto-profile: resumed by user\n");
        ap_execute(hwnd, ap_resume_auto(&g_apCtrl), SERVICE_APPLY_ORIGIN_FOREGROUND);
        return;
    }
    // The switch changes one value of what the file holds now, not of what this
    // process read at its start.
    const bool newEnabled = !g_apConfig.enabled;
    AutoProfileConfig fresh = {};
    HANDLE configMutex = nullptr;
    const bool configLocked = enter_config_storage_lock(&configMutex);
    bool saved = configLocked && auto_profile_config_load(g_app.configPath, &fresh);
    fresh.enabled = newEnabled;
    saved = saved && auto_profile_config_save(g_app.configPath, &fresh);
    if (saved) ap_load_hotkeys();
    if (configLocked) leave_config_storage_lock(configMutex);
    if (!saved) {
        debug_log("auto-profile: failed to persist enabled=%d; runtime state unchanged\n",
            newEnabled ? 1 : 0);
        gc_message_box(hwnd, "Failed to save the auto-profile enabled state.",
            "Green Curve", MB_OK | MB_ICONERROR);
        return;
    }
    ap_drop_deferred_pick("automatic switching changed");
    g_apConfig = fresh;
    ap_register_hotkeys(hwnd);
    // Same single entry point as the configuration dialog, so both surfaces
    // share one definition of what enabling and disabling mean.
    AutoProfileAction a = ap_apply_config_change(&g_apCtrl, &g_apConfig);
    ap_apply_runtime_state(hwnd);   // install/remove hook + backstop for the new state
    ap_execute(hwnd, a, SERVICE_APPLY_ORIGIN_FOREGROUND);
    update_tray_icon();
    debug_log("auto-profile: %s by user\n", newEnabled ? "ENABLED" : "DISABLED");
}

// ---- Queries (for menu rendering) -----------------------------------------

bool auto_profile_is_enabled() { return g_apConfig.enabled; }
bool auto_profile_is_manual_pinned() { return g_apInitialized && g_apCtrl.mode == AP_MODE_MANUAL; }

// "Active" for the tray/menu tick = the last slot actually applied to the GPU
// (`[profiles] applied_slot`).  Every apply path (auto-switch, hotkey, manual
// Apply button, logon apply) writes this.  The combo-selection handler only
// writes "selected_slot" (for editing/saving) and must not affect the checkmark.
// The controller's own appliedSlot only tracks auto/hotkey applies, so it would
// miss a manual Apply or a fresh start — applied_slot is the consistent
// source of truth for "which profile is actually active on the GPU".
int auto_profile_active_slot() {
    int applied = get_config_int(g_app.configPath, "profiles", "applied_slot", 0);
    if (applied >= 1 && applied <= CONFIG_NUM_SLOTS) return applied;
    return 0;
}

