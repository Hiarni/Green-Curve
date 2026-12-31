// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Updater settings text, worker claim, install folder spelling and file
// identity (15040-15059).
#include <stdio.h>
#include <string.h>
#include "installer_plan_policy.h"
#include "update_settings_policy.h"
#ifdef _WIN32
#include <windows.h>
#include <strsafe.h>
#include "win32_file_identity.h"
#endif

namespace {

int run_settings_text() {
    char text[384];
    const long long when = (3LL << 32) | 0x80000001LL;
    GcUpdateSettings s = {1, 86400, 2, when, "0.35.0"};
    if (!gc_update_format_settings_section(s, text, sizeof(text))) return 15040;
    // One section, every value, and both halves of one timestamp.
    if (strcmp(text, "[updates]\r\nauto_check=1\r\ninterval_seconds=86400\r\n"
                     "consecutive_failures=2\r\nlast_check_high=3\r\n"
                     "last_check_low=-2147483647\r\nhighest_seen_version=0.35.0\r\n\r\n")) return 15041;
    if (gc_update_join_timestamp(3, -2147483647) != when) return 15042;
    s.highestSeenVersion = "";
    if (!gc_update_format_settings_section(s, text, sizeof(text)) ||
        strstr(text, "highest_seen_version")) return 15043;
    char tiny[24];
    if (gc_update_format_settings_section(s, tiny, sizeof(tiny)) || tiny[0]) return 15044;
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
    DeleteFileW(two);
    if (!result && win32_paths_name_same_file(one, two)) result = 15056;
    DeleteFileW(one);
    return result;
}
#endif

} // namespace

int run_update_settings_tests() {
    if (int failure = run_settings_text()) return failure;
    if (int failure = run_worker_claim()) return failure;
    if (int failure = run_folder_spelling()) return failure;
#ifdef _WIN32
    if (int failure = run_file_identity()) return failure;
#endif
    return 0;
}
#ifdef GC_UPDATE_SETTINGS_FIXTURE_MAIN
int main() { const int r = run_update_settings_tests(); if (r) fprintf(stderr, "update settings: %d\n", r); return r != 0; }
#endif
