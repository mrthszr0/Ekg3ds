#pragma once

#include "ecg_models.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace ekg3ds {

struct ResolvedLab {
    EcgPattern  pat{};
    float       k_meq       = 4.2f;
    float       extra_st_mv = 0.0f;
    float       apd_scale   = 1.0f;
    float       upstroke_sc = 1.0f;
    const char* summary_tr  = "Normal sinüs fizyolojisi.";
    const char* alert_tr    = "";
    Urgency     alert_level = Urgency::Info;
};

namespace engine {

inline constexpr double kPi = 3.14159265358979323846;

inline double gauss(double x, double mu, double sigma) noexcept {
    if (sigma <= 1e-6) return 0.0;
    double d = (x - mu) / sigma;
    return std::exp(-0.5 * d * d);
}

inline double limb_lead_angle_deg(LeadId lead) noexcept {
    switch (lead) {
        case LeadId::I:   return 0.0;
        case LeadId::II:  return 60.0;
        case LeadId::III: return 120.0;
        case LeadId::aVR: return -150.0;
        case LeadId::aVL: return -30.0;
        case LeadId::aVF: return 90.0;
        default:          return 60.0;
    }
}

struct LeadGains {
    double p_gain     = 1.0;
    double q_gain     = 0.10;
    double r_gain     = 1.0;
    double s_gain     = 0.22;
    double t_gain     = 1.0;
    double st_mv      = 0.0;
    bool   concave_st = false;
    bool   invert_t   = false;
    bool   dewinter   = false;
    bool   coved_brug = false;
    bool   early_rep  = false;
};

inline LeadGains compute_lead_gains(const EcgPattern& pat, LeadId lead, int axis_override = 999) noexcept {
    LeadGains g{};
    int axis = (axis_override != 999) ? axis_override : static_cast<int>(pat.axis_deg);
    uint32_t mf = pat.morph_mask;

    if (static_cast<uint8_t>(lead) < 6u) {
        double ang_deg = limb_lead_angle_deg(lead);
        double qrs_rad = (ang_deg - static_cast<double>(axis)) * (kPi / 180.0);
        double p_rad   = (ang_deg - 55.0) * (kPi / 180.0);
        double t_rad   = (ang_deg - static_cast<double>(axis) * 0.85) * (kPi / 180.0);

        double proj_qrs = std::cos(qrs_rad);
        g.p_gain = std::cos(p_rad);
        g.t_gain = std::cos(t_rad);

        if (proj_qrs >= 0.0) {
            g.r_gain = 0.22 + 0.92 * proj_qrs;
            g.s_gain = 0.14 + 0.25 * (1.0 - proj_qrs);
            g.q_gain = 0.08 * proj_qrs;
        } else {
            double neg = -proj_qrs;
            g.r_gain = 0.18 * (1.0 - neg * 0.8);
            g.s_gain = 0.25 + 0.92 * neg;
            g.q_gain = 0.04;
        }
        if (lead == LeadId::aVR) {
            g.p_gain = -std::abs(g.p_gain);
            g.t_gain = -0.75;
            if (axis > -60 && axis < 140) {
                g.r_gain = 0.12;
                g.s_gain = 0.92;
            }
        }
    } else {
        int v = static_cast<int>(lead) - 6;
        static constexpr double kR[6] = {0.22, 0.45, 0.78, 1.12, 1.26, 1.10};
        static constexpr double kS[6] = {0.98, 0.90, 0.62, 0.34, 0.16, 0.08};
        static constexpr double kQ[6] = {0.00, 0.00, 0.00, 0.04, 0.09, 0.11};
        static constexpr double kP[6] = {0.35, 0.55, 0.65, 0.72, 0.75, 0.70};
        static constexpr double kT[6] = {0.25, 0.75, 0.95, 1.00, 0.95, 0.85};
        g.r_gain = kR[v];
        g.s_gain = kS[v];
        g.q_gain = kQ[v];
        g.p_gain = kP[v];
        g.t_gain = kT[v];
    }

    if (has_mflag(mf, MorphFlag::InvertedP)) g.p_gain = -std::abs(g.p_gain) * 0.85;
    if (has_mflag(mf, MorphFlag::AbsentP))   g.p_gain = 0.0;
    if (has_mflag(mf, MorphFlag::Lvh)) {
        if (lead == LeadId::V1 || lead == LeadId::V2) g.s_gain *= 1.65;
        if (lead == LeadId::V5 || lead == LeadId::V6 || lead == LeadId::aVL) g.r_gain *= 1.65;
    }
    if (has_mflag(mf, MorphFlag::Rvh)) {
        if (lead == LeadId::V1 || lead == LeadId::V2) { g.r_gain = 1.15; g.s_gain = 0.22; }
        if (lead == LeadId::V5 || lead == LeadId::V6) { g.s_gain = 0.75; }
    }
    if (has_mflag(mf, MorphFlag::S1Q3T3)) {
        if (lead == LeadId::I)   { g.s_gain = 0.65; }
        if (lead == LeadId::III) { g.q_gain = 0.48; g.invert_t = true; }
    }
    if (has_mflag(mf, MorphFlag::OldQWave)) {
        if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) {
            g.q_gain = 0.55;
            g.r_gain *= 0.68;
        }
    }
    if (has_mflag(mf, MorphFlag::TcaTox)) {
        if (lead == LeadId::aVR) {
            g.r_gain = 0.82;
            g.s_gain = 0.45;
        }
    }
    if (has_mflag(mf, MorphFlag::LowVoltage)) {
        g.r_gain *= 0.48;
        g.s_gain *= 0.48;
        g.t_gain *= 0.55;
    }

