// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#include "new_card_policy.h"
#include "module_version_win32.h"

// The window for a card this version does not know, its write test and report.
// Everything shown comes from the state the service reports; the write test
// goes through the ordinary queue and is taken back in its completion.

struct GuiNewCard {
    HWND hwnd = nullptr, status[5] = {}, note = nullptr, start = nullptr, report = nullptr, later = nullptr;
    HFONT heading = nullptr;
    GuiProfileDialogBrushes brushes;
};
static GuiNewCard g_newCard;
static NewCardWriteTest g_newCardTest = NEW_CARD_TEST_NONE;
static NewCardWriteTest g_newCardResult = NEW_CARD_TEST_NONE;  // told once everything is restored
static int g_newCardPoint = -1, g_newCardBeforeMhz = 0, g_newCardBeforeOffsetKhz = 0;
static bool g_newCardRestoreSent = false, g_newCardRestoreRepeated = false;
static ULONGLONG g_newCardRestoringSince = 0;
static std::unique_ptr<DesiredSettings> g_newCardBefore;
static ServiceProfileSource g_newCardBeforeSource = SERVICE_PROFILE_SOURCE_NONE;
static int g_newCardBeforeSlot = 0;
static GpuAdapterInfo g_newCardGpu = {};
enum { NEW_CARD_HEADING = 100, NEW_CARD_INTRO = 101, NEW_CARD_NOTE = 102, NEW_CARD_START = 103, NEW_CARD_REPORT = 104,
       NEW_CARD_LATER = 105, NEW_CARD_MARK = 120, NEW_CARD_NAME = 130, NEW_CARD_STATUS = 140 };

static bool gui_new_card_running() {
    return g_newCardTest == NEW_CARD_TEST_WRITING || g_newCardTest == NEW_CARD_TEST_RESTORING;
}

static NewCardFacts gui_new_card_facts() {
    NewCardFacts facts;
    new_card_judge_curve(g_app.curve, VF_NUM_POINTS, &facts);
    const gc_u32 clocks = SERVICE_SENSOR_GRAPHICS_CLOCK | SERVICE_SENSOR_MEMORY_CLOCK;
    facts.clocks = (g_app.liveSensors.validMask & clocks) == clocks;
    facts.powerAndTemperature = g_app.gpuTemperatureValid && (g_app.liveSensors.validMask & SERVICE_SENSOR_POWER_DRAW) != 0;
    facts.fans = g_app.fanSupported && g_app.fanCount > 0;
    facts.fanCount = (int)g_app.fanCount;
    facts.fanMinPct = (int)g_app.fanMinPct;
    facts.fanMaxPct = (int)g_app.fanMaxPct;
    return facts;
}

// The test puts back what Green Curve set.  Settings of another tool are not
// known to the service, so they would be lost.
static bool gui_new_card_foreign_settings() {
    unsigned changed = g_app.gpuClockOffsetkHz != 0 ? SERVICE_MUTATION_DOMAIN_GPU_OFFSET : 0u;
    for (int i = 0; i < VF_NUM_POINTS; ++i) if (g_app.freqOffsets[i] != 0) changed |= SERVICE_MUTATION_DOMAIN_VF_CURVE;
    if (g_app.memClockOffsetkHz != 0) changed |= SERVICE_MUTATION_DOMAIN_MEM_OFFSET;
    if (g_app.powerLimitPct > 0 && g_app.powerLimitPct != 100) changed |= SERVICE_MUTATION_DOMAIN_POWER;
    if (g_app.fanSupported && g_app.fanCount > 0 && !g_app.fanIsAuto && g_app.serviceControlState.fanPolicyReadbackValid)
        changed |= SERVICE_MUTATION_DOMAIN_FAN;
    if ((g_app.xbarFreqReadbackValid && g_app.xbarFreqOffsetKhz != 0) || (g_app.xbarMsvddReadbackValid && g_app.xbarMsvddOffsetUv != 0))
        changed |= SERVICE_MUTATION_DOMAIN_XBAR;
    if (g_app.sysClkFreqReadbackValid && g_app.sysClkFreqOffsetKhz != 0) changed |= SERVICE_MUTATION_DOMAIN_SYS_CLK;
    if (g_app.videoClkFreqReadbackValid && g_app.videoClkFreqOffsetKhz != 0) changed |= SERVICE_MUTATION_DOMAIN_VIDEO_CLK;
    const unsigned owned = g_app.serviceActiveDesiredValid ? service_desired_mutation_domains(&g_app.serviceActiveDesired) : 0u;
    const bool foreign = new_card_foreign_settings(changed, owned);
    debug_log_on_change("new card: areas changed=0x%X set by Green Curve=0x%X foreign=%d\n", changed, owned, foreign ? 1 : 0);
    return foreign;
}

