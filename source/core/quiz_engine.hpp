#pragma once

#include "cardio_atlas.hpp"
#include "ecg_catalog.hpp"
#include "ecg_models.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

enum class QuizMode : uint8_t {
    Practice  = 0,
    Emergency = 1
};

enum class QuizScope : uint8_t {
    All    = 0,
    Rhythm = 1,
    Lead12 = 2
};

struct QuizQuestion {
    uint16_t                correct_id   = 1;
    std::array<uint16_t, 4> option_ids   = {1, 2, 3, 4};
    int                     correct_slot = 0;
    bool                    force_12lead = false;
};

struct QuizSession {
    QuizMode  mode            = QuizMode::Practice;
    QuizScope scope           = QuizScope::All;
    bool      active          = false;
    bool      finished        = false;
    bool      answered        = false;
    int       picked_slot     = -1;

    int       question_num    = 0;
    int       total_questions = 10;
    uint32_t  score           = 0;
    uint32_t  correct_count   = 0;
    uint32_t  combo           = 0;
    int       lives           = 3;
    int       time_left_sec   = 90;
    uint32_t  rng_state       = 0xC0FFEE17u;

    QuizQuestion          current{};
    std::vector<uint16_t> recent_ids;

    uint32_t next_rand() noexcept {
        uint32_t x = rng_state ? rng_state : 0x12345678u;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rng_state = x;
        return x;
    }

    std::vector<uint16_t> build_pool() const {
        std::vector<uint16_t> pool;
        for (const auto& p : kEcgCatalog) {
            if (mode == QuizMode::Emergency && p.urgency != Urgency::Critical) continue;
            if (scope == QuizScope::Lead12 && !p.prefer_12lead) continue;
            if (scope == QuizScope::Rhythm && p.prefer_12lead) continue;
            pool.push_back(p.id);
        }
        if (pool.empty()) {
            for (const auto& p : kEcgCatalog) pool.push_back(p.id);
        }
        return pool;
    }

    void generate_next_question() {
        auto pool = build_pool();
        std::vector<uint16_t> cands;
        for (uint16_t id : pool) {
            if (std::find(recent_ids.begin(), recent_ids.end(), id) == recent_ids.end()) cands.push_back(id);
        }
        if (cands.empty()) { recent_ids.clear(); cands = pool; }

        uint16_t ans_id = cands[next_rand() % cands.size()];
        recent_ids.push_back(ans_id);
        if (recent_ids.size() > 12) recent_ids.erase(recent_ids.begin());

        const EcgPattern* pat = find_pattern_by_id(ans_id);
        if (!pat) pat = &kEcgCatalog[0];

        QuizQuestion q{};
        q.correct_id   = pat->id;
        q.force_12lead = (scope == QuizScope::Lead12) || pat->prefer_12lead;

        std::vector<uint16_t> opts;
        opts.push_back(pat->id);
        for (int i = 0; i < 3; ++i) {
            uint16_t d = pat->distractors[i];
            if (find_pattern_by_id(d) && std::find(opts.begin(), opts.end(), d) == opts.end()) opts.push_back(d);
        }
        while (opts.size() < 4) {
            uint16_t rnd = kEcgCatalog[next_rand() % kCatalogSize].id;
            if (std::find(opts.begin(), opts.end(), rnd) == opts.end()) opts.push_back(rnd);
        }
        for (int i = 3; i > 0; --i) {
            int j = static_cast<int>(next_rand() % static_cast<uint32_t>(i + 1));
            std::swap(opts[static_cast<size_t>(i)], opts[static_cast<size_t>(j)]);
        }
        for (int i = 0; i < 4; ++i) {
            q.option_ids[static_cast<size_t>(i)] = opts[static_cast<size_t>(i)];
            if (opts[static_cast<size_t>(i)] == pat->id) q.correct_slot = i;
        }

        current     = q;
        answered    = false;
        picked_slot = -1;
        ++question_num;
    }

    void start(QuizMode m, QuizScope sc, uint32_t seed) {
        mode            = m;
        scope           = sc;
        active          = true;
        finished        = false;
        answered        = false;
        picked_slot     = -1;
        question_num    = 0;
        total_questions = (m == QuizMode::Emergency) ? 999 : 10;
        score           = 0;
        correct_count   = 0;
        combo           = 0;
        lives           = 3;
        time_left_sec   = 90;
        rng_state       = seed ? seed : 0xA5A55A5Au;
        recent_ids.clear();
        generate_next_question();
    }

