// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#include "ui_text.h"

// 15408: texts are matched against the English pattern and keep their values.
int run_ui_text_tests() {
    static const ui_text::Entry table[] = {
        { "Load", "Laden" },
        { "Slot %d - Saved", "Platz %d - gespeichert" },
        { "Selected GPU %u.", "GPU %u gewählt." },
        { "Apply failed: %s", "Anwenden fehlgeschlagen: %s" },
        { "Service not reachable.", "Dienst nicht erreichbar." },
        { "Fan at %d%%", "Lüfter bei %d%%" },
        { "%s is busy (%d)", "%s ist beschäftigt (%d)" },
        { "%d slot%s used", "%d Plätze%.0s belegt" },
        { "unsaved", "nicht gespeichert" },
        { "Done. Restart later.", "Fertig, Neustart später." },
    };
    ui_text::Translator tr(table, sizeof(table) / sizeof(table[0]));
    if (tr("Load") != "Load") return 15408;
    tr.set(ui_text::GERMAN);
    struct { const char* in; const char* out; } cases[] = {
        { "Load", "Laden" },
        { "Loading", "Loading" },
        { "Slot 3 - Saved", "Platz 3 - gespeichert" },
        { "Slot x - Saved", "Slot x - Saved" },
        { "Fan at 45%", "Lüfter bei 45%" },
        { "Apply failed: Service not reachable.", "Anwenden fehlgeschlagen: Dienst nicht erreichbar." },
        { "Selected GPU 0. Service not reachable.", "GPU 0 gewählt. Dienst nicht erreichbar." },
        { "Load\nSlot 1 - Saved\nraw", "Laden\nPlatz 1 - gespeichert\nraw" },
        { "RTX 5070 is busy (2)", "RTX 5070 ist beschäftigt (2)" },
        // An English plural s has no place in the German text.
        { "3 slots used", "3 Plätze belegt" },
        { "Load | unsaved", "Laden | nicht gespeichert" },
        { " Load", " Laden" },
        // The longest known beginning wins; an unknown sentence stays.
        { "Done. Restart later. Load", "Fertig, Neustart später. Laden" },
        { "Unknown here. Service not reachable.", "Unknown here. Dienst nicht erreichbar." },
        { "100% could", "100% could" },
        { "", "" },
    };
    for (const auto& c : cases) if (tr(c.in) != c.out) return 15408;
    // A word of the user stays as it is, also inside a text of the program.
    tr.keep({ "", "unsaved" });
    if (tr("unsaved") != "unsaved" || tr("Apply failed: unsaved") != "Anwenden fehlgeschlagen: unsaved" ||
        tr("Load") != "Laden") return 15408;
    tr.keep({ "Load", "2 \xC2\xB7 Load: unsaved" });
    if (tr("2 \xC2\xB7 Load: unsaved") != "2 \xC2\xB7 Load: unsaved") return 15408;
    if (ui_text::menu_escape(std::string("R&D & a&&")) != "R&&D && a&&&&" || ui_text::menu_escape(std::string("&")) != "&&") return 15408;
    if (ui_text::choose("auto", true) != ui_text::GERMAN || ui_text::choose("en", true) != ui_text::ENGLISH ||
        ui_text::choose("de", false) != ui_text::GERMAN || ui_text::choose(nullptr, false) != ui_text::ENGLISH) return 15408;
    return 0;
}