// The settings that apply now still hold the value of the test.
static bool gui_new_card_test_value_active() {
    if (g_newCardPoint < 0) return false;
    const DesiredSettings& active = g_app.serviceActiveDesired;
    return (g_app.serviceActiveDesiredValid &&
        active.hasCurvePoint[g_newCardPoint] && (int)active.curvePointMHz[g_newCardPoint] == g_newCardBeforeMhz - NEW_CARD_TEST_STEP_MHZ &&
        !(g_newCardBefore && g_newCardBefore->hasCurvePoint[g_newCardPoint] &&
          g_newCardBefore->curvePointMHz[g_newCardPoint] == active.curvePointMHz[g_newCardPoint]));
}

// After a restore that failed, the card itself counts too.
static bool gui_new_card_test_value_stays() {
    return g_newCardPoint >= 0 && (g_app.freqOffsets[g_newCardPoint] != g_newCardBeforeOffsetKhz || gui_new_card_test_value_active());
}

// The restore waits for a card or a service that may not come back.
static bool gui_new_card_may_give_up(bool closing) {
    return g_newCardTest == NEW_CARD_TEST_RESTORING && !g_newCardRestoreSent && !gui_mutation_queue_busy() &&
        new_card_give_up(gui_close_waits_for_card(g_app.backgroundServiceInstalled, GetTickCount64() - g_newCardRestoringSince),
            g_newCardRestoreRepeated, gui_service_model_ready(&g_app.guiServiceModel), closing);
}

static void gui_new_card_begin_restoring() {
    g_newCardTest = NEW_CARD_TEST_RESTORING;
    g_newCardRestoreSent = g_newCardRestoreRepeated = false;
    g_newCardRestoringSince = GetTickCount64();
}

static void gui_new_card_refresh() {
    auto& d = g_newCard;
    if (!d.hwnd) return;
    const NewCardFacts facts = gui_new_card_facts();
    char curve[64] = {}, fans[64] = {};
    StringCchPrintfA(curve, ARRAY_COUNT(curve), facts.curvePlausible ? "%d points, looks right" : "%d points, looks wrong", facts.points);
    StringCchPrintfA(fans, ARRAY_COUNT(fans), "Range %d to %d%%", facts.fanMinPct, facts.fanMaxPct);
    const char* write = g_newCardTest == NEW_CARD_TEST_NONE ? "not tested yet"
        : gui_new_card_running() ? "test is running..."
        : g_newCardTest == NEW_CARD_TEST_PASSED ? "works"
        : g_newCardTest == NEW_CARD_TEST_NOT_ARRIVED ? "the change did not arrive"
        : g_newCardTest == NEW_CARD_TEST_REFUSED ? "refused" : "not restored, please use Reset";
    const char* texts[5] = { curve, facts.clocks ? "looks right" : "missing",
        facts.powerAndTemperature ? "looks right" : "missing", facts.fans ? fans : "missing", write };
    for (int i = 0; i < 5; ++i) gui_set_window_text_if_changed(d.status[i], texts[i]);
    const bool foreign = gui_new_card_foreign_settings(), restricted = restricted_to_shared_profiles();
    gui_set_window_text_if_changed(d.note,
        !facts.curvePlausible ? "The curve does not look right, so the write test is not offered. A report helps to add this card."
        : restricted ? "Your administrator restricts this PC to shared profiles, so the write test is not offered."
        : foreign ? "Another tool has changed this card. Press Reset in the main window first, then the write test can put everything back."
        : g_newCardTest == NEW_CARD_TEST_PASSED ? "Changes arrive on this card. Green Curve remembers that on this PC."
        : "The write test lowers one point by 15 MHz, reads it back and restores everything at once.");
    gui_set_window_enabled_if_changed(d.start, facts.curvePlausible && !foreign && !restricted && !gui_new_card_running() &&
        g_newCardTest != NEW_CARD_TEST_PASSED && gui_service_model_ready(&g_app.guiServiceModel) && !g_app.applyInFlight);
    gui_set_window_enabled_if_changed(d.report, !gui_new_card_running());
    gui_set_window_enabled_if_changed(d.later, !gui_new_card_running() || gui_new_card_may_give_up(true));
    gui_set_window_text_if_changed(d.later, g_newCardTest == NEW_CARD_TEST_NONE || gui_new_card_running() ? "Later" : "Close");
    for (int i = 0; i < 5; ++i) InvalidateRect(GetDlgItem(d.hwnd, NEW_CARD_MARK + i), nullptr, FALSE);
}