    switch (pat.st_profile) {
        case StProfile::Anterior:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) g.st_mv = 0.34;
            else if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) g.st_mv = -0.14;
            break;
        case StProfile::Anteroseptal:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) g.st_mv = 0.32;
            break;
        case StProfile::Inferior:
            if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) g.st_mv = (lead == LeadId::III) ? 0.36 : 0.28;
            else if (lead == LeadId::I || lead == LeadId::aVL) g.st_mv = -0.22;
            break;
        case StProfile::RightVentricular:
            if (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) g.st_mv = (lead == LeadId::III) ? 0.38 : 0.26;
            else if (lead == LeadId::V1) g.st_mv = 0.24;
            else if (lead == LeadId::I || lead == LeadId::aVL) g.st_mv = -0.22;
            break;
        case StProfile::Lateral:
            if (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6) g.st_mv = 0.30;
            else if (lead == LeadId::III || lead == LeadId::aVF) g.st_mv = -0.18;
            break;
        case StProfile::HighLateral:
            if (lead == LeadId::I || lead == LeadId::aVL) g.st_mv = 0.28;
            else if (lead == LeadId::III || lead == LeadId::aVF) g.st_mv = -0.24;
            break;
        case StProfile::Posterior:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) {
                g.st_mv = -0.26; g.r_gain = 1.05; g.s_gain = 0.18; g.t_gain = 1.15;
            }
            break;
        case StProfile::SubendoIschemia:
            if (lead == LeadId::aVR) g.st_mv = 0.22;
            else if (lead == LeadId::II || lead == LeadId::V3 || lead == LeadId::V4 || lead == LeadId::V5 || lead == LeadId::V6) g.st_mv = -0.22;
            break;
        case StProfile::Pericarditis:
            if (lead == LeadId::aVR || lead == LeadId::V1) g.st_mv = -0.12;
            else { g.st_mv = 0.22; g.concave_st = true; }
            break;
        case StProfile::EarlyRepol:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4 || lead == LeadId::V5) {
                g.st_mv = 0.16; g.concave_st = true; g.early_rep = true; g.t_gain *= 1.35;
            }
            break;
        case StProfile::BrugadaV1V2:
            if (lead == LeadId::V1 || lead == LeadId::V2) { g.coved_brug = true; g.st_mv = 0.30; g.invert_t = true; }
            break;
        case StProfile::LvhStrain:
            if (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6) { g.st_mv = -0.16; g.invert_t = true; }
            break;
        case StProfile::RvhStrain:
            if (lead == LeadId::V1 || lead == LeadId::V2 || lead == LeadId::V3) { g.st_mv = -0.10; g.invert_t = true; }
            break;
        case StProfile::WellensV2V3:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) { g.invert_t = true; g.t_gain = 1.30; }
            break;
        case StProfile::DeWinterV2V4:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4) { g.dewinter = true; g.st_mv = -0.22; g.t_gain = 2.15; }
            break;
        case StProfile::Takotsubo:
            if (lead == LeadId::V2 || lead == LeadId::V3 || lead == LeadId::V4 || lead == LeadId::V5 || lead == LeadId::V6) {
                g.st_mv = 0.14; g.invert_t = true; g.t_gain = 1.35;
            }
            break;
        case StProfile::None:
        default:
            break;
    }

    return g;
}

inline double eval_pqrst_complex(
    double u,
    const EcgPattern& pat,
    LeadId lead,
    const LeadGains& g,
    double pr_sec,
    double qrs_sec,
    double qt_sec,
    bool draw_p,
    bool wide_ectopic,
    bool pacing_spike,
    double extra_st_mv,
    double k_meq,
    double amp_scale = 1.0
) noexcept {
    double v = 0.0;
    uint32_t mf = pat.morph_mask;

    double k_hi = std::max(0.0, (k_meq - 5.2) / 2.8);
    double k_lo = std::max(0.0, (3.5 - k_meq) / 1.2);

    if (k_hi > 0.72 || has_mflag(mf, MorphFlag::SineWaveK)) {
        double w = qrs_sec * 1.45;
        return amp_scale * 0.95 * std::sin((u / std::max(0.14, w)) * kPi) * gauss(u, 0.04, 0.12);
    }

    if (draw_p && !wide_ectopic && std::abs(g.p_gain) > 0.01) {
        double p_amp = 0.14 * g.p_gain * std::max(0.0, 1.0 - k_hi * 1.35);
        double p_sig = 0.022;
        if (has_mflag(mf, MorphFlag::PPulmonale)) { p_amp *= 1.95; p_sig = 0.017; }
        v += p_amp * gauss(u, -pr_sec, p_sig);
        if (has_mflag(mf, MorphFlag::PMitrale)) {
            v += p_amp * 0.90 * gauss(u, -pr_sec + 0.036, 0.018);
        }
        if (has_mflag(mf, MorphFlag::Pericarditis)) {
            double pr_shift = (lead == LeadId::aVR) ? 0.06 : -0.06;
            v += pr_shift * gauss(u, -pr_sec * 0.45, pr_sec * 0.28);
        }
    }

    if (pacing_spike) {
        v += 1.05 * gauss(u, -qrs_sec * 0.56, 0.0022);
    }

    double qrs_w = (wide_ectopic ? 0.155 : qrs_sec) * (1.0 + k_hi * 0.85);
    double s_scale = qrs_w / 0.088;

    if (wide_ectopic) {
        double pol = (lead == LeadId::aVR) ? 1.0 : -1.0;
        if (pat.rhythm == RhythmMode::VtMono || pat.rhythm == RhythmMode::Aivr || pat.rhythm == RhythmMode::AfibWpw) {
            pol = (lead == LeadId::aVR || lead == LeadId::V1) ? 1.0 : -1.0;
        }
        v += pol * 1.15 * gauss(u, 0.0, 0.028 * s_scale);
        v += pol * 0.48 * gauss(u, 0.032 * s_scale, 0.024 * s_scale);
        double t_pos = 0.21 + 0.03 * s_scale;
        v += (-pol) * 0.46 * gauss(u, t_pos, 0.055);
        return v * amp_scale;
    }

    bool is_rbbb = has_mflag(mf, MorphFlag::Rbbb);
    bool is_lbbb = has_mflag(mf, MorphFlag::Lbbb);
    bool is_wpw  = has_mflag(mf, MorphFlag::WpwDelta);

    if (is_wpw) {
        v += 0.34 * g.r_gain * gauss(u, -0.028 * s_scale, 0.018 * s_scale);
    }

    if (is_rbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
        v += 0.55 * gauss(u, -0.026 * s_scale, 0.011 * s_scale);
        v -= 0.42 * gauss(u,  0.000,           0.011 * s_scale);
        v += 0.98 * gauss(u,  0.030 * s_scale, 0.015 * s_scale);
    } else if (is_rbbb && (lead == LeadId::I || lead == LeadId::V5 || lead == LeadId::V6)) {
        v -= g.q_gain * gauss(u, -0.024 * s_scale, 0.008 * s_scale);
        v += g.r_gain * 0.95 * gauss(u, -0.004,    0.012 * s_scale);
        v -= 0.56 * gauss(u,  0.032 * s_scale,     0.020 * s_scale);
    } else if (is_lbbb && (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6)) {
        v += 0.92 * gauss(u, -0.016 * s_scale, 0.016 * s_scale);
        v += 1.02 * gauss(u,  0.022 * s_scale, 0.018 * s_scale);
    } else if (is_lbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
        v += 0.14 * gauss(u, -0.032 * s_scale, 0.009 * s_scale);
        v -= 1.22 * gauss(u,  0.006 * s_scale, 0.022 * s_scale);
    } else {
        v -= g.q_gain * 1.15 * gauss(u, -0.024 * s_scale, 0.0085 * s_scale);
        v += g.r_gain * 1.12 * gauss(u,  0.000,           0.0115 * s_scale);
        v -= g.s_gain * 0.95 * gauss(u,  0.024 * s_scale, 0.0105 * s_scale);
    }

    if (has_mflag(mf, MorphFlag::OsbornJ) && lead != LeadId::aVR) {
        v += 0.36 * gauss(u, 0.044 * s_scale, 0.015);
    }
    if (g.early_rep) {
        v += 0.24 * gauss(u, 0.038 * s_scale, 0.010);
    }
    if (pat.rhythm == RhythmMode::Avrt) {
        v -= 0.12 * gauss(u, 0.095, 0.016);
    }

    double t_center = std::clamp(qt_sec - 0.105, 0.14, 0.46);
    if (has_mflag(mf, MorphFlag::HyperCaShort)) t_center = 0.155;
    if (has_mflag(mf, MorphFlag::HypoCaLongSt)) t_center = 0.385;

    double st_total = g.st_mv + extra_st_mv;

    if (g.coved_brug) {
        v += 0.38 * gauss(u, 0.052, 0.032);
        v -= 0.34 * gauss(u, 0.165, 0.038);
    } else if (g.dewinter) {
        v -= 0.24 * gauss(u, 0.055, 0.022);
        v += 0.72 * gauss(u, 0.195, 0.042);
    } else {
        if (std::abs(st_total) > 0.005) {
            double st_mid = 0.055 + (t_center - 0.055) * 0.42;
            double st_sig = std::max(0.032, (t_center - 0.045) * 0.48);
            v += (g.concave_st ? st_total * 0.85 : st_total) * gauss(u, st_mid + (g.concave_st ? 0.015 : 0.0), st_sig);
        }
        if (has_mflag(mf, MorphFlag::DigoxinScoop) && lead != LeadId::aVR) {
            v -= 0.22 * gauss(u, 0.105, 0.045);
        }

        double t_amp = 0.30 * g.t_gain;
        double t_sig = 0.044;
        if (g.invert_t) t_amp = -std::abs(t_amp);

        if (has_mflag(mf, MorphFlag::SgarbossaMi) && (lead == LeadId::V5 || lead == LeadId::V6 || lead == LeadId::I)) {
            v += 0.28 * gauss(u, 0.11, 0.048);
            t_amp = 0.36;
        } else if (is_lbbb && (lead == LeadId::I || lead == LeadId::aVL || lead == LeadId::V5 || lead == LeadId::V6)) {
            t_amp = -0.34;
            v -= 0.10 * gauss(u, 0.10, 0.045);
        } else if (is_lbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
            t_amp = 0.34;
            v += 0.12 * gauss(u, 0.10, 0.045);
        } else if (is_rbbb && (lead == LeadId::V1 || lead == LeadId::V2)) {
            t_amp = -0.28;
        }

        if (has_mflag(mf, MorphFlag::PeakedT) || k_hi > 0.05) {
            double boost = has_mflag(mf, MorphFlag::PeakedT) ? 1.0 : k_hi;
            double sign = (t_amp >= 0.0) ? 1.0 : -1.0;
            t_amp = sign * (std::abs(t_amp) + 0.46 * boost);
            t_sig = 0.044 - 0.018 * boost;
        }
        if (has_mflag(mf, MorphFlag::HypoKUWave) || k_lo > 0.05) {
            double sev = has_mflag(mf, MorphFlag::HypoKUWave) ? 1.0 : k_lo;
            t_amp *= (1.0 - 0.65 * sev);
            v -= 0.08 * sev * gauss(u, 0.10, 0.040);
            v += 0.22 * sev * ((lead == LeadId::aVR) ? -1.0 : 1.0) * gauss(u, t_center + 0.105, 0.036);
        }
        v += t_amp * gauss(u, t_center, t_sig);
    }

    return v * amp_scale;
}

