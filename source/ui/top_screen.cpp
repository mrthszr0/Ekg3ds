#include "app_ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ekg3ds {
namespace app_ui {

namespace {

void render_top_bar(const UiContext& ctx, const ThemeTokens& t) {
    ui::fill_rect(0, 0, theme::kTopWidth, 24, t.surface);
    ui::hline(0, 23, theme::kTopWidth, t.border);

    Color hclr = (ctx.pulse_flash > 0) ? t.danger : blend_color(t.surface, t.danger, 115);
    ui::draw_heart(8, 8, hclr);
    font::draw_line("EKG3DS", 22.0f, 5.0f, 0.68f, true, t.text_primary, font::Align::Left, 64.0f);

    char cfg_s[56];
    std::snprintf(cfg_s, sizeof(cfg_s), "%s · %s · %s · %s",
                  ctx.config.speed_50mm ? "50mm/s" : "25mm/s",
                  gain_label(ctx.config.gain_idx),
                  theme::grid_mode_short(ctx.config.grid_mode),
                  ctx.frozen ? "DONDUR" : (ctx.config.monitor_beep ? "Bip" : "Sessiz"));
    font::draw_line(cfg_s, 206.0f, 6.0f, 0.52f, ctx.frozen,
                    ctx.frozen ? t.warn : t.text_secondary, font::Align::Center, 236.0f);

    char clk[10];
    std::snprintf(clk, sizeof(clk), "%02d:%02d", ctx.clock_hour, ctx.clock_min);
    font::draw_line(clk, 392.0f, 5.0f, 0.64f, true, t.text_secondary, font::Align::Right, 42.0f);
    ui::draw_battery(334, 8, ctx.battery_level, ctx.charging, t);
}

void draw_strip_border(int x, int y, int w, int h, Color c) {
    ui::hline(x, y, w, c);
    ui::hline(x, y + h - 1, w, c);
    ui::vline(x, y, h, c);
    ui::vline(x + w - 1, y, h, c);
}

void render_single_strip(
    const UiContext& ctx,
    const EcgPattern& pat,
    LeadId lead,
    double extra_st,
    double k_meq,
    int x, int y, int w, int h,
    const ThemeTokens& t,
    bool hide_bpm,
    bool draw_caliper
) {
    int minor_px = ctx.config.speed_50mm ? 8 : 4;
    ui::draw_ecg_grid(x, y, w, h, minor_px, t, ctx.config.grid_mode);
    draw_strip_border(x, y, w, h, t.border_strong);

    int base_y = y + (h * 56) / 100;
    double px_per_sec = ctx.config.speed_50mm ? 200.0 : 100.0;
    double mv_scale = (ctx.config.gain_idx == 0) ? 20.0 : ((ctx.config.gain_idx == 2) ? 62.0 : 40.0);

    int trace_x0 = x + 26;
    ui::draw_calibration_pulse(x + 4, base_y, 4, ctx.config.gain_idx, t.ecg_trace);

    char ltag[24];
    std::snprintf(ltag, sizeof(ltag), "Der. %s", lead_name(lead));
    ui::fill_rect(x + 6, y + 4, 62, 14, t.surface);
    font::draw_line(ltag, static_cast<float>(x + 10), static_cast<float>(y + 5), 0.54f, true, t.accent, font::Align::Left, 56.0f);

    if (!hide_bpm) {
        char bpm_s[24];
        if (pat.bpm > 0) std::snprintf(bpm_s, sizeof(bpm_s), "%u /dk", static_cast<unsigned>(pat.bpm));
        else std::snprintf(bpm_s, sizeof(bpm_s), "--- /dk");
        ui::fill_rect(x + w - 66, y + 4, 60, 15, t.surface);
        font::draw_line(bpm_s, static_cast<float>(x + w - 10), static_cast<float>(y + 5), 0.60f, true,
                        pat.urgency == Urgency::Critical ? t.danger : t.ok, font::Align::Right, 54.0f);
    }

    int trace_w = (x + w - 4) - trace_x0;
    double window_sec = static_cast<double>(trace_w) / px_per_sec;
    double t_start = ctx.sim_time - window_sec;

    int prev_y = base_y;
    for (int i = 0; i < trace_w; ++i) {
        double ts = t_start + static_cast<double>(i) / px_per_sec;
        double mv = engine::sample_mv(pat, lead, ts, extra_st, k_meq);
        int cy = std::clamp(base_y - static_cast<int>(std::lround(mv * mv_scale)), y + 5, y + h - 5);
        if (i == 0) prev_y = cy;
        if (!theme::is_light(t.mode)) {
            ui::draw_trace_step(trace_x0 + i, prev_y - 1, cy + 1, y + 4, y + h - 5, 2, t.ecg_trace_glow);
        }
        ui::draw_trace_step(trace_x0 + i, prev_y, cy, y + 4, y + h - 5, 2, t.ecg_trace);
        prev_y = cy;
    }

    if (!ctx.frozen) ui::fill_circle(trace_x0 + trace_w - 2, prev_y, 2, t.accent);

    if (draw_caliper && ctx.modal == UiModal::Caliper) {
        const auto& cp = ctx.caliper;
        int cx1 = std::clamp(cp.x1, trace_x0, x + w - 4);
        int cx2 = std::clamp(cp.x2, trace_x0, x + w - 4);
        int cy1 = std::clamp(cp.y1, y + 6, y + h - 6);
        int cy2 = std::clamp(cp.y2, y + 6, y + h - 6);
        int lx = std::min(cx1, cx2), rx = std::max(cx1, cx2);
        int ty = std::min(cy1, cy2), by = std::max(cy1, cy2);

        Color c1 = (cp.active_h == 0) ? t.warn : t.ecg_caliper;
        Color c2 = (cp.active_h == 1) ? t.warn : t.ecg_caliper;

        if (cp.mode == CaliperMode::Horizontal || cp.mode == CaliperMode::DualBox) {
            ui::vline(cx1, y + 2, h - 4, c1);
            ui::vline(cx2, y + 2, h - 4, c2);
            ui::hline(lx, y + 23, std::max(1, rx - lx), t.ecg_caliper);
        }
        if (cp.mode == CaliperMode::Vertical || cp.mode == CaliperMode::DualBox) {
            ui::hline(trace_x0, cy1, trace_w, c1);
            ui::hline(trace_x0, cy2, trace_w, c2);
            ui::vline(x + w - 20, ty, std::max(1, by - ty), t.ecg_caliper);
        }

        double dt_ms = (static_cast<double>(rx - lx) / px_per_sec) * 1000.0;
        int est_bpm  = (dt_ms > 120.0) ? static_cast<int>(std::lround(60000.0 / dt_ms)) : 0;
        double dv_mv = static_cast<double>(by - ty) / mv_scale;
        double dv_mm = dv_mv * 10.0;

        char cbuf[80];
        if (cp.mode == CaliperMode::Horizontal) {
            if (est_bpm > 0 && est_bpm <= 300)
                std::snprintf(cbuf, sizeof(cbuf), "Yatay: %d ms (%.1f kk) · ~%d /dk", static_cast<int>(std::lround(dt_ms)), dt_ms / 40.0, est_bpm);
            else
                std::snprintf(cbuf, sizeof(cbuf), "Yatay: %d ms (%.1f küçük kare)", static_cast<int>(std::lround(dt_ms)), dt_ms / 40.0);
        } else if (cp.mode == CaliperMode::Vertical) {
            std::snprintf(cbuf, sizeof(cbuf), "Dikey: %.1f mm (%.2f mV)", dv_mm, dv_mv);
        } else {
            std::snprintf(cbuf, sizeof(cbuf), "%d ms (%d/dk) · %.1f mm (%.2f mV)",
                          static_cast<int>(std::lround(dt_ms)), est_bpm, dv_mm, dv_mv);
        }
        ui::draw_card(x + 74, y + 3, 246, 17, t.ecg_caliper, t.surface, t.ecg_bg);
        font::draw_line(cbuf, static_cast<float>(x + 197), static_cast<float>(y + 5), 0.52f, true, t.ecg_caliper, font::Align::Center, 238.0f);
    }
}

void render_12lead_grid(const UiContext& ctx, const EcgPattern& pat, int x, int y, int w, int h, const ThemeTokens& t) {
    GridMode g12 = (ctx.config.grid_mode == GridMode::Plain) ? GridMode::Plain : GridMode::Major5mm;
    ui::draw_ecg_grid(x, y, w, h, 4, t, g12);
    draw_strip_border(x, y, w, h, t.border_strong);

    int col_w = w / 4;
    int row_h = h / 3;
    static constexpr LeadId kOrder[3][4] = {
        { LeadId::I,   LeadId::aVR, LeadId::V1, LeadId::V4 },
        { LeadId::II,  LeadId::aVL, LeadId::V2, LeadId::V5 },
        { LeadId::III, LeadId::aVF, LeadId::V3, LeadId::V6 }
    };

    double px_per_sec = 58.0;
    double mv_scale   = 15.5;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            LeadId ld = kOrder[r][c];
            int cx = x + c * col_w;
            int cy = y + r * row_h;
            if (c > 0) ui::vline(cx, cy + 2, row_h - 4, t.border);
            if (r > 0) ui::hline(cx + 2, cy, col_w - 4, t.border);

            auto lg = engine::compute_lead_gains(pat, ld);
            bool abn = (std::abs(lg.st_mv) >= 0.16) || lg.coved_brug || lg.dewinter;
            font::draw_line(lead_name(ld), static_cast<float>(cx + 4), static_cast<float>(cy + 2),
                            0.52f, true, abn ? t.danger : t.accent, font::Align::Left, 28.0f);

            int base_y = cy + (row_h * 58) / 100;
            int draw_w = col_w - 6;
            double t0 = ctx.sim_time - static_cast<double>(draw_w) / px_per_sec;
            int py = base_y;
            for (int i = 0; i < draw_w; ++i) {
                double mv = engine::sample_mv(pat, ld, t0 + static_cast<double>(i) / px_per_sec);
                int ny = std::clamp(base_y - static_cast<int>(std::lround(mv * mv_scale)), cy + 4, cy + row_h - 4);
                if (i == 0) py = ny;
                ui::draw_trace_step(cx + 3 + i, py, ny, cy + 3, cy + row_h - 3, 1, t.ecg_trace);
                py = ny;
            }
        }
    }
}

