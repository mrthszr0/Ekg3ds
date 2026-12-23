#include "app_ui.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#ifdef __3DS__
#include <3ds.h>
#else
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_DRIGHT (1u << 4)
#define KEY_DLEFT  (1u << 5)
#define KEY_DUP    (1u << 6)
#define KEY_DDOWN  (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)
#define KEY_X      (1u << 10)
#define KEY_Y      (1u << 11)
#endif

namespace ekg3ds {
namespace app_ui {

void update_lab_tab(UiContext& ctx) {
    const InputState& in = ctx.input;

    if (in.touch_up) {
        if (Rect{8,   30, 98, 20}.contains(in.last_tx, in.last_ty)) { ctx.lab_sub = LabSubMode::ComboEcg; ctx.lab_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (Rect{111, 30, 98, 20}.contains(in.last_tx, in.last_ty)) { ctx.lab_sub = LabSubMode::BloodP;   ctx.lab_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (Rect{214, 30, 98, 20}.contains(in.last_tx, in.last_ty)) { ctx.lab_sub = LabSubMode::Tools;    ctx.lab_cursor = 0; audio::play_tick(ctx.config.sound_enabled); return; }
    }

    if (ctx.lab_sub == LabSubMode::ComboEcg) {
        constexpr int kRows = 6;
        if (in.down & KEY_X) {
            ctx.combo_lab = ComboLabState{};
            ctx.show_toast("Lab normale sıfırlandı.");
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (in.down & KEY_L) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DDOWN) { ctx.lab_cursor = (ctx.lab_cursor + 1) % kRows; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DUP)   { ctx.lab_cursor = (ctx.lab_cursor + kRows - 1) % kRows; audio::play_tick(ctx.config.sound_enabled); }

        int dir = (in.repeat & KEY_DRIGHT) ? 1 : ((in.repeat & KEY_DLEFT) ? -1 : ((in.down & KEY_A) ? 1 : 0));
        if (in.touch_up) {
            for (int i = 0; i < kRows; ++i) {
                int y = 54 + i * 24;
                if (Rect{124, y + 2, 26, 18}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; dir = -1; break; }
                if (Rect{282, y + 2, 26, 18}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; dir =  1; break; }
                if (Rect{8,   y,     304, 22}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; dir = (i == 5 ? 1 : 0); audio::play_tick(ctx.config.sound_enabled); break; }
            }
        }
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            auto& cl = ctx.combo_lab;
            if (ctx.lab_cursor == 0) {
                cl.base_rhythm = static_cast<LabBaseRhythm>((static_cast<int>(cl.base_rhythm) + dir + kLabRhythmCount) % kLabRhythmCount);
            } else if (ctx.lab_cursor == 1) {
                cl.second_cond = static_cast<LabSecondCond>((static_cast<int>(cl.second_cond) + dir + kLabCondCount) % kLabCondCount);
                if (cl.second_cond == LabSecondCond::HyperK) cl.potassium = 6.8f;
                else if (cl.second_cond == LabSecondCond::HypoK) cl.potassium = 2.7f;
                else cl.potassium = 4.2f;
            } else if (ctx.lab_cursor == 2) {
                cl.drug = static_cast<LabDrug>((static_cast<int>(cl.drug) + dir + kLabDrugCount) % kLabDrugCount);
            } else if (ctx.lab_cursor == 3) {
                cl.potassium = std::clamp(cl.potassium + dir * 0.3f, 2.5f, 8.0f);
            } else if (ctx.lab_cursor == 4) {
                cl.st_offset_mv = std::clamp(cl.st_offset_mv + dir * 0.05f, -0.25f, 0.35f);
            } else if (ctx.lab_cursor == 5) {
                cl.show_ap = !cl.show_ap;
            }
        }
        return;
    }

    if (ctx.lab_sub == LabSubMode::BloodP) {
        constexpr int kRows = 6;
        if (in.down & KEY_X) {
            engine::apply_hemo_preset(ctx.hemo, HemoPreset::Normal);
            ctx.show_toast("Normal hemodinamiye sıfırlandı.");
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (in.repeat & KEY_DDOWN) { ctx.lab_cursor = (ctx.lab_cursor + 1) % kRows; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DUP)   { ctx.lab_cursor = (ctx.lab_cursor + kRows - 1) % kRows; audio::play_tick(ctx.config.sound_enabled); }

        int dir = (in.repeat & KEY_DRIGHT) ? 1 : ((in.repeat & KEY_DLEFT) ? -1 : ((in.down & KEY_A) ? 1 : 0));
        if (in.touch_up) {
            for (int i = 0; i < kRows; ++i) {
                int y = 54 + i * 24;
                if (Rect{124, y + 2, 26, 18}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; dir = -1; break; }
                if (Rect{282, y + 2, 26, 18}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; dir =  1; break; }
                if (Rect{8,   y,     304, 22}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = i; audio::play_tick(ctx.config.sound_enabled); break; }
            }
        }
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            auto& h = ctx.hemo;
            if (ctx.lab_cursor == 0) {
                int nxt = (static_cast<int>(h.preset) + dir + kHemoPresetCount) % kHemoPresetCount;
                engine::apply_hemo_preset(h, static_cast<HemoPreset>(nxt));
            } else if (ctx.lab_cursor == 1) {
                h.drug = static_cast<HemoDrug>((static_cast<int>(h.drug) + dir + kHemoDrugCount) % kHemoDrugCount);
            } else if (ctx.lab_cursor == 2) {
                h.preload_pct = std::clamp(h.preload_pct + dir * 10, 40, 160);
            } else if (ctx.lab_cursor == 3) {
                h.contract_pct = std::clamp(h.contract_pct + dir * 10, 35, 160);
            } else if (ctx.lab_cursor == 4) {
                h.svr_pct = std::clamp(h.svr_pct + dir * 10, 35, 200);
            } else if (ctx.lab_cursor == 5) {
                h.hr_bpm = std::clamp(h.hr_bpm + dir * 5, 40, 160);
            }
        }
        return;
    }

    if (in.touch_up) {
        for (int k = 0; k < 4; ++k) {
            if (Rect{8 + k * 77, 54, 73, 18}.contains(in.last_tx, in.last_ty)) {
                ctx.quick_tool = static_cast<QuickToolKind>(k);
                ctx.lab_cursor = 0;
                audio::play_tick(ctx.config.sound_enabled);
                return;
            }
        }
    }

    if (ctx.quick_tool == QuickToolKind::WallMap) {
        if (in.repeat & KEY_DLEFT)  { ctx.wall_lead_idx = (ctx.wall_lead_idx + 11) % 12; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DRIGHT) { ctx.wall_lead_idx = (ctx.wall_lead_idx + 1)  % 12; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_A) {
            uint16_t pid = kLeadWallMap[static_cast<size_t>(ctx.wall_lead_idx) % 12u].sample_mi_id;
            jump_to_library_pattern(ctx, static_cast<size_t>(find_pattern_index(pid)));
            audio::play_confirm(ctx.config.sound_enabled);
            return;
        }
        if (in.touch_up) {
            for (int i = 0; i < 12; ++i) {
                int lx = 8 + (i % 6) * 51;
                int ly = 80 + (i / 6) * 34;
                if (Rect{lx, ly, 49, 28}.contains(in.last_tx, in.last_ty)) { ctx.wall_lead_idx = i; audio::play_tick(ctx.config.sound_enabled); return; }
            }
            if (Rect{48, 158, 224, 30}.contains(in.last_tx, in.last_ty)) {
                uint16_t pid = kLeadWallMap[static_cast<size_t>(ctx.wall_lead_idx) % 12u].sample_mi_id;
                jump_to_library_pattern(ctx, static_cast<size_t>(find_pattern_index(pid)));
                audio::play_confirm(ctx.config.sound_enabled);
            }
        }
        return;
    }

    if (ctx.quick_tool == QuickToolKind::Axis) {
        if (in.down & KEY_DLEFT)  { ctx.axis_i_sign   = (ctx.axis_i_sign   <= -1) ? 1 : ctx.axis_i_sign - 1;   audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_DRIGHT) { ctx.axis_i_sign   = (ctx.axis_i_sign   >=  1) ? -1 : ctx.axis_i_sign + 1;  audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_DUP)    { ctx.axis_avf_sign = (ctx.axis_avf_sign >=  1) ? -1 : ctx.axis_avf_sign + 1; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_DDOWN)  { ctx.axis_avf_sign = (ctx.axis_avf_sign <= -1) ? 1 : ctx.axis_avf_sign - 1;  audio::play_tick(ctx.config.sound_enabled); }
        if (in.touch_up) {
            for (int k = 0; k < 3; ++k) {
                int bx = 104 + k * 70;
                if (Rect{bx, 86,  66, 34}.contains(in.last_tx, in.last_ty)) { ctx.axis_i_sign   = k - 1; audio::play_tick(ctx.config.sound_enabled); }
                if (Rect{bx, 130, 66, 34}.contains(in.last_tx, in.last_ty)) { ctx.axis_avf_sign = k - 1; audio::play_tick(ctx.config.sound_enabled); }
            }
        }
        return;
    }

    if (ctx.quick_tool == QuickToolKind::Qtc) {
        if (in.repeat & (KEY_DUP | KEY_DDOWN)) { ctx.lab_cursor = 1 - ctx.lab_cursor; audio::play_tick(ctx.config.sound_enabled); }
        int dir = (in.repeat & KEY_DRIGHT) ? 1 : ((in.repeat & KEY_DLEFT) ? -1 : 0);
        if (in.touch_up) {
            if (Rect{130, 84,  36, 26}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = 0; dir = -1; }
            if (Rect{262, 84,  36, 26}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = 0; dir =  1; }
            if (Rect{130, 124, 36, 26}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = 1; dir = -1; }
            if (Rect{262, 124, 36, 26}.contains(in.last_tx, in.last_ty)) { ctx.lab_cursor = 1; dir =  1; }
            if (Rect{12,  164, 96, 26}.contains(in.last_tx, in.last_ty)) { ctx.qtc_qt_ms = 390; ctx.qtc_bpm = 72; audio::play_tick(ctx.config.sound_enabled); }
            if (Rect{112, 164, 96, 26}.contains(in.last_tx, in.last_ty)) { ctx.qtc_qt_ms = 430; ctx.qtc_bpm = 80; audio::play_tick(ctx.config.sound_enabled); }
            if (Rect{212, 164, 96, 26}.contains(in.last_tx, in.last_ty)) { ctx.qtc_qt_ms = 490; ctx.qtc_bpm = 85; audio::play_tick(ctx.config.sound_enabled); }
        }
        if (dir != 0) {
            audio::play_tick(ctx.config.sound_enabled);
            if (ctx.lab_cursor == 0) ctx.qtc_qt_ms = std::clamp(ctx.qtc_qt_ms + dir * 10, 280, 620);
            else                     ctx.qtc_bpm   = std::clamp(ctx.qtc_bpm   + dir * 2,  35,  180);
        }
        return;
    }

    const auto& tree = kDecisionTrees[static_cast<size_t>(ctx.compass_tree) % kDecisionTreeCount];
    if (in.down & KEY_DLEFT)  { ctx.compass_tree = (ctx.compass_tree + 3) % 4; ctx.compass_node = 0; audio::play_tick(ctx.config.sound_enabled); return; }
    if (in.down & KEY_DRIGHT) { ctx.compass_tree = (ctx.compass_tree + 1) % 4; ctx.compass_node = 0; audio::play_tick(ctx.config.sound_enabled); return; }
    if (in.down & KEY_B)      { ctx.compass_node = 0; audio::play_tick(ctx.config.sound_enabled); return; }

    if (ctx.compass_node >= 0) {
        if (in.down & KEY_A) { ctx.compass_node = tree.nodes[ctx.compass_node].yes_next; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_Y) { ctx.compass_node = tree.nodes[ctx.compass_node].no_next;  audio::play_tick(ctx.config.sound_enabled); return; }
    } else if (in.down & KEY_A) {
        int ridx = std::clamp(-1 - ctx.compass_node, 0, 4);
        jump_to_library_pattern(ctx, static_cast<size_t>(find_pattern_index(tree.results[ridx].pattern_id)));
        audio::play_confirm(ctx.config.sound_enabled);
        return;
    }

    if (in.touch_up) {
        if (Rect{8, 78, 304, 22}.contains(in.last_tx, in.last_ty)) {
            ctx.compass_tree = (ctx.compass_tree + 1) % 4; ctx.compass_node = 0;
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (ctx.compass_node >= 0) {
            if (Rect{14,  156, 140, 34}.contains(in.last_tx, in.last_ty)) { ctx.compass_node = tree.nodes[ctx.compass_node].yes_next; audio::play_confirm(ctx.config.sound_enabled); }
            if (Rect{166, 156, 140, 34}.contains(in.last_tx, in.last_ty)) { ctx.compass_node = tree.nodes[ctx.compass_node].no_next;  audio::play_tick(ctx.config.sound_enabled); }
        } else {
            int ridx = std::clamp(-1 - ctx.compass_node, 0, 4);
            if (Rect{14,  156, 174, 34}.contains(in.last_tx, in.last_ty)) {
                jump_to_library_pattern(ctx, static_cast<size_t>(find_pattern_index(tree.results[ridx].pattern_id)));
                audio::play_confirm(ctx.config.sound_enabled);
            }
            if (Rect{196, 156, 110, 34}.contains(in.last_tx, in.last_ty)) { ctx.compass_node = 0; audio::play_tick(ctx.config.sound_enabled); }
        }
    }
}

void render_lab_tab(const UiContext& ctx, const ThemeTokens& t) {
    bool m0 = (ctx.lab_sub == LabSubMode::ComboEcg);
    bool m1 = (ctx.lab_sub == LabSubMode::BloodP);
    bool m2 = (ctx.lab_sub == LabSubMode::Tools);
    Color ink = theme::ink_on_accent(t.mode);

    ui::draw_card(8,   30, 98, 20, m0 ? t.accent : t.border, m0 ? t.accent : t.surface, t.bg);
    ui::draw_card(111, 30, 98, 20, m1 ? t.accent : t.border, m1 ? t.accent : t.surface, t.bg);
    ui::draw_card(214, 30, 98, 20, m2 ? t.accent : t.border, m2 ? t.accent : t.surface, t.bg);
    font::draw_line("EKG + İlaç", 57.0f,  34.0f, 0.56f, m0, m0 ? ink : t.text_secondary, font::Align::Center, 92.0f);
    font::draw_line("Tansiyon",   160.0f, 34.0f, 0.56f, m1, m1 ? ink : t.text_secondary, font::Align::Center, 92.0f);
    font::draw_line("Araçlar",    263.0f, 34.0f, 0.56f, m2, m2 ? ink : t.text_secondary, font::Align::Center, 92.0f);

    auto draw_stepper = [&](int row, const char* lbl, const char* val, Color vclr) {
        int y = 54 + row * 24;
        bool sel = (ctx.lab_cursor == row);
        ui::draw_card(8, y, 304, 22, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        font::draw_line(lbl, 16.0f, static_cast<float>(y + 4), 0.54f, sel, t.text_primary, font::Align::Left, 104.0f);
        ui::draw_card(124, y + 2, 26, 18, t.border, t.bg, sel ? t.surface_alt : t.surface);
        font::draw_line("-", 137.0f, static_cast<float>(y + 3), 0.66f, true, t.text_primary, font::Align::Center, 20.0f);
        font::draw_line(val, 216.0f, static_cast<float>(y + 4), 0.54f, true, vclr, font::Align::Center, 126.0f);
        ui::draw_card(282, y + 2, 26, 18, t.accent, t.accent, sel ? t.surface_alt : t.surface);
        font::draw_line("+", 295.0f, static_cast<float>(y + 3), 0.66f, true, ink, font::Align::Center, 20.0f);
    };

    if (m0) {
        const auto& cl = ctx.combo_lab;
        char kbuf[24], stbuf[24];
        std::snprintf(kbuf,  sizeof(kbuf),  "%.1f mEq/L", static_cast<double>(cl.potassium));
        std::snprintf(stbuf, sizeof(stbuf), "%+.2f mV",   static_cast<double>(cl.st_offset_mv));
        draw_stepper(0, "1. Ritim",      engine::lab_rhythm_name(cl.base_rhythm), t.accent);
        draw_stepper(1, "2. Ek Durum",   engine::lab_cond_name(cl.second_cond),   cl.second_cond != LabSecondCond::None ? t.warn : t.text_secondary);
        draw_stepper(2, "3. İlaç",       engine::lab_drug_name(cl.drug),          cl.drug != LabDrug::None ? t.ok : t.text_secondary);
        draw_stepper(3, "Potasyum (K+)", kbuf,  (cl.potassium >= 5.6f || cl.potassium <= 3.3f) ? t.danger : t.accent);
        draw_stepper(4, "ST Kayması",    stbuf, std::abs(cl.st_offset_mv) >= 0.14f ? t.danger : t.text_secondary);
        draw_stepper(5, "Aksiyon Pot.",  cl.show_ap ? "Göster (Faz 0-4)" : "Sadece EKG", cl.show_ap ? t.ecg_trace_b : t.text_muted);
        font::draw_line("Durum + İlaç birleştir  ·  X: Sıfırla  ·  L: Dondur", 160.0f, 198.0f, 0.48f, false, t.text_muted, font::Align::Center, 308.0f);
        return;
    }

    if (m1) {
        const auto& h = ctx.hemo;
        char b2[20], b3[20], b4[20], b5[20];
        std::snprintf(b2, sizeof(b2), "%%%d", h.preload_pct);
        std::snprintf(b3, sizeof(b3), "%%%d", h.contract_pct);
        std::snprintf(b4, sizeof(b4), "%%%d", h.svr_pct);
        std::snprintf(b5, sizeof(b5), "%d /dk", h.hr_bpm);
        draw_stepper(0, "Senaryo",       engine::hemo_preset_name(h.preset), t.warn);
        draw_stepper(1, "İlaç / Sıvı",   engine::hemo_drug_name(h.drug),     h.drug != HemoDrug::None ? t.ok : t.text_secondary);
        draw_stepper(2, "Önyük (Pre.)",  b2, t.accent);
        draw_stepper(3, "Kontraktilite", b3, t.accent);
        draw_stepper(4, "Ardyük (SVR)",  b4, t.ecg_trace_b);
        draw_stepper(5, "Kalp Hızı",     b5, t.ok);
        font::draw_line("BP = CO × SVR · Senaryo + İlaç etkisini canlı gör · X: Sıfırla", 160.0f, 198.0f, 0.47f, false, t.text_muted, font::Align::Center, 308.0f);
        return;
    }

    static constexpr const char* kQT[4] = {"Duvar", "Aks Çarkı", "QTc", "Pusula"};
    for (int k = 0; k < 4; ++k) {
        bool act = (static_cast<int>(ctx.quick_tool) == k);
        ui::draw_card(8 + k * 77, 54, 73, 18, act ? t.accent : t.border, act ? t.accent_subtle : t.surface, t.bg);
        font::draw_line(kQT[k], static_cast<float>(8 + k * 77 + 36), 57.0f, 0.50f, act, act ? t.accent : t.text_secondary, font::Align::Center, 68.0f);
    }

    if (ctx.quick_tool == QuickToolKind::WallMap) {
        for (int i = 0; i < 12; ++i) {
            int lx = 8 + (i % 6) * 51;
            int ly = 80 + (i / 6) * 34;
            bool act = (ctx.wall_lead_idx == i);
            ui::draw_card(lx, ly, 49, 28, act ? t.accent : t.border, act ? t.accent : t.surface, t.bg);
            font::draw_line(lead_name(static_cast<LeadId>(i)), static_cast<float>(lx + 24), static_cast<float>(ly + 7),
                            0.58f, act, act ? ink : t.text_primary, font::Align::Center, 44.0f);
        }
        ui::draw_card(48, 158, 224, 30, t.accent, t.accent, t.bg);
        font::draw_line("Örnek STEMI'yi Kütüphanede Aç →", 160.0f, 166.0f, 0.56f, true, ink, font::Align::Center, 214.0f);
        return;
    }

    if (ctx.quick_tool == QuickToolKind::Axis) {
        auto draw_pol = [&](int y, const char* lbl, int cur_v) {
            font::draw_line(lbl, 16.0f, static_cast<float>(y + 10), 0.62f, true, t.text_primary, font::Align::Left, 84.0f);
            static constexpr const char* kPl[3] = {"Negatif (-)", "İzo (0)", "Pozitif (+)"};
            for (int k = 0; k < 3; ++k) {
                int bx = 104 + k * 70;
                bool on = (cur_v == k - 1);
                ui::draw_card(bx, y, 66, 34, on ? t.accent : t.border, on ? t.accent : t.surface, t.bg);
                font::draw_line(kPl[k], static_cast<float>(bx + 33), static_cast<float>(y + 10), 0.52f, on, on ? ink : t.text_secondary, font::Align::Center, 62.0f);
            }
        };
        draw_pol(86,  "Lead I",   ctx.axis_i_sign);
        draw_pol(130, "Lead aVF", ctx.axis_avf_sign);
        font::draw_line("İpucu: Lead I (+) ve aVF (+) her zaman Normal Akstır", 160.0f, 180.0f, 0.50f, false, t.text_muted, font::Align::Center, 300.0f);
        return;
    }

    if (ctx.quick_tool == QuickToolKind::Qtc) {
        auto draw_qrow = [&](int y, const char* lbl, int val, const char* unit, bool sel) {
            ui::draw_card(12, y, 296, 34, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
            font::draw_line(lbl, 22.0f, static_cast<float>(y + 9), 0.60f, sel, t.text_primary, font::Align::Left, 102.0f);
            ui::draw_card(130, y + 4, 36, 26, t.border, t.bg, sel ? t.surface_alt : t.surface);
            font::draw_line("-", 148.0f, static_cast<float>(y + 8), 0.78f, true, t.text_primary, font::Align::Center, 28.0f);
            char vb[24];
            std::snprintf(vb, sizeof(vb), "%d %s", val, unit);
            font::draw_line(vb, 214.0f, static_cast<float>(y + 9), 0.62f, true, t.accent, font::Align::Center, 86.0f);
            ui::draw_card(262, y + 4, 36, 26, t.accent, t.accent, sel ? t.surface_alt : t.surface);
            font::draw_line("+", 280.0f, static_cast<float>(y + 8), 0.78f, true, ink, font::Align::Center, 28.0f);
        };
        draw_qrow(80,  "QT Süresi", ctx.qtc_qt_ms, "ms",  ctx.lab_cursor == 0);
        draw_qrow(120, "Kalp Hızı", ctx.qtc_bpm,   "/dk", ctx.lab_cursor == 1);
        static constexpr const char* kQP[3] = {"Normal (390/72)", "Sınır (430/80)", "Kritik (490/85)"};
        for (int i = 0; i < 3; ++i) {
            int bx = 12 + i * 100;
            ui::draw_card(bx, 164, 96, 26, t.border, t.surface, t.bg);
            font::draw_line(kQP[i], static_cast<float>(bx + 48), 171.0f, 0.48f, true, t.text_secondary, font::Align::Center, 92.0f);
        }
        return;
    }

    const auto& tree = kDecisionTrees[static_cast<size_t>(ctx.compass_tree) % kDecisionTreeCount];
    ui::draw_card(8, 78, 304, 22, t.accent, t.accent_subtle, t.bg);
    char thdr[48];
    std::snprintf(thdr, sizeof(thdr), "← Algoritma: %s →", tree.name);
    font::draw_line(thdr, 160.0f, 82.0f, 0.56f, true, t.accent, font::Align::Center, 294.0f);

    if (ctx.compass_node >= 0) {
        ui::draw_card(8, 104, 304, 46, t.border, t.surface, t.bg);
        font::draw_wrapped(tree.nodes[ctx.compass_node].question, 16.0f, 112.0f, 288.0f, 106.0f, 148.0f, 0.62f, true, t.text_primary);

        ui::draw_card(14,  156, 140, 34, t.ok, t.ok, t.bg);
        font::draw_line("EVET (A)", 84.0f, 166.0f, 0.66f, true, ink, font::Align::Center, 130.0f);
        ui::draw_card(166, 156, 140, 34, t.danger, t.surface, t.bg);
        font::draw_line("HAYIR (Y)", 236.0f, 166.0f, 0.66f, true, t.danger, font::Align::Center, 130.0f);
    } else {
        int ridx = std::clamp(-1 - ctx.compass_node, 0, 4);
        ui::draw_card(8, 104, 304, 46, t.accent, t.surface, t.bg);
        font::draw_line(tree.results[ridx].title, 16.0f, 109.0f, 0.58f, true, t.accent, font::Align::Left, 288.0f);
        font::draw_wrapped(tree.results[ridx].summary, 16.0f, 124.0f, 288.0f, 122.0f, 148.0f, 0.50f, false, t.text_secondary);

        ui::draw_card(14,  156, 174, 34, t.accent, t.accent, t.bg);
        font::draw_line("Kütüphanede Aç (A)", 101.0f, 166.0f, 0.58f, true, ink, font::Align::Center, 166.0f);
        ui::draw_card(196, 156, 110, 34, t.border, t.surface, t.bg);
        font::draw_line("Başa Dön (B)", 251.0f, 166.0f, 0.58f, false, t.text_secondary, font::Align::Center, 102.0f);
    }
}

} // namespace app_ui
} // namespace ekg3ds
