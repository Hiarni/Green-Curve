"""Source gates for F-PERSIST-SCHEMA -- the on-disk DesiredSettings layouts.

Split out of build.py so the build script stays under its size ratchet; build.py
owns the CLI and passes its check helpers in through `ctx`. Nothing here imports
build.py, so the dependency runs one way only.

What these rules protect is a class of bug that is silent by construction.
Three files embed DesiredSettings as raw bytes -- the Linux daemon state record,
the Linux daemon startup-policy record and the Windows controlled-restart
snapshot -- and each carries a version number that nobody bumped while the
struct grew underneath it. The loaders then admitted a file only when its size
equalled the CURRENT struct, so:

  * every record an older build wrote was classified corrupt and deleted, and
  * every backward-compatibility branch ever written to migrate an older
    generation was declared over a struct that had since changed, making it
    unreachable code that could never once have fired.

0.26.0 is where that became visible: adding curvePointFromGpuOffset[] took
DesiredSettings from 836 to 964 bytes, which on a 0.25.2 Linux upgrade discards
the restore-last intent and downgrades the startup policy to "apply nothing" --
fail-safe, but the administrator is never told, and the Arch package restarts a
running daemon during post_upgrade, so it happens immediately.

The fix is a rule, not a patch: SIZE selects the LAYOUT, VERSION selects the
SEMANTICS within it. These gates keep the pieces of that rule from being quietly
removed -- the frozen layouts, their exact byte sizes, the widening migrations,
and the static_asserts that turn the next field addition into a build break
instead of an upgrade regression.

`ctx` is any object exposing SOURCE_DIR.
"""
import os
import re


def _p(ctx, name):
    return os.path.join(ctx.SOURCE_DIR, name)