inline double irregular_rr_factor(int beat_idx) noexcept {
    uint32_t h = static_cast<uint32_t>(beat_idx * 747796405u + 2891336453u);
    h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
    h = (h >> 22u) ^ h;
    double u01 = static_cast<double>(h & 0xFFFFu) / 65535.0;
    return 0.68 + 0.68 * u01;
}

inline double sample_mv(
    const EcgPattern& pat,
    LeadId lead,
    double t_sec,
    double extra_st_mv = 0.0,
    double k_meq = 4.2
) noexcept {
    if (pat.rhythm == RhythmMode::Asystole) {
        return 0.015 * std::sin(t_sec * 1.9) + 0.008 * std::sin(t_sec * 4.7);
    }
    if (pat.rhythm == RhythmMode::VfibCoarse) {
        double a = 0.42 * std::sin(t_sec * 27.0 + 0.4 * std::sin(t_sec * 5.3));
        double b = 0.28 * std::sin(t_sec * 39.5 + 1.1);
        double c = 0.18 * std::cos(t_sec * 18.2);
        return (a + b + c) * (0.75 + 0.25 * std::sin(t_sec * 3.1));
    }
    if (pat.rhythm == RhythmMode::VfibFine) {
        return 0.11 * std::sin(t_sec * 34.0 + 0.5 * std::sin(t_sec * 7.1)) + 0.07 * std::sin(t_sec * 49.0);
    }
    if (pat.rhythm == RhythmMode::Torsades) {
        return 0.92 * std::sin(t_sec * 2.65) * (std::sin(t_sec * 21.5) + 0.35 * std::sin(t_sec * 43.0 + 0.5));
    }

    double bpm     = static_cast<double>(pat.bpm > 0 ? pat.bpm : 72);
    double pr_sec  = (pat.pr_ms > 0 ? pat.pr_ms : 160) / 1000.0;
    double qrs_sec = (pat.qrs_ms > 0 ? pat.qrs_ms : 88) / 1000.0;
    double qt_sec  = (pat.qt_ms > 0 ? pat.qt_ms : 390) / 1000.0;

    LeadGains g = compute_lead_gains(pat, lead);
    double rr_base = 60.0 / std::clamp(bpm, 24.0, 240.0);
    double val = 0.0;

    if (pat.rhythm == RhythmMode::Afib || pat.rhythm == RhythmMode::AfibWpw || pat.rhythm == RhythmMode::Ashman) {
        val += 0.045 * std::sin(t_sec * 37.0) + 0.032 * std::sin(t_sec * 53.0 + 1.3) + 0.022 * std::cos(t_sec * 23.0);
    } else if (pat.rhythm == RhythmMode::Aflutter2to1 || pat.rhythm == RhythmMode::Aflutter4to1 || pat.rhythm == RhythmMode::AflutterVar) {
        double f_gain = (lead == LeadId::II || lead == LeadId::III || lead == LeadId::aVF) ? -0.22
                      : ((lead == LeadId::V1) ? 0.14 : -0.07);
        double f_ph = std::fmod(std::max(0.0, t_sec) * 5.0, 1.0);
        double saw = (f_ph < 0.72) ? (1.0 - 2.0 * (f_ph / 0.72)) : (-1.0 + 2.0 * ((f_ph - 0.72) / 0.28));
        val += f_gain * saw;
    } else if (pat.rhythm == RhythmMode::LooseLeadArtifact) {
        val += 0.42 * std::sin(t_sec * 16.5) + 0.26 * std::sin(t_sec * 28.0 + 0.7) + 0.18 * std::cos(t_sec * 7.2);
    }

    if (pat.rhythm == RhythmMode::CompleteBlock) {
        double p_rr = 60.0 / 76.0;
        int p_idx = static_cast<int>(std::floor(t_sec / p_rr));
        for (int k = p_idx - 1; k <= p_idx + 1; ++k) {
            double pt = k * p_rr + 0.18;
            val += 0.16 * g.p_gain * gauss(t_sec - pt, 0.0, 0.022);
        }
        int q_idx = static_cast<int>(std::floor(t_sec / rr_base));
        for (int k = q_idx - 1; k <= q_idx + 1; ++k) {
            double qt_pos = k * rr_base + 0.55;
            val += eval_pqrst_complex(t_sec - qt_pos, pat, lead, g, pr_sec, qrs_sec, qt_sec, false, false, false, extra_st_mv, k_meq);
        }
        return val;
    }

    if (pat.rhythm == RhythmMode::Afib || pat.rhythm == RhythmMode::AfibWpw || pat.rhythm == RhythmMode::Mat || pat.rhythm == RhythmMode::Ashman) {
        double anchor_t = std::floor(t_sec / 10.0) * 10.0;
        int base_seed = static_cast<int>(std::floor(t_sec / 10.0)) * 29;
        double bt = anchor_t - rr_base;
        double prev_dur = rr_base;
        for (int i = 0; i < 42; ++i) {
            double dur = rr_base * irregular_rr_factor(base_seed + i);
            bt += dur;
            if (bt > t_sec + 0.7) break;
            if (bt >= t_sec - 0.7) {
                bool dp = (pat.rhythm == RhythmMode::Mat);
                bool wide = (pat.rhythm == RhythmMode::AfibWpw);
                if (pat.rhythm == RhythmMode::Ashman && prev_dur > rr_base * 1.12 && dur < rr_base * 0.88) {
                    wide = true;
                }
                LeadGains mg = g;
                double lqrs = qrs_sec;
                if (pat.rhythm == RhythmMode::AfibWpw) {
                    lqrs = 0.115 + 0.065 * irregular_rr_factor(base_seed + i + 7);
                }
                if (pat.rhythm == RhythmMode::Mat) {
                    int m3 = (base_seed + i) % 3;
                    mg.p_gain *= (m3 == 0 ? 1.15 : (m3 == 1 ? 0.55 : -0.65));
                }
                val += eval_pqrst_complex(t_sec - bt, pat, lead, mg, pr_sec, lqrs, qt_sec, dp, wide, false, extra_st_mv, k_meq);
            }
            prev_dur = dur;
        }
        return val;
    }

    int b_idx = static_cast<int>(std::floor(t_sec / rr_base));
    for (int k = b_idx - 1; k <= b_idx + 1; ++k) {
        double bt = k * rr_base + 0.35;
        double local_pr = pr_sec;
        double amp_sc = 1.0;
        bool draw_p = !has_mflag(pat.morph_mask, MorphFlag::AbsentP);
        bool draw_qrs = true;
        bool wide_ect = false;
        bool pace_spk = false;

        int m4 = ((k % 4) + 4) % 4;
        switch (pat.rhythm) {
            case RhythmMode::SinusArrhythmia:
                bt += 0.14 * std::sin(static_cast<double>(k) * 1.05);
                break;
            case RhythmMode::SinusPause:
            case RhythmMode::SaExitBlock:
                if (m4 == 2) { draw_p = false; draw_qrs = false; }
                break;
            case RhythmMode::Pac:
                if (m4 == 2) bt -= rr_base * 0.28;
                break;
            case RhythmMode::Mobitz1:
                if (m4 == 0) local_pr = 0.16;
                else if (m4 == 1) local_pr = 0.24;
                else if (m4 == 2) local_pr = 0.33;
                else { draw_qrs = false; local_pr = 0.20; }
                break;
            case RhythmMode::Mobitz2:
                if (m4 == 3) draw_qrs = false;
                break;
            case RhythmMode::AvBlock2to1:
            case RhythmMode::AtrialTachBlocked:
                val += 0.15 * g.p_gain * gauss(t_sec - (bt + rr_base * 0.5 - local_pr), 0.0, 0.022);
                break;
            case RhythmMode::PvcSingle:
                if (m4 == 2) { bt -= rr_base * 0.26; wide_ect = true; draw_p = false; }
                break;
            case RhythmMode::PvcBigeminy:
                if ((((k % 2) + 2) % 2) == 1) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                break;
            case RhythmMode::PvcTrigeminy:
                if ((((k % 3) + 3) % 3) == 2) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                break;
            case RhythmMode::PvcCouplet:
                if ((((k % 5) + 5) % 5) == 2) { bt -= rr_base * 0.24; wide_ect = true; draw_p = false; }
                else if ((((k % 5) + 5) % 5) == 3) { bt -= rr_base * 0.42; wide_ect = true; draw_p = false; }
                break;
            case RhythmMode::RonT:
                if (m4 == 2) {
                    double ront_t = (k - 1) * rr_base + 0.35 + 0.33;
                    val += eval_pqrst_complex(t_sec - ront_t, pat, lead, g, pr_sec, 0.15, qt_sec, false, true, false, extra_st_mv, k_meq);
                    draw_p = false; draw_qrs = false;
                }
                break;
            case RhythmMode::VtMono:
            case RhythmMode::Aivr:
                wide_ect = true;
                draw_p = false;
                break;
            case RhythmMode::PacedVvi:
                pace_spk = true;
                draw_p = false;
                break;
            case RhythmMode::PacedDdd:
                pace_spk = true;
                val += 0.85 * gauss(t_sec - (bt - local_pr - 0.024), 0.0, 0.0022);
                break;
            case RhythmMode::PacedLossCapture:
                val += 0.85 * gauss(t_sec - (bt - local_pr - 0.024), 0.0, 0.0022);
                if (m4 == 2) {
                    val += 1.05 * gauss(t_sec - (bt - qrs_sec * 0.56), 0.0, 0.0022);
                    draw_qrs = false;
                } else {
                    pace_spk = true;
                }
                break;
            case RhythmMode::PacedAai:
                val += 0.85 * gauss(t_sec - (bt - local_pr - 0.025), 0.0, 0.0022);
                break;
            case RhythmMode::ElecAlternans:
                amp_sc = ((((k % 2) + 2) % 2) == 0) ? 1.25 : 0.62;
                break;
            default:
                break;
        }

        if (draw_qrs) {
            val += eval_pqrst_complex(t_sec - bt, pat, lead, g, local_pr, qrs_sec, qt_sec, draw_p, wide_ect, pace_spk, extra_st_mv, k_meq, amp_sc);
        } else if (draw_p) {
            val += 0.15 * g.p_gain * gauss(t_sec - (bt - local_pr), 0.0, 0.022);
        }
    }

    return val;
}

