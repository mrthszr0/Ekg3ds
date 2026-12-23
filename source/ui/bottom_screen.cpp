#include "app_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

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
#define KEY_ZL     (1u << 14)
#define KEY_ZR     (1u << 15)
#endif

namespace ekg3ds {
namespace app_ui {

namespace {

constexpr int kRowH     = 38;
constexpr int kRowStep  = 40;
constexpr int kListY    = 54;
constexpr int kVisRows  = 3;

void poll_telemetry(UiContext& ctx) {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (lt) {
        ctx.clock_hour = lt->tm_hour;
        ctx.clock_min  = lt->tm_min;
    }
#ifdef __3DS__
    if (ctx.ptmu_ready) {
        u8 lvl = 5, chg = 0;
        if (R_SUCCEEDED(PTMU_GetBatteryLevel(&lvl))) ctx.battery_level = lvl;
        if (R_SUCCEEDED(PTMU_GetBatteryChargeState(&chg))) ctx.charging = (chg != 0);
    }
#endif
}

std::vector<size_t> filtered_library(const UiContext& ctx) {
    if (ctx.lib_cat == -2) {
        std::vector<size_t> favs;
        for (size_t i = 0; i < kCatalogSize; ++i) {
            if (ctx.stats.is_favorite(kEcgCatalog[i].id)) favs.push_back(i);
        }
        return favs;
    }
    return patterns_in_category(ctx.lib_cat);
}

const char* lib_cat_label(int cat) noexcept {
    if (cat == -1) return "Tümü (72)";
    if (cat == -2) return "Favoriler";
    return category_name_tr(static_cast<EcgCategory>(cat));
}

void sync_library_selection(UiContext& ctx) {
    auto list = filtered_library(ctx);
    int cnt = static_cast<int>(list.size());
    if (cnt == 0) { ctx.lib_cursor = 0; ctx.lib_scroll = 0; return; }
    if (ctx.lib_cursor >= cnt) ctx.lib_cursor = cnt - 1;
    if (ctx.lib_cursor < 0)    ctx.lib_cursor = 0;
    if (ctx.lib_scroll > ctx.lib_cursor) ctx.lib_scroll = ctx.lib_cursor;
    if (ctx.lib_cursor >= ctx.lib_scroll + kVisRows) ctx.lib_scroll = ctx.lib_cursor - (kVisRows - 1);
    if (ctx.lib_scroll < 0) ctx.lib_scroll = 0;

    size_t new_idx = list[static_cast<size_t>(ctx.lib_cursor)];
    if (new_idx != ctx.active_pat_idx) {
        ctx.active_pat_idx = new_idx;
        ctx.lib_lead = kEcgCatalog[new_idx].showcase_lead;
    }
}

void open_caliper(UiContext& ctx) {
    ctx.frozen = true;
    ctx.caliper.active_h = 0;
    ctx.modal = UiModal::Caliper;
}

void open_search(UiContext& ctx, bool prompt_now) {
    ctx.modal        = UiModal::GlobalSearch;
    ctx.modal_cursor = 0;
    ctx.modal_scroll = 0;
    if (prompt_now) {
        std::string q;
        if (input::swkbd_prompt("EKG, ilaç veya konu ara (örn. STEMI, Digoksin, şok...)", ctx.search_query, q, 48)) {
            ctx.search_query = q;
        }
    }
    ctx.search_hits = search::query_all(ctx.search_query);
}

void jump_to_search_hit(UiContext& ctx, const SearchHit& hit) {
    ctx.modal = UiModal::None;
    if (hit.kind == SearchKind::Ecg) {
        jump_to_library_pattern(ctx, hit.index);
    } else if (hit.kind == SearchKind::Drug) {
        ctx.active_tab   = MainTab::Atlas;
        ctx.atlas_group  = AtlasGroup::Drugs;
        ctx.atlas_cursor = static_cast<int>(hit.index);
        ctx.atlas_scroll = std::max(0, ctx.atlas_cursor - 1);
        ctx.atlas_detail = true;
        ctx.atlas_pt_scr = 0;
    } else if (hit.kind == SearchKind::Atlas) {
        ctx.active_tab   = MainTab::Atlas;
        ctx.atlas_group  = kAtlasTopics[hit.index].group;
        auto items = ctx.atlas_items_in_group();
        ctx.atlas_cursor = 0;
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i] == hit.index) { ctx.atlas_cursor = static_cast<int>(i); break; }
        }
        ctx.atlas_scroll = std::max(0, ctx.atlas_cursor - 1);
        ctx.atlas_detail = true;
        ctx.atlas_pt_scr = 0;
    }
}

