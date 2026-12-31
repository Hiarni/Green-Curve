// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_GRAPH_INTERACTION_POLICY_H
#define GREEN_CURVE_GRAPH_INTERACTION_POLICY_H

// Mouse on the VF graph: which point is meant, and which clock a drag asks for.
// Pure, so the same transform the graph was painted with can be tested without
// a window.  Coordinates are content pixels (before scrolling).

struct GraphView {
    bool valid;
    int left, top, width, height;
    int minMv, maxMv, minMHz, maxMHz;
};

struct GraphPoint {
    int x, y;
    int visibleIndex;
    unsigned int mhz;
};

enum {
    GRAPH_HIT_RADIUS_LOGICAL = 9,
    GRAPH_DRAG_THRESHOLD_LOGICAL = 4,
    // The clock grid of the driver; finer values are rounded by it anyway.
    GRAPH_DRAG_STEP_MHZ = 15,
};

static inline int graph_clamp(int value, int lo, int hi) {
    return value < lo ? lo : value > hi ? hi : value;
}

static inline int graph_view_x(const GraphView& v, int mv) {
    return v.left + (int)((long long)(graph_clamp(mv, v.minMv, v.maxMv) - v.minMv) * v.width / (v.maxMv - v.minMv));
}

static inline int graph_view_y(const GraphView& v, int mhz) {
    return v.top + v.height -
        (int)((long long)(graph_clamp(mhz, v.minMHz, v.maxMHz) - v.minMHz) * v.height / (v.maxMHz - v.minMHz));
}

// The nearest point within the radius, or -1.
static inline int graph_nearest_point(const GraphPoint* points, int count, int x, int y, int radius) {
    int best = -1;
    long long bestDistance = (long long)radius * radius;
    for (int i = 0; points && i < count; ++i) {
        const long long dx = points[i].x - x, dy = points[i].y - y;
        const long long distance = dx * dx + dy * dy;
        if (distance > bestDistance || (best >= 0 && distance == bestDistance)) continue;
        best = i;
        bestDistance = distance;
    }
    return best;
}

// While a point is dragged the axis stays: a new scale would move the point away
// from the mouse and turn the same way of the mouse into another clock.
static inline void graph_hold_axis(const GraphView& pressed, bool dragging, int* minMHz, int* maxMHz) {
    if (!dragging || !pressed.valid) return;
    *minMHz = pressed.minMHz;
    *maxMHz = pressed.maxMHz;
}

// A press that barely moved is a click.
static inline bool graph_drag_started(int dy, int threshold) {
    return dy >= threshold || dy <= -threshold;
}

// The start clock plus whole steps of what the mouse travelled.  A drag back to
// where it began gives the start clock again.
static inline unsigned int graph_drag_mhz(const GraphView& v, unsigned int startMHz, int startY, int y) {
    if (!v.valid || v.height <= 0) return startMHz;
    const long long moved = (long long)(startY - y) * (v.maxMHz - v.minMHz);
    const long long step = (long long)GRAPH_DRAG_STEP_MHZ * v.height;
    const long long steps = moved >= 0 ? (moved + step / 2) / step : -((-moved + step / 2) / step);
    const long long target = (long long)startMHz + steps * GRAPH_DRAG_STEP_MHZ;
    if (target < GRAPH_DRAG_STEP_MHZ) return startMHz < (unsigned)GRAPH_DRAG_STEP_MHZ ? startMHz : (unsigned)GRAPH_DRAG_STEP_MHZ;
    return target > v.maxMHz ? (startMHz > (unsigned)v.maxMHz ? startMHz : (unsigned)v.maxMHz) : (unsigned)target;
}

// Where a box of this size goes beside a point without leaving the plot: left of
// it, where a rising curve leaves room.
static inline int graph_box_left(const GraphView& v, int pointX, int boxWidth, int gap) {
    const int left = pointX - gap - boxWidth;
    return left >= v.left ? left : pointX + gap;
}

static inline int graph_box_top(const GraphView& v, int pointY, int boxHeight) {
    return graph_clamp(pointY - boxHeight / 2, v.top, v.top + v.height - boxHeight);
}

#endif // GREEN_CURVE_GRAPH_INTERACTION_POLICY_H
