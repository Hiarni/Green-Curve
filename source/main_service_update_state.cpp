// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The updater's service-side state: what the last check found, where the
// staged package lives, and the persisted policy.
//
// ## The settings are machine scope, not per user
//
// One machine has one installation, one service and therefore one update
// policy.  Putting the toggle in each user's config.ini would let two accounts
// disagree about whether a shared service may make outbound requests, and the
// service would have to pick a winner -- which is a question with no defensible
// answer.  So it lives beside the shared profile bank in
// %ProgramData%\Green Curve, whose directory is already created and hardened
// (SYSTEM + Administrators full, Users read-only) by
// ensure_machine_config_directory().
//
// That DACL is also exactly what the staging directory needs, and it is the
// reason the download lands there rather than in a temp folder: the file the
// service is about to execute as SYSTEM must not be writable by the
// unprivileged account that asked for the update.  Staging into the invoking
// user's %TEMP% and then elevating is the classic form of this bug, and the
// installer's own design notes already refuse it for the same reason.

// The wire struct spells its version buffer as a literal so service_protocol.h
// can stay include-free.  If the policy's bound ever moves, this is where the
// two are held together.
static_assert(SERVICE_UPDATE_VERSION_CHARS == GC_UPDATE_VERSION_MAX_CHARS,
              "wire version buffer must match update_version_policy.h");
static_assert(sizeof(((ServiceUpdateState*)nullptr)->detail) >= 128,
              "update detail buffer is too small to carry a useful reason");

// The staging directory is hardened and VERIFIED with the same helpers the
// shared profile bank uses.  Do not rely on include order to provide them.
#include "service_acl.h"
#include "update_freshness_policy.h"

#include "update_settings_policy.h"
#define GC_UPDATE_STAGING_DIR_NAME "updates"

struct GcUpdateRuntimeState {
    CRITICAL_SECTION lock;
    bool lockReady;

    ServiceUpdatePhase phase;
    GcUpdateDecision decision;
    GcUpdateAutoCheck autoCheck;
    int intervalSeconds;
    int consecutiveFailures;
    GcUpdateInstallRefusal lastRefusal;
    long long lastCheckUnix;    // last attempt: decides when the next one is due
    long long lastSuccessUnix;  // decides whether the channel went silent

    // The manifest from the last successful check.  Only ever written after its
    // signature verified; a failed check leaves the previous one alone rather
    // than clearing it, so a transient network problem does not make a
    // already-staged update disappear from the GUI.
    GcUpdateManifest manifest;
    bool manifestValid;
    GcUpdateFreshness freshness;
    // Highest version ever advertised by a signature-verified manifest.
    // Persisted, because the whole point is to notice a channel that goes
    // backwards across restarts. See update_channel_policy.h.
    char highestSeenVersion[GC_UPDATE_VERSION_MAX_CHARS];
    // The install started last, kept on disk while it is running and after it
    // completed; see gc_update_restore_install_confirmed().
    char installVersion[GC_UPDATE_VERSION_MAX_CHARS];
    long long installUnix;
    bool installConfirmed;
    // False until the settings on disk were read.  Saving before that would
    // replace the stored policy and the highest seen version with defaults.
    bool settingsLoaded;

    char stagedPath[MAX_PATH];
    bool packageStaged;
    bool packageVerified;
    bool installRunning;
    bool workerRunning;
    bool guiShutdownRequested;
    // The authenticated pipe session that requested this install.  Setup runs
    // in session 0, so this is the only safe way to tell it which interactive
    // token should receive the relaunched GUI.
    DWORD requestingSessionId;

    char detail[256];
};

static GcUpdateRuntimeState g_updateState = {};

static void service_update_state_init() {
    if (g_updateState.lockReady) return;
    InitializeCriticalSection(&g_updateState.lock);
    g_updateState.lockReady = true;
    g_updateState.phase = SERVICE_UPDATE_PHASE_IDLE;
    g_updateState.decision = GC_UPDATE_DECISION_REJECTED;
    g_updateState.autoCheck = GC_UPDATE_AUTO_CHECK_UNSET;
    g_updateState.intervalSeconds = GC_UPDATE_INTERVAL_DEFAULT_SECONDS;
    g_updateState.lastRefusal = GC_UPDATE_INSTALL_ALLOWED;
    g_updateState.requestingSessionId = (DWORD)-1;
}