static void gui_new_card_finish(NewCardWriteTest result) {
    g_newCardTest = result;
    // Also remembered when it failed: the window stays in the Profiles menu.
    const std::string key = new_card_key(g_newCardGpu.deviceId, g_newCardGpu.subSystemId);
    const bool saved = set_config_int(g_app.configPath, "tested_cards", key.c_str(), result == NEW_CARD_TEST_PASSED ? 1 : 2);
    debug_log("new card: write test finished result=%d (%s) card=%s saved=%d\n", (int)result,
        new_card_test_report_text(result), key.c_str(), saved ? 1 : 0);
    g_newCardBefore.reset();
    gui_new_card_refresh();
    // Closing Green Curve may have waited for this.
    if (g_app.hMainWnd) PostMessageW(g_app.hMainWnd, APP_WM_OPERATION_DROPPED, 0, 0);
}

static void gui_new_card_start_test() {
    // Behind another write, "before" would be what that write is replacing.
    if (restricted_to_shared_profiles() || gui_new_card_running() || g_app.applyInFlight || gui_mutation_queue_busy() ||
        !gui_service_model_ready(&g_app.guiServiceModel) || gui_new_card_foreign_settings()) return;
    const int point = new_card_test_point(g_app.curve, VF_NUM_POINTS);
    if (point < 0) {
        debug_log("new card: no curve point can be lowered by one step\n");
        return;
    }
    g_newCardGpu = g_app.selectedGpu;
    g_newCardPoint = point;
    g_newCardBeforeMhz = (int)(g_app.curve[point].freq_kHz / 1000u);
    g_newCardBeforeOffsetKhz = g_app.freqOffsets[point];
    g_newCardRestoreSent = false;
    g_newCardBefore.reset(g_app.serviceActiveDesiredValid ? new DesiredSettings(g_app.serviceActiveDesired) : nullptr);
    g_newCardBeforeSource = g_app.serviceActiveProfileSource;
    g_newCardBeforeSlot = (int)g_app.serviceActiveProfileSlot;
    auto desired = std::make_unique<DesiredSettings>();
    initialize_desired_settings_defaults(desired.get());
    desired->hasCurvePoint[point] = 1;
    desired->curvePointMHz[point] = (unsigned)(g_newCardBeforeMhz - NEW_CARD_TEST_STEP_MHZ);
    char status[512] = {};
    const bool queued = gui_mutation_queue_apply(desired.get(), true, SERVICE_APPLY_ORIGIN_GUI, SERVICE_PROFILE_SOURCE_AD_HOC, 0,
        GUI_MUTATION_CONTEXT_NEW_CARD_TEST, "new card write test", status, sizeof(status));
    debug_log("new card: write test point=%d %d MHz -> %d MHz queued=%d %s\n", point, g_newCardBeforeMhz,
        g_newCardBeforeMhz - NEW_CARD_TEST_STEP_MHZ, queued ? 1 : 0, status);
    g_newCardTest = queued ? NEW_CARD_TEST_WRITING : NEW_CARD_TEST_REFUSED;
    gui_new_card_refresh();
}

