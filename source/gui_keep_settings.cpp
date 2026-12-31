// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#include "keep_settings_policy.h"

// The question after an Apply from the window.  What was active before is
// noted when Apply is pressed; the answer "no", or none in time, applies it
// again through the ordinary queue (or resets when nothing was active).

struct GuiKeepSettings {
    HWND hwnd = nullptr, bar = nullptr, text = nullptr, never = nullptr;
    HFONT heading = nullptr;
    ULONGLONG since = 0;
    bool refused = false, disabledOwner = false;
    int shownSeconds = -1;
    UiCheckboxState neverState = {};
    GuiProfileDialogBrushes brushes;
};
static GuiKeepSettings g_keepSettings;
static std::unique_ptr<DesiredSettings> g_keepSettingsBefore;
static ServiceProfileSource g_keepSettingsBeforeSource = SERVICE_PROFILE_SOURCE_NONE;
static int g_keepSettingsBeforeSlot = 0;
static GpuAdapterInfo g_keepSettingsGpu = {};
static bool g_keepSettingsReverting = false;
static std::unique_ptr<DesiredSettings> g_keepSettingsAsked;  // what the question is about
static unsigned int g_keepSettingsDraftEdits = 0;  // input typed after that Apply is newer than the way back
static ULONGLONG g_keepSettingsLateSince = 0;      // an Apply that still has to be asked about
static ULONGLONG g_keepSettingsLateReady = 0;      // since when the card is back for that
static ULONGLONG g_keepSettingsCloseSince = 0;     // Green Curve was told to close with an answer missing
static bool g_keepSettingsOwesOwner = false;       // the main window is still off, behind a message
enum { KEEP_DLG_HEADING = 100, KEEP_DLG_TEXT = 101, KEEP_DLG_BAR = 102, KEEP_DLG_KEEP = 103, KEEP_DLG_REVERT = 104,
       KEEP_DLG_NEVER = 105, KEEP_DLG_TIMER = 1 };

static bool gui_keep_settings_open() { return g_keepSettings.hwnd != nullptr; }

static bool gui_keep_settings_route_message(MSG& message) {
    return gui_profile_dialog_route(g_keepSettings.hwnd, message);
}

static bool gui_keep_settings_enabled() {
    return get_config_int(g_app.configPath, "ui", "confirm_apply", 1) != 0;
}

static void gui_keep_settings_set_enabled(bool enabled) {
    const bool saved = set_config_int(g_app.configPath, "ui", "confirm_apply", enabled ? 1 : 0);
    debug_log("keep settings: question enabled=%d saved=%d\n", enabled ? 1 : 0, saved ? 1 : 0);
}

// Called when Apply is pressed, before anything is sent.
static void gui_keep_settings_note_before() {
    g_keepSettingsLateSince = g_keepSettingsCloseSince = 0;
    g_keepSettingsBefore.reset(g_app.serviceActiveDesiredValid
        ? new DesiredSettings(g_app.serviceActiveDesired) : nullptr);
    g_keepSettingsBeforeSource = g_app.serviceActiveProfileSource;
    g_keepSettingsBeforeSlot = (int)g_app.serviceActiveProfileSlot;
    g_keepSettingsGpu = g_app.selectedGpu;
}

static void gui_keep_settings_close(const char* why) {
    if (!g_keepSettings.hwnd) return;
    debug_log("keep settings: %s after %llu ms\n", why, GetTickCount64() - g_keepSettings.since);
    DestroyWindow(g_keepSettings.hwnd);
}

// The way an update brings the settings back: absolute, with the slot they came
// from, which the service checks against its own record.  Null: a reset.
static std::unique_ptr<DesiredSettings> gui_keep_settings_way_back(ServiceProfileSource* source, int* slot) {
    g_app.loadedSharedSlot = 0;  // it named the settings that are taken back
    const ServiceWayBack back = service_way_back(g_keepSettingsBefore != nullptr, g_keepSettingsBeforeSource,
        g_keepSettingsBeforeSlot, CONFIG_NUM_SLOTS, restricted_to_shared_profiles());
    *source = back.source;
    *slot = back.slot;
    if (back.reset) return nullptr;
    auto desired = std::make_unique<DesiredSettings>(*g_keepSettingsBefore);
    desired_prepare_replacement_request(desired.get());
    return desired;
}