// Every mutation goes through the lock: the pipe thread reads this state to
// answer GET_UPDATE_STATE while the worker thread is writing it.
struct GcUpdateStateLock {
    GcUpdateStateLock() {
        service_update_state_init();
        EnterCriticalSection(&g_updateState.lock);
    }
    ~GcUpdateStateLock() { LeaveCriticalSection(&g_updateState.lock); }
    GcUpdateStateLock(const GcUpdateStateLock&) = delete;
    GcUpdateStateLock& operator=(const GcUpdateStateLock&) = delete;
};

static void service_update_set_phase(ServiceUpdatePhase phase, const char* detail) {
    GcUpdateStateLock guard;
    g_updateState.phase = phase;
    if (detail) {
        StringCchCopyA(g_updateState.detail, sizeof(g_updateState.detail), detail);
    } else {
        g_updateState.detail[0] = 0;
    }
    debug_log("update state: phase=%d detail=%s\n", (int)phase,
              detail && detail[0] ? detail : "<none>");
}

// ---------------------------------------------------------------------------
// This machine's architecture
// ---------------------------------------------------------------------------

// The RUNNING system's architecture, not the one this binary was compiled for.
// An x64 build runs perfectly well under emulation on an arm64 machine, and
// offering it the x64 setup would quietly keep that machine on the emulated
// build forever.  IsWow64Process2 reports the native machine even when the
// caller is being emulated, which is precisely the question being asked.
static GcUpdateArch service_update_host_arch() {
    typedef BOOL (WINAPI *IsWow64Process2Fn)(HANDLE, USHORT*, USHORT*);
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    if (kernel) {
        IsWow64Process2Fn isWow64Process2 =
            reinterpret_cast<IsWow64Process2Fn>(
                GetProcAddress(kernel, "IsWow64Process2"));
        if (isWow64Process2) {
            USHORT processMachine = 0, nativeMachine = 0;
            if (isWow64Process2(GetCurrentProcess(), &processMachine, &nativeMachine)) {
                if (nativeMachine == IMAGE_FILE_MACHINE_ARM64) return GC_UPDATE_ARCH_ARM64;
                if (nativeMachine == IMAGE_FILE_MACHINE_AMD64) return GC_UPDATE_ARCH_X64;
                debug_log("update: unrecognized native machine 0x%04X\n",
                          (unsigned)nativeMachine);
                return GC_UPDATE_ARCH_UNKNOWN;
            }
        }
    }
    // Pre-1709 systems have no IsWow64Process2.  Those cannot be arm64 at all,
    // so the compiled architecture is the right answer there.
#if defined(_M_ARM64) || defined(__aarch64__)
    return GC_UPDATE_ARCH_ARM64;
#else
    return GC_UPDATE_ARCH_X64;
#endif
}

// ---------------------------------------------------------------------------
// Persisted policy
// ---------------------------------------------------------------------------

static bool service_update_settings_path(char* out, size_t outSize) {
    if (out && outSize) out[0] = 0;
    char machinePath[MAX_PATH] = {};
    if (!resolve_machine_config_path(machinePath, sizeof(machinePath))) return false;
    // Settings live in the same file as the shared profile bank, in their own
    // section, so there is one protected machine-scope document rather than two
    // with two DACLs to keep correct.
    return SUCCEEDED(StringCchCopyA(out, outSize, machinePath));
}

