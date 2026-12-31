// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// How the GUI takes over the advanced clock domains (XBAR, SYS, VIDEO) of a
// ControlState.  All of them follow one rule: a domain the update carries
// replaces the last known value together with its readback bit, and an editor
// without unsaved edits follows it.  A domain left out of this list keeps the
// value it had before a Reset, and the next Apply writes that value back.

#ifndef GREEN_CURVE_CONTROL_STATE_CLOCK_DOMAINS_H
#define GREEN_CURVE_CONTROL_STATE_CLOCK_DOMAINS_H

#include "gpu_core.h"

static inline void control_state_merge_clock_domains(ControlState* merged,
    const ControlState& update) {
    if (update.hasXbarOffset) {
        merged->hasXbarOffset = true;
        merged->xbarOffsetKhz = update.xbarOffsetKhz;
        merged->xbarOffsetReadbackValid = update.xbarOffsetReadbackValid;
    }
    if (update.hasXbarMsvddOffset) {
        merged->hasXbarMsvddOffset = true;
        merged->xbarMsvddOffsetUv = update.xbarMsvddOffsetUv;
        merged->xbarMsvddOffsetReadbackValid = update.xbarMsvddOffsetReadbackValid;
    }
    if (update.hasSysClkOffset) {
        merged->hasSysClkOffset = true;
        merged->sysClkOffsetKhz = update.sysClkOffsetKhz;
        merged->sysClkOffsetReadbackValid = update.sysClkOffsetReadbackValid;
    }
    if (update.hasVideoClkOffset) {
        merged->hasVideoClkOffset = true;
        merged->videoClkOffsetKhz = update.videoClkOffsetKhz;
        merged->videoClkOffsetReadbackValid = update.videoClkOffsetReadbackValid;
    }
}

// `App` is the GUI's AppData; the regression harness passes the same fields.
template <class App>
static inline void control_state_adopt_clock_domains(App* app,
    const ControlState& update, bool updateGui) {
    if (update.hasXbarOffset) {
        app->xbarFreqOffsetKhz = update.xbarOffsetKhz;
        app->xbarFreqReadbackValid = update.xbarOffsetReadbackValid;
        if (updateGui) app->guiXbarOffsetKhz = update.xbarOffsetKhz;
    }
    if (update.hasXbarMsvddOffset) {
        app->xbarMsvddOffsetUv = update.xbarMsvddOffsetUv;
        app->xbarMsvddReadbackValid = update.xbarMsvddOffsetReadbackValid;
        if (updateGui) app->guiXbarMsvddOffsetUv = update.xbarMsvddOffsetUv;
    }
    if (update.hasSysClkOffset) {
        app->sysClkFreqOffsetKhz = update.sysClkOffsetKhz;
        app->sysClkFreqReadbackValid = update.sysClkOffsetReadbackValid;
        if (updateGui) app->guiSysClkOffsetKhz = update.sysClkOffsetKhz;
    }
    if (update.hasVideoClkOffset) {
        app->videoClkFreqOffsetKhz = update.videoClkOffsetKhz;
        app->videoClkFreqReadbackValid = update.videoClkOffsetReadbackValid;
        if (updateGui) app->guiVideoClkOffsetKhz = update.videoClkOffsetKhz;
    }
}

#endif  // GREEN_CURVE_CONTROL_STATE_CLOCK_DOMAINS_H
