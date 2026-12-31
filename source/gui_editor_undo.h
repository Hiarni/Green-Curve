// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_GUI_EDITOR_UNDO_H
#define GREEN_CURVE_GUI_EDITOR_UNDO_H

#ifdef GREEN_CURVE_SERVICE_BINARY
// The service compiles the dialogs, but nobody edits there.
struct GuiEditorUndoScope {
    GuiEditorUndoScope() {}
};
#else
// Around every place where the user can change the editor: keeps the state from
// before when something did change (gui_editor_undo.cpp).  Nested scopes count
// as one edit.
class GuiEditorUndoScope {
public:
    explicit GuiEditorUndoScope(int field = 0);
    ~GuiEditorUndoScope();
    GuiEditorUndoScope(const GuiEditorUndoScope&) = delete;
    GuiEditorUndoScope& operator=(const GuiEditorUndoScope&) = delete;

private:
    int field_;
    unsigned int edits_ = 0;
    unsigned int epoch_ = 0;
    bool outer_ = false;
};

static void gui_editor_undo_clear(const char* why);
// The running command filled the editor again without a change by the user.
static void gui_editor_undo_no_step();
static void gui_editor_undo_update_button();
#endif

#endif // GREEN_CURVE_GUI_EDITOR_UNDO_H
