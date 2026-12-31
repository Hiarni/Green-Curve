// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#include "log_redaction_policy.h"
#include "profile_shared_copy_policy.h"

// Machine-wide profile bank. A published slot contains both its settings and
// the stable GPU identity selected by the administrator at publication time.

static bool machine_profile_section_names(int slot, char* controls,
    size_t controlsSize, char* curve, size_t curveSize, char* fan,
    size_t fanSize, char* gpu, size_t gpuSize) {
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return false;
    return SUCCEEDED(StringCchPrintfA(controls, controlsSize, "profile%d", slot)) &&
        SUCCEEDED(StringCchPrintfA(curve, curveSize, "profile%d_curve", slot)) &&
        SUCCEEDED(StringCchPrintfA(fan, fanSize, "profile%d_fan_curve", slot)) &&
        SUCCEEDED(StringCchPrintfA(gpu, gpuSize, "profile%d_gpu", slot));
}

static bool replace_machine_profile_slot_sections(const char* machinePath,
    int slot, const char* replacement, const char* alsoReplaced, char* err, size_t errSize) {
    char controls[32] = {}, curve[32] = {}, fan[32] = {}, gpu[32] = {};
    char publish[32] = {};
    if (!machine_profile_section_names(slot, controls, ARRAY_COUNT(controls),
            curve, ARRAY_COUNT(curve), fan, ARRAY_COUNT(fan), gpu,
            ARRAY_COUNT(gpu)) ||
        FAILED(StringCchPrintfA(publish, ARRAY_COUNT(publish),
            "profile%d_publish", slot))) {
        set_message(err, errSize, "Invalid machine profile slot %d", slot);
        return false;
    }
    const char* replaced[9] = { controls, curve, fan, gpu, publish };
    int replaceCount = 5;
    if (alsoReplaced) replaced[replaceCount++] = alsoReplaced;
    // Slot 1 is also mirrored into legacy sections by the profile writer.
    // Coupled invalidation/clear must remove those aliases or the fallback
    // reader would still see a partially published slot after cleanup.
    if (slot == 1) {
        replaced[replaceCount++] = "controls";
        replaced[replaceCount++] = "curve";
        replaced[replaceCount++] = "fan_curve";
    }
    return write_config_sections_atomic(machinePath,
        replacement ? replacement : "", replaced, replaceCount,
        err, errSize);
}

enum MachineProfilePublishState {
    MACHINE_PROFILE_PUBLISH_LEGACY = 0,
    MACHINE_PROFILE_PUBLISH_IN_PROGRESS,
    MACHINE_PROFILE_PUBLISH_COMMITTED,
    MACHINE_PROFILE_PUBLISH_INVALID,
};

static MachineProfilePublishState machine_profile_publish_state(
    const char* machinePath, int slot) {
    char section[32] = {}, value[32] = {};
    if (!machinePath || slot < 1 || slot > CONFIG_NUM_SLOTS ||
        FAILED(StringCchPrintfA(section, ARRAY_COUNT(section),
            "profile%d_publish", slot)) ||
        !get_config_string(machinePath, section, "state", "", value,
            sizeof(value))) return MACHINE_PROFILE_PUBLISH_INVALID;
    if (!value[0]) return MACHINE_PROFILE_PUBLISH_LEGACY;
    if (_stricmp(value, "publishing") == 0) {
        return MACHINE_PROFILE_PUBLISH_IN_PROGRESS;
    }
    if (_stricmp(value, "committed") == 0) {
        return MACHINE_PROFILE_PUBLISH_COMMITTED;
    }
    return MACHINE_PROFILE_PUBLISH_INVALID;
}

static bool machine_profile_slot_is_coherent(
    const char* machinePath, int slot) {
    if (!machinePath || !is_profile_slot_saved(machinePath, slot)) return false;
    MachineProfilePublishState state =
        machine_profile_publish_state(machinePath, slot);
    char controls[32] = {}, curve[32] = {}, fan[32] = {}, gpu[32] = {};
    ConfiguredGpuSelection selection = {};
    char err[256] = {};
    if (!machine_profile_section_names(slot, controls, ARRAY_COUNT(controls),
            curve, ARRAY_COUNT(curve), fan, ARRAY_COUNT(fan), gpu,
            ARRAY_COUNT(gpu))) return false;
    bool gpuBindingPresent = config_section_has_keys(machinePath, gpu);
    if (state == MACHINE_PROFILE_PUBLISH_LEGACY) {
        // Pre-marker banks may also predate GPU binding entirely. Absence is
        // handled by the single-adapter-only compatibility path; a present but
        // malformed binding is never downgraded to an ordinal.
        return !gpuBindingPresent ||
            load_configured_gpu_selection_from_section(machinePath, gpu,
                &selection, err, sizeof(err));
    }
    return state == MACHINE_PROFILE_PUBLISH_COMMITTED && gpuBindingPresent &&
        load_configured_gpu_selection_from_section(machinePath, gpu,
            &selection, err, sizeof(err));
}

