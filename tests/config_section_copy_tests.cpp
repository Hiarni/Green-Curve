// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Sections carried through a profile update (15067, 15100-15104, 15226-15228, 15362-15365).
#include <stdio.h>
#include <string.h>
#include "app_shared.h"
#include "profile_lock_index_policy.h"
#include "config_section_replace.h"
#include "config_profile_text.h"
#include "logon_read_retry_policy.h"
#include "profile_shared_copy_policy.h"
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
// 15389: a line with characters of the code page, or with UTF-8 a text editor
// stored without a mark, goes back into the file with the same bytes.
int run_rewrite_keeps_bytes() {
    char dir[MAX_PATH], path[MAX_PATH], why[160] = {};
    if (!GetTempPathA(MAX_PATH, dir) || !GetTempFileNameA(dir, "gcs", 0, path)) return 15389;
    int failed = 0;
    for (const char* line : {"; f\xfcr Spiele", "; f\xc3\xbcr Spiele", "; plain"}) {
        if (GetACP() == CP_UTF8 && line[3] == '\xfc') continue;
        const std::string body = std::string("[profiles]\r\n") + line + "\r\nselected_slot=1\r\n";
        HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD written = 0;
        bool ok = file != INVALID_HANDLE_VALUE && WriteFile(file, body.data(), (DWORD)body.size(), &written, nullptr);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
        std::string text;
        char* stored = nullptr;
        size_t storedSize = 0;
        ok = ok && config_profile_text::read_for_rewrite(path, text, why, sizeof(why)) &&
            gc_utf8_to_ini_file_bytes(config_profile_text::section_with_value(text, "profiles", "selected_slot", "2").c_str(),
                &stored, &storedSize) == GC_INI_ENCODE_OK &&
            std::string(stored, storedSize) == std::string("[profiles]\r\n") + line + "\r\nselected_slot=2\r\n\r\n";
        if (stored) HeapFree(GetProcessHeap(), 0, stored);
        if (!ok) failed = 15389;
    }
    DeleteFileA(path);
    return failed;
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
// 15362: one value changes, every other line of its section stays.
int run_section_value() {
    using config_profile_text::section_with_value;
    const char* text = "\xef\xbb\xbf[Profiles]\r\n; note=1\r\nlogon_slot=1\r\n Applied_Slot = 2\r\napplied_slot=4\r\n\r\n[gpu]\r\napplied_slot=9\r\n";
    return section_with_value(text, "profiles", "applied_slot", "3") ==
            "[profiles]\r\n; note=1\r\nlogon_slot=1\r\napplied_slot=3\r\n\r\n" &&
        section_with_value(text, "profiles", "new", "7") ==
            "[profiles]\r\n; note=1\r\nlogon_slot=1\r\nApplied_Slot = 2\r\napplied_slot=4\r\nnew=7\r\n\r\n" &&
        section_with_value(text, "gpu", "applied_slot", nullptr).empty() &&
        section_with_value("", "ui", "x", "1") == "[ui]\r\nx=1\r\n\r\n" ? 0 : 15362;
}
// 15402: another card: nothing loads by itself, everything else stays.
int run_automatic_off() {
    using namespace config_profile_text;
    const char* text = "[profiles]\r\nselected_slot=3\r\nlogon_slot=2\r\napp_launch_slot=1\r\nlogon_shared_slot=4\r\n\r\n"
        "[auto_profiles]\r\nenabled=1\r\ndefault_slot=2\r\n\r\n[gpu]\r\nselected_index=0\r\n";
    const AutomaticProfiles before = automatic_profiles(text);
    if (before.logon != 2 || before.appLaunch != 1 || !before.rules || !any_automatic(before)) return 15402;
    const std::string off = automatic_profiles_off(text);
    if (any_automatic(automatic_profiles(off)) || any_automatic(automatic_profiles(""))) return 15402;
    return integer(off, "profiles", "selected_slot", 0) == 3 && integer(off, "profiles", "logon_shared_slot", 0) == 4 &&
        integer(off, "auto_profiles", "default_slot", 0) == 2 && off.find("[gpu]") == std::string::npos ? 0 : 15402;
}
// 15363: a slot is gone only when nothing of it is left, a started
// publication and the oldest layout of slot 1 included.
int run_slot_absent() {
    using config_profile_text::slot_absent;
    return slot_absent("", 2) && slot_absent("[profile1]\r\na=1\r\n[profile2_gpu]\r\n", 2) &&
        !slot_absent("[Profile2]\r\n", 2) && !slot_absent("[profile2_curve]\r\n", 2) &&
        !slot_absent("[profile2_publish]\r\nstate=publishing\r\n", 2) &&
        !slot_absent("[controls]\r\n", 1) && slot_absent("[controls]\r\n", 2) ? 0 : 15363;
}
// 15364: a held file is asked again a few times, then only a real event counts.
int run_logon_retry() {
    unsigned int total = 0, previous = 0;
    for (unsigned int i = 0; i < LOGON_READ_RETRY_LIMIT; ++i) {
        const unsigned int delay = logon_read_retry_delay_ms(i);
        if (delay <= previous) return 15364;
        previous = delay;
        total += delay;
    }
    // 15382: a wake for a neighbouring file leaves the armed retry alone, its
    // own time takes it once, and only an acted-on event starts over.
    LogonReadRetry retry = {};
    if (logon_read_retry_take_due(&retry, 100000) || logon_read_retry_arm(&retry, 100000) != 1000u ||
        logon_read_retry_take_due(&retry, 100500) || retry.dueMs != 101000 ||
        !logon_read_retry_take_due(&retry, 101000) || logon_read_retry_take_due(&retry, 101001) ||
        logon_read_retry_arm(&retry, 101001) != 2000u) return 15382;
    logon_read_retry_restart(&retry);
    if (retry.dueMs || logon_read_retry_arm(&retry, 5) != 1000u) return 15382;
    return total <= 60000u && !logon_read_retry_delay_ms(LOGON_READ_RETRY_LIMIT) &&
        !logon_read_retry_delay_ms(~0u) ? 0 : 15364;
}
// 15365: clearing or saving a shared slot says what happens to the shared copy.
int run_shared_copy_words() {
    char own[384], shared[384], logon[384], done[160];
    profile_clear_question(own, sizeof(own), 2, false, true);
    profile_clear_question(shared, sizeof(shared), 2, true, false);
    profile_clear_question(logon, sizeof(logon), 2, true, true);
    profile_cleared_status(done, sizeof(done), 2, true, true);
    return !strstr(own, "shared") && strstr(shared, "until you stop sharing") && !strstr(shared, "at logon") &&
        strstr(logon, "still applied at logon") && strstr(logon, "until you stop sharing the slot.") &&
        strstr(done, "still applied at logon") && !strstr(done, "disabled") &&
        !profile_saved_shared_copy_note(false)[0] && profile_saved_shared_copy_note(true)[0] ? 0 : 15365;
}
// 15390: readings of the card are no difference between two copies of a slot.
int run_same_slot_settings() {
    using config_profile_text::same_slot_settings;
    const char* own = "[profile2]\r\npower_limit_pct=90\r\n[profile2_curve]\r\npoint74_mhz=2500\r\n"
        "point74_mv=900\r\npoint74_offset_khz=0\r\n";
    return same_slot_settings(own, "[profile2]\r\npower_limit_pct=90\r\n[profile2_curve]\r\npoint74_mhz=2500\r\n"
            "point74_mv=905\r\npoint74_offset_khz=150000\r\n") &&
        !same_slot_settings(own, "[profile2]\r\npower_limit_pct=90\r\n[profile2_curve]\r\npoint74_mhz=2600\r\n"
            "point74_mv=900\r\npoint74_offset_khz=0\r\n") &&
        !same_slot_settings("xbar_offset_khz=1", "xbar_offset_khz=2") ? 0 : 15390;
}
int run_profile_text() {
    if (int failed = run_same_slot_settings()) return failed;
    if (int failed = run_section_value()) return failed;
    if (int failed = run_automatic_off()) return failed;
    if (int failed = run_slot_absent()) return failed;
    if (int failed = run_logon_retry()) return failed;
    if (int failed = run_shared_copy_words()) return failed;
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
    if (int failure = run_rewrite_keeps_bytes()) return failure;
    return run_checked_read();
#else
    return 0;
#endif
}
#ifdef GC_SECTION_COPY_FIXTURE_MAIN
int main() { const int r = run_config_section_copy_tests(); if (r) fprintf(stderr, "section copy: %d\n", r); return r != 0; }
#endif
