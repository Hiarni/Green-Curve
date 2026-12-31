// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// Identifiers of the Task Scheduler API, for the program and the installer.
// Spelled out because the toolchains disagree on who defines them: MinGW's
// taskschd.h can emit them, the Windows SDK keeps them in an import library the
// link does not use.  A test asks the system whether they are right.
#ifndef GREEN_CURVE_TASK_SCHEDULER_IDS_H
#define GREEN_CURVE_TASK_SCHEDULER_IDS_H

static const GUID GC_CLSID_TASK_SCHEDULER =
    {0x0f87369f, 0xa4e5, 0x4cfc, {0xbd, 0x3e, 0x73, 0xe6, 0x15, 0x45, 0x72, 0xdd}};
static const GUID GC_IID_TASK_SERVICE =
    {0x2faba4c7, 0x4da9, 0x4013, {0x96, 0x97, 0x20, 0xcc, 0x3f, 0xd4, 0x0f, 0x85}};

#endif