static bool configured_gpu_selections_equal(
    const ConfiguredGpuSelection* a, const ConfiguredGpuSelection* b) {
    if (!a || !b || a->legacyIndex != b->legacyIndex ||
        a->stableIdentityPresent != b->stableIdentityPresent) return false;
    if (!a->stableIdentityPresent) return true;
    return a->locationRole == b->locationRole &&
        configured_gpu_base_identity_matches(&a->identity, &b->identity) &&
        configured_gpu_identity_has_bdf(&a->identity) ==
            configured_gpu_identity_has_bdf(&b->identity) &&
        (!configured_gpu_identity_has_bdf(&a->identity) ||
         (a->identity.pciDomain == b->identity.pciDomain &&
          a->identity.pciBus == b->identity.pciBus &&
          a->identity.pciDevice == b->identity.pciDevice &&
          a->identity.pciFunction == b->identity.pciFunction));
}

bool is_machine_profile_slot_saved(int slot) {
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return false;
    char machinePath[MAX_PATH] = {};
    return resolve_machine_config_path(machinePath, sizeof(machinePath)) &&
        machine_profile_slot_is_coherent(machinePath, slot);
}

bool load_machine_profile_gpu_selection(int slot,
    ConfiguredGpuSelection* selectionOut, char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    if (!selectionOut || slot < 1 || slot > CONFIG_NUM_SLOTS) {
        set_message(err, errSize, "Invalid machine profile GPU selection");
        return false;
    }
    char machinePath[MAX_PATH] = {}, controls[32] = {}, curve[32] = {};
    char fan[32] = {}, gpu[32] = {};
    if (!resolve_machine_config_path(machinePath, sizeof(machinePath)) ||
        !machine_profile_section_names(slot, controls, ARRAY_COUNT(controls),
            curve, ARRAY_COUNT(curve), fan, ARRAY_COUNT(fan), gpu,
            ARRAY_COUNT(gpu))) {
        set_message(err, errSize, "Cannot resolve machine profile GPU selection");
        return false;
    }
    MachineProfilePublishState publishState =
        machine_profile_publish_state(machinePath, slot);
    if (publishState == MACHINE_PROFILE_PUBLISH_IN_PROGRESS ||
        publishState == MACHINE_PROFILE_PUBLISH_INVALID) {
        set_message(err, errSize,
            "Shared slot %d publication is incomplete", slot);
        return false;
    }
    // The generic parser intentionally treats an absent section as a legacy
    // ordinal-zero config. Distinguish absence here so callers can apply the
    // explicit single-adapter-only compatibility policy.
    if (!config_section_has_keys(machinePath, gpu)) {
        set_message(err, errSize,
            "Shared slot %d has no published GPU binding", slot);
        return false;
    }
    return load_configured_gpu_selection_from_section(machinePath, gpu,
        selectionOut, err, errSize);
}

