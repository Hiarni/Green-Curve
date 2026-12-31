// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// Small chart of the last five minutes in the free corner of the VF graph.
// Fed by the telemetry the sensor row shows, switched off together with it, and
// left out where the curve needs the room.

#include "sensor_history_policy.h"

static SensorHistory g_sensorHistory = {};
static GpuAdapterInfo g_sensorHistoryGpu = {};
static RECT g_sensorHistoryBox = {};  // painted place, empty while not shown

static void gui_sensor_history_note(const LiveSensorReadout& r) {
    if (!r.online) return;
    if (!gui_gpu_identity_equal(&g_sensorHistoryGpu, &g_app.selectedGpu)) {
        g_sensorHistory = SensorHistory{};
        g_sensorHistoryGpu = g_app.selectedGpu;
    }
    SensorHistorySample sample = {};
    sample.timeMs = GetTickCount64();
    sample.value[SENSOR_HISTORY_TEMPERATURE] = r.tempC;
    sample.valid[SENSOR_HISTORY_TEMPERATURE] = r.tempValid;
    sample.value[SENSOR_HISTORY_CLOCK] = (int)r.gfxMHz;
    sample.valid[SENSOR_HISTORY_CLOCK] = r.gfxValid;
    sample.value[SENSOR_HISTORY_POWER] = (int)((r.powermW + 500u) / 1000u);
    sample.valid[SENSOR_HISTORY_POWER] = r.powerValid;
    if (!sensor_history_add(g_sensorHistory, sample)) return;
    if (g_sensorHistory.count == 2) {
        gui_pending_invalidate_graph();  // the box appears
    } else if (!IsRectEmpty(&g_sensorHistoryBox)) {
        RECT box = g_sensorHistoryBox;
        OffsetRect(&box, -main_layout_scroll_x(), -main_layout_scroll_y());
        InvalidateRect(g_app.hMainWnd, &box, FALSE);
    }
}

// The widest box in the lower right corner that stays clear of the curves and
// their label.  `lowestY(x)` is the lowest curve pixel from x to the right.
template <typename LowestY>
static bool gui_sensor_history_place(LowestY lowestY, RECT* box) {
    const int height = nvmin(g_graphView.height / 2, dp(176));
    if (height < dp(84)) return false;
    const int right = g_graphView.left + g_graphView.width - dp(12);
    const int bottom = g_graphView.top + g_graphView.height - dp(12);
    static const int widths[] = { 480, 400, 320 };
    for (const int width : widths) {
        const int left = right - dp(width);
        if (left < g_graphView.left + g_graphView.width / 3 || lowestY(left - dp(8)) > bottom - height - dp(8)) continue;
        *box = { left, bottom - height, right, bottom };
        return true;
    }
    return false;
}

template <typename LowestY>
static void gui_sensor_history_draw(HDC hdc, HFONT font, LowestY lowestY) {
    SetRectEmpty(&g_sensorHistoryBox);
    RECT box = {};
    if (!gui_live_sensors_visible() || g_sensorHistory.count < 2 || !gui_sensor_history_place(lowestY, &box)) return;
    g_sensorHistoryBox = box;

    static const struct { const char* label; const char* format; int minSpan; COLORREF color; } rows[SENSOR_HISTORY_VALUES] = {
        { "Temperature", "%d\xC2\xB0" "C", 10, COL_PENDING },
        { "GPU clock", "%d MHz", 300, COL_CURVE },
        { "Power", "%d W", 40, COL_BUTTON_BORDER },
    };
    HBRUSH fill = CreateSolidBrush(COL_BG);
    HPEN border = CreatePen(PS_SOLID, 1, COL_GRID);
    HGDIOBJ oldPen = SelectObject(hdc, border), oldBrush = SelectObject(hdc, fill);
    HGDIOBJ oldFont = SelectObject(hdc, font);
    RoundRect(hdc, box.left, box.top, box.right, box.bottom, dp(8), dp(8));

    const int pad = dp(10), titleH = dp(24);
    SetTextColor(hdc, COL_LABEL);
    ui_text_out(hdc, box.left + pad, box.top + dp(6), "Last 5 minutes");
    const int rowH = (box.bottom - box.top - titleH - dp(6)) / SENSOR_HISTORY_VALUES;
    // Label above value, or side by side in a low window.
    const bool lowRows = rowH < dp(34);
    const int chartLeft = box.left + pad + dp(lowRows ? 166 : 92), chartWidth = box.right - pad - chartLeft;
    const SensorHistorySample& newest = sensor_history_at(g_sensorHistory, g_sensorHistory.count - 1);
    for (int which = 0; which < SENSOR_HISTORY_VALUES; ++which) {
        const int top = box.top + titleH + which * rowH;
        const int textTop = top + (rowH - dp(lowRows ? 16 : 32)) / 2;
        SetTextColor(hdc, COL_LABEL);
        ui_text_out(hdc, box.left + pad, textTop, rows[which].label);
        char value[32] = "--";
        if (newest.valid[which]) StringCchPrintfA(value, ARRAY_COUNT(value), rows[which].format, newest.value[which]);
        SetTextColor(hdc, rows[which].color);
        ui_text_out(hdc, box.left + pad + (lowRows ? dp(92) : 0), textTop + (lowRows ? 0 : dp(15)), value);

        SelectObject(hdc, border);
        MoveToEx(hdc, chartLeft, top + rowH - 1, nullptr);
        LineTo(hdc, chartLeft + chartWidth, top + rowH - 1);
        const SensorHistoryRange range = sensor_history_range(g_sensorHistory, which, rows[which].minSpan);
        if (!range.valid) continue;
        POINT line[SENSOR_HISTORY_SAMPLES];
        int count = 0;
        for (int i = 0; i < g_sensorHistory.count; ++i) {
            const SensorHistorySample& s = sensor_history_at(g_sensorHistory, i);
            if (s.valid[which])
                line[count++] = { sensor_history_x(newest.timeMs, s.timeMs, chartLeft, chartWidth),
                    sensor_history_y(range, s.value[which], top + dp(lowRows ? 3 : 5), rowH - dp(lowRows ? 7 : 11)) };
            const bool more = i + 1 < g_sensorHistory.count &&
                sensor_history_joined(s, sensor_history_at(g_sensorHistory, i + 1), which);
            if (more) continue;
            if (count > 1) draw_curve_polyline_smooth(hdc, line, count, dp(1), rows[which].color);
            count = 0;
        }
    }
    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(border);
    DeleteObject(fill);
}
