// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Mouse on the VF graph: values of the point under the mouse, a click jumps to
// its field, a drag changes its clock.  draw_graph() stores the transform and
// the points it painted, so a hit always means what is on screen.  A drag only
// writes into the point's field; ownership, draft and lock follow from there as
// if the number had been typed.

#include "graph_interaction_policy.h"

static unsigned int applied_curve_mhz_for_gui_point(int ci);

static GraphView g_graphView = {};
static GraphPoint g_graphPoints[VF_NUM_POINTS] = {};
static int g_graphPointCount = 0;
static int g_graphHoverVi = -1;
static struct {
    int visibleIndex = -1;  // pressed point, -1 without a press
    int startY = 0;
    unsigned int startMHz = 0;
    bool moved = false;
    unsigned int serial = 0;
    GraphView view = {};  // as painted when it was pressed
} g_graphPress;

// Names the running drag, 0 without one: all its steps are undone together.
static unsigned int gui_graph_drag_serial() {
    return g_graphPress.visibleIndex >= 0 && g_graphPress.moved ? g_graphPress.serial : 0;
}

static bool gui_graph_point_editable(int vi) {
    return vi >= 0 && vi < g_app.numVisible && g_app.hEditsMhz[vi] &&
        IsWindowEnabled(g_app.hEditsMhz[vi]);
}

static void gui_graph_forget_points() {
    g_graphView.valid = false;
    g_graphPointCount = 0;
}

// Only what is known: a guessed base would draw the applied curve as the card's.
static unsigned int gui_graph_stock_mhz(int ci) {
    if (ci < 0 || ci >= VF_NUM_POINTS || !g_app.stockBaseEstimate.valid || g_app.stockBaseEstimate.guessed[ci] || g_app.stockBaseEstimate.baseKHz[ci] <= 0) return 0;
    return displayed_curve_mhz((unsigned int)g_app.stockBaseEstimate.baseKHz[ci]);
}

// Thin line of the card's own curve, under the applied one.  Left out while it
// would lie on the applied curve anyway.
static void gui_graph_draw_stock_curve(HDC hdc, HFONT font) {
    POINT line[VF_NUM_POINTS];
    int appliedY[VF_NUM_POINTS];
    int count = 0;
    bool differs = false;
    for (int vi = 0; vi < g_app.numVisible; ++vi) {
        const int ci = g_app.visibleMap[vi];
        const unsigned int mhz = gui_graph_stock_mhz(ci);
        if (!mhz) continue;
        const int mv = (int)(g_app.curve[ci].volt_uV / 1000u);
        if (mv < g_graphView.minMv || mv > g_graphView.maxMv || (int)mhz > g_graphView.maxMHz) continue;
        const unsigned int applied = applied_curve_mhz_for_gui_point(ci);
        appliedY[count] = graph_view_y(g_graphView, (int)applied);
        line[count++] = { graph_view_x(g_graphView, mv), graph_view_y(g_graphView, (int)mhz) };
        if (applied > mhz + GRAPH_DRAG_STEP_MHZ || applied + GRAPH_DRAG_STEP_MHZ < mhz) differs = true;
    }
    if (count < 2 || !differs) return;
    draw_curve_polyline_smooth(hdc, line, count, dp(1), COL_AXIS);
    // Named once: under both curves near the right end, or behind a line that
    // stops where the rest of the card's curve is not known.
    const bool wholeCurve = line[count - 1].x > g_graphView.left + g_graphView.width * 3 / 4;
    const int at = wholeCurve ? count * 9 / 10 : count - 1;
    HGDIOBJ oldFont = SelectObject(hdc, font);
    SetTextColor(hdc, COL_LABEL);
    const SIZE size = ui_text_extent(hdc, "Card default");
    const int y = wholeCurve ? nvmax((int)line[at].y, appliedY[at]) + dp(14) : (int)line[at].y - (int)size.cy / 2;
    ui_text_out(hdc, wholeCurve ? graph_clamp(line[at].x - (int)size.cx / 2, g_graphView.left,
            g_graphView.left + g_graphView.width - (int)size.cx) : (int)line[at].x + dp(8),
        nvmin(y, g_graphView.top + g_graphView.height - dp(18)), "Card default");
    SelectObject(hdc, oldFont);
}

