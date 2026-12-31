// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// File I/O of the stalled fan's record (fan_stall_record.h).  Included at the
// end of linux_daemon_state.cpp, whose atomic root-owned store it uses.

bool linux_fan_stall_record_store(const char* path, const FanStallRecord* record, char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    return store_record_atomic(path, record, sizeof(*record), "fan stall", err, errSize);
}

int linux_fan_stall_record_load(const char* path, FanStallRecord* record, char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    memset(record, 0, sizeof(*record));
    char name[256] = {};
    const int dirfd = open_state_directory(path, name, sizeof(name), err, errSize);
    if (dirfd < 0) return -1;
    const int fd = openat(dirfd, name, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    const int openError = errno;
    close(dirfd);
    if (fd < 0) {
        if (openError == ENOENT) return 0;
        gc_snprintf(err, errSize, "cannot open the fan stall record: %s", strerror(openError));
        return -1;
    }
    struct stat status = {};
    const bool ok = fstat(fd, &status) == 0 && S_ISREG(status.st_mode) && status.st_uid == 0 &&
        status.st_nlink == 1 && (status.st_mode & 0077) == 0 && status.st_size == (off_t)sizeof(*record) &&
        gc_read_record(::read, fd, record, sizeof(*record)) == (ssize_t)sizeof(*record);
    close(fd);
    if (!ok) gc_strlcpy(err, errSize, "fan stall record is invalid");
    return ok ? 1 : -1;
}