// Returns false when the settings could not be read; a missing file is read as
// the defaults.  Until it succeeds nothing is saved.
static bool service_update_load_settings() {
    char path[MAX_PATH] = {};
    if (!service_update_settings_path(path, sizeof(path))) {
        debug_log("update settings: cannot resolve the machine config path; using defaults\n");
        return false;
    }
    // Read as one snapshot under the config lock, then published: the save path
    // takes the config lock before the state lock, and so must this one.
    HANDLE configMutex = nullptr;
    if (!enter_config_storage_lock(&configMutex)) {
        debug_log("update settings: the config lock is unavailable; using defaults\n");
        return false;
    }
    const int mode = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "auto_check",
                                    GC_UPDATE_AUTO_CHECK_UNSET);
    const int interval = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "interval_seconds",
                                        GC_UPDATE_INTERVAL_DEFAULT_SECONDS);
    // Stored as seconds since the epoch in two halves: get_config_int is an
    // int, and a 64-bit timestamp does not fit one.  The join is pure and
    // asserted (4360-4369) because getting it wrong silently stops the updater
    // checking rather than failing anywhere visible.
    const int lastCheckHigh = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "last_check_high", 0);
    const int lastCheckLow = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "last_check_low", 0);
    // A file from before this value existed starts from its last check.
    const int lastSuccessHigh = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "last_success_high", lastCheckHigh);
    const int lastSuccessLow = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "last_success_low", lastCheckLow);
    const int failures = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "consecutive_failures", 0);
    char highestSeen[GC_UPDATE_VERSION_MAX_CHARS] = {};
    get_config_string(path, GC_UPDATE_CONFIG_SECTION, "highest_seen_version", "",
                      highestSeen, sizeof(highestSeen));
    char installVersion[GC_UPDATE_VERSION_MAX_CHARS] = {};
    get_config_string(path, GC_UPDATE_CONFIG_SECTION, "install_version", "",
                      installVersion, sizeof(installVersion));
    const long long installUnix = gc_update_join_timestamp(
        get_config_int(path, GC_UPDATE_CONFIG_SECTION, "install_time_high", 0),
        get_config_int(path, GC_UPDATE_CONFIG_SECTION, "install_time_low", 0));
    const bool installConfirmed = get_config_int(path, GC_UPDATE_CONFIG_SECTION, "install_confirmed", 0) != 0;
    leave_config_storage_lock(configMutex);

    GcUpdateStateLock guard;
    // An out-of-range value in a hand-edited file falls back to UNSET rather
    // than to ON: a file we cannot read confidently must not be what turns on
    // outbound network traffic.
    g_updateState.autoCheck = (mode == GC_UPDATE_AUTO_CHECK_ON) ? GC_UPDATE_AUTO_CHECK_ON
                            : (mode == GC_UPDATE_AUTO_CHECK_OFF) ? GC_UPDATE_AUTO_CHECK_OFF
                            : GC_UPDATE_AUTO_CHECK_UNSET;
    g_updateState.intervalSeconds = gc_update_clamp_interval(interval);
    g_updateState.lastCheckUnix = gc_update_join_timestamp(lastCheckHigh, lastCheckLow);
    g_updateState.lastSuccessUnix = gc_update_join_timestamp(lastSuccessHigh, lastSuccessLow);
    g_updateState.consecutiveFailures = failures < 0 ? 0 : failures;
    StringCchCopyA(g_updateState.highestSeenVersion,
                   sizeof(g_updateState.highestSeenVersion), highestSeen);
    StringCchCopyA(g_updateState.installVersion, sizeof(g_updateState.installVersion),
                   installVersion);
    g_updateState.installUnix = installUnix;
    g_updateState.installConfirmed = installConfirmed;

    debug_log("update settings: autoCheck=%d interval=%ds lastCheck=%lld failures=%d\n",
              (int)g_updateState.autoCheck, g_updateState.intervalSeconds,
              g_updateState.lastCheckUnix, g_updateState.consecutiveFailures);
    g_updateState.settingsLoaded = true;
    return true;
}

// main_service_update_cache.cpp
static void service_update_settle_install_record(bool startSucceeded);
static bool g_updateStartSucceeded = false;
// The package on disk is of no use to the version that is starting.
static bool g_updateStagingObsolete = false;

// Called before anything changes the settings in memory, so a start that could
// not read them is caught up first.
static bool service_update_ensure_settings_loaded() {
    {
        GcUpdateStateLock guard;
        if (g_updateState.settingsLoaded) return true;
    }
    if (!service_update_load_settings()) return false;
    // The start could not judge the recorded install without its record.
    if (g_updateStartSucceeded) service_update_settle_install_record(true);
    return true;
}

