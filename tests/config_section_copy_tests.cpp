// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Sections carried through a profile update (15067, 15100-15104, 15226-15228).
#include <stdio.h>
#include "app_shared.h"
#include "profile_lock_index_policy.h"
#include "config_section_replace.h"
#include "config_profile_text.h"
#include "startup_task_scheduler_policy.h"
#ifdef _WIN32
#include <objbase.h>
#include "task_scheduler_ids.h"
#endif

namespace {
#ifdef _WIN32
// 15226: a file another program holds is an error, never an empty one.
int run_checked_read() {
    char dir[MAX_PATH], path[MAX_PATH], why[160] = {};
    if (!GetTempPathA(MAX_PATH, dir) || !GetTempFileNameA(dir, "gcs", 0, path)) return 15226;
    std::string text = "old";
    HANDLE held = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD written = 0;
    bool ok = held != INVALID_HANDLE_VALUE && WriteFile(held, "[a]\r\nb=1\r\n", 10, &written, nullptr) &&
        !config_profile_text::read(path, text, why, sizeof(why)) && why[0];
    // 15311: and its settings are unknown, not "off".
    int value = 5;
    ok = ok && !config_profile_text::unset_integer(path, "a", "c", 0, value) && value == 5;
    if (held != INVALID_HANDLE_VALUE) CloseHandle(held);
    ok = ok && config_profile_text::read(path, text, why, sizeof(why)) && text == "[a]\r\nb=1\r\n" &&
        config_profile_text::unset_integer(path, "a", "c", 3, value) && value == 3;
    DeleteFileA(path);
    ok = ok && config_profile_text::read(path, text, why, sizeof(why)) && text.empty();
    return ok ? 0 : 15226;
}
// 15313: the system knows the Task Scheduler under exactly these identifiers.
int run_task_scheduler_ids() {
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return 15313;
    CLSID registered = {};
    IUnknown* service = nullptr;
    const bool ok = SUCCEEDED(CLSIDFromProgID(L"Schedule.Service", &registered)) &&
        IsEqualGUID(registered, GC_CLSID_TASK_SCHEDULER) &&
        SUCCEEDED(CoCreateInstance(GC_CLSID_TASK_SCHEDULER, nullptr, CLSCTX_INPROC_SERVER,
            GC_IID_TASK_SERVICE, (void**)&service));
    if (service) service->Release();
    CoUninitialize();
    return ok ? 0 : 15313;
}
#endif
// 15333: settings that could not be read never take the logon task away.
int run_task_choice() {
    return startup_task_change_for_choice(false, false) == STARTUP_TASK_KEEP &&
        startup_task_change_for_choice(true, false) == STARTUP_TASK_TAKE_AWAY &&
        startup_task_change_for_choice(true, true) == STARTUP_TASK_SET_UP ? 0 : 15333;
}
int run_profile_text() {
    if (int failed = run_task_choice()) return failed;
    using config_profile_text::integer;
    const char* prefs = "\xef\xbb\xbf[Profiles]\r\nlogon_slot = \"2\"\r\nLOGON_SLOT=3\r\nbad=2x\r\nneg=-4\n"
        "[other]\napplied_slot=5\n[profiles]\napplied_slot=4\n";
    if (integer(prefs, "profiles", "logon_slot", 0) != 2 || integer(prefs, "profiles", "bad", 7) != 7 ||
        integer(prefs, "profiles", "neg", 0) != -4 || integer(prefs, "profiles", "applied_slot", 0) != 0 ||
        integer("", "profiles", "logon_slot", 1) != 1) return 15227;
    char why[160] = {};
    std::string out;
    // The record leaves the slot as stored: no lock stays no lock.
    const char* bank = "[controls]\r\ngpu_offset_mhz=9\r\n[curve]\r\npoint1_mhz=1\r\n[profile2]\r\nlock_ci=-1\r\n"
        "; note\r\n[profile2_curve]\r\npoint1_mhz=2\r\n[Profile2 ]\r\nlock_ci=70\r\n";
    if (config_profile_text::slot_sections(bank, 2, out, why, sizeof(why)) || !why[0]) return 15228;
    std::string single(bank, strstr(bank, "[Profile2 ]") - bank);
    if (!config_profile_text::slot_sections(single, 2, out, why, sizeof(why)) ||
        out != "[profile2]\r\nlock_ci=-1\r\n\r\n[profile2_curve]\r\npoint1_mhz=2\r\n\r\n") return 15228;
    // Slot 1 of an older file lives in the unnumbered sections.
    if (!config_profile_text::slot_sections(single, 1, out, why, sizeof(why)) ||
        out != "[profile1]\r\ngpu_offset_mhz=9\r\n\r\n[profile1_curve]\r\npoint1_mhz=1\r\n\r\n") return 15228;
    if (config_profile_text::slot_sections(single, 3, out, why, sizeof(why))) return 15228;
    return 0;
}
int run_section_replace() {
    const auto replaced = [](const char* existing, const char* added, const char* expected) {
        char* text = nullptr;
        size_t length = 0;
        const bool ok = config_sections_replace_text(existing, added,
            [](const char* line) { return strncmp(line, "[updates]", 9) != 0; }, &text, &length) &&
            length == strlen(expected) && !strcmp(text, expected);
        free(text);
        return ok;
    };
    // A last line without a line break keeps its value.
    if (!replaced("[policy]\r\nshared=1", "[updates]\r\na=2\r\n",
                  "[policy]\r\nshared=1\r\n[updates]\r\na=2\r\n")) return 15100;
    if (!replaced("; note\r\n[updates]\r\na=1\r\nb=1\r\n[policy]\nshared=1\n", "[updates]\r\na=2",
                  "; note\r\n[policy]\nshared=1\n[updates]\r\na=2\r\n")) return 15101;
    if (!replaced(nullptr, "[updates]\r\na=2\r\n", "[updates]\r\na=2\r\n")) return 15102;
    if (!replaced("[updates]\r\na=1", "", "")) return 15103;
    // An indented header starts its own section, kept or replaced.
    if (!replaced("[updates]\r\na=1\r\n  [policy]\r\nshared=1\r\n\t[updates]\r\na=3\r\n", "[updates]\r\na=2\r\n",
                  "  [policy]\r\nshared=1\r\n[updates]\r\na=2\r\n")) return 15104;
    // A UTF-8 mark hides no section, and none stays behind in front of the next.
    if (!replaced("\xef\xbb\xbf[updates]\r\na=1\r\n[policy]\r\nshared=1\r\n", "[updates]\r\na=2\r\n",
                  "[policy]\r\nshared=1\r\n[updates]\r\na=2\r\n")) return 15269;
    // Only the first section of a name counts, comments and other text do not.
    if (config_profile_text::section_lines("\xef\xbb\xbf[Profiles]\r\n; x=1\r\n a = 1 \r\nnote\r\n[gpu]\r\nb=2\r\n[profiles]\r\nc=3\r\n",
            "profiles") != "a = 1\n" ||
        !config_profile_text::section_lines("[gpu]\nb=2\n", "profiles").empty()) return 15270;
    return 0;
}
} // namespace

