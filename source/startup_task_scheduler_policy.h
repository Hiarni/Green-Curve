// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// What an answer of the Task Scheduler API means for the logon task.  "Could
// not ask" is never "not there": a removal reported as done must be done.
#ifndef GREEN_CURVE_STARTUP_TASK_SCHEDULER_POLICY_H
#define GREEN_CURVE_STARTUP_TASK_SCHEDULER_POLICY_H

enum StartupTaskPresence {
    STARTUP_TASK_MISSING = 0,
    STARTUP_TASK_PRESENT = 1,
    STARTUP_TASK_UNKNOWN = 2,
};

static inline StartupTaskPresence startup_task_presence_from_result(unsigned long result) {
    if ((result & 0x80000000ul) == 0) return STARTUP_TASK_PRESENT;
    return result == 0x80070002ul ? STARTUP_TASK_MISSING : STARTUP_TASK_UNKNOWN;  // ERROR_FILE_NOT_FOUND
}

enum StartupTaskChange { STARTUP_TASK_KEEP = 0, STARTUP_TASK_SET_UP, STARTUP_TASK_TAKE_AWAY };

// After a choice in the window: the task follows what the settings say, and
// settings that could not be read say nothing.
static inline StartupTaskChange startup_task_change_for_choice(bool settingsRead, bool slotChosen) {
    if (!settingsRead) return STARTUP_TASK_KEEP;
    return slotChosen ? STARTUP_TASK_SET_UP : STARTUP_TASK_TAKE_AWAY;
}

// Only a refusal is worth an administrator prompt; any other failure would
// fail the same way there.
static inline bool startup_task_result_needs_elevation(unsigned long result) {
    return result == 0x80070005ul || result == 0x800702E4ul;  // ACCESS_DENIED, ELEVATION_REQUIRED
}

#endif
