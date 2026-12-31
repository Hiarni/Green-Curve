// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
#ifndef GREEN_CURVE_LINUX_CLI_REQUEST_POLICY_H
#define GREEN_CURVE_LINUX_CLI_REQUEST_POLICY_H

// What a command line asks for as a whole.  Each switch can be fine by itself
// while the combination would silently drop part of the request.
struct LinuxCliRequestShape {
    bool singleValues;  // --gpu-offset, --fan, --pointN, ...
    bool reset;
    bool applyConfig;
    bool saveConfig;
    bool show;          // --dump or --json
    bool namedProfile;  // --profile N
    bool namedConfig;   // --config path
};

// The reason to refuse it, or nullptr.
static inline const char* linux_cli_request_refusal(const LinuxCliRequestShape& r) {
    if ((r.singleValues || r.reset) && !r.applyConfig && !r.saveConfig && !r.show)
        return "Nothing would happen to these values: add --apply-config to apply them now, "
               "--save-config to store them in the profile, or --dump or --json to show them";
    if (r.reset && r.applyConfig && r.namedProfile && !r.singleValues && !r.saveConfig)
        return "--reset --apply-config restores the driver defaults and reads no profile; leave out "
               "--profile, or leave out --reset to apply the profile";
    return nullptr;
}

// Applying falls back to defaults only when the values named on the command
// line are all that was asked for.  A profile or a file named explicitly has to
// be there, unless this very call creates it.
static inline bool linux_cli_apply_needs_saved_profile(const LinuxCliRequestShape& r) {
    if (!r.applyConfig || r.reset) return false;
    if (!r.singleValues) return true;
    return (r.namedProfile || r.namedConfig) && !r.saveConfig;
}

// Only the driver reset itself: values named beside --reset need a full apply.
static inline bool linux_cli_is_plain_reset(const LinuxCliRequestShape& r) {
    return r.reset && !r.singleValues;
}
#endif
