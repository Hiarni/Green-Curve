// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// linux_gpu_generation.h -- the identity generation clients compare, per GPU.
//
// The daemon binds one GPU at a time and a read for another card switches to
// it.  A generation counted per switch therefore ended every open draft for
// the first card, although nothing about that card had changed.  Each adapter
// keeps its own number instead; numbers are never shared between adapters, so
// a request reviewed on one card cannot pass for another.  Pure.

#ifndef GREEN_CURVE_LINUX_GPU_GENERATION_H
#define GREEN_CURVE_LINUX_GPU_GENERATION_H

#include "linux_gpu_selection.h"

struct LinuxGpuGenerations {
    GpuAdapterInfo gpu[MAX_GPU_ADAPTERS];
    gc_u64 value[MAX_GPU_ADAPTERS];
    unsigned int count;
    gc_u64 last;  // the highest number handed out
};

static inline int linux_gpu_generation_find(const LinuxGpuGenerations& known,
                                            const GpuAdapterInfo& gpu) {
    for (unsigned int i = 0; i < known.count; ++i)
        if (linux_gpu_identity_matches(&known.gpu[i], &gpu)) return (int)i;
    return -1;
}

static inline void linux_gpu_generation_remember(LinuxGpuGenerations* known,
                                                 const GpuAdapterInfo& gpu, gc_u64 value) {
    if (value > known->last) known->last = value;
    if (!gpu.valid || linux_gpu_generation_find(*known, gpu) >= 0) return;
    // More identities than adapter slots: cards were replaced or renumbered,
    // so none of the old numbers is worth keeping.
    if (known->count >= MAX_GPU_ADAPTERS) known->count = 0;
    known->gpu[known->count] = gpu;
    known->value[known->count++] = value;
}

// The bound GPU went from `previous` to `selected`.  True when that is another
// GPU; `generation` is then that GPU's own number.
static inline bool linux_gpu_generation_rebind(LinuxGpuGenerations* known,
    const GpuAdapterInfo& previous, const GpuAdapterInfo& selected, gc_u64* generation) {
    if (linux_gpu_identity_matches(&previous, &selected)) return false;
    linux_gpu_generation_remember(known, previous, *generation);
    const int at = linux_gpu_generation_find(*known, selected);
    *generation = at >= 0 ? known->value[at] : known->last + 1;
    linux_gpu_generation_remember(known, selected, *generation);
    return true;
}

#endif  // GREEN_CURVE_LINUX_GPU_GENERATION_H