void update_settings_modal(UiContext& ctx) {
    constexpr int kCount = 9;
    constexpr int kVis   = 6;
    const InputState& in = ctx.input;
    if (in.down & (KEY_B | KEY_START)) { persist_if_dirty(ctx); ctx.modal = UiModal::None; return; }
    if ((in.repeat & KEY_DDOWN) && ctx.modal_cursor + 1 < kCount) { ++ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if ((in.repeat & KEY_DUP)   && ctx.modal_cursor > 0)          { --ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if (ctx.modal_cursor < ctx.modal_scroll) ctx.modal_scroll = ctx.modal_cursor;
    if (ctx.modal_cursor >= ctx.modal_scroll + kVis) ctx.modal_scroll = ctx.modal_cursor - (kVis - 1);

    int dir = (in.down & (KEY_A | KEY_DRIGHT)) ? 1 : ((in.down & KEY_DLEFT) ? -1 : 0);
    if (in.touch_up) {
        if (Rect{8, 4, 52, 20}.contains(in.last_tx, in.last_ty)) { persist_if_dirty(ctx); ctx.modal = UiModal::None; return; }
        for (int v = 0; v < kVis; ++v) {
            int idx = ctx.modal_scroll + v;
            if (idx >= kCount) break;
            if (Rect{14, 32 + v * 31, 292, 27}.contains(in.last_tx, in.last_ty)) { ctx.modal_cursor = idx; dir = 1; break; }
        }
    }
    if (dir != 0) {
        audio::play_tick(ctx.config.sound_enabled);
        if (ctx.modal_cursor == 0) {
            ctx.config.theme = static_cast<ThemeMode>((static_cast<int>(ctx.config.theme) + (dir > 0 ? 1 : (kThemeCount - 1))) % kThemeCount);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 1) {
            ctx.config.grid_mode = static_cast<GridMode>((static_cast<int>(ctx.config.grid_mode) + (dir > 0 ? 1 : (kGridModeCount - 1))) % kGridModeCount);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 2) {
            ctx.config.speed_50mm = !ctx.config.speed_50mm;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 3) {
            ctx.config.gain_idx = static_cast<uint8_t>((ctx.config.gain_idx + (dir > 0 ? 1 : 2)) % 3);
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 4) {
            ctx.config.monitor_beep = !ctx.config.monitor_beep;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 5) {
            ctx.config.sound_enabled = !ctx.config.sound_enabled;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 6) {
            ctx.config.depth_3d = !ctx.config.depth_3d;
            ctx.dirty_save = true;
        } else if (ctx.modal_cursor == 7) {
            ctx.stats = UserStats{};
            ctx.dirty_save = true;
            ctx.show_toast("Quiz istatistikleri sıfırlandı.");
        } else if (ctx.modal_cursor == 8) {
            persist_if_dirty(ctx);
            ctx.should_exit = true;
        }
        persist_if_dirty(ctx);
    }
}

void update_search_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    if (in.down & KEY_B) { ctx.modal = UiModal::None; return; }
    if (in.down & KEY_X) {
        audio::play_tick(ctx.config.sound_enabled);
        std::string q;
        if (input::swkbd_prompt("EKG, ilaç veya konu ara...", ctx.search_query, q, 48)) {
            ctx.search_query = q;
            ctx.search_hits  = search::query_all(ctx.search_query);
            ctx.modal_cursor = 0;
            ctx.modal_scroll = 0;
        }
        return;
    }

    int cnt = static_cast<int>(ctx.search_hits.size());
    if (ctx.modal_cursor >= cnt) ctx.modal_cursor = std::max(0, cnt - 1);
    if ((in.repeat & KEY_DDOWN) && ctx.modal_cursor + 1 < cnt) { ++ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if ((in.repeat & KEY_DUP)   && ctx.modal_cursor > 0)       { --ctx.modal_cursor; audio::play_tick(ctx.config.sound_enabled); }
    if (ctx.modal_cursor < ctx.modal_scroll) ctx.modal_scroll = ctx.modal_cursor;
    if (ctx.modal_cursor >= ctx.modal_scroll + 4) ctx.modal_scroll = ctx.modal_cursor - 3;

    if (cnt > 0 && ctx.search_hits[static_cast<size_t>(ctx.modal_cursor)].kind == SearchKind::Ecg) {
        ctx.active_pat_idx = ctx.search_hits[static_cast<size_t>(ctx.modal_cursor)].index;
    }

    if ((in.down & KEY_A) && cnt > 0) {
        audio::play_confirm(ctx.config.sound_enabled);
        jump_to_search_hit(ctx, ctx.search_hits[static_cast<size_t>(ctx.modal_cursor)]);
        return;
    }
    if (in.touch_up) {
        if (Rect{8, 4, 52, 20}.contains(in.last_tx, in.last_ty)) { ctx.modal = UiModal::None; return; }
        if (Rect{64, 4, 248, 20}.contains(in.last_tx, in.last_ty)) {
            audio::play_tick(ctx.config.sound_enabled);
            std::string q;
            if (input::swkbd_prompt("EKG, ilaç veya konu ara...", ctx.search_query, q, 48)) {
                ctx.search_query = q;
                ctx.search_hits  = search::query_all(ctx.search_query);
                ctx.modal_cursor = 0;
                ctx.modal_scroll = 0;
            }
            return;
        }
        for (int v = 0; v < 4; ++v) {
            int idx = ctx.modal_scroll + v;
            if (idx >= cnt) break;
            if (Rect{10, 32 + v * 44, 300, 38}.contains(in.last_tx, in.last_ty)) {
                if (ctx.modal_cursor == idx) {
                    audio::play_confirm(ctx.config.sound_enabled);
                    jump_to_search_hit(ctx, ctx.search_hits[static_cast<size_t>(idx)]);
                } else {
                    ctx.modal_cursor = idx;
                    audio::play_tick(ctx.config.sound_enabled);
                }
                break;
            }
        }
    }
}

void update_caliper_modal(UiContext& ctx) {
    const InputState& in = ctx.input;
    auto& cp = ctx.caliper;
    if (in.down & (KEY_B | KEY_Y)) { ctx.modal = UiModal::None; return; }
    if (in.down & (KEY_L | KEY_R | KEY_A)) { cp.active_h = 1 - cp.active_h; audio::play_tick(ctx.config.sound_enabled); }
    if (in.down & KEY_X) { cp.mode = static_cast<CaliperMode>((static_cast<int>(cp.mode) + 1) % 3); audio::play_tick(ctx.config.sound_enabled); }

    int& cx = (cp.active_h == 0) ? cp.x1 : cp.x2;
    int& cy = (cp.active_h == 0) ? cp.y1 : cp.y2;
    if (in.repeat & KEY_DLEFT)  cx = std::max(34,  cx - 2);
    if (in.repeat & KEY_DRIGHT) cx = std::min(388, cx + 2);
    if (in.repeat & KEY_DUP)    cy = std::max(32,  cy - 2);
    if (in.repeat & KEY_DDOWN)  cy = std::min(182, cy + 2);

    Rect pad{12, 62, 296, 108};
    if (in.touch_held && pad.contains(in.touch_x, in.touch_y)) {
        int mx = std::clamp(34 + ((in.touch_x - pad.x) * (388 - 34)) / pad.w, 34, 388);
        int my = std::clamp(32 + ((in.touch_y - pad.y) * (182 - 32)) / pad.h, 32, 182);
        if (in.touch_down) {
            int d1 = std::abs(mx - cp.x1) + std::abs(my - cp.y1);
            int d2 = std::abs(mx - cp.x2) + std::abs(my - cp.y2);
            if (cp.mode == CaliperMode::Horizontal) { d1 = std::abs(mx - cp.x1); d2 = std::abs(mx - cp.x2); }
            if (cp.mode == CaliperMode::Vertical)   { d1 = std::abs(my - cp.y1); d2 = std::abs(my - cp.y2); }
            cp.active_h = (d1 <= d2) ? 0 : 1;
        }
        if (cp.active_h == 0) {
            if (cp.mode != CaliperMode::Vertical)   cp.x1 = mx;
            if (cp.mode != CaliperMode::Horizontal) cp.y1 = my;
        } else {
            if (cp.mode != CaliperMode::Vertical)   cp.x2 = mx;
            if (cp.mode != CaliperMode::Horizontal) cp.y2 = my;
        }
    }

    if (in.touch_up) {
        if (Rect{12,  32, 70, 24}.contains(in.last_tx, in.last_ty)) { cp.mode = CaliperMode::Horizontal; audio::play_tick(ctx.config.sound_enabled); }
        if (Rect{86,  32, 70, 24}.contains(in.last_tx, in.last_ty)) { cp.mode = CaliperMode::Vertical;   audio::play_tick(ctx.config.sound_enabled); }
        if (Rect{160, 32, 72, 24}.contains(in.last_tx, in.last_ty)) { cp.mode = CaliperMode::DualBox;    audio::play_tick(ctx.config.sound_enabled); }
        if (Rect{236, 32, 72, 24}.contains(in.last_tx, in.last_ty)) { cp.active_h = 1 - cp.active_h;     audio::play_tick(ctx.config.sound_enabled); }
        if (Rect{80, 180, 160, 30}.contains(in.last_tx, in.last_ty)) { ctx.modal = UiModal::None; audio::play_tick(ctx.config.sound_enabled); }
    }
}

void render_header(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kHeaderHeight, t.surface);
    ui::hline(0, theme::kHeaderHeight - 1, theme::kBottomWidth, t.border);

    const char* title = "EKG Kütüphanesi";
    if (ctx.active_tab == MainTab::Atlas) title = "Kardiyoloji Atlası";
    else if (ctx.active_tab == MainTab::Lab)  title = "Canlı Lab & Araçlar";
    else if (ctx.active_tab == MainTab::Quiz) title = ctx.quiz.active ? "EKG Quiz" : "EKG Okuma Quiz";
    font::draw_line(title, 8.0f, 6.0f, 0.64f, true, t.text_primary, font::Align::Left, 134.0f);

    bool g_on = (ctx.config.grid_mode != GridMode::Plain);
    ui::draw_card(146, 3, 44, 20, g_on ? t.accent : t.border, g_on ? t.accent_subtle : t.bg, t.surface);
    font::draw_line(theme::grid_mode_short(ctx.config.grid_mode), 168.0f, 6.0f, 0.48f, g_on,
                    g_on ? t.accent : t.text_muted, font::Align::Center, 40.0f);

    ui::draw_card(194, 3, 34, 20, ctx.config.monitor_beep ? t.accent : t.border,
                  ctx.config.monitor_beep ? t.accent_subtle : t.bg, t.surface);
    font::draw_line("Bip", 211.0f, 6.0f, 0.50f, ctx.config.monitor_beep,
                    ctx.config.monitor_beep ? t.accent : t.text_muted, font::Align::Center, 30.0f);

    ui::draw_card(232, 3, 38, 20, t.border, t.bg, t.surface);
    font::draw_line("Ara", 251.0f, 6.0f, 0.50f, true, t.text_secondary, font::Align::Center, 34.0f);

    ui::draw_card(274, 3, 40, 20, t.border, t.bg, t.surface);
    font::draw_line("Ayar", 294.0f, 6.0f, 0.50f, true, t.text_secondary, font::Align::Center, 36.0f);
}

void render_tab_bar(const UiContext& ctx, const ThemeTokens& t) {
    const int y = theme::kBottomHeight - theme::kTabBarHeight;
    ui::fill_rect(0, y, theme::kBottomWidth, theme::kTabBarHeight, t.surface);
    ui::hline(0, y, theme::kBottomWidth, t.border);

    static constexpr const char* kTabs[kMainTabCount] = {"Atlas", "Kütüphane", "Canlı Lab", "Quiz"};
    const int tw = theme::kBottomWidth / kMainTabCount;
    for (int i = 0; i < kMainTabCount; ++i) {
        bool act = (static_cast<int>(ctx.active_tab) == i);
        int x = i * tw;
        if (act) ui::fill_rect(x + 8, y, tw - 16, 3, t.accent);
        font::draw_line(kTabs[i], static_cast<float>(x + tw / 2), static_cast<float>(y + 8),
                        0.62f, act, act ? t.accent : t.text_secondary, font::Align::Center, static_cast<float>(tw - 4));
    }
}

void render_atlas_tab(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);

    if (ctx.atlas_detail) {
        ui::draw_card(8, 30, 56, 20, t.border, t.surface, t.bg);
        font::draw_line("← Liste", 36.0f, 34.0f, 0.54f, true, t.text_primary, font::Align::Center, 52.0f);

        if (const auto* dr = ctx.current_drug_card()) {
            font::draw_line(dr->name, 148.0f, 34.0f, 0.56f, true, t.accent, font::Align::Center, 158.0f);
            if (dr->lab_link != LabDrug::None) {
                ui::draw_card(236, 30, 76, 20, t.accent, t.accent, t.bg);
                font::draw_line("Lab'da Dene", 274.0f, 34.0f, 0.50f, true, ink, font::Align::Center, 72.0f);
            }

            ui::draw_card(8, 54, 304, 150, t.border, t.surface, t.bg);
            font::draw_line("HEDEF / MEKANİZMA", 16.0f, 59.0f, 0.46f, true, t.accent, font::Align::Left, 160.0f);
            font::draw_wrapped(dr->target, 16.0f, 70.0f, 288.0f, 68.0f, 94.0f, 0.52f, false, t.text_primary);
            font::draw_line("EKG ETKİSİ", 16.0f, 95.0f, 0.46f, true, t.ok, font::Align::Left, 160.0f);
            font::draw_wrapped(dr->ecg_effect, 16.0f, 106.0f, 288.0f, 104.0f, 130.0f, 0.52f, false, t.text_primary);
            font::draw_line("TANSİYON & DOLAŞIM", 16.0f, 131.0f, 0.46f, true, t.ecg_caliper, font::Align::Left, 160.0f);
            font::draw_wrapped(dr->hemo_effect, 16.0f, 142.0f, 288.0f, 140.0f, 166.0f, 0.52f, false, t.text_secondary);
            font::draw_line("KRİTİK UYARI", 16.0f, 167.0f, 0.46f, true, t.danger, font::Align::Left, 160.0f);
            font::draw_wrapped(dr->warning, 16.0f, 178.0f, 288.0f, 176.0f, 202.0f, 0.52f, true, t.danger);
            return;
        }

        if (const auto* tp = ctx.current_atlas_topic()) {
            font::draw_line(tp->title, 148.0f, 34.0f, 0.56f, true, t.accent, font::Align::Center, 158.0f);
            ui::draw_card(236, 30, 76, 20, t.accent, t.accent, t.bg);
            font::draw_line(tp->visual == AtlasVisual::BpWave ? "Lab'a Git" : "Örneği Aç", 274.0f, 34.0f, 0.50f, true, ink, font::Align::Center, 72.0f);

            ui::draw_card(8, 54, 304, 148, t.border, t.surface, t.bg);
            float y = 60.0f - static_cast<float>(ctx.atlas_pt_scr * 26);
            for (int i = 0; i < static_cast<int>(tp->point_count); ++i) {
                if (y >= 56.0f && y <= 188.0f) ui::fill_rect(14, static_cast<int>(y + 4), 4, 4, t.accent);
                float h = font::draw_wrapped(tp->points[i], 23.0f, y, 282.0f, 56.0f, 198.0f, 0.54f, false, t.text_primary);
                y += h + 4.0f;
            }
            if (tp->point_count > 4) {
                font::draw_line("↑/↓: Metni kaydır   B: Liste", 160.0f, 200.0f, 0.44f, false, t.text_muted, font::Align::Center, 290.0f);
            }
        }
        return;
    }

    static constexpr const char* kGrp[4] = {"EKG", "Anatomi", "Dolaşım", "İlaçlar"};
    for (int g = 0; g < 4; ++g) {
        bool act = (static_cast<int>(ctx.atlas_group) == g);
        int gx = 8 + g * 77;
        ui::draw_card(gx, 30, 73, 20, act ? t.accent : t.border, act ? t.accent : t.surface, t.bg);
        font::draw_line(kGrp[g], static_cast<float>(gx + 36), 34.0f, 0.52f, act, act ? ink : t.text_secondary, font::Align::Center, 68.0f);
    }

    auto items = ctx.atlas_items_in_group();
    int cnt = static_cast<int>(items.size());
    for (int v = 0; v < kVisRows; ++v) {
        int idx = ctx.atlas_scroll + v;
        if (idx >= cnt) break;
        int y = kListY + v * kRowStep;
        bool sel = (idx == ctx.atlas_cursor);

        ui::draw_card(8, y, 304, kRowH, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        if (ctx.atlas_group == AtlasGroup::Drugs) {
            const auto& d = kDrugCards[items[static_cast<size_t>(idx)]];
            ui::fill_rect(9, y + 4, 3, kRowH - 8, d.lab_link != LabDrug::None ? t.ok : t.accent);
            font::draw_line(d.name, 18.0f, static_cast<float>(y + 5),  0.64f, sel, t.text_primary, font::Align::Left, 266.0f);
            font::draw_line(d.cls,  18.0f, static_cast<float>(y + 21), 0.50f, false, t.text_muted, font::Align::Left, 240.0f);
            font::draw_line("→",    304.0f, static_cast<float>(y + 11), 0.62f, true, t.accent, font::Align::Right, 16.0f);
        } else {
            const auto& tp = kAtlasTopics[items[static_cast<size_t>(idx)]];
            ui::draw_card(14, y + 9, 54, 19, t.accent, t.accent_subtle, sel ? t.surface_alt : t.surface);
            font::draw_line(tp.badge, 41.0f, static_cast<float>(y + 12), 0.46f, true, t.accent, font::Align::Center, 50.0f);
            font::draw_line(tp.title, 74.0f, static_cast<float>(y + 5),  0.62f, sel, t.text_primary, font::Align::Left, 214.0f);
            font::draw_line(tp.subtitle, 74.0f, static_cast<float>(y + 21), 0.48f, false, t.text_muted, font::Align::Left, 214.0f);
            font::draw_line("→", 304.0f, static_cast<float>(y + 11), 0.62f, true, t.accent, font::Align::Right, 16.0f);
        }
    }

    if (cnt > kVisRows) {
        int track_h = kVisRows * kRowStep - 2;
        int thumb_h = std::max(14, (track_h * kVisRows) / cnt);
        int thumb_y = kListY + ((track_h - thumb_h) * ctx.atlas_scroll) / std::max(1, cnt - kVisRows);
        ui::fill_rect(315, thumb_y, 2, thumb_h, t.border_strong);
    }

    font::draw_line("A / Dokun: Özeti Aç   ←/→: Bölüm Değiştir   Üst ekran canlı!",
                    160.0f, 195.0f, 0.48f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_library_tab(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);

    if (ctx.lib_compare) {
        const auto& cp = kComparePairs[static_cast<size_t>(ctx.compare_idx) % kComparePairCount];
        ui::draw_card(8,   30, 56, 20, t.border, t.surface, t.bg);
        font::draw_line("← Liste", 36.0f, 34.0f, 0.52f, true, t.text_primary, font::Align::Center, 52.0f);

        ui::draw_card(68,  30, 184, 20, t.accent, t.accent_subtle, t.bg);
        char chdr[40];
        std::snprintf(chdr, sizeof(chdr), "← Kıyas %d/%u →", ctx.compare_idx + 1, static_cast<unsigned>(kComparePairCount));
        font::draw_line(chdr, 160.0f, 34.0f, 0.54f, true, t.accent, font::Align::Center, 176.0f);

        ui::draw_card(256, 30, 56, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
        font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 284.0f, 34.0f, 0.50f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 52.0f);

        ui::draw_card(8, 54, 304, 134, t.border, t.surface, t.bg);
        font::draw_line(cp.title, 16.0f, 60.0f, 0.64f, true, t.accent, font::Align::Left, 288.0f);
        ui::hline(16, 76, 288, t.border);
        float y = 82.0f;
        for (int i = 0; i < 3; ++i) {
            ui::fill_rect(16, static_cast<int>(y + 4), 4, 4, (i == 0) ? t.ecg_trace : ((i == 1) ? t.ecg_trace_b : t.warn));
            float h = font::draw_wrapped(cp.diff[i], 25.0f, y, 278.0f, 78.0f, 184.0f, 0.54f, false, t.text_primary);
            y += h + 6.0f;
        }
        font::draw_line("←/→: Çift Değiştir   L: Dondur   B: Kütüphaneye Dön",
                        160.0f, 195.0f, 0.48f, false, t.text_muted, font::Align::Center, 308.0f);
        return;
    }

    const EcgPattern& pat = get_pattern_by_index(ctx.active_pat_idx);

    if (ctx.lib_show_info) {
        ui::draw_card(8,   30, 48, 20, t.border, t.surface, t.bg);
        font::draw_line("← Geri", 32.0f, 34.0f, 0.50f, true, t.text_primary, font::Align::Center, 44.0f);

        ui::draw_card(60,  30, 56, 20, !ctx.lib_info_mech ? t.accent : t.border, !ctx.lib_info_mech ? t.accent : t.surface, t.bg);
        font::draw_line("Klinik", 88.0f, 34.0f, 0.52f, !ctx.lib_info_mech, !ctx.lib_info_mech ? ink : t.text_secondary, font::Align::Center, 52.0f);

        ui::draw_card(118, 30, 68, 20, ctx.lib_info_mech ? t.accent : t.border, ctx.lib_info_mech ? t.accent : t.surface, t.bg);
        font::draw_line("Mekanizma", 152.0f, 34.0f, 0.50f, ctx.lib_info_mech, ctx.lib_info_mech ? ink : t.text_secondary, font::Align::Center, 64.0f);

        ui::draw_card(190, 30, 56, 20, ctx.lib_12lead ? t.accent : t.border, ctx.lib_12lead ? t.accent_subtle : t.surface, t.bg);
        font::draw_line(ctx.lib_12lead ? "Şerit" : "12-Der", 218.0f, 34.0f, 0.50f, true, ctx.lib_12lead ? t.accent : t.text_primary, font::Align::Center, 52.0f);

        ui::draw_card(250, 30, 62, 20, t.border, t.surface, t.bg);
        font::draw_line("2D Pergel", 281.0f, 34.0f, 0.50f, true, t.ecg_caliper, font::Align::Center, 58.0f);

        ui::draw_card(8, 54, 304, 102, t.border, t.surface, t.bg);
        Color uc = urgency_color(pat.urgency, t);
        ui::fill_rect(9, 57, 3, 96, uc);

        if (!ctx.lib_info_mech) {
            font::draw_line("TANI KRİTERİ", 18.0f, 59.0f, 0.46f, true, t.accent, font::Align::Left, 120.0f);
            font::draw_wrapped(pat.criteria, 18.0f, 70.0f, 286.0f, 68.0f, 94.0f, 0.52f, false, t.text_primary);
            font::draw_line("GÖRSEL İPUCU", 18.0f, 95.0f, 0.46f, true, t.warn, font::Align::Left, 120.0f);
            font::draw_wrapped(pat.clue, 18.0f, 106.0f, 286.0f, 104.0f, 126.0f, 0.50f, false, t.text_secondary);
            font::draw_line("KLİNİK YAKLAŞIM", 18.0f, 127.0f, 0.46f, true, uc, font::Align::Left, 120.0f);
            font::draw_wrapped(pat.action, 18.0f, 138.0f, 286.0f, 136.0f, 155.0f, 0.50f, true, t.text_primary);
        } else {
            font::draw_line("ELEKTROFİZYOLOJİK MEKANİZMA", 18.0f, 59.0f, 0.46f, true, t.accent, font::Align::Left, 220.0f);
            font::draw_wrapped(pat.mechanism, 18.0f, 70.0f, 286.0f, 68.0f, 94.0f, 0.52f, false, t.text_primary);
            font::draw_line("BAŞLICA NEDENLER", 18.0f, 95.0f, 0.46f, true, t.warn, font::Align::Left, 160.0f);
            font::draw_wrapped(pat.causes, 18.0f, 106.0f, 286.0f, 104.0f, 126.0f, 0.50f, false, t.text_secondary);
            font::draw_line("AYIRICI TANI", 18.0f, 127.0f, 0.46f, true, t.ecg_caliper, font::Align::Left, 160.0f);
            font::draw_wrapped(pat.differential, 18.0f, 138.0f, 286.0f, 136.0f, 155.0f, 0.50f, true, t.text_primary);
        }

        for (int i = 0; i < 12; ++i) {
            int lx = 8 + (i % 6) * 51;
            int ly = 160 + (i / 6) * 22;
            bool act = (!ctx.lib_12lead && static_cast<int>(ctx.lib_lead) == i);
            ui::draw_card(lx, ly, 49, 19, act ? t.accent : t.border, act ? t.accent_subtle : t.surface, t.bg);
            font::draw_line(lead_name(static_cast<LeadId>(i)), static_cast<float>(lx + 24), static_cast<float>(ly + 3),
                            0.52f, act, act ? t.accent : t.text_secondary, font::Align::Center, 44.0f);
        }
        return;
    }

    ui::draw_card(8,   30, 124, 20, t.accent, t.accent_subtle, t.bg);
    char catlbl[32];
    std::snprintf(catlbl, sizeof(catlbl), "← %s →", lib_cat_label(ctx.lib_cat));
    font::draw_line(catlbl, 70.0f, 34.0f, 0.50f, true, t.accent, font::Align::Center, 118.0f);

    ui::draw_card(136, 30, 54, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
    font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 163.0f, 34.0f, 0.50f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 50.0f);

    ui::draw_card(194, 30, 54, 20, ctx.lib_12lead ? t.accent : t.border, ctx.lib_12lead ? t.accent_subtle : t.surface, t.bg);
    font::draw_line(ctx.lib_12lead ? "Şerit" : "12-Der", 221.0f, 34.0f, 0.50f, true, ctx.lib_12lead ? t.accent : t.text_primary, font::Align::Center, 50.0f);

    ui::draw_card(252, 30, 60, 20, t.accent, t.accent, t.bg);
    font::draw_line("Kıyasla", 282.0f, 34.0f, 0.52f, true, ink, font::Align::Center, 56.0f);

    auto list = filtered_library(ctx);
    int cnt = static_cast<int>(list.size());
    if (cnt == 0) {
        font::draw_line("Favori EKG yok. Yıldız simgesine dokunarak ekle.", 160.0f, 114.0f, 0.58f, false, t.text_muted, font::Align::Center, 290.0f);
        font::draw_line("←/→ ile kategori değiştir.", 160.0f, 195.0f, 0.50f, false, t.text_muted, font::Align::Center, 300.0f);
        return;
    }

    for (int v = 0; v < kVisRows; ++v) {
        int idx = ctx.lib_scroll + v;
        if (idx >= cnt) break;
        const auto& p = kEcgCatalog[list[static_cast<size_t>(idx)]];
        int y = kListY + v * kRowStep;
        bool sel = (idx == ctx.lib_cursor);
        Color uc = urgency_color(p.urgency, t);

        ui::draw_card(8, y, 304, kRowH, sel ? t.accent : t.border, sel ? t.surface_alt : t.surface, t.bg);
        ui::fill_rect(9, y + 4, 3, kRowH - 8, uc);

        bool fav = ctx.stats.is_favorite(p.id);
        ui::draw_star(17, y + 14, fav, fav ? t.warn : t.border_strong, sel ? t.surface_alt : t.surface);
        font::draw_line(p.name_tr, 32.0f, static_cast<float>(y + 5), 0.64f, sel, t.text_primary, font::Align::Left, 210.0f);
        char sub[48];
        std::snprintf(sub, sizeof(sub), "%s · %s", category_name_tr(p.category), p.prefer_12lead ? "12-Der" : lead_name(p.showcase_lead));
        font::draw_line(sub, 32.0f, static_cast<float>(y + 21), 0.50f, false, t.text_muted, font::Align::Left, 200.0f);

        char rb[24];
        if (p.bpm > 0) std::snprintf(rb, sizeof(rb), "%u/dk", static_cast<unsigned>(p.bpm));
        else std::snprintf(rb, sizeof(rb), "%s", p.short_code);
        font::draw_line(rb, 304.0f, static_cast<float>(y + 11), 0.58f, true, uc, font::Align::Right, 60.0f);
    }

    if (cnt > kVisRows) {
        int track_h = kVisRows * kRowStep - 2;
        int thumb_h = std::max(14, (track_h * kVisRows) / cnt);
        int thumb_y = kListY + ((track_h - thumb_h) * ctx.lib_scroll) / (cnt - kVisRows);
        ui::fill_rect(315, thumb_y, 2, thumb_h, t.border_strong);
    }

    font::draw_line("A: Klinik/Mekanizma   Y: 2D Pergel   L: Dondur   R: 12-Der",
                    160.0f, 195.0f, 0.48f, false, t.text_muted, font::Align::Center, 308.0f);
}

void render_quiz_tab(const UiContext& ctx, const ThemeTokens& t) {
    Color ink = theme::ink_on_accent(t.mode);

    if (!ctx.quiz.active) {
        static constexpr const char* kSc[3] = {"Tümü (72)", "Ritim & Blok", "12-Derivasyon"};
        for (int s = 0; s < 3; ++s) {
            bool act = (static_cast<int>(ctx.quiz_scope) == s);
            int sx = 8 + s * 103;
            ui::draw_card(sx, 30, 98, 20, act ? t.accent : t.border, act ? t.accent_subtle : t.surface, t.bg);
            font::draw_line(kSc[s], static_cast<float>(sx + 49), 34.0f, 0.52f, act, act ? t.accent : t.text_secondary, font::Align::Center, 92.0f);
        }

        ui::draw_card(8, 56, 304, 24, t.border, t.surface, t.bg);
        uint32_t acc = (ctx.stats.total_answered > 0) ? ((ctx.stats.total_correct * 100u) / ctx.stats.total_answered) : 0u;
        char stbuf[72];
        std::snprintf(stbuf, sizeof(stbuf), "Doğruluk: %%%u (%u/%u) · En İyi Seri: %u · Acil Rekor: %u",
                      static_cast<unsigned>(acc),
                      static_cast<unsigned>(ctx.stats.total_correct),
                      static_cast<unsigned>(ctx.stats.total_answered),
                      static_cast<unsigned>(ctx.stats.best_streak),
                      static_cast<unsigned>(ctx.stats.best_arcade_score));
        font::draw_line(stbuf, 160.0f, 62.0f, 0.48f, true, t.accent, font::Align::Center, 294.0f);

        bool s0 = (ctx.quiz_cursor == 0);
        ui::draw_card(8, 88, 304, 48, s0 ? t.accent : t.border, s0 ? t.surface_alt : t.surface, t.bg);
        ui::fill_rect(9, 92, 4, 40, t.accent);
        font::draw_line("Pratik Modu (10 Soru)", 22.0f, 96.0f, 0.72f, true, t.text_primary, font::Align::Left, 210.0f);
        font::draw_line("Süre baskısız · Dondur + 2D Pergel + 12-Der", 22.0f, 116.0f, 0.50f, false, t.text_muted, font::Align::Left, 224.0f);
        font::draw_line("Başla →", 302.0f, 105.0f, 0.60f, true, t.accent, font::Align::Right, 60.0f);

        bool s1 = (ctx.quiz_cursor == 1);
        ui::draw_card(8, 144, 304, 48, s1 ? t.danger : t.border, s1 ? t.surface_alt : t.surface, t.bg);
        ui::fill_rect(9, 148, 4, 40, t.danger);
        font::draw_line("Acil Nöbet (90 sn · 3 Can)", 22.0f, 152.0f, 0.72f, true, t.text_primary, font::Align::Left, 210.0f);
        font::draw_line("Yalnızca kritik acil EKG'ler · Hız & kombo rekoru", 22.0f, 172.0f, 0.50f, false, t.text_muted, font::Align::Left, 224.0f);
        font::draw_line("Başla →", 302.0f, 161.0f, 0.60f, true, t.danger, font::Align::Right, 60.0f);
        return;
    }

    if (ctx.quiz.finished) {
        ui::draw_card(16, 42, 288, 108, t.accent, t.surface, t.bg);
        font::draw_line("Oturum Tamamlandı!", 160.0f, 56.0f, 0.84f, true, t.accent, font::Align::Center, 260.0f);
        char s1[64], s2[64];
        std::snprintf(s1, sizeof(s1), "Skor: %u puan", static_cast<unsigned>(ctx.quiz.score));
        std::snprintf(s2, sizeof(s2), "Doğru: %u / %d  ·  En İyi Seri: %u",
                      static_cast<unsigned>(ctx.quiz.correct_count), ctx.quiz.question_num, static_cast<unsigned>(ctx.stats.best_streak));
        font::draw_line(s1, 160.0f, 88.0f, 0.72f, true, t.text_primary, font::Align::Center, 260.0f);
        font::draw_line(s2, 160.0f, 114.0f, 0.58f, false, t.text_secondary, font::Align::Center, 260.0f);

        ui::draw_card(16,  164, 138, 34, t.accent, t.accent, t.bg);
        font::draw_line("Tekrar (A)", 85.0f, 174.0f, 0.64f, true, ink, font::Align::Center, 130.0f);
        ui::draw_card(166, 164, 138, 34, t.border, t.surface, t.bg);
        font::draw_line("Menü (B)", 235.0f, 174.0f, 0.64f, false, t.text_secondary, font::Align::Center, 130.0f);
        return;
    }

    ui::draw_card(8,   30, 68, 20, ctx.frozen ? t.warn : t.border, ctx.frozen ? t.surface_alt : t.surface, t.bg);
    font::draw_line(ctx.frozen ? "Oynat" : "Dondur", 42.0f, 34.0f, 0.52f, ctx.frozen, ctx.frozen ? t.warn : t.text_primary, font::Align::Center, 64.0f);

    bool is12 = ctx.current_use_12lead();
    ui::draw_card(80,  30, 76, 20, is12 ? t.accent : t.border, is12 ? t.accent_subtle : t.surface, t.bg);
    font::draw_line(is12 ? "Tek Şerit" : "12-Deriv.", 118.0f, 34.0f, 0.52f, true, is12 ? t.accent : t.text_primary, font::Align::Center, 72.0f);

    ui::draw_card(160, 30, 74, 20, t.border, t.surface, t.bg);
    font::draw_line("2D Pergel", 197.0f, 34.0f, 0.52f, true, t.ecg_caliper, font::Align::Center, 70.0f);

    ui::draw_card(238, 30, 74, 20, t.border, t.surface, t.bg);
    font::draw_line("Bitir (B)", 275.0f, 34.0f, 0.52f, false, t.text_secondary, font::Align::Center, 70.0f);

    static constexpr const char* kLet[4] = {"A", "B", "C", "D"};
    for (int i = 0; i < 4; ++i) {
        int y = 55 + i * 33;
        const EcgPattern* opt = find_pattern_by_id(ctx.quiz.current.option_ids[static_cast<size_t>(i)]);
        if (!opt) continue;
        Color bdr = t.border, fl = t.surface, txt = t.text_primary;
        if (ctx.quiz.answered) {
            if (i == ctx.quiz.current.correct_slot)      { bdr = t.ok;     fl = blend_color(t.surface, t.ok, 55);     txt = t.ok; }
            else if (i == ctx.quiz.picked_slot)          { bdr = t.danger; fl = blend_color(t.surface, t.danger, 55); txt = t.danger; }
        } else if (ctx.quiz_cursor == i) { bdr = t.accent; fl = t.surface_alt; }

        ui::draw_card(8, y, 304, 30, bdr, fl, t.bg);
        ui::draw_card(14, y + 6, 18, 18, bdr, t.bg, fl);
        font::draw_line(kLet[i], 23.0f, static_cast<float>(y + 8), 0.56f, true, txt, font::Align::Center, 16.0f);
        font::draw_line(opt->name_tr, 38.0f, static_cast<float>(y + 7), 0.62f, true, txt, font::Align::Left, 266.0f);
    }

    if (ctx.quiz.answered) {
        ui::draw_card(48, 188, 224, 20, t.accent, t.accent, t.bg);
        font::draw_line("Sonraki Soru → (A / Dokun)", 160.0f, 191.0f, 0.56f, true, ink, font::Align::Center, 214.0f);
    } else {
        font::draw_line("Dokun veya ↑/↓ + A ile cevapla", 160.0f, 193.0f, 0.50f, false, t.text_muted, font::Align::Center, 300.0f);
    }
}

void render_caliper_modal(const UiContext& ctx, const ThemeTokens& t) {
    const auto& cp = ctx.caliper;
    Color ink = theme::ink_on_accent(t.mode);
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 26, t.surface);
    ui::hline(0, 25, theme::kBottomWidth, t.border);
    font::draw_line("2D Stylus EKG Pergeli (Süre + Voltaj)", 160.0f, 6.0f, 0.62f, true, t.ecg_caliper, font::Align::Center, 304.0f);

    bool m0 = (cp.mode == CaliperMode::Horizontal);
    bool m1 = (cp.mode == CaliperMode::Vertical);
    bool m2 = (cp.mode == CaliperMode::DualBox);
    ui::draw_card(12,  32, 70, 24, m0 ? t.accent : t.border, m0 ? t.accent : t.surface, t.bg);
    ui::draw_card(86,  32, 70, 24, m1 ? t.accent : t.border, m1 ? t.accent : t.surface, t.bg);
    ui::draw_card(160, 32, 72, 24, m2 ? t.accent : t.border, m2 ? t.accent : t.surface, t.bg);
    ui::draw_card(236, 32, 72, 24, t.warn, t.surface, t.bg);

    font::draw_line("Yatay",   47.0f,  38.0f, 0.52f, m0, m0 ? ink : t.text_secondary, font::Align::Center, 64.0f);
    font::draw_line("Dikey",   121.0f, 38.0f, 0.52f, m1, m1 ? ink : t.text_secondary, font::Align::Center, 64.0f);
    font::draw_line("Çift 2D", 196.0f, 38.0f, 0.52f, m2, m2 ? ink : t.text_secondary, font::Align::Center, 66.0f);
    font::draw_line(cp.active_h == 0 ? "Nokta 1" : "Nokta 2", 272.0f, 38.0f, 0.52f, true, t.warn, font::Align::Center, 66.0f);

    ui::draw_ecg_grid(12, 62, 296, 108, 8, t, GridMode::Major5mm);
    ui::hline(12, 62, 296, t.ecg_caliper);
    ui::hline(12, 169, 296, t.ecg_caliper);
    ui::vline(12, 62, 108, t.ecg_caliper);
    ui::vline(307, 62, 108, t.ecg_caliper);

    int bx1 = 12 + ((cp.x1 - 34) * 296) / (388 - 34);
    int bx2 = 12 + ((cp.x2 - 34) * 296) / (388 - 34);
    int by1 = 62 + ((cp.y1 - 32) * 108) / (182 - 32);
    int by2 = 62 + ((cp.y2 - 32) * 108) / (182 - 32);
    if (cp.mode != CaliperMode::Vertical) {
        ui::vline(bx1, 64, 104, cp.active_h == 0 ? t.warn : t.ecg_caliper);
        ui::vline(bx2, 64, 104, cp.active_h == 1 ? t.warn : t.ecg_caliper);
    }
    if (cp.mode != CaliperMode::Horizontal) {
        ui::hline(14, by1, 292, cp.active_h == 0 ? t.warn : t.ecg_caliper);
        ui::hline(14, by2, 292, cp.active_h == 1 ? t.warn : t.ecg_caliper);
    }
    font::draw_line("Stylus ile yatay (ms) ve dikey (mm/mV) sürükle", 160.0f, 108.0f, 0.52f, true, t.text_secondary, font::Align::Center, 280.0f);

    ui::draw_card(80, 180, 160, 30, t.accent, t.accent, t.bg);
    font::draw_line("Pergeli Kapat (B)", 160.0f, 188.0f, 0.62f, true, ink, font::Align::Center, 150.0f);
    font::draw_line("D-Pad: Hassas ayar  ·  X: Mod  ·  L/R: Nokta 1/2", 160.0f, 220.0f, 0.48f, false, t.text_muted, font::Align::Center, 306.0f);
}

void render_search_modal(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);

    ui::draw_card(64, 4, 248, 20, t.accent, t.bg, t.surface);
    const char* q = ctx.search_query.empty() ? "EKG, ilaç veya konu ara..." : ctx.search_query.c_str();
    font::draw_line(q, 72.0f, 7.0f, 0.56f, !ctx.search_query.empty(), ctx.search_query.empty() ? t.text_muted : t.text_primary, font::Align::Left, 232.0f);

    int cnt = static_cast<int>(ctx.search_hits.size());
    if (cnt == 0) {
        font::draw_line(ctx.search_query.empty() ? "72 EKG, 16 ilaç ve 22 Atlas konusunda ara." : "Sonuç bulunamadı.",
                        160.0f, 114.0f, 0.60f, false, t.text_muted, font::Align::Center, 280.0f);
        return;
    }

    for (int v = 0; v < 4; ++v) {
        int idx = ctx.modal_scroll + v;
        if (idx >= cnt) break;
        const auto& h = ctx.search_hits[static_cast<size_t>(idx)];
        int y = 32 + v * 44;
        bool sel = (idx == ctx.modal_cursor);
        Color kc = (h.kind == SearchKind::Ecg) ? t.accent : ((h.kind == SearchKind::Drug) ? t.ok : t.warn);
        const char* kt = (h.kind == SearchKind::Ecg) ? "EKG" : ((h.kind == SearchKind::Drug) ? "İLÇ" : "ATL");
        ui::draw_card(10, y, 300, 38, sel ? kc : t.border, sel ? t.surface_alt : t.surface, t.bg);
        ui::draw_card(16, y + 9, 28, 19, kc, t.bg, sel ? t.surface_alt : t.surface);
        font::draw_line(kt, 30.0f, static_cast<float>(y + 12), 0.46f, true, kc, font::Align::Center, 24.0f);
        font::draw_line(h.title, 50.0f, static_cast<float>(y + 5),  0.62f, sel, t.text_primary, font::Align::Left, 250.0f);
        font::draw_line(h.sub,   50.0f, static_cast<float>(y + 21), 0.48f, false, t.text_muted, font::Align::Left, 250.0f);
    }
    font::draw_line("A / Çift dokun: Aç   X: Yeni arama   B: Kapat", 160.0f, 222.0f, 0.48f, false, t.text_muted, font::Align::Center, 306.0f);
}

