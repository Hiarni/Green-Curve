// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

// The slot names of config.ini.  Read with every refresh of the profile
// controls and when a profile menu opens; painting only reads the copy here.

static std::string g_profileNames[CONFIG_NUM_SLOTS];

static void profile_names_load() {
    int named = 0;
    for (int slot = 1; slot <= CONFIG_NUM_SLOTS; ++slot) {
        char key[16] = {}, value[256] = {};
        StringCchPrintfA(key, ARRAY_COUNT(key), "slot%d", slot);
        const bool found = get_config_string(g_app.configPath, "profile_names", key, "", value, sizeof(value));
        g_profileNames[slot - 1] = found ? profile_name_clean(value) : std::string();
        if (!g_profileNames[slot - 1].empty()) ++named;
    }
    // "Off" stays "Off" in a German window when it is somebody's profile.
    // The same for a part of it, "2 · Game: Auto", as the lists show it.
    std::vector<std::string> own(g_profileNames, g_profileNames + CONFIG_NUM_SLOTS);
    for (int slot = 1; slot <= CONFIG_NUM_SLOTS; ++slot)
        if (!own[slot - 1].empty()) own.push_back(profile_name_label(slot, own[slot - 1]));
    ui_text_translator().keep(own);
    debug_log_on_change("profile names: named=%d of %d\n", named, CONFIG_NUM_SLOTS);
}

static std::string profile_name(int slot) {
    return slot >= 1 && slot <= CONFIG_NUM_SLOTS ? g_profileNames[slot - 1] : std::string();
}

static bool profile_name_save(int slot, const std::string& typed) {
    if (slot < 1 || slot > CONFIG_NUM_SLOTS) return false;
    const std::string name = profile_name_clean(typed);
    char key[16] = {};
    StringCchPrintfA(key, ARRAY_COUNT(key), "slot%d", slot);
    const bool saved = set_config_string(g_app.configPath, "profile_names", key, name.c_str());
    debug_log("profile name: slot=%d bytes=%u saved=%d\n", slot, (unsigned)name.size(), saved ? 1 : 0);
    profile_names_load();
    return saved;
}

static std::string profile_slot_list_label(int slot) {
    return profile_name_list_label(slot, profile_name(slot), is_profile_slot_saved(g_app.configPath, slot));
}
