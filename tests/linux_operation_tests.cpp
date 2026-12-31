// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Operating Green Curve on Linux, assertion codes 15314-15329: edits of an
// exactly stored profile, command line requests, terminal input and the files
// a command leaves behind.  Everything here is host-independent; the parts that
// need a real file system run in linux_gpu_selection_store_regression.cpp.

// The Linux program's own functions, under names no other test can clash with.
#define parse_linux_cli_options lot_parse_linux_cli_options
#define linux_cli_request_shape lot_linux_cli_request_shape
#define merge_linux_cli_desired_settings lot_merge_linux_cli_desired_settings
#define print_linux_help lot_print_linux_help
#define merge_desired_settings lot_merge_desired_settings
#define desired_has_any_action lot_desired_has_any_action
#define parse_linux_gpu_bdf lot_parse_linux_gpu_bdf
#define parse_fan_mode_config_value lot_parse_fan_mode_config_value
#define argument_requires_value lot_argument_requires_value
#define clamp_percent lot_clamp_percent
#define starts_with lot_starts_with

#include "linux_cli_options.cpp"
#include "gui_editor_base_policy.h"
#include "linux_asset_escaping_policy.h"
#include "linux_atomic_write_policy.h"
#include "linux_tui_input_parse.h"
#include "profile_text_validation.h"
#include "profile_desired_ini_ext.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

bool parse_linux_gpu_bdf(const char*, GpuAdapterInfo*) { return false; }
bool parse_fan_mode_config_value(const char*, int*) { return false; }
bool argument_requires_value(int argc, int index) { return index + 1 < argc; }
int clamp_percent(int value) { return value < 0 ? 0 : value > 100 ? 100 : value; }
bool starts_with(const char* text, const char* prefix) { return strncmp(text, prefix, strlen(prefix)) == 0; }
bool desired_has_any_action(const DesiredSettings* d) {
    if (d->hasGpuOffset || d->hasMemOffset || d->hasPowerLimit || d->hasFan) return true;
    for (int i = 0; i < VF_NUM_POINTS; ++i)
        if (desired_curve_point_present(d, i)) return true;
    return false;
}
void merge_desired_settings(DesiredSettings* base, const DesiredSettings* incoming) {
    if (incoming->hasGpuOffset) {
        base->hasGpuOffset = 1;
        base->gpuOffsetMHz = incoming->gpuOffsetMHz;
        base->gpuOffsetExcludeLowCount = incoming->gpuOffsetExcludeLowCount;
    }
    if (incoming->hasMemOffset) { base->hasMemOffset = 1; base->memOffsetMHz = incoming->memOffsetMHz; }
    desired_merge_authoring_override(base, incoming);
}

