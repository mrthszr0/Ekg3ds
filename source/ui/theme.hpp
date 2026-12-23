#pragma once

#include "../core/ecg_models.hpp"

#include <cstdint>

namespace ekg3ds {

struct Color {
    uint32_t abgr = 0xFF000000u;

    constexpr Color() noexcept = default;
    constexpr explicit Color(uint32_t raw_abgr) noexcept : abgr(raw_abgr) {}

    static constexpr Color rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFF) noexcept {
        return Color(
            static_cast<uint32_t>(r) |
            (static_cast<uint32_t>(g) << 8) |
            (static_cast<uint32_t>(b) << 16) |
            (static_cast<uint32_t>(a) << 24)
        );
    }

    static constexpr Color hex(uint32_t rgb, uint8_t a = 0xFF) noexcept {
        return rgba(
            static_cast<uint8_t>((rgb >> 16) & 0xFFu),
            static_cast<uint8_t>((rgb >> 8) & 0xFFu),
            static_cast<uint8_t>(rgb & 0xFFu),
            a
        );
    }

    constexpr uint8_t r() const noexcept { return static_cast<uint8_t>(abgr & 0xFFu); }
    constexpr uint8_t g() const noexcept { return static_cast<uint8_t>((abgr >> 8) & 0xFFu); }
    constexpr uint8_t b() const noexcept { return static_cast<uint8_t>((abgr >> 16) & 0xFFu); }
    constexpr uint8_t a() const noexcept { return static_cast<uint8_t>((abgr >> 24) & 0xFFu); }

    constexpr bool operator==(Color o) const noexcept { return abgr == o.abgr; }
    constexpr bool operator!=(Color o) const noexcept { return abgr != o.abgr; }
};

constexpr Color blend_color(Color base, Color target, uint8_t w) noexcept {
    uint32_t inv = 255u - w;
    uint8_t nr = static_cast<uint8_t>((base.r() * inv + target.r() * w + 127u) / 255u);
    uint8_t ng = static_cast<uint8_t>((base.g() * inv + target.g() * w + 127u) / 255u);
    uint8_t nb = static_cast<uint8_t>((base.b() * inv + target.b() * w + 127u) / 255u);
    return Color::rgba(nr, ng, nb, 0xFF);
}

struct ThemeTokens {
    ThemeMode mode;

    Color bg;
    Color surface;
    Color surface_alt;
    Color border;
    Color border_strong;

    Color text_primary;
    Color text_secondary;
    Color text_muted;

    Color accent;
    Color accent_subtle;
    Color ok;
    Color warn;
    Color danger;

    Color ecg_bg;
    Color ecg_grid_minor;
    Color ecg_grid_major;
    Color ecg_trace;
    Color ecg_trace_glow;
    Color ecg_trace_b;
    Color ecg_caliper;
};

