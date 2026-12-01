#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "EnsembleThemes.h"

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

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

private:
    EnsembleTheme theme = getEnsembleThemes()[0];
};

// Crisp Vector Gear Icon Button for Top-Right Settings
// Floating Settings Popover Card (renders cleanly ON TOP of all page controls)
class SettingsPopoverPanel : public juce::Component
{
public:
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void paint(juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(theme.panel);
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(b, 8.0f, 2.0f);
    }
private:
    EnsembleTheme theme = getEnsembleThemes()[0];
};

class GearIconButton : public juce::Button
{
public:
    GearIconButton() : juce::Button("Settings") {}
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void paintButton(juce::Graphics& g, bool isHovered, bool isDown) override;
private:
    EnsembleTheme theme = getEnsembleThemes()[0];
};

// Interactive Animated 3-Octave (FL C4-C6, A# & B Empty) + 10 Red FX White Keys Keyboard
class AnimatedEnsembleKeyboard : public juce::Component
{
public:
    explicit AnimatedEnsembleKeyboard(EnsembleXAudioProcessor& p);
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void tickAnimation(); // Called at 30 Hz for silky-smooth press bounce!
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    std::function<void(int)> onGroupSelected;

private:
    EnsembleXAudioProcessor& proc;
    EnsembleTheme theme = getEnsembleThemes()[0];

    struct KeyInfo
    {
        int note = 0;
        int groupIdx = -1; // 0..14 Drum Groups, 15 = FX Bank, -1 = Empty/Unmapped
        int fxIdx = -1;    // 0..9 for Red FX Keys
        bool isRight = false;
        bool isBlack = false;
        juce::Rectangle<float> rect;
        juce::Colour baseCol;
        juce::String octaveTag;
    };
    std::vector<KeyInfo> keys;
    std::array<float, 128> animDepth {}; // 0.0 (up) .. 1.0 (pressed down!)
    int mouseHeldNote = -1;

    void rebuildKeyLayout();
    void resized() override { rebuildKeyLayout(); }
    int findNoteAt(juce::Point<float> pt, int& outGroup) const;
};

// Clean Windows-Explorer-Style Visual List with Folder / Audio File Icons
class ExplorerListBox : public juce::ListBox, public juce::ListBoxModel
{
public:
    enum class IconMode { Folder, AudioFile };

    explicit ExplorerListBox(IconMode m) : mode(m)
    {
        setModel(this);
        setRowHeight(24);
    }

    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void setItems(const juce::StringArray& newItems)
    {
        items = newItems;
        updateContent();
        repaint();
    }

    int getNumRows() override { return items.size(); }
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override
    {
        if (onRowClicked) onRowClicked(row);
    }

    std::function<void(int)> onRowClicked;

private:
    IconMode mode;
    EnsembleTheme theme = getEnsembleThemes()[0];
    juce::StringArray items;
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
    juce::Component rootCanvas;

    // --- Header ---
    juce::TextButton tabGlobalBtn { "GLOBAL" };
    juce::TextButton tabGroupsBtn { "GROUPS" };
    juce::TextButton tabSourceBtn { "SOURCE" };
    juce::Label telemetryLabel;
    GearIconButton settingsGearBtn;

    int currentPage = 0; // 0=GLOBAL, 1=GROUPS, 2=SOURCE
    bool settingsOpen = false;

    // --- Floating Settings Popover (Themes + 25%/50%/100% Scale) ---
    SettingsPopoverPanel settingsPopover;
    juce::Label settingsTitleLbl { {}, "SETTINGS" };
    juce::Label settingsThemeLbl { {}, "THEMES" };
    juce::Label settingsScaleLbl { {}, "UI SCALE" };
    juce::ComboBox themeBox;
    juce::TextButton scale25Btn  { "25%" };
    juce::TextButton scale50Btn  { "50%" };
    juce::TextButton scale100Btn { "100%" };

    // --- Pages & Animated Keyboard ---
    juce::Component pageGlobal;
    juce::Component pageGroups;
    juce::Component pageSource;
    AnimatedEnsembleKeyboard keyboardStrip;