inline const char* lab_rhythm_name(LabBaseRhythm r) noexcept {
    static constexpr const char* kN[kLabRhythmCount] = {
        "Normal Sinüs", "Atriyal Fib.", "Flatter 2:1", "SVT (AVNRT)", "Mobitz I", "Tam AV Blok", "WPW"
    };
    return kN[static_cast<uint8_t>(r) % kLabRhythmCount];
}

inline const char* lab_cond_name(LabSecondCond c) noexcept {
    static constexpr const char* kN[kLabCondCount] = {
        "Yok", "RBBB", "LBBB", "Anterior STEMI", "İnferior STEMI", "LVH + Strain",
        "Hiperkalemi", "Hipokalemi", "Hiperkalsemi", "Hipokalsemi"
    };
    return kN[static_cast<uint8_t>(c) % kLabCondCount];
}

inline const char* lab_drug_name(LabDrug d) noexcept {
    static constexpr const char* kN[kLabDrugCount] = {
        "İlaç Yok", "Beta-Bloker", "Verapamil", "Adenozin", "Amiodaron", "Flekainid",
        "Digoksin", "Atropin", "Adrenalin", "IV MgSO4", "IV Ca Gluk.", "TCA Dozaşımı"
    };
    return kN[static_cast<uint8_t>(d) % kLabDrugCount];
}