void render_settings_modal(const UiContext& ctx, const ThemeTokens& t) {
    constexpr int kCount = 9;
    constexpr int kVis   = 6;
    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    ui::fill_rect(0, 0, theme::kBottomWidth, 28, t.surface);
    ui::hline(0, 27, theme::kBottomWidth, t.border);

    ui::draw_card(8, 4, 52, 20, t.border, t.bg, t.surface);
    font::draw_line("← Geri", 34.0f, 7.0f, 0.56f, true, t.text_primary, font::Align::Center, 46.0f);
    font::draw_line("Ayarlar · EKG3DS v2.0", 184.0f, 7.0f, 0.64f, true, t.text_primary, font::Align::Center, 220.0f);

    const char* labels[kCount] = {
        "Klinik Tema (8)", "Kareli Kağıt Izgarası", "Kağıt Hızı", "Voltaj (Kalibrasyon)",
        "Monitör Bip Sesi", "Arayüz Sesleri", "3D Derinlik (Üst)",
        "Quiz İstatistiklerini Sıfırla", "Kaydet ve Çık"
    };
    const char* vals[kCount] = {
        theme::theme_name_tr(ctx.config.theme),
        theme::grid_mode_name(ctx.config.grid_mode),
        ctx.config.speed_50mm ? "50 mm/sn" : "25 mm/sn",
        gain_label(ctx.config.gain_idx),
        ctx.config.monitor_beep ? "Açık" : "Kapalı",
        ctx.config.sound_enabled ? "Açık" : "Kapalı",
        ctx.config.depth_3d ? "Açık" : "Kapalı",
        "Sıfırla",
        "Çıkış"
    };

    for (int v = 0; v < kVis; ++v) {
        int idx = ctx.modal_scroll + v;
        if (idx >= kCount) break;
        bool sel = (ctx.modal_cursor == idx);
        bool danger = (idx >= 7);
        int y = 32 + v * 31;
        ui::draw_card(14, y, 292, 27, sel ? (danger ? t.danger : t.accent) : t.border, sel ? t.surface_alt : t.surface, t.bg);
        font::draw_line(labels[idx], 24.0f, static_cast<float>(y + 6), 0.58f, sel, danger ? t.danger : t.text_primary, font::Align::Left, 174.0f);
        font::draw_line(vals[idx], 296.0f, static_cast<float>(y + 6), 0.58f, true, danger ? t.danger : t.accent, font::Align::Right, 114.0f);
    }

    int track_h = kVis * 31 - 4;
    int thumb_h = (track_h * kVis) / kCount;
    int thumb_y = 32 + ((track_h - thumb_h) * ctx.modal_scroll) / (kCount - kVis);
    ui::fill_rect(311, thumb_y, 2, thumb_h, t.border_strong);

    font::draw_line("←/→ veya A: Değiştir   Üst ekranda canlı önizleme",
                    160.0f, 224.0f, 0.48f, false, t.text_muted, font::Align::Center, 304.0f);
}

} // namespace