namespace {

// A profile as a voltage-bound document leaves it: every value exact.
DesiredSettings exact_profile() {
    DesiredSettings d{};
    initialize_desired_settings_defaults(&d);
    d.applicationScope = DESIRED_SCOPE_REPLACE_PROFILE;
    d.authoring.topologyBound = 1;
    d.authoring.topologyCount = 40;
    for (int i = 0; i < 40; ++i) d.authoring.voltageUv[i] = 600000 + i * 10000;
    d.hasGpuOffset = 1; d.gpuOffsetMHz = 150;
    d.authoring.graphicsPrecise = 1; d.authoring.graphicsOffsetHz = 150500000;
    d.hasCurvePoint[10] = 1; d.curvePointMHz[10] = 1900;
    d.authoring.pointFrequencyPrecise[10] = 1; d.authoring.pointFrequencyHz[10] = 1900250000;
    d.curvePointCaptured[20] = 1; d.curvePointCapturedOffsetHz[20] = 45000000;
    d.curvePointCaptured[25] = 1; d.curvePointCapturedOffsetHz[25] = 60000000;
    d.hasLock = 1; d.lockCi = 30; d.lockMHz = 2800; d.lockMode = LOCK_MODE_FLATTEN; d.lockTracksAnchor = 1;
    d.authoring.lockPrecise = 1; d.authoring.lockFrequencyHz = 2800500000LL;
    return d;
}

DesiredSettings point_excluding_profile() {
    DesiredSettings d = exact_profile();
    d.authoring.identityExclusions = 1;
    d.authoring.graphicsExcluded[10] = 1;
    return d;
}

bool savable(const DesiredSettings& d) {
    char why[256] = {};
    return desired_ini_validate_for_save(&d, why, sizeof(why));
}

int edits() {
    const DesiredSettings exact = exact_profile();
    if (!savable(exact) || !savable(point_excluding_profile())) return 15314;
    DesiredSettings d = exact;
    desired_edit_gpu_offset_mhz(&d, 200);
    if (!savable(d) || d.gpuOffsetMHz != 200 || d.authoring.graphicsPrecise) return 15314;
    d = exact;
    desired_edit_gpu_excluded_low(&d, 12);
    if (!savable(d) || d.gpuOffsetExcludeLowCount != 12 || d.gpuOffsetMHz != 150) return 15314;
    d = exact;
    desired_edit_curve_point_mhz(&d, 10, 1950);
    desired_edit_curve_point_mhz(&d, 20, 2100);  // was a captured offset
    if (!savable(d) || desired_absolute_hz(d, 10) != 1950000000LL || d.curvePointCaptured[20] ||
        desired_absolute_hz(d, 20) != 2100000000LL) return 15314;
    d = exact;
    desired_edit_lock_mhz(&d, 2700);
    if (!savable(d) || desired_lock_hz(d) != 2700000000LL) return 15314;
    d = exact;
    desired_edit_lock_set(&d, 22, 2500, LOCK_MODE_HARD);  // before a captured point
    if (!savable(d) || d.lockCi != 22 || !d.curvePointCaptured[20] || d.curvePointCaptured[25]) return 15314;
    desired_edit_lock_release(&d);
    if (!savable(d) || d.hasLock || d.lockCi != -1) return 15314;

    // 15339: a lock only hides captured points; removing or moving it shows them.
    DesiredSettings open = exact;
    desired_edit_lock_release(&open);
    DesiredLockedPoints<DesiredSettings> locked{};
    const auto samePoints = [&](const DesiredSettings& other) {
        for (int i = 0; i < VF_NUM_POINTS; ++i)
            if (other.curvePointCaptured[i] != open.curvePointCaptured[i] ||
                other.curvePointCapturedOffsetHz[i] != open.curvePointCapturedOffsetHz[i] ||
                other.hasCurvePoint[i] != open.hasCurvePoint[i]) return false;
        return true;
    };
    d = open;
    desired_edit_lock_set(&d, 15, 2500, LOCK_MODE_FLATTEN, &locked);
    if (!savable(d) || d.curvePointCaptured[20] || d.curvePointCaptured[25] || !locked.held) return 15339;
    desired_edit_lock_set(&d, 15, 2500, LOCK_MODE_HARD, &locked);
    desired_edit_lock_set(&d, 22, 2500, LOCK_MODE_HARD, &locked);
    if (!savable(d) || !d.curvePointCaptured[20] || d.curvePointCaptured[25]) return 15339;
    desired_edit_lock_release(&d, &locked);
    if (!savable(d) || !samePoints(d)) return 15339;
    desired_edit_lock_set(&d, 15, 2500, LOCK_MODE_FLATTEN, &locked);
    desired_edit_curve_point_mhz(&d, 25, 2300);  // the user's newer target wins
    desired_edit_lock_release(&d, &locked);
    if (!savable(d) || !d.curvePointCaptured[20] || d.curvePointCaptured[25] || d.curvePointMHz[25] != 2300) return 15339;

    // The offset alone keeps the points a profile leaves out one by one.
    d = point_excluding_profile();
    desired_edit_gpu_offset_mhz(&d, 90);
    if (!savable(d) || !d.authoring.graphicsExcluded[10] || desired_graphics_hz(d) != 90000000LL) return 15315;
    desired_edit_gpu_excluded_low(&d, 5);
    if (!savable(d) || d.authoring.identityExclusions || d.authoring.graphicsExcluded[10]) return 15315;
    GuiEditorEdits offsetOnly{};
    offsetOnly.gpuOffset = true;
    DesiredSettings editor{}, out{};
    editor.hasGpuOffset = 1; editor.gpuOffsetMHz = 60;
    char why[128] = {};
    if (!gui_editor_overlay(point_excluding_profile(), editor, offsetOnly, &out, why, sizeof(why)) ||
        !out.authoring.graphicsExcluded[10] || desired_graphics_hz(out) != 60000000LL) return 15315;

    // A point the profile's voltage binding does not hold cannot be added.
    d = exact;
    desired_edit_curve_point_mhz(&d, 90, 2900);
    if (desired_edit_consistent(&d) || savable(d)) return 15316;
    // An unusable fan curve is named, not replaced by the default one.
    d = exact;
    d.hasFan = 1; d.fanMode = FAN_MODE_CURVE; d.fanAuto = 0;
    for (auto& point : d.fanCurve.points) point.enabled = 0;
    if (!desired_ini_validate_loaded(&d, why, sizeof(why)) || desired_ini_validate_for_save(&d, why, sizeof(why)) ||
        !strstr(why, "fan curve")) return 15316;
    d.fanMode = FAN_MODE_AUTO; d.fanAuto = 1;
    if (!savable(d)) return 15316;
    return 0;
}

bool parse(std::vector<const char*> words, LinuxCliOptions& options) {
    std::vector<char*> argv{const_cast<char*>("greencurve")};
    for (const char* word : words) argv.push_back(const_cast<char*>(word));
    options = LinuxCliOptions{};
    return parse_linux_cli_options((int)argv.size(), argv.data(), &options);
}

bool merged(std::vector<const char*> words, DesiredSettings& base) {
    auto options = std::make_unique<LinuxCliOptions>();
    char why[192] = {};
    return parse(words, *options) && merge_linux_cli_desired_settings(&base, options.get(), why, sizeof(why));
}

int command_line() {
    // One half of the offset named on the command line leaves the other alone.
    const auto stored = [] {
        DesiredSettings d{};
        initialize_desired_settings_defaults(&d);
        d.hasGpuOffset = 1; d.gpuOffsetMHz = 200; d.gpuOffsetExcludeLowCount = 40;
        return d;
    };
    DesiredSettings d = stored();
    if (!merged({"--apply-config", "--gpu-offset", "150"}, d) || d.gpuOffsetMHz != 150 ||
        d.gpuOffsetExcludeLowCount != 40) return 15317;
    d = stored();
    if (!merged({"--save-config", "--gpu-offset-exclude-low-70"}, d) || d.gpuOffsetMHz != 200 ||
        d.gpuOffsetExcludeLowCount != 70) return 15317;
    d = stored();
    if (!merged({"--dump", "--gpu-offset-include-low-70", "--gpu-offset", "80"}, d) || d.gpuOffsetMHz != 80 ||
        d.gpuOffsetExcludeLowCount != 0) return 15317;
    d = stored();
    if (!merged({"--apply-config", "--mem-offset", "500"}, d) || d.gpuOffsetMHz != 200 ||
        d.gpuOffsetExcludeLowCount != 40 || d.memOffsetMHz != 500) return 15317;
    d = point_excluding_profile();
    if (!merged({"--save-config", "--gpu-offset", "100"}, d) || !savable(d) ||
        !d.authoring.graphicsExcluded[10] || desired_graphics_hz(d) != 100000000LL) return 15318;
    DesiredSettings replacement{};
    replacement.hasGpuOffset = 1; replacement.gpuOffsetMHz = 30;
    d = point_excluding_profile();
    merge_desired_settings(&d, &replacement);
    if (!savable(d) || d.authoring.graphicsExcluded[10]) return 15318;

    // Values nothing would use are refused instead of opening the terminal UI.
    auto held = std::make_unique<LinuxCliOptions>();
    LinuxCliOptions& options = *held;
    if (parse({"--gpu-offset", "100"}, options) || !strstr(options.error, "--apply-config") ||
        parse({"--reset"}, options) || parse({"--tui", "--point76", "2850"}, options) ||
        !parse({"--profile", "2"}, options) || !parse({}, options) ||
        !parse({"--reset", "--save-config"}, options) || !parse({"--reset", "--apply-config"}, options)) return 15319;
    if (parse({"--reset", "--apply-config", "--profile", "2"}, options) || !strstr(options.error, "--profile") ||
        !parse({"--reset", "--apply-config", "--profile", "2", "--save-config"}, options)) return 15320;
    if (!parse({"--reset", "--apply-config"}, options) ||
        !linux_cli_is_plain_reset(linux_cli_request_shape(options)) ||
        !parse({"--reset", "--apply-config", "--power-limit", "90"}, options) ||
        linux_cli_is_plain_reset(linux_cli_request_shape(options))) return 15320;

    // Applying an empty slot or a missing file is an error unless the named
    // values are the whole request.
    const auto needs = [&](std::vector<const char*> words) {
        return parse(words, options) && linux_cli_apply_needs_saved_profile(linux_cli_request_shape(options));
    };
    if (!needs({"--apply-config"}) || !needs({"--apply-config", "--profile", "3"}) ||
        !needs({"--apply-config", "--profile", "3", "--gpu-offset", "50"}) ||
        !needs({"--apply-config", "--config", "typo.ini", "--gpu-offset", "50"}) ||
        needs({"--apply-config", "--gpu-offset", "50"}) ||
        needs({"--save-config", "--profile", "3", "--gpu-offset", "50"}) ||
        needs({"--save-config", "--apply-config", "--profile", "3", "--gpu-offset", "50"}) ||
        needs({"--reset", "--apply-config"})) return 15321;
    return 0;
}

int terminal_input() {
    const auto next = [](std::string& buffer, TuiInputEvent& event) { return tui_parse_next_event(&buffer, &event); };
    TuiInputEvent event{};
    std::string buffer = "\x1bg";
    if (!next(buffer, event) || event.type != TUI_INPUT_NONE || !buffer.empty()) return 15322;
    buffer = "\x1bg\x1b[<0;10;5M";
    if (!next(buffer, event) || event.type != TUI_INPUT_NONE || !next(buffer, event) ||
        event.type != TUI_INPUT_MOUSE || event.mouseX != 10 || event.mouseY != 5 || !buffer.empty()) return 15322;
    buffer = "\x1b\x1b";
    if (!next(buffer, event) || event.type != TUI_INPUT_ESCAPE || buffer.size() != 1 || next(buffer, event)) return 15322;
    // 15340: Alt+arrow is an arrow, not an Esc that ends the program.
    for (const char* arrow : {"\x1b\x1b[A", "\x1b\x1bOA"}) {
        buffer = std::string(arrow).substr(0, 3);
        if (next(buffer, event) || buffer.size() != 3) return 15340;
        buffer = arrow;
        if (!next(buffer, event) || event.type != TUI_INPUT_UP || !buffer.empty()) return 15340;
    }
    buffer = "\x1b\x1b[<0;10;5M";
    if (!next(buffer, event) || event.type != TUI_INPUT_ESCAPE || !next(buffer, event) ||
        event.type != TUI_INPUT_MOUSE || !buffer.empty()) return 15340;
    // 15341: a profile name cannot carry a terminal's control characters.
    if (profile_utf8_valid("a\xC2\x9B" "2J", 5) || profile_utf8_valid("a\x1b[2J", 5) ||
        !profile_utf8_valid("a\xC2\xA0\xC3\xBC", 5)) return 15341;
    buffer = "\x1b[";  // the rest is still on its way
    if (next(buffer, event) || buffer.size() != 2) return 15322;
    buffer += "A";
    if (!next(buffer, event) || event.type != TUI_INPUT_UP) return 15322;
    buffer = "\x1bOP";
    if (!next(buffer, event) || event.type != TUI_INPUT_F1) return 15322;
    return 0;
}

int files() {
    std::string path;
    if (!linux_asset_absolute_path("my.ini", "/home/user", &path) || path != "/home/user/my.ini" ||
        !linux_asset_absolute_path("././x/my.ini", "/", &path) || path != "/x/my.ini" ||
        !linux_asset_absolute_path("/etc/a.ini", nullptr, &path) || path != "/etc/a.ini" ||
        linux_asset_absolute_path("my.ini", nullptr, &path) ||
        linux_asset_absolute_path("my.ini", "(unreachable)/x", &path) ||
        linux_asset_absolute_path("", "/home/user", &path)) return 15323;
    // Root in a user's folder hands the file over; nowhere else.
    if (!linux_atomic_write_keeps_owner(0, true, 1000, 1000) || !linux_atomic_write_keeps_owner(0, false, 0, 1000) ||
        linux_atomic_write_keeps_owner(0, true, 1001, 1000) || linux_atomic_write_keeps_owner(0, true, 1000, 0) ||
        linux_atomic_write_keeps_owner(0, false, 0, 0) || linux_atomic_write_keeps_owner(1000, true, 1000, 1000))
        return 15324;
    return 0;
}

}  // namespace

int run_linux_operation_tests() {
    if (int failure = edits()) return failure;
    if (int failure = command_line()) return failure;
    if (int failure = terminal_input()) return failure;
    return files();
}