static bool gui_new_card_send_restore() {
    char status[512] = {};
    bool queued = false;
    const ServiceWayBack back = service_way_back(g_newCardBefore != nullptr, g_newCardBeforeSource, g_newCardBeforeSlot,
        CONFIG_NUM_SLOTS, restricted_to_shared_profiles());
    if (back.reset) {
        queued = gui_mutation_queue_reset(status, sizeof(status), GUI_MUTATION_CONTEXT_NEW_CARD_TEST);
    } else {
        desired_prepare_replacement_request(g_newCardBefore.get());
        // Names the profile from before, not the one that is loaded in the editor.
        const int loaded = g_app.loadedSharedSlot;
        g_app.loadedSharedSlot = 0;
        queued = gui_mutation_queue_apply(g_newCardBefore.get(), true, SERVICE_APPLY_ORIGIN_GUI,
            back.source, back.slot,
            GUI_MUTATION_CONTEXT_NEW_CARD_TEST, "new card restore", status, sizeof(status));
        g_app.loadedSharedSlot = loaded;
    }
    debug_log("new card: restore queued=%d reset=%d %s\n", queued ? 1 : 0, back.reset ? 1 : 0, status);
    return queued;
}

// The windows must still close when nothing can be restored.
static bool gui_new_card_blocks_close(bool closing = true) {
    if (gui_new_card_may_give_up(closing)) {
        debug_log("new card: the restore is given up, closing=%d after %llu ms\n", closing ? 1 : 0,
            GetTickCount64() - g_newCardRestoringSince);
        gui_new_card_finish(NEW_CARD_TEST_NOT_RESTORED);
    }
    return gui_new_card_running();
}

// ownWrite: called from the completion of the test's own write, which still
// counts as active.  Otherwise from the timer, for a restore that had to wait.
static void gui_new_card_try_restore(bool ownWrite) {
    if (g_newCardTest != NEW_CARD_TEST_RESTORING || g_newCardRestoreSent) return;
    if (!ownWrite && !gui_new_card_blocks_close(g_guiCloseWhenIdle)) return;
    switch (new_card_next(gui_gpu_identity_equal(&g_newCardGpu, &g_app.selectedGpu),
            ownWrite ? gui_mutation_queue_has_pending() : gui_mutation_queue_busy(), gui_service_model_ready(&g_app.guiServiceModel))) {
        case NEW_CARD_NEXT_WAIT: return;
        case NEW_CARD_NEXT_RESTORE:
            g_newCardRestoreSent = gui_new_card_send_restore();
            if (!g_newCardRestoreSent) gui_new_card_finish(NEW_CARD_TEST_NOT_RESTORED);
            return;
        case NEW_CARD_NEXT_LOST:
            debug_log("new card: another card is selected, nothing is written to it\n");
            gui_new_card_finish(NEW_CARD_TEST_NOT_RESTORED);
            return;
    }
}

