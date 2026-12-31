// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Updater settings text, worker claim, install folder spelling and file
// identity (15040-15059).
#include <stdio.h>
#include <string.h>
#include "installer_plan_policy.h"
#include "installer_cli_policy.h"
#include "installer_uninstall_policy.h"
#include "update_install_policy.h"
#include "update_presentation_policy.h"
#include "update_settings_policy.h"
#include "update_channel_policy.h"
#include "update_freshness_policy.h"
#include "update_schedule_policy.h"
#include "update_transport_policy.h"
#ifdef _WIN32
#include <windows.h>
#include <strsafe.h>
#include "utf8_format.h"
#include <string>
#include "installer_after_commit_policy.h"
#include "installer_transaction_policy.h"
#include "service_scm_wait_policy.h"
#include "win32_file_identity.h"
#endif

namespace {

int run_settings_text() {
    char text[512];
    const long long when = (3LL << 32) | 0x80000001LL;
    GcUpdateSettings s = {1, 86400, 2, when, 5, "0.35.0", "", 0, false};
    if (!gc_update_format_settings_section(s, text, sizeof(text))) return 15040;
    // One section, every value, and both halves of one timestamp.
    if (strcmp(text, "[updates]\r\nauto_check=1\r\ninterval_seconds=86400\r\n"
                     "consecutive_failures=2\r\nlast_check_high=3\r\n"
                     "last_check_low=-2147483647\r\nlast_success_high=0\r\n"
                     "last_success_low=5\r\nhighest_seen_version=0.35.0\r\n\r\n")) return 15041;
    if (gc_update_join_timestamp(3, -2147483647) != when) return 15042;
    s.highestSeenVersion = "";
    if (!gc_update_format_settings_section(s, text, sizeof(text)) ||
        strstr(text, "highest_seen_version") || strstr(text, "install_")) return 15043;
    s.installVersion = "0.36.0";
    s.installUnix = when;
    if (!gc_update_format_settings_section(s, text, sizeof(text)) ||
        !strstr(text, "\r\ninstall_version=0.36.0\r\ninstall_time_high=3\r\n"
                      "install_time_low=-2147483647\r\n") || strstr(text, "install_confirmed")) return 15153;
    s.installConfirmed = true;
    if (!gc_update_format_settings_section(s, text, sizeof(text)) ||
        !strstr(text, "install_time_low=-2147483647\r\ninstall_confirmed=1\r\n")) return 15172;
    char tiny[24];
    if (gc_update_format_settings_section(s, tiny, sizeof(tiny)) || tiny[0]) return 15044;
    return 0;
}

#ifdef _WIN32
size_t format_utf8(char* out, size_t size, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    const size_t length = gc_vformat_utf8(out, size, fmt, args);
    va_end(args);
    return length;
}

int run_setup_follow_up() {
    // A change under way is waited out, the stop is sent once.
    if (gc_service_stop_step(GC_SCM_STATE_START_PENDING, false) != GC_SERVICE_STOP_WAIT ||
        gc_service_stop_step(GC_SCM_STATE_STOP_PENDING, false) != GC_SERVICE_STOP_WAIT ||
        gc_service_stop_step(GC_SCM_STATE_RUNNING, false) != GC_SERVICE_STOP_SEND ||
        gc_service_stop_step(GC_SCM_STATE_PAUSED, false) != GC_SERVICE_STOP_SEND ||
        gc_service_stop_step(GC_SCM_STATE_RUNNING, true) != GC_SERVICE_STOP_WAIT ||
        gc_service_stop_step(GC_SCM_STATE_STOPPED, false) != GC_SERVICE_STOP_DONE) return 15163;
    if (gc_stop_failure_recovery(true, GC_STOP_FAILURE_SERVICE_STOPPING) != GC_STOP_FAILURE_LEAVE_STOPPING)
        return 15164;

    using namespace std::string_literals;
    const wchar_t* const names[] = {L"greencurve.exe", L"greencurve-uninstall.exe"};
    const std::wstring foreign =
        L"\\??\\C:\\Temp\\x.tmp\0\0\\??\\C:\\A\\new.dll\0!\\??\\C:\\A\\old.dll\0"
        L"\\??\\C:\\Program Files\\Green Curve\\notes.txt\0\0"s;
    const std::wstring ours =
        L"\\??\\c:\\program files\\Green Curve\\GREENCURVE-uninstall.exe\0\0"
        L"\\??\\C:\\Program Files\\Green Curve\0\0"s;
    std::wstring kept;
    if (gc_pending_deletions_without(ours + foreign + L"\0"s, L"C:\\Program Files\\Green Curve",
                                     names, 2, &kept) != 2 || kept != foreign + L"\0"s) return 15165;
    // A replacement of our file is not a deletion, and a list cut short stays.
    const std::wstring renamed = L"\\??\\C:\\G\\greencurve.exe\0\\??\\C:\\G\\b\0\0"s;
    const std::wstring cut = L"\\??\\C:\\G\\greencurve.exe\0\0\\??\\C:\\x"s;
    if (gc_pending_deletions_without(renamed, L"C:\\G", names, 2, &kept) || kept != renamed ||
        gc_pending_deletions_without(cut, L"C:\\G", names, 2, &kept) || kept != cut) return 15166;

    std::wstring command;
    if (!gc_retarget_startup_command(L"\"C:\\Old\\greencurve.exe\" --tray-start --config \"C:\\Old\\c.ini\"",
            L"c:\\old\\greencurve.exe", L"D:\\New\\greencurve.exe", &command) ||
        command != L"\"D:\\New\\greencurve.exe\" --tray-start --config \"C:\\Old\\c.ini\"") return 15167;
    if (gc_retarget_startup_command(L"\"C:\\Old2\\greencurve.exe\"", L"C:\\Old\\greencurve.exe", L"D", &command) ||
        gc_retarget_startup_command(L"C:\\Old\\greencurve.exe", L"C:\\Old\\greencurve.exe", L"D", &command))
        return 15168;
    if (gc_shortcut_choice_still_stands(true, true) || !gc_shortcut_choice_still_stands(true, false) ||
        gc_shortcut_choice_still_stands(false, false)) return 15169;
    return 0;
}

int run_utf8_format() {
    char text[64];
    format_utf8(text, sizeof(text), "%ls (error %lu)", L"D:\\M\u00fcller\\\u017b\u00f3\u0142w", 5ul);
    if (strcmp(text, "D:\\M\xc3\xbcller\\\xc5\xbb\xc3\xb3\xc5\x82w (error 5)")) return 15157;
    // Too long is cut, not dropped.
    char small[8];
    if (format_utf8(small, sizeof(small), "%s", "0123456789") != 7 || strcmp(small, "0123456")) return 15158;
    // Nor is it cut in the middle of a character.
    if (format_utf8(small, sizeof(small), "%s", "abcde\xc5\xbb\xc5\xbb") != 7 || strcmp(small, "abcde\xc5\xbb") ||
        format_utf8(small, sizeof(small), "%s", "abcdef\xc5\xbb") != 6 || strcmp(small, "abcdef")) return 15173;
    return 0;
}
#endif

int run_channel_silence() {
    // Daily attempts that all fail: the silence grows from the last success.
    const long long day = 86400, start = 1000 * day;
    long long success = gc_update_channel_note_check(0, start, true), now = start;
    for (int i = 1; i <= 31; ++i) {
        now = start + i * day;
        success = gc_update_channel_note_check(success, now, false);
    }
    if (success != start || gc_update_channel_state(GC_UPDATE_AUTO_CHECK_ON, success, now, "", "") !=
        GC_UPDATE_CHANNEL_STALE) return 15105;
    if (gc_update_channel_note_check(success, now, true) != now) return 15106;
    // Never a success: counted from the first attempt.
    if (gc_update_channel_note_check(0, start, false) != start) return 15107;
    // A clock before the issue date keeps the cached documents.
    const GcUpdateFreshStatus kept[] = {GC_UPDATE_FRESH_FUTURE, GC_UPDATE_FRESH_NO_CLOCK};
    const GcUpdateFreshStatus dropped[] = {GC_UPDATE_FRESH_EXPIRED, GC_UPDATE_FRESH_MALFORMED,
        GC_UPDATE_FRESH_BAD_LIFETIME, GC_UPDATE_FRESH_OK};
    for (auto s : kept) if (!gc_update_fresh_status_blames_clock(s)) return 15108;
    for (auto s : dropped) if (gc_update_fresh_status_blames_clock(s)) return 15109;
    return 0;
}

int run_worker_claim() {
    bool running = false;
    unsigned int session = 0xFFFFFFFFu;
    if (!gc_update_claim_worker(&running, &session, 1u) || !running || session != 1) return 15045;
    // A second user's refused request leaves the running install's session.
    if (gc_update_claim_worker(&running, &session, 2u) || session != 1) return 15046;
    running = false;
    if (!gc_update_claim_worker(&running, &session, 0xFFFFFFFFu) || session != 0xFFFFFFFFu) return 15047;
    return 0;
}

bool planned(const char* requested, const char* expected) {
    GcInstallerOptions options = {};
    options.valid = true;
    options.hasDirectory = true;
    snprintf(options.directory, sizeof(options.directory), "%s", requested);
    GcInstallPlan plan = {};
    gc_install_build_plan(&options, nullptr, "C:\\Program Files\\Green Curve", &plan);
    return plan.valid && strcmp(plan.targetDirectory, expected) == 0;
}

int run_folder_spelling() {
    if (!planned("C:/Tools/Green Curve", "C:\\Tools\\Green Curve")) return 15048;
    if (!planned("C:\\Tools\\\\Green Curve\\/", "C:\\Tools\\Green Curve")) return 15049;
    if (!planned("//server/share//Green Curve", "\\\\server\\share\\Green Curve")) return 15050;
    if (!planned("C:\\Tools\\Green Curve", "C:\\Tools\\Green Curve")) return 15051;
    return 0;
}

#ifdef _WIN32
int run_file_identity() {
    WCHAR dir[MAX_PATH], one[MAX_PATH], two[MAX_PATH], slashed[MAX_PATH];
    if (!GetTempPathW(MAX_PATH, dir) || !GetTempFileNameW(dir, L"gci", 0, one)) return 15052;
    if (!GetTempFileNameW(dir, L"gci", 0, two)) { DeleteFileW(one); return 15053; }
    StringCchCopyW(slashed, MAX_PATH, one);
    for (WCHAR* p = slashed; *p; ++p) if (*p == L'\\') *p = L'/';
    int result = 0;
    if (!win32_paths_name_same_file(one, slashed)) result = 15054;
    else if (win32_paths_name_same_file(one, two)) result = 15055;
    // The temp folder ends in a backslash; a folder without the file is no match.
    WCHAR windows[MAX_PATH] = {};
    GetWindowsDirectoryW(windows, MAX_PATH);
    if (!result && !win32_directory_holds_file(dir, slashed)) result = 15110;
    if (!result && win32_directory_holds_file(windows, one)) result = 15111;
    if (!result && win32_directory_holds_file(L"", one)) result = 15112;
    DeleteFileW(two);
    if (!result && win32_paths_name_same_file(one, two)) result = 15056;
    DeleteFileW(one);
    return result;
}
#endif

int run_transport_and_retry() {
    // The whole mask first; only "unknown parameter" is retried, once, with
    // TLS 1.2 alone.  Bits: 1 = TLS 1.2, 2 = TLS 1.3.
    unsigned long asked[4] = {};
    int calls = 0;
    unsigned long answers[2] = {0, 0};
    const auto apply = [&](unsigned long mask) -> unsigned long {
        asked[calls & 3] = mask;
        return calls < 2 ? answers[calls++] : (++calls, 99ul);
    };
    bool only = true;
    if (gc_update_apply_tls_policy(1, 2, 87, apply, &only) || calls != 1 || asked[0] != 3 || only)
        return 15127;
    calls = 0; answers[0] = 87;
    if (gc_update_apply_tls_policy(1, 2, 87, apply, &only) || calls != 2 || asked[1] != 1 || !only)
        return 15128;
    calls = 0; answers[1] = 87;
    if (gc_update_apply_tls_policy(1, 2, 87, apply, &only) != 87 || calls != 2) return 15129;
    calls = 0; answers[0] = 5;
    if (gc_update_apply_tls_policy(1, 2, 87, apply, &only) != 5 || calls != 1 || only) return 15130;
    // A download that failed after a good check is retried soon, and later
    // each time; the check's own success must not reset that.
    int failures = gc_update_failures_after_download(0);
    if (gc_update_next_check_delay(86400, failures) != GC_UPDATE_RETRY_BASE_SECONDS) return 15131;
    failures = gc_update_failures_after_download(failures);
    if (gc_update_next_check_delay(86400, failures) != 2 * GC_UPDATE_RETRY_BASE_SECONDS) return 15132;
    if (gc_update_failures_after_download(1000) != 1000 ||
        gc_update_failures_after_download(-5) != 1) return 15133;
    return 0;
}

// An install that does not arrive: tried out before a window closes, and its
// reason kept (15358-15361).
int run_failed_install_cases() {
    char command[GC_UPDATE_COMMAND_LINE_MAX_CHARS];
    if (!gc_update_build_self_check_command_line("C:\\Data Dir\\setup.exe", command, sizeof(command)) ||
        strcmp(command, "\"C:\\Data Dir\\setup.exe\" /S --self-check") != 0 ||
        gc_update_build_self_check_command_line("C:\\a\"b.exe", command, sizeof(command)) || command[0]) return 15358;
    const char* const arguments[] = {"/S", "--self-check"};
    GcInstallerOptions options;
    gc_installer_parse_options(2, arguments, &options);
    if (!options.valid || !options.silent || options.mode != GC_INSTALLER_MODE_SELF_CHECK) return 15358;
    // The cause, not what went wrong while undoing it.
    char reason[160];
    const char* log = "[10:00] step\r\n[10:01] FAILED: Could not replace greencurve.exe (error 5).\r\n"
                      "[10:02] FAILED: rollback: restart previous service error 1053\r\n[10:03] done\r\n";
    if (!gc_update_setup_failure_reason(log, reason, sizeof(reason)) ||
        strcmp(reason, "Could not replace greencurve.exe (error 5).") != 0) return 15359;
    if (!gc_update_setup_failure_reason("FAILED: rollback: a", reason, sizeof(reason)) ||
        strcmp(reason, "rollback: a") != 0 ||
        gc_update_setup_failure_reason("all fine", reason, sizeof(reason)) || reason[0] ||
        gc_update_setup_failure_reason(nullptr, reason, sizeof(reason))) return 15359;
    // Shortened between characters.
    char small[4];
    if (!gc_update_setup_failure_reason("FAILED: ab\xc3\xa4z", small, sizeof(small)) ||
        strcmp(small, "ab") != 0) return 15359;
    if (!gc_update_detail_says_not_completed(true, GC_UPDATE_NOT_COMPLETED_PREFIX "1.0.0 was not completed") ||
        gc_update_detail_says_not_completed(false, GC_UPDATE_NOT_COMPLETED_PREFIX "1.0.0") ||
        gc_update_detail_says_not_completed(true, "The server did not answer") ||
        gc_update_detail_says_not_completed(true, nullptr)) return 15360;
    // 15383: setup failed while this service kept running: same wording.
    char detail[64];
    if (!gc_update_compose_not_completed("1.0.0", "The installer reported failure", detail, sizeof(detail)) ||
        strcmp(detail, "The update to 1.0.0 was not completed: The installer reported f") != 0 ||
        !gc_update_detail_says_not_completed(true, detail) || strlen(detail) != sizeof(detail) - 1 ||
        gc_update_compose_not_completed("", "no install", detail, sizeof(detail)) || detail[0]) return 15383;
    // Only folders setup itself made are cleared away.
    if (!gc_is_setup_temp_directory_name(L"greencurve-setup-0123456789abcdef0123") ||
        gc_is_setup_temp_directory_name(L"greencurve-setup-0123456789abcdef012") ||
        gc_is_setup_temp_directory_name(L"greencurve-setup-0123456789abcdef01234") ||
        gc_is_setup_temp_directory_name(L"greencurve-setup-0123456789abcdef012g") ||
        gc_is_setup_temp_directory_name(L"greencurve-setup-") ||
        gc_is_setup_temp_directory_name(L"Green Curve") ||
        gc_is_setup_temp_directory_name(nullptr)) return 15361;
    return 0;
}

} // namespace

int run_update_settings_tests() {
    if (int failure = run_failed_install_cases()) return failure;
    if (int failure = run_transport_and_retry()) return failure;
    if (int failure = run_settings_text()) return failure;
    if (int failure = run_channel_silence()) return failure;
    if (int failure = run_worker_claim()) return failure;
    if (int failure = run_folder_spelling()) return failure;
#ifdef _WIN32
    if (int failure = run_file_identity()) return failure;
    if (int failure = run_utf8_format()) return failure;
    if (int failure = run_setup_follow_up()) return failure;
#endif
    return 0;
}
#ifdef GC_UPDATE_SETTINGS_FIXTURE_MAIN
int main() { const int r = run_update_settings_tests(); if (r) fprintf(stderr, "update settings: %d\n", r); return r != 0; }
#endif
