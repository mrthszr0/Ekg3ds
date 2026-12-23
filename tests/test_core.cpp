#include "core/cardio_atlas.hpp"
#include "core/ecg_catalog.hpp"
#include "core/ecg_engine.hpp"
#include "core/ecg_models.hpp"
#include "core/quiz_engine.hpp"
#include "storage/storage.hpp"
#include "ui/theme.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_set>

using namespace ekg3ds;

static int g_tests = 0;

#define RUN_TEST(fn) do { \
    fn(); \
    ++g_tests; \
    std::printf("[PASS] %s\n", #fn); \
} while (0)

static void test_catalog_72_and_atlas_integrity() {
    assert(kCatalogSize == 72);
    std::unordered_set<uint16_t> seen_ids;
    int cat_counts[kCategoryCount] = {};

    for (const auto& p : kEcgCatalog) {
        assert(p.id != 0 && seen_ids.insert(p.id).second);
        assert(p.name_tr && p.name_tr[0] != '\0');
        assert(p.criteria && p.criteria[0] != '\0');
        assert(p.clue && p.clue[0] != '\0');
        assert(p.action && p.action[0] != '\0');
        assert(p.mechanism && p.mechanism[0] != '\0');
        assert(p.causes && p.causes[0] != '\0');
        assert(p.differential && p.differential[0] != '\0');
        ++cat_counts[static_cast<int>(p.category)];
        for (int i = 0; i < 3; ++i) {
            assert(p.distractors[i] != p.id);
            assert(find_pattern_by_id(p.distractors[i]) != nullptr);
        }
    }
    for (int c = 0; c < kCategoryCount; ++c) assert(cat_counts[c] >= 4);

    assert(kComparePairCount == 8);
    for (const auto& cp : kComparePairs) {
        assert(find_pattern_by_id(cp.id_a) != nullptr && find_pattern_by_id(cp.id_b) != nullptr);
    }

    assert(kAtlasTopicCount == 22 && kDrugCount == 16 && kDecisionTreeCount == 4);
    for (const auto& tp : kAtlasTopics) {
        assert(tp.point_count >= 5 && tp.point_count <= 6);
        assert(find_pattern_by_id(tp.demo_pattern_id) != nullptr);
    }
    for (const auto& lw : kLeadWallMap) {
        assert(find_pattern_by_id(lw.sample_mi_id) != nullptr);
    }
}

static void test_12lead_physics_wiggers_and_action_potential() {
    const EcgPattern& nsr = *find_pattern_by_id(1);
    const EcgPattern& inf = *find_pattern_by_id(35);
    const EcgPattern& tca = *find_pattern_by_id(67);

    double peak_ii = -10.0, min_avr = 10.0;
    for (int i = 0; i < 200; ++i) {
        double t = 0.20 + i * 0.002;
        peak_ii = std::max(peak_ii, engine::sample_mv(nsr, LeadId::II, t));
        min_avr = std::min(min_avr, engine::sample_mv(nsr, LeadId::aVR, t));
    }
    assert(peak_ii > 0.75 && min_avr < -0.55);

    auto g_ii  = engine::compute_lead_gains(inf, LeadId::II);
    auto g_avl = engine::compute_lead_gains(inf, LeadId::aVL);
    assert(g_ii.st_mv > 0.20 && g_avl.st_mv < -0.15);

    auto g_tca_avr = engine::compute_lead_gains(tca, LeadId::aVR);
    assert(g_tca_avr.r_gain > 0.75);

    for (const auto& pat : kEcgCatalog) {
        for (int ld = 0; ld < kLeadCount; ++ld) {
            for (int s = 0; s < 15; ++s) {
                double v = engine::sample_mv(pat, static_cast<LeadId>(ld), 0.12 * s);
                assert(std::isfinite(v) && std::abs(v) < 8.0);
            }
        }
    }

    double lv_max = 0.0, ao_min = 300.0, ao_max = 0.0;
    for (int i = 0; i < 100; ++i) {
        double ts = 0.35 + i * 0.01;
        lv_max = std::max(lv_max, engine::sample_wiggers_lv_mmhg(ts, 72.0));
        double ao = engine::sample_wiggers_aorta_mmhg(ts, 72.0, 120.0, 80.0);
        ao_min = std::min(ao_min, ao);
        ao_max = std::max(ao_max, ao);
    }
    assert(lv_max > 110.0 && lv_max < 130.0);
    assert(ao_max > 115.0 && ao_min >= 75.0 && ao_min <= 86.0);
}