// Returns false, with the reason logged, when the settings are not on disk.
static bool service_update_save_settings() {
    char path[MAX_PATH] = {};
    if (!service_update_settings_path(path, sizeof(path))) {
        debug_log("update settings: cannot resolve the machine config path; not saved\n");
        return false;
    }
    char err[256] = {};
    if (!ensure_machine_config_directory(err, sizeof(err))) {
        debug_log("update settings: cannot prepare the machine config directory: %s\n",
                  err[0] ? err : "unknown");
        return false;
    }

    // Held across the write and the ACL check after it: the bank's content
    // proof runs under this lock.  The writer protects the file before it
    // replaces the bank.
    HANDLE configMutex = nullptr;
    if (!enter_config_storage_lock(&configMutex)) {
        debug_log("update settings: the config lock is unavailable; settings not saved\n");
        return false;
    }
    // The snapshot is taken inside the config lock.  Taken before it, a save
    // that waited here would write older values over a newer save.
    char section[512] = {};
    bool ok = false, loaded = false;
    {
        GcUpdateStateLock guard;
        loaded = g_updateState.settingsLoaded;
        const GcUpdateSettings settings = {
            (int)g_updateState.autoCheck, g_updateState.intervalSeconds,
            g_updateState.consecutiveFailures, g_updateState.lastCheckUnix,
            g_updateState.lastSuccessUnix, g_updateState.highestSeenVersion,
            g_updateState.installVersion, g_updateState.installUnix,
            g_updateState.installConfirmed};
        ok = gc_update_format_settings_section(settings, section, sizeof(section));
    }
    const char* replaced[] = {GC_UPDATE_CONFIG_SECTION};
    if (!loaded) {
        ok = false;
        set_message(err, sizeof(err), "the stored settings could not be read, so they are kept");
    } else if (!ok) {
        set_message(err, sizeof(err), "the settings text is too long");
    } else {
        ok = write_config_sections_atomic(path, section, replaced, 1, err, sizeof(err), true);
        // Zero is the documented result of a successful cache flush.
        (void)gc_WritePrivateProfileStringUtf8(nullptr, nullptr, nullptr, path);
    }
    if (!ok) debug_log("update settings: not saved: %s\n", err[0] ? err : "unknown");

    // The settings file must keep its protected DACL: it is read by the service
    // to decide whether to make outbound requests, so a standard user who could
    // rewrite it could turn the updater on for everyone.
    Win32Utf8Path widePath(path);
    if (ok && widePath.valid_for(path)) {
        char aclErr[256] = {};
        if (!harden_machine_config_file_required(widePath.value, path, aclErr, sizeof(aclErr))) {
            // Already saved, and the writer protected the file before the
            // rename: a failure here must not be reported as "not changed".
            debug_log("update settings: DACL re-check failed after the save: %s\n",
                      aclErr[0] ? aclErr : "unknown");
        }
    }
    leave_config_storage_lock(configMutex);
    return ok;
}

static long long service_update_now_unix();

// Record the install about to start, or that it did not complete.  On disk,
// because setup ends this process either way.
static bool service_update_record_install(bool starting) {
    char version[GC_UPDATE_VERSION_MAX_CHARS] = {};
    {
        GcUpdateStateLock guard;
        if (starting) StringCchCopyA(version, sizeof(version), g_updateState.manifest.version.text);
        else if (!g_updateState.installVersion[0]) return true;
        StringCchCopyA(g_updateState.installVersion, sizeof(g_updateState.installVersion), version);
        g_updateState.installUnix = version[0] ? service_update_now_unix() : 0;
        g_updateState.installConfirmed = false;
    }
    const bool saved = service_update_save_settings();
    debug_log("update install: record version='%s' saved=%d\n", version, saved ? 1 : 0);
    return saved;
}

// ---------------------------------------------------------------------------
// Staging directory
// ---------------------------------------------------------------------------

// %ProgramData%\Green Curve\updates -- inside the proven machine config
// directory, with the same SYSTEM+Administrators full / Users read-and-execute
// DACL.  A standard user can see the staged installer and cannot replace it,
// which is the property the whole design turns on.
//
// A subfolder only carries that DACL when WE create it, so an existing one is
// never adopted on faith: it is used only when its handle proves our exact
// DACL and a privileged owner, and anything else -- a folder pre-created
// before the parent was ours, a junction, a file -- is set aside and replaced
// by a folder created with the descriptor in the call.  Nothing here rewrites
// the ACL of an existing object, and a reparse point is never followed.  A
// directory we cannot prove we own must not become the place a SYSTEM process
// downloads a file it will later launch.
static bool service_update_staging_dir(char* out, size_t outSize, char* err, size_t errSize) {
    if (out && outSize) out[0] = 0;
    if (!ensure_machine_config_directory(err, errSize)) return false;

    // The DIRECTORY, not the bank file: whether shared-profiles.ini's bytes are
    // proven says nothing about a folder this function claims and verifies.
    char machineDir[MAX_PATH] = {};
    if (!resolve_machine_config_dir(machineDir, sizeof(machineDir))) {
        set_message(err, errSize, "Cannot resolve the machine config directory");
        return false;
    }
    if (FAILED(StringCchPrintfA(out, outSize, "%s\\%s", machineDir,
                                GC_UPDATE_STAGING_DIR_NAME))) {
        set_message(err, errSize, "Update staging path is too long");
        return false;
    }
    Win32Utf8Path stagingPath(out);
    if (!stagingPath.valid_for(out)) {
        set_message(err, errSize, "Update staging path could not be encoded");
        out[0] = 0;
        return false;
    }
    static volatile LONG s_stagingClaimFailures = 0;
    char claimErr[256] = {};
    const int claim = service_claim_protected_directory(stagingPath.value,
        GC_SERVICE_ACL_DIRECTORY, true, true, nullptr, claimErr, sizeof(claimErr));
    log_machine_dir_claim("update staging", claim, claimErr, &s_stagingClaimFailures);
    if (claim == GC_SERVICE_CLAIM_FAILED) {
        set_message(err, errSize, "Update staging directory is not provably protected: %s",
                    claimErr[0] ? claimErr : "unknown");
        out[0] = 0;
        return false;
    }
    return true;
}