inline ResolvedLab resolve_combo_lab(const ComboLabState& st) noexcept {
    ResolvedLab out{};
    EcgPattern& p = out.pat;
    p.id            = 999;
    p.short_code    = "LAB";
    p.name_tr       = "Canlı Kombinasyon";
    p.category      = EcgCategory::Sinus;
    p.urgency       = Urgency::Info;
    p.bpm           = 72;
    p.pr_ms         = 160;
    p.qrs_ms        = 88;
    p.qt_ms         = 390;
    p.axis_deg      = 60;
    p.rhythm        = RhythmMode::Regular;
    p.morph_mask    = 0u;
    p.st_profile    = StProfile::None;
    p.showcase_lead = LeadId::II;

    out.k_meq       = st.potassium;
    out.extra_st_mv = st.st_offset_mv;
    out.apd_scale   = 1.0f;
    out.upstroke_sc = 1.0f;

    switch (st.base_rhythm) {
        case LabBaseRhythm::Afib:
            p.bpm = 118; p.pr_ms = 0; p.rhythm = RhythmMode::Afib; p.morph_mask |= mflag(MorphFlag::AbsentP);
            out.summary_tr = "AF zemini: P yok, düzensiz f dalgaları ve düzensiz R-R.";
            break;
        case LabBaseRhythm::Flutter2to1:
            p.bpm = 150; p.pr_ms = 0; p.rhythm = RhythmMode::Aflutter2to1; p.morph_mask |= mflag(MorphFlag::AbsentP);
            out.summary_tr = "2:1 Atriyal Flatter: ~300/dk F dalgası, ~150/dk ventrikül.";
            break;
        case LabBaseRhythm::Svt:
            p.bpm = 178; p.pr_ms = 0; p.rhythm = RhythmMode::Avnrt; p.morph_mask |= mflag(MorphFlag::AbsentP);
            out.summary_tr = "AVNRT / SVT: Çok düzenli hızlı dar QRS (AV düğüm reentry).";
            break;
        case LabBaseRhythm::Mobitz1:
            p.bpm = 64; p.pr_ms = 210; p.rhythm = RhythmMode::Mobitz1;
            out.summary_tr = "Mobitz I: PR giderek uzar, 4. atımda QRS düşer.";
            break;
        case LabBaseRhythm::CompleteBlock:
            p.bpm = 38; p.pr_ms = 0; p.qrs_ms = 132; p.rhythm = RhythmMode::CompleteBlock;
            out.summary_tr = "Tam AV Blok: P ve QRS birbirinden tamamen bağımsız!";
            break;
        case LabBaseRhythm::Wpw:
            p.bpm = 78; p.pr_ms = 102; p.qrs_ms = 128; p.morph_mask |= mflag(MorphFlag::WpwDelta);
            out.summary_tr = "WPW: Kısa PR + Delta dalgası (Kent aksesuar yolu).";
            break;
        case LabBaseRhythm::Nsr:
        default:
            out.summary_tr = "Normal Sinüs Ritmi: Fizyolojik 72/dk düzenli iletim.";
            break;
    }

    switch (st.second_cond) {
        case LabSecondCond::Rbbb:
            p.qrs_ms = std::max<uint16_t>(p.qrs_ms, 136); p.morph_mask |= mflag(MorphFlag::Rbbb);
            p.showcase_lead = LeadId::V1;
            break;
        case LabSecondCond::Lbbb:
            p.qrs_ms = std::max<uint16_t>(p.qrs_ms, 146); p.axis_deg = -20; p.morph_mask |= mflag(MorphFlag::Lbbb);
            p.showcase_lead = LeadId::V6;
            break;
        case LabSecondCond::AntStemi:
            p.st_profile = StProfile::Anterior; p.showcase_lead = LeadId::V3;
            out.summary_tr = "Anterior STEMI (V1-V4 konveks ST↑) birleşik görünüm.";
            break;
        case LabSecondCond::InfStemi:
            p.st_profile = StProfile::Inferior; p.showcase_lead = LeadId::II;
            out.summary_tr = "İnferior STEMI (DII-III-aVF ST↑ + aVL resiprokal ST↓).";
            break;
        case LabSecondCond::Lvh:
            p.qrs_ms = std::max<uint16_t>(p.qrs_ms, 106); p.morph_mask |= mflag(MorphFlag::Lvh); p.st_profile = StProfile::LvhStrain;
            p.showcase_lead = LeadId::V5;
            break;
        case LabSecondCond::HyperK:
            out.k_meq = std::max(out.k_meq, 6.8f);
            p.qrs_ms = std::max<uint16_t>(p.qrs_ms, 132);
            if (p.pr_ms > 0) p.pr_ms += 50;
            p.morph_mask |= mflag(MorphFlag::PeakedT);
            out.upstroke_sc *= 0.65f;
            out.apd_scale   *= 0.84f;
            out.summary_tr = "Hiperkalemi eklendi: Sivri çadır T, uzayan PR ve geniş QRS!";
            break;
        case LabSecondCond::HypoK:
            out.k_meq = std::min(out.k_meq, 2.7f);
            p.qt_ms = std::max<uint16_t>(p.qt_ms, 475);
            p.morph_mask |= mflag(MorphFlag::HypoKUWave);
            out.apd_scale *= 1.24f;
            out.summary_tr = "Hipokalemi eklendi: Düz T + belirgin U dalgası, uzun QT!";
            break;
        case LabSecondCond::HyperCa:
            p.qt_ms = 305; p.morph_mask |= mflag(MorphFlag::HyperCaShort);
            out.apd_scale *= 0.76f;
            out.summary_tr = "Hiperkalsemi: Faz 2 plato kısalır -> belirgin kısa QT.";
            break;
        case LabSecondCond::HypoCa:
            p.qt_ms = 505; p.morph_mask |= mflag(MorphFlag::HypoCaLongSt);
            out.apd_scale *= 1.32f;
            out.summary_tr = "Hipokalsemi: Faz 2 uzar -> düz uzun ST segmenti ve uzun QT.";
            break;
        case LabSecondCond::None:
        default:
            break;
    }

    int bpm = static_cast<int>(p.bpm) + st.bpm_offset;
    switch (st.drug) {
        case LabDrug::BetaBlocker:
            bpm = (bpm * 74) / 100;
            if (p.pr_ms > 0) p.pr_ms += 35;
            out.summary_tr = "Beta-Bloker: SA/AV düğümü yavaşlatır, hız düşer, PR uzar.";
            if (st.base_rhythm == LabBaseRhythm::CompleteBlock || st.base_rhythm == LabBaseRhythm::Mobitz1) {
                out.alert_tr = "UYARI: AV blokta Beta-Bloker bradikardiyi ağırlaştırır!";
                out.alert_level = Urgency::Critical;
            }
            break;
        case LabDrug::Verapamil:
            bpm = (bpm * 76) / 100;
            if (p.pr_ms > 0) p.pr_ms += 45;
            out.summary_tr = "Verapamil (Sınıf IV KKB): AV düğüm Ca++ kanallarını bloke eder.";
            if (st.base_rhythm == LabBaseRhythm::Wpw) {
                p.rhythm = RhythmMode::AfibWpw; bpm = 205; p.qrs_ms = 152;
                out.alert_tr = "KONTRENDİKE! WPW'de Verapamil aksesuar yolu hızlandırır -> VF!";
                out.alert_level = Urgency::Critical;
            }
            break;
        case LabDrug::Adenosine:
            if (st.base_rhythm == LabBaseRhythm::Svt) {
                p.rhythm = RhythmMode::Regular; bpm = 76; p.pr_ms = 160; p.morph_mask &= ~mflag(MorphFlag::AbsentP);
                out.alert_tr = "✓ ADENOZİN BAŞARILI: AVNRT kırıldı -> Normal Sinüse döndü!";
                out.alert_level = Urgency::Info;
            } else if (st.base_rhythm == LabBaseRhythm::Flutter2to1) {
                p.rhythm = RhythmMode::Aflutter4to1; bpm = 72;
                out.alert_tr = "ADENOZİN TANI ETKİSİ: AV blok artınca 300/dk F dalgaları açığa çıktı!";
                out.alert_level = Urgency::Caution;
            } else if (st.base_rhythm == LabBaseRhythm::Wpw) {
                out.alert_tr = "UYARI: Düzensiz/AF+WPW varsa Adenozin VF tetikleyebilir!";
                out.alert_level = Urgency::Critical;
            } else {
                p.rhythm = RhythmMode::SinusPause;
                out.summary_tr = "Adenozin: Geçici tam AV düğüm bloğu (6-10 sn yarı ömür).";
            }
            break;
        case LabDrug::Amiodarone:
            bpm = (bpm * 84) / 100;
            if (p.pr_ms > 0) p.pr_ms += 25;
            p.qt_ms = static_cast<uint16_t>(std::min<int>(560, p.qt_ms + 75));
            out.apd_scale *= 1.24f;
            out.summary_tr = "Amiodaron (Sınıf III): K+ kanal bloku -> Faz 3 ve QT uzar, hız düşer.";
            if (st.second_cond == LabSecondCond::HypoK || out.k_meq <= 3.3f) {
                out.alert_tr = "KRİTİK RİSK: Hipokalemi + Amiodaron -> QTc >520 ms (Torsades)!";
                out.alert_level = Urgency::Critical;
            }
            break;
        case LabDrug::Flecainide:
            p.qrs_ms = static_cast<uint16_t>(std::min<int>(180, p.qrs_ms + 38));
            out.upstroke_sc *= 0.55f;
            out.summary_tr = "Flekainid (Sınıf Ic): Güçlü Na+ kanal bloku -> Faz 0 eğimi düşer, QRS genişler.";
            if (st.second_cond == LabSecondCond::AntStemi || st.second_cond == LabSecondCond::InfStemi) {
                out.alert_tr = "KONTRENDİKE (CAST)! İskemik kalpte Sınıf Ic proaritmik/mortal!";
                out.alert_level = Urgency::Critical;
            }
            break;
        case LabDrug::Digoxin:
            bpm = (bpm * 80) / 100;
            if (p.pr_ms > 0) p.pr_ms += 35;
            p.qt_ms = static_cast<uint16_t>(std::max<int>(310, p.qt_ms - 45));
            p.morph_mask |= mflag(MorphFlag::DigoxinScoop);
            out.apd_scale *= 0.85f;
            out.summary_tr = "Digoksin: Vagal etki (hız↓, PR↑) + kepçe ST + kısa QT.";
            if (st.second_cond == LabSecondCond::HypoK || out.k_meq <= 3.3f) {
                p.rhythm = RhythmMode::PvcBigeminy;
                out.alert_tr = "DİGOKSİN TOKSİSİTESİ! Hipokalemi bağlanmayı artırır -> Bigemine VES!";
                out.alert_level = Urgency::Critical;
            } else if (st.base_rhythm == LabBaseRhythm::Wpw) {
                out.alert_tr = "KONTRENDİKE! WPW'de Digoksin aksesuar yol refrakterliğini kısaltır!";
                out.alert_level = Urgency::Critical;
            }
            break;
        case LabDrug::Atropine:
            if (st.base_rhythm == LabBaseRhythm::CompleteBlock) {
                out.alert_tr = "ETKİSİZ: İnfranodal Tam AV Blokta Atropin hızı artırmaz -> Pacing!";
                out.alert_level = Urgency::Caution;
            } else {
                bpm += 28;
                if (p.pr_ms > 130) p.pr_ms -= 25;
                out.summary_tr = "Atropin (Antikolinerjik): Vagal bloku kaldırır -> hız artar, PR kısalır.";
            }
            break;
        case LabDrug::Epinephrine:
            bpm += 38;
            if (p.pr_ms > 120) p.pr_ms -= 25;
            out.summary_tr = "Adrenalin (Beta-1/Alfa): Güçlü pozitif kronotropi, inotropi ve dromotropi.";
            break;
        case LabDrug::MgSO4:
            out.summary_tr = "IV MgSO4: Miyosit membranını stabilize eder, EAD/Torsades'i durdurur.";
            if (st.second_cond == LabSecondCond::HypoK || p.qt_ms >= 470) {
                out.alert_tr = "✓ KORUYUCU: IV MgSO4 2g uzun QT'de Torsades riskini baskılar.";
                out.alert_level = Urgency::Info;
            }
            break;
        case LabDrug::CaGluconate:
            out.summary_tr = "IV Kalsiyum Glukonat: Eşik potansiyelini yükselterek membranı korur (K+'yı düşürmez!).";
            if (st.second_cond == LabSecondCond::HyperK || out.k_meq >= 6.0f) {
                p.qrs_ms = 98; out.upstroke_sc = 0.92f;
                out.alert_tr = "✓ MEMBRAN STABİLİZE: Hiperkalemide QRS hızla daralır (etki 1-3 dk)!";
                out.alert_level = Urgency::Info;
            }
            break;
        case LabDrug::TcaTox:
            bpm = std::max(bpm + 36, 124);
            p.qrs_ms = std::max<uint16_t>(p.qrs_ms, 144);
            p.qt_ms  = std::max<uint16_t>(p.qt_ms, 470);
            p.axis_deg = 115;
            p.morph_mask |= mflag(MorphFlag::TcaTox);
            out.upstroke_sc *= 0.50f;
            out.apd_scale   *= 1.18f;
            out.alert_tr = "KRİTİK TCA TOKSİSİTESİ: QRS >100 ms + aVR R >3mm -> IV NaHCO3!";
            out.alert_level = Urgency::Critical;
            break;
        case LabDrug::None:
        default:
            break;
    }

    if (st.second_cond == LabSecondCond::Lbbb && st.st_offset_mv >= 0.15f) {
        p.morph_mask |= mflag(MorphFlag::SgarbossaMi);
        out.alert_tr = "SGARBOSSA POZİTİF: LBBB + Konkordan ST↑ = Akut MI eşdeğeri!";
        out.alert_level = Urgency::Critical;
    }
    if (st.base_rhythm == LabBaseRhythm::Wpw && st.second_cond == LabSecondCond::InfStemi) {
        out.alert_tr = "KLİNİK TUZAK: WPW delta dalgası inferior MI'ı taklit edebilir veya maskeleyebilir!";
        out.alert_level = Urgency::Caution;
    }
    if (out.k_meq >= 7.3f && st.drug != LabDrug::CaGluconate) {
        p.morph_mask |= mflag(MorphFlag::SineWaveK);
        out.alert_tr = "ACİL SİNE-WAVE (K+ ≥7.3)! Derhal IV Kalsiyum Glukonat + İnsülin/Dekstroz!";
        out.alert_level = Urgency::Critical;
    }

    p.bpm = static_cast<uint16_t>(std::clamp(bpm, 30, 220));
    return out;
}