void render_compare_top(const UiContext& ctx, const ThemeTokens& t) {
    const auto& cp = kComparePairs[static_cast<size_t>(ctx.compare_idx) % kComparePairCount];
    const EcgPattern& pa = *find_pattern_by_id(cp.id_a);
    const EcgPattern& pb = *find_pattern_by_id(cp.id_b);

    auto draw_half = [&](const EcgPattern& pat, const char* tag, int y, int h, Color trace_clr) {
        ui::draw_ecg_grid(8, y, 384, h, 4, t, ctx.config.grid_mode);
        draw_strip_border(8, y, 384, h, t.border_strong);

        int base_y = y + (h * 58) / 100;
        double px_per_sec = 100.0;
        double mv_scale   = 25.0;
        int tx0 = 14, tw = 374;
        double t0 = ctx.sim_time - static_cast<double>(tw) / px_per_sec;
        int py = base_y;
        for (int i = 0; i < tw; ++i) {
            double mv = engine::sample_mv(pat, cp.lead, t0 + static_cast<double>(i) / px_per_sec);
            int ny = std::clamp(base_y - static_cast<int>(std::lround(mv * mv_scale)), y + 4, y + h - 4);
            if (i == 0) py = ny;
            ui::draw_trace_step(tx0 + i, py, ny, y + 3, y + h - 3, 2, trace_clr);
            py = ny;
        }
        char hdr[64];
        std::snprintf(hdr, sizeof(hdr), "%s: %s (%s)", tag, pat.name_tr, lead_name(cp.lead));
        ui::fill_rect(12, y + 3, 250, 15, t.surface);
        font::draw_line(hdr, 16.0f, static_cast<float>(y + 4), 0.52f, true, trace_clr, font::Align::Left, 242.0f);
    };

    draw_half(pa, "A", 28,  77, t.ecg_trace);
    draw_half(pb, "B", 109, 77, t.ecg_trace_b);

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    font::draw_line(cp.title, 18.0f, 195.0f, 0.64f, true, t.accent, font::Align::Left, 366.0f);
    font::draw_line(cp.diff[0], 18.0f, 213.0f, 0.52f, false, t.text_secondary, font::Align::Left, 366.0f);
}

