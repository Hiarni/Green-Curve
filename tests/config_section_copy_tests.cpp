// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Sections carried through a whole-file profile rewrite (15060-15067).
#include <stdio.h>
#include "app_shared.h"
#include "profile_lock_index_policy.h"
#ifdef _WIN32
#include "config_section_copy.h"
#endif

namespace {
#ifdef _WIN32
int run_section_copy() {
    char dir[MAX_PATH], path[MAX_PATH];
    if (!GetTempPathA(MAX_PATH, dir) || !GetTempFileNameA(dir, "gcs", 0, path)) return 15060;
    FILE* file = nullptr;
    if (fopen_s(&file, path, "wb") || !file) return 15061;
    // 2000 keys need more than the 16 KiB the rewrite used to read.
    const int total = 2000;
    fprintf(file, "[profile2_curve]\r\n");
    for (int i = 0; i < total; ++i) fprintf(file, "point_number_%04d=%d\r\n", i, i);
    fprintf(file, "[other]\r\na=1\r\n");
    fclose(file);
    int seen = 0;
    bool ordered = true;
    const auto count = [&](const char* key, const char* value) {
        char expected[32];
        snprintf(expected, sizeof(expected), "point_number_%04d", seen);
        ordered = ordered && !strcmp(key, expected) && atoi(value) == seen;
        ++seen;
    };
    int result = 0;
    if (!config_section_copy_values(path, "profile2_curve", count) || seen != total || !ordered) result = 15062;
    seen = 0;
    if (!result && config_section_copy_values(path, "profile2_curve", count, 16384)) result = 15063;
    if (!result && seen) result = 15064;
    const auto ignore = [](const char*, const char*) {};
    if (!result && config_section_copy_values(path, "profile2_curve", ignore, 1024 * 1024, 4)) result = 15065;
    if (!result && !config_section_copy_values(path, "missing", ignore)) result = 15066;
    DeleteFileA(path);
    return result;
}
#endif
} // namespace

int run_config_section_copy_tests() {
    if (!profile_lock_index_valid(-1) || !profile_lock_index_valid(0) ||
        !profile_lock_index_valid(VF_NUM_POINTS - 1) || profile_lock_index_valid(VF_NUM_POINTS) ||
        profile_lock_index_valid(200) || profile_lock_index_valid(-2)) return 15067;
#ifdef _WIN32
    return run_section_copy();
#else
    return 0;
#endif
}
#ifdef GC_SECTION_COPY_FIXTURE_MAIN
int main() { const int r = run_config_section_copy_tests(); if (r) fprintf(stderr, "section copy: %d\n", r); return r != 0; }
#endif
