// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// 15409: the German terminal interface fits.  No translation is cut off where
// the English text fits, and no button covers another one.

#include "gpu_core.h"
#include "service_protocol.h"
#include "desired_settings_ui_policy.h"
#include "linux_tui_layout.h"
#include "linux_tui_text.h"

#include <cstdio>
#include <memory>

namespace {

bool buttons_overlap(const TuiLayout& layout) {
    for (size_t i = 0; i < layout.actions.size(); ++i)
        for (size_t j = i + 1; j < layout.actions.size(); ++j) {
            const ClickAction& a = layout.actions[i];
            const ClickAction& b = layout.actions[j];
            // A panel may lie under its buttons; two buttons share one row only.
            if (a.y1 != a.y2 || b.y1 != b.y2 || a.y1 != b.y1) continue;
            if (a.x1 <= b.x2 && b.x1 <= a.x2) return true;
        }
    return false;
}

int check(const TuiViewModel& vm, int width, int height, const char* view) {
    TuiLayout english{}, german{};
    tui_text().set(ui_text::ENGLISH);
    build_tui_layout(vm, width, height, &english);
    tui_text().set(ui_text::GERMAN);
    build_tui_layout(vm, width, height, &german);
    tui_text().set(ui_text::ENGLISH);
    int failure = 0;
    for (const std::string& text : german.cutTranslations) {
        std::fprintf(stderr, "cut at %dx%d %s: %s\n", width, height, view, text.c_str());
        failure = 15409;
    }
    if (english.actions.size() != german.actions.size() ||
        (buttons_overlap(german) && !buttons_overlap(english))) {
        std::fprintf(stderr, "buttons differ at %dx%d %s\n", width, height, view);
        failure = 15409;
    }
    return failure;
}

}  // namespace

int run_tui_translation_tests() {
    if (!tui_locale_is_german("", nullptr, "de_AT.UTF-8") || tui_locale_is_german("C", "de_DE", "de_DE") ||
        tui_locale_is_german(nullptr, nullptr, nullptr)) return 15409;
    auto response = std::make_unique<ServiceResponse>();
    auto desired = std::make_unique<DesiredSettings>();
    initialize_desired_settings_defaults(desired.get());
    ServiceSnapshot& s = response->snapshot;
    response->magic = SERVICE_PROTOCOL_MAGIC;
    response->version = SERVICE_PROTOCOL_VERSION;
    response->status = SERVICE_STATUS_OK;
    response->state.gpuPhase = SERVICE_GPU_PHASE_READY;
    s.initialized = s.loaded = 1;
    s.adapterCount = 1;
    s.adapters[0].valid = 1;
    s.numPopulated = 40;
    s.health.vfSnapshotFresh = 1;
    s.health.availableMutationDomains = SERVICE_MUTATION_DOMAIN_ALL;
    s.fanSupported = s.fanRangeKnown = 1;
    s.fanCount = 1;
    s.fanMaxPct = 100;
    for (int i = 0; i < 40; ++i) {
        s.curve[i].volt_uV = (650u + (unsigned)i * 12u) * 1000u;
        s.curve[i].freq_kHz = (600u + (unsigned)i * 30u) * 1000u;
    }
    int failure = 0;
    const int sizes[][2] = { {40, 8}, {60, 20}, {72, 24}, {80, 24}, {100, 30}, {120, 40}, {140, 40}, {200, 50} };
    for (const auto& size : sizes)
        for (int tab = TUI_TAB_VF; tab <= TUI_TAB_ADVANCED; ++tab)
            for (int variant = 0; variant < 7; ++variant) {
                TuiViewModel vm = {};
                vm.desired = desired.get();
                vm.service = response.get();
                vm.serviceOnline = variant != 1;
                vm.draftAttached = true;
                vm.dirty = variant == 2;
                vm.currentSlot = 2;
                vm.editorSlot = variant == 2 ? 3 : variant == 1 ? 0 : 2;
                vm.tab = (TuiTab)tab;
                vm.selectedGpu = "0000:01:00.0 NVIDIA GeForce RTX 5070";
                vm.gpuCount = 1;
                vm.showSensors = variant == 0;
                vm.focusIndex = -1;
                vm.configPath = "config.ini";
                vm.profileLoadPending = variant == 3;
                vm.pendingProfileSlot = vm.pendingSaveSlot = 3;
                vm.saveConfirmPending = variant == 4 || variant == 5;
                if (variant == 5) vm.editorSlot = 0;
                vm.startupPolicyMode = variant == 6 ? SERVICE_STARTUP_POLICY_NONE : SERVICE_STARTUP_POLICY_RESTORE_LAST;
                static const char* const names[] = { "ready", "offline", "draft", "load", "save", "save empty", "startup" };
                if (int result = check(vm, size[0], size[1], names[variant])) failure = result;
            }
    return failure;
}