bool copy_profile_slot_to_machine_config(const char* srcPath, int slot,
    char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    if (!srcPath || slot < 1 || slot > CONFIG_NUM_SLOTS) {
        set_message(err, errSize, "Invalid machine profile copy arguments");
        return false;
    }
    if (!is_elevated()) {
        set_message(err, errSize,
            "Publishing a profile to the machine-wide bank requires administrator rights");
        return false;
    }
    if (!ensure_machine_config_directory(err, errSize)) return false;
    char machinePath[MAX_PATH] = {};
    if (!resolve_machine_config_path(machinePath, sizeof(machinePath))) {
        set_message(err, errSize, "Cannot resolve machine config path");
        return false;
    }

    ConfigStorageLockGuard transactionLock;
    if (!transactionLock.locked()) {
        set_message(err, errSize,
            "Failed to acquire the shared-profile publication lock");
        return false;
    }
    if (!is_profile_slot_saved(srcPath, slot)) {
        set_message(err, errSize,
            "Slot %d is empty; there is no profile to publish", slot);
        return false;
    }
    // The stored record is published as it is. Loading and saving it again
    // filled every value it leaves out from this process's editor and readback,
    // and needed a GPU curve for a record that is bound only when it is loaded.
    ConfiguredGpuSelection configuredGpu = {};
    char detail[256] = {};
    std::string sourceText, slotSections;
    bool sourceOk = config_profile_text::read_for_rewrite(srcPath, sourceText, detail, sizeof(detail)) &&
        config_profile_text::slot_sections(sourceText, slot, slotSections, detail, sizeof(detail));
    if (sourceOk) {
        std::string body;
        ProfileCodecError decodeError{};
        auto document = std::make_unique<ProfileDocument>();
        bool isDocument = false;
        sourceOk = profile_slot::extract(slotSections, slot, body, isDocument, &decodeError) &&
            (!isDocument || profile_slot_decode(body, *document, isDocument, &decodeError));
        if (!sourceOk) set_message(detail, sizeof(detail), "%s", decodeError.message);
        DesiredSettings desired = {};
        if (sourceOk && !isDocument)
            sourceOk = load_profile_from_config(srcPath, slot, &desired, detail, sizeof(detail),
                PROFILE_READ_FOR_OWNERSHIP);
    }
    if (!sourceOk) {
        debug_log("machine profile bank: slot %d not published, source record refused: %s\n",
            slot, detail[0] ? detail : "unknown");
        set_message(err, errSize, "Failed loading source profile: %s",
            detail[0] ? detail : "unknown");
        return false;
    }
    if (!config_section_has_keys(srcPath, "gpu") ||
        !load_configured_gpu_selection(srcPath, &configuredGpu,
            detail, sizeof(detail))) {
        set_message(err, errSize,
            "Cannot publish slot %d without its selected GPU: %s", slot,
            detail[0] ? detail : "select the intended GPU again");
        return false;
    }

    // Values, GPU and the marker go into the file in one replacement.  Whatever
    // fails before it leaves the copy the other accounts use now, and nobody
    // ever reads new values beside an older GPU.  The writer protects the new
    // file before it takes the old one's place.
    char controls[32] = {}, curve[32] = {}, fan[32] = {}, gpuSectionName[32] = {};
    char gpuSection[1024] = {}, publishSection[64] = {};
    bool ok = machine_profile_section_names(slot, controls, ARRAY_COUNT(controls),
            curve, ARRAY_COUNT(curve), fan, ARRAY_COUNT(fan), gpuSectionName,
            ARRAY_COUNT(gpuSectionName)) &&
        format_configured_gpu_selection_section(gpuSectionName, &configuredGpu,
            gpuSection, ARRAY_COUNT(gpuSection), detail, sizeof(detail)) &&
        SUCCEEDED(StringCchPrintfA(publishSection, ARRAY_COUNT(publishSection),
            "[profile%d_publish]\r\nstate=committed\r\n\r\n", slot));
    if (ok) {
        slotSections.insert(0, "[meta]\r\nformat_version=2\r\n\r\n");
        slotSections += gpuSection;
        slotSections += publishSection;
        ok = replace_machine_profile_slot_sections(machinePath, slot,
            slotSections.c_str(), "meta", detail, sizeof(detail));
    }
    if (!ok) {
        debug_log("machine profile bank: publication of slot %d failed, previous copy kept: %s\n",
            slot, detail[0] ? detail : "unknown");
        set_message(err, errSize, "Failed publishing machine profile: %s",
            detail[0] ? detail : "unknown");
        return false;
    }
    ConfiguredGpuSelection readback = {};
    if (!load_configured_gpu_selection_from_section(machinePath, gpuSectionName,
            &readback, detail, sizeof(detail)) ||
        !configured_gpu_selections_equal(&configuredGpu, &readback) ||
        machine_profile_publish_state(machinePath, slot) != MACHINE_PROFILE_PUBLISH_COMMITTED) {
        // Stored, but not as it was meant: nobody may use it.
        char cleanupErr[256] = {};
        const bool cleaned = replace_machine_profile_slot_sections(machinePath,
            slot, "", nullptr, cleanupErr, sizeof(cleanupErr));
        debug_log("machine profile bank: slot %d reads back differently (%s); cleanup=%d detail=%s\n",
            slot, detail[0] ? detail : "GPU or marker differs", cleaned ? 1 : 0,
            cleanupErr[0] ? cleanupErr : "none");
        set_message(err, errSize, "Failed publishing machine profile: %s",
            detail[0] ? detail : "the stored copy reads back differently");
        return false;
    }

    debug_log("machine profile bank: published slot %d with GPU legacy=%u stable=%d bdf=%d from %s to %s\n",
        slot, configuredGpu.legacyIndex,
        configuredGpu.stableIdentityPresent ? 1 : 0,
        configured_gpu_identity_has_bdf(&configuredGpu.identity) ? 1 : 0,
        gc_log_path(srcPath), gc_log_path(machinePath));
    return true;
}

// Every single value goes into its file through the same one-step replacement.
static bool commit_config_section(const char* path, const char* section, const char* sectionText) {
    const char* replaced[] = { section };
    char err[256] = {};
    if (write_config_sections_atomic(path, sectionText, replaced, 1, err, sizeof(err))) return true;
    debug_log("config write: section %s not stored: %s\n", section, err[0] ? err : "unknown");
    return false;
}
[[maybe_unused]] static const bool g_configSectionCommitInstalled =
    (g_configSectionCommit = commit_config_section) != nullptr;