void persist_if_dirty(UiContext& ctx) {
    if (ctx.dirty_save) {
        storage::save_all(ctx.config, ctx.stats, ctx.storage_root);
        ctx.dirty_save = false;
    }
}

void jump_to_library_pattern(UiContext& ctx, size_t cat_idx) {
    if (cat_idx >= kCatalogSize) return;
    ctx.active_tab     = MainTab::Library;
    ctx.lib_compare    = false;
    ctx.lib_cat        = -1;
    ctx.lib_cursor     = static_cast<int>(cat_idx);
    ctx.lib_scroll     = std::max(0, ctx.lib_cursor - 1);
    ctx.active_pat_idx = cat_idx;
    ctx.lib_lead       = kEcgCatalog[cat_idx].showcase_lead;
    ctx.lib_12lead     = kEcgCatalog[cat_idx].prefer_12lead;
    ctx.lib_show_info  = true;
    ctx.lib_info_mech  = false;
    ctx.modal          = UiModal::None;
    sync_library_selection(ctx);
}

void init(UiContext& ctx, const std::string& root_dir) {
    ctx.storage_root = root_dir;
    input::init(ctx.input);
    poll_telemetry(ctx);
    storage::load_all(ctx.config, ctx.stats, ctx.storage_root);
    ctx.last_sec_tick = static_cast<int64_t>(std::time(nullptr));
    sync_library_selection(ctx);
}

