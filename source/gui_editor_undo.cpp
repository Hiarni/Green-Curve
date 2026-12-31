// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Undo for the main editor.  A step is the complete editor state from before an
// edit, so points, offsets, fan, lock and a loaded profile all come back the
// same way.  The history ends with every finished write and with every other
// GPU or curve layout: older states would no longer mean what they show.

#include "editor_undo_policy.h"

struct GuiEditorState {
    GuiDraft draft;
    bool pointExplicit[VF_NUM_POINTS];
    bool pointFromGpuOffset[VF_NUM_POINTS];
    bool pointTyped[VF_NUM_POINTS];
    int lockedVi, lockedCi;
    unsigned int lockedFreq;
    LockMode lockMode;
    bool lockTracksAnchor, lockEditedSinceLoad;
    bool dirty, userModified;
    int gpuOffsetMHz, gpuOffsetExcludeLowCount, memOffsetMHz, powerLimitPct;
    int fanMode, fanFixedPercent;
    FanCurveConfig fanCurve;
    int xbarOffsetKhz, xbarMsvddOffsetUv, sysClkOffsetKhz, videoClkOffsetKhz;
    bool gpuOffsetFromLoad, memOffsetFromLoad, xbarFromLoad, xbarMsvddFromLoad, sysClkFromLoad, videoClkFromLoad;
    int baseMode, baseSlot, loadedSharedSlot;
    DesiredSettings baseRecord;
    bool legacyOwnershipValid;
    DesiredSettings legacyOwnership;
};

// The one list of what belongs to the editor: copy(state, live) in either
// direction.  The dirty flag is not in it, its setter has work to do.
template <typename Copy>
static void gui_editor_state_each(GuiEditorState& s, Copy copy) {
    copy(s.draft, g_app.guiDraft);
    copy(s.pointExplicit, g_app.guiCurvePointExplicit);
    copy(s.pointFromGpuOffset, g_app.guiCurvePointFromGpuOffset);
    copy(s.pointTyped, g_app.guiCurvePointTyped);
    copy(s.lockedVi, g_app.lockedVi);
    copy(s.lockedCi, g_app.lockedCi);
    copy(s.lockedFreq, g_app.lockedFreq);
    copy(s.lockMode, g_app.lockMode);
    copy(s.lockTracksAnchor, g_app.guiLockTracksAnchor);
    copy(s.lockEditedSinceLoad, g_app.guiLockEditedSinceLoad);
    copy(s.userModified, g_app.guiHasUserModifiedValues);
    copy(s.gpuOffsetMHz, g_app.guiGpuOffsetMHz);
    copy(s.gpuOffsetExcludeLowCount, g_app.guiGpuOffsetExcludeLowCount);
    copy(s.memOffsetMHz, g_app.guiMemOffsetMHz);
    copy(s.powerLimitPct, g_app.guiPowerLimitPct);
    copy(s.fanMode, g_app.guiFanMode);
    copy(s.fanFixedPercent, g_app.guiFanFixedPercent);
    copy(s.fanCurve, g_app.guiFanCurve);
    copy(s.xbarOffsetKhz, g_app.guiXbarOffsetKhz);
    copy(s.xbarMsvddOffsetUv, g_app.guiXbarMsvddOffsetUv);
    copy(s.sysClkOffsetKhz, g_app.guiSysClkOffsetKhz);
    copy(s.videoClkOffsetKhz, g_app.guiVideoClkOffsetKhz);
    copy(s.gpuOffsetFromLoad, g_app.guiGpuOffsetFromProfileLoad);
    copy(s.memOffsetFromLoad, g_app.guiMemOffsetFromProfileLoad);
    copy(s.xbarFromLoad, g_app.guiXbarOffsetFromProfileLoad);
    copy(s.xbarMsvddFromLoad, g_app.guiXbarMsvddOffsetFromProfileLoad);
    copy(s.sysClkFromLoad, g_app.guiSysClkOffsetFromProfileLoad);
    copy(s.videoClkFromLoad, g_app.guiVideoClkOffsetFromProfileLoad);
    copy(s.baseMode, g_app.guiEditorBaseMode);
    copy(s.baseSlot, g_app.guiEditorBaseSlot);
    copy(s.loadedSharedSlot, g_app.loadedSharedSlot);
    copy(s.baseRecord, g_app.guiEditorBaseRecord);
    copy(s.legacyOwnershipValid, g_app.guiEditorLegacySlotOwnershipValid);
    copy(s.legacyOwnership, g_app.guiEditorLegacySlotOwnership);
}

static EditorUndoLog g_editorUndo = {};
static std::unique_ptr<GuiEditorState> g_editorUndoStates[EDITOR_UNDO_STEPS];
static std::unique_ptr<GuiEditorState> g_editorUndoBefore;
static gc_u64 g_editorUndoTopology = 0;
static GpuAdapterInfo g_editorUndoGpu = {};
static unsigned int g_editorUndoEpoch = 0;
static int g_editorUndoDepth = 0;

static void create_undo_button(HWND parent, HINSTANCE instance) {
    g_app.hUndoBtn = ui_create_window(0, "BUTTON", "Undo", WS_CHILD | WS_VISIBLE | WS_DISABLED | BS_OWNERDRAW,
        0, 0, dp(110), dp(30), parent, (HMENU)(INT_PTR)UNDO_BTN_ID, instance, nullptr);
}

static bool gui_editor_undo_same_card() {
    return g_editorUndoTopology == gui_render_topology_signature() &&
        gui_gpu_identity_equal(&g_editorUndoGpu, &g_app.selectedGpu);
}

