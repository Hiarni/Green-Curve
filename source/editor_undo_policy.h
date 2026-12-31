// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_EDITOR_UNDO_POLICY_H
#define GREEN_CURVE_EDITOR_UNDO_POLICY_H

// Which edits become a step of their own (gui_editor_undo.cpp keeps the states).
// Typing in one field, or one drag of a point, is one step however many
// characters or clock steps it took.

enum { EDITOR_UNDO_STEPS = 40, EDITOR_UNDO_NO_FIELD = 0 };

struct EditorUndoLog {
    int field[EDITOR_UNDO_STEPS];
    unsigned int gesture[EDITOR_UNDO_STEPS];
    int count;
    bool open;  // the newest step may still take in more of the same edit
};

enum EditorUndoAction {
    EDITOR_UNDO_MERGE = 0,  // the newest step already holds the state before
    EDITOR_UNDO_PUSH,       // store the state at count - 1
    EDITOR_UNDO_SHIFT_PUSH, // drop the oldest state first, then the same
};

static inline EditorUndoAction editor_undo_note(EditorUndoLog& log, int field, unsigned int gesture) {
    if (log.count > 0 && log.open && field != EDITOR_UNDO_NO_FIELD &&
        log.field[log.count - 1] == field && log.gesture[log.count - 1] == gesture)
        return EDITOR_UNDO_MERGE;
    const bool full = log.count >= EDITOR_UNDO_STEPS;
    for (int i = 1; full && i < EDITOR_UNDO_STEPS; ++i) {
        log.field[i - 1] = log.field[i];
        log.gesture[i - 1] = log.gesture[i];
    }
    if (!full) ++log.count;
    log.field[log.count - 1] = field;
    log.gesture[log.count - 1] = gesture;
    log.open = true;
    return full ? EDITOR_UNDO_SHIFT_PUSH : EDITOR_UNDO_PUSH;
}

// Index of the state to restore, or -1.  What is typed next is a new step.
static inline int editor_undo_take(EditorUndoLog& log) {
    log.open = false;
    return log.count > 0 ? --log.count : -1;
}

static inline void editor_undo_clear(EditorUndoLog& log) {
    log.count = 0;
    log.open = false;
}

#endif // GREEN_CURVE_EDITOR_UNDO_POLICY_H