static void gui_keep_settings_revert() {
    char status[512] = {};
    ServiceProfileSource source;
    int slot;
    const auto desired = gui_keep_settings_way_back(&source, &slot);
    const bool queued = desired ? gui_mutation_queue_apply(desired.get(), true, SERVICE_APPLY_ORIGIN_GUI, source, slot,
            GUI_MUTATION_CONTEXT_MANUAL_APPLY, "keep settings: back", status, sizeof(status), 0, &g_keepSettingsDraftEdits)
        : gui_mutation_queue_reset(status, sizeof(status), GUI_MUTATION_CONTEXT_MANUAL_RESET, &g_keepSettingsDraftEdits);
    g_keepSettingsReverting = queued;
    debug_log("keep settings: going back source=%u slot=%d reset=%d queued=%d %s\n", (unsigned)g_keepSettingsBeforeSource,
        g_keepSettingsBeforeSlot, desired ? 0 : 1, queued ? 1 : 0, status);
    gui_keep_settings_close(queued ? "taken back" : "going back was refused");
    if (queued) set_profile_status_text("Going back to the settings from before...");
    else gc_message_box(g_app.hMainWnd, status, "Green Curve", MB_OK | MB_ICONWARNING);
}

// The fan does not count, the service may have taken it over meanwhile.
static bool gui_keep_settings_newer_active() {
    if (!g_keepSettingsAsked) return false;
    return keep_settings_newer(g_app.serviceActiveDesiredValid, g_app.serviceActiveDesiredValid &&
            keep_settings_worth_asking(g_keepSettingsAsked.get(), g_app.serviceActiveDesired, true, desired_settings_equal),
        g_app.serviceAutoRestoreLockoutReason != SERVICE_AUTO_RESTORE_LOCKOUT_NONE);
}

// The program was told to close, and what should go back cannot any more.
static bool gui_keep_settings_close_waited() {
    return g_keepSettingsCloseSince && !gui_mutation_queue_busy() && !gui_close_waits_for_card(
        g_app.backgroundServiceInstalled, GetTickCount64() - g_keepSettingsCloseSince);
}

static void gui_keep_settings_tick() {
    auto& d = g_keepSettings;
    // Another window that closed meanwhile switched the main window on again.
    if (g_app.hMainWnd && IsWindowEnabled(g_app.hMainWnd) && !gc_message_box_open()) {
        EnableWindow(g_app.hMainWnd, FALSE);
        d.disabledOwner = true;
    }
    const ULONGLONG elapsed = GetTickCount64() - d.since;
    const int seconds = d.refused ? 0 : keep_settings_seconds_left(elapsed);
    switch (keep_settings_step(seconds == 0, gui_gpu_identity_equal(&g_keepSettingsGpu, &g_app.selectedGpu),
            gui_service_model_ready(&g_app.guiServiceModel), gui_mutation_queue_busy(), gui_keep_settings_newer_active())) {
        case KEEP_SETTINGS_REVERT: gui_keep_settings_revert(); return;
        case KEEP_SETTINGS_DROP: gui_keep_settings_close("another card is selected or something newer applies"); return;
        case KEEP_SETTINGS_WAIT: break;
    }
    if (!seconds && gui_keep_settings_close_waited()) {
        gui_keep_settings_close("Green Curve closes, the card did not come back");
        return;
    }
    if (seconds != d.shownSeconds) {
        d.shownSeconds = seconds;
        char text[160] = {};
        if (!seconds) StringCchCopyA(text, ARRAY_COUNT(text), "Waiting for the graphics card to go back...");
        else StringCchPrintfA(text, ARRAY_COUNT(text), g_keepSettingsBefore
            ? (seconds == 1 ? "Without an answer, the settings from before apply again in %d second."
                            : "Without an answer, the settings from before apply again in %d seconds.")
            : (seconds == 1 ? "Without an answer, the card returns to its default values in %d second."
                            : "Without an answer, the card returns to its default values in %d seconds."), seconds);
        gui_profile_dialog_set_text(d.text, text);
    }
    InvalidateRect(d.bar, nullptr, FALSE);
}

