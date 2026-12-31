// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// 15417: the signed card list names a built-in layout for a new architecture
// and nothing else; one wrong line refuses all of it.
// 15418: the learned architecture picks that layout, tested cards never change.

#include "gpu_card_list_policy.h"
#include "machine_dir_policy.h"
#include "update_freshness_policy.h"
#include "vf_backends.h"

namespace {
GpuCardList parse(const char* text) { return gpu_card_list_parse(text, strlen(text)); }
#define LIST_HEAD "greencurve-card-list 1\nserial 7\n"
}

int run_card_list_tests() {
    const GpuCardList list = parse(LIST_HEAD "arch 0x000001C0 blackwell\narch 0x000001D0 rubin\narch 0x000001E0 lovelace\n");
    if (!list.valid || list.serial != 7 || list.count != 2 || list.skipped != 1 ||
        gpu_card_list_find(&list, 0x1C0) != GPU_FAMILY_BLACKWELL || gpu_card_list_find(&list, 0x1E0) != GPU_FAMILY_LOVELACE ||
        gpu_card_list_find(&list, 0x1D0) != GPU_FAMILY_UNKNOWN || gpu_card_list_find(&list, 0x1B0) != GPU_FAMILY_UNKNOWN) return 15417;
    if (!parse(LIST_HEAD).valid || parse(LIST_HEAD).count != 0) return 15417;
    // Built in since: skipped, never changed, and the rest still counts.
    const GpuCardList later = parse(LIST_HEAD "arch 0x000001B0 lovelace\narch 0x000001C0 blackwell\n");
    if (!later.valid || later.count != 1 || later.skipped != 1 || gpu_card_list_find(&later, 0x1B0) != GPU_FAMILY_UNKNOWN ||
        gpu_card_list_find(&later, 0x1C0) != GPU_FAMILY_BLACKWELL) return 15417;
    size_t cut = 0;
    if (!gpu_card_list_split("c2ln\n" LIST_HEAD, 5 + strlen(LIST_HEAD), &cut) || cut != 5 || gpu_card_list_split("c2ln", 4, &cut) ||
        gpu_card_list_split("\nx", 2, &cut) || gpu_card_list_split("c2ln\n", 5, &cut)) return 15417;
    static const char* const kRefused[] = {
        "", "greencurve-card-list 1\n", "greencurve-card-list 2\nserial 1\n", "greencurve-card-list 1\nserial 0\n",
        "greencurve-card-list 1\nserial 1", "greencurve-card-list 1\r\nserial 1\r\n", "greencurve-card-list 1\nserial 1x\n",
        "greencurve-card-list 1\nserial 9999999999\n", LIST_HEAD "\n",
        LIST_HEAD "arch 0x000001C0 blackwell\narch 0x000001C0 turing\n", LIST_HEAD "arch 0x1C0 blackwell\n",
        LIST_HEAD "arch 0x000001c0 blackwell\n", LIST_HEAD "arch 0x00000000 blackwell\n", LIST_HEAD "arch 0x000001C0 blackwell 0x21537AD4\n",
        LIST_HEAD "arch 0x000001C0  blackwell\n", LIST_HEAD "arch 0x000001C0\n", LIST_HEAD "id 0x21537AD4 blackwell\n" };
    for (const char* text : kRefused) if (parse(text).valid) return 15417;
    static char many[GPU_CARD_LIST_MAX_BYTES + 2];
    memset(many, 'a', sizeof(many) - 1); many[sizeof(many) - 2] = '\n';
    if (gpu_card_list_parse(many, sizeof(many) - 1).valid || gpu_card_list_parse(nullptr, 5).valid) return 15417;
    // Signed with the same key as the update manifest: neither is taken for the other.
    GcUpdateFreshness freshness = {};
    GcUpdateManifest manifest;
    const char* const text = LIST_HEAD "arch 0x000001C0 blackwell\n";
    if (gc_update_fresh_parse_status(text, strlen(text), 1800000000ll, &freshness) == GC_UPDATE_FRESH_OK) return 15417;
    gc_update_manifest_parse(text, strlen(text), &manifest);
    if (manifest.valid) return 15417;

    GpuCardList older = list, newer = list, none = {};
    older.serial = 6; newer.serial = 8;
    if (gpu_card_list_replaces(&list, &older) || gpu_card_list_replaces(&list, &list) || !gpu_card_list_replaces(&list, &newer) ||
        !gpu_card_list_replaces(&none, &older) || gpu_card_list_replaces(&list, &none)) return 15417;
    if (!gc_machine_dir_file_is_current(GC_CARD_LIST_CACHE_NAME, "x.ini")) return 15417;

    GpuFamily family = GPU_FAMILY_PASCAL;
    if (vf_backend_for_architecture(0x1C0, &family) != &g_vfBackendFuture || family != GPU_FAMILY_UNKNOWN) return 15418;
    GpuCardList forged = list;
    forged.entry[1] = { NV_GPU_ARCHITECTURE_AD100, GPU_FAMILY_PASCAL };
    vf_backend_adopt_card_list(&forged);
    const bool learned = vf_backend_for_architecture(0x1C0, &family) == &g_vfBackendBlackwell && family == GPU_FAMILY_BLACKWELL;
    const bool tested = vf_backend_for_architecture(NV_GPU_ARCHITECTURE_AD100, &family) == &g_vfBackendLovelace &&
        gpu_card_list_find(&forged, NV_GPU_ARCHITECTURE_AD100) == GPU_FAMILY_UNKNOWN;
    vf_backend_adopt_card_list(nullptr);
    if (!learned || !tested || vf_backend_for_architecture(0x1C0, &family) != &g_vfBackendFuture) return 15418;
    return 0;
}
