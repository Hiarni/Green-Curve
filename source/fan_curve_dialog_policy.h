// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The decisions of the fan-curve editor that need no window: which values a
// point may take between its enabled neighbours, and which poll intervals the
// list has to offer.
#ifndef GREEN_CURVE_FAN_CURVE_DIALOG_POLICY_H
#define GREEN_CURVE_FAN_CURVE_DIALOG_POLICY_H

#include "gpu_core.h"

enum FanPointField { FAN_POINT_TEMPERATURE, FAN_POINT_PERCENT };

// The range between the enabled neighbours; temperatures must differ from them,
// duties may repeat.  False when the neighbours leave no room: the range is then
// one value for the error text, and nothing may be corrected to it.
static inline bool fan_dialog_point_range(const FanCurveConfig* curve, int point,
                                          FanPointField field, int* minimumOut, int* maximumOut) {
    int minimum = 0, maximum = 100;
    const int gap = field == FAN_POINT_TEMPERATURE ? 1 : 0;
    for (int i = point - 1; curve && i >= 0; i--) {
        if (!curve->points[i].enabled) continue;
        minimum = (gap ? curve->points[i].temperatureC : curve->points[i].fanPercent) + gap;
        break;
    }
    for (int i = point + 1; curve && i < FAN_CURVE_MAX_POINTS; i++) {
        if (!curve->points[i].enabled) continue;
        maximum = (gap ? curve->points[i].temperatureC : curve->points[i].fanPercent) - gap;
        break;
    }
    if (minimum < 0) minimum = 0;
    if (maximum > 100) maximum = 100;
    const bool room = maximum >= minimum;
    if (minimumOut) *minimumOut = minimum;
    if (maximumOut) *maximumOut = room ? maximum : minimum;
    return room;
}

// The usual intervals plus the one the curve has: every 250 ms step is valid in
// a profile, and a value missing from the list would be replaced by another.
static inline bool fan_dialog_offers_interval(int intervalMs, int currentMs) {
    if (intervalMs == currentMs || intervalMs <= 1000) return true;
    return intervalMs % 1000 == 0 || intervalMs == 1500;
}

#endif // GREEN_CURVE_FAN_CURVE_DIALOG_POLICY_H