// The completion of either half.  Called before the queue moves on, so closing
// the program waits for the restore too.  True: the settings before apply again.
// contextLost: it was not sent, or the card or the service restarted meanwhile.
static bool gui_new_card_on_write(const GuiMutationWork& work, bool succeeded, bool contextLost, const char* result) {
    if (work.context != GUI_MUTATION_CONTEXT_NEW_CARD_TEST) {
        // A newer choice ran between the test and its restore.
        if (succeeded && g_newCardTest == NEW_CARD_TEST_RESTORING && !g_newCardRestoreSent) {
            debug_log("new card: a newer operation replaced the test value\n");
            gui_new_card_finish(gui_new_card_test_value_active() && work.kind != GUI_MUTATION_RESET ? NEW_CARD_TEST_NOT_RESTORED : g_newCardResult);
        }
        return false;
    }
    if (g_newCardTest == NEW_CARD_TEST_WRITING) {
        const int after = (int)(g_app.curve[g_newCardPoint].freq_kHz / 1000u);
        g_newCardResult = !succeeded ? NEW_CARD_TEST_REFUSED
            : new_card_test_arrived(g_newCardBeforeMhz, after, g_newCardBeforeOffsetKhz, g_app.freqOffsets[g_newCardPoint])
                ? NEW_CARD_TEST_PASSED : NEW_CARD_TEST_NOT_ARRIVED;
        debug_log("new card: read back point=%d clock=%d->%d MHz offset=%d->%d kHz success=%d %s\n", g_newCardPoint, g_newCardBeforeMhz,
            after, g_newCardBeforeOffsetKhz, g_app.freqOffsets[g_newCardPoint], succeeded ? 1 : 0, result);
        // Also after a refused write: a part of it may have arrived.
        gui_new_card_begin_restoring();
        gui_new_card_try_restore(true);
        gui_new_card_refresh();
        return false;
    }
    if (g_newCardTest != NEW_CARD_TEST_RESTORING) return false;
    switch (new_card_restored(succeeded, contextLost, gui_new_card_test_value_stays())) {
        case NEW_CARD_RESTORED: gui_new_card_finish(g_newCardResult); break;
        case NEW_CARD_RESTORE_FAILED: gui_new_card_finish(NEW_CARD_TEST_NOT_RESTORED); break;
        case NEW_CARD_RESTORE_AGAIN:
            debug_log("new card: the restore did not reach the card, it is sent again: %s\n", result);
            g_newCardRestoreSent = false;
            g_newCardRestoreRepeated = true;
            break;
    }
    return succeeded;
}

// A write of the test left the queue without being sent; the timer goes on.
static void gui_new_card_on_superseded() {
    if (g_newCardTest == NEW_CARD_TEST_WRITING) g_newCardResult = NEW_CARD_TEST_REFUSED;
    if (gui_new_card_running()) gui_new_card_begin_restoring();
}

static std::string gui_new_card_report() {
    NewCardReport report = {};
    report.appVersion = APP_VERSION;
    report.cardName = g_app.selectedGpu.name[0] ? g_app.selectedGpu.name : g_app.gpuName;
    report.deviceId = g_app.selectedGpu.deviceId;
    report.revisionId = g_app.selectedGpu.pciRevisionId;
    report.architecture = g_app.gpuArchitecture;
    DWORD ms = 0, ls = 0;
    WCHAR path[MAX_PATH] = {};
    const UINT length = GetSystemDirectoryW(path, ARRAY_COUNT(path));
    if (length && length < ARRAY_COUNT(path) && SUCCEEDED(StringCchCatW(path, ARRAY_COUNT(path), L"\\nvapi64.dll")))
        (void)service_get_file_version(path, &ms, &ls);
    report.driver = new_card_driver_text(ms, ls);
    DWORD build = 0;
    char buildText[16] = {};
    DWORD size = sizeof(buildText);
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", "CurrentBuildNumber",
            RRF_RT_REG_SZ, nullptr, buildText, &size) == ERROR_SUCCESS) build = (DWORD)strtoul(buildText, nullptr, 10);
    report.windows = std::string(build >= 22000 ? "Windows 11" : "Windows 10") + " (" + std::to_string(build) + ")";
    report.facts = gui_new_card_facts();
    report.test = g_newCardTest;
    return new_card_report_text(report);
}

#include "gui_new_card_report.cpp"