void render_combo_ap_top(const UiContext& ctx, const ResolvedLab& rl, const ThemeTokens& t) {
    bool show_ap = ctx.combo_lab.show_ap || (ctx.active_tab == MainTab::Atlas);

    if (!show_ap) {
        render_single_strip(ctx, rl.pat, rl.pat.showcase_lead, rl.extra_st_mv, rl.k_meq, 8, 28, 384, 158, t, false, true);
    } else {
        int ay = 28, ah = 68;
        ui::draw_ecg_grid(8, ay, 384, ah, 4, t, GridMode::Major5mm);
        draw_strip_border(8, ay, 384, ah, t.border_strong);

        int tx0 = 34, tw = 354;
        double px_per_sec = ctx.config.speed_50mm ? 200.0 : 100.0;
        double t0 = ctx.sim_time - static_cast<double>(tw) / px_per_sec;

        auto map_ap_y = [&](double mv) -> int {
            double norm = (mv - (-100.0)) / 140.0;
            return std::clamp(ay + ah - 6 - static_cast<int>(std::lround(norm * (ah - 14))), ay + 5, ay + ah - 5);
        };
        ui::hline(tx0, map_ap_y(0.0), tw, t.border);

        int py = map_ap_y(-90.0);
        for (int i = 0; i < tw; ++i) {
            double ap_mv = engine::sample_action_potential(t0 + static_cast<double>(i) / px_per_sec, rl);
            int ny = map_ap_y(ap_mv);
            if (i == 0) py = ny;
            ui::draw_trace_step(tx0 + i, py, ny, ay + 4, ay + ah - 4, 2, t.ecg_trace_b);
            py = ny;
        }
        ui::fill_rect(12, ay + 3, 186, 13, t.surface);
        font::draw_line("Aksiyon Potansiyeli (Faz 0-4)", 16.0f, static_cast<float>(ay + 4), 0.50f, true, t.ecg_trace_b, font::Align::Left, 180.0f);
        font::draw_line("+20", 30.0f, static_cast<float>(ay + 12), 0.44f, false, t.text_muted, font::Align::Right, 20.0f);
        font::draw_line("-90", 30.0f, static_cast<float>(ay + ah - 14), 0.44f, false, t.text_muted, font::Align::Right, 20.0f);

        render_single_strip(ctx, rl.pat, rl.pat.showcase_lead, rl.extra_st_mv, rl.k_meq, 8, 100, 384, 86, t, false, false);
    }

    bool has_alert = (rl.alert_tr && rl.alert_tr[0] != '\0');
    Color bdr = has_alert ? urgency_color(rl.alert_level, t) : t.border;
    ui::draw_card(8, 190, 384, 44, bdr, t.surface, t.bg);

    if (ctx.active_tab == MainTab::Atlas) {
        if (const auto* tp = ctx.current_atlas_topic()) {
            font::draw_line(tp->title, 16.0f, 195.0f, 0.64f, true, t.accent, font::Align::Left, 368.0f);
            font::draw_line("Faz 0=QRS  ·  Faz 2=ST segmenti  ·  Faz 3=T dalgası  ·  Faz 4=İstirahat",
                            16.0f, 214.0f, 0.50f, false, t.text_secondary, font::Align::Left, 368.0f);
        }
        return;
    }

    char top_line[96];
    std::snprintf(top_line, sizeof(top_line), "%s + %s + %s  (K+:%.1f · %u/dk)",
                  engine::lab_rhythm_name(ctx.combo_lab.base_rhythm),
                  engine::lab_cond_name(ctx.combo_lab.second_cond),
                  engine::lab_drug_name(ctx.combo_lab.drug),
                  static_cast<double>(rl.k_meq),
                  static_cast<unsigned>(rl.pat.bpm));
    font::draw_line(top_line, 16.0f, 195.0f, 0.52f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line(has_alert ? rl.alert_tr : rl.summary_tr,
                    16.0f, 213.0f, 0.52f, has_alert,
                    has_alert ? urgency_color(rl.alert_level, t) : t.text_secondary, font::Align::Left, 368.0f);
}

void render_wiggers_top(const UiContext& ctx, const ThemeTokens& t) {
    int py0 = 28, ph = 92;
    ui::draw_ecg_grid(8, py0, 384, ph, 4, t, GridMode::Major5mm);
    draw_strip_border(8, py0, 384, ph, t.border_strong);

    int tx0 = 34, tw = 354;
    double px_per_sec = 100.0;
    double t0 = ctx.sim_time - static_cast<double>(tw) / px_per_sec;

    auto map_p = [&](double mmhg) -> int {
        double n = std::clamp(mmhg / 145.0, 0.0, 1.0);
        return std::clamp(py0 + ph - 6 - static_cast<int>(std::lround(n * (ph - 16))), py0 + 5, py0 + ph - 5);
    };

    int prev_lv = map_p(8.0), prev_ao = map_p(80.0);
    for (int i = 0; i < tw; ++i) {
        double ts = t0 + static_cast<double>(i) / px_per_sec;
        int lv_y = map_p(engine::sample_wiggers_lv_mmhg(ts, 72.0));
        int ao_y = map_p(engine::sample_wiggers_aorta_mmhg(ts, 72.0, 120.0, 80.0));
        if (i == 0) { prev_lv = lv_y; prev_ao = ao_y; }
        ui::draw_trace_step(tx0 + i, prev_lv, lv_y, py0 + 4, py0 + ph - 4, 2, t.ecg_caliper);
        ui::draw_trace_step(tx0 + i, prev_ao, ao_y, py0 + 4, py0 + ph - 4, 2, t.ecg_trace_b);
        prev_lv = lv_y; prev_ao = ao_y;
    }

    ui::fill_rect(12, py0 + 3, 210, 13, t.surface);
    font::draw_line("Wiggers: Aort (Kırmızı) · LV (Mavi)", 16.0f, static_cast<float>(py0 + 4), 0.50f, true, t.text_primary, font::Align::Left, 204.0f);
    font::draw_line("120", 30.0f, static_cast<float>(map_p(120.0) - 4), 0.44f, false, t.text_muted, font::Align::Right, 20.0f);
    font::draw_line("80",  30.0f, static_cast<float>(map_p(80.0) - 4),  0.44f, false, t.text_muted, font::Align::Right, 20.0f);
    font::draw_line("0",   30.0f, static_cast<float>(py0 + ph - 13),    0.44f, false, t.text_muted, font::Align::Right, 20.0f);

    render_single_strip(ctx, kEcgCatalog[0], LeadId::II, 0.0, 4.2, 8, 124, 384, 62, t, false, false);

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    font::draw_line("Canlı Kalp Döngüsü · QRS = S1 (Mitral Kapanır) · T Sonu = S2 (Aort Kapanır)",
                    16.0f, 196.0f, 0.50f, true, t.accent, font::Align::Left, 368.0f);
    font::draw_line("Aortta dikrotik çentik = Aort kapağının kapandığı an (Sistol -> Diyastol)",
                    16.0f, 214.0f, 0.50f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_hemo_top(const UiContext& ctx, const ThemeTokens& t) {
    HemoMetrics hm = engine::compute_hemodynamics(ctx.hemo);

    int wx = 8, wy = 28, ww = 250, wh = 98;
    ui::draw_ecg_grid(wx, wy, ww, wh, 4, t, GridMode::Major5mm);
    draw_strip_border(wx, wy, ww, wh, t.border_strong);

    double px_per_sec = 92.0;
    double t0 = ctx.sim_time - static_cast<double>(ww - 12) / px_per_sec;
    auto map_bp = [&](double mmhg) -> int {
        double n = std::clamp((mmhg - 20.0) / 210.0, 0.0, 1.0);
        return std::clamp(wy + wh - 6 - static_cast<int>(std::lround(n * (wh - 16))), wy + 5, wy + wh - 5);
    };
    int py = map_bp(hm.dbp);
    for (int i = 0; i < ww - 10; ++i) {
        double ts = t0 + static_cast<double>(i) / px_per_sec;
        double bp = engine::sample_wiggers_aorta_mmhg(ts, static_cast<double>(hm.eff_hr), static_cast<double>(hm.sbp), static_cast<double>(hm.dbp));
        int ny = map_bp(bp);
        if (i == 0) py = ny;
        ui::draw_trace_step(wx + 5 + i, py, ny, wy + 4, wy + wh - 4, 2, t.ecg_trace_b);
        py = ny;
    }
    ui::fill_rect(wx + 4, wy + 3, 140, 13, t.surface);
    font::draw_line("Arteriyel Basınç (ABP)", static_cast<float>(wx + 8), static_cast<float>(wy + 4), 0.50f, true, t.ecg_trace_b, font::Align::Left, 134.0f);

    EcgPattern hr_pat = kEcgCatalog[0];
    hr_pat.bpm = static_cast<uint16_t>(hm.eff_hr);
    render_single_strip(ctx, hr_pat, LeadId::II, 0.0, 4.2, wx, 130, ww, 56, t, true, false);

    Color uc = urgency_color(hm.urgency, t);
    ui::draw_card(264, 28, 128, 158, uc, t.surface, t.bg);
    font::draw_line("KAN BASINCI", 274.0f, 35.0f, 0.50f, true, t.text_muted, font::Align::Left, 108.0f);
    char bp_s[24];
    std::snprintf(bp_s, sizeof(bp_s), "%d/%d", hm.sbp, hm.dbp);
    font::draw_line(bp_s, 274.0f, 48.0f, 1.05f, true, uc, font::Align::Left, 114.0f);

    char map_s[24];
    std::snprintf(map_s, sizeof(map_s), "MAP: %d mmHg", hm.map);
    font::draw_line(map_s, 274.0f, 76.0f, 0.58f, true, t.text_primary, font::Align::Left, 112.0f);
    ui::hline(274, 94, 108, t.border);

    char co_s[24], sv_s[24], svr_s[24], hr_s[24];
    std::snprintf(co_s,  sizeof(co_s),  "CO:  %.1f L/dk", static_cast<double>(hm.co_lpm));
    std::snprintf(sv_s,  sizeof(sv_s),  "SV:  %d mL", hm.sv_ml);
    std::snprintf(svr_s, sizeof(svr_s), "SVR: %d", hm.svr_dyn);
    std::snprintf(hr_s,  sizeof(hr_s),  "HR:  %d /dk", hm.eff_hr);
    font::draw_line(co_s,  274.0f, 100.0f, 0.56f, true,  t.accent, font::Align::Left, 112.0f);
    font::draw_line(sv_s,  274.0f, 118.0f, 0.54f, false, t.text_secondary, font::Align::Left, 112.0f);
    font::draw_line(svr_s, 274.0f, 136.0f, 0.54f, false, t.text_secondary, font::Align::Left, 112.0f);
    font::draw_line(hr_s,  274.0f, 154.0f, 0.54f, true,  t.ok, font::Align::Left, 112.0f);

    ui::draw_card(8, 190, 384, 44, uc, t.surface, t.bg);
    font::draw_line(hm.status_tr, 16.0f, 195.0f, 0.62f, true, uc, font::Align::Left, 368.0f);
    const char* sub = (hm.alert_tr && hm.alert_tr[0]) ? hm.alert_tr : "BP = CO × SVR  ·  Önyük, kontraktilite, SVR veya ilaç uygula.";
    font::draw_line(sub, 16.0f, 213.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
}

void render_wall_map_top(const UiContext& ctx, const ThemeTokens& t) {
    const auto& info = kLeadWallMap[static_cast<size_t>(ctx.wall_lead_idx) % 12u];
    const EcgPattern& mi_pat = *find_pattern_by_id(info.sample_mi_id);

    ui::draw_card(8, 28, 236, 158, t.border, t.surface, t.bg);
    font::draw_line("12-Derivasyon Koroner Haritası", 16.0f, 34.0f, 0.58f, true, t.text_primary, font::Align::Left, 220.0f);
    static constexpr LeadId kOrder[3][4] = {
        { LeadId::I,   LeadId::aVR, LeadId::V1, LeadId::V4 },
        { LeadId::II,  LeadId::aVL, LeadId::V2, LeadId::V5 },
        { LeadId::III, LeadId::aVF, LeadId::V3, LeadId::V6 }
    };
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) {
            LeadId ld = kOrder[r][c];
            int cx = 14 + c * 56;
            int cy = 54 + r * 42;
            bool is_sel = (static_cast<int>(ld) == ctx.wall_lead_idx);
            auto lg = engine::compute_lead_gains(mi_pat, ld);
            bool is_elev = (lg.st_mv >= 0.16);
            bool is_recp = (lg.st_mv <= -0.14);

            Color bdr = is_sel ? t.text_primary : (is_elev ? t.danger : (is_recp ? t.ecg_caliper : t.border));
            Color fl  = is_elev ? blend_color(t.surface, t.danger, 65)
                      : (is_recp ? blend_color(t.surface, t.ecg_caliper, 45) : t.bg);
            ui::draw_card(cx, cy, 52, 36, bdr, fl, t.surface);
            font::draw_line(lead_name(ld), static_cast<float>(cx + 26), static_cast<float>(cy + 6),
                            0.64f, true, is_elev ? t.danger : (is_recp ? t.ecg_caliper : t.text_primary), font::Align::Center, 46.0f);
            const char* tag = is_elev ? "ST↑" : (is_recp ? "Resip↓" : "");
            if (tag[0]) font::draw_line(tag, static_cast<float>(cx + 26), static_cast<float>(cy + 22), 0.46f, true, is_elev ? t.danger : t.ecg_caliper, font::Align::Center, 46.0f);
        }
    }

    ui::draw_card(250, 28, 142, 158, t.accent, t.surface, t.bg);
    char lhdr[24];
    std::snprintf(lhdr, sizeof(lhdr), "Derivasyon %s", lead_name(info.lead));
    font::draw_line(lhdr, 258.0f, 36.0f, 0.72f, true, t.accent, font::Align::Left, 126.0f);
    ui::hline(258, 54, 126, t.border);

    font::draw_line("MİYOKARD DUVARI", 258.0f, 60.0f, 0.46f, true, t.text_muted, font::Align::Left, 126.0f);
    font::draw_line(info.wall_tr, 258.0f, 72.0f, 0.60f, true, t.text_primary, font::Align::Left, 126.0f);

    font::draw_line("KORONER ARTER", 258.0f, 94.0f, 0.46f, true, t.text_muted, font::Align::Left, 126.0f);
    font::draw_line(info.artery_tr, 258.0f, 106.0f, 0.58f, true, t.danger, font::Align::Left, 126.0f);

    font::draw_line("RESİPROKAL ST↓", 258.0f, 128.0f, 0.46f, true, t.text_muted, font::Align::Left, 126.0f);
    font::draw_line(info.reciprocal_tr, 258.0f, 140.0f, 0.58f, true, t.ecg_caliper, font::Align::Left, 126.0f);

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    font::draw_line("Kırmızı = Primer ST↑ Bölgesi   ·   Mavi = Resiprokal ST↓ Bölgesi",
                    200.0f, 197.0f, 0.54f, true, t.text_primary, font::Align::Center, 370.0f);
    font::draw_line("Alt ekrandan derivasyon seç veya ilgili STEMI'yi Kütüphanede aç!",
                    200.0f, 214.0f, 0.50f, false, t.text_secondary, font::Align::Center, 370.0f);
}

void render_axis_wheel_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(10, 28, 380, 204, t.border, t.surface, t.bg);
    int deg = engine::axis_from_i_avf(ctx.axis_i_sign, ctx.axis_avf_sign);
    const char* cls = engine::classify_axis_tr(deg);

    int cx = 116, cy = 132, r = 68;
    ui::fill_circle(cx, cy, r + 2, t.border_strong);
    ui::fill_circle(cx, cy, r, t.ecg_bg);

    static constexpr int kAngles[6] = {0, 30, 60, 90, 120, 150};
    for (int a : kAngles) {
        double rad = static_cast<double>(a) * (engine::kPi / 180.0);
        int dx = static_cast<int>(std::lround(std::cos(rad) * (r - 2)));
        int dy = static_cast<int>(std::lround(std::sin(rad) * (r - 2)));
        ui::draw_line(cx - dx, cy - dy, cx + dx, cy + dy, 1, t.ecg_grid_major);
    }
    for (int a = -30; a <= 90; a += 4) {
        double rad = static_cast<double>(a) * (engine::kPi / 180.0);
        int px = cx + static_cast<int>(std::lround(std::cos(rad) * (r - 2)));
        int py = cy + static_cast<int>(std::lround(std::sin(rad) * (r - 2)));
        ui::fill_rect(px - 1, py - 1, 3, 3, t.ok);
    }

    font::draw_line("I 0°",    static_cast<float>(cx + r + 5),  static_cast<float>(cy - 5),      0.48f, true, t.text_secondary, font::Align::Left, 36.0f);
    font::draw_line("aVF +90°",static_cast<float>(cx),          static_cast<float>(cy + r + 4),  0.48f, true, t.text_secondary, font::Align::Center, 56.0f);
    font::draw_line("-90°",    static_cast<float>(cx),          static_cast<float>(cy - r - 14), 0.48f, true, t.text_muted, font::Align::Center, 40.0f);
    font::draw_line("±180°",   static_cast<float>(cx - r - 4),  static_cast<float>(cy - 5),      0.48f, true, t.text_muted, font::Align::Right, 38.0f);

    double vrad = static_cast<double>(deg) * (engine::kPi / 180.0);
    int vx = cx + static_cast<int>(std::lround(std::cos(vrad) * (r - 10)));
    int vy = cy + static_cast<int>(std::lround(std::sin(vrad) * (r - 10)));
    Color vclr = (deg >= -30 && deg <= 90) ? t.ok : ((deg < -30 && deg >= -90) ? t.warn : t.danger);
    ui::draw_line(cx, cy, vx, vy, 3, vclr);
    ui::fill_circle(vx, vy, 4, vclr);
    ui::fill_circle(cx, cy, 3, t.text_primary);

    ui::draw_card(224, 38, 156, 184, t.border, t.bg, t.surface);
    font::draw_line("Heksaksiyel Aks", 232.0f, 45.0f, 0.62f, true, t.text_muted, font::Align::Left, 140.0f);
    char dstr[20];
    std::snprintf(dstr, sizeof(dstr), "%+d°", deg);
    font::draw_line(dstr, 232.0f, 62.0f, 1.20f, true, vclr, font::Align::Left, 130.0f);
    font::draw_line(cls, 232.0f, 90.0f, 0.56f, true, t.text_primary, font::Align::Left, 144.0f);
    ui::hline(232, 108, 140, t.border);

    EcgPattern axp = kEcgCatalog[0];
    axp.axis_deg = static_cast<int16_t>(deg);
    LeadId ml[2] = {LeadId::I, LeadId::aVF};
    for (int k = 0; k < 2; ++k) {
        int my = 114 + k * 52;
        ui::draw_ecg_grid(232, my, 140, 44, 4, t, GridMode::Major5mm);
        font::draw_line(lead_name(ml[k]), 236.0f, static_cast<float>(my + 2), 0.50f, true, t.accent, font::Align::Left, 28.0f);
        int by = my + 24, py = by;
        for (int i = 0; i < 134; ++i) {
            double mv = engine::sample_mv(axp, ml[k], ctx.sim_time - 1.2 + i / 95.0);
            int ny = std::clamp(by - static_cast<int>(std::lround(mv * 16.0)), my + 4, my + 40);
            if (i == 0) py = ny;
            ui::draw_trace_step(235 + i, py, ny, my + 3, my + 41, 1, t.ecg_trace);
            py = ny;
        }
    }
}

void render_qtc_top(const UiContext& ctx, const ThemeTokens& t) {
    ui::draw_card(12, 30, 376, 200, t.border, t.surface, t.bg);
    int baz = engine::compute_qtc_bazett(ctx.qtc_qt_ms, ctx.qtc_bpm);
    int fri = engine::compute_qtc_fridericia(ctx.qtc_qt_ms, ctx.qtc_bpm);
    Color rclr = (baz >= 500) ? t.danger : ((baz >= 450) ? t.warn : t.ok);
    const char* risk_tr = (baz >= 500) ? "KRİTİK UZUN QT — Torsades Riski!"
                        : ((baz >= 450) ? "Sınırda / Uzamış QTc — İlaç & K+/Mg++ Bak"
                                        : "Normal QTc Aralığı (<450 ms)");

    font::draw_line("QTc & Risk Hesaplayıcı", 24.0f, 40.0f, 0.72f, true, t.text_primary, font::Align::Left, 220.0f);
    char inp[48];
    std::snprintf(inp, sizeof(inp), "QT: %d ms · Nabız: %d /dk", ctx.qtc_qt_ms, ctx.qtc_bpm);
    font::draw_line(inp, 376.0f, 42.0f, 0.58f, true, t.text_secondary, font::Align::Right, 170.0f);
    ui::hline(24, 58, 352, t.border);

    ui::draw_card(24, 68, 170, 74, rclr, t.bg, t.surface);
    font::draw_line("Bazett QTc (Standart)", 34.0f, 75.0f, 0.56f, true, t.text_muted, font::Align::Left, 150.0f);
    char bstr[24], fstr[24];
    std::snprintf(bstr, sizeof(bstr), "%d ms", baz);
    std::snprintf(fstr, sizeof(fstr), "%d ms", fri);
    font::draw_line(bstr, 34.0f, 94.0f, 1.25f, true, rclr, font::Align::Left, 150.0f);

    ui::draw_card(206, 68, 170, 74, t.border, t.bg, t.surface);
    font::draw_line("Fridericia QTc (Hızlı/Yavaş)", 216.0f, 75.0f, 0.54f, true, t.text_muted, font::Align::Left, 154.0f);
    font::draw_line(fstr, 216.0f, 94.0f, 1.25f, true, t.accent, font::Align::Left, 150.0f);

    int bx = 24, by = 158, bw = 352, bh = 16;
    int w_ok   = (bw * 130) / 240;
    int w_warn = (bw * 50)  / 240;
    ui::fill_rect(bx, by, w_ok, bh, t.ok);
    ui::fill_rect(bx + w_ok, by, w_warn, bh, t.warn);
    ui::fill_rect(bx + w_ok + w_warn, by, bw - w_ok - w_warn, bh, t.danger);

    int mx = bx + ((std::clamp(baz, 320, 560) - 320) * bw) / 240;
    ui::fill_rect(mx - 2, by - 4, 5, bh + 8, t.text_primary);

    font::draw_line("320", static_cast<float>(bx), static_cast<float>(by + 20), 0.50f, false, t.text_muted, font::Align::Left, 32.0f);
    font::draw_line("450", static_cast<float>(bx + w_ok), static_cast<float>(by + 20), 0.50f, true, t.text_secondary, font::Align::Center, 32.0f);
    font::draw_line("500", static_cast<float>(bx + w_ok + w_warn), static_cast<float>(by + 20), 0.50f, true, t.danger, font::Align::Center, 32.0f);
    font::draw_line("560 ms", static_cast<float>(bx + bw), static_cast<float>(by + 20), 0.50f, false, t.text_muted, font::Align::Right, 48.0f);
    font::draw_line(risk_tr, 200.0f, 202.0f, 0.64f, true, rclr, font::Align::Center, 356.0f);
}

void render_settings_preview_top(const UiContext& ctx, const ThemeTokens& t) {
    render_single_strip(ctx, kEcgCatalog[0], LeadId::II, 0.0, 4.2, 8, 28, 384, 152, t, false, false);
    ui::draw_card(8, 184, 384, 50, t.border, t.surface, t.bg);
    char line1[80];
    std::snprintf(line1, sizeof(line1), "Tema: %s  ·  Izgara: %s",
                  theme::theme_name_tr(ctx.config.theme), theme::grid_mode_name(ctx.config.grid_mode));
    font::draw_line(line1, 18.0f, 192.0f, 0.64f, true, t.accent, font::Align::Left, 366.0f);
    font::draw_line("EKG3DS v2.0 · 72 Vaka · Dolaşım/Tansiyon · 16 İlaç · 2D Pergel",
                    18.0f, 211.0f, 0.52f, false, t.text_secondary, font::Align::Left, 366.0f);
}

} // namespace