    bool submit(int slot, UserStats& stats) {
        if (!active || finished || answered || slot < 0 || slot > 3) return false;
        answered    = true;
        picked_slot = slot;
        bool ok     = (slot == current.correct_slot);
        stats.record_answer(current.correct_id, ok);

        if (ok) {
            ++correct_count;
            ++combo;
            score += 100u + (combo > 1 ? (combo - 1u) * 25u : 0u);
            if (mode == QuizMode::Emergency && score > stats.best_arcade_score) {
                stats.best_arcade_score = score;
            }
        } else {
            combo = 0;
            if (mode == QuizMode::Emergency) {
                --lives;
                if (lives <= 0) finished = true;
            }
        }
        return ok;
    }

    void advance() {
        if (!active || finished) return;
        if (mode != QuizMode::Emergency && question_num >= total_questions) { finished = true; return; }
        if (mode == QuizMode::Emergency && (lives <= 0 || time_left_sec <= 0)) { finished = true; return; }
        generate_next_question();
    }

    bool tick_emergency_second() noexcept {
        if (!active || finished || mode != QuizMode::Emergency || answered) return false;
        if (time_left_sec > 0) --time_left_sec;
        if (time_left_sec <= 0) { finished = true; return true; }
        return false;
    }
};

enum class SearchKind : uint8_t {
    Ecg   = 0,
    Atlas = 1,
    Drug  = 2
};

struct SearchHit {
    SearchKind  kind  = SearchKind::Ecg;
    size_t      index = 0;
    const char* title = "";
    const char* sub   = "";
};

namespace search {

inline std::string fold_tr(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out.push_back(c == 'I' ? 'i' : static_cast<char>(std::tolower(c)));
        } else if (i + 1 < s.size()) {
            unsigned char n = static_cast<unsigned char>(s[i + 1]);
            if (c == 0xC4 && (n == 0xB0 || n == 0xB1)) { out.push_back('i'); ++i; }
            else if (c == 0xC3 && (n == 0x87 || n == 0xA7)) { out += "\xC3\xA7"; ++i; }
            else if (c == 0xC4 && (n == 0x9E || n == 0x9F)) { out += "\xC4\x9F"; ++i; }
            else if (c == 0xC3 && (n == 0x96 || n == 0xB6)) { out += "\xC3\xB6"; ++i; }
            else if (c == 0xC5 && (n == 0x9E || n == 0x9F)) { out += "\xC5\x9F"; ++i; }
            else if (c == 0xC3 && (n == 0x9C || n == 0xBC)) { out += "\xC3\xBC"; ++i; }
            else { out.push_back(static_cast<char>(c)); }
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    return out;
}

inline std::vector<SearchHit> query_all(const std::string& raw_query) {
    std::vector<SearchHit> hits;
    std::string needle = fold_tr(raw_query);
    while (!needle.empty() && needle.front() == ' ') needle.erase(0, 1);
    while (!needle.empty() && needle.back() == ' ') needle.pop_back();
    if (needle.empty()) return hits;

    for (size_t i = 0; i < kCatalogSize; ++i) {
        const auto& p = kEcgCatalog[i];
        if (fold_tr(p.name_tr).find(needle) != std::string::npos ||
            fold_tr(p.short_code).find(needle) != std::string::npos ||
            fold_tr(p.criteria).find(needle) != std::string::npos ||
            fold_tr(p.mechanism).find(needle) != std::string::npos ||
            fold_tr(category_name_tr(p.category)).find(needle) != std::string::npos) {
            hits.push_back(SearchHit{SearchKind::Ecg, i, p.name_tr, p.criteria});
        }
    }
    for (size_t i = 0; i < kDrugCount; ++i) {
        const auto& d = kDrugCards[i];
        if (fold_tr(d.name).find(needle) != std::string::npos ||
            fold_tr(d.cls).find(needle) != std::string::npos ||
            fold_tr(d.ecg_effect).find(needle) != std::string::npos) {
            hits.push_back(SearchHit{SearchKind::Drug, i, d.name, d.cls});
        }
    }
    for (size_t i = 0; i < kAtlasTopicCount; ++i) {
        const auto& a = kAtlasTopics[i];
        if (fold_tr(a.title).find(needle) != std::string::npos ||
            fold_tr(a.subtitle).find(needle) != std::string::npos ||
            fold_tr(a.badge).find(needle) != std::string::npos) {
            hits.push_back(SearchHit{SearchKind::Atlas, i, a.title, a.subtitle});
        }
    }
    if (hits.size() > 40) hits.resize(40);
    return hits;
}

} // namespace search
} // namespace ekg3ds
