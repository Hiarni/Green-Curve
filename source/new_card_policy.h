// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT
//
// A card whose architecture this version does not know: what was read, whether
// it can be true, which curve point the write test changes, and the report.
// Writing stays possible either way; the test only shows whether it arrives.
#ifndef GREEN_CURVE_NEW_CARD_POLICY_H
#define GREEN_CURVE_NEW_CARD_POLICY_H

#include <stdio.h>

#include <string>

#include "gpu_core.h"
#include "service_protocol.h"

enum { NEW_CARD_TEST_STEP_MHZ = 15, NEW_CARD_TEST_TOLERANCE_MHZ = 7 };

enum NewCardWriteTest {
    NEW_CARD_TEST_NONE = 0,
    NEW_CARD_TEST_WRITING,
    NEW_CARD_TEST_RESTORING,
    NEW_CARD_TEST_PASSED,
    NEW_CARD_TEST_NOT_ARRIVED,   // written, read back, the clock is another one
    NEW_CARD_TEST_REFUSED,       // the write itself failed
    NEW_CARD_TEST_NOT_RESTORED,  // the settings before could not be set again
};

struct NewCardFacts {
    int points = 0, firstMv = 0, lastMv = 0, maxMhz = 0;
    bool curvePlausible = false;
    bool clocks = false, powerAndTemperature = false, fans = false;
    int fanCount = 0, fanMinPct = 0, fanMaxPct = 0;
};

// A wrong data layout gives numbers too.  A real curve rises in voltage, never
// falls much in clock and stays inside what any card of this kind can do.
template <class Point>
static inline void new_card_judge_curve(const Point* curve, int capacity, NewCardFacts* facts) {
    unsigned lastUv = 0, lastKhz = 0;
    bool plausible = true;
    facts->points = facts->firstMv = facts->lastMv = facts->maxMhz = 0;
    for (int i = 0; i < capacity; ++i) {
        const unsigned uv = curve[i].volt_uV, khz = curve[i].freq_kHz;
        if (!uv && !khz) continue;
        ++facts->points;
        if (uv < 300000u || uv > 1600000u || khz < 100000u || khz > 6000000u) plausible = false;
        if (uv < lastUv || khz + 100000u < lastKhz) plausible = false;
        lastUv = uv;
        lastKhz = khz;
        if (facts->points == 1) facts->firstMv = (int)(uv / 1000u);
        facts->lastMv = (int)(uv / 1000u);
        if ((int)(khz / 1000u) > facts->maxMhz) facts->maxMhz = (int)(khz / 1000u);
    }
    facts->curvePlausible = plausible && facts->points >= 16;
}

static inline bool new_card_reads_fine(const NewCardFacts& facts) {
    return facts.curvePlausible && facts.clocks && facts.powerAndTemperature && facts.fans;
}

// The point to lower by one step: around the middle of the curve and still
// above its left neighbour afterwards, so the curve keeps its shape.  -1: none.
template <class Point>
static inline int new_card_test_point(const Point* curve, int capacity) {
    int first = -1, last = -1;
    for (int i = 0; i < capacity; ++i) {
        if (!curve[i].volt_uV || !curve[i].freq_kHz) continue;
        if (first < 0) first = i;
        last = i;
    }
    if (first < 0) return -1;
    for (int i = first + (last - first) / 2; i > first && i <= last; ++i) {
        if (!curve[i].freq_kHz || !curve[i - 1].freq_kHz) continue;
        if (curve[i].freq_kHz >= curve[i - 1].freq_kHz + (NEW_CARD_TEST_STEP_MHZ + 1) * 1000u) return i;
    }
    return -1;
}

// The curve itself moves a little with the temperature, the stored offset does
// not; one of the two has to show the step.
static inline bool new_card_test_arrived(int beforeMhz, int afterMhz, int beforeOffsetKhz, int afterOffsetKhz) {
    const auto stepped = [](int before, int after) {
        const int off = before - NEW_CARD_TEST_STEP_MHZ * 1000 - after;
        return off <= NEW_CARD_TEST_TOLERANCE_MHZ * 1000 && off >= -NEW_CARD_TEST_TOLERANCE_MHZ * 1000;
    };
    return stepped(beforeMhz * 1000, afterMhz * 1000) || stepped(beforeOffsetKhz, afterOffsetKhz);
}