void render_top(const UiContext& ctx, int stereo_px) {
    ThemeTokens t = theme::make_tokens(ctx.config.theme);
    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
    ui::fill_rect(0, 0, theme::kTopWidth, theme::kTopHeight, t.bg);

    render_top_bar(ctx, t);

    ui::set_stereo_offset(stereo_px);
    font::set_stereo_offset(stereo_px);

    if (ctx.modal == UiModal::Settings) {
        render_settings_preview_top(ctx, t);
        ui::set_stereo_offset(0); font::set_stereo_offset(0);
        return;
    }

    if (ctx.active_tab == MainTab::Library && ctx.lib_compare && ctx.modal == UiModal::None) {
        render_compare_top(ctx, t);
        ui::set_stereo_offset(0); font::set_stereo_offset(0);
        return;
    }

    if (ctx.active_tab == MainTab::Atlas && ctx.modal == UiModal::None) {
        if (const auto* dr = ctx.current_drug_card()) {
            ComboLabState tmp{};
            tmp.drug = dr->lab_link;
            ResolvedLab rl = engine::resolve_combo_lab(tmp);
            render_single_strip(ctx, rl.pat, rl.pat.showcase_lead, rl.extra_st_mv, rl.k_meq, 8, 28, 384, 158, t, false, false);
            ui::draw_card(8, 190, 384, 44, t.accent, t.surface, t.bg);
            font::draw_line(dr->name, 16.0f, 195.0f, 0.62f, true, t.accent, font::Align::Left, 240.0f);
            font::draw_line(dr->cls,  384.0f, 196.0f, 0.50f, true, t.text_muted, font::Align::Right, 134.0f);
            font::draw_line(dr->ecg_effect, 16.0f, 213.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
            ui::set_stereo_offset(0); font::set_stereo_offset(0);
            return;
        }
        if (const auto* tp = ctx.current_atlas_topic()) {
            if (tp->visual == AtlasVisual::ActionPot) {
                ComboLabState tmp{};
                ResolvedLab rl = engine::resolve_combo_lab(tmp);
                render_combo_ap_top(ctx, rl, t);
                ui::set_stereo_offset(0); font::set_stereo_offset(0);
                return;
            }
            if (tp->visual == AtlasVisual::WiggersCycle) {
                render_wiggers_top(ctx, t);
                ui::set_stereo_offset(0); font::set_stereo_offset(0);
                return;
            }
            if (tp->visual == AtlasVisual::BpWave) {
                render_hemo_top(ctx, t);
                ui::set_stereo_offset(0); font::set_stereo_offset(0);
                return;
            }
        }
    }

    if (ctx.active_tab == MainTab::Lab && ctx.modal != UiModal::GlobalSearch) {
        if (ctx.lab_sub == LabSubMode::ComboEcg) {
            ResolvedLab rl = engine::resolve_combo_lab(ctx.combo_lab);
            render_combo_ap_top(ctx, rl, t);
            ui::set_stereo_offset(0); font::set_stereo_offset(0);
            return;
        }
        if (ctx.lab_sub == LabSubMode::BloodP) {
            render_hemo_top(ctx, t);
            ui::set_stereo_offset(0); font::set_stereo_offset(0);
            return;
        }
        if (ctx.lab_sub == LabSubMode::Tools) {
            if (ctx.quick_tool == QuickToolKind::WallMap) { render_wall_map_top(ctx, t); ui::set_stereo_offset(0); font::set_stereo_offset(0); return; }
            if (ctx.quick_tool == QuickToolKind::Axis)    { render_axis_wheel_top(ctx, t); ui::set_stereo_offset(0); font::set_stereo_offset(0); return; }
            if (ctx.quick_tool == QuickToolKind::Qtc)     { render_qtc_top(ctx, t); ui::set_stereo_offset(0); font::set_stereo_offset(0); return; }

            const auto& tree = kDecisionTrees[static_cast<size_t>(ctx.compass_tree) % kDecisionTreeCount];
            const EcgPattern* cp = &kEcgCatalog[0];
            if (ctx.compass_node < 0) {
                int ridx = std::clamp(-1 - ctx.compass_node, 0, 4);
                if (const auto* found = find_pattern_by_id(tree.results[ridx].pattern_id)) cp = found;
            }
            render_single_strip(ctx, *cp, cp->showcase_lead, 0.0, 4.2, 8, 28, 384, 158, t, false, true);
            ui::draw_card(8, 190, 384, 44, t.accent, t.surface, t.bg);
            if (ctx.compass_node < 0) {
                int ridx = std::clamp(-1 - ctx.compass_node, 0, 4);
                font::draw_line(tree.results[ridx].title,   16.0f, 195.0f, 0.62f, true, t.accent, font::Align::Left, 368.0f);
                font::draw_line(tree.results[ridx].summary, 16.0f, 213.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
            } else {
                font::draw_line(tree.name, 16.0f, 195.0f, 0.64f, true, t.accent, font::Align::Left, 368.0f);
                font::draw_line(tree.nodes[ctx.compass_node].question, 16.0f, 213.0f, 0.54f, false, t.text_primary, font::Align::Left, 368.0f);
            }
            ui::set_stereo_offset(0); font::set_stereo_offset(0);
            return;
        }
    }

    const EcgPattern& pat = ctx.current_display_pattern();
    bool is_quiz_blind = (ctx.active_tab == MainTab::Quiz && ctx.quiz.active && !ctx.quiz.answered && !ctx.quiz.finished && ctx.modal != UiModal::GlobalSearch);

    if (ctx.current_use_12lead()) {
        render_12lead_grid(ctx, pat, 8, 28, 384, 158, t);
    } else {
        render_single_strip(ctx, pat, ctx.current_lead(), 0.0, 4.2, 8, 28, 384, 158, t, is_quiz_blind, true);
    }

    ui::draw_card(8, 190, 384, 44, t.border, t.surface, t.bg);
    if (ctx.active_tab == MainTab::Quiz && ctx.quiz.active) {
        if (ctx.quiz.finished) {
            char fbuf[72];
            std::snprintf(fbuf, sizeof(fbuf), "Quiz Bitti!  Skor: %u  ·  Doğru: %u/%d",
                          static_cast<unsigned>(ctx.quiz.score),
                          static_cast<unsigned>(ctx.quiz.correct_count), ctx.quiz.question_num);
            font::draw_line(fbuf, 200.0f, 196.0f, 0.70f, true, t.accent, font::Align::Center, 370.0f);
            font::draw_line("İstatistiklerin kaydedildi. Yeni tur için dokun.", 200.0f, 215.0f, 0.54f, false, t.text_secondary, font::Align::Center, 370.0f);
        } else if (!ctx.quiz.answered) {
            char qhdr[72];
            if (ctx.quiz.mode == QuizMode::Emergency) {
                std::snprintf(qhdr, sizeof(qhdr), "ACİL NÖBET · Süre: %dsn · Skor: %u · Kombo ×%u",
                              ctx.quiz.time_left_sec, static_cast<unsigned>(ctx.quiz.score), static_cast<unsigned>(ctx.quiz.combo));
            } else {
                std::snprintf(qhdr, sizeof(qhdr), "Pratik %d/%d · Skor: %u · Kombo ×%u",
                              ctx.quiz.question_num, ctx.quiz.total_questions,
                              static_cast<unsigned>(ctx.quiz.score), static_cast<unsigned>(ctx.quiz.combo));
            }
            font::draw_line(qhdr, 16.0f, 196.0f, 0.60f, true, t.accent, font::Align::Left, 290.0f);
            if (ctx.quiz.mode == QuizMode::Emergency) {
                for (int lv = 0; lv < 3; ++lv) ui::draw_heart(348 + lv * 13, 197, lv < ctx.quiz.lives ? t.danger : t.border);
            }
            font::draw_line("Tanını seç  ·  L: Dondur  ·  R: 12-Der  ·  Y: 2D Pergel",
                            16.0f, 214.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
        } else {
            bool ok = (ctx.quiz.picked_slot == ctx.quiz.current.correct_slot);
            char res[84];
            std::snprintf(res, sizeof(res), "%s %s", ok ? "✓ DOĞRU:" : "✕ DOĞRU CEVAP:", pat.name_tr);
            font::draw_line(res, 16.0f, 195.0f, 0.64f, true, ok ? t.ok : t.danger, font::Align::Left, 368.0f);
            font::draw_line(pat.criteria, 16.0f, 213.0f, 0.54f, false, t.text_secondary, font::Align::Left, 368.0f);
        }
    } else if (ctx.active_tab == MainTab::Atlas) {
        if (const auto* tp = ctx.current_atlas_topic()) {
            ui::draw_card(16, 195, 58, 16, t.accent, t.accent_subtle, t.surface);
            font::draw_line(tp->badge, 45.0f, 197.0f, 0.48f, true, t.accent, font::Align::Center, 54.0f);
            font::draw_line(tp->title, 80.0f, 195.0f, 0.62f, true, t.text_primary, font::Align::Left, 304.0f);
            font::draw_line(tp->subtitle, 16.0f, 214.0f, 0.52f, false, t.text_secondary, font::Align::Left, 368.0f);
        }
    } else {
        Color uc = urgency_color(pat.urgency, t);
        ui::draw_card(14, 195, 50, 16, uc, blend_color(t.surface, uc, 36), t.surface);
        font::draw_line(urgency_name_tr(pat.urgency), 39.0f, 197.0f, 0.48f, true, uc, font::Align::Center, 46.0f);
        font::draw_line(pat.name_tr, 70.0f, 195.0f, 0.62f, true, t.text_primary, font::Align::Left, 206.0f);
        char ints[48];
        std::snprintf(ints, sizeof(ints), "PR:%u QRS:%u QT:%u",
                      static_cast<unsigned>(pat.pr_ms), static_cast<unsigned>(pat.qrs_ms), static_cast<unsigned>(pat.qt_ms));
        font::draw_line(ints, 386.0f, 196.0f, 0.50f, true, t.text_muted, font::Align::Right, 114.0f);
        font::draw_line(pat.criteria, 14.0f, 214.0f, 0.52f, false, t.text_secondary, font::Align::Left, 372.0f);
    }

    ui::set_stereo_offset(0);
    font::set_stereo_offset(0);
}

} // namespace app_ui
} // namespace ekg3ds
