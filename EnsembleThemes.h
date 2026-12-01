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
        // 0: Paper Sketch (Default - Warm Parchment & Crisp Charcoal Ink)
        { "Paper Sketch",
          juce::Colour(0xFFF4EFE4), juce::Colour(0xFFFAF6EE), juce::Colour(0xFFE7DEC9),
          juce::Colour(0xFF1E1A16), juce::Colour(0xFF5D5347),
          juce::Colour(0xFFC46842), juce::Colour(0xFF3E6B5C),
          juce::Colour(0xFF28221C), juce::Colour(0xFFFCF9F2), juce::Colour(0xFFD5C8B0), true },

        // 1: Studio Dark
        { "Studio Dark",
          juce::Colour(0xFF16181D), juce::Colour(0xFF20232B), juce::Colour(0xFF2A2E38),
          juce::Colour(0xFFECEFF4), juce::Colour(0xFF94A0B2),
          juce::Colour(0xFFE08E45), juce::Colour(0xFF4CA89B),
          juce::Colour(0xFF454C5E), juce::Colour(0xFF2C313D), juce::Colour(0xFF111318), false },

        // 2: Vintage Wood
        { "Vintage Wood",
          juce::Colour(0xFF2B1F16), juce::Colour(0xFF3A2A1E), juce::Colour(0xFF4B3727),
          juce::Colour(0xFFF5E6C8), juce::Colour(0xFFC5A982),
          juce::Colour(0xFFD99B38), juce::Colour(0xFFB8542C),
          juce::Colour(0xFF7B5D43), juce::Colour(0xFF563F2C), juce::Colour(0xFF1E150F), false },

        // 3: Blueprint Ink
        { "Blueprint Ink",
          juce::Colour(0xFF12263A), juce::Colour(0xFF193550), juce::Colour(0xFF214568),
          juce::Colour(0xFFEAF3FA), juce::Colour(0xFF93B8D6),
          juce::Colour(0xFF52B6E8), juce::Colour(0xFFF0B44C),
          juce::Colour(0xFF6BA0C9), juce::Colour(0xFF152D44), juce::Colour(0xFF0C1A28), true },

        // 4: Taiko Crimson
        { "Taiko Crimson",
          juce::Colour(0xFF1D1314), juce::Colour(0xFF2B1B1D), juce::Colour(0xFF3C2528),
          juce::Colour(0xFFF8EDE7), juce::Colour(0xFFBFA0A0),
          juce::Colour(0xFFD94444), juce::Colour(0xFFE2A93B),
          juce::Colour(0xFF7A4448), juce::Colour(0xFF362123), juce::Colour(0xFF130B0C), false },

        // 5: Forest Moss
        { "Forest Moss",
          juce::Colour(0xFF19221C), juce::Colour(0xFF233028), juce::Colour(0xFF2E3F34),
          juce::Colour(0xFFEBF3ED), juce::Colour(0xFF9CB5A3),
          juce::Colour(0xFF7BB661), juce::Colour(0xFFD4A34C),
          juce::Colour(0xFF567360), juce::Colour(0xFF2B3A30), juce::Colour(0xFF121914), false },

        // 6: Desert Sand
        { "Desert Sand",
          juce::Colour(0xFFEBDCC6), juce::Colour(0xFFF3E9D8), juce::Colour(0xFFDCC7AA),
          juce::Colour(0xFF2B1F15), juce::Colour(0xFF6B533E),
          juce::Colour(0xFFC45B2C), juce::Colour(0xFF2C6E73),
          juce::Colour(0xFF473424), juce::Colour(0xFFF8F0E3), juce::Colour(0xFFCBB495), true },

        // 7: Midnight Slate
        { "Midnight Slate",
          juce::Colour(0xFF131720), juce::Colour(0xFF1D2332), juce::Colour(0xFF283044),
          juce::Colour(0xFFE7EDF8), juce::Colour(0xFF8F9EBB),
          juce::Colour(0xFF6B8AFF), juce::Colour(0xFF38C9B5),
          juce::Colour(0xFF465578), juce::Colour(0xFF242B3D), juce::Colour(0xFF0D1017), false },

        // 8: Royal Gold
        { "Royal Gold",
          juce::Colour(0xFF171511), juce::Colour(0xFF23201A), juce::Colour(0xFF312C22),
          juce::Colour(0xFFF8F0E1), juce::Colour(0xFFB8A785),
          juce::Colour(0xFFD9AE48), juce::Colour(0xFFA86A28),
          juce::Colour(0xFF7A663F), juce::Colour(0xFF2D281F), juce::Colour(0xFF0F0D0A), false },

        // 9: Chalk Mono
        { "Chalk Mono",
          juce::Colour(0xFFE8E8E4), juce::Colour(0xFFF4F4F0), juce::Colour(0xFFD2D2CC),
          juce::Colour(0xFF161616), juce::Colour(0xFF555552),
          juce::Colour(0xFF363636), juce::Colour(0xFF6E6E6A),
          juce::Colour(0xFF262626), juce::Colour(0xFFFAFAFA), juce::Colour(0xFFC0C0BA), true }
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
