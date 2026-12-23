#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ekg3ds {

inline constexpr uint32_t kSchemaVersion = 2;
inline constexpr int      kLeadCount     = 12;

enum class LeadId : uint8_t {
    I   = 0,
    II  = 1,
    III = 2,
    aVR = 3,
    aVL = 4,
    aVF = 5,
    V1  = 6,
    V2  = 7,
    V3  = 8,
    V4  = 9,
    V5  = 10,
    V6  = 11
};

inline const char* lead_name(LeadId l) noexcept {
    static constexpr const char* kNames[12] = {
        "I", "II", "III", "aVR", "aVL", "aVF",
        "V1", "V2", "V3", "V4", "V5", "V6"
    };
    return kNames[static_cast<uint8_t>(l) % 12u];
}

enum class EcgCategory : uint8_t {
    Sinus        = 0,
    Atrial       = 1,
    Junctional   = 2,
    Ventricular  = 3,
    AvBlocks     = 4,
    BundleBlocks = 5,
    Ischemia     = 6,
    Electrolyte  = 7,
    Special      = 8
};

inline constexpr int kCategoryCount = 9;

inline const char* category_name_tr(EcgCategory c) noexcept {
    static constexpr const char* kCat[kCategoryCount] = {
        "Sinüs", "Atriyal", "Kavşak/SVT", "Ventriküler",
        "AV Bloklar", "Dal & WPW", "İskemi & MI", "Elektrolit", "Özel & Pace"
    };
    return kCat[static_cast<uint8_t>(c) % kCategoryCount];
}

enum class Urgency : uint8_t {
    Info     = 0,
    Caution  = 1,
    Critical = 2
};

enum class RhythmMode : uint8_t {
    Regular = 0,
    SinusArrhythmia,
    SinusPause,
    SaExitBlock,
    Afib,
    AfibWpw,
    Aflutter2to1,
    Aflutter4to1,
    AflutterVar,
    AtrialTachBlocked,
    Mat,
    Pac,
    JunctionalEscape,
    JunctionalAccel,
    Avnrt,
    Avrt,
    Ashman,
    PvcSingle,
    PvcBigeminy,
    PvcTrigeminy,
    PvcCouplet,
    RonT,
    VtMono,
    Torsades,
    VfibCoarse,
    VfibFine,
    Aivr,
    Asystole,
    Mobitz1,
    Mobitz2,
    AvBlock2to1,
    CompleteBlock,
    PacedAai,
    PacedVvi,
    PacedDdd,
    PacedLossCapture,
    ElecAlternans,
    LooseLeadArtifact
};

enum class MorphFlag : uint32_t {
    None          = 0u,
    Rbbb          = 1u << 0,
    Lbbb          = 1u << 1,
    WpwDelta      = 1u << 2,
    Lvh           = 1u << 3,
    Rvh           = 1u << 4,
    PeakedT       = 1u << 5,
    SineWaveK     = 1u << 6,
    HypoKUWave    = 1u << 7,
    OsbornJ       = 1u << 8,
    DigoxinScoop  = 1u << 9,
    Brugada1      = 1u << 10,
    WellensA      = 1u << 11,
    WellensB      = 1u << 12,
    DeWinter      = 1u << 13,
    Pericarditis  = 1u << 14,
    EarlyRepol    = 1u << 15,
    S1Q3T3        = 1u << 16,
    OldQWave      = 1u << 17,
    PMitrale      = 1u << 18,
    PPulmonale    = 1u << 19,
    InvertedP     = 1u << 20,
    AbsentP       = 1u << 21,
    TcaTox        = 1u << 22,
    LeadReversal  = 1u << 23,
    LowVoltage    = 1u << 24,
    HyperCaShort  = 1u << 25,
    HypoCaLongSt  = 1u << 26,
    SgarbossaMi   = 1u << 27
};

inline constexpr uint32_t mflag(MorphFlag f) noexcept { return static_cast<uint32_t>(f); }
inline constexpr bool has_mflag(uint32_t mask, MorphFlag f) noexcept { return (mask & mflag(f)) != 0u; }

enum class StProfile : uint8_t {
    None = 0,
    Anterior,
    Anteroseptal,
    Inferior,
    Lateral,
    HighLateral,
    RightVentricular,
    Posterior,
    SubendoIschemia,
    Pericarditis,
    EarlyRepol,
    BrugadaV1V2,
    LvhStrain,
    RvhStrain,
    WellensV2V3,
    DeWinterV2V4,
    Takotsubo
};

enum class WaveHighlight : uint8_t {
    None = 0,
    PWave,
    PRInterval,
    QRSComplex,
    STSegment,
    TWave,
    QTInterval,
    UWave,
    DeltaWave,
    PacingSpike,
    FWave
};

struct EcgPattern {
    uint16_t      id;
    const char*   short_code;
    const char*   name_tr;
    EcgCategory   category;
    Urgency       urgency;
    bool          prefer_12lead;

    uint16_t      bpm;
    uint16_t      pr_ms;
    uint16_t      qrs_ms;
    uint16_t      qt_ms;
    int16_t       axis_deg;

    RhythmMode    rhythm;
    uint32_t      morph_mask;
    StProfile     st_profile;
    LeadId        showcase_lead;
    WaveHighlight highlight;

    const char*   criteria;
    const char*   clue;
    const char*   action;