inline double sample_action_potential(double t_sec, const ResolvedLab& rl) noexcept {
    double bpm = static_cast<double>(rl.pat.bpm > 0 ? rl.pat.bpm : 72);
    double rr  = 60.0 / std::clamp(bpm, 28.0, 220.0);
    double u   = std::fmod(std::max(0.0, t_sec - 0.35 + rr * 100.0), rr);

    double rmp = -90.0 + std::clamp((static_cast<double>(rl.k_meq) - 4.2) * 5.2, -8.0, 22.0);
    double apd = std::clamp(0.28 * static_cast<double>(rl.apd_scale), 0.16, 0.48);
    double ph0 = 0.008 / std::clamp(static_cast<double>(rl.upstroke_sc), 0.35, 1.2);

    if (u < ph0) return rmp + (28.0 - rmp) * (u / ph0);
    double t1 = u - ph0;
    if (t1 < 0.018) return 28.0 - 18.0 * (t1 / 0.018);
    double t2 = t1 - 0.018;
    double plat = apd * 0.56;
    if (t2 < plat) return 10.0 - 14.0 * (t2 / std::max(0.05, plat));
    double t3 = t2 - plat;
    double rep = apd * 0.44;
    if (t3 < rep) {
        double f = t3 / std::max(0.04, rep);
        double s = 0.5 - 0.5 * std::cos(kPi * f);
        return -4.0 + (rmp - (-4.0)) * s;
    }
    return rmp;
}