def check_all(ctx, require_text, forbid_text):
    schema_h = _p(ctx, "desired_settings_schema.h")
    daemon_state_h = _p(ctx, "linux_daemon_state.h")
    daemon_state_cpp = _p(ctx, "linux_daemon_state.cpp")
    protocol_h = _p(ctx, "service_protocol.h")

    # The GUI's [gpu] refresh settles an adapter list only on a final outcome;
    # a failed rewrite is retried on the next snapshot instead of being
    # forgotten until the adapters change again.
    require_text(_p(ctx, "gpu_selection_config.cpp"),
                 "retried on the next snapshot\\n\",\n"
                 "            resolved, err[0] ? err : \"unknown error\", detail);\n"
                 "        return;\n"
                 "    }\n"
                 "    settle();",
                 "a failed [gpu] record refresh leaves the adapter list unsettled")
    forbid_text(_p(ctx, "gpu_selection_config.cpp"),
                "memcpy(checkedAdapters, g_app.adapters",
                "the [gpu] refresh does not mark adapters checked before the outcome")

    # The fan ownership marker is admitted by size and embeds GpuAdapterInfo.
    require_text(_p(ctx, "ownership_handback_policy.h"),
                 "static_assert(sizeof(LinuxFanOwnershipMarker) == 336,",
                 "the fan ownership marker layout is frozen like the state records")

    # The frozen layout and its exact size. 836 is not a measurement, it is the
    # contract with every 0.25.2 file still on disk.
    require_text(schema_h, "struct DesiredSettingsSchema1",
                 "the outgoing DesiredSettings layout is frozen, not re-derived")
    require_text(schema_h, "sizeof(DesiredSettingsSchema1) == 836",
                 "the frozen 0.25.2 DesiredSettings layout stays 836 bytes")
    require_text(schema_h, "desired_settings_widen_from_schema1",
                 "a frozen record widens into the live struct field by field")
    require_text(schema_h, "desired_settings_narrow_to_schema1",
                 "the harness can build byte-exact schema-1 fixtures")

    # The live struct's assert must keep naming the persistence bumps. Without
    # that sentence the next person bumps only the protocol version, which is
    # exactly what happened here.
    require_text(protocol_h, "LINUX_DAEMON_RECORD_VERSION, LINUX_DAEMON_STARTUP_VERSION and",
                 "the DesiredSettings size assert names the persisted records")

    # Every record that embeds DesiredSettings pins its own size, so a change to
    # DesiredSettings *or* GpuAdapterInfo breaks the build at the record.
    require_text(daemon_state_h, "sizeof(LinuxDaemonStateRecord) == 4816",
                 "the live daemon state record pins its on-disk size")
    require_text(_p(ctx, "hardware_capture_types.h"), "HARDWARE_CAPTURE_SCHEMA_CURRENT = 5",
                 "the voltage lock, floorless clock limit (4) and memory evidence (5) require a new capture schema")
    require_text(_p(ctx, "hardware_capture_types.h"), "sizeof(HardwareCaptureObservation) == 4960",
                 "the complete passive control observation pins its wire size")
    require_text(_p(ctx, "service_protocol.h"), "sizeof(ServiceResponse) == 19752",
                 "the response layout includes both named clock observations")
    require_text(_p(ctx, "linux_daemon_graphics_recovery_schema.h"),
                 "sizeof(LinuxDaemonStateRecordSchema7) == 4808",
                 "the pre-recovery active record remains byte-frozen")
    require_text(daemon_state_cpp, "linux_daemon_state_record_widen_schema7(&record, &legacy)",
                 "the real active-record loader widens its pre-recovery layout")
    require_text(daemon_state_h, "sizeof(LinuxDaemonStartupRecord) == 4864",
                 "the live startup-policy record pins its on-disk size")
    for kind, size in (("State", 2472), ("Startup", 2528)):
        require_text(_p(ctx, "linux_daemon_authoring_schema.h"),
                     f"sizeof(LinuxDaemon{kind}RecordSchema6) == {size}",
                     "the exact-scalar predecessor remains byte-frozen")
        require_text(daemon_state_cpp,
                     f"sizeof(LinuxDaemon{kind}RecordSchema6)",
                     "the real file loader dispatches the exact-scalar predecessor")
    require_text(daemon_state_h, "sizeof(LinuxDaemonStateRecordSchema1) == 1048",
                 "the frozen schema-1 state record stays 1048 bytes")
    require_text(daemon_state_h, "sizeof(LinuxDaemonStateRecordSchema1V1) == 1036",
                 "the frozen pre-operation-id state record stays 1036 bytes")
    require_text(daemon_state_h, "sizeof(LinuxDaemonStartupRecordSchema1) == 1108",
                 "the frozen schema-1 startup record stays 1108 bytes")
    require_text(daemon_state_h,
                 "daemon state record layouts must be distinguishable by size",
                 "size-based dispatch is only sound while the sizes differ")

    # A legacy struct declared over the LIVE DesiredSettings is the original
    # defect: it compiles, it looks like a migration, and it can never match a
    # real file. The frozen layouts must embed the frozen struct.
    forbid_text(daemon_state_h, "struct LinuxDaemonStateRecordV1",
                "the dead v1 record declared over the live struct is gone")
    require_text(daemon_state_h, "DesiredSettingsSchema1 desired;",
                 "frozen records embed the frozen DesiredSettings layout")

    location_h = _p(ctx, "linux_daemon_location_schema.h")
    uuid_schema_h = _p(ctx, "linux_daemon_uuid_schema.h")
    captured_schema_h = _p(ctx, "linux_daemon_captured_offset_schema.h")
    precise_schema_h = _p(ctx, "linux_daemon_precise_scalar_schema.h")
    for kind, size in (("State", 2440), ("Startup", 2496)):
        require_text(precise_schema_h, f"sizeof(LinuxDaemon{kind}RecordSchema5) == {size}",
                     "captured-offset layouts remain frozen before precise scalar intent")
        require_text(daemon_state_cpp, f"sizeof(LinuxDaemon{kind}RecordSchema5)",
                     "the loader admits the previous captured-offset record size")
    require_text(schema_h, "sizeof(DesiredSettingsSchema3) == 2120",
                 "the captured-offset desired layout remains frozen")
    for kind, size in (("State", 1280), ("Startup", 1336)):
        require_text(captured_schema_h, f"sizeof(LinuxDaemon{kind}RecordSchema4) == {size}",
                     "UUID-bearing layouts remain frozen before captured offsets")
        require_text(daemon_state_cpp, f"sizeof(LinuxDaemon{kind}RecordSchema4)",
                     "the loader admits the previous UUID-bearing record size")
    require_text(_p(ctx, "main_service_restart_load.cpp"),
                 "service_restart_snapshot_read_payload(version, size,",
                 "controlled restart widens the previous offset-provenance layout")
    for kind, size in (("State", 1184), ("Startup", 1240)):
        require_text(uuid_schema_h, f"sizeof(LinuxDaemon{kind}RecordSchema3) == {size}",
                     "the location-role layout remains frozen before UUID support")
        require_text(daemon_state_cpp, f"sizeof(LinuxDaemon{kind}RecordSchema3)",
                     "the loader still admits the pre-UUID record by its actual size")
    require_text(daemon_state_h, "LINUX_DAEMON_RECORD_PRE_UUID_VERSION = 6",
                 "the last trusted pre-UUID state generation remains readable")
    require_text(daemon_state_h, "LINUX_DAEMON_STARTUP_PRE_UUID_VERSION = 5",
                 "the last trusted pre-UUID startup generation remains readable")
    for kind, size in (("State", 1176), ("Startup", 1236)):
        require_text(location_h, f"sizeof(LinuxDaemon{kind}RecordSchema2) == {size}",
                     "pre-location-role records keep their exact size")
        require_text(daemon_state_cpp, f"sizeof(LinuxDaemon{kind}RecordSchema2)",
                     "the loader dispatches the pre-location-role layout")
    # A pre-role record never said whether its location told identical cards
    # apart. Widening it as REQUIRED made an upgrade stricter than the record
    # was ever read, and a lone GPU whose PCI bus moved stopped booting its
    # profile. Every widening path names the one legacy role.
    require_text(daemon_state_h,
                 "LINUX_DAEMON_LEGACY_LOCATION_ROLE = GPU_LOCATION_ROLE_UNRECORDED",
                 "pre-role records widen with the role-less (unrecorded) rule")
    forbid_text(location_h, "GPU_LOCATION_ROLE_REQUIRED",
                "pre-role records must not widen with an exact-location requirement")
    require_text(location_h, "in->operationState, LINUX_DAEMON_LEGACY_LOCATION_ROLE);",
                 "the schema-2 state record widens with the legacy role")
    require_text(location_h, "&in->targetGpu, &desired, LINUX_DAEMON_LEGACY_LOCATION_ROLE);",
                 "the schema-2 startup record widens with the legacy role")
    require_text(daemon_state_h, "in->operationState, LINUX_DAEMON_LEGACY_LOCATION_ROLE);",
                 "the schema-1 state record widens with the legacy role")
    require_text(daemon_state_h, "SERVICE_OPERATION_NONE, LINUX_DAEMON_LEGACY_LOCATION_ROLE);",
                 "the pre-operation-id state record widens with the legacy role")
    require_text(daemon_state_h, "&in->targetGpu, &widened, LINUX_DAEMON_LEGACY_LOCATION_ROLE);",
                 "the schema-1 startup record widens with the legacy role")
    forbid_text(daemon_state_cpp, "location role=required",
                "migration diagnostics log the role the record really widened with")
    # The first role generation (state v5, startup v4) shares the current
    # layout; its `required` may have been invented by the widening above, so
    # both loaders re-read it before the record is validated as current.
    require_text(daemon_state_h, "LINUX_DAEMON_RECORD_PRE_TRUSTED_ROLE_VERSION = 5",
                 "the state generation whose required role is re-read stays named")
    require_text(daemon_state_h, "LINUX_DAEMON_STARTUP_PRE_TRUSTED_ROLE_VERSION = 4",
                 "the startup generation whose required role is re-read stays named")
    require_text(daemon_state_cpp, "linux_daemon_state_record_widen_schema3(&record, &legacy)",
                 "the state loader re-reads a first-generation role")
    require_text(daemon_state_cpp, "linux_daemon_startup_widen_schema3(&loaded, &legacy)",
                 "the startup loader re-reads a first-generation role")

    # The loaders dispatch on size and migrate by version.
    require_text(daemon_state_cpp, "sizeof(LinuxDaemonStateRecordSchema1)",
                 "the state loader admits the 0.25.2 record size")
    require_text(daemon_state_cpp, "sizeof(LinuxDaemonStartupRecordSchema1)",
                 "the startup loader admits the 0.25.2 record size")
    require_text(daemon_state_cpp, "matches no known record",
                 "a rejected record says what its size was and what was expected")
    require_text(daemon_state_h, "linux_daemon_state_record_widen_schema1",
                 "a schema-1 state record is widened rather than deleted")
    require_text(daemon_state_h, "linux_daemon_startup_widen_schema1",
                 "a schema-1 startup policy is widened rather than declared corrupt")
    # The value migration rides on the version, never on the size.
    require_text(daemon_state_h,
                 "in->version <= LINUX_DAEMON_RECORD_PRE_DISPLAY_MEM_UNITS_VERSION",
                 "pre-parity memory offsets are halved by version, once")


