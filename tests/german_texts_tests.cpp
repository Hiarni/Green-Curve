// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#include "curve_plan_suggestion.h"
#include "oc_high_warning_policy.h"
#include "profile_summary.h"
#include "ui_text_de.h"

// 15419: messages the program puts together from several parts are German as a
// whole.  They come from the real functions, so a reworded part fails here.
static bool german_as_a_whole(const std::string& text) {
    static const ui_text::Translator* const tr = [] {
        auto* made = new ui_text::Translator(ui_text::kGerman, ui_text::kGermanCount);
        made->set(ui_text::GERMAN);
        return made;
    }();
    const std::string shown = (*tr)(text);
    if (text.empty() || shown == text) return false;
    for (const char* english : { " the ", " at ", " holds", " and ", " of ", " MHz from ", "power ", "memory ", "core ", "fan " })
        if (shown.find(english) != std::string::npos) {
            printf("still English: %s\n", shown.c_str());
            return false;
        }
    return true;
}

int run_german_texts_tests() {
    CurveAnchorWindow w = {};
    w.valid = w.flattenLowKnown = true;
    w.highKHz = 3475000;
    w.flattenLowKHz = 2187000;
    char text[1024] = {};
    for (int form = 0; form < 16; ++form) {
        w.tailMeasured = (form & 1) != 0;
        w.estimated = (form & 2) != 0;
        w.interpolated = (form & 4) != 0;
        w.pinLowKHz = (form & 8) ? 177000 : 0;
        curve_anchor_window_describe(w, 925000, text, sizeof(text));
        if (!german_as_a_whole(text)) return 15419;
    }
    w.flattenLowKHz = 3480000;  // no flat tail fits
    curve_anchor_window_describe(w, 925000, text, sizeof(text));
    if (!german_as_a_whole(text)) return 15419;

    ProfileDocument d = {};
    d.lock.present = true;
    d.lock.mode = LOCK_MODE_FLATTEN;
    d.lock.targetFrequencyHz = 2700000000LL;
    d.graphicsOffset.present = d.hasMemoryOffset = d.fan.present = d.hasSysClkOffsetHz = true;
    d.memoryOffsetHz = 1000000000LL;
    const std::string summary = profile_document_summary(d);
    if (summary.find("Flat at 2700 MHz, core ") != 0 || !german_as_a_whole(summary) ||
        !german_as_a_whole("Quiet: " + summary)) return 15419;

    // No part gets lost: "%d curve point%s" must not take the rest of the list.
    d.topologyCount = 2;
    d.points[0].kind = d.points[1].kind = PROFILE_POINT_ABSOLUTE_FREQUENCY;
    const std::string points = profile_document_summary(d);
    ui_text::Translator list(ui_text::kGerman, ui_text::kGermanCount);
    list.set(ui_text::GERMAN);
    if (points.find("curve points, core ") == std::string::npos) return 15419;
    const std::string shown = list(points);
    if (shown.find("Kurvenpunkte, GPU ") == std::string::npos || shown.find("Speicher ") == std::string::npos) return 15419;

    // A pattern never reaches into the next line.
    if (list("Yes: set the flat tail to 2762 MHz.\nCancel: change nothing.") !=
        "Ja: das flache Ende auf 2762 MHz setzen.\nAbbrechen: nichts ändern.") {
        printf("%s\n", list("Yes: set the flat tail to 2762 MHz.\nCancel: change nothing.").c_str());
        return 15419;
    }

    // The most exact pattern wins over a shorter one that would fit too.
    ui_text::Translator tr(ui_text::kGerman, ui_text::kGermanCount);
    tr.set(ui_text::GERMAN);
    if (tr("Slot 2 is empty.") != "Platz 2 ist leer." ||
        tr("Into slot 3 (replace)") != "Auf Platz 3 (ersetzen)") return 15419;
    return 0;
}
