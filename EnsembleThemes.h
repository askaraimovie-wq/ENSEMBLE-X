#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

enum class ThemeVisualStyle : int
{
    PaperSketch = 0,     // Hand-drawn ink parchment lines & double outlines
    ClassicHardware = 1, // Beveled analog metal/wood hardware with metallic dials
    ModernFlat = 2,      // Crisp minimalist flat UI with glowing accent rings
    NeonCyber = 3,       // High-contrast futuristic neon glow
    TechnicalGrid = 4    // Architectural drafting grid lines
};

struct EnsembleTheme
{
    const char* name;
    ThemeVisualStyle style;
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
    bool isLightBg;
};

inline const std::array<EnsembleTheme, 10>& getEnsembleThemes()
{
    static const std::array<EnsembleTheme, 10> themes = {{
        // 0: Paper Sketch (Classic Hand-Drawn Parchment)
        { "Paper Sketch (Classic)", ThemeVisualStyle::PaperSketch,
          juce::Colour(0xFFF4EFE4), juce::Colour(0xFFFAF6EE), juce::Colour(0xFFE7DEC9),
          juce::Colour(0xFF1E1A16), juce::Colour(0xFF5D5347),
          juce::Colour(0xFFC46842), juce::Colour(0xFF3E6B5C),
          juce::Colour(0xFF28221C), juce::Colour(0xFFFCF9F2), juce::Colour(0xFFD5C8B0), true },

        // 1: Vintage Walnut & Brass (Classic Analog Hardware)
        { "Vintage Brass (Classic)", ThemeVisualStyle::ClassicHardware,
          juce::Colour(0xFF271C14), juce::Colour(0xFF36271C), juce::Colour(0xFF473324),
          juce::Colour(0xFFF7E9CF), juce::Colour(0xFFC4A77D),
          juce::Colour(0xFFDCA33B), juce::Colour(0xFFB5562E),
          juce::Colour(0xFF8C6B47), juce::Colour(0xFF523C2A), juce::Colour(0xFF1A120C), false },

        // 2: Analog Console 70s (Classic Studio Rack)
        { "Analog Console (Classic)", ThemeVisualStyle::ClassicHardware,
          juce::Colour(0xFF2B2E33), juce::Colour(0xFF373B42), juce::Colour(0xFF454A54),
          juce::Colour(0xFFF2EDE4), juce::Colour(0xFFA7B0BC),
          juce::Colour(0xFFE87A35), juce::Colour(0xFF5CB89C),
          juce::Colour(0xFF6B7280), juce::Colour(0xFFEAE2D3), juce::Colour(0xFF1E2024), false },

        // 3: Taiko Lacquer (Classic Japanese Red & Gold)
        { "Taiko Lacquer (Classic)", ThemeVisualStyle::ClassicHardware,
          juce::Colour(0xFF1A1112), juce::Colour(0xFF28181A), juce::Colour(0xFF392124),
          juce::Colour(0xFFF9EFE8), juce::Colour(0xFFC49E9E),
          juce::Colour(0xFFE03E3E), juce::Colour(0xFFE8B441),
          juce::Colour(0xFF8C494E), juce::Colour(0xFF341E21), juce::Colour(0xFF120A0B), false },

        // 4: Blueprint Draft (Technical Sketch)
        { "Blueprint Tech (Draft)", ThemeVisualStyle::TechnicalGrid,
          juce::Colour(0xFF102438), juce::Colour(0xFF17334E), juce::Colour(0xFF204466),
          juce::Colour(0xFFEBF5FC), juce::Colour(0xFF8FB8D9),
          juce::Colour(0xFF4CC3F7), juce::Colour(0xFFF2B949),
          juce::Colour(0xFF5E96C2), juce::Colour(0xFF142D45), juce::Colour(0xFF0A1826), false },

        // 5: Modern Minimal Light (Clean Apple/Ableton White)
        { "Minimal White (Modern)", ThemeVisualStyle::ModernFlat,
          juce::Colour(0xFFF2F4F7), juce::Colour(0xFFFFFFFF), juce::Colour(0xFFE5E9F0),
          juce::Colour(0xFF181C24), juce::Colour(0xFF647082),
          juce::Colour(0xFF2B6EF3), juce::Colour(0xFF12B886),
          juce::Colour(0xFFCBD2DF), juce::Colour(0xFFF8FAFC), juce::Colour(0xFFDCE2EC), true },

        // 6: Modern Studio Dark (Sleek Matte Flat)
        { "Studio Matte (Modern)", ThemeVisualStyle::ModernFlat,
          juce::Colour(0xFF121418), juce::Colour(0xFF1B1F26), juce::Colour(0xFF252B36),
          juce::Colour(0xFFF0F4FA), juce::Colour(0xFF8B97AB),
          juce::Colour(0xFFFF7A30), juce::Colour(0xFF32C9B0),
          juce::Colour(0xFF363F4F), juce::Colour(0xFF242A34), juce::Colour(0xFF0D0F13), false },

        // 7: Carbon Emerald (Modern Pro Audio)
        { "Carbon Emerald (Modern)", ThemeVisualStyle::ModernFlat,
          juce::Colour(0xFF111716), juce::Colour(0xFF192220), juce::Colour(0xFF23302D),
          juce::Colour(0xFFEAF7F3), juce::Colour(0xFF88ABA1),
          juce::Colour(0xFF26D99B), juce::Colour(0xFFF2B84B),
          juce::Colour(0xFF344D46), juce::Colour(0xFF1E2A27), juce::Colour(0xFF0B100F), false },

        // 8: Cyber Neon (Modern Futuristic Glow)
        { "Cyber Neon (Modern)", ThemeVisualStyle::NeonCyber,
          juce::Colour(0xFF0B0C14), juce::Colour(0xFF131624), juce::Colour(0xFF1D2238),
          juce::Colour(0xFFF0F6FF), juce::Colour(0xFF8994BD),
          juce::Colour(0xFF00E5FF), juce::Colour(0xFFFF2E93),
          juce::Colour(0xFF35457A), juce::Colour(0xFF171B2E), juce::Colour(0xFF07080E), false },

        // 9: Nordic Slate (Modern Soft Glass)
        { "Nordic Frost (Modern)", ThemeVisualStyle::ModernFlat,
          juce::Colour(0xFFE6ECF2), juce::Colour(0xFFF4F7FA), juce::Colour(0xFFD5E0EA),
          juce::Colour(0xFF1B2735), juce::Colour(0xFF566B82),
          juce::Colour(0xFF0D8ABC), juce::Colour(0xFFD96B43),
          juce::Colour(0xFF9EB3C7), juce::Colour(0xFFFAFCFE), juce::Colour(0xFFC2D1DF), true }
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