def check_profile_curve_format(ctx, require_text, forbid_text):
    """F-CURVE-PROVENANCE: a saved point keeps what its number IS.

    `base_plus_gpu_offset` was a whole-section statement, so saving a profile
    that mixed one hand-typed point with projected neighbours flattened the
    difference -- and the loader then marked every restored point offset-derived,
    quietly handing a number the user typed back to a stock base that moves with
    load. Both platforms now write absolute MHz plus a per-point origin flag.
    """
    semantics_h = _p(ctx, "profile_curve_semantics.h")
    windows_format_cpp = _p(ctx, "config_profile_curve_format.cpp")
    origin_io_h = _p(ctx, "profile_curve_origin_io.h")
    linux_codec_h = _p(ctx, "linux_profile_curve_codec.h")
    config_profiles_cpp = _p(ctx, "config_profiles.cpp")
    linux_profiles_cpp = _p(ctx, "linux_port_profiles.cpp")
    capture_cpp = _p(ctx, "main_runtime_capture.cpp")
    shell_cpp = _p(ctx, "main_shell.cpp")

    require_text(semantics_h, "PROFILE_CURVE_SEMANTICS_ABSOLUTE_WITH_ORIGIN",
                 "the saved-curve format is named in one shared place")
    require_text(semantics_h, "PROFILE_CURVE_POINT_ORIGIN_SUFFIX",
                 "per-point provenance has one key spelling for both platforms")

    # Nothing may write the lossy whole-section format again. Reading it stays,
    # because profiles written by older builds are still on disk.
    for path in (config_profiles_cpp, linux_codec_h, capture_cpp):
        forbid_text(path, 'curve_semantics=base_plus_gpu_offset',
                    "no save path writes the flattening whole-section format")
    require_text(origin_io_h, "restore_curve_point_origins_from_section",
                 "the Windows loader restores per-point provenance")
    require_text(semantics_h, "profile_curve_decode_from_marker",
                 "one shared function decides what a curve_semantics marker means")
    require_text(semantics_h, "return PROFILE_CURVE_DECODE_ABSOLUTE;",
                 "an unknown marker reads as absolute, never as base+offset")
    require_text(linux_codec_h, "linux_profile_read_curve_point_origins",
                 "the Linux loader restores per-point provenance")

    # Provenance is restored BEFORE the legacy reconstruction, and the legacy
    # path only runs when the section is not in the new format -- otherwise a
    # new file would be re-flattened by the old code path.
    require_text(config_profiles_cpp,
                 "!restore_curve_point_origins_from_section(path, curveSection, desired) &&",
                 "the slot loader prefers per-point provenance over the legacy path")
    require_text(shell_cpp,
                 '!restore_curve_point_origins_from_section(path, "curve", desired) &&',
                 "the global [curve] loader prefers per-point provenance too")
    require_text(linux_profiles_cpp,
                 "curveDecode == PROFILE_CURVE_DECODE_BASE_PLUS_GPU_OFFSET",
                 "the Linux legacy reconstruction runs only for the legacy marker")
    require_text(linux_profiles_cpp,
                 "curveDecode == PROFILE_CURVE_DECODE_UNMARKED",
                 "the Linux pre-marker rule is keyed to the shared decode answer")

    # All three Windows writers go through the one record builder.
    require_text(windows_format_cpp, "profile_curve_point_record_for_save",
                 "one place decides what a saved curve point contains")
    for path in (config_profiles_cpp, capture_cpp):
        require_text(path, "profile_curve_point_record_for_save(desired, i,",
                     "every Windows curve writer uses the shared record builder")

    # Profile store: the profile API reports an unreadable file as empty, so a
    # writer checks the file itself and leaves every other section in place.
    require_text(config_profiles_cpp, "config_profile_text::read(path, existing",
                 "a config that cannot be read is never rewritten as an empty one")
    forbid_text(config_profiles_cpp, 'get_config_int(path, "profiles"',
                "profile bookkeeping comes from the checked read")
    machine_cpp = _p(ctx, "config_profiles_machine.cpp")
    forbid_text(machine_cpp, "save_profile_to_config(",
                "sharing publishes the stored record, never this process's editor values")
    require_text(machine_cpp, "slotSections += publishSection;",
                 "values, GPU and marker of a shared profile are stored in one replacement")
    forbid_text(machine_cpp, "state=publishing", "sharing again never removes the working copy first")
    require_text(machine_cpp, "(g_configSectionCommit = commit_config_section) != nullptr;",
                 "a single value never changes the configuration in place")
    sessions_cpp = _p(ctx, "main_service_sessions.cpp")
    forbid_text(sessions_cpp, "get_config_int(context->", "a held file is not an unset logon profile")
    require_text(sessions_cpp, "== SERVICE_LOGON_PROFILE_TRANSIENT) service_logon_read_retry_arm();",
                 "a logon whose file was held is tried again without waiting for a change")
    require_text(_p(ctx, "main_service_logon_coordinator.cpp"),
                 "if (shouldAttemptLifecycle && !readRetryDue && wait != WAIT_TIMEOUT)\n"
                 "            logon_read_retry_restart(&g_logonReadRetry);",
                 "only an event that leads to an attempt replaces the armed retry")
    require_text(sessions_cpp, "return SERVICE_LOGON_PROFILE_NONE;\n            }",
                 "a logon profile that no longer exists ends the pending logon")
    require_text(_p(ctx, "main_cli_options.cpp"), "gc_GetFullPathNameUtf8(given, MAX_PATH, opts->configPath",
                 "--config names one file for the profile API and the file writer")
    utils_cpp = _p(ctx, "config_utils.cpp")
    require_text(utils_cpp, "const bool readable = config_profile_text::read_for_rewrite(path, text, err, errSize);",
                 "a logon choice is never stored over a section that could not be read")
    require_text(utils_cpp, "presence = CONFIG_SECTION_PRESENCE_LOCK_FAILED;",
                 "an unreadable file is not a missing section")
    require_text(_p(ctx, "main_data_paths.cpp"), "readOk = config_profile_text::read(path, text, nullptr, 0);",
                 "a log that was turned off stays off while its setting cannot be read")
    startup_cpp = _p(ctx, "main_startup_profiles.cpp")
    require_text(startup_cpp, "if (slotRead == APP_LAUNCH_SLOT_UNREADABLE) {",
                 "a file held open never turns the app-start profile off")
    require_text(startup_cpp, "if (attempt) return result;",
                 "an app-start slot counts as bad only after two readable looks")
    require_text(config_profiles_cpp, "desired->powerLimitPct != clamp_power_limit_pct(desired->powerLimitPct)",
                 "a profile that could not be loaded again is refused before the old one is replaced")
    for live_reader in ("entry.cpp", "main_gpu_state.cpp", "config_profiles_ui.cpp"):
        require_text(_p(ctx, live_reader), "== clamp_power_limit_pct(",
                     "a live power limit outside the storable range is left out")
    require_text(_p(ctx, "gpu_selection_config.cpp"), "configured_gpu_location_role_refresh_due(configured.locationRole,",
                 "an identical card added later makes the stored location binding")
    require_text(_p(ctx, "gpu_selection_config.cpp"), "if (configured_gpu_identity_missing_for(&configured, g_app.adapters, g_app.adapterCount)) {",
                 "a record that holds only a number gets the identity of the one card")
    require_text(_p(ctx, "linux_gpu_target_config.cpp"), "configured_gpu_location_role_refresh_due(gpu->role, liveRole)",
                 "Linux raises the location role by the same rule")
    require_text(_p(ctx, "main_cli_options.cpp"), "return !opts->recognized || opts->logonStart || opts->trayStart;",
                 "nothing is carried out next to a switch that was not understood")
    # Every switch this program passes to a copy of itself is one it understands.
    parser = open(_p(ctx, "main_cli_options.cpp"), encoding="utf-8").read()
    entry = open(_p(ctx, "entry.cpp"), encoding="utf-8").read()
    helper = open(_p(ctx, "main_service_admin_client.cpp"), encoding="utf-8").read()
    for switch in sorted(set(re.findall(r'L"(--[a-z-]+)"', helper))):
        if f'L"{switch}"' not in parser and f'L"{switch}"' not in entry:
            raise SystemExit(f"persistence gate: the helper switch {switch} is unknown to the command line parser")
    for logger, resolved in (("json_snapshot_path", "return g_jsonPath;"),
                             ("effective_error_log_path", "return g_errorLogPath;")):
        require_text(_p(ctx, "main_diagnostics.cpp"), resolved, f"{logger}() returns the resolved path")
    for bare in ("return APP_", 'return "g'):
        forbid_text(_p(ctx, "main_diagnostics.cpp"), bare, "no log path names a file in the current folder")
    require_text(_p(ctx, "main_diagnostics.cpp"), "return g_debugLogPath;",
                 "no debug log rather than one in the current folder")
    require_text(_p(ctx, "ui_curve_prepare.cpp"), "gui_curve_window_verify(input, &moved);",
                 "an edge offer is planned again before it is made")
    require_text(startup_cpp, "!read_app_launch_assignment(&configuredSlot,",
                 "a file held open is not an unset app-start profile")
    ctx.require_order_in_operation(
        _p(ctx, "main_secure_write.cpp"), "static void config_file_drop_utf8_mark(const char* path)",
        "enter_config_storage_lock(&lock)", "write_config_sections_atomic(path,",
        "the UTF-8 mark is removed under the config lock")
    require_text(_p(ctx, "ui_lock_window_tooltip.cpp"), "gui_curve_separate_scalar_khz() != 0",
                 "the lock tooltip and the Apply check agree on a separate GPU offset")
    ctx.require_order_in_operation(
        _p(ctx, "linux_auto_restore_runtime.h"), "static bool auto_restore_prepare_backend(",
        "linux_backend_select_target(&ctl.gpu, target,", "linux_gpu_generation_rebind(&ctl.gpuGenerations, previous,",
        "an automatic restore that changes the card also changes its generation")
    scheduler_cpp = _p(ctx, "main_startup_task_scheduler.cpp")
    task_cpp = _p(ctx, "main_startup_task_runtime.cpp")
    require_text(scheduler_cpp, "hr = task ? task->get_Xml(&text) : E_UNEXPECTED;",
                 "the registered definition is read as UTF-16, never through a console code page")
    for shard in (scheduler_cpp, task_cpp, _p(ctx, "main_startup_task_definition.cpp")):
        forbid_text(shard, "schtasks", "the logon task is handled through the scheduler API alone")
        forbid_text(shard, "CreateFileW", "no task definition lies in a folder others can write")
    ctx.require_order_in_operation(
        task_cpp, "static void synchronize_startup_task_preserving_indeterminate(",
        "StartupTaskLock lock;", "startup_task_config_state(configPath)",
        "the background check reads the logon choice inside the task lock")
    ctx.require_order_in_operation(
        task_cpp, "static bool update_startup_task_after_choice(",
        "StartupTaskLock lock;", "startup_task_config_state(path, &settingsRead)",
        "a choice in the window reads the settings inside the task lock")
    forbid_text(_p(ctx, "ui_main_window.cpp"), "set_startup_task_enabled(",
                "the window leaves the task alone when the settings cannot be read")
    for shard in ("ui_lock_checkbox.cpp", "ui_main_context_menus.cpp"):
        require_text(_p(ctx, shard), "unlock_by_user();", "removing a lock keeps the points the user typed")
        forbid_text(_p(ctx, shard), "unlock_all();", "removing a lock keeps the points the user typed")
    require_text(_p(ctx, "main_shell.cpp"), "gui_editor_exclude_low_count(g_app.guiDraft.gpuOffsetExcludeLowText,",
                 "Apply and Save read the excluded points from the field, not from an earlier number")
    require_text(_p(ctx, "ui_message_box.cpp"), "message_box_enter_index(state->buttons, focused)",
                 "Enter presses the focused button of a message")
    ctx.require_order_in_operation(
        _p(ctx, "ui_message_box.cpp"), "static LRESULT CALLBACK GcMessageBoxProc(",
        "state->focusedBeforeSwitch = gc_message_box_focused_button(state) + 1",
        "SetFocus(state->button[state->focusedBeforeSwitch - 1])",
        "a message keeps its focused button while another window is used")
    require_text(_p(ctx, "ui_message_box.cpp"), "adjusted_window_size_for_client(state.plan.clientWidth",
                 "a message box frame grows with its monitor")
    require_text(_p(ctx, "single_instance_ready.h"), "g_taskbarCreatedMessage, MSGFLT_ALLOW",
                 "an elevated window hears about a new taskbar")
    require_text(_p(ctx, "ui_main_layout.cpp"), "apply_ui_font(g_app.hLockTooltip)",
                 "the lock tooltip follows a change of scaling")
    for shard in ("ui_main_layout.cpp", "gui_process_cleanup.cpp"):
        forbid_text(_p(ctx, shard), "DeleteObject(s_hUiFont", "no open window keeps a deleted font")
    require_text(_p(ctx, "main_runtime_ui.cpp"), "s_uiFontsByDpi.push_back(", "no open window keeps a deleted font")
    require_text(_p(ctx, "ui_main.cpp"), "lock_move_forgets_anchor(oldVi != vi",
                 "a moved lock leaves no typed clock behind")
    require_text(_p(ctx, "main_service_host.cpp"), "pipeError ? pipeError : ERROR_PIPE_NOT_CONNECTED",
                 "a service that cannot claim its pipe names the real reason")
    ctx.require_order_in_operation(
        _p(ctx, "ui_main_layout.cpp"), "static void ensure_main_window_fits_work_area(",
        "IsZoomed(hwnd)", "SetWindowPos(", "a maximized window is left where Windows puts it")
    require_text(_p(ctx, "xbar_dialog.cpp"), "apply_ui_font_to_children(g_xbarDialog.hwnd);",
                 "every text of the Advanced dialog has the program's font")
    ctx.require_order_in_operation(
        _p(ctx, "xbar_telemetry.h"), "static bool xbar_refresh_live_state(",
        "g_app.xbarMeasuredClockKhz = 0;", "xbar_measure_clock(measure,",
        "a failed measurement leaves no old clock behind")
    ctx.require_order_in_operation(
        task_cpp, "static bool set_startup_task_enabled(bool enabled",
        "StartupTaskLock lock;", "set_startup_task_enabled_direct(enabled",
        "one change of the logon task at a time")
    ctx.require_order_in_operation(
        _p(ctx, "single_instance_win32.cpp"), "static bool activate_existing_instance_window()",
        "AllowSetForegroundWindow(owner)", "PostMessageA(existing, APP_WM_ACTIVATE_EXISTING_INSTANCE",
        "a second start passes on its right to come to the front")
    require_text(_p(ctx, "main_fan_runtime.cpp"),
                 "return config_profile_text::unset_integer(path, section, key, defaultValue, *valueOut);",
                 "a settings file held by another program is not one without settings")
    require_text(_p(ctx, "entry.cpp"), "trayState == CONFIG_ENABLEMENT_DISABLED ||",
                 "the tray start only ends on a setting that was really read")
    require_text(_p(ctx, "main_runtime_capture.cpp"), "gui_apply_curve_point_released(pointVisible[i],",
                 "a loaded slot without its own points still releases the active curve")
    ctx.require_order_in_operation(
        _p(ctx, "gui_mutation_worker.cpp"), "static void gui_mutation_advance_gpu_epoch(",
        "gui_mutation_pending_was_superseded(superseded.context,",
        "gui_mutation_pending_was_dropped(superseded.context, superseded.kind);",
        "a waiting operation dropped by a new GPU epoch reaches the user")
    completion = "static void handle_gui_mutation_completion("
    for first, second, label in (
            ("if (answer == GUI_MUTATION_ANSWER_LOST)", "gui_service_handle_transport_failure(",
             "only a lost connection tears the live view down"),
            ("--g_guiCompletionDepth;", "gui_present_dropped_operation();",
             "a dropped operation is reported once no other completion is open"),
            ("gui_present_dropped_operation();", "gui_finish_deferred_close();",
             "a dropped operation is reported before a deferred close"),
            ("g_app.loadedSharedSlot = 0;", "g_app.guiLockEditedSinceLoad = false;",
             "a finished Reset forgets the shared profile that was loaded")):
        ctx.require_order_in_operation(_p(ctx, "ui_mutation_completion.cpp"), completion, first, second, label)
    for name, start in (("ui_main.cpp", "static void unlock_by_user("), ("ui_main.cpp", "static void apply_lock("),
                        ("ui_curve_prepare.cpp", "static bool gui_curve_window_use_pin(")):
        ctx.require_text_in_operation(_p(ctx, name), start, "g_app.guiLockEditedSinceLoad = true;",
                                      "a lock edit makes a loaded shared profile an edited one")
    ctx.require_order_in_operation(
        _p(ctx, "ui_main_apply.cpp"), "GC_NOINLINE static void reset_curve(",
        "if (confirm != IDYES) return;", "gui_gpu_identity_equal(&askedGpu, &g_app.selectedGpu)",
        "a Reset goes to the GPU the question was about")
    require_text(_p(ctx, "ui_mutation_completion.cpp"), "if (g_guiCloseWhenIdle && (successForUi || gui_mutation_queue_busy()))",
                 "a failed operation is shown before a deferred close")
    ctx.require_order_in_operation(
        _p(ctx, "ui_mutation_completion.cpp"), "static void present_manual_mutation_result(",
        "if (gc_message_box_open() || gui_keep_settings_open()) {", "gui_curve_offer_after_apply_failure(",
        "a result never opens a second window over the one that is open")
    ctx.require_order_in_operation(
        _p(ctx, "ui_main_apply_dispatch.h"), "static void apply_changes()",
        "gui_keep_settings_note_before();", "gui_mutation_queue_apply(",
        "what was active is noted before an Apply is sent")
    ctx.require_order_in_operation(
        _p(ctx, "ui_mutation_completion.cpp"), "static void handle_gui_mutation_completion(",
        "gui_keep_settings_on_write(work, successForUi, completion->success,", "present_manual_mutation_result(",
        "the question whether to keep the settings comes before any other window")
    ctx.require_order_in_operation(
        _p(ctx, "ui_mutation_completion.cpp"), "static void gui_present_dropped_operation()",
        "gui_keep_settings_return_owner();", "if (g_guiCompletionDepth > 0",
        "the main window is switched on again after a message that outlived the question")
    ctx.require_text_in_operation(_p(ctx, "ui_main_window.cpp"), "static GC_NOINLINE bool handle_main_window_timer(",
                                  "gui_keep_settings_ask_late();", "an Apply the driver restarted in is asked about too")
    ctx.require_text_in_operation(_p(ctx, "gui_keep_settings.cpp"), "static void gui_keep_settings_ask()",
                                  "if (!g_guiCloseWhenIdle) g_keepSettingsCloseSince = 0;",
                                  "a close that waits keeps its one time limit when the question opens")
    require_text(_p(ctx, "ui_main_window.cpp"), "if (wParam) gui_keep_settings_on_session_end();",
                 "signing out with the question open goes back")
    require_text(_p(ctx, "gui_keep_settings.cpp"), "gui_profile_dialog_show(d.hwnd, revert);",
                 "a blind Enter never keeps settings that broke the picture")
    for name in ("ui_main_apply.cpp", "ui_main_apply_dispatch.h", "auto_profile_win32.cpp"):
        require_text(_p(ctx, name), "g_app.appLaunchEvaluationPending = false;",
                     "a start profile that is still waiting does not follow the user's own Apply, Reset or pick")
    for user in ("auto_profile_win32.cpp", "main_startup_profiles.cpp"):
        require_text(_p(ctx, user), "gui_selected_slot_follow_editor(slot,",
                     "a kept draft keeps the slot it is saved to")
    require_text(_p(ctx, "auto_profile_win32.cpp"), "pending, pendingOrigin, &pendingEdits)",
                 "a pick that waited replaces only the input it was made over")
    require_text(_p(ctx, "gpu_selection_config.cpp"), "config_file_drop_utf8_mark(g_app.configPath);",
                 "the first section of a file with a UTF-8 mark is readable again")
    for guarded in ("main_data_paths.cpp", "main_secure_write.cpp"):
        require_text(_p(ctx, guarded), "process_refuses_redirected_folders()",
                     "only processes with more rights than the user refuse redirected folders")
    require_text(_p(ctx, "main_data_paths.cpp"), "return app_is_service_process() || is_elevated();",
                 "the service and elevated processes keep refusing redirected folders")
    require_text(_p(ctx, "cli_console.cpp"), "WriteConsoleW(g_cliConsoleHandle, wide",
                 "console output does not depend on the console's code page")
    require_text(_p(ctx, "main_fan_runtime.cpp"), "mutexError == ERROR_ACCESS_DENIED",
                 "a second start beside an elevated window is answered")
    require_text(_p(ctx, "entry.cpp"), "saveDesired = appliedProfile;",
                 "--apply-config --save-config stores the profile that was applied")
    require_text(_p(ctx, "config_profiles_ui.cpp"), "postponed until the GPU state is known",
                 "legacy migration never stores values of an unread GPU")