void shutdown(UiContext& ctx) { persist_if_dirty(ctx); }
void on_suspend(UiContext& ctx) { persist_if_dirty(ctx); }

void update(UiContext& ctx) {
    ++ctx.frame_tick;
    if (ctx.toast_frames > 0) --ctx.toast_frames;
    if (ctx.pulse_flash > 0)  --ctx.pulse_flash;
    if ((ctx.frame_tick % 120u) == 0u) poll_telemetry(ctx);

    if (!ctx.frozen) {
        double prev_t = ctx.sim_time;
        ctx.sim_time += (1.0 / 60.0);

        EcgPattern active_pat = ctx.current_display_pattern();
        if (ctx.active_tab == MainTab::Lab && ctx.lab_sub == LabSubMode::ComboEcg) {
            active_pat = engine::resolve_combo_lab(ctx.combo_lab).pat;
        } else if (ctx.active_tab == MainTab::Lab && ctx.lab_sub == LabSubMode::BloodP) {
            active_pat = kEcgCatalog[0];
            active_pat.bpm = static_cast<uint16_t>(engine::compute_hemodynamics(ctx.hemo).eff_hr);
        }

        if (engine::crossed_qrs_beep(active_pat, prev_t, ctx.sim_time)) {
            ctx.pulse_flash = 8;
            bool allow_beep = ctx.config.monitor_beep && ctx.modal != UiModal::Settings;
            if (ctx.active_tab == MainTab::Lab && ctx.lab_sub == LabSubMode::Tools && ctx.quick_tool != QuickToolKind::Compass) {
                allow_beep = false;
            }
            audio::play_qrs_beep(allow_beep);
        }
    }

    int64_t now_s = static_cast<int64_t>(std::time(nullptr));
    if (now_s > ctx.last_sec_tick) {
        if (ctx.active_tab == MainTab::Quiz && ctx.quiz.active && ctx.quiz.mode == QuizMode::Emergency) {
            if (ctx.quiz.tick_emergency_second()) {
                audio::play_error(ctx.config.sound_enabled);
                ctx.dirty_save = true;
                persist_if_dirty(ctx);
            }
        }
        ctx.last_sec_tick = now_s;
    }

    input::poll(ctx.input);
    const InputState& in = ctx.input;

    if (ctx.modal == UiModal::Settings)     { update_settings_modal(ctx); return; }
    if (ctx.modal == UiModal::GlobalSearch) { update_search_modal(ctx);   return; }
    if (ctx.modal == UiModal::Caliper)      { update_caliper_modal(ctx);  return; }

    if (in.down & KEY_START) {
        ctx.modal = UiModal::Settings;
        ctx.modal_cursor = 0;
        ctx.modal_scroll = 0;
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_ZL) {
        ctx.active_tab = static_cast<MainTab>((static_cast<int>(ctx.active_tab) + kMainTabCount - 1) % kMainTabCount);
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_ZR) {
        ctx.active_tab = static_cast<MainTab>((static_cast<int>(ctx.active_tab) + 1) % kMainTabCount);
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }
    if (in.down & KEY_SELECT) {
        ctx.config.theme = static_cast<ThemeMode>((static_cast<int>(ctx.config.theme) + 1) % kThemeCount);
        ctx.dirty_save = true;
        persist_if_dirty(ctx);
        ctx.show_toast(std::string("Tema: ") + theme::theme_name_tr(ctx.config.theme));
        audio::play_tick(ctx.config.sound_enabled);
        return;
    }

    if (in.touch_up) {
        if (Rect{146, 3, 44, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.config.grid_mode = static_cast<GridMode>((static_cast<int>(ctx.config.grid_mode) + 1) % kGridModeCount);
            ctx.dirty_save = true;
            persist_if_dirty(ctx);
            ctx.show_toast(std::string("Izgara: ") + theme::grid_mode_name(ctx.config.grid_mode));
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (Rect{194, 3, 34, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.config.monitor_beep = !ctx.config.monitor_beep;
            ctx.dirty_save = true;
            persist_if_dirty(ctx);
            ctx.show_toast(ctx.config.monitor_beep ? "Monitör bip açık." : "Monitör bip kapalı.");
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (Rect{232, 3, 38, 20}.contains(in.last_tx, in.last_ty)) {
            audio::play_tick(ctx.config.sound_enabled);
            open_search(ctx, true);
            return;
        }
        if (Rect{274, 3, 40, 20}.contains(in.last_tx, in.last_ty)) {
            ctx.modal = UiModal::Settings;
            ctx.modal_cursor = 0;
            ctx.modal_scroll = 0;
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        if (in.last_ty >= theme::kBottomHeight - theme::kTabBarHeight) {
            int tab = in.last_tx / (theme::kBottomWidth / kMainTabCount);
            if (tab >= 0 && tab < kMainTabCount) {
                ctx.active_tab = static_cast<MainTab>(tab);
                audio::play_tick(ctx.config.sound_enabled);
                return;
            }
        }
    }

    if (ctx.active_tab == MainTab::Atlas) {
        if (ctx.atlas_detail) {
            if (in.down & KEY_B) { ctx.atlas_detail = false; ctx.atlas_pt_scr = 0; audio::play_tick(ctx.config.sound_enabled); return; }
            if (const auto* tp = ctx.current_atlas_topic()) {
                int max_scr = std::max(0, static_cast<int>(tp->point_count) - 4);
                if ((in.repeat & KEY_DDOWN) && ctx.atlas_pt_scr < max_scr) { ++ctx.atlas_pt_scr; audio::play_tick(ctx.config.sound_enabled); }
                if ((in.repeat & KEY_DUP)   && ctx.atlas_pt_scr > 0)       { --ctx.atlas_pt_scr; audio::play_tick(ctx.config.sound_enabled); }
            }
            auto open_linked = [&]() {
                if (const auto* dr = ctx.current_drug_card()) {
                    if (dr->lab_link != LabDrug::None) {
                        ctx.active_tab = MainTab::Lab;
                        ctx.lab_sub    = LabSubMode::ComboEcg;
                        ctx.combo_lab  = ComboLabState{};
                        ctx.combo_lab.drug = dr->lab_link;
                        audio::play_confirm(ctx.config.sound_enabled);
                    }
                } else if (const auto* tp = ctx.current_atlas_topic()) {
                    if (tp->visual == AtlasVisual::BpWave) {
                        ctx.active_tab = MainTab::Lab;
                        ctx.lab_sub    = LabSubMode::BloodP;
                    } else {
                        jump_to_library_pattern(ctx, static_cast<size_t>(find_pattern_index(tp->demo_pattern_id)));
                    }
                    audio::play_confirm(ctx.config.sound_enabled);
                }
            };
            if (in.down & KEY_A) { open_linked(); return; }
            if (in.touch_up) {
                if (Rect{8, 30, 56, 20}.contains(in.last_tx, in.last_ty))   { ctx.atlas_detail = false; ctx.atlas_pt_scr = 0; audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{236, 30, 76, 20}.contains(in.last_tx, in.last_ty)) { open_linked(); return; }
            }
            return;
        }

        auto items = ctx.atlas_items_in_group();
        int cnt = static_cast<int>(items.size());
        if (in.down & KEY_DLEFT)  { ctx.atlas_group = static_cast<AtlasGroup>((static_cast<int>(ctx.atlas_group) + 3) % 4); ctx.atlas_cursor = 0; ctx.atlas_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_DRIGHT) { ctx.atlas_group = static_cast<AtlasGroup>((static_cast<int>(ctx.atlas_group) + 1) % 4); ctx.atlas_cursor = 0; ctx.atlas_scroll = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if ((in.repeat & KEY_DDOWN) && ctx.atlas_cursor + 1 < cnt) { ++ctx.atlas_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if ((in.repeat & KEY_DUP)   && ctx.atlas_cursor > 0)       { --ctx.atlas_cursor; audio::play_tick(ctx.config.sound_enabled); }
        if (ctx.atlas_cursor < ctx.atlas_scroll) ctx.atlas_scroll = ctx.atlas_cursor;
        if (ctx.atlas_cursor >= ctx.atlas_scroll + kVisRows) ctx.atlas_scroll = ctx.atlas_cursor - (kVisRows - 1);

        if ((in.down & KEY_A) && cnt > 0) { ctx.atlas_detail = true; ctx.atlas_pt_scr = 0; audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.touch_up) {
            for (int g = 0; g < 4; ++g) {
                if (Rect{8 + g * 77, 30, 73, 20}.contains(in.last_tx, in.last_ty)) {
                    ctx.atlas_group = static_cast<AtlasGroup>(g);
                    ctx.atlas_cursor = 0; ctx.atlas_scroll = 0;
                    audio::play_tick(ctx.config.sound_enabled);
                    return;
                }
            }
            for (int v = 0; v < kVisRows; ++v) {
                int idx = ctx.atlas_scroll + v;
                if (idx >= cnt) break;
                if (Rect{8, kListY + v * kRowStep, 304, kRowH}.contains(in.last_tx, in.last_ty)) {
                    audio::play_tick(ctx.config.sound_enabled);
                    if (ctx.atlas_cursor == idx) { ctx.atlas_detail = true; ctx.atlas_pt_scr = 0; }
                    else ctx.atlas_cursor = idx;
                    break;
                }
            }
        }
        return;
    }

    if (ctx.active_tab == MainTab::Library) {
        if (ctx.lib_compare) {
            if (in.down & KEY_B)      { ctx.lib_compare = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_L)      { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DLEFT)  { ctx.compare_idx = (ctx.compare_idx + static_cast<int>(kComparePairCount) - 1) % static_cast<int>(kComparePairCount); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DRIGHT) { ctx.compare_idx = (ctx.compare_idx + 1) % static_cast<int>(kComparePairCount); audio::play_tick(ctx.config.sound_enabled); }
            if (in.touch_up) {
                if (Rect{8, 30, 56, 20}.contains(in.last_tx, in.last_ty))   { ctx.lib_compare = false; audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{68, 30, 184, 20}.contains(in.last_tx, in.last_ty)) {
                    int d = (in.last_tx < 160) ? -1 : 1;
                    ctx.compare_idx = (ctx.compare_idx + d + static_cast<int>(kComparePairCount)) % static_cast<int>(kComparePairCount);
                    audio::play_tick(ctx.config.sound_enabled);
                    return;
                }
                if (Rect{256, 30, 56, 20}.contains(in.last_tx, in.last_ty)) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
            }
            return;
        }

        if (in.down & KEY_L) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_R) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_Y) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }

        if (ctx.lib_show_info) {
            if (in.down & KEY_B) { ctx.lib_show_info = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_A) { ctx.lib_info_mech = !ctx.lib_info_mech; audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DLEFT)  { ctx.lib_12lead = false; ctx.lib_lead = static_cast<LeadId>((static_cast<int>(ctx.lib_lead) + 11) % 12); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DRIGHT) { ctx.lib_12lead = false; ctx.lib_lead = static_cast<LeadId>((static_cast<int>(ctx.lib_lead) + 1)  % 12); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_X) { ctx.stats.toggle_favorite(kEcgCatalog[ctx.active_pat_idx].id); ctx.dirty_save = true; persist_if_dirty(ctx); audio::play_confirm(ctx.config.sound_enabled); }
            if (in.touch_up) {
                if (Rect{8,   30, 48, 20}.contains(in.last_tx, in.last_ty)) { ctx.lib_show_info = false; audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{60,  30, 56, 20}.contains(in.last_tx, in.last_ty)) { ctx.lib_info_mech = false; audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{118, 30, 68, 20}.contains(in.last_tx, in.last_ty)) { ctx.lib_info_mech = true;  audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{190, 30, 56, 20}.contains(in.last_tx, in.last_ty)) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
                if (Rect{250, 30, 62, 20}.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }
                for (int i = 0; i < 12; ++i) {
                    if (Rect{8 + (i % 6) * 51, 160 + (i / 6) * 22, 49, 19}.contains(in.last_tx, in.last_ty)) {
                        ctx.lib_12lead = false; ctx.lib_lead = static_cast<LeadId>(i);
                        audio::play_tick(ctx.config.sound_enabled);
                        break;
                    }
                }
            }
            return;
        }

        auto cycle_cat = [&](int dir) {
            int idx = (ctx.lib_cat == -1) ? 0 : ((ctx.lib_cat == -2) ? 1 : (ctx.lib_cat + 2));
            int tot = kCategoryCount + 2;
            idx = (idx + dir + tot) % tot;
            ctx.lib_cat = (idx == 0) ? -1 : ((idx == 1) ? -2 : (idx - 2));
            ctx.lib_cursor = 0; ctx.lib_scroll = 0;
            sync_library_selection(ctx);
            audio::play_tick(ctx.config.sound_enabled);
        };
        auto list = filtered_library(ctx);
        int cnt = static_cast<int>(list.size());
        if (in.down & KEY_DLEFT)  { cycle_cat(-1); return; }
        if (in.down & KEY_DRIGHT) { cycle_cat(1);  return; }
        if ((in.repeat & KEY_DDOWN) && ctx.lib_cursor + 1 < cnt) { ++ctx.lib_cursor; sync_library_selection(ctx); audio::play_tick(ctx.config.sound_enabled); }
        if ((in.repeat & KEY_DUP)   && ctx.lib_cursor > 0)       { --ctx.lib_cursor; sync_library_selection(ctx); audio::play_tick(ctx.config.sound_enabled); }
        if ((in.down & KEY_A) && cnt > 0) { ctx.lib_show_info = true; ctx.lib_info_mech = false; audio::play_tick(ctx.config.sound_enabled); return; }
        if ((in.down & KEY_X) && cnt > 0) { ctx.stats.toggle_favorite(kEcgCatalog[ctx.active_pat_idx].id); ctx.dirty_save = true; persist_if_dirty(ctx); audio::play_confirm(ctx.config.sound_enabled); }

        if (in.touch_up) {
            if (Rect{8,   30, 124, 20}.contains(in.last_tx, in.last_ty)) { cycle_cat(in.last_tx < 56 ? -1 : 1); return; }
            if (Rect{136, 30, 54,  20}.contains(in.last_tx, in.last_ty)) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{194, 30, 54,  20}.contains(in.last_tx, in.last_ty)) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{252, 30, 60,  20}.contains(in.last_tx, in.last_ty)) { ctx.lib_compare = true; audio::play_tick(ctx.config.sound_enabled); return; }
            for (int v = 0; v < kVisRows; ++v) {
                int idx = ctx.lib_scroll + v;
                if (idx >= cnt) break;
                if (Rect{8, kListY + v * kRowStep, 304, kRowH}.contains(in.last_tx, in.last_ty)) {
                    size_t pat_i = list[static_cast<size_t>(idx)];
                    if (in.last_tx < 34) {
                        ctx.lib_cursor = idx; sync_library_selection(ctx);
                        ctx.stats.toggle_favorite(kEcgCatalog[pat_i].id);
                        ctx.dirty_save = true; persist_if_dirty(ctx);
                        audio::play_confirm(ctx.config.sound_enabled);
                    } else if (ctx.lib_cursor == idx) {
                        ctx.lib_show_info = true; ctx.lib_info_mech = false;
                        audio::play_tick(ctx.config.sound_enabled);
                    } else {
                        ctx.lib_cursor = idx; sync_library_selection(ctx);
                        audio::play_tick(ctx.config.sound_enabled);
                    }
                    break;
                }
            }
        }
        return;
    }

    if (ctx.active_tab == MainTab::Lab) {
        if ((in.down & KEY_Y) && ctx.lab_sub == LabSubMode::ComboEcg) {
            ctx.combo_lab.show_ap = false;
            open_caliper(ctx);
            audio::play_tick(ctx.config.sound_enabled);
            return;
        }
        update_lab_tab(ctx);
        return;
    }

    if (ctx.active_tab == MainTab::Quiz) {
        if (!ctx.quiz.active) {
            if (in.repeat & (KEY_DUP | KEY_DDOWN)) { ctx.quiz_cursor = 1 - ctx.quiz_cursor; audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DLEFT)  { ctx.quiz_scope = static_cast<QuizScope>((static_cast<int>(ctx.quiz_scope) + 2) % 3); audio::play_tick(ctx.config.sound_enabled); }
            if (in.down & KEY_DRIGHT) { ctx.quiz_scope = static_cast<QuizScope>((static_cast<int>(ctx.quiz_scope) + 1) % 3); audio::play_tick(ctx.config.sound_enabled); }

            int picked = (in.down & KEY_A) ? ctx.quiz_cursor : -1;
            if (in.touch_up) {
                for (int s = 0; s < 3; ++s) {
                    if (Rect{8 + s * 103, 30, 98, 20}.contains(in.last_tx, in.last_ty)) {
                        ctx.quiz_scope = static_cast<QuizScope>(s);
                        audio::play_tick(ctx.config.sound_enabled);
                        return;
                    }
                }
                if (Rect{8, 88,  304, 48}.contains(in.last_tx, in.last_ty)) picked = 0;
                if (Rect{8, 144, 304, 48}.contains(in.last_tx, in.last_ty)) picked = 1;
            }
            if (picked >= 0) {
                ctx.quiz_cursor = 0;
                ctx.frozen = false;
                ctx.lib_12lead = (ctx.quiz_scope == QuizScope::Lead12);
                uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                ctx.quiz.start(static_cast<QuizMode>(picked), ctx.quiz_scope, seed);
                audio::play_confirm(ctx.config.sound_enabled);
            }
            return;
        }

        if (ctx.quiz.finished) {
            if (in.down & KEY_B) { ctx.quiz.active = false; audio::play_tick(ctx.config.sound_enabled); return; }
            if (in.down & KEY_A) {
                uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                ctx.quiz.start(ctx.quiz.mode, ctx.quiz.scope, seed);
                audio::play_confirm(ctx.config.sound_enabled);
                return;
            }
            if (in.touch_up) {
                if (Rect{16, 164, 138, 34}.contains(in.last_tx, in.last_ty)) {
                    uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ (ctx.frame_tick * 2654435761u);
                    ctx.quiz.start(ctx.quiz.mode, ctx.quiz.scope, seed);
                    audio::play_confirm(ctx.config.sound_enabled);
                } else if (Rect{166, 164, 138, 34}.contains(in.last_tx, in.last_ty)) {
                    ctx.quiz.active = false;
                    audio::play_tick(ctx.config.sound_enabled);
                }
            }
            return;
        }

        if (in.down & KEY_B) { ctx.quiz.active = false; persist_if_dirty(ctx); audio::play_tick(ctx.config.sound_enabled); return; }
        if (in.down & KEY_L) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_R) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); }
        if (in.down & KEY_Y) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }

        if (ctx.quiz.answered) {
            if ((in.down & KEY_A) || (in.touch_up && in.last_ty >= 54 && in.last_ty < 210)) {
                ctx.quiz.advance();
                ctx.frozen = false;
                audio::play_tick(ctx.config.sound_enabled);
            }
            return;
        }

        if (in.repeat & KEY_DDOWN) { ctx.quiz_cursor = (ctx.quiz_cursor + 1) % 4; audio::play_tick(ctx.config.sound_enabled); }
        if (in.repeat & KEY_DUP)   { ctx.quiz_cursor = (ctx.quiz_cursor + 3) % 4; audio::play_tick(ctx.config.sound_enabled); }

        int pick = (in.down & KEY_A) ? ctx.quiz_cursor : -1;
        if (in.touch_up) {
            if (Rect{8,   30, 68, 20}.contains(in.last_tx, in.last_ty)) { ctx.frozen = !ctx.frozen; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{80,  30, 76, 20}.contains(in.last_tx, in.last_ty)) { ctx.lib_12lead = !ctx.lib_12lead; audio::play_tick(ctx.config.sound_enabled); return; }
            if (Rect{160, 30, 74, 20}.contains(in.last_tx, in.last_ty)) { audio::play_tick(ctx.config.sound_enabled); open_caliper(ctx); return; }
            if (Rect{238, 30, 74, 20}.contains(in.last_tx, in.last_ty)) { ctx.quiz.active = false; persist_if_dirty(ctx); audio::play_tick(ctx.config.sound_enabled); return; }
            for (int i = 0; i < 4; ++i) {
                if (Rect{8, 55 + i * 33, 304, 30}.contains(in.last_tx, in.last_ty)) { pick = i; break; }
            }
        }
        if (pick >= 0) {
            bool ok = ctx.quiz.submit(pick, ctx.stats);
            ctx.dirty_save = true;
            persist_if_dirty(ctx);
            if (ok) audio::play_confirm(ctx.config.sound_enabled);
            else    audio::play_error(ctx.config.sound_enabled);
        }
    }
}

