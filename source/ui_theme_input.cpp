// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Frame, inner spacing and vertical centring of single-line input fields.  The
// frame lives in the non-client area, so no caller has to know about it.

static int input_frame_line_height(HWND hwnd) {
    HDC dc = GetDC(hwnd);
    if (!dc) return dp(16);
    HFONT font = (HFONT)SendMessageA(hwnd, WM_GETFONT, 0, 0);
    HFONT old = (HFONT)SelectObject(dc, font ? font : get_ui_font());
    TEXTMETRICA tm = {};
    GetTextMetricsA(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(hwnd, dc);
    return tm.tmHeight > 0 ? (int)tm.tmHeight : dp(16);
}

static void input_frame_paint(HWND hwnd) {
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return;
    RECT window = {}, client = {};
    GetWindowRect(hwnd, &window);
    GetClientRect(hwnd, &client);
    MapWindowPoints(hwnd, nullptr, (POINT*)&client, 2);
    OffsetRect(&client, -window.left, -window.top);
    OffsetRect(&window, -window.left, -window.top);
    ExcludeClipRect(dc, client.left, client.top, client.right, client.bottom);
    HBRUSH fill = CreateSolidBrush(COL_INPUT);
    FillRect(dc, &window, fill);
    DeleteObject(fill);
    // A value that can never be edited here stays without a frame, so the
    // frame itself says "you can type in this one".
    if (!(GetWindowLongPtrA(hwnd, GWL_STYLE) & ES_READONLY)) {
        HBRUSH border = CreateSolidBrush(!IsWindowEnabled(hwnd) ? COL_BUTTON_DISABLED
            : GetFocus() == hwnd ? COL_BUTTON_BORDER
            : theme_control_is_hot(hwnd) ? COL_INPUT_HOT : COL_INPUT_BORDER);
        FrameRect(dc, &window, border);
        DeleteObject(border);
    }
    ReleaseDC(hwnd, dc);
}

static LRESULT CALLBACK input_frame_subclass_proc(HWND hwnd, UINT msg, WPARAM wParam,
        LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    if (theme_hot_message(hwnd, msg)) input_frame_paint(hwnd);
    switch (msg) {
        case WM_NCCALCSIZE: {
            RECT* rc = wParam ? &((NCCALCSIZE_PARAMS*)lParam)->rgrc[0] : (RECT*)lParam;
            const int height = rc->bottom - rc->top;
            const int line = input_frame_line_height(hwnd);
            const int top = nvmax(1, (height - line) / 2);
            rc->top += top;
            rc->bottom = nvmax(rc->top + 1, nvmin(rc->bottom - 1, rc->top + line));
            rc->left += dp(5);
            rc->right = nvmax(rc->left + 1, rc->right - dp(5));
            return 0;
        }
        case WM_NCPAINT:
            input_frame_paint(hwnd);
            return 0;
        case WM_NCHITTEST:
            return HTCLIENT;  // the frame belongs to the field, a click there sets the caret
        case WM_SETFONT:
        case WM_ENABLE:
        case WM_SETFOCUS:
        case WM_KILLFOCUS: {
            LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
            if (msg == WM_SETFONT)
                SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE |
                    SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            else input_frame_paint(hwnd);
            return result;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, input_frame_subclass_proc, id);
            break;
        default:
            break;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void install_input_frame(HWND hwnd) {
    if (!hwnd || (GetWindowLongPtrA(hwnd, GWL_STYLE) & ES_MULTILINE)) return;
    if (!SetWindowSubclass(hwnd, input_frame_subclass_proc, 0x4743, 0)) {
        debug_log("input frame: subclass failed for hwnd=%p, the field keeps its plain look\n", (void*)hwnd);
        return;
    }
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE |
        SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}