static void gui_keep_settings_draw_bar(const DRAWITEMSTRUCT* dis) {
    const ULONGLONG total = KEEP_SETTINGS_SECONDS * 1000ull, elapsed = GetTickCount64() - g_keepSettings.since;
    const ULONGLONG left = g_keepSettings.refused || elapsed >= total ? 0 : total - elapsed;
    RECT rc = dis->rcItem;
    HBRUSH background = CreateSolidBrush(COL_BG);
    FillRect(dis->hDC, &rc, background);
    DeleteObject(background);
    const int width = (int)((rc.right - rc.left) * left / total), round = rc.bottom - rc.top;
    HGDIOBJ pen = SelectObject(dis->hDC, GetStockObject(NULL_PEN));
    for (int part = 0; part < 2; ++part) {
        const int w = part ? width : rc.right - rc.left;
        if (w < round) continue;
        HBRUSH fill = CreateSolidBrush(part ? COL_PENDING : COL_INPUT);
        HGDIOBJ old = SelectObject(dis->hDC, fill);
        RoundRect(dis->hDC, rc.left, rc.top, rc.left + w + 1, rc.bottom + 1, round, round);
        SelectObject(dis->hDC, old);
        DeleteObject(fill);
    }
    SelectObject(dis->hDC, pen);
}

static void gui_keep_settings_return_owner() {
    if (!g_keepSettingsOwesOwner || gc_message_box_open() || g_keepSettings.hwnd) return;
    g_keepSettingsOwesOwner = false;
    gui_profile_dialog_restore_owner();
}

static LRESULT CALLBACK gui_keep_settings_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto& d = g_keepSettings;
    switch (msg) {
        case WM_TIMER: gui_keep_settings_tick(); return 0;
        case WM_COMMAND:
            if (LOWORD(wParam) == KEEP_DLG_NEVER) {
                ui_checkbox_state_toggle(&d.neverState);
                InvalidateRect(d.never, nullptr, FALSE);
                return 0;
            }
            if (LOWORD(wParam) == KEEP_DLG_KEEP) {
                if (ui_checkbox_state_get(&d.neverState)) gui_keep_settings_set_enabled(false);
                gui_keep_settings_close("kept");
                return 0;
            }
            if (LOWORD(wParam) != KEEP_DLG_REVERT && LOWORD(wParam) != IDCANCEL) break;
            [[fallthrough]];
        case WM_CLOSE:
            d.refused = true;
            gui_keep_settings_tick();
            return 0;
        case WM_DRAWITEM: {
            const auto* dis = (const DRAWITEMSTRUCT*)lParam;
            if (!dis) return TRUE;
            if (dis->CtlID == KEEP_DLG_BAR) gui_keep_settings_draw_bar(dis);
            else if (dis->CtlID == KEEP_DLG_NEVER) draw_themed_checkbox_control(dis, ui_checkbox_state_get(&d.neverState), true);
            else draw_themed_button(dis);
            return TRUE;
        }
        case WM_CTLCOLORSTATIC: case WM_CTLCOLORBTN:
            return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam, true);
        case WM_ERASEBKGND: gui_profile_dialog_paint_background(hwnd, (HDC)wParam); return 1;
        case WM_THEMECHANGED: case WM_SETTINGCHANGE: apply_system_titlebar_theme(hwnd); allow_dark_mode_for_window(hwnd); break;
        case WM_DESTROY: {
            KillTimer(hwnd, KEEP_DLG_TIMER);
            gui_profile_dialog_release(d.brushes);
            if (d.heading) DeleteObject(d.heading);
            // A message that opened meanwhile found the main window off and
            // leaves it off: then it goes on after that message.
            g_keepSettingsOwesOwner = d.disabledOwner;
            d = GuiKeepSettings{};
            gui_keep_settings_return_owner();
            // A warning about the same Apply waited for the answer.
            if (g_app.hMainWnd) PostMessageW(g_app.hMainWnd, APP_WM_OPERATION_DROPPED, 0, 0);
            return 0;
        }
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void gui_keep_settings_ask() {
    auto& d = g_keepSettings;
    d.since = GetTickCount64();
    // One limit for the whole close, or asking and going back could take turns for ever.
    if (!g_guiCloseWhenIdle) g_keepSettingsCloseSince = 0;
    else if (!g_keepSettingsCloseSince) g_keepSettingsCloseSince = d.since;
    g_keepSettingsAsked.reset(new DesiredSettings(g_app.serviceActiveDesired));
    d.disabledOwner = g_app.hMainWnd && IsWindowEnabled(g_app.hMainWnd);
    d.hwnd = gui_profile_dialog_create(L"GreenCurveKeepSettingsDialog", "Keep these settings?", gui_keep_settings_proc, 440, 204);
    if (!d.hwnd) {
        debug_log("keep settings: the question could not be shown, error=%lu\n", GetLastError());
        return;
    }
    HWND heading = gui_profile_dialog_label(d.hwnd, "Is everything working normally?", KEEP_DLG_HEADING);
    d.text = gui_profile_dialog_label(d.hwnd, "", KEEP_DLG_TEXT);
    d.bar = gui_profile_dialog_label(d.hwnd, "", KEEP_DLG_BAR, SS_OWNERDRAW);
    HWND keep = gui_profile_dialog_button(d.hwnd, "Keep", KEEP_DLG_KEEP);
    HWND revert = gui_profile_dialog_button(d.hwnd, "Take back", KEEP_DLG_REVERT);
    d.never = gui_profile_dialog_button(d.hwnd, "Do not ask again", KEEP_DLG_NEVER);
    gui_profile_dialog_place(heading, 20, 16, 400, 24);
    gui_profile_dialog_place(d.text, 20, 46, 400, 38);
    gui_profile_dialog_place(d.bar, 20, 90, 400, 8);
    gui_profile_dialog_place(keep, 20, 114, 130, 30);
    gui_profile_dialog_place(revert, 160, 114, 130, 30);
    gui_profile_dialog_place(d.never, 20, 162, 200, 20);
    gui_keep_settings_tick();
    if (!d.hwnd) return;
    // "Take back" has the focus: a blind Enter on a broken picture must not keep it.
    gui_profile_dialog_show(d.hwnd, revert);
    LOGFONTW font = {};
    if (GetObjectW(get_ui_font(), sizeof(font), &font)) {
        font.lfWeight = FW_SEMIBOLD;
        font.lfHeight = font.lfHeight * 5 / 4;
        d.heading = CreateFontIndirectW(&font);
        if (d.heading) SendMessageW(heading, WM_SETFONT, (WPARAM)d.heading, TRUE);
    }
    fit_themed_checkbox_to_label(d.never);
    SetTimer(d.hwnd, KEEP_DLG_TIMER, 200, nullptr);
    debug_log("keep settings: asked, before=%d source=%u slot=%d\n", g_keepSettingsBefore ? 1 : 0,
        (unsigned)g_keepSettingsBeforeSource, g_keepSettingsBeforeSlot);
}