static int gui_graph_stock_lowest_y(int fromX) {
    int lowest = g_graphView.top;
    for (int vi = 0; vi < g_app.numVisible; ++vi) {
        const int ci = g_app.visibleMap[vi];
        const unsigned int mhz = gui_graph_stock_mhz(ci);
        if (mhz && graph_view_x(g_graphView, (int)(g_app.curve[ci].volt_uV / 1000u)) >= fromX)
            lowest = nvmax(lowest, graph_view_y(g_graphView, (int)mhz));
    }
    return lowest;
}

static void gui_graph_draw_hover(HDC hdc, HFONT font) {
    int index = -1;
    for (int i = 0; i < g_graphPointCount; ++i)
        if (g_graphPoints[i].visibleIndex == g_graphHoverVi) index = i;
    if (index < 0) return;
    const GraphPoint& point = g_graphPoints[index];
    const int ci = g_app.visibleMap[point.visibleIndex];

    char lines[5][64] = {};
    int count = 0;
    StringCchPrintfA(lines[count++], ARRAY_COUNT(lines[0]), "Point %d", ci);
    StringCchPrintfA(lines[count++], ARRAY_COUNT(lines[0]), "%u mV, %u MHz", g_app.curve[ci].volt_uV / 1000u, point.mhz);
    if (const unsigned int stock = gui_graph_stock_mhz(ci))
        StringCchPrintfA(lines[count++], ARRAY_COUNT(lines[0]), "Stock %u MHz (%+d)", stock, (int)point.mhz - (int)stock);
    const int firstHint = count;
    if (gui_graph_point_editable(point.visibleIndex)) {
        StringCchCopyA(lines[count++], ARRAY_COUNT(lines[0]), "Drag changes the clock");
        StringCchCopyA(lines[count++], ARRAY_COUNT(lines[0]), "Click jumps to the table");
    }

    LOGFONTW bold = {};
    GetObjectW(font, sizeof(bold), &bold);
    bold.lfWeight = FW_BOLD;
    HFONT titleFont = CreateFontIndirectW(&bold);
    SelectObject(hdc, titleFont ? titleFont : font);
    int width = (int)ui_text_extent(hdc, lines[0]).cx;
    SelectObject(hdc, font);
    for (int i = 1; i < count; ++i) width = nvmax(width, (int)ui_text_extent(hdc, lines[i]).cx);
    const int pad = dp(10), rowH = dp(18);
    const int boxW = width + 2 * pad, boxH = count * rowH + 2 * dp(7);
    const int left = graph_box_left(g_graphView, point.x, boxW, dp(18));
    const int top = graph_box_top(g_graphView, point.y, boxH);
    HBRUSH fill = CreateSolidBrush(COL_TOOLTIP_BG);
    HPEN border = CreatePen(PS_SOLID, 1, COL_BUTTON_BORDER);
    HGDIOBJ oldPen = SelectObject(hdc, border), oldBrush = SelectObject(hdc, fill);
    RoundRect(hdc, left, top, left + boxW, top + boxH, dp(8), dp(8));
    HPEN ring = CreatePen(PS_SOLID, dp(2), COL_BUTTON_BORDER);
    SelectObject(hdc, ring);
    SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
    const int r = dp(8);
    Ellipse(hdc, point.x - r, point.y - r, point.x + r + 1, point.y + r + 1);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(ring);
    DeleteObject(border);
    DeleteObject(fill);
    for (int i = 0; i < count; ++i) {
        SelectObject(hdc, i == 0 && titleFont ? titleFont : font);
        SetTextColor(hdc, i == 0 ? COL_BUTTON_LABEL : i == 1 ? COL_TOOLTIP_TEXT : i < firstHint ? COL_TEXT : COL_LABEL);
        ui_text_out(hdc, left + pad, top + dp(7) + i * rowH, lines[i]);
    }
    if (titleFont) DeleteObject(titleFont);
}

static void gui_graph_set_hover(int vi) {
    if (vi == g_graphHoverVi) return;
    g_graphHoverVi = vi;
    gui_pending_invalidate_graph();
}

