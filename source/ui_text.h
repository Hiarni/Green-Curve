// SPDX-FileCopyrightText: Copyright (c) 2026 aufkrawall
// SPDX-License-Identifier: MIT

#ifndef GREEN_CURVE_UI_TEXT_H
#define GREEN_CURVE_UI_TEXT_H

#include <stddef.h>
#include <string.h>

#include <string>
#include <unordered_map>
#include <vector>

// The program, the service and every log speak English.  A text becomes German
// at the one moment it is shown, so nothing that is compared, stored, logged or
// sent between processes depends on the language.  The table holds the English
// text exactly as the source writes it, including its format codes; a shown
// text is matched against that pattern and its values are carried over.
namespace ui_text {

enum Language { ENGLISH = 0, GERMAN = 1 };

struct Entry { const char* en; const char* de; };

// "auto" follows the system; anything unknown does too.
static inline Language choose(const char* setting, bool systemIsGerman) {
    if (setting && strcmp(setting, "de") == 0) return GERMAN;
    if (setting && strcmp(setting, "en") == 0) return ENGLISH;
    return systemIsGerman ? GERMAN : ENGLISH;
}

// Length of the format code at `p`, 0 for none.  "%%" is a plain percent sign.
static inline size_t code_length(const char* p, char* kind) {
    if (*p != '%' || p[1] == '%') return 0;
    size_t n = 1;
    while (p[n] && strchr("-+#0123456789.*", p[n])) ++n;
    while (p[n] && strchr("hlzjtIL", p[n])) ++n;
    if (!p[n] || !strchr("diuxXcsSfgeEGp", p[n])) return 0;
    *kind = p[n];
    return n + 1;
}

static inline bool fits_code(char kind, const std::string& value) {
    if (kind == 's' || kind == 'S') return true;
    if (value.empty()) return false;
    if (kind == 'c') return value.size() == 1;
    const char* allowed = kind == 'x' || kind == 'X' || kind == 'p'
        ? "0123456789abcdefABCDEFx" : "0123456789+-. e";
    return value.find_first_not_of(allowed) == std::string::npos;
}

static inline bool match(const char* pattern, const std::string& text, std::vector<std::string>* values) {
    values->clear();
    size_t at = 0;
    char open = 0;  // the format code that waits for the next fixed part
    for (const char* p = pattern;;) {
        std::string fixed;
        char kind = 0;
        size_t code = 0;
        while (*p && (code = code_length(p, &kind)) == 0) {
            fixed += *p;
            p += *p == '%' && p[1] == '%' ? 2 : 1;
        }
        const bool last = *p == 0;
        if (open) {
            // Two codes side by side cannot be told apart.
            if (fixed.empty() && !last) return false;
            size_t end = last && fixed.empty() ? text.size()
                : last ? (text.size() >= at + fixed.size() ? text.size() - fixed.size() : std::string::npos)
                : text.find(fixed, at);
            if (end == std::string::npos || text.compare(end, fixed.size(), fixed) != 0) return false;
            values->push_back(text.substr(at, end - at));
            if (!fits_code(open, values->back())) return false;
            at = end + fixed.size();
        } else {
            if (text.compare(at, fixed.size(), fixed) != 0) return false;
            at += fixed.size();
        }
        if (last) return at == text.size();
        open = kind;
        p += code;
    }
}

template <class Text>
inline Text menu_escape(Text text) {
    for (size_t at = text.find('&'); at != Text::npos; at = text.find('&', at + 2)) text.insert(at, 1, '&');
    return text;
}

class Translator {
public:
    Translator(const Entry* entries, size_t count) : entries_(entries), count_(count) {}
    void set(Language language) { language_ = language; shown_.clear(); }
    Language language() const { return language_; }
    // Words of the user, never translated.
    void keep(const std::vector<std::string>& words) { kept_ = words; shown_.clear(); }

    std::string operator()(const std::string& text) const {
        if (language_ == ENGLISH || text.find_first_of(kLetters) == std::string::npos) return text;
        const auto known = shown_.find(text);
        if (known != shown_.end()) return known->second;
        if (shown_.size() >= 512) shown_.clear();  // changing numbers would let it grow
        return shown_[text] = translate(text, 0);
    }

private:
    static constexpr const char* kLetters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static constexpr int kMaxDepth = 6;