inline double sample_wiggers_lv_mmhg(double t_sec, double bpm = 72.0) noexcept {
    double rr = 60.0 / std::clamp(bpm, 40.0, 160.0);
    double u  = std::fmod(std::max(0.0, t_sec - 0.35 + rr * 100.0), rr);
    double kick = 6.0 * gauss(u, rr - 0.09, 0.035);
    double sys = 0.0;
    if (u > 0.01 && u < 0.34) {
        double f = (u - 0.01) / 0.33;
        sys = 114.0 * std::pow(std::sin(kPi * f), 1.35);
    }
    return 6.0 + kick + sys;
}

inline double sample_wiggers_aorta_mmhg(double t_sec, double bpm = 72.0, double sbp = 120.0, double dbp = 80.0) noexcept {
    double rr = 60.0 / std::clamp(bpm, 40.0, 160.0);
    double u  = std::fmod(std::max(0.0, t_sec - 0.35 + rr * 100.0), rr);
    double pp = std::max(10.0, sbp - dbp);

    if (u >= 0.06 && u < 0.30) {
        double f = (u - 0.06) / 0.24;
        return dbp + pp * std::sin(kPi * std::pow(f, 0.78));
    }
    double notch = (pp * 0.14) * gauss(u, 0.33, 0.028);
    double dt = (u >= 0.30) ? (u - 0.30) : (u + rr - 0.30);
    double decay_span = std::max(0.25, rr - 0.24);
    double frac = std::clamp(dt / decay_span, 0.0, 1.0);
    return dbp + pp * 0.38 * std::exp(-2.4 * frac) + notch;
}

inline const char* hemo_preset_name(HemoPreset p) noexcept {
    static constexpr const char* kN[kHemoPresetCount] = {
        "Normal", "HT Kriz", "Hipovolemik Şok", "Kardiyojenik Şok",
        "Septik Şok", "Obstrüktif Şok", "Sağ Ventrikül MI"
    };
    return kN[static_cast<uint8_t>(p) % kHemoPresetCount];
}

inline const char* hemo_drug_name(HemoDrug d) noexcept {
    static constexpr const char* kN[kHemoDrugCount] = {
        "İlaç Yok", "Noradrenalin", "Nitrat (NTG)", "Sıvı Bolusu", "Beta-Bloker", "ACEi / ARB", "Loop Diüretik"
    };
    return kN[static_cast<uint8_t>(d) % kHemoDrugCount];
}

inline void apply_hemo_preset(HemoState& hs, HemoPreset preset) noexcept {
    hs.preset = preset;
    hs.drug   = HemoDrug::None;
    switch (preset) {
        case HemoPreset::HypertensiveCrisis: hs.preload_pct = 115; hs.contract_pct = 120; hs.svr_pct = 165; hs.hr_bpm = 92;  break;
        case HemoPreset::HypovolemicShock:   hs.preload_pct = 45;  hs.contract_pct = 105; hs.svr_pct = 155; hs.hr_bpm = 128; break;
        case HemoPreset::CardiogenicShock:   hs.preload_pct = 135; hs.contract_pct = 40;  hs.svr_pct = 145; hs.hr_bpm = 116; break;
        case HemoPreset::SepticShock:        hs.preload_pct = 72;  hs.contract_pct = 112; hs.svr_pct = 38;  hs.hr_bpm = 124; break;
        case HemoPreset::ObstructiveShock:   hs.preload_pct = 44;  hs.contract_pct = 95;  hs.svr_pct = 155; hs.hr_bpm = 132; break;
        case HemoPreset::RvInfarct:          hs.preload_pct = 62;  hs.contract_pct = 85;  hs.svr_pct = 130; hs.hr_bpm = 58;  break;
        case HemoPreset::Normal:
        default:                             hs.preload_pct = 100; hs.contract_pct = 100; hs.svr_pct = 100; hs.hr_bpm = 72;  break;
    }
}