    // --- PAGE 1: GLOBAL ---
    juce::ComboBox globalPackBox;
    juce::ComboBox globalPresetBox;
    std::vector<juce::File> listedPresetFiles;

    // EQ DNA
    juce::ToggleButton eqOnBtn { "" };
    juce::ComboBox eqModeBox;
    juce::Slider eqMixSlider, driveSlider, widthSlider, velVolSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> eqMixAtt, driveAtt, widthAtt, velVolAtt;

    // Virtual Mic Mixer
    std::array<juce::Slider, 4> micFaders;
    std::array<juce::TextButton, 4> micMuteBtns;
    std::array<juce::TextButton, 4> micSoloBtns;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> micAtts;

    // Reverb
    juce::ToggleButton revOnBtn { "" };
    juce::ComboBox revModeBox;
    juce::Slider revMixSlider, revPreSlider, revSizeSlider, revFilterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> revMixAtt, revPreAtt, revSizeAtt, revFilterAtt;

    // --- PAGE 2: GROUPS ---
    struct SlotRowUI
    {
        juce::Label numLbl;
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

    // Filter & Env
    juce::ToggleButton grpFilterBtn { "" };
    juce::ToggleButton grpEnvBtn    { "" };
    juce::Slider grpCutSlider, grpResSlider, grpShelfSlider, grpAttSlider, grpRelSlider;

    // Center Big 3 + UNITY On/Off Dot + 4 Mic Offsets
    juce::ToggleButton grpUnityOnBtn { "" };
    juce::Slider grpPitchSlider, grpUnitySlider, grpVolSlider;
    std::array<juce::Slider, 4> grpMicOffSliders;

    // Drum Group Creator
    juce::ComboBox createNumBox, createSizeBox, createPitchBox, createPanBox;
    juce::TextButton createGroupDiceBtn { "CREATE GROUP" };

    // --- PAGE 3: SOURCE (Explorer + Creator Preset Manager + Realism) ---
    ExplorerListBox packListBox     { ExplorerListBox::IconMode::Folder };
    ExplorerListBox categoryListBox { ExplorerListBox::IconMode::Folder };
    ExplorerListBox sampleListBox   { ExplorerListBox::IconMode::AudioFile };

    juce::TextButton addPackBtn    { "+ ADD PACK" };
    juce::TextButton deletePackBtn { "DELETE" };
    juce::TextButton linkCatBtn    { "LINK FOLDER" };
    juce::TextButton rescanBtn     { "RESCAN" };

    int selectedExplorerPackIdx = -1;
    int selectedExplorerCatIdx = 0; // 0=BIG, 1=MED, 2=SMALL, 3=HIGH, 4=IMPACTS/FX
    std::vector<EnsembleX::SampleEntry> currentExplorerSamples;

    // Creator Preset Manager (SOURCE only)
    juce::TextEditor presetNameEditor;
    juce::ComboBox presetTargetPackBox;
    juce::TextButton savePresetBtn      { "SAVE PRESET" };
    juce::TextButton overwritePresetBtn { "OVERWRITE" };
    juce::TextButton deletePresetBtn    { "DELETE" };

    // Realism Calibration
    juce::Slider rrPitchSlider, rrToneSlider, humanMsSlider, randVolSlider, startOffSlider, velToneSlider;

    std::unique_ptr<juce::FileChooser> fileChooser;
    int lastSeenSelectedGroup = -1;

    void setupKnob(juce::Slider& s, double minV, double maxV, double defV);
    void setupRailSlider(juce::Slider& s, double minV, double maxV, double defV);
    void switchPage(int page);
    void toggleSettingsPopover(bool show);
    void applyTheme(int themeIdx);
    void applyUIScale(int scaleMode);
    void refreshPackDropdowns();
    void refreshGlobalPresetDropdown();
    void refreshExplorerUI();
    void refreshSlotComboChoices();
    void refreshGroupsPageFromState();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessorEditor)
};