// Defined with the launch code (main_service_update_launch.cpp), which the
// amalgamation includes after this shard.
static bool service_update_launch_name_is_ours(const char* name);
static bool service_update_remove_stale_launch_dir(const char* dirUtf8);

// Remove any previously staged packages.  Called before staging a new one and
// after a successful install, so a verified-but-superseded installer is never
// left lying around for a later run to pick up by name.
static void service_update_clear_staging() {
    char dir[MAX_PATH] = {};
    char err[256] = {};
    if (!service_update_staging_dir(dir, sizeof(dir), err, sizeof(err))) return;

    char pattern[MAX_PATH] = {};
    if (FAILED(StringCchPrintfA(pattern, sizeof(pattern), "%s\\*", dir))) return;
    WIN32_FIND_DATAA fd = {};
    HANDLE find = gc_FindFirstFileUtf8(pattern, &fd);
    if (find == INVALID_HANDLE_VALUE) return;
    int removed = 0;
    int removedDirs = 0;
    int removedLaunchDirs = 0;
    do {
        char filePath[MAX_PATH] = {};
        if (FAILED(StringCchPrintfA(filePath, sizeof(filePath), "%s\\%s", dir,
                                   fd.cFileName))) {
            continue;
        }
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            // Apart from a launch folder whose handle proves it ours, a
            // directory here is never ours: the staged names are all flat
            // files.  Skipping them used to be "be conservative", but it
            // is exactly the shape an attacker plants -- a DIRECTORY named
            // greencurve-<version>-windows-x64-setup.exe, which the download's
            // CREATE_NEW then fails on forever, surviving every sweep.  The
            // directory is now proven SYSTEM/Administrators-only by
            // service_update_staging_dir() before we get here, so removing an
            // entry inside it is a write into a place we own.  Skip "." and
            // ".." defensively even though a FindFirst pattern never returns
            // them.
            if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) {
                continue;
            }
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0 &&
                service_update_launch_name_is_ours(fd.cFileName) &&
                service_update_remove_stale_launch_dir(filePath)) {
                // A previous launch's private folder, proven ours by its
                // handle before anything in it is touched.
                removedLaunchDirs++;
            } else if ((fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
                // Never recurse or follow one; a link named like a task is
                // still not ours, and RemoveDirectory removes the link itself.
                removedDirs += gc_RemoveDirectoryUtf8(filePath) ? 1 : 0;
            } else if (gc_RemoveDirectoryUtf8(filePath)) {
                // Only succeeds when empty, which is the normal case for a
                // planted obstruction.
                removedDirs++;
            } else {
                // Non-empty: log it rather than recursing. A recursive delete
                // in a SYSTEM process is exactly the operation that must never
                // walk a tree it did not create.
                debug_log("update staging: left a non-empty foreign directory in place\n");
            }
            continue;
        }
        if (gc_DeleteFileUtf8(filePath)) removed++;
    } while (gc_FindNextFileUtf8(find, &fd));
    FindClose(find);

    GcUpdateStateLock guard;
    g_updateState.stagedPath[0] = 0;
    g_updateState.packageStaged = false;
    g_updateState.packageVerified = false;
    if (removed) debug_log("update staging: cleared %d stale file(s)\n", removed);
    if (removedDirs) debug_log("update staging: removed %d planted/foreign directory entry(ies)\n", removedDirs);
    if (removedLaunchDirs) debug_log("update staging: removed %d stale launch directory(ies)\n", removedLaunchDirs);
}

