// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_LINUX_CONFIG_LOCK_H
#define GREEN_CURVE_LINUX_CONFIG_LOCK_H
#include "linux_debug_log.h"
#include "linux_output_directory.h"
#include "linux_port_internal.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

// Stable side lock survives atomic replacement. All local config writers hold
// it across their entire read-modify-write transaction, including bank import.
class LinuxConfigLock {
    int fd_ = -1;
    static void hand_to_folder_owner(int fd, const char* path) {
        const int directory = linux_open_output_directory(path_dirname(path).c_str(), true);
        if (directory < 0) return;
        const char* slash = strrchr(path, '/');
        uid_t uid = 0; gid_t gid = 0;
        if (linux_root_write_owner(directory, slash ? slash + 1 : path, &uid, &gid) && fchown(fd, uid, gid) != 0)
            linux_debug_logf("config lock: owner not set (%s)", strerror(errno));
        close(directory);
    }
public:
    LinuxConfigLock(const char* path, char* why, size_t whySize) {
        const auto fail = [&] { set_message(why, whySize, "Could not acquire profile storage lock"); };
        if (!path || !*path || !ensure_directory_recursive(path_dirname(path).c_str(), why, whySize)) { fail(); return; }
        const std::string lockPath = std::string(path) + ".lock";
        const int flags = O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK;
        int fd = open(lockPath.c_str(), flags | O_EXCL, 0600);
        const bool created = fd >= 0;
        if (!created && errno == EEXIST) fd = open(lockPath.c_str(), flags, 0600);
        if (fd < 0) { fail(); return; }
        struct stat status{};
        if (fstat(fd, &status) != 0 || !S_ISREG(status.st_mode) || status.st_nlink != 1 ||
            (geteuid() != 0 && status.st_uid != geteuid())) {
            close(fd); fail(); return;
        }
        // A lock root leaves behind in a user's folder would lock that user out
        // of saving.  Only the file this call made: never one found there.
        if (created && geteuid() == 0) hand_to_folder_owner(fd, path);
        int result;
        do { result = flock(fd, LOCK_EX); } while (result != 0 && errno == EINTR);
        if (result != 0) { close(fd); fail(); return; }
        fd_ = fd;
    }
    ~LinuxConfigLock() { if (fd_ >= 0) { (void)flock(fd_, LOCK_UN); close(fd_); } }
    bool locked() const { return fd_ >= 0; }
    LinuxConfigLock(const LinuxConfigLock&) = delete;
    LinuxConfigLock& operator=(const LinuxConfigLock&) = delete;
};
#endif
