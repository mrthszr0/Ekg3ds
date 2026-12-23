#pragma once

#include "../audio/audio.hpp"
#include "../core/cardio_atlas.hpp"
#include "../core/ecg_catalog.hpp"
#include "../core/ecg_engine.hpp"
#include "../core/ecg_models.hpp"
#include "../core/quiz_engine.hpp"
#include "../input/input.hpp"
#include "../storage/storage.hpp"
#include "font.hpp"
#include "primitives.hpp"
#include "theme.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

enum class UiModal : uint8_t {
    None         = 0,
    Settings     = 1,
    GlobalSearch = 2,
    Caliper      = 3
};

enum class LabSubMode : uint8_t {
    ComboEcg = 0,
    BloodP   = 1,
    Tools    = 2
};

enum class QuickToolKind : uint8_t {
    WallMap = 0,
    Axis    = 1,
    Qtc     = 2,
    Compass = 3
};

struct CaliperState {
    CaliperMode mode     = CaliperMode::DualBox;
    int         x1       = 114;
    int         x2       = 194;
    int         y1       = 78;
    int         y2       = 118;
    int         active_h = 0;
};

struct UiContext {
    AppConfig   config{};
    UserStats   stats{};
    InputState  input{};
    std::string storage_root = storage::kDefaultRoot;

    bool        should_exit   = false;
    bool        ptmu_ready    = false;
    bool        dirty_save    = false;
    uint32_t    frame_tick    = 0;
    uint8_t     battery_level = 5;
    bool        charging      = false;
    int         clock_hour    = 12;
    int         clock_min     = 0;

    double      sim_time      = 0.0;
    bool        frozen        = false;
    int         pulse_flash   = 0;
    int64_t     last_sec_tick = 0;

    MainTab     active_tab    = MainTab::Library;
    UiModal     modal         = UiModal::None;
    int         modal_cursor  = 0;
    int         modal_scroll  = 0;

    AtlasGroup  atlas_group   = AtlasGroup::EcgBasics;
    int         atlas_cursor  = 0;
    int         atlas_scroll  = 0;
    bool        atlas_detail  = false;
    int         atlas_pt_scr  = 0;

    int         lib_cat       = -1;
    int         lib_cursor    = 0;
    int         lib_scroll    = 0;
    bool        lib_12lead    = false;
    bool        lib_show_info = false;
    bool        lib_info_mech = false;
    bool        lib_compare   = false;
    int         compare_idx   = 0;
    LeadId      lib_lead      = LeadId::II;
    size_t      active_pat_idx = 0;

    LabSubMode    lab_sub       = LabSubMode::ComboEcg;
    int           lab_cursor    = 0;
    ComboLabState combo_lab{};
    HemoState     hemo{};

    QuickToolKind quick_tool    = QuickToolKind::WallMap;
    int           wall_lead_idx = 1;
    int           axis_i_sign   = 1;
    int           axis_avf_sign = 1;
    int           qtc_qt_ms     = 410;
    int           qtc_bpm       = 72;
    int           compass_tree  = 0;
    int           compass_node  = 0;

    QuizSession   quiz{};
    QuizScope     quiz_scope    = QuizScope::All;
    int           quiz_cursor   = 0;

    CaliperState           caliper{};
    std::string            search_query;
    std::vector<SearchHit> search_hits;

    std::string toast_msg;
    uint32_t    toast_frames = 0;

    void show_toast(const std::string& msg) {
        toast_msg    = msg;
        toast_frames = 110;
    }

    std::vector<size_t> atlas_items_in_group() const {
        std::vector<size_t> out;
        if (atlas_group == AtlasGroup::Drugs) {
            for (size_t i = 0; i < kDrugCount; ++i) out.push_back(i);
            return out;
        }
        for (size_t i = 0; i < kAtlasTopicCount; ++i) {
            if (kAtlasTopics[i].group == atlas_group) out.push_back(i);
        }
        return out;
    }

    const AtlasTopic* current_atlas_topic() const noexcept {
        if (atlas_group == AtlasGroup::Drugs) return nullptr;
        auto items = atlas_items_in_group();
        if (items.empty()) return &kAtlasTopics[0];
        size_t idx = items[static_cast<size_t>(std::clamp(atlas_cursor, 0, static_cast<int>(items.size()) - 1))];
        return &kAtlasTopics[idx];
    }

    const DrugCard* current_drug_card() const noexcept {
        if (atlas_group != AtlasGroup::Drugs) return nullptr;
        size_t idx = static_cast<size_t>(std::clamp(atlas_cursor, 0, static_cast<int>(kDrugCount) - 1));
        return &kDrugCards[idx];
    }

    const EcgPattern& current_display_pattern() const noexcept {
        if (active_tab == MainTab::Atlas) {
            if (const auto* tp = current_atlas_topic()) {
                if (const auto* p = find_pattern_by_id(tp->demo_pattern_id)) return *p;
            }
            return kEcgCatalog[0];
        }
        if (active_tab == MainTab::Quiz && quiz.active) {
            if (const auto* p = find_pattern_by_id(quiz.current.correct_id)) return *p;
        }
        return get_pattern_by_index(active_pat_idx);
    }

    bool current_use_12lead() const noexcept {
        if (modal == UiModal::Caliper) return false;
        if (active_tab == MainTab::Library && lib_compare) return false;
        if (active_tab == MainTab::Atlas) {
            const auto* tp = current_atlas_topic();
            return tp && tp->visual == AtlasVisual::Ecg12Lead;
        }
        if (active_tab == MainTab::Quiz && quiz.active) {
            return quiz.current.force_12lead || lib_12lead;
        }
        if (active_tab == MainTab::Lab) return false;
        return lib_12lead;
    }

    LeadId current_lead() const noexcept {
        if (active_tab == MainTab::Library) return lib_lead;
        if (active_tab == MainTab::Lab && lab_sub == LabSubMode::ComboEcg) {
            return engine::resolve_combo_lab(combo_lab).pat.showcase_lead;
        }
        return current_display_pattern().showcase_lead;
    }
};

namespace app_ui {

inline const char* urgency_name_tr(Urgency u) noexcept {
    if (u == Urgency::Critical) return "ACİL";
    if (u == Urgency::Caution)  return "DİKKAT";
    return "NORMAL";
}

inline Color urgency_color(Urgency u, const ThemeTokens& t) noexcept {
    if (u == Urgency::Critical) return t.danger;
    if (u == Urgency::Caution)  return t.warn;
    return t.ok;
}

inline const char* gain_label(uint8_t g) noexcept {
    if (g == 0) return "5 mm/mV";
    if (g == 2) return "20 mm/mV";
    return "10 mm/mV";
}

void init(UiContext& ctx, const std::string& root_dir);
void shutdown(UiContext& ctx);
void on_suspend(UiContext& ctx);
void update(UiContext& ctx);
void render_top(const UiContext& ctx, int stereo_px = 0);
void render_bottom(const UiContext& ctx);

void persist_if_dirty(UiContext& ctx);
void jump_to_library_pattern(UiContext& ctx, size_t cat_idx);
void update_lab_tab(UiContext& ctx);
void render_lab_tab(const UiContext& ctx, const ThemeTokens& t);

} // namespace app_ui
} // namespace ekg3ds