static void gui_graph_end_press(const char* why) {
    if (g_graphPress.visibleIndex < 0) return;
    if (g_graphPress.moved)
        debug_log("graph drag: point row %d ended (%s), started at %u MHz\n", g_graphPress.visibleIndex, why, g_graphPress.startMHz);
    g_graphPress.visibleIndex = -1;
    g_graphPress.moved = false;
    if (GetCapture() == g_app.hMainWnd) ReleaseCapture();
    gui_pending_invalidate_graph();  // the axis may follow the new value now
}

static void gui_graph_drag_to(int y) {
    const int vi = g_graphPress.visibleIndex;
    if (!g_graphPress.moved && !graph_drag_started(y - g_graphPress.startY, dp(GRAPH_DRAG_THRESHOLD_LOGICAL))) return;
    if (!gui_graph_point_editable(vi)) {
        gui_graph_end_press("the field is locked now");
        return;
    }
    g_graphPress.moved = true;
    char text[16] = {}, shown[16] = {};
    StringCchPrintfA(text, ARRAY_COUNT(text), "%u", graph_drag_mhz(g_graphPress.view, g_graphPress.startMHz, g_graphPress.startY, y));
    get_window_text_safe(g_app.hEditsMhz[vi], shown, sizeof(shown));
    if (strcmp(text, shown) != 0) ui_text_set(g_app.hEditsMhz[vi], text);
}

static bool gui_graph_hover_at(HWND hwnd, int x, int y) {
    const int hit = g_graphView.valid
        ? graph_nearest_point(g_graphPoints, g_graphPointCount, x, y, dp(GRAPH_HIT_RADIUS_LOGICAL)) : -1;
    gui_graph_set_hover(hit < 0 ? -1 : g_graphPoints[hit].visibleIndex);
    TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
    TrackMouseEvent(&track);
    return hit >= 0;
}

// True when the message was for the graph.
static bool gui_graph_mouse(HWND hwnd, UINT msg, LPARAM lParam) {
    if (msg == WM_MOUSELEAVE) {
        if (g_graphPress.visibleIndex < 0) gui_graph_set_hover(-1);
        return false;
    }
    if (msg == WM_CAPTURECHANGED) {
        if ((HWND)lParam != hwnd) {
            gui_graph_end_press("capture lost");
            gui_graph_set_hover(-1);  // the mouse may be anywhere
        }
        return false;
    }
    const int x = (int)(short)LOWORD(lParam) + main_layout_scroll_x();
    const int y = (int)(short)HIWORD(lParam) + main_layout_scroll_y();
    if (msg == WM_MOUSEMOVE) {
        if (g_graphPress.visibleIndex >= 0) {
            gui_graph_drag_to(y);
            return true;
        }
        return gui_graph_hover_at(hwnd, x, y);
    }
    if (msg == WM_LBUTTONDOWN) {
        const int hit = g_graphView.valid
            ? graph_nearest_point(g_graphPoints, g_graphPointCount, x, y, dp(GRAPH_HIT_RADIUS_LOGICAL)) : -1;
        if (hit < 0 || !gui_graph_point_editable(g_graphPoints[hit].visibleIndex)) return false;
        g_graphPress.visibleIndex = g_graphPoints[hit].visibleIndex;
        g_graphPress.startY = y;
        g_graphPress.startMHz = g_graphPoints[hit].mhz;
        g_graphPress.moved = false;
        g_graphPress.view = g_graphView;
        ++g_graphPress.serial;
        gui_graph_set_hover(g_graphPress.visibleIndex);
        SetCapture(hwnd);
        return true;
    }
    if (msg == WM_LBUTTONUP && g_graphPress.visibleIndex >= 0) {
        const int vi = g_graphPress.visibleIndex;
        const bool dragged = g_graphPress.moved;
        gui_graph_end_press("released");
        (void)gui_graph_hover_at(hwnd, x, y);
        if (!dragged && gui_graph_point_editable(vi)) {
            SetFocus(g_app.hEditsMhz[vi]);
            SendMessageA(g_app.hEditsMhz[vi], EM_SETSEL, 0, -1);
        }
        return true;
    }
    return false;
}

static bool gui_graph_set_cursor(HWND hwnd, WPARAM wParam, LPARAM lParam) {
    if ((HWND)wParam != hwnd || LOWORD(lParam) != HTCLIENT || !gui_graph_point_editable(g_graphHoverVi)) return false;
    SetCursor(LoadCursorA(nullptr, IDC_SIZENS));
    return true;
}