void render_bottom(const UiContext& ctx) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);

    if (ctx.modal == UiModal::Settings)     { render_settings_modal(ctx, t); return; }
    if (ctx.modal == UiModal::GlobalSearch) { render_search_modal(ctx, t);   return; }
    if (ctx.modal == UiModal::Caliper)      { render_caliper_modal(ctx, t);  return; }

    ui::fill_rect(0, 0, theme::kBottomWidth, theme::kBottomHeight, t.bg);
    render_header(ctx, t);

    switch (ctx.active_tab) {
        case MainTab::Atlas:   render_atlas_tab(ctx, t);   break;
        case MainTab::Library: render_library_tab(ctx, t); break;
        case MainTab::Lab:     render_lab_tab(ctx, t);     break;
        case MainTab::Quiz:    render_quiz_tab(ctx, t);    break;
    }

    render_tab_bar(ctx, t);

    if (ctx.toast_frames > 0 && !ctx.toast_msg.empty()) {
        float tw = font::measure_width(ctx.toast_msg.c_str(), 0.56f, true) + 18.0f;
        if (tw > 296.0f) tw = 296.0f;
        int w = static_cast<int>(tw);
        int x = (theme::kBottomWidth - w) / 2;
        ui::draw_card(x, 182, w, 22, t.accent, t.surface, t.bg);
        font::draw_line(ctx.toast_msg.c_str(), 160.0f, 187.0f, 0.56f, true, t.text_primary, font::Align::Center, static_cast<float>(w - 10));
    }
}

} // namespace app_ui
} // namespace ekg3ds
