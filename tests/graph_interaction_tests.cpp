// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// 15411: the mouse on the VF graph means the point it is over, and a drag asks
// for whole clock steps that lead back to the start clock.
// 15412: one field or one drag is one undo step, the oldest goes first.
// 15414: names of the profile slots.
// 15415: the question whether to keep applied settings.
// 15416: a card this version does not know: what counts as a real curve, the write test, the report.
// 15421: a write refused because the driver restarts is repeated only after a full read.
// 15413: five minutes of values, no line across a gap, noise does not fill the row.

#include "editor_undo_policy.h"
#include "graph_interaction_policy.h"
#include "gui_mutation_queue_policy.h"
#include "gpu_core.h"
#include "service_protocol.h"
#include "gui_service_model.h"
#include "keep_settings_policy.h"
#include "new_card_policy.h"
#include "profile_name_policy.h"
#include "sensor_history_policy.h"

#include <string.h>

namespace {
struct KeepDesired {
    bool hasFan = false, fanAuto = false, resetOcBeforeApply = false;
    int fanMode = 0, fanPercent = 0, fanCurve = 0, applicationScope = 0, memory = 0;
};
bool keep_equal(const KeepDesired* a, const KeepDesired* b) {
    return a->hasFan == b->hasFan && a->fanAuto == b->fanAuto && a->fanMode == b->fanMode && a->fanPercent == b->fanPercent &&
        a->fanCurve == b->fanCurve && a->applicationScope == b->applicationScope && a->memory == b->memory &&
        a->resetOcBeforeApply == b->resetOcBeforeApply;
}
struct NewCardPoint { unsigned freq_kHz, volt_uV; };
int run_new_card_tests() {
    NewCardPoint curve[40] = {};
    for (int i = 2; i < 34; ++i) curve[i] = { 500000u + 30000u * (unsigned)i, 450000u + 10000u * (unsigned)i };
    NewCardFacts facts;
    new_card_judge_curve(curve, 40, &facts);
    if (!facts.curvePlausible || facts.points != 32 || facts.firstMv != 470 || facts.lastMv != 780 || facts.maxMhz != 1490) return 15416;
    if (new_card_reads_fine(facts)) return 15416;  // the rest was not read
    // Numbers from a wrong layout: voltages that fall, clocks no card has, almost nothing there.
    NewCardPoint wrong[40];
    const auto plausible = [&wrong]() { NewCardFacts f; new_card_judge_curve(wrong, 40, &f); return f.curvePlausible; };
    memcpy(wrong, curve, sizeof(wrong)); wrong[20].volt_uV = 400000u;
    if (plausible()) return 15416;
    memcpy(wrong, curve, sizeof(wrong)); wrong[20].freq_kHz = 4000000000u;
    if (plausible()) return 15416;
    memcpy(wrong, curve, sizeof(wrong)); for (int i = 12; i < 40; ++i) wrong[i] = {};
    if (plausible()) return 15416;

    // The point stays above its left neighbour after one step; a flat curve has none.
    if (new_card_test_point(curve, 40) != 17) return 15416;
    memcpy(wrong, curve, sizeof(wrong)); wrong[17].freq_kHz = wrong[16].freq_kHz + 15000u;
    if (new_card_test_point(wrong, 40) != 18) return 15416;
    for (auto& p : wrong) if (p.freq_kHz) p.freq_kHz = 1800000u;
    if (new_card_test_point(wrong, 40) != -1) return 15416;
    if (!new_card_test_arrived(2000, 1985, 0, 0) || !new_card_test_arrived(2000, 1990, 0, 0) || new_card_test_arrived(2000, 2000, 0, 0) ||
        new_card_test_arrived(2000, 1970, 0, 0) || !new_card_test_arrived(2000, 1970, 30000, 15000)) return 15416;

    // Never a write to another card, never over a newer choice.
    if (new_card_next(false, false, true) != NEW_CARD_NEXT_LOST || new_card_next(true, true, true) != NEW_CARD_NEXT_WAIT ||
        new_card_next(true, false, false) != NEW_CARD_NEXT_WAIT || new_card_next(true, false, true) != NEW_CARD_NEXT_RESTORE) return 15416;
    // A restore that never arrived is repeated; one refused with nothing changed is no loss.
    if (new_card_restored(false, true, true) != NEW_CARD_RESTORE_AGAIN || new_card_restored(false, false, true) != NEW_CARD_RESTORE_FAILED ||
        new_card_restored(false, false, false) != NEW_CARD_RESTORED || new_card_restored(true, false, true) != NEW_CARD_RESTORED) return 15416;
    // A service that hangs answers "unknown" again and again while the card looks ready: that ends after the
    // wait, closing or not.  A card that is only gone is waited for until somebody closes.
    if (!new_card_give_up(false, true, true, false) || !new_card_give_up(false, false, false, true) ||
        new_card_give_up(false, false, false, false) || new_card_give_up(false, false, true, true) || new_card_give_up(true, true, false, true)) return 15416;
    const unsigned fan = SERVICE_MUTATION_DOMAIN_FAN, curveArea = SERVICE_MUTATION_DOMAIN_VF_CURVE;
    if (!new_card_foreign_settings(fan, 0) || !new_card_foreign_settings(curveArea, fan) || new_card_foreign_settings(fan, fan) ||
        new_card_foreign_settings(0, 0) || new_card_foreign_settings(curveArea, SERVICE_MUTATION_DOMAIN_GPU_OFFSET) ||
        !new_card_foreign_settings(SERVICE_MUTATION_DOMAIN_POWER | curveArea, curveArea)) return 15416;

    if (new_card_driver_text((32u << 16) | 0u, (15u << 16) | 9186u) != "591.86" || new_card_driver_text(0, 0) != "unknown" ||
        new_card_driver_text((32u << 16) | 0u, (16u << 16) | 1240u) != "612.40") return 15416;
    if (new_card_key(0x2F0410DEu, 0x123u) != "2F0410DE_00000123") return 15416;
    NewCardReport report = { "1.0", "NVIDIA GeForce RTX 6070", 0x2F0410DEu, 0xA1u, 0x1C0u, "612.40", "Windows 11 (26200)", facts, NEW_CARD_TEST_PASSED };
    const std::string text = new_card_report_text(report);
    if (text.find("10DE:2F04 rev A1, architecture 0x000001C0") == std::string::npos || text.find("32 points, 470 to 780 mV") == std::string::npos ||
        text.find("-15 MHz arrived, everything restored") == std::string::npos || text.find("clocks MISSING") == std::string::npos) return 15416;
    return 0;
}
int run_keep_settings_tests() {
    if (keep_settings_seconds_left(0) != KEEP_SETTINGS_SECONDS || keep_settings_seconds_left(19001) != 1 ||
        keep_settings_seconds_left(20000) != 0 || keep_settings_seconds_left(9000000) != 0) return 15415;
    // No answer in time goes back; a restarting card or a running write only delays it.
    if (keep_settings_step(false, true, true, false, false) != KEEP_SETTINGS_WAIT ||
        keep_settings_step(true, true, true, false, false) != KEEP_SETTINGS_REVERT ||
        keep_settings_step(true, true, false, false, false) != KEEP_SETTINGS_WAIT ||
        keep_settings_step(true, true, true, true, false) != KEEP_SETTINGS_WAIT ||
        keep_settings_step(true, false, true, false, false) != KEEP_SETTINGS_DROP) return 15415;
    // Something newer from elsewhere stays; before the time is up nothing is decided.
    if (keep_settings_step(true, true, true, false, true) != KEEP_SETTINGS_DROP || keep_settings_step(false, true, true, false, true) != KEEP_SETTINGS_WAIT ||
        keep_settings_step(true, true, false, false, true) != KEEP_SETTINGS_WAIT) return 15415;
    // A Reset from elsewhere is newer, settings given up after a crash are not.
    if (!keep_settings_newer(false, false, false) || keep_settings_newer(false, false, true) || keep_settings_newer(true, false, false) ||
        !keep_settings_newer(true, true, true)) return 15415;
    if (keep_settings_late_over(60000, false, 0) || keep_settings_late_over(60000, true, 5000) || !keep_settings_late_over(60000, true, 15001) ||
        !keep_settings_late_over(120001, false, 0)) return 15415;
    // Closing waits for a card that restarts, not for one that is gone.
    if (!gui_close_waits_for_card(true, 29999) || gui_close_waits_for_card(true, 30000) || gui_close_waits_for_card(false, 0)) return 15415;
    // The pipe was gone when the way back was sent: nothing ran, so it is tried again.
    if (!gui_mutation_not_reached(true, true, false, false, false) || gui_mutation_not_reached(true, true, false, true, false) ||
        gui_mutation_not_reached(true, true, true, false, false) || !gui_mutation_not_reached(false, true, true, true, false) ||
        !gui_mutation_not_reached(true, false, false, false, false) || !gui_mutation_not_reached(true, true, true, true, true)) return 15415;
    // The driver restarted during the Apply: the question still comes.
    if (!keep_settings_ask_later(false, true, false, false) || !keep_settings_ask_later(false, false, true, false) ||
        !keep_settings_ask_later(false, false, false, true) || keep_settings_ask_later(true, true, true, true) ||
        keep_settings_ask_later(false, false, false, false)) return 15415;
    KeepDesired before, now;
    before.memory = now.memory = 500;
    now.hasFan = true; now.fanPercent = 60; now.resetOcBeforeApply = true;
    if (keep_settings_worth_asking(&before, now, true, keep_equal)) return 15415;  // only the fan changed
    now.memory = 1000;
    if (!keep_settings_worth_asking(&before, now, true, keep_equal)) return 15415;
    const KeepDesired* none = nullptr;
    if (!keep_settings_worth_asking(none, now, true, keep_equal) || keep_settings_worth_asking(none, now, false, keep_equal)) return 15415;
    return 0;
}
// The service refused because the driver restarts, and says so in the state it
// answers with.  The restore of a write test and the question both wait for that.
int run_refused_write_tests() {
    GuiServiceModel model;
    gui_service_model_initialize(&model);
    ServiceStateEnvelope state = {};
    state.serviceInstanceId = 7; state.stateRevision = 1; state.gpuGeneration = 4; state.topologySignature = 9;
    state.gpuPhase = SERVICE_GPU_PHASE_READY; state.validSections = SERVICE_STATE_SECTION_ALL;
    if (gui_service_model_accept(&model, 1, &state) != GUI_SERVICE_ENVELOPE_ACCEPTED || !gui_service_model_ready(&model)) return 1;
    state.stateRevision = 2; state.gpuGeneration = 5; state.topologySignature = 0;
    state.gpuPhase = SERVICE_GPU_PHASE_RECOVERING; state.validSections = SERVICE_STATE_SECTION_ADAPTER_IDENTITY;
    if (gui_service_model_accept(&model, 1, &state) != GUI_SERVICE_ENVELOPE_ACCEPTED || gui_service_model_ready(&model)) return 1;
    const bool notReached = gui_mutation_not_reached(true, true, true, false, true);
    if (new_card_restored(false, notReached, true) != NEW_CARD_RESTORE_AGAIN ||
        new_card_next(true, false, gui_service_model_ready(&model)) != NEW_CARD_NEXT_WAIT ||
        keep_settings_step(true, true, gui_service_model_ready(&model), false, false) != KEEP_SETTINGS_WAIT ||
        !keep_settings_ask_later(false, false, false, notReached)) return 1;
    state.stateRevision = 3; state.topologySignature = 9;
    state.gpuPhase = SERVICE_GPU_PHASE_READY; state.validSections = SERVICE_STATE_SECTION_ALL;
    if (gui_service_model_accept(&model, 1, &state) != GUI_SERVICE_ENVELOPE_ACCEPTED ||
        new_card_next(true, false, gui_service_model_ready(&model)) != NEW_CARD_NEXT_RESTORE) return 1;
    return 0;
}
}  // namespace