static bool gui_keep_settings_worth() {
    if (!gui_keep_settings_enabled() || !g_app.serviceActiveDesiredValid ||
        !gui_gpu_identity_equal(&g_keepSettingsGpu, &g_app.selectedGpu)) return false;
    const bool tunes = (service_desired_mutation_domains(&g_app.serviceActiveDesired) &
        ~(gc_u32)(SERVICE_MUTATION_DOMAIN_FAN | SERVICE_MUTATION_DOMAIN_RESET_BASELINE)) != 0;
    return keep_settings_worth_asking(g_keepSettingsBefore.get(), g_app.serviceActiveDesired, tunes, desired_settings_equal);
}

static bool gui_keep_settings_ask_if_worth() {
    if (!gui_keep_settings_worth()) return false;
    gui_keep_settings_ask();
    return true;
}

// Every finished write passes here once.  Returns true for the way back.
// written: the card has the settings even if this window could not take the
// result over.  Closing the program waits for the answer.
static bool gui_keep_settings_on_write(const GuiMutationWork& work, bool successForUi, bool written, bool unknown, bool contextLost) {
    const bool wayBack = g_keepSettingsReverting && work.context != GUI_MUTATION_CONTEXT_AUTO_PROFILE;
    if (wayBack) g_keepSettingsReverting = false;
    // A newer pick beside the clock is an answer of its own.
    if (successForUi) {
        gui_keep_settings_close("a newer write finished");
        g_keepSettingsLateSince = 0;
    }
    if (successForUi && gui_mutation_queue_holds(GUI_MUTATION_CONTEXT_MANUAL_APPLY)) {
        // An Apply waited behind this write: "before" is what this one set.
        gui_keep_settings_note_before();
        debug_log("keep settings: the waiting Apply goes back to what was just written\n");
        return wayBack;
    }
    if (work.context != GUI_MUTATION_CONTEXT_MANUAL_APPLY && !wayBack) return false;
    if (!wayBack) g_keepSettingsDraftEdits = work.draftEdits;
    if (keep_settings_ask_later(successForUi, written, unknown, wayBack && contextLost)) {
        g_keepSettingsLateSince = GetTickCount64();
        g_keepSettingsLateReady = 0;
        if (g_guiCloseWhenIdle && !g_keepSettingsCloseSince) g_keepSettingsCloseSince = g_keepSettingsLateSince;
        debug_log("keep settings: asked once the state is read again, written=%d unknown=%d way back=%d\n",
            written ? 1 : 0, unknown ? 1 : 0, wayBack ? 1 : 0);
    }
    if (!wayBack && successForUi) (void)gui_keep_settings_ask_if_worth();
    return wayBack;
}

