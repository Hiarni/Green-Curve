// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Housekeeping in the daemon's state directory, on an already opened and
// checked directory descriptor: records that could not be understood are kept
// as "<name>.rejected", and temporary files an interrupted atomic write left
// behind are swept.  Include after the project headers.
#ifndef GREEN_CURVE_LINUX_DAEMON_STATE_FILES_H
#define GREEN_CURVE_LINUX_DAEMON_STATE_FILES_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

// ".<record>.bin.tmp.<suffix>", the suffix being hex digits, or "pid.attempt".
static inline bool linux_daemon_temp_name_is_ours(const char* name) {
    static const char kMark[] = ".bin.tmp.";
    if (!name || name[0] != '.') return false;
    const char* mark = strstr(name + 1, kMark);
    if (!mark || mark == name + 1) return false;
    const char* suffix = mark + sizeof(kMark) - 1;
    if (!*suffix) return false;
    for (; *suffix; ++suffix) {
        const char c = *suffix;
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || c == '.')) return false;
    }
    return true;
}

// Only the holder of the daemon instance lock may call this, so no live writer
// can own one of the files.  Returns how many were removed.  Best effort: a
// leftover is harmless apart from the space it takes.
static int linux_daemon_sweep_temporaries(int dirfd) {
    const int scanFd = openat(dirfd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (scanFd < 0) return 0;
    DIR* directory = fdopendir(scanFd);
    if (!directory) {
        close(scanFd);
        return 0;
    }
    int removed = 0;
    while (const struct dirent* entry = readdir(directory)) {
        struct stat st = {};
        if (linux_daemon_temp_name_is_ours(entry->d_name) &&
            fstatat(dirfd, entry->d_name, &st, AT_SYMLINK_NOFOLLOW) == 0 &&
            S_ISREG(st.st_mode) && unlinkat(dirfd, entry->d_name, 0) == 0)
            ++removed;
    }
    closedir(directory);
    return removed;
}

struct LinuxDaemonRejectedName {
    char text[288];
    explicit LinuxDaemonRejectedName(const char* name) : text() {
        snprintf(text, sizeof(text), "%s.rejected", name);
    }
};

static bool linux_daemon_record_was_set_aside(int dirfd, const char* name) {
    return faccessat(dirfd, LinuxDaemonRejectedName(name).text, F_OK, AT_SYMLINK_NOFOLLOW) == 0;
}

static bool linux_daemon_record_set_aside(int dirfd, const char* name) {
    return renameat(dirfd, name, dirfd, LinuxDaemonRejectedName(name).text) == 0 || errno == ENOENT;
}

static bool linux_daemon_record_forget_set_aside(int dirfd, const char* name) {
    return unlinkat(dirfd, LinuxDaemonRejectedName(name).text, 0) == 0 || errno == ENOENT;
}

#endif // GREEN_CURVE_LINUX_DAEMON_STATE_FILES_H
