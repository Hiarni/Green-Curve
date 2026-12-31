// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The two framed groups below the buttons: profiles on the left, everything
// that happens by itself at start or sign-in on the right.

static RECT main_layout_group_rect(const MainLayoutPlan& plan, int group) {
    const int margin = dp(MAIN_LAYOUT_SIDE_MARGIN_LOGICAL);
    const int half = (plan.contentWidth - 2 * margin - dp(12)) / 2;
    RECT rc = { margin, plan.profileY - dp(26), margin + half, plan.sharedY + dp(32) };
    if (group == 1) OffsetRect(&rc, plan.contentWidth - margin - half - rc.left, 0);
    return rc;
}

static void main_layout_draw_groups(HDC hdc) {
    if (!s_mainLayoutHasPlan) return;
    static const char* const titles[2] = { "Profiles", "At start" };
    HPEN pen = CreatePen(PS_SOLID, 1, COL_GRID);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
    HFONT oldFont = (HFONT)SelectObject(hdc, get_ui_font());
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, COL_TEXT);
    for (int group = 0; group < 2; ++group) {
        RECT rc = main_layout_group_rect(s_mainLayoutPlan, group);
        OffsetRect(&rc, -s_mainLayoutScrollX, -s_mainLayoutScrollY);
        RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, dp(8), dp(8));
        TextOutA(hdc, rc.left + dp(12), rc.top + dp(6), titles[group], (int)strlen(titles[group]));
    }
    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}
