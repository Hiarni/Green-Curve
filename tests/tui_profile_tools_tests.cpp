// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
// TUI "Import current GPU settings" and profile file dialogs: same model and
// engines as the Windows dialogs. Cases 9770-9799.
#include "linux_tui_internal.h"
#include "linux_debug_log.h"
#include "profile_capture_proposal_fixture.h"
#include "profile_ini_slot.h"
#include <algorithm>
#include <map>
#include <cstring>

namespace tui_profile_tools_fixture {
static void linux_debug_logf(const char*, ...) {}
#include "linux_tui_profile_load.h"
#include "linux_tui_capture_draft.h"
#include "linux_tui_transfer.h"
struct IO {
    std::map<std::string, std::string> files;
    int writes = 0;
    bool read(const std::string& path, std::string& bytes, size_t maximum, bool missing, ProfileCodecError& error) {
        const auto it = files.find(path);
        if (it == files.end()) { bytes.clear(); return missing || profile_codec::fail(&error, 0, "missing fixture file"); }
        bytes = it->second; return bytes.size() <= maximum || profile_codec::fail(&error, 0, "fixture too large");
    }
    bool distinct(const std::string& a, const std::string& b, ProfileCodecError& error) {
        return a != b || profile_codec::fail(&error, 0, "same fixture path");
    }
    bool legacy(const std::string& bytes, int slot, ProfileDocument& d, bool& found, ProfileCodecError& error) {
        return profile_legacy_native_slot_decode(bytes, PROFILE_LEGACY_LINUX_INI, slot, d, found, &error);
    }
    bool write(const std::string& path, const std::string& bytes, ProfileCodecError&) { ++writes; files[path] = bytes; return true; }
    bool writeNew(const std::string& path, const std::string& bytes, bool& exists, ProfileCodecError& error) {
        exists = files.count(path) != 0;
        return !exists && write(path, bytes, error);
    }
    bool commit(const std::string& path, const ProfileBankEdit& edit, ProfileCodecError& error) {
        return profile_bank_commit_edit(edit, [&](std::string& bytes) { bytes = files[path]; return true; },
            [&](const std::string& bytes) { return write(path, bytes, error); }, &error);
    }
};
static HardwareCaptureObservation snapshot() {
    auto o = profile_capture_proposal_fixture::curve();
    o.requestedDomains = PROFILE_CAPTURE_DEFAULT_DOMAINS;
    for (gc_u32 domain : {(gc_u32)PROFILE_DOMAIN_MEMORY, (gc_u32)PROFILE_DOMAIN_POWER, (gc_u32)PROFILE_DOMAIN_XBAR,
             (gc_u32)PROFILE_DOMAIN_SYS_CLK, (gc_u32)PROFILE_DOMAIN_VIDEO_CLK})
        hardware_capture_domain(o, domain, CAPTURE_UNSUPPORTED, -3);
    o.fingerprint = hardware_capture_fingerprint(o);
    o.revision = service_control_review_revision(o.fingerprint, nullptr);
    return o;
}

static int startup_picker_layout() {
    DesiredSettings desired{};
    for (const auto size : {TuiRect{0, 0, 72, 24}, TuiRect{0, 0, 100, 32}, TuiRect{0, 0, 160, 48}}) {
        TuiViewModel vm{};
        vm.desired = &desired;
        vm.tab = TUI_TAB_PROFILES;
        vm.currentSlot = 3;
        vm.serviceOnline = true;
        vm.startupPolicyMode = SERVICE_STARTUP_POLICY_PROFILE;
        vm.startupPolicySlot = 5;
        vm.startupSnapshotState = STARTUP_SNAPSHOT_STATE_DIVERGED;
        TuiLayout layout{};
        build_tui_layout(vm, size.width, size.height, &layout);
        if (!tui_layout_actions_valid(layout) || layout.startupPickerVisible ||
            std::count_if(layout.actions.begin(), layout.actions.end(), [](const ClickAction& action) {
                return action.type == ACTION_STARTUP_POLICY_OPEN;
            }) != 1) return 12670;
        std::string displayed;
        for (const TuiCell& cell : layout.cells) displayed += cell.glyph;
        if (displayed.find("PROFILE 5 STALE") == std::string::npos) return 12671;

        vm.startupPicker.open = true;
        vm.startupPicker.bankReadable = true;
        vm.startupPicker.savedSlots[1] = true;
        vm.startupPicker.savedSlots[4] = true;
        build_tui_layout(vm, size.width, size.height, &layout);
        if (!tui_layout_actions_valid(layout) || !layout.startupPickerVisible ||
            layout.actions.size() != 5 || layout.actions[0].type != ACTION_STARTUP_POLICY_CANCEL)
            return 12672;
        const int modes[] = {SERVICE_STARTUP_POLICY_RESTORE_LAST, SERVICE_STARTUP_POLICY_NONE,
                             SERVICE_STARTUP_POLICY_PROFILE, SERVICE_STARTUP_POLICY_PROFILE};
        const int slots[] = {0, 0, 2, 5};
        for (size_t i = 0; i < 4; ++i) {
            const ClickAction& action = layout.actions[i + 1];
            if (action.type != ACTION_STARTUP_POLICY_SET || action.index != slots[i] ||
                action.value != modes[i]) return 12673;
        }
    }
    return 0;
}

// 15336: every profile that would be imported can be seen, also in the smallest
// terminal with both questions of an older file open.
static int import_shows_every_profile() {
    DesiredSettings desired{};
    for (const int width : {72, 80}) {
        TuiViewModel vm{};
        vm.desired = &desired;
        vm.tab = TUI_TAB_PROFILES;
        auto& v = vm.transfer;
        v.active = v.importing = v.probed = v.legacyFile = v.askMemory = v.askCurve = v.canRun = true;
        v.rows = 5;
        for (int i = 0; i < 5; ++i) v.rowEnabled[i] = v.rowAvailable[i] = true;
        TuiLayout layout{};
        build_tui_layout(vm, width, 24, &layout);
        int records = 0, slots = 0;
        for (const ClickAction& action : layout.actions) {
            records += action.type == ACTION_TRANSFER_RECORD;
            slots += action.type == ACTION_TRANSFER_SLOT;
        }
        if (!tui_layout_actions_valid(layout) || records != 5 || slots != 5) return 15336;
    }
    return 0;
}

static std::string row_text(const TuiLayout& layout, int y) {
    std::string row;
    for (int x = 0; x < layout.width; ++x) row += layout.cells[(size_t)(y - 1) * layout.width + x].glyph;
    return row;
}
static std::string all_text(const TuiLayout& layout) {
    std::string text;
    for (int y = 1; y <= layout.height; ++y) text += row_text(layout, y) + "\n";
    return text;
}

static int small_window_texts() {
    DesiredSettings desired{};
    desired.fanCurve.zeroRpmHysteresisC = 30;
    auto service = std::make_unique<ServiceResponse>();
    for (int i = 0; i < 100; ++i) {
        service->snapshot.curve[i].freq_kHz = i < 45 ? 210000 : 210000 + (i - 44) * 15000;
        service->snapshot.curve[i].volt_uV = 450000 + i * 6250;
    }
    service->snapshot.health.availableMutationDomains = SERVICE_MUTATION_DOMAIN_VF_CURVE;
    TuiViewModel vm{};
    vm.desired = &desired;
    vm.service = service.get();
    vm.serviceOnline = true;
    TuiLayout layout{};
    // 15342: a wide, low window still lists points and has a field to type in.
    vm.tab = TUI_TAB_VF;
    for (const auto size : {TuiRect{0, 0, 100, 24}, TuiRect{0, 0, 120, 25}, TuiRect{0, 0, 139, 27}, TuiRect{0, 0, 160, 24}}) {
        build_tui_layout(vm, size.width, size.height, &layout);
        const bool target = std::any_of(layout.actions.begin(), layout.actions.end(), [](const ClickAction& action) {
            return action.type == ACTION_FIELD_EDIT && action.index == (int)TUI_FIELD_VF_TARGET;
        });
        if (!tui_layout_actions_valid(layout) || layout.vfVisibleRows < 1 || !target) return 15342;
    }
    // 15352: the flat floor takes no offset, so none is drawn there.
    desired.hasGpuOffset = desired.hasLock = true;
    desired.gpuOffsetMHz = 150;
    desired.lockMode = LOCK_MODE_FLATTEN;
    desired.lockCi = 90;
    desired.lockMHz = 900;
    if (tui_point_values(vm, 10).targetMHz != tui_point_values(vm, 10).liveMHz ||
        tui_point_values(vm, 10).rule != TUI_POINT_LIVE || tui_point_values(vm, 60).rule != TUI_POINT_GPU_OFFSET ||
        tui_point_values(vm, 60).targetMHz != tui_point_values(vm, 60).baseMHz + 150) return 15352;
    desired.hasGpuOffset = desired.hasLock = false;
    desired.gpuOffsetMHz = desired.lockCi = 0;
    desired.lockMode = LOCK_MODE_NONE;
    desired.lockMHz = 0;
    // 15343: a hint in a frame never runs into the title.
    build_tui_layout(vm, 80, 24, &layout);
    if (all_text(layout).find("TARGET AND READBACK") == std::string::npos) return 15343;
    // 15344: a two-digit gap is shown whole.
    vm.tab = TUI_TAB_FAN;
    for (const auto size : {TuiRect{0, 0, 80, 24}, TuiRect{0, 0, 160, 48}}) {
        build_tui_layout(vm, size.width, size.height, &layout);
        if (!tui_layout_actions_valid(layout) || all_text(layout).find("[30]") == std::string::npos) return 15344;
    }
    // 15345: the profile box keeps its texts inside the frame.
    vm.tab = TUI_TAB_PROFILES;
    vm.configPath = "/tmp/config.ini";
    for (const int height : {24, 35}) {
        build_tui_layout(vm, 100, height, &layout);
        for (int y = 1; y <= height; ++y) {
            const std::string row = row_text(layout, y);
            if (row.find("└") != std::string::npos && row.find("└") < 8 &&
                (row.find("Config") != std::string::npos || row.find("●") != std::string::npos)) return 15345;
        }
    }
    // 15346: a long note is wrapped, and control characters stay out of the terminal.
    const std::vector<std::string> report{"", "", "", "", "",
        "This older file does not say how some values were saved; answer the question above.\xC2\x9B"};
    vm.transfer.active = vm.transfer.importing = true;
    vm.transfer.report = &report;
    for (const int width : {72, 80}) {
        build_tui_layout(vm, width, 24, &layout);
        const std::string text = all_text(layout);
        if (text.find("above.?") == std::string::npos || text.find("\xC2\x9B") != std::string::npos) return 15346;
    }
    return 0;
}

static int run() {
    auto state = std::make_unique<TuiState>(); auto& s = *state;
    std::strcpy(s.configPath, "bank.ini"); s.currentSlot = 2; s.dirty = true;
    s.desired.hasMemOffset = 1; s.desired.memOffsetMHz = 17;
    const auto draft = s.desired;
    IO io;
    io.files["bank.ini"] = "[meta]\nlinux_mem_migrated=1\n[profile1]\nmem_offset_mhz=5\n";
    int reads = 0;
    const auto read = [&](gc_u32 domains, HardwareCaptureObservation& out, ProfileCodecError&) {
        ++reads; out = snapshot(); return domains == PROFILE_CAPTURE_DEFAULT_DOMAINS;
    };
    // 9770: opening reads the GPU once and offers the first empty slot.
    tui_capture_begin(s, read, io);
    if (!s.capture.active || reads != 1 || !s.capture.hasObservation || s.capture.slot != 2 ||
        s.capture.destination != "Slot 2 (empty)" || s.captureLines.size() != (size_t)PROFILE_CAPTURE_GROUP_COUNT)
        return 9770;
    // 9771: unreadable groups are shown but cannot be included; advanced clocks
    // are hidden when the GPU has none; the flat curve is preselected.
    const unsigned curve = 1u << PROFILE_CAPTURE_GROUP_CURVE, core = 1u << PROFILE_CAPTURE_GROUP_CORE,
        memory = 1u << PROFILE_CAPTURE_GROUP_MEMORY;
    if (s.capture.included != (curve | core) || (s.capture.shown & (1u << PROFILE_CAPTURE_GROUP_ADVANCED)) ||
        s.captureLines[PROFILE_CAPTURE_GROUP_MEMORY] != "Not readable on this GPU" ||
        s.capture.representation != s.captureProposals->suggested ||
        s.capture.choice != profile_capture_choice_label(*s.captureProposals, s.capture.representation))
    {
        fprintf(stderr, "9771: included=%x shown=%x memory=%s representation=%d choice=%s\n", s.capture.included,
            s.capture.shown, s.captureLines[2].c_str(), (int)s.capture.representation, s.capture.choice.c_str());
        return 9771;
    }
    if (tui_capture_toggle_group(s, PROFILE_CAPTURE_GROUP_MEMORY) || s.capture.included & memory) return 9772;
    // 9773: cycling the curve choice offers the flat curve and skips the
    // unavailable pin choice.
    while (s.capture.representation != PROFILE_CAPTURE_FLATTEN)
        if (!tui_capture_cycle_representation(s) || s.capture.representation == PROFILE_CAPTURE_PIN) return 9773;
    if (s.capture.choice.find("Flat curve at 1000 MHz") != 0) return 9773;
    if (!tui_capture_cycle_representation(s) || s.capture.representation != PROFILE_CAPTURE_EXACT ||
        s.capture.choice != "Copy every curve point exactly")
        return 9773;
    // 9774: saving writes an ordinary record to the chosen slot and leaves the
    // editor draft untouched.
    if (!tui_capture_cycle_slot(s, io) || s.capture.slot != 3) return 9774;
    int savedSlot = 0; DesiredSettings saved{};
    const auto save = [&](int slot, const DesiredSettings& record, char*, size_t) { savedSlot = slot; saved = record; return true; };
    if (!tui_capture_toggle_group(s, PROFILE_CAPTURE_GROUP_CORE) || !tui_capture_accept(s, save) || savedSlot != 3 ||
        !saved.curvePointCaptured[22] || saved.hasGpuOffset || saved.applicationScope == DESIRED_SCOPE_LEGACY ||
        s.capture.active || memcmp(&s.desired, &draft, sizeof(draft)) || !s.dirty)
        return 9775;
    // 9776: nothing included refuses with a reason and keeps the dialog.
    tui_capture_begin(s, read, io);
    s.capture.included = 0;
    if (tui_capture_accept(s, save) || !s.capture.active || !std::strstr(s.status, "Cannot save")) return 9776;
    tui_capture_cancel(s);
    if (s.capture.active || s.captureObservation) return 9777;
    // 9778: a failed read explains itself and offers to read again.
    const auto failing = [&](gc_u32, HardwareCaptureObservation&, ProfileCodecError& error) {
        return profile_codec::fail(&error, 0, "daemon offline");
    };
    tui_capture_begin(s, failing, io);
    if (!s.capture.active || !s.capture.failed || s.capture.hasObservation || s.captureLines.empty() ||
        s.captureLines[0].find("daemon offline") == std::string::npos)
        return 9778;
    tui_capture_cancel(s);

    // 9780: export lists saved slots and writes only the ticked ones.
    const auto act = [&](ActionType type, int index = 0) {
        (void)tui_transfer_action(s, ClickAction{0, 0, 0, 0, type, index, 0, 0}, io, [](TuiState&) {});
    };
    act(ACTION_TRANSFER_BEGIN);
    s.transferPresented = true;
    s.transferPath = "out.gcprofile";
    act(ACTION_TRANSFER_RECORD, -1);
    if (!s.transfer.active || s.transfer.importing || s.transfer.rows != 5 || !s.transfer.rowAvailable[0] ||
        s.transfer.rowAvailable[1] || !s.transfer.canRun || s.transferLines[0].find("Memory +5 MHz") != 0)
        return 9780;
    act(ACTION_TRANSFER_COMMIT);
    auto bank = std::make_unique<ProfileBank>();
    if (s.transfer.active || !profile_bank_decode(io.files["out.gcprofile"], *bank) || bank->count != 1 ||
        bank->documents[0].memoryOffsetHz != 5000000LL)
        return 9781;
    // 9782: an existing file is replaced only after a second EXPORT.
    io.files["bank.ini"] += "[profile4]\nmem_offset_mhz=9\n";
    act(ACTION_TRANSFER_BEGIN); s.transferPresented = true; s.transferPath = "out.gcprofile";
    act(ACTION_TRANSFER_RECORD, -1);
    const int writes = io.writes;
    io.files["out.gcprofile"].assign(PROFILE_FILE_MAX_BYTES + 1, 'x');
    act(ACTION_TRANSFER_COMMIT);
    if (io.files["out.gcprofile"].size() != PROFILE_FILE_MAX_BYTES + 1) return 12710;
    if (!s.transfer.active || !s.transfer.confirmOverwrite || io.writes != writes) return 9782;
    act(ACTION_TRANSFER_COMMIT);
    if (s.transfer.active || !profile_bank_decode(io.files["out.gcprofile"], *bank) || bank->count != 2) return 9783;
    // 9784: import reads the file, maps records to empty slots first, and
    // writes exactly those slots.
    act(ACTION_TRANSFER_BEGIN); s.transferPresented = true;
    act(ACTION_TRANSFER_MODE);
    s.transferPath = "out.gcprofile";
    act(ACTION_TRANSFER_PREVIEW);
    if (!s.transfer.importing || !s.transfer.probed || s.transfer.rows != 2 || s.transfer.rowSlot[0] != 2 ||
        s.transfer.rowSlot[1] != 3 || !s.transfer.canRun)
        return 9784;
    act(ACTION_TRANSFER_SLOT, 1);
    if (s.transfer.rowSlot[1] != 4 || s.transferLines.back().find("slot 4") == std::string::npos) return 9785;
    act(ACTION_TRANSFER_SLOT, 1); act(ACTION_TRANSFER_SLOT, 1); act(ACTION_TRANSFER_SLOT, 1);
    if (s.transfer.rowSlot[1] != 2 || s.transfer.canRun || s.transferLines.back().find("same slot") == std::string::npos) return 9786;
    act(ACTION_TRANSFER_SLOT, 1);
    bank->documents[1].memoryOffsetHz = 275000000LL;
    if (!profile_bank_encode(*bank, io.files["out.gcprofile"])) return 12711;
    act(ACTION_TRANSFER_COMMIT);
    std::string text; ProfileCodecError error; bool found = false; ProfileDocument document{};
    if (s.transfer.active || !profile_config::decode(io.files["bank.ini"], text, &error) ||
        !profile_document_slot_decode(text, 3, document, found, error) || !found || document.memoryOffsetHz != 9000000LL ||
        memcmp(&s.desired, &draft, sizeof(draft)))
        return 9787;
    // The replaced slots are handed on, so what applies at startup follows them.
    if (s.importedSlots != std::vector<int>({2, 3})) return 15185;
    // 9788: an unmarked old Linux file asks how memory was saved.
    io.files["old.ini"] = "[profile1]\nmem_offset_mhz=700\n";
    act(ACTION_TRANSFER_BEGIN); s.transferPresented = true; act(ACTION_TRANSFER_MODE);
    s.transferPath = "old.ini"; act(ACTION_TRANSFER_PREVIEW);
    if (!s.transfer.legacyFile || s.transfer.format != PROFILE_LEGACY_LINUX_INI || s.transfer.probed || !s.transfer.askMemory) return 9788;
    act(ACTION_TRANSFER_FORMAT);  // the user knows better
    if (s.transfer.format != PROFILE_LEGACY_WINDOWS_INI || !s.transfer.probed) return 9788;
    act(ACTION_TRANSFER_FORMAT);
    if (s.transfer.format != PROFILE_LEGACY_LINUX_INI || s.transfer.probed || !s.transfer.askMemory || s.transfer.canRun) return 9789;
    act(ACTION_TRANSFER_MEMORY);
    if (!s.transfer.probed || !s.transferProbe || s.transferProbe->documents[0].memoryOffsetHz != 700000000LL) return 9790;
    tui_transfer_cancel(s);
    if (s.transfer.active || s.transferProbe) return 9791;

    // 9792: importing a 5-profile file when only slot 5 is empty keeps slots
    // 1..5 in order (never swaps profile 1 into empty slot 5), and 9793: warns
    // in the note before import when an indexed profile has an out-of-range
    // graphics offset.
    io.files["bank.ini"] = "[meta]\nlinux_mem_migrated=1\n"
        "[profile1]\nmem_offset_mhz=10\n[profile2]\nmem_offset_mhz=20\n"
        "[profile3]\nmem_offset_mhz=30\n[profile4]\nmem_offset_mhz=40\n";
    auto bank5 = std::make_unique<ProfileBank>();
    bank5->count = 5;
    for (int i = 0; i < 5; ++i) {
        auto& d = bank5->documents[i];
        d = profile_document_make_empty();
        d.documentId = (gc_u32)(i + 1);
        d.applicationScope = PROFILE_SCOPE_REPLACE_PROFILE;
        d.domains = PROFILE_DOMAIN_MEMORY;
        d.hasMemoryOffset = true;
        d.memoryOffsetHz = (long long)(i + 1) * 100000000LL;
    }
    bank5->documents[0].domains |= PROFILE_DOMAIN_GRAPHICS_OFFSET;
    bank5->documents[0].graphicsOffset.present = true;
    bank5->documents[0].graphicsOffset.offsetHz = -1927000000LL;
    if (!profile_bank_encode(*bank5, io.files["five.gcprofile"])) return 9792;
    act(ACTION_TRANSFER_BEGIN); s.transferPresented = true; act(ACTION_TRANSFER_MODE);
    s.transferPath = "five.gcprofile"; act(ACTION_TRANSFER_PREVIEW);
    if (!s.transfer.probed || s.transfer.rows != 5) return 9792;
    for (int i = 0; i < 5; ++i) if (s.transfer.rowSlot[i] != i + 1) return 9792;
    if (s.transferLines.empty() ||
        s.transferLines.back().find("Profile 1: graphics offset (-1927 MHz) is out of range") == std::string::npos)
        return 9793;
    tui_transfer_cancel(s);
    return 0;
}
}  // namespace tui_profile_tools_fixture
int run_tui_profile_tools_tests() {
    if (int result = tui_profile_tools_fixture::startup_picker_layout()) return result;
    if (int result = tui_profile_tools_fixture::import_shows_every_profile()) return result;
    if (int result = tui_profile_tools_fixture::small_window_texts()) return result;
    return tui_profile_tools_fixture::run();
}
