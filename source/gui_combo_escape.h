// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Esc while a combo box is open belongs to its list, not to the dialog around it.
#ifndef GREEN_CURVE_GUI_COMBO_ESCAPE_H
#define GREEN_CURVE_GUI_COMBO_ESCAPE_H

#include <windows.h>

// `target` is the window the key was sent to: the combo box, or the edit field
// inside one.  Other window classes answer CB_GETDROPPEDSTATE with 0.
static inline bool gui_escape_closes_open_combo(HWND target) {
    if (!target) return false;
    if (SendMessageW(target, CB_GETDROPPEDSTATE, 0, 0)) return true;
    HWND parent = GetParent(target);
    return parent && SendMessageW(parent, CB_GETDROPPEDSTATE, 0, 0) != 0;
}

#endif // GREEN_CURVE_GUI_COMBO_ESCAPE_H