    const char*   mechanism;
    const char*   causes;
    const char*   differential;

    uint16_t      distractors[3];
};

enum class LabBaseRhythm : uint8_t {
    Nsr = 0,
    Afib,
    Flutter2to1,
    Svt,
    Mobitz1,
    CompleteBlock,
    Wpw
};
inline constexpr int kLabRhythmCount = 7;

enum class LabSecondCond : uint8_t {
    None = 0,
    Rbbb,
    Lbbb,
    AntStemi,
    InfStemi,
    Lvh,
    HyperK,
    HypoK,
    HyperCa,
    HypoCa
};
inline constexpr int kLabCondCount = 10;

enum class LabDrug : uint8_t {
    None = 0,
    BetaBlocker,
    Verapamil,
    Adenosine,
    Amiodarone,
    Flecainide,
    Digoxin,
    Atropine,
    Epinephrine,
    MgSO4,
    CaGluconate,
    TcaTox
};
inline constexpr int kLabDrugCount = 12;

struct ComboLabState {
    LabBaseRhythm base_rhythm  = LabBaseRhythm::Nsr;
    LabSecondCond second_cond  = LabSecondCond::None;
    LabDrug       drug         = LabDrug::None;
    float         potassium    = 4.2f;
    int           bpm_offset   = 0;
    float         st_offset_mv = 0.0f;
    bool          show_ap      = true;
};

enum class HemoPreset : uint8_t {
    Normal = 0,
    HypertensiveCrisis,
    HypovolemicShock,
    CardiogenicShock,
    SepticShock,
    ObstructiveShock,
    RvInfarct
};
inline constexpr int kHemoPresetCount = 7;

enum class HemoDrug : uint8_t {
    None = 0,
    Norepinephrine,
    Nitroglycerin,
    FluidBolus,
    BetaBlocker,
    AceInhibitor,
    LoopDiuretic
};
inline constexpr int kHemoDrugCount = 7;

struct HemoState {
    HemoPreset preset       = HemoPreset::Normal;
    HemoDrug   drug         = HemoDrug::None;
    int        preload_pct  = 100;
    int        contract_pct = 100;
    int        svr_pct      = 100;
    int        hr_bpm       = 72;
};

struct HemoMetrics {
    int   sbp;
    int   dbp;
    int   map;
    int   pp;
    int   sv_ml;
    float co_lpm;
    int   svr_dyn;
    int   eff_hr;
    const char* status_tr;
    const char* alert_tr;
    Urgency urgency;
};

enum class ThemeMode : uint8_t {
    IcuMonitor    = 0,
    PaperPink     = 1,
    ThermalOrange = 2,
    NihonGreen    = 3,
    CathLabCyan   = 4,
    ClinicLight   = 5,
    WarmCream     = 6,
    NightShift    = 7
};
inline constexpr uint8_t kThemeCount = 8;

enum class GridMode : uint8_t {
    Full1mm5mm = 0,
    Major5mm   = 1,
    Plain      = 2
};
inline constexpr uint8_t kGridModeCount = 3;

enum class CaliperMode : uint8_t {
    Horizontal = 0,
    Vertical   = 1,
    DualBox    = 2
};

enum class MainTab : uint8_t {
    Atlas   = 0,
    Library = 1,
    Lab     = 2,
    Quiz    = 3
};
inline constexpr int kMainTabCount = 4;

struct AppConfig {
    uint32_t  schema_version = kSchemaVersion;
    ThemeMode theme          = ThemeMode::IcuMonitor;
    GridMode  grid_mode      = GridMode::Full1mm5mm;
    bool      sound_enabled  = true;
    bool      monitor_beep   = true;
    bool      depth_3d       = false;
    bool      speed_50mm     = false;
    uint8_t   gain_idx       = 1;
};

struct PatternStat {
    uint16_t pattern_id = 0;
    uint16_t seen       = 0;
    uint16_t correct    = 0;
    uint16_t wrong      = 0;
    bool     favorite   = false;
};

struct UserStats {
    uint32_t total_answered    = 0;
    uint32_t total_correct     = 0;
    uint32_t current_streak    = 0;
    uint32_t best_streak       = 0;
    uint32_t best_arcade_score = 0;
    std::vector<PatternStat> per_pattern;

    PatternStat& get_or_create(uint16_t pid) {
        for (auto& s : per_pattern) if (s.pattern_id == pid) return s;
        per_pattern.push_back(PatternStat{pid, 0, 0, 0, false});
        return per_pattern.back();
    }
    const PatternStat* find(uint16_t pid) const noexcept {
        for (const auto& s : per_pattern) if (s.pattern_id == pid) return &s;
        return nullptr;
    }
    bool is_favorite(uint16_t pid) const noexcept {
        const auto* s = find(pid);
        return s && s->favorite;
    }
    void toggle_favorite(uint16_t pid) {
        auto& s = get_or_create(pid);
        s.favorite = !s.favorite;
    }
    void record_answer(uint16_t pid, bool ok) {
        auto& s = get_or_create(pid);
        ++s.seen;
        ++total_answered;
        if (ok) {
            ++s.correct;
            ++total_correct;
            ++current_streak;
            if (current_streak > best_streak) best_streak = current_streak;
        } else {
            ++s.wrong;
            current_streak = 0;
        }
    }
};

} // namespace ekg3ds