int run_config_section_copy_tests() {
    if (int failure = run_section_replace()) return failure;
    if (!profile_lock_index_valid(-1) || !profile_lock_index_valid(0) ||
        !profile_lock_index_valid(VF_NUM_POINTS - 1) || profile_lock_index_valid(VF_NUM_POINTS) ||
        profile_lock_index_valid(200) || profile_lock_index_valid(-2)) return 15067;
    if (int failure = run_profile_text()) return failure;
    // 15312: only "file not found" says the logon task is gone, and only a
    // refusal is worth an administrator prompt.
    if (startup_task_presence_from_result(0) != STARTUP_TASK_PRESENT ||
        startup_task_presence_from_result(0x80070002ul) != STARTUP_TASK_MISSING ||
        startup_task_presence_from_result(0x800705B4ul) != STARTUP_TASK_UNKNOWN ||
        startup_task_presence_from_result(0x80070005ul) != STARTUP_TASK_UNKNOWN ||
        startup_task_presence_from_result(0x800706BAul) != STARTUP_TASK_UNKNOWN ||
        !startup_task_result_needs_elevation(0x80070005ul) ||
        startup_task_result_needs_elevation(0x800706BAul) || startup_task_result_needs_elevation(0)) return 15312;
#ifdef _WIN32
    if (int failure = run_task_scheduler_ids()) return failure;
    return run_checked_read();
#else
    return 0;
#endif
}
#ifdef GC_SECTION_COPY_FIXTURE_MAIN
int main() { const int r = run_config_section_copy_tests(); if (r) fprintf(stderr, "section copy: %d\n", r); return r != 0; }
#endif