inline HemoMetrics compute_hemodynamics(const HemoState& hs) noexcept {
    HemoMetrics m{};
    double pre  = static_cast<double>(hs.preload_pct)  / 100.0;
    double con  = static_cast<double>(hs.contract_pct) / 100.0;
    double svr  = static_cast<double>(hs.svr_pct)      / 100.0;
    double hr   = static_cast<double>(hs.hr_bpm);
    m.alert_tr  = "";
    m.urgency   = Urgency::Info;

    switch (hs.drug) {
        case HemoDrug::Norepinephrine:
            svr *= 1.55; con *= 1.12; hr += 4.0;
            m.alert_tr = "Noradrenalin (Alfa-1 > Beta-1): Güçlü vazokonstriksiyon -> SVR ve MAP yükselir!";
            break;
        case HemoDrug::Nitroglycerin:
            pre *= 0.68; svr *= 0.84; hr += 10.0;
            if (hs.preset == HemoPreset::RvInfarct || hs.preset == HemoPreset::HypovolemicShock) {
                pre *= 0.62;
                m.alert_tr = "ACİL KONTRENDİKE! RV MI/Hipovolemide Nitrat önyükü çökertir -> Şok!";
                m.urgency = Urgency::Critical;
            } else {
                m.alert_tr = "Nitrat (NO): Venöz dilatasyonla önyük düşer, koronerler genişler.";
            }
            break;
        case HemoDrug::FluidBolus:
            pre *= 1.32;
            if (hs.preset == HemoPreset::CardiogenicShock) {
                con *= 0.86;
                m.alert_tr = "DİKKAT! Kardiyojenik şokta aşırı sıvı akciğer ödemini ağırlaştırır!";
                m.urgency = Urgency::Critical;
            } else {
                m.alert_tr = "IV Sıvı Bolusu: Frank-Starling ile önyük ve atım hacmi (SV) artar.";
            }
            break;
        case HemoDrug::BetaBlocker:
            hr *= 0.76; con *= 0.84;
            if (hs.preset == HemoPreset::CardiogenicShock) {
                m.alert_tr = "KONTRENDİKE! Dekompanse/kardiyojenik şokta Beta-Bloker debiyi çökertir!";
                m.urgency = Urgency::Critical;
            } else {
                m.alert_tr = "Beta-Bloker: Hız, kontraktilite ve miyokard O2 tüketimi azalır.";
            }
            break;
        case HemoDrug::AceInhibitor:
            svr *= 0.78; pre *= 0.92;
            m.alert_tr = "ACEi/ARB: Ang-II ve aldosteron azalır -> ardyük (SVR) ve tansiyon düşer.";
            break;
        case HemoDrug::LoopDiuretic:
            pre *= 0.76;
            m.alert_tr = "Loop Diüretik (Furosemid): Volüm/önyük azalır; akciğer konjesyonunu çözer.";
            break;
        case HemoDrug::None:
        default:
            break;
    }

    double fs = (pre <= 1.35) ? pre : (1.35 - 0.25 * (pre - 1.35));
    double sv = std::clamp(70.0 * fs * con * (1.0 / (0.65 + 0.35 * svr)), 18.0, 125.0);
    if (hr > 130.0) sv *= std::max(0.65, 1.0 - (hr - 130.0) / 140.0);

    double co  = (sv * hr) / 1000.0;
    double svr_dyn = 1200.0 * svr;
    double map = std::clamp((co * svr_dyn) / 80.0 + 8.0, 35.0, 185.0);
    double pp  = std::clamp(40.0 * (sv / 70.0) * (0.75 + 0.25 * svr), 14.0, 110.0);
    double dbp = std::clamp(map - pp / 3.0, 24.0, 145.0);
    double sbp = std::clamp(dbp + pp, dbp + 12.0, 245.0);

    m.sbp     = static_cast<int>(std::lround(sbp));
    m.dbp     = static_cast<int>(std::lround(dbp));
    m.map     = static_cast<int>(std::lround(map));
    m.pp      = static_cast<int>(std::lround(sbp - dbp));
    m.sv_ml   = static_cast<int>(std::lround(sv));
    m.co_lpm  = static_cast<float>(co);
    m.svr_dyn = static_cast<int>(std::lround(svr_dyn));
    m.eff_hr  = static_cast<int>(std::lround(std::clamp(hr, 32.0, 190.0)));

    if (m.map < 65 || m.sbp < 90) {
        m.status_tr = "HİPOTANSİYON / ŞOK (MAP <65 mmHg!)";
        m.urgency   = Urgency::Critical;
    } else if (m.sbp >= 180 || m.dbp >= 120) {
        m.status_tr = "HİPERTANSİF KRİZ (≥180/120 mmHg!)";
        m.urgency   = Urgency::Critical;
    } else if (m.sbp >= 140 || m.dbp >= 90) {
        m.status_tr = "Evre 2 Hipertansiyon";
        if (m.urgency == Urgency::Info) m.urgency = Urgency::Caution;
    } else if (m.sbp >= 130 || m.dbp >= 80) {
        m.status_tr = "Evre 1 Hipertansiyon";
        if (m.urgency == Urgency::Info) m.urgency = Urgency::Caution;
    } else {
        m.status_tr = "Normal Hemodinami (Normotansif)";
    }

    return m;
}

inline bool crossed_qrs_beep(const EcgPattern& pat, double prev_t, double cur_t) noexcept {
    if (cur_t <= prev_t) return false;
    if (pat.rhythm == RhythmMode::Asystole || pat.rhythm == RhythmMode::VfibCoarse || pat.rhythm == RhythmMode::VfibFine) {
        return false;
    }
    double bpm = static_cast<double>(pat.bpm > 0 ? pat.bpm : 72);
    double rr = 60.0 / std::clamp(bpm, 24.0, 240.0);
    int k0 = static_cast<int>(std::floor((prev_t - 0.35) / rr));
    int k1 = static_cast<int>(std::floor((cur_t  - 0.35) / rr));
    if (k1 > k0) {
        int m4 = ((k1 % 4) + 4) % 4;
        if ((pat.rhythm == RhythmMode::Mobitz1 || pat.rhythm == RhythmMode::Mobitz2) && m4 == 3) return false;
        if ((pat.rhythm == RhythmMode::SinusPause || pat.rhythm == RhythmMode::SaExitBlock || pat.rhythm == RhythmMode::PacedLossCapture) && m4 == 2) return false;
        return true;
    }
    return false;
}

inline int compute_qtc_bazett(int qt_ms, int bpm) noexcept {
    if (qt_ms <= 0 || bpm <= 0) return 0;
    double rr_sec = 60.0 / static_cast<double>(bpm);
    return static_cast<int>(std::lround(static_cast<double>(qt_ms) / std::sqrt(rr_sec)));
}

inline int compute_qtc_fridericia(int qt_ms, int bpm) noexcept {
    if (qt_ms <= 0 || bpm <= 0) return 0;
    double rr_sec = 60.0 / static_cast<double>(bpm);
    return static_cast<int>(std::lround(static_cast<double>(qt_ms) / std::cbrt(rr_sec)));
}

inline const char* classify_axis_tr(int deg) noexcept {
    if (deg >= -30 && deg <= 90)  return "Normal Aks (-30°..+90°)";
    if (deg < -30  && deg >= -90) return "Sol Aks Sapması (LAD)";
    if (deg > 90   && deg <= 180) return "Sağ Aks Sapması (RAD)";
    return "Aşırı Sağ / Kuzeybatı Aks";
}

inline int axis_from_i_avf(int i_sign, int avf_sign) noexcept {
    if (i_sign > 0 && avf_sign > 0)   return 45;
    if (i_sign > 0 && avf_sign == 0)  return 0;
    if (i_sign > 0 && avf_sign < 0)   return -45;
    if (i_sign == 0 && avf_sign > 0)  return 90;
    if (i_sign == 0 && avf_sign < 0)  return -90;
    if (i_sign < 0 && avf_sign > 0)   return 135;
    if (i_sign < 0 && avf_sign == 0)  return 180;
    if (i_sign < 0 && avf_sign < 0)   return -135;
    return 60;
}

} // namespace engine
} // namespace ekg3ds