namespace theme {

inline constexpr int kTopWidth     = 400;
inline constexpr int kTopHeight    = 240;
inline constexpr int kBottomWidth  = 320;
inline constexpr int kBottomHeight = 240;
inline constexpr int kHeaderHeight = 26;
inline constexpr int kTabBarHeight = 30;

constexpr bool is_light(ThemeMode m) noexcept {
    return m == ThemeMode::PaperPink     ||
           m == ThemeMode::ThermalOrange ||
           m == ThemeMode::NihonGreen    ||
           m == ThemeMode::ClinicLight   ||
           m == ThemeMode::WarmCream;
}

constexpr Color ink_on_accent(ThemeMode m) noexcept {
    return is_light(m) ? Color::hex(0xFFFFFF) : Color::hex(0x091216);
}

inline const char* theme_name_tr(ThemeMode m) noexcept {
    switch (m) {
        case ThemeMode::PaperPink:     return "Pembe EKG";
        case ThemeMode::ThermalOrange: return "Turuncu Termal";
        case ThemeMode::NihonGreen:    return "Yeşil Kağıt";
        case ThemeMode::CathLabCyan:   return "Kateter Lab";
        case ThemeMode::ClinicLight:   return "Klinik Beyaz";
        case ThemeMode::WarmCream:     return "Krem Okuma";
        case ThemeMode::NightShift:    return "Gece Nöbeti";
        case ThemeMode::IcuMonitor:
        default:                       return "Yoğun Bakım";
    }
}

inline const char* grid_mode_short(GridMode g) noexcept {
    if (g == GridMode::Major5mm) return "5mm";
    if (g == GridMode::Plain)    return "Düz";
    return "1+5mm";
}

inline const char* grid_mode_name(GridMode g) noexcept {
    if (g == GridMode::Major5mm) return "Sadece 5mm Kare";
    if (g == GridMode::Plain)    return "Düz Monitör";
    return "Tam Kareli (1+5mm)";
}

constexpr ThemeTokens make_tokens(ThemeMode m) noexcept {
    if (m == ThemeMode::PaperPink) {
        Color surf = Color::hex(0xFFFBF9);
        Color acc  = Color::hex(0xC83E4D);
        return ThemeTokens{
            ThemeMode::PaperPink,
            Color::hex(0xF8ECE9), surf, Color::hex(0xF2DFDC), Color::hex(0xE2C4C0), Color::hex(0xBC928D),
            Color::hex(0x1E1B20), Color::hex(0x5F4D50), Color::hex(0x927E81),
            acc, blend_color(surf, acc, 32), Color::hex(0x277A52), Color::hex(0xC27B1A), Color::hex(0xC8323F),
            Color::hex(0xFFF6F4), Color::hex(0xF5D7D3), Color::hex(0xE6ABA4),
            Color::hex(0x1B1921), Color::hex(0x746C7E), Color::hex(0xC43D4B), Color::hex(0x1E6BB8)
        };
    }
    if (m == ThemeMode::ThermalOrange) {
        Color surf = Color::hex(0xFFFDF9);
        Color acc  = Color::hex(0xC95B24);
        return ThemeTokens{
            ThemeMode::ThermalOrange,
            Color::hex(0xFAF0E4), surf, Color::hex(0xF3E2CE), Color::hex(0xE5C7A8), Color::hex(0xC29A74),
            Color::hex(0x241B15), Color::hex(0x635042), Color::hex(0x948070),
            acc, blend_color(surf, acc, 32), Color::hex(0x2A7E54), Color::hex(0xC47B1B), Color::hex(0xC63A3A),
            Color::hex(0xFFF9F1), Color::hex(0xF6DEC5), Color::hex(0xE6B688),
            Color::hex(0x1E1915), Color::hex(0x736355), Color::hex(0xC95B24), Color::hex(0x2467A6)
        };
    }
    if (m == ThemeMode::NihonGreen) {
        Color surf = Color::hex(0xF9FDFA);
        Color acc  = Color::hex(0x237A57);
        return ThemeTokens{
            ThemeMode::NihonGreen,
            Color::hex(0xEAF4EE), surf, Color::hex(0xDBEDE2), Color::hex(0xBFD9CA), Color::hex(0x8EB8A0),
            Color::hex(0x18261E), Color::hex(0x496153), Color::hex(0x7B9486),
            acc, blend_color(surf, acc, 30), Color::hex(0x1F8054), Color::hex(0xBD7D1E), Color::hex(0xC63B46),
            Color::hex(0xF3FBF6), Color::hex(0xD3ECDC), Color::hex(0x9CD0B2),
            Color::hex(0x15201B), Color::hex(0x5C786B), Color::hex(0xC44848), Color::hex(0x245EA8)
        };
    }
    if (m == ThemeMode::CathLabCyan) {
        Color surf = Color::hex(0x0D1926);
        Color acc  = Color::hex(0x4CD9EE);
        return ThemeTokens{
            ThemeMode::CathLabCyan,
            Color::hex(0x07101A), surf, Color::hex(0x142638), Color::hex(0x1E364E), Color::hex(0x3B5E80),
            Color::hex(0xEAF3FA), Color::hex(0x90AFC8), Color::hex(0x5A7B96),
            acc, blend_color(surf, acc, 38), Color::hex(0x4EE89B), Color::hex(0xF5BE55), Color::hex(0xF26470),
            Color::hex(0x050C14), Color::hex(0x0D1E2E), Color::hex(0x1A3650),
            Color::hex(0x52E2F5), Color::hex(0x1D6575), Color::hex(0xF56E7C), Color::hex(0xF5C758)
        };
    }
    if (m == ThemeMode::ClinicLight) {
        Color surf = Color::hex(0xFFFFFF);
        Color acc  = Color::hex(0x1D65A6);
        return ThemeTokens{
            ThemeMode::ClinicLight,
            Color::hex(0xEEF2F7), surf, Color::hex(0xE3EBF3), Color::hex(0xCFD9E5), Color::hex(0x9BB0C6),
            Color::hex(0x15202E), Color::hex(0x4E6178), Color::hex(0x8295AB),
            acc, blend_color(surf, acc, 28), Color::hex(0x1F8A5B), Color::hex(0xC9821E), Color::hex(0xCC3A47),
            Color::hex(0xFCFDFE), Color::hex(0xE8EFF6), Color::hex(0xC8D8E8),
            Color::hex(0x183E73), Color::hex(0x6D94C4), Color::hex(0xCC3A47), Color::hex(0xD4523B)
        };
    }
    if (m == ThemeMode::WarmCream) {
        Color surf = Color::hex(0xFFFDF8);
        Color acc  = Color::hex(0x3A6B5C);
        return ThemeTokens{
            ThemeMode::WarmCream,
            Color::hex(0xF4EEE2), surf, Color::hex(0xEAE2D2), Color::hex(0xDDD3BF), Color::hex(0xB5A890),
            Color::hex(0x2B241E), Color::hex(0x665B50), Color::hex(0x968A7C),
            acc, blend_color(surf, acc, 32), Color::hex(0x2F7E56), Color::hex(0xBD7D22), Color::hex(0xBD4040),
            Color::hex(0xFCF8EF), Color::hex(0xEBE2D1), Color::hex(0xD6C7AE),
            Color::hex(0x26211C), Color::hex(0x7C7266), Color::hex(0xBD4646), Color::hex(0x28629E)
        };
    }
    if (m == ThemeMode::NightShift) {
        Color surf = Color::hex(0x1C1E26);
        Color acc  = Color::hex(0xEEB35B);
        return ThemeTokens{
            ThemeMode::NightShift,
            Color::hex(0x13151B), surf, Color::hex(0x252833), Color::hex(0x303442), Color::hex(0x52586D),
            Color::hex(0xF0ECE4), Color::hex(0x9FA4B2), Color::hex(0x6D7282),
            acc, blend_color(surf, acc, 42), Color::hex(0x5AD08E), Color::hex(0xF2B857), Color::hex(0xEE666E),
            Color::hex(0x101218), Color::hex(0x1C202A), Color::hex(0x2B3140),
            Color::hex(0xF5BE68), Color::hex(0x7E6034), Color::hex(0xEE6874), Color::hex(0x5CD6E8)
        };
    }

    Color surf = Color::hex(0x0E1A20);
    Color acc  = Color::hex(0x3EE68E);
    return ThemeTokens{
        ThemeMode::IcuMonitor,
        Color::hex(0x071014), surf, Color::hex(0x15262E), Color::hex(0x1F3640), Color::hex(0x3A5E6E),
        Color::hex(0xEAF5F2), Color::hex(0x8CB0B8), Color::hex(0x587982),
        acc, blend_color(surf, acc, 40), Color::hex(0x45F296), Color::hex(0xF5BE55), Color::hex(0xF25F6C),
        Color::hex(0x050C0F), Color::hex(0x0D1E24), Color::hex(0x17353D),
        Color::hex(0x48F598), Color::hex(0x1B6D48), Color::hex(0xF26674), Color::hex(0x4CD9EE)
    };
}

} // namespace theme
} // namespace ekg3ds