static void test_combo_lab_drugs_and_hemodynamics() {
    ComboLabState cl{};
    cl.base_rhythm = LabBaseRhythm::Svt;
    cl.drug        = LabDrug::Adenosine;
    ResolvedLab r1 = engine::resolve_combo_lab(cl);
    assert(r1.pat.rhythm == RhythmMode::Regular && r1.pat.bpm < 100);

    cl = ComboLabState{};
    cl.base_rhythm = LabBaseRhythm::Wpw;
    cl.drug        = LabDrug::Verapamil;
    ResolvedLab r2 = engine::resolve_combo_lab(cl);
    assert(r2.alert_level == Urgency::Critical && r2.pat.rhythm == RhythmMode::AfibWpw);

    cl = ComboLabState{};
    cl.second_cond = LabSecondCond::HypoK;
    cl.drug        = LabDrug::Digoxin;
    ResolvedLab r3 = engine::resolve_combo_lab(cl);
    assert(r3.alert_level == Urgency::Critical && r3.pat.rhythm == RhythmMode::PvcBigeminy);

    cl = ComboLabState{};
    cl.second_cond = LabSecondCond::HyperK;
    cl.potassium   = 6.8f;
    ResolvedLab r4_before = engine::resolve_combo_lab(cl);
    cl.drug = LabDrug::CaGluconate;
    ResolvedLab r4_after  = engine::resolve_combo_lab(cl);
    assert(r4_after.pat.qrs_ms < r4_before.pat.qrs_ms);

    for (int i = 0; i < 100; ++i) {
        double ap = engine::sample_action_potential(0.35 + i * 0.01, r1);
        assert(ap >= -100.0 && ap <= 35.0);
    }

    HemoState hs{};
    engine::apply_hemo_preset(hs, HemoPreset::Normal);
    HemoMetrics hm0 = engine::compute_hemodynamics(hs);
    assert(hm0.sbp >= 105 && hm0.sbp <= 135 && hm0.map >= 75 && hm0.map <= 105);

    engine::apply_hemo_preset(hs, HemoPreset::SepticShock);
    HemoMetrics hm_sep = engine::compute_hemodynamics(hs);
    assert(hm_sep.map < 65 && hm_sep.svr_dyn < 550 && hm_sep.urgency == Urgency::Critical);
    hs.drug = HemoDrug::Norepinephrine;
    HemoMetrics hm_ne = engine::compute_hemodynamics(hs);
    assert(hm_ne.map > hm_sep.map && hm_ne.svr_dyn > hm_sep.svr_dyn);

    engine::apply_hemo_preset(hs, HemoPreset::RvInfarct);
    hs.drug = HemoDrug::Nitroglycerin;
    HemoMetrics hm_rv = engine::compute_hemodynamics(hs);
    assert(hm_rv.urgency == Urgency::Critical && hm_rv.map < 65);
}

static void test_8_themes_quiz_search_and_storage() {
    assert(kThemeCount == 8 && kGridModeCount == 3);
    for (uint8_t m = 0; m < kThemeCount; ++m) {
        ThemeTokens tok = theme::make_tokens(static_cast<ThemeMode>(m));
        assert(tok.bg != tok.text_primary && tok.ecg_bg != tok.ecg_trace);
    }

    UserStats stats{};
    QuizSession qz{};
    qz.start(QuizMode::Practice, QuizScope::Lead12, 42u);
    assert(qz.active && qz.current.force_12lead && qz.submit(qz.current.correct_slot, stats));
    qz.start(QuizMode::Emergency, QuizScope::All, 77u);
    assert(find_pattern_by_id(qz.current.correct_id)->urgency == Urgency::Critical);

    auto s1 = search::query_all("sgarbossa");
    assert(!s1.empty() && s1[0].kind == SearchKind::Ecg);
    auto s2 = search::query_all("amiodaron");
    assert(!s2.empty() && s2[0].kind == SearchKind::Drug);
    auto s3 = search::query_all("wiggers");
    assert(!s3.empty() && s3[0].kind == SearchKind::Atlas);

    std::string root = "/tmp/ekg3ds_v2_test_sd";
    AppConfig cfg{};
    cfg.theme     = ThemeMode::ThermalOrange;
    cfg.grid_mode = GridMode::Major5mm;
    stats.toggle_favorite(62);
    assert(storage::save_all(cfg, stats, root));

    AppConfig lcfg{};
    UserStats lst{};
    assert(storage::load_all(lcfg, lst, root));
    assert(lcfg.theme == ThemeMode::ThermalOrange && lcfg.grid_mode == GridMode::Major5mm && lst.is_favorite(62));
}

int main() {
    RUN_TEST(test_catalog_72_and_atlas_integrity);
    RUN_TEST(test_12lead_physics_wiggers_and_action_potential);
    RUN_TEST(test_combo_lab_drugs_and_hemodynamics);
    RUN_TEST(test_8_themes_quiz_search_and_storage);
    std::printf("All %d EKG3DS v2.0 complete cardiology + 72 ECG + combo lab + BP + quiz unit tests passed.\n", g_tests);
    return 0;
}