// What follows a finished write of the test.  A newer choice that waits runs
// first: it replaces the test value, or fails and the restore follows then.
enum NewCardNext {
    NEW_CARD_NEXT_RESTORE = 0,
    NEW_CARD_NEXT_WAIT,  // the card restarts or something else is written; try again
    NEW_CARD_NEXT_LOST,  // another card is selected now: never write to that one
};
static inline NewCardNext new_card_next(bool sameCard, bool otherWrite, bool ready) {
    if (!sameCard) return NEW_CARD_NEXT_LOST;
    return ready && !otherWrite ? NEW_CARD_NEXT_RESTORE : NEW_CARD_NEXT_WAIT;
}

// What a finished restore means.  One that never reached the card, or whose
// answer belongs to a card that restarted meanwhile, is sent again.
enum NewCardRestored { NEW_CARD_RESTORED = 0, NEW_CARD_RESTORE_AGAIN, NEW_CARD_RESTORE_FAILED };
static inline NewCardRestored new_card_restored(bool succeeded, bool contextLost, bool testValueStays) {
    if (succeeded) return NEW_CARD_RESTORED;
    if (contextLost) return NEW_CARD_RESTORE_AGAIN;
    return testValueStays ? NEW_CARD_RESTORE_FAILED : NEW_CARD_RESTORED;
}

// When a restore that is due is given up.  Nobody has to be closing for one that
// was already sent and failed: it would be sent again and again.
static inline bool new_card_give_up(bool stillWaits, bool repeated, bool ready, bool closing) {
    return !stillWaits && (repeated || (closing && !ready));
}

// Areas of the card that are not at their default, and the ones Green Curve set
// itself (SERVICE_MUTATION_DOMAIN bits).  Any other one would be lost.
static inline bool new_card_foreign_settings(unsigned changed, unsigned owned) {
    const unsigned graphics = SERVICE_MUTATION_DOMAIN_VF_CURVE | SERVICE_MUTATION_DOMAIN_GPU_OFFSET | SERVICE_MUTATION_DOMAIN_LOCK;
    if (owned & graphics) owned |= graphics;  // all three end up in the curve
    return (changed & ~owned) != 0;
}

// 32.0.15.9186 is driver 591.86.
static inline std::string new_card_driver_text(unsigned ms, unsigned ls) {
    if (!ms && !ls) return "unknown";
    const unsigned number = ((ls >> 16) % 10u) * 10000u + (ls & 0xFFFFu);
    char text[24];
    snprintf(text, sizeof(text), "%u.%02u", number / 100u, number % 100u);
    return text;
}

// One key per kind of card in config.ini [tested_cards]: chip and board.
static inline std::string new_card_key(unsigned deviceId, unsigned subSystemId) {
    char key[24];
    snprintf(key, sizeof(key), "%08X_%08X", deviceId, subSystemId);
    return key;
}

struct NewCardReport {
    const char* appVersion;
    const char* cardName;
    unsigned deviceId, revisionId, architecture;
    std::string driver, windows;
    NewCardFacts facts;
    NewCardWriteTest test;
};

static inline const char* new_card_test_report_text(NewCardWriteTest test) {
    switch (test) {
        case NEW_CARD_TEST_PASSED: return "-15 MHz arrived, everything restored";
        case NEW_CARD_TEST_NOT_ARRIVED: return "-15 MHz did not arrive, everything restored";
        case NEW_CARD_TEST_REFUSED: return "refused";
        case NEW_CARD_TEST_NOT_RESTORED: return "restoring failed";
        default: return "not run";
    }
}

// English, like every issue.  Only technology: no names and no paths.
static inline std::string new_card_report_text(const NewCardReport& r) {
    const auto yes = [](bool ok) { return ok ? "ok" : "MISSING"; };
    char text[1024];
    snprintf(text, sizeof(text),
        "Card: %s, %04X:%04X rev %02X, architecture 0x%08X\r\nGreen Curve: %s\r\nDriver: %s, %s\r\n"
        "Curve: %d points, %d to %d mV, up to %d MHz, %s\r\n"
        "Reading: clocks %s, power and temperature %s\r\nWrite test: %s\r\nFans: %d, range %d to %d%%\r\n",
        r.cardName, r.deviceId & 0xFFFFu, r.deviceId >> 16, r.revisionId, r.architecture, r.appVersion, r.driver.c_str(), r.windows.c_str(),
        r.facts.points, r.facts.firstMv, r.facts.lastMv, r.facts.maxMhz, r.facts.curvePlausible ? "plausible" : "NOT plausible",
        yes(r.facts.clocks), yes(r.facts.powerAndTemperature), new_card_test_report_text(r.test),
        r.facts.fanCount, r.facts.fanMinPct, r.facts.fanMaxPct);
    return text;
}

#endif
