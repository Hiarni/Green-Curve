// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The signed card list: which new architecture number uses a data layout this
// program already has.  It can name one of the built-in layouts and nothing
// else, so no list can bring an address, a function or a write path.
//
//   greencurve-card-list 1
//   serial 3
//   arch 0x000001C0 blackwell
//
// The first line also keeps the list and the update manifest apart, which are
// signed with the same key: neither parser accepts the other's text.
#ifndef GREEN_CURVE_GPU_CARD_LIST_POLICY_H
#define GREEN_CURVE_GPU_CARD_LIST_POLICY_H

#include <stddef.h>
#include <string.h>

#include "gpu_core.h"

#define GPU_CARD_LIST_HEADER "greencurve-card-list 1"
enum { GPU_CARD_LIST_MAX_BYTES = 2048, GPU_CARD_LIST_MAX_ENTRIES = 32 };

struct GpuCardListEntry { unsigned int architecture; GpuFamily family; };
struct GpuCardList {
    bool valid;
    unsigned int serial;
    int count;    // usable entries
    int skipped;  // built in here already, or a layout only a newer Green Curve has
    GpuCardListEntry entry[GPU_CARD_LIST_MAX_ENTRIES];
};

static inline bool gpu_card_list_layout(const char* text, size_t length, GpuFamily* family) {
    static const struct { const char* name; GpuFamily family; } kLayouts[] = {
        { "pascal", GPU_FAMILY_PASCAL }, { "turing", GPU_FAMILY_TURING }, { "ampere", GPU_FAMILY_AMPERE },
        { "lovelace", GPU_FAMILY_LOVELACE }, { "blackwell", GPU_FAMILY_BLACKWELL } };
    for (const auto& layout : kLayouts)
        if (strlen(layout.name) == length && memcmp(layout.name, text, length) == 0) { *family = layout.family; return true; }
    return false;
}

static inline bool gpu_card_list_known_architecture(unsigned int architecture) {
    return architecture == NV_GPU_ARCHITECTURE_GP100 || architecture == NV_GPU_ARCHITECTURE_TU100 ||
        architecture == NV_GPU_ARCHITECTURE_GA100 || architecture == NV_GPU_ARCHITECTURE_AD100 ||
        architecture == NV_GPU_ARCHITECTURE_GB200;
}

// One wrong line refuses the whole list.
static inline GpuCardList gpu_card_list_parse(const char* text, size_t size) {
    GpuCardList list = {}, refused = {};
    if (!text || !size || size > GPU_CARD_LIST_MAX_BYTES || text[size - 1] != '\n') return refused;
    int line = 0;
    for (size_t at = 0; at < size; ++line) {
        const size_t start = at;
        while (text[at] != '\n') {
            if (text[at] < 0x20 || text[at] > 0x7E) return refused;
            ++at;
        }
        const char* s = text + start;
        const size_t n = at++ - start;
        if (line == 0) {
            if (n != strlen(GPU_CARD_LIST_HEADER) || memcmp(s, GPU_CARD_LIST_HEADER, n) != 0) return refused;
        } else if (line == 1) {
            if (n < 8 || n > 16 || memcmp(s, "serial ", 7) != 0 || s[7] == '0') return refused;
            for (size_t i = 7; i < n; ++i) {
                if (s[i] < '0' || s[i] > '9') return refused;
                list.serial = list.serial * 10u + (unsigned int)(s[i] - '0');
            }
        } else {
            unsigned int architecture = 0;
            if (n < 17 || n > 40 || memcmp(s, "arch 0x", 7) != 0 || s[15] != ' ') return refused;
            for (size_t i = 7; i < 15; ++i) {
                const char c = s[i];
                if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F'))) return refused;
                architecture = architecture * 16u + (unsigned int)(c <= '9' ? c - '0' : c - 'A' + 10);
            }
            for (size_t i = 16; i < n; ++i) if (s[i] < 'a' || s[i] > 'z') return refused;
            if (!architecture) return refused;
            // Every version reads the same list: a card built in since stays
            // listed for the older ones.  Here it never gets another layout.
            if (gpu_card_list_known_architecture(architecture)) { ++list.skipped; continue; }
            for (int i = 0; i < list.count; ++i) if (list.entry[i].architecture == architecture) return refused;
            GpuFamily family = GPU_FAMILY_UNKNOWN;
            if (!gpu_card_list_layout(s + 16, n - 16, &family)) { ++list.skipped; continue; }
            if (list.count == GPU_CARD_LIST_MAX_ENTRIES) return refused;
            list.entry[list.count++] = { architecture, family };
        }
    }
    list.valid = line >= 2;
    return list.valid ? list : refused;
}

static inline GpuFamily gpu_card_list_find(const GpuCardList* list, unsigned int architecture) {
    if (list && list->valid && !gpu_card_list_known_architecture(architecture))
        for (int i = 0; i < list->count && i < GPU_CARD_LIST_MAX_ENTRIES; ++i)
            if (list->entry[i].architecture == architecture) return list->entry[i].family;
    return GPU_FAMILY_UNKNOWN;
}

// The stored list is one file: the signature line, then the signed text.  Two
// files could be torn apart by a crash and lose the newest serial seen.
static inline bool gpu_card_list_split(const char* stored, size_t size, size_t* signatureLength) {
    for (size_t i = 0; stored && i + 1 < size; ++i)
        if (stored[i] == '\n') { *signatureLength = i + 1; return i > 0; }
    return false;
}

// An older list, sent again, never replaces a newer one.
static inline bool gpu_card_list_replaces(const GpuCardList* stored, const GpuCardList* fetched) {
    return fetched && fetched->valid && (!stored || !stored->valid || fetched->serial > stored->serial);
}

#endif