int run_graph_interaction_tests() {
    if (run_keep_settings_tests()) return 15415;
    if (run_refused_write_tests()) return 15421;
    if (run_new_card_tests()) return 15416;
    const GraphView view = { true, 70, 66, 1080, 400, 700, 1250, 0, 3500 };
    if (graph_view_x(view, 700) != 70 || graph_view_x(view, 1250) != 1150 || graph_view_x(view, 2000) != 1150 ||
        graph_view_y(view, 0) != 466 || graph_view_y(view, 3500) != 66) return 15411;

    const GraphPoint points[] = { { 100, 100, 4, 900 }, { 108, 100, 5, 910 }, { 300, 200, 9, 1500 } };
    if (graph_nearest_point(points, 3, 101, 101, 9) != 0 || graph_nearest_point(points, 3, 107, 98, 9) != 1 ||
        graph_nearest_point(points, 3, 200, 100, 9) != -1 || graph_nearest_point(nullptr, 0, 0, 0, 9) != -1) return 15411;

    if (graph_drag_started(3, 4) || !graph_drag_started(-4, 4)) return 15411;
    if (graph_drag_mhz(view, 2647, 200, 200) != 2647 || graph_drag_mhz(view, 2647, 200, 199) != 2662 ||
        graph_drag_mhz(view, 2647, 200, 202) != 2632) return 15411;
    // Never below one step, never above the axis, never down to a clock it did not have.
    if (graph_drag_mhz(view, 30, 200, 900) != 15 || graph_drag_mhz(view, 3400, 200, -900) != 3500) return 15411;
    // Dragged over the end of the axis: the scale from the press stays, so the same mouse height is the same clock.
    int low = 0, high = 4000;
    graph_hold_axis(view, true, &low, &high);
    if (low != 0 || high != 3500) return 15411;
    high = 4000;
    graph_hold_axis(view, false, &low, &high);
    if (high != 4000) return 15411;
    GraphView none = view;
    none.valid = false;
    if (graph_drag_mhz(none, 2647, 200, 100) != 2647) return 15411;

    // The box stays inside the plot on every side.
    if (graph_box_left(view, 200, 150, 18) != 218 || graph_box_left(view, 1140, 150, 18) != 972 ||
        graph_box_left(view, 238, 150, 18) != 70 ||
        graph_box_top(view, 70, 100) != 66 || graph_box_top(view, 460, 100) != 366) return 15411;

    EditorUndoLog log = {};
    if (editor_undo_take(log) != -1) return 15412;
    if (editor_undo_note(log, 1070, 0) != EDITOR_UNDO_PUSH || editor_undo_note(log, 1070, 0) != EDITOR_UNDO_MERGE ||
        editor_undo_note(log, 1070, 3) != EDITOR_UNDO_PUSH || editor_undo_note(log, 1070, 3) != EDITOR_UNDO_MERGE ||
        editor_undo_note(log, 1070, 4) != EDITOR_UNDO_PUSH || editor_undo_note(log, 2010, 0) != EDITOR_UNDO_PUSH ||
        log.count != 4) return 15412;
    // A button or menu is always its own step, and so is what follows an undo.
    if (editor_undo_note(log, EDITOR_UNDO_NO_FIELD, 0) != EDITOR_UNDO_PUSH ||
        editor_undo_note(log, EDITOR_UNDO_NO_FIELD, 0) != EDITOR_UNDO_PUSH) return 15412;
    if (editor_undo_take(log) != 5 || editor_undo_take(log) != 4 ||
        editor_undo_note(log, 2010, 0) != EDITOR_UNDO_PUSH || log.count != 5) return 15412;
    while (log.count < EDITOR_UNDO_STEPS) editor_undo_note(log, EDITOR_UNDO_NO_FIELD, 0);
    if (editor_undo_note(log, 7, 0) != EDITOR_UNDO_SHIFT_PUSH || log.count != EDITOR_UNDO_STEPS ||
        log.field[0] != 1070 || log.gesture[0] != 3 || log.field[EDITOR_UNDO_STEPS - 1] != 7) return 15412;
    editor_undo_clear(log);
    if (editor_undo_take(log) != -1) return 15412;

    static SensorHistory history = {};
    const auto sample = [](unsigned long long ms, int temperature, bool valid) {
        SensorHistorySample s = {};
        s.timeMs = ms;
        s.value[SENSOR_HISTORY_TEMPERATURE] = temperature;
        s.valid[SENSOR_HISTORY_TEMPERATURE] = valid;
        return s;
    };
    if (sensor_history_range(history, SENSOR_HISTORY_TEMPERATURE, 10).valid) return 15413;
    if (!sensor_history_add(history, sample(1000, 60, true)) || sensor_history_add(history, sample(1500, 99, true)) ||
        !sensor_history_add(history, sample(2000, 62, true)) || !sensor_history_add(history, sample(9000, 61, true)) ||
        !sensor_history_add(history, sample(10000, 0, false))) return 15413;
    const SensorHistoryRange range = sensor_history_range(history, SENSOR_HISTORY_TEMPERATURE, 10);
    if (!range.valid || range.low != 56 || range.high != 66 || sensor_history_y(range, 61, 100, 40) != 120 ||
        sensor_history_y(range, 66, 100, 40) != 100) return 15413;
    if (!sensor_history_joined(sensor_history_at(history, 0), sensor_history_at(history, 1), 0) ||
        sensor_history_joined(sensor_history_at(history, 1), sensor_history_at(history, 2), 0) ||
        sensor_history_joined(sensor_history_at(history, 2), sensor_history_at(history, 3), 0)) return 15413;
    for (int i = 0; i < 2000; ++i) sensor_history_add(history, sample(20000 + i * 950ull, 50, true));
    const unsigned long long newest = sensor_history_at(history, history.count - 1).timeMs;
    if (newest != 20000 + 1999 * 950ull || newest - sensor_history_at(history, 0).timeMs > SENSOR_HISTORY_SPAN_MS ||
        history.count < 310 || sensor_history_x(newest, newest, 10, 300) != 310 ||
        sensor_history_x(newest, newest - SENSOR_HISTORY_SPAN_MS, 10, 300) != 10) return 15413;
    // A clock that went back starts over.
    if (!sensor_history_add(history, sample(5, 50, true)) || history.count != 1) return 15413;

    // Trimmed, one line, no separator of a status text, no quotes the file drops.
    if (profile_name_clean("  Leise \t") != "Leise" || profile_name_clean("\"Spiele\"") != "Spiele" ||
        profile_name_clean("a|b\nc") != "a/b c" || !profile_name_clean(" \" ' ").empty()) return 15414;
    // Cut between characters, never inside one; broken bytes are left out.
    std::string umlauts;
    for (int i = 0; i < 30; ++i) umlauts += "\xC3\xBC";
    if (profile_name_clean(umlauts).size() != 2 * PROFILE_NAME_MAX_CHARS || profile_name_clean("a\xC3") != "a" ||
        profile_name_clean("\xFF" "b") != "b") return 15414;
    if (profile_name_label(2, "") != "Slot 2" || profile_name_label(2, "Leise") != "2 \xC2\xB7 Leise" ||
        profile_name_list_label(3, "", true) != "Slot 3 - Saved" || profile_name_list_label(3, "", false) != "Slot 3 - Empty" ||
        profile_name_list_label(3, "X", true) != "3 \xC2\xB7 X" ||
        profile_name_list_label(3, "X", false) != "3 \xC2\xB7 X - Empty") return 15414;
    return 0;
}