static void gui_new_card_draw_mark(const DRAWITEMSTRUCT* dis) {
    const int row = (int)dis->CtlID - NEW_CARD_MARK;
    const NewCardFacts facts = gui_new_card_facts();
    const bool good[5] = { facts.curvePlausible, facts.clocks, facts.powerAndTemperature, facts.fans, g_newCardTest == NEW_CARD_TEST_PASSED };
    RECT rc = dis->rcItem;
    HBRUSH background = CreateSolidBrush(COL_BG);
    FillRect(dis->hDC, &rc, background);
    DeleteObject(background);
    const int x = rc.left, y = rc.top, h = rc.bottom - rc.top;
    if (good[row]) {
        HPEN pen = CreatePen(PS_SOLID, nvmax(2, dp(2)), COL_CURVE);
        HGDIOBJ old = SelectObject(dis->hDC, pen);
        MoveToEx(dis->hDC, x + dp(1), y + h / 2, nullptr);
        LineTo(dis->hDC, x + dp(5), y + h / 2 + dp(4));
        LineTo(dis->hDC, x + dp(13), y + h / 2 - dp(5));
        SelectObject(dis->hDC, old);
        DeleteObject(pen);
    } else {
        HBRUSH dot = CreateSolidBrush(COL_PENDING);
        HGDIOBJ oldBrush = SelectObject(dis->hDC, dot), oldPen = SelectObject(dis->hDC, GetStockObject(NULL_PEN));
        Ellipse(dis->hDC, x + dp(3), y + h / 2 - dp(4), x + dp(12), y + h / 2 + dp(5));
        SelectObject(dis->hDC, oldPen);
        SelectObject(dis->hDC, oldBrush);
        DeleteObject(dot);
    }
}

static LRESULT CALLBACK gui_new_card_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto& d = g_newCard;
    switch (msg) {
        case WM_TIMER: gui_new_card_try_restore(false); gui_new_card_refresh(); return 0;
        case WM_COMMAND:
            if (HIWORD(wParam) != BN_CLICKED) break;
            if (LOWORD(wParam) == NEW_CARD_START) { gui_new_card_start_test(); return 0; }
            if (LOWORD(wParam) == NEW_CARD_REPORT) { gui_new_card_report_open(hwnd); return 0; }
            if (LOWORD(wParam) == NEW_CARD_LATER) { SendMessageW(hwnd, WM_CLOSE, 0, 0); return 0; }
            break;
        case WM_DRAWITEM: {
            const auto* dis = (const DRAWITEMSTRUCT*)lParam;
            if (dis && dis->CtlID >= NEW_CARD_MARK && dis->CtlID < NEW_CARD_MARK + 5) gui_new_card_draw_mark(dis);
            else if (dis) draw_themed_button(dis);
            return TRUE;
        }
        case WM_CTLCOLORSTATIC: {
            const int id = GetDlgCtrlID((HWND)lParam);
            const bool warn = id == NEW_CARD_STATUS + 4 && g_newCardTest != NEW_CARD_TEST_PASSED;
            return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam,
                id == NEW_CARD_HEADING || (id >= NEW_CARD_NAME && id < NEW_CARD_NAME + 5), warn);
        }
        case WM_CTLCOLORBTN: return gui_profile_dialog_color(d.brushes, msg, (HDC)wParam, (HWND)lParam, true);
        case WM_ERASEBKGND: gui_profile_dialog_paint_background(hwnd, (HDC)wParam); return 1;
        case WM_THEMECHANGED: case WM_SETTINGCHANGE: apply_system_titlebar_theme(hwnd); allow_dark_mode_for_window(hwnd); break;
        case WM_CLOSE: if (!gui_new_card_blocks_close()) DestroyWindow(hwnd); return 0;
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            gui_profile_dialog_release(d.brushes);
            if (d.heading) DeleteObject(d.heading);
            d = GuiNewCard{};
            gui_profile_dialog_restore_owner();
            return 0;
        default: break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static HFONT gui_new_card_heading_font() {
    LOGFONTW font = {};
    if (!GetObjectW(get_ui_font(), sizeof(font), &font)) return nullptr;
    font.lfWeight = FW_SEMIBOLD;
    font.lfHeight = font.lfHeight * 5 / 4;
    return CreateFontIndirectW(&font);
}

// 0: never tested on this PC, 1: the change arrived, 2: it did not.
static int gui_new_card_saved_result() {
    return get_config_int(g_app.configPath, "tested_cards",
        new_card_key(g_app.selectedGpu.deviceId, g_app.selectedGpu.subSystemId).c_str(), 0);
}

