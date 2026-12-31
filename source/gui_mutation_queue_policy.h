// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_GUI_MUTATION_QUEUE_POLICY_H
#define GREEN_CURVE_GUI_MUTATION_QUEUE_POLICY_H

enum GuiMutationKind {
    GUI_MUTATION_NONE = 0,
    GUI_MUTATION_APPLY = 1,
    GUI_MUTATION_RESET = 2,
};

enum GuiMutationUiContext {
    GUI_MUTATION_CONTEXT_NONE = 0,
    GUI_MUTATION_CONTEXT_MANUAL_APPLY = 1,
    GUI_MUTATION_CONTEXT_MANUAL_RESET = 2,
    GUI_MUTATION_CONTEXT_AUTO_PROFILE = 3,
    GUI_MUTATION_CONTEXT_APP_LAUNCH = 4,
    GUI_MUTATION_CONTEXT_NEW_CARD_TEST = 5,
};

enum GuiMutationQueueDecision {
    GUI_MUTATION_QUEUE_START = 1,
    GUI_MUTATION_QUEUE_PENDING = 2,
    GUI_MUTATION_QUEUE_REPLACE_PENDING = 3,
    GUI_MUTATION_QUEUE_KEEP_PENDING_RESET = 4,
};

inline GuiMutationQueueDecision gui_mutation_queue_decide(bool active,
    bool hasPending, GuiMutationKind pendingKind, GuiMutationKind incomingKind) {
    if (!active) return GUI_MUTATION_QUEUE_START;
    if (!hasPending) return GUI_MUTATION_QUEUE_PENDING;
    // Reset is a safety action. Once it is waiting behind an active hardware
    // write, a later Apply cannot overtake or discard it.
    if (pendingKind == GUI_MUTATION_RESET && incomingKind == GUI_MUTATION_APPLY)
        return GUI_MUTATION_QUEUE_KEEP_PENDING_RESET;
    return GUI_MUTATION_QUEUE_REPLACE_PENDING;
}

// The operation never got to the card this window shows: it was not sent, the
// service could not be reached, or the card or the service changed meanwhile.
// staleState: the service refused without writing, because the card restarted
// after this window last read it.
static inline bool gui_mutation_not_reached(bool contextCurrent, bool attempted, bool answered, bool mayHaveRun, bool staleState) {
    return !contextCurrent || !attempted || staleState || (!answered && !mayHaveRun);
}

// Closing the program waits for settings that still have to go back, but not for
// ever: the service may run while the card does not come back.  A stopped service
// counts as well, it restarts itself to recover the driver.
enum { GUI_CLOSE_WAIT_MS = 30000 };
static inline bool gui_close_waits_for_card(bool serviceInstalled, unsigned long long waitedMs) {
    return serviceInstalled && waitedMs < GUI_CLOSE_WAIT_MS;
}

#endif