// Whether the shared copy of a slot holds something else than the own one.  False
// when either cannot be read: a hint is only given when it is certain.
bool machine_profile_copy_differs(const char* srcPath, int slot) {
    char machinePath[MAX_PATH] = {};
    std::string own, bank, ownSections, bankSections;
    return is_machine_profile_slot_saved(slot) &&
        resolve_machine_config_path(machinePath, sizeof(machinePath)) &&
        config_profile_text::read(srcPath, own, nullptr, 0) &&
        config_profile_text::read(machinePath, bank, nullptr, 0) &&
        config_profile_text::slot_sections(own, slot, ownSections, nullptr, 0) &&
        config_profile_text::slot_sections(bank, slot, bankSections, nullptr, 0) &&
        !config_profile_text::same_slot_settings(ownSections, bankSections);
}

// The bank was read and does not have the slot, as opposed to being busy.
bool machine_profile_slot_is_absent(int slot) {
    char machinePath[MAX_PATH] = {};
    std::string bank;
    return resolve_machine_config_path(machinePath, sizeof(machinePath)) &&
        config_profile_text::read(machinePath, bank, nullptr, 0) &&
        config_profile_text::slot_absent(bank, slot);
}

// `clearDefaultToo`: the all-users logon choice goes with the slot it names, in
// the same replacement, so neither is ever left without the other.
static bool remove_machine_profile_slot(int slot, bool clearDefaultToo, char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) {
        set_message(err, errSize, "Invalid machine profile slot %d", slot);
        return false;
    }
    if (!is_elevated()) {
        set_message(err, errSize,
            "Clearing a machine-wide profile slot requires administrator rights");
        return false;
    }
    if (!ensure_machine_config_directory(err, errSize)) return false;
    char machinePath[MAX_PATH] = {};
    if (!resolve_machine_config_path(machinePath, sizeof(machinePath))) {
        set_message(err, errSize, "Cannot resolve machine config path");
        return false;
    }
    ConfigStorageLockGuard transactionLock;
    if (!transactionLock.locked()) {
        set_message(err, errSize, "Failed to acquire the shared-profile publication lock");
        return false;
    }
    std::string text, profiles;
    if (!config_profile_text::read_for_rewrite(machinePath, text, err, errSize)) return false;
    const bool clearDefault = clearDefaultToo &&
        config_profile_text::integer(text, "profiles", "logon_slot", 0) == slot;
    if (clearDefault)
        profiles = config_profile_text::section_with_value(text, "profiles", "logon_slot", "0");
    if (!replace_machine_profile_slot_sections(machinePath, slot, profiles.c_str(),
            clearDefault ? "profiles" : nullptr, err, errSize)) return false;
    if (clearDefault) g_app.machineLogonSlotCache = 0;
    invalidate_tray_profile_cache();
    debug_log("machine profile bank: atomically cleared slot %d settings and GPU binding (default cleared=%d) from %s\n",
        slot, clearDefault ? 1 : 0, gc_log_path(machinePath));
    return true;
}

bool clear_machine_profile_slot(int slot, char* err, size_t errSize) {
    return remove_machine_profile_slot(slot, false, err, errSize);
}

bool share_profile_slot_for_all_users(const char* srcPath, int slot,
    char* err, size_t errSize) {
    if (err && errSize) err[0] = 0;
    if (!srcPath || slot < 1 || slot > CONFIG_NUM_SLOTS) {
        set_message(err, errSize, "Invalid share arguments");
        return false;
    }
    if (!is_elevated()) {
        set_message(err, errSize,
            "Sharing a profile with all users requires administrator rights");
        return false;
    }
    // One lock for both steps: another process holding it between them left the
    // profile published although the caller was told that sharing had failed.
    ConfigStorageLockGuard shareLock;
    if (!shareLock.locked()) {
        set_message(err, errSize, "Failed to acquire the shared-profile publication lock");
        return false;
    }
    if (!copy_profile_slot_to_machine_config(srcPath, slot, err, errSize)) return false;
    char logonError[256] = {};
    if (!set_machine_logon_slot(slot, logonError, sizeof(logonError))) {
        debug_log("share: slot %d published, all-users default not set: %s\n",
            slot, logonError[0] ? logonError : "unknown");
        set_message(err, errSize,
            "Slot %d is now available to all users, but could not be set as their logon profile: %s",
            slot, logonError[0] ? logonError : "unknown error");
        return false;
    }
    debug_log("share: slot %d settings and GPU binding published; all-users default selected\n",
        slot);
    return true;
}

bool unshare_profile_slot_for_all_users(int slot, char* err, size_t errSize) {
    return remove_machine_profile_slot(slot, true, err, errSize);
}