static void gui_new_card_open() {
    auto& d = g_newCard;
    if (d.hwnd) { SetForegroundWindow(d.hwnd); return; }
    // The result belongs to one card; a passed test is remembered on this PC.
    if (!gui_new_card_running() && !gui_gpu_identity_equal(&g_newCardGpu, &g_app.selectedGpu)) {
        g_newCardGpu = g_app.selectedGpu;
        g_newCardTest = gui_new_card_saved_result() == 1 ? NEW_CARD_TEST_PASSED : NEW_CARD_TEST_NONE;
    }
    d.hwnd = gui_profile_dialog_create(L"GreenCurveNewCardDialog", "New graphics card", gui_new_card_proc, 540, 316);
    if (!d.hwnd) return;
    HWND heading = gui_profile_dialog_label(d.hwnd, g_app.gpuName[0] ? g_app.gpuName : "NVIDIA GPU", NEW_CARD_HEADING, SS_ENDELLIPSIS);
    HWND intro = gui_profile_dialog_label(d.hwnd, "This card has not been tested with Green Curve yet.", NEW_CARD_INTRO);
    static const char* const kNames[5] = { "Read the curve", "Read clock and memory", "Power and temperature", "Fans", "Change" };
    gui_profile_dialog_place(heading, 20, 14, 500, 24);
    gui_profile_dialog_place(intro, 20, 42, 500, 18);
    for (int i = 0; i < 5; ++i) {
        const int y = 72 + i * 24;
        gui_profile_dialog_place(gui_profile_dialog_label(d.hwnd, "", NEW_CARD_MARK + i, SS_OWNERDRAW), 20, y, 18, 18);
        gui_profile_dialog_place(gui_profile_dialog_label(d.hwnd, kNames[i], NEW_CARD_NAME + i), 44, y, 190, 18);
        d.status[i] = gui_profile_dialog_label(d.hwnd, "", NEW_CARD_STATUS + i, SS_ENDELLIPSIS);
        gui_profile_dialog_place(d.status[i], 240, y, 280, 18);
    }
    d.note = gui_profile_dialog_label(d.hwnd, "", NEW_CARD_NOTE);
    gui_profile_dialog_place(d.note, 20, 204, 500, 40);
    d.start = gui_profile_dialog_button(d.hwnd, "Start write test", NEW_CARD_START);
    d.report = gui_profile_dialog_button(d.hwnd, "Create report", NEW_CARD_REPORT);
    d.later = gui_profile_dialog_button(d.hwnd, "Later", NEW_CARD_LATER);
    gui_profile_dialog_place(d.start, 20, 264, 150, 30);
    gui_profile_dialog_place(d.report, 180, 264, 150, 30);
    gui_profile_dialog_place(d.later, 420, 264, 100, 30);
    gui_new_card_refresh();
    gui_profile_dialog_show(d.hwnd, d.later);
    d.heading = gui_new_card_heading_font();
    if (d.heading) SendMessageW(heading, WM_SETFONT, (WPARAM)d.heading, TRUE);
    SetTimer(d.hwnd, 1, 500, nullptr);  // live values arrive while it is open
    const NewCardFacts facts = gui_new_card_facts();
    debug_log("new card: window opened family=%d points=%d plausible=%d clocks=%d power=%d fans=%d\n", (int)g_app.selectedGpu.family,
        facts.points, facts.curvePlausible ? 1 : 0, facts.clocks ? 1 : 0, facts.powerAndTemperature ? 1 : 0, facts.fans ? 1 : 0);
}

// From the poll tick, like the first question about updates: once per session,
// when the card's state is there and no other window waits for an answer.
static void gui_new_card_maybe_open(HWND main) {
    if (!main || !IsWindowVisible(main) || IsIconic(main) || !IsWindowEnabled(main) || g_app.applyInFlight || gc_message_box_open() ||
        !gui_service_model_ready(&g_app.guiServiceModel) || !g_app.loaded || !should_show_best_guess_warning()) return;
    g_bestGuessWarningShownThisSession = true;
    if (gui_new_card_saved_result() != 0) debug_log("new card: already tested on this PC\n");
    else gui_new_card_open();
}

static bool gui_new_card_route_message(MSG& message) {
    return gui_profile_dialog_route(g_newCardReport.hwnd, message) || gui_profile_dialog_route(g_newCard.hwnd, message);
}