// ---------------------------------------------------------------------------
// Projection onto the wire
// ---------------------------------------------------------------------------

static long long service_update_now_unix() {
    FILETIME ft = {};
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER value = {};
    value.LowPart = ft.dwLowDateTime;
    value.HighPart = ft.dwHighDateTime;
    // 100ns ticks since 1601 -> seconds since 1970.
    return (long long)((value.QuadPart / 10000000ULL) - 11644473600ULL);
}

// Whether this is an installed copy with an installer to upgrade, as opposed to
// a portable .7z extraction.  Read from the ARP entry the installer writes.
static bool service_update_is_installed_copy(char* installDirOut, size_t installDirSize);

// Stamped onto every response, next to outcomeSeverity, by the single place
// that writes a response out.
static void service_update_populate_response(ServiceUpdateState* out) {
    if (!out) return;
    ServiceUpdateState blank = {};
    *out = blank;
    service_update_state_init();

    // Resolved BEFORE the lock is taken.  This opens a registry key and stats a
    // directory, and it is stamped onto every single response the service
    // sends, so doing it under the lock made every response serialize against
    // the update worker for the length of two round trips to the registry and
    // the filesystem -- for a value the worker neither reads nor publishes.
    char installDir[MAX_PATH] = {};
    bool installedCopy =
        service_update_is_installed_copy(installDir, sizeof(installDir));

    GcUpdateStateLock guard;
    out->phase = (gc_u32)g_updateState.phase;
    out->decision = (gc_u32)g_updateState.decision;
    out->autoCheck = (gc_u32)g_updateState.autoCheck;
    out->intervalSeconds = (gc_u32)g_updateState.intervalSeconds;
    out->consecutiveFailures = (gc_u32)g_updateState.consecutiveFailures;
    out->lastRefusal = (gc_u32)g_updateState.lastRefusal;
    out->lastCheckUnix = (gc_u64)(g_updateState.lastCheckUnix > 0
                                      ? g_updateState.lastCheckUnix : 0);
    out->packageStaged = g_updateState.packageStaged ? 1 : 0;
    out->packageVerified = g_updateState.packageVerified ? 1 : 0;
    out->installRunning = g_updateState.installRunning ? 1 : 0;
    out->workerRunning = g_updateState.workerRunning ? 1 : 0;
    out->guiShutdownRequested =
        g_updateState.guiShutdownRequested && g_updateState.installRunning ? 1 : 0;

    out->isInstalledCopy = installedCopy ? 1 : 0;

    StringCchCopyA(out->installedVersion, sizeof(out->installedVersion), APP_VERSION);
    if (g_updateState.manifestValid && g_updateState.manifest.valid) {
        StringCchCopyA(out->availableVersion, sizeof(out->availableVersion),
                       g_updateState.manifest.version.text);
        const GcUpdateAsset* asset =
            gc_update_select_asset(&g_updateState.manifest, service_update_host_arch());
        out->availableBytes = asset ? (gc_u64)asset->size : 0;
    }
    StringCchCopyA(out->detail, sizeof(out->detail), g_updateState.detail);
    const GcUpdateFreshStatus freshStatus = g_updateState.manifestValid
        ? gc_update_fresh_time_status(&g_updateState.freshness, service_update_now_unix())
        : GC_UPDATE_FRESH_OK;
    if (freshStatus != GC_UPDATE_FRESH_OK) {
        out->decision = GC_UPDATE_DECISION_REJECTED;
        out->packageVerified = 0;
        StringCchCopyA(out->detail, sizeof(out->detail),
                       gc_update_fresh_status_text(freshStatus));
    }

    // Computed here rather than in the GUI because the high-water mark is
    // machine scope and the GUI is per-user: two accounts must not disagree
    // about whether the channel went backwards.  Takes the second reserved
    // byte, like workerRunning took the first, so the struct size is unchanged
    // and an older peer reads it as the zero it always was.
    out->channelState = (gc_u8)gc_update_channel_state(
        (GcUpdateAutoCheck)g_updateState.autoCheck,
        g_updateState.lastSuccessUnix, service_update_now_unix(),
        g_updateState.highestSeenVersion,
        g_updateState.manifestValid && g_updateState.manifest.valid
            ? g_updateState.manifest.version.text
            : "");
}
