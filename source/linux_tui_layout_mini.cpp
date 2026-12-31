// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
// Included inside linux_tui_layout.cpp's anonymous namespace.
//
// The view below 72x24: enough to see the state, pick a slot, load and apply
// it.  Keys that act in this view are the ones it shows; Save is refused
// (linux_tui_small_terminal.h) because the draft it would write is not shown.

void draw_mini_state(TuiCanvas* c, int y) {
    const TuiViewModel& vm = c->view();
    const char* label = intent_state_label(vm);
    TuiStyle style = intent_state_style(vm);
    if (!vm.serviceOnline || !vm.service) {
        label = "● DAEMON OFFLINE";
    } else if (vm.service->state.gpuPhase != SERVICE_GPU_PHASE_READY) {
        label = "● GPU NOT READY";
        style = TUI_STYLE_ORANGE;
    } else if (vm.dirty) {
        label = vm.intentReadback.divergedDomains
            ? "● NOT APPLIED • HW OVERRIDDEN" : "● EDITOR NOT APPLIED";
    }
    c->text(2, y, c->layout()->width - 2, label, style);
}

void draw_mini_view(TuiCanvas* c) {
    TuiLayout* out = c->layout();
    const TuiViewModel& vm = c->view();
    const int inner = out->width - 2;
    c->fill(1, 1, out->width, 1, TUI_STYLE_PANEL);
    c->text(2, 1, inner, "Green Curve", TUI_STYLE_TITLE);
    c->text(14, 1, out->width - 14, "full view: 72x24", TUI_STYLE_MUTED, true);
    if (vm.capture.active || vm.transfer.active || vm.startupPicker.open) {
        tui_draw_wrapped(c, {2, 3, inner, out->height - 3},
            "A dialog is open that needs more room. Enlarge the terminal to 72x24, or press Esc to close it.",
            TUI_STYLE_ORANGE);
        return;
    }
    c->text(2, 2, inner, vm.selectedGpu && vm.selectedGpu[0]
        ? vm.selectedGpu : "unselected GPU", TUI_STYLE_TEXT);
    draw_mini_state(c, 3);
    if (vm.showSensors && vm.serviceOnline) (void)draw_sensor_strip(c, {2, 4, inner, 1});

    char profile[32] = {};
    tui_slot_label(profile, sizeof(profile), vm.currentSlot, vm.editorSlot);
    c->button({2, 5, 3, 1}, "<", ACTION_SLOT_STEP_SAVED, 0, -1);
    c->text(6, 5, TUI_SLOT_LABEL_COLUMNS, profile,
            vm.editorSlot != 0 && vm.editorSlot == vm.currentSlot ? TUI_STYLE_GREEN : TUI_STYLE_TEXT);
    c->button({24, 5, 3, 1}, ">", ACTION_SLOT_STEP_SAVED, 0, 1);
    c->text(28, 5, out->width - 28, "keys [ ] 1-5", TUI_STYLE_MUTED);
    int x = 2;
    const auto place = [c, &x](const char* label, ActionType type, bool selected = false) {
        const int width = tui_display_columns(tui_shown(label)) + 2;
        c->button({x, 6, width, 1}, label, type, 0, 0, selected);
        x += width + 1;
    };
    place("L LOAD", ACTION_LOAD);
    place("G APPLY", ACTION_APPLY, vm.dirty && vm.draftAttached);
    place("R REFRESH", ACTION_REFRESH);
    place("Q", ACTION_QUIT);

    const TuiRect status{2, 7, inner, out->height - 6};
    if (vm.editing) {
        char editing[96] = {};
        snprintf(editing, sizeof(editing), "Editing a value: %s (Enter commits, Esc cancels)",
                 vm.editText ? vm.editText : "");
        tui_draw_wrapped(c, status, editing, TUI_STYLE_CYAN);
    } else {
        tui_draw_wrapped(c, status, vm.status && vm.status[0] ? vm.status : "Ready",
                     vm.serviceOnline ? TUI_STYLE_MUTED : TUI_STYLE_RED);
    }
}

// Below the mini view nothing can be shown reliably, so nothing can be done
// but leave (tui_event_allowed_when_too_small).
void draw_too_small(TuiCanvas* c, int width, int height) {
    char message[96] = {};
    c->text(1, 1, c->layout()->width, "Green Curve", TUI_STYLE_TITLE);
    snprintf(message, sizeof(message), "Too small: %dx%d, need %dx%d.", width, height,
             TUI_MINI_COLS, TUI_MINI_ROWS);
    c->text(1, 2, c->layout()->width, message, TUI_STYLE_RED);
    c->text(1, 3, c->layout()->width, "Keys are off; Q or Esc leaves.", TUI_STYLE_MUTED);
}
