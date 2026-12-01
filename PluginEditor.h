#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "EnsembleThemes.h"

// Custom Paper-Sketch & Theme-Aware LookAndFeel
class EnsembleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setTheme(const EnsembleTheme& t) { theme = t; }
    const EnsembleTheme& getTheme() const { return theme; }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

private:
    EnsembleTheme theme = getEnsembleThemes()[0];
};

// Interactive Color-Coded Piano Strip (12 Pair Groups)
class PairKeyboardStrip : public juce::Component
{
public:
    explicit PairKeyboardStrip(EnsembleXAudioProcessor& p);
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

    std::function<void(int)> onGroupClicked;

private:
    EnsembleXAudioProcessor& proc;
    EnsembleTheme theme = getEnsembleThemes()[0];

    struct KeyRect { int note; int groupIdx; bool isRight; bool isBlack; juce::Rectangle<float> rect; juce::Colour col; };
    std::vector<KeyRect> keys;
    void rebuildKeyLayout();
    void resized() override { rebuildKeyLayout(); }
};

class EnsembleXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit EnsembleXAudioProcessorEditor(EnsembleXAudioProcessor&);
    ~EnsembleXAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    static constexpr int kBaseW = 812;
    static constexpr int kBaseH = 600;

    EnsembleXAudioProcessor& proc;
    EnsembleLookAndFeel lnf;

    // Root 812x600 container scaled cleanly by 25% / 50% / 100% buttons
    juce::Component rootCanvas;

    // --- Top Header Controls ---
    std::array<juce::TextButton, 5> packButtons; // ALL, TAIKO, WORLD, DRAMA, FOLK
    juce::TextButton tabGlobalBtn { "GLOBAL" };
    juce::TextButton tabGroupsBtn { "GROUPS" };
    juce::TextButton tabSourceBtn { "SOURCE" };
    juce::ComboBox themeBox;
    juce::TextButton scale25Btn  { "25%" };
    juce::TextButton scale50Btn  { "50%" };
    juce::TextButton scale100Btn { "100%" };
    juce::Label telemetryLabel;

    int currentPage = 0; // 0=GLOBAL, 1=GROUPS, 2=SOURCE

    // --- Page Containers ---
    juce::Component pageGlobal;
    juce::Component pageGroups;
    juce::Component pageSource;

    PairKeyboardStrip keyboardStrip;

    // --- PAGE 1: GLOBAL ---
    juce::TextButton presetPrevBtn { "<" };
    juce::TextButton presetNextBtn { ">" };
    juce::Label presetNameLabel;
    juce::TextButton masterDiceBtn { "MASTER DICE" };
    juce::TextButton presetSaveBtn { "SAVE" };
    juce::TextButton presetLoadBtn { "LOAD" };
    int currentFactoryIdx = 0;

    // EQ DNA
    juce::ToggleButton eqOnBtn { "EQ DNA" };
    juce::ComboBox eqModeBox;
    juce::Slider eqMixSlider, driveSlider, widthSlider, velVolSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> eqMixAtt, driveAtt, widthAtt, velVolAtt;

    // 4 Virtual Mic Mixer
    std::array<juce::Slider, 4> micFaders;
    std::array<juce::TextButton, 4> micMuteBtns;
    std::array<juce::TextButton, 4> micSoloBtns;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> micAtts;

    // Reverb
    juce::ToggleButton revOnBtn { "REVERB" };
    juce::ComboBox revModeBox;
    juce::Slider revMixSlider, revPreSlider, revSizeSlider, revFilterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> revMixAtt, revPreAtt, revSizeAtt, revFilterAtt;

    // --- PAGE 2: GROUPS ---
    struct SlotRowUI
    {
        juce::ComboBox sampleBox;
        juce::Label sizeTag;
        juce::TextButton playBtn { ">" };
        juce::TextButton muteBtn { "M" };
        juce::TextButton soloBtn { "S" };
        juce::Slider volSlider;
        juce::Slider panSlider;
        juce::Slider tuneSlider;
    };
    std::array<SlotRowUI, EnsembleX::kNumSlotsPerGroup> slotRows;

    juce::TextButton grpPrevBtn { "<" };
    juce::TextButton grpNextBtn { ">" };
    juce::Label grpNameLabel;
    juce::TextButton grpMuteBtn  { "M" };
    juce::TextButton grpSoloBtn  { "S" };
    juce::TextButton grpClearBtn { "CLEAR" };
    juce::TextButton grpCopyBtn  { "COPY" };
    juce::TextButton grpPasteBtn { "PASTE" };
    juce::ToggleButton selectViaMidiBtn { "SELECT VIA MIDI" };

    // Filter / Env
    juce::ToggleButton grpFilterBtn { "FILTER" };
    juce::ToggleButton grpEnvBtn    { "ENV" };
    juce::Slider grpCutSlider, grpResSlider, grpShelfSlider, grpAttSlider, grpRelSlider;

    // Center Big 3 + 4 Mic Offsets
    juce::Slider grpPitchSlider, grpUnitySlider, grpVolSlider;
    std::array<juce::Slider, 4> grpMicOffSliders;

    // Group Creator Settings + Dice
    juce::ComboBox createNumBox, createSizeBox, createPitchBox, createPanBox;
    juce::TextButton createGroupDiceBtn { "CREATE GROUP" };

    // --- PAGE 3: SOURCE (Creator Mode) ---
    juce::TextButton pickRootBtn { "SELECT ROOT LIBRARY FOLDER" };
    juce::Label rootPathLabel;
    std::array<juce::TextButton, 4> pickSizeBtns;
    std::array<juce::Label, 4> sizePathLabels;
    juce::TextButton rescanBtn { "RESCAN ALL FOLDERS" };
    juce::ToggleButton builtInFallbackBtn { "Enable Built-In Demo Test Sounds (when folders are empty)" };
    juce::Label catalogStatusLabel;

    // Realism Calibration Knobs
    juce::Slider rrPitchSlider, rrToneSlider, humanMsSlider, randVolSlider, startOffSlider, velToneSlider;

    // Async FileChooser (kept alive as member for JUCE 8)
    std::unique_ptr<juce::FileChooser> fileChooser;

    int lastSeenSelectedGroup = -1;

    void setupKnob(juce::Slider& s, double minV, double maxV, double defV, const juce::String& suffix = {});
    void setupBarSlider(juce::Slider& s, double minV, double maxV, double defV);
    void switchPage(int page);
    void applyTheme(int themeIdx);
    void applyUIScale(int scaleMode);
    void refreshGroupsPageFromState();
    void refreshSlotComboChoices();
    void refreshSourcePageLabels();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessorEditor)
};