// From the poll tick, also behind a message: nobody may be able to read it.
static void gui_keep_settings_ask_late() {
    if (!g_keepSettingsLateSince || g_keepSettings.hwnd || gui_mutation_queue_busy()) return;
    const ULONGLONG now = GetTickCount64();
    const bool ready = gui_service_model_ready(&g_app.guiServiceModel);
    if (!ready) g_keepSettingsLateReady = 0;
    else if (!g_keepSettingsLateReady) g_keepSettingsLateReady = now;
    if (!keep_settings_late_over(now - g_keepSettingsLateSince, ready, now - g_keepSettingsLateReady) &&
        !gui_keep_settings_close_waited() && !(ready && gui_keep_settings_ask_if_worth())) return;
    debug_log("keep settings: the late question is settled, asked=%d ready=%d\n", g_keepSettings.hwnd ? 1 : 0, ready ? 1 : 0);
    g_keepSettingsLateSince = 0;
    // Closing may have waited for this.
    if (g_app.hMainWnd) PostMessageW(g_app.hMainWnd, APP_WM_OPERATION_DROPPED, 0, 0);
}
static bool gui_keep_settings_late() { return g_keepSettingsLateSince != 0; }

// Windows signs the user out with the question open: no answer means no.  The
// queue would not run any more, so the request is sent from here.
static void gui_keep_settings_on_session_end() {
    if ((!g_keepSettings.hwnd && !g_keepSettingsLateSince) || gui_mutation_queue_busy() ||
        !gui_service_model_ready(&g_app.guiServiceModel) || !gui_gpu_identity_equal(&g_keepSettingsGpu, &g_app.selectedGpu) ||
        (g_keepSettings.hwnd ? gui_keep_settings_newer_active() : !gui_keep_settings_worth())) return;
    char result[512] = {};
    ServiceProfileSource source;
    int slot;
    const auto desired = gui_keep_settings_way_back(&source, &slot);
    auto request = std::make_unique<ServiceRequest>();
    auto response = std::make_unique<ServiceResponse>();
    const bool built = (desired ? service_client_build_apply_request(desired.get(), "keep settings: sign-out", true, SERVICE_APPLY_ORIGIN_GUI,
            source, slot, request.get(), result, sizeof(result))
        : service_client_build_reset_request(request.get(), result, sizeof(result))) &&
        gui_mutation_stamp_request(request.get(), result, sizeof(result));
    const bool done = built && service_client_execute_mutation_request(request.get(), response.get(), result, sizeof(result));
    debug_log("keep settings: signed out without an answer, went back=%d %s\n", done ? 1 : 0, result);
}

// Closing Green Curve with the question open is no answer either.  True: closing
// waits until the card can go back, or until it is clear that it cannot.
static bool gui_keep_settings_blocks_close() {
    if (!g_keepSettings.hwnd && !g_keepSettingsLateSince) return false;
    if (!g_keepSettingsCloseSince) g_keepSettingsCloseSince = GetTickCount64();
    if (g_keepSettings.hwnd) {
        g_keepSettings.refused = true;
        gui_keep_settings_tick();
    } else {
        gui_keep_settings_ask_late();
    }
    return g_keepSettings.hwnd || g_keepSettingsLateSince;
}
