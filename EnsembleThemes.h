#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

struct EnsembleTheme
{
    const char* name;
    juce::Colour bg;
    juce::Colour panel;
    juce::Colour panelAlt;
    juce::Colour ink;
    juce::Colour inkMuted;
    juce::Colour accent;
    juce::Colour accent2;
    juce::Colour border;
    juce::Colour knobFill;
    juce::Colour sliderTrack;
    bool isPaperSketch;
};

inline const std::array<EnsembleTheme, 10>& getEnsembleThemes()
{
    static const std::array<EnsembleTheme, 10> themes = {{
        // 0: Noise+Paper Sketch (Default)
        { "Paper Sketch",
          juce::Colour(0xFFF3ECDD), juce::Colour(0xFFEAE0CA), juce::Colour(0xFFDFD3B9),
          juce::Colour(0xFF231F1A), juce::Colour(0xFF6B6052),
          juce::Colour(0xFFB8542C), juce::Colour(0xFF3E6B5C),
          juce::Colour(0xFF3A3229), juce::Colour(0xFFF8F3E8), juce::Colour(0xFFCBBCA1), true },

        // 1: Studio Dark
        { "Studio Dark",
          juce::Colour(0xFF17191E), juce::Colour(0xFF21242C), juce::Colour(0xFF2A2E38),
          juce::Colour(0xFFECEFF4), juce::Colour(0xFF94A0B2),
          juce::Colour(0xFFE08E45), juce::Colour(0xFF4CA89B),
          juce::Colour(0xFF3E4454), juce::Colour(0xFF2F3440), juce::Colour(0xFF13151A), false },

        // 2: Vintage Wood
        { "Vintage Wood",
          juce::Colour(0xFF2C2017), juce::Colour(0xFF3B2B1E), juce::Colour(0xFF4A3626),
          juce::Colour(0xFFF5E6C8), juce::Colour(0xFFC0A47E),
          juce::Colour(0xFFD99B38), juce::Colour(0xFF9E4B2B),
          juce::Colour(0xFF6D5139), juce::Colour(0xFF563F2C), juce::Colour(0xFF221811), false },

        // 3: Blueprint Ink
        { "Blueprint Ink",
          juce::Colour(0xFF13293D), juce::Colour(0xFF1B3A54), juce::Colour(0xFF224869),
          juce::Colour(0xFFE8F1F8), juce::Colour(0xFF8FB4D1),
          juce::Colour(0xFF52B6E8), juce::Colour(0xFFF0B44C),
          juce::Colour(0xFF4C7FA8), juce::Colour(0xFF16324A), juce::Colour(0xFF0E1F2E), true },

        // 4: Taiko Crimson
        { "Taiko Crimson",
          juce::Colour(0xFF1E1415), juce::Colour(0xFF2C1C1E), juce::Colour(0xFF3B2427),
          juce::Colour(0xFFF7ECE6), juce::Colour(0xFFB89696),
          juce::Colour(0xFFD93B3B), juce::Colour(0xFFE2A93B),
          juce::Colour(0xFF6A3A3E), juce::Colour(0xFF362123), juce::Colour(0xFF150D0E), false },

        // 5: Forest Moss
        { "Forest Moss",
          juce::Colour(0xFF1B241E), juce::Colour(0xFF25322A), juce::Colour(0xFF2F4035),
          juce::Colour(0xFFEAF2EC), juce::Colour(0xFF9AB3A1),
          juce::Colour(0xFF7BB661), juce::Colour(0xFFD4A34C),
          juce::Colour(0xFF4C6654), juce::Colour(0xFF2C3B31), juce::Colour(0xFF141B16), false },

        // 6: Desert Sand
        { "Desert Sand",
          juce::Colour(0xFFEADBC4), juce::Colour(0xFFDFCBAF), juce::Colour(0xFFD2BA99),
          juce::Colour(0xFF302318), juce::Colour(0xFF705842),
          juce::Colour(0xFFC45B2C), juce::Colour(0xFF2C6E73),
          juce::Colour(0xFF594330), juce::Colour(0xFFF2E6D3), juce::Colour(0xFFBFA685), true },

        // 7: Midnight Slate
        { "Midnight Slate",
          juce::Colour(0xFF141821), juce::Colour(0xFF1E2433), juce::Colour(0xFF283044),
          juce::Colour(0xFFE6ECF7), juce::Colour(0xFF8C9BB8),
          juce::Colour(0xFF6B8AFF), juce::Colour(0xFF38C9B5),
          juce::Colour(0xFF3F4C6B), juce::Colour(0xFF242B3D), juce::Colour(0xFF0E1118), false },

        // 8: Royal Gold
        { "Royal Gold",
          juce::Colour(0xFF181612), juce::Colour(0xFF24211B), juce::Colour(0xFF302C23),
          juce::Colour(0xFFF7EFE0), juce::Colour(0xFFB5A482),
          juce::Colour(0xFFD9AE48), juce::Colour(0xFFA86A28),
          juce::Colour(0xFF6E5C38), juce::Colour(0xFF2D281F), juce::Colour(0xFF110F0C), false },

        // 9: Chalk Mono
        { "Chalk Mono",
          juce::Colour(0xFFE6E6E2), juce::Colour(0xFFD8D8D2), juce::Colour(0xFFC9C9C2),
          juce::Colour(0xFF1A1A1A), juce::Colour(0xFF5C5C59),
          juce::Colour(0xFF2F2F2F), juce::Colour(0xFF6E6E6A),
          juce::Colour(0xFF383838), juce::Colour(0xFFF2F2EE), juce::Colour(0xFFB5B5AE), true }
    }};
    return themes;
}

inline juce::Font makeUIFont(float height, bool bold = false)
{
    auto opts = juce::FontOptions(height);
    if (bold)
        opts = opts.withStyle("Bold");
    return juce::Font(opts);
}
