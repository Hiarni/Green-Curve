// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_SENSOR_HISTORY_POLICY_H
#define GREEN_CURVE_SENSOR_HISTORY_POLICY_H

// The last five minutes of three live values for the small chart in the graph.
// Pure: time comes in as milliseconds, positions go out as pixels.

enum SensorHistoryValue {
    SENSOR_HISTORY_TEMPERATURE = 0,
    SENSOR_HISTORY_CLOCK,
    SENSOR_HISTORY_POWER,
    SENSOR_HISTORY_VALUES,
};

enum {
    SENSOR_HISTORY_SPAN_MS = 5 * 60 * 1000,
    SENSOR_HISTORY_MIN_STEP_MS = 900,  // telemetry arrives once a second
    SENSOR_HISTORY_GAP_MS = 5000,      // longer without a sample: no line across
    SENSOR_HISTORY_SAMPLES = 340,
};

struct SensorHistorySample {
    unsigned long long timeMs;
    int value[SENSOR_HISTORY_VALUES];
    bool valid[SENSOR_HISTORY_VALUES];
};

struct SensorHistory {
    SensorHistorySample samples[SENSOR_HISTORY_SAMPLES];
    int first;
    int count;
};

static inline const SensorHistorySample& sensor_history_at(const SensorHistory& h, int index) {
    return h.samples[(h.first + index) % SENSOR_HISTORY_SAMPLES];
}

// False when the sample came too soon after the last one.
static inline bool sensor_history_add(SensorHistory& h, const SensorHistorySample& sample) {
    if (h.count > 0) {
        const unsigned long long last = sensor_history_at(h, h.count - 1).timeMs;
        if (sample.timeMs < last) h.count = 0;
        else if (sample.timeMs - last < SENSOR_HISTORY_MIN_STEP_MS) return false;
    }
    while (h.count > 0 && (h.count == SENSOR_HISTORY_SAMPLES ||
                           sample.timeMs - sensor_history_at(h, 0).timeMs > SENSOR_HISTORY_SPAN_MS)) {
        h.first = (h.first + 1) % SENSOR_HISTORY_SAMPLES;
        --h.count;
    }
    h.samples[(h.first + h.count++) % SENSOR_HISTORY_SAMPLES] = sample;
    return true;
}

struct SensorHistoryRange {
    int low, high;
    bool valid;
};

// The shown range: what was measured, widened around its middle to at least
// `minSpan` so noise does not fill the row.
static inline SensorHistoryRange sensor_history_range(const SensorHistory& h, int which, int minSpan) {
    SensorHistoryRange r = { 0, 0, false };
    for (int i = 0; i < h.count; ++i) {
        const SensorHistorySample& s = sensor_history_at(h, i);
        if (!s.valid[which]) continue;
        if (!r.valid || s.value[which] < r.low) r.low = s.value[which];
        if (!r.valid || s.value[which] > r.high) r.high = s.value[which];
        r.valid = true;
    }
    const int missing = minSpan - (r.high - r.low);
    if (r.valid && missing > 0) {
        r.low -= missing / 2;
        r.high += missing - missing / 2;
    }
    return r;
}

// Right edge = the newest sample.
static inline int sensor_history_x(unsigned long long newestMs, unsigned long long timeMs, int left, int width) {
    const unsigned long long age = newestMs - timeMs;
    return left + width - (int)(age * (unsigned long long)width / SENSOR_HISTORY_SPAN_MS);
}

static inline int sensor_history_y(const SensorHistoryRange& r, int value, int top, int height) {
    return top + height - (int)((long long)(value - r.low) * height / (r.high - r.low));
}

// A line joins two neighbours only when nothing is missing between them.
static inline bool sensor_history_joined(const SensorHistorySample& a, const SensorHistorySample& b, int which) {
    return a.valid[which] && b.valid[which] && b.timeMs - a.timeMs <= SENSOR_HISTORY_GAP_MS;
}

#endif // GREEN_CURVE_SENSOR_HISTORY_POLICY_H