    // A text put together from several: line by line, then part by part.
    std::string translate(const std::string& text, int depth) const {
        std::string out;
        for (const std::string& word : kept_) if (!word.empty() && word == text) return text;
        if (depth > kMaxDepth) return text;
        if (whole(text, &out, depth, true)) return out;
        if (text.find(". ") != std::string::npos && text.find_first_of("\r\n|") == std::string::npos)
            for (size_t cut = text.rfind(". "); cut != std::string::npos; cut = cut ? text.rfind(". ", cut - 1) : std::string::npos)
                if (whole(text.substr(0, cut + 1), &out, depth, true)) return out + " " + translate(text.substr(cut + 2), depth);
        if (whole(text, &out, depth)) return out;
        for (const char* mark : { " ", "[x] ", "[ ] " })
            if (text.compare(0, strlen(mark), mark) == 0) return mark + translate(text.substr(strlen(mark)), depth);
        if (!text.empty() && text.back() == ' ') return translate(text.substr(0, text.size() - 1), depth) + " ";
        for (const char* separator : { "\r\n", "\n", "  |  ", " | ", "  \xE2\x80\xA2  ", " \xE2\x80\xA2 " }) {
            const size_t cut = text.find(separator);
            if (cut == std::string::npos) continue;
            const size_t next = cut + strlen(separator);
            return (cut ? translate(text.substr(0, cut), depth) : std::string()) + separator +
                (next < text.size() ? translate(text.substr(next), depth) : std::string());
        }
        // Sentences: the longest known beginning first.
        for (size_t cut = text.rfind(". "); cut != std::string::npos; cut = cut ? text.rfind(". ", cut - 1) : std::string::npos)
            if (whole(text.substr(0, cut + 1), &out, depth)) return out + " " + translate(text.substr(cut + 2), depth);
        const size_t first = text.find(". ");
        if (first != std::string::npos) return text.substr(0, first + 2) + translate(text.substr(first + 2), depth);
        const size_t comma = text.find(", ");
        std::string rest;
        if (comma != std::string::npos && list(text, &out, depth)) return out;
        // "Quiet: flat at 2700 MHz": a name of the user before known words.
        const size_t colon = text.find(": ");
        if (colon != std::string::npos && list(text.substr(colon + 2), &rest, depth))
            return text.substr(0, colon + 2) + rest;
        return text;
    }

    // "a, b, c", only when every part is known.
    bool list(const std::string& text, std::string* out, int depth) const {
        if (whole(text, out, depth)) return true;
        const size_t comma = text.find(", ");
        std::string first, rest;
        if (comma == std::string::npos || !whole(text.substr(0, comma), &first, depth) ||
            !list(text.substr(comma + 2), &rest, depth)) return false;
        *out = first + ", " + rest;
        return true;
    }

    // "%.0s" in the German line leaves out an English plural ending.  Anything
    // else there means the pattern took more text than it should.
    static bool drops_only_endings(const char* german, const std::vector<std::string>& values) {
        size_t used = 0;
        char kind = 0;
        for (const char* p = german; *p;) {
            const size_t code = code_length(p, &kind);
            if (code && used < values.size() && p[1] == '.' && p[2] == '0' && (values[used].size() > 3 ||
                    values[used].find_first_not_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos)) return false;
            used += code != 0;
            p += code ? code : *p == '%' && p[1] == '%' ? 2 : 1;
        }
        return true;
    }

    // A value that holds a whole sentence more is a pattern stretched too far.
    bool whole(const std::string& text, std::string* out, int depth, bool oneSentence = false) const {
        for (size_t i = 0; i < count_; ++i)
            if (text == entries_[i].en) { *out = entries_[i].de; return true; }
        // Of all that fit, the one with the most fixed words: "must be %s" also
        // fits "must be between ...", but says less.
        std::vector<std::string> values, found;
        size_t best = count_, words = 0;
        for (size_t i = 0; i < count_; ++i) {
            if (!strchr(entries_[i].en, '%') || !match(entries_[i].en, text, &found)) continue;
            size_t carried = 0;
            bool sentences = false, lines = false;
            for (const std::string& value : found) {
                carried += value.size();
                sentences = sentences || value.find(". ") != std::string::npos;
                lines = lines || value.find('\n') != std::string::npos;
            }
            if (lines) continue;  // each line is matched on its own
            if (!drops_only_endings(entries_[i].de, found)) continue;
            if ((oneSentence && sentences) || (best != count_ && text.size() - carried <= words)) continue;
            best = i;
            words = text.size() - carried;
            values = found;
        }
        if (best == count_) return false;
        out->clear();
        size_t used = 0;
        char kind = 0;
        for (const char* p = entries_[best].de; *p;) {
            const size_t code = code_length(p, &kind);
            if (!code) { *out += *p; p += *p == '%' && p[1] == '%' ? 2 : 1; continue; }
            const bool drop = p[1] == '.' && p[2] == '0';  // "%.0s": an English plural s
            if (used < values.size() && !drop && !values[used].empty()) *out += translate(values[used], depth + 1);
            ++used;
            p += code;
        }
        return true;
    }

    const Entry* entries_;
    size_t count_;
    Language language_ = ENGLISH;
    std::vector<std::string> kept_;
    mutable std::unordered_map<std::string, std::string> shown_;
};

}  // namespace ui_text

#endif // GREEN_CURVE_UI_TEXT_H
