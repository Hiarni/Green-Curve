// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// What the window says about a slot that is also shared with all users.  The
// shared copy is a second record: clearing or saving the own slot leaves it.
#ifndef GREEN_CURVE_PROFILE_SHARED_COPY_POLICY_H
#define GREEN_CURVE_PROFILE_SHARED_COPY_POLICY_H

#include <stddef.h>
#include <stdio.h>

// `appliesAtLogon`: the shared copy is also the default for every account.
static inline void profile_clear_question(char* out, size_t outSize, int slot,
                                          bool shared, bool appliesAtLogon) {
    snprintf(out, outSize,
        "Clear profile %d? Any app start or logon assignment for this slot will also be disabled.%s%s",
        slot, !shared ? "" :
            "\n\nThis slot is also shared with all users. The shared copy stays",
        !shared ? "" : appliesAtLogon
            ? " and is still applied at logon, for you too, until you stop sharing the slot."
            : " until you stop sharing the slot.");
}

static inline void profile_cleared_status(char* out, size_t outSize, int slot,
                                          bool shared, bool appliesAtLogon) {
    if (!shared) snprintf(out, outSize, "Cleared slot %d and disabled any auto-use for it.", slot);
    else snprintf(out, outSize, "Cleared slot %d. The copy shared with all users stays%s.", slot,
                  appliesAtLogon ? " and is still applied at logon" : "");
}

// Appended to what is said about a finished save.
static inline const char* profile_saved_shared_copy_note(bool copyDiffers) {
    return copyDiffers ? " All users still get the old copy; share the slot again to update it." : "";
}

#endif