static void gui_editor_undo_update_button() {
    if (!g_app.hUndoBtn) return;
    const bool enabled = g_editorUndo.count > 0 && g_app.guiDraft.attached &&
        !g_app.guiDraft.detached && gui_service_model_ready(&g_app.guiServiceModel);
    if ((IsWindowEnabled(g_app.hUndoBtn) != FALSE) == enabled) return;
    EnableWindow(g_app.hUndoBtn, enabled ? TRUE : FALSE);
    InvalidateRect(g_app.hUndoBtn, nullptr, FALSE);
}

static void gui_editor_undo_clear(const char* why) {
    ++g_editorUndoEpoch;  // also for an edit that is running right now
    if (g_editorUndo.count > 0) debug_log("editor undo: %d step(s) dropped (%s)\n", g_editorUndo.count, why);
    editor_undo_clear(g_editorUndo);
    for (auto& state : g_editorUndoStates) state.reset();
    gui_editor_undo_update_button();
}

static void gui_editor_undo_no_step() { ++g_editorUndoEpoch; }

GuiEditorUndoScope::GuiEditorUndoScope(int field) : field_(field) {
    if (g_editorUndoDepth++ > 0) return;
    outer_ = true;
    edits_ = g_app.guiDraftEdits;
    epoch_ = g_editorUndoEpoch;
    if (!g_editorUndoBefore) g_editorUndoBefore = std::make_unique<GuiEditorState>();
    gui_editor_state_each(*g_editorUndoBefore, [](auto& saved, auto& live) { memcpy(&saved, &live, sizeof(saved)); });
    g_editorUndoBefore->dirty = gui_state_dirty();
}

GuiEditorUndoScope::~GuiEditorUndoScope() {
    --g_editorUndoDepth;
    if (!outer_ || edits_ == g_app.guiDraftEdits || epoch_ != g_editorUndoEpoch) return;
    if (g_editorUndo.count > 0 && !gui_editor_undo_same_card()) gui_editor_undo_clear("another card or curve layout");
    const EditorUndoAction action = editor_undo_note(g_editorUndo, field_, gui_graph_drag_serial());
    if (action == EDITOR_UNDO_MERGE) return;
    if (action == EDITOR_UNDO_SHIFT_PUSH)
        for (int i = 1; i < EDITOR_UNDO_STEPS; ++i) g_editorUndoStates[i - 1] = std::move(g_editorUndoStates[i]);
    g_editorUndoStates[g_editorUndo.count - 1] = std::move(g_editorUndoBefore);
    g_editorUndoTopology = gui_render_topology_signature();
    g_editorUndoGpu = g_app.selectedGpu;
    gui_editor_undo_update_button();
}

// Fields, enables and the read-only tail follow the restored lock.
static void gui_editor_undo_show() {
    begin_programmatic_edit_update();
    for (int vi = 0; vi < g_app.numVisible; ++vi) {
        const bool tail = g_app.lockedVi >= 0 && vi > g_app.lockedVi;
        if (g_app.hEditsMhz[vi]) SendMessageA(g_app.hEditsMhz[vi], EM_SETREADONLY, tail ? TRUE : FALSE, 0);
        if (g_app.hLocks[vi]) InvalidateRect(g_app.hLocks[vi], nullptr, FALSE);
    }
    end_programmatic_edit_update();
    if (g_app.guiStateDirty) {
        gui_project_attached_draft_to_controls();
        gui_pending_changes_refresh();
        sync_vf_curve_field_values();
        populate_global_controls();
    } else {
        // Back at what runs: show that, not what it was when the step began.
        populate_global_controls();
        populate_edits();
        gui_draft_capture_clean_projection();
        gui_pending_changes_refresh();
    }
    begin_programmatic_edit_update();
    if (g_app.hFanModeCombo) SendMessageA(g_app.hFanModeCombo, CB_SETCURSEL, (WPARAM)g_app.guiFanMode, 0);
    end_programmatic_edit_update();
    refresh_fan_curve_button_text();
    update_fan_controls_enabled_state();
    gui_set_editor_enabled(true);
    gui_pending_invalidate_graph();
}

static void gui_editor_undo() {
    if (!g_app.hUndoBtn || !IsWindowEnabled(g_app.hUndoBtn)) return;
    if (!gui_editor_undo_same_card()) {
        gui_editor_undo_clear("another card or curve layout");
        return;
    }
    const int index = editor_undo_take(g_editorUndo);
    if (index < 0 || !g_editorUndoStates[index]) return;
    const std::unique_ptr<GuiEditorState> state = std::move(g_editorUndoStates[index]);
    gui_editor_state_each(*state, [](auto& saved, auto& live) { memcpy(&live, &saved, sizeof(live)); });
    g_app.guiStateDirty = state->dirty;
    ++g_app.guiDraftEdits;  // an edit of its own for everything that counts them
    ++g_editorUndoEpoch;    // but not a step to undo
    record_ui_action("undo, %d step(s) left", g_editorUndo.count);
    debug_log("editor undo: restored dirty=%d lock=%d/%u base=%d slot=%d, %d step(s) left\n", state->dirty ? 1 : 0,
        g_app.lockedCi, g_app.lockedFreq, g_app.guiEditorBaseMode, g_app.guiEditorBaseSlot, g_editorUndo.count);
    gui_editor_undo_show();
    gui_editor_undo_update_button();
}

// Ctrl+Z anywhere in the main window; the edit fields' own undo would only know
// its one field.
static bool gui_editor_undo_route_key(const MSG& msg) {
    if (msg.message != WM_KEYDOWN || msg.wParam != 'Z' || GetKeyState(VK_CONTROL) >= 0 ||
        GetKeyState(VK_MENU) < 0 || GetKeyState(VK_SHIFT) < 0 || !g_app.hMainWnd ||
        GetAncestor(msg.hwnd, GA_ROOT) != g_app.hMainWnd) return false;
    gui_editor_undo();
    return true;
}
