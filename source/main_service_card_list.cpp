// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// The signed card list (gpu_card_list_policy.h) in the service: read once at
// start, before the graphics card is opened, and renewed after a successful
// update check.  A new list counts from the next start of the service, so the
// layout never changes under a card that is in use.

#define GPU_CARD_LIST_ASSET "greencurve-cards.txt"
#define GPU_CARD_LIST_SIGNATURE_ASSET "greencurve-cards.sig"

// The signature first, then the parser, like the manifest.
static GpuCardList service_card_list_open(const char* text, size_t length, const char* signature, size_t signatureLength,
    char* err, size_t errSize) {
    if (!gc_update_verify_manifest_signature(text, length, signature, signatureLength, err, errSize)) return GpuCardList{};
    const GpuCardList list = gpu_card_list_parse(text, length);
    if (!list.valid) set_message(err, errSize, "the signed card list cannot be read");
    return list;
}

static bool service_card_list_paths(char* text, char* signature, size_t size) {
    return service_update_cache_path(GC_CARD_LIST_CACHE_NAME, text, size) &&
        service_update_cache_path(GC_CARD_LIST_CACHE_SIGNATURE_NAME, signature, size);
}

static GpuCardList service_card_list_stored() {
    char textPath[MAX_PATH] = {}, signaturePath[MAX_PATH] = {};
    char text[GPU_CARD_LIST_MAX_BYTES + 1] = {}, signature[GC_UPDATE_SIGNATURE_MAX_BYTES + 1] = {}, err[256] = {};
    size_t textLength = 0, signatureLength = 0;
    if (!service_card_list_paths(textPath, signaturePath, MAX_PATH) ||
        !service_update_cache_read(textPath, text, sizeof(text), &textLength) ||
        !service_update_cache_read(signaturePath, signature, sizeof(signature), &signatureLength)) return GpuCardList{};
    const GpuCardList list = service_card_list_open(text, textLength, signature, signatureLength, err, sizeof(err));
    if (!list.valid) debug_log("card list: the stored list is not used: %s\n", err);
    return list;
}

// Called at service start, before the hardware is opened.
static void service_card_list_adopt() {
    const GpuCardList list = service_card_list_stored();
    if (!list.valid) return;
    vf_backend_adopt_card_list(&list);
    debug_log("card list: serial %u in use, %d architecture(s), %d for a newer Green Curve\n", list.serial, list.count, list.skipped);
}

// After a successful update check.  Its failure is not a failed check: a
// release without a list is normal.
static void service_card_list_refresh() {
    char textUrl[GC_UPDATE_URL_MAX_CHARS] = {}, signatureUrl[GC_UPDATE_URL_MAX_CHARS] = {}, err[256] = {};
    char text[GPU_CARD_LIST_MAX_BYTES + 1] = {}, signature[GC_UPDATE_SIGNATURE_MAX_BYTES + 1] = {};
    size_t textLength = 0, signatureLength = 0;
    if (!gc_update_build_latest_url(GPU_CARD_LIST_ASSET, textUrl, sizeof(textUrl)) ||
        !gc_update_build_latest_url(GPU_CARD_LIST_SIGNATURE_ASSET, signatureUrl, sizeof(signatureUrl)) ||
        !gc_update_http_get_small(textUrl, text, sizeof(text), &textLength, err, sizeof(err)) ||
        !gc_update_http_get_small(signatureUrl, signature, sizeof(signature), &signatureLength, err, sizeof(err))) {
        debug_log_on_change("card list: none loaded: %s\n", err);
        return;
    }
    const GpuCardList list = service_card_list_open(text, textLength, signature, signatureLength, err, sizeof(err));
    if (!list.valid) {
        debug_log("card list: refused: %s\n", err);
        return;
    }
    const GpuCardList stored = service_card_list_stored();
    if (!gpu_card_list_replaces(&stored, &list)) {
        debug_log_on_change("card list: serial %u loaded, serial %u stays\n", list.serial, stored.serial);
        return;
    }
    // A crash between the two files leaves a pair that does not verify.
    char textPath[MAX_PATH] = {}, signaturePath[MAX_PATH] = {};
    const bool saved = ensure_machine_config_directory(err, sizeof(err)) && service_card_list_paths(textPath, signaturePath, MAX_PATH) &&
        service_update_cache_write_one(textPath, text, textLength) &&
        service_update_cache_write_one(signaturePath, signature, signatureLength);
    debug_log("card list: serial %u -> %u stored=%d, used from the next start\n", stored.serial, list.serial, saved ? 1 : 0);
}
