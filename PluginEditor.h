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

// Reusable crisp vector icon button (Gear, EQ Wave, Mini Piano, Dice, Globe, Dot)
class VectorIconButton : public juce::Button
{
public:
    enum class IconType { Gear, EqWave, MiniPiano, Dice, Globe, SmallDot };

    explicit VectorIconButton(IconType type, const juce::String& name = {})
        : juce::Button(name), iconType(type) {}

    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void paintButton(juce::Graphics& g, bool isHovered, bool isDown) override;

private:
    IconType iconType;
    EnsembleTheme theme = getEnsembleThemes()[0];
};

// Floating Settings Popover (10 Classic-to-Modern Themes + SET DEFAULT + 75% / 100% / 125% Scale)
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

// Interactive Animated 3-Octave (FL C4-C6, A# & B Empty) + 10 Red FX White Keys Keyboard
class AnimatedEnsembleKeyboard : public juce::Component
{
public:
    explicit AnimatedEnsembleKeyboard(EnsembleXAudioProcessor& p);
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void tickAnimation();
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
        int groupIdx = -1;
        int fxIdx = -1;
        bool isRight = false;
        bool isBlack = false;
        juce::Rectangle<float> rect;
        juce::Colour baseCol;
        juce::String octaveTag;
    };
    std::vector<KeyInfo> keys;
    std::array<float, 128> animDepth {};
    int mouseHeldNote = -1;

    void rebuildKeyLayout();
    void resized() override { rebuildKeyLayout(); }
    int findNoteAt(juce::Point<float> pt, int& outGroup) const;
};

// Mini-Piano Load/Unload RAM Group Panel (Toggled by Right Piano Icon on GLOBAL)
class LoadUnloadPianoCard : public juce::Component
{
public:
    explicit LoadUnloadPianoCard(EnsembleXAudioProcessor& p);
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;

    std::function<void()> onRamStateChanged;

private:
    EnsembleXAudioProcessor& proc;
    EnsembleTheme theme = getEnsembleThemes()[0];

    struct MiniKey { int groupIdx; bool isBlack; juce::Rectangle<float> rect; juce::Colour col; };
    std::vector<MiniKey> miniKeys;
    void rebuildLayout();
    void resized() override { rebuildLayout(); }
};

// Full 6-Band Parametric Equalizer + Output Gain + Clip LED Panel (Toggled by Left EQ Icon on GLOBAL)
class FullEqualizerPanel : public juce::Component
{
public:
    explicit FullEqualizerPanel(EnsembleXAudioProcessor& p);
    void setTheme(const EnsembleTheme& t) { theme = t; repaint(); }
    void syncFromProcessor();
    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void()> onQuickBandsChanged;

private:
    EnsembleXAudioProcessor& proc;
    EnsembleTheme theme = getEnsembleThemes()[0];

    juce::ToggleButton eqEnableBtn { "" };
    juce::Slider hpCut, hpRes, lowFreq, lowGain, lmFreq, lmBW, lmGain, hmFreq, hmBW, hmGain, hiFreq, hiGain, lpCut, lpRes, outGain;
    juce::TextButton hpPoleBtn { "1" };
    juce::TextButton lowShapeBtn { "SHF" };
    juce::TextButton hiShapeBtn { "SHF" };
    juce::TextButton lpPoleBtn { "1" };

    void initKnob(juce::Slider& s, double mn, double mx, double defV, double skewMid = -1.0);
};

// Manual Drag & Drop Category Box for SOURCE Page (5 side-by-side boxes!)
class ManualDropZoneBox : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          public juce::ListBoxModel
{
public:
    ManualDropZoneBox(int boxSlotIdx, bool isFxBox);
    void setTheme(const EnsembleTheme& t);
    void setCategoryData(const juce::String& title, const std::vector<juce::File>& files);
    void paint(juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void fileDragEnter(const juce::StringArray&, int, int) override { dragHover = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragHover = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override;

    int getNumRows() override { return static_cast<int>(sampleFiles.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;

    std::function<void(int, const juce::String&)> onTitleRenamed;
    std::function<void(int, const juce::StringArray&)> onFilesDroppedInBox;
    std::function<void(int)> onAddClicked;
    std::function<void(int)> onClearClicked;
    std::function<void(const juce::File&)> onFileAudition;

private:
    int boxIdx = 0;
    bool fxBox = false;
    bool dragHover = false;
    EnsembleTheme theme = getEnsembleThemes()[0];

    juce::TextEditor titleEditor;
    juce::ListBox listBox;
    juce::Label countLabel;
    juce::TextButton addBtn { "+ ADD" };
    juce::TextButton clrBtn { "CLR" };
    std::vector<juce::File> sampleFiles;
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
    VectorIconButton settingsGearBtn { VectorIconButton::IconType::Gear, "Settings" };

    int currentPage = 0;
    bool settingsOpen = false;
    bool fullEqOpen = false;
    bool loadUnloadPianoOpen = false;

    // --- Floating Settings Popover ---
    SettingsPopoverPanel settingsPopover;
    juce::Label settingsTitleLbl { {}, "SETTINGS" };
    juce::Label settingsThemeLbl { {}, "THEMES (CLASSIC TO MODERN)" };
    juce::Label settingsScaleLbl { {}, "UI SCALE" };
    juce::ComboBox themeBox;
    juce::TextButton setDefaultThemeBtn { "SET DEFAULT" };
    juce::TextButton scale75Btn  { "75%" };
    juce::TextButton scale100Btn { "100%" };
    juce::TextButton scale125Btn { "125%" };

    // --- Pages & Keyboard ---
    juce::Component pageGlobal;
    juce::Component pageGroups;
    juce::Component pageSource;
    AnimatedEnsembleKeyboard keyboardStrip;

    // --- PAGE 1: GLOBAL ---
    juce::ComboBox globalPackBox;
    juce::ComboBox globalPresetBox;
    std::vector<juce::File> listedPresetFiles;

    VectorIconButton leftEqExpandBtn  { VectorIconButton::IconType::EqWave, "Full EQ" };
    VectorIconButton rightPianoRamBtn { VectorIconButton::IconType::MiniPiano, "RAM Load/Unload" };
    LoadUnloadPianoCard loadUnloadPianoCard;
    FullEqualizerPanel fullEqualizerPanel;

    // Quick EQUALIZER + DRIVE + WIDTH (Center-Out) + VEL > VOL
    juce::ToggleButton eqQuickOnBtn { "" };
    juce::Slider quickLowSlider, quickMidSlider, quickHighSlider;
    VectorIconButton driveOnDot { VectorIconButton::IconType::SmallDot, "Drive ON" };
    VectorIconButton widthOnDot { VectorIconButton::IconType::SmallDot, "Width ON" };
    juce::Slider driveSlider, widthSlider, velVolSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt, widthAtt, velVolAtt;

    // MIXER (CLOSE / MID / FAR / ROOM + M/S only)
    std::array<juce::Slider, 4> micFaders;
    std::array<juce::TextButton, 4> micMuteBtns;
    std::array<juce::TextButton, 4> micSoloBtns;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> micAtts;

    // 20 REVERBS
    juce::ToggleButton revOnBtn { "" };
    juce::ComboBox revModeBox;
    juce::Slider revMixSlider, revPreSlider, revSizeSlider, revFilterSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> revMixAtt, revPreAtt, revSizeAtt, revFilterAtt;

    // --- PAGE 2: GROUPS ---
    struct SlotRowUI
    {
        juce::Label numLbl;
        juce::TextButton playBtn { ">" };
        juce::ComboBox sampleBox;
        juce::Label sizeTag;
        juce::TextButton lockBtn { "L" };
        juce::TextButton muteBtn { "M" };
        juce::TextButton soloBtn { "S" };
        juce::Slider volSlider;
        juce::Slider panSlider;
        juce::Slider tuneSlider;
    };
    std::array<SlotRowUI, EnsembleX::kNumSlotsPerGroup> slotRows;
    std::vector<EnsembleX::SampleEntry> activeSlotCatalog;

    juce::TextButton grpPrevBtn { "<" };
    juce::TextButton grpNextBtn { ">" };
    juce::Label grpNameLabel;
    juce::TextButton grpMuteBtn  { "M" };
    juce::TextButton grpSoloBtn  { "S" };
    juce::TextButton grpClearBtn { "CLEAR" };
    juce::TextButton grpCopyBtn  { "COPY" };
    juce::TextButton grpPasteBtn { "PASTE" };
    juce::ToggleButton selectViaMidiBtn { "SELECT VIA MIDI" };

    // Dual FILTER / SHELF + ENVELOPE (with Globe)
    VectorIconButton lowFilterDot  { VectorIconButton::IconType::SmallDot, "Low Filter" };
    VectorIconButton highFilterDot { VectorIconButton::IconType::SmallDot, "High Filter" };
    juce::ComboBox lowFilterTypeBox, highFilterTypeBox;
    juce::Slider lowFilterFreq, lowFilterGainRes, highFilterFreq, highFilterGainRes;

    juce::ToggleButton grpEnvOnBtn { "" };
    VectorIconButton envGlobeBtn { VectorIconButton::IconType::Globe, "Global Env" };
    juce::Slider grpAttSlider, grpRelSlider;

    // Center Big 3 + UNITY (Dot + Globe) + 4 Mic Offsets
    VectorIconButton unityOnDot   { VectorIconButton::IconType::SmallDot, "Unity ON" };
    VectorIconButton unityGlobeBtn{ VectorIconButton::IconType::Globe, "Global Unity" };
    juce::Slider grpPitchSlider, grpUnitySlider, grpVolSlider;
    std::array<juce::Slider, 4> grpMicOffSliders;

    // DRUM / PERC GROUP CREATOR (4 Individual Dice + Master CREATE GROUP!)
    VectorIconButton diceNumBtn   { VectorIconButton::IconType::Dice, "Dice Num" };
    VectorIconButton diceUseBtn   { VectorIconButton::IconType::Dice, "Dice Use" };
    VectorIconButton dicePitchBtn { VectorIconButton::IconType::Dice, "Dice Pitch" };
    VectorIconButton dicePanBtn   { VectorIconButton::IconType::Dice, "Dice Pan" };
    juce::ComboBox createNumBox, createUseBox, createPitchBox, createPanBox;
    juce::TextButton createGroupDiceBtn { "CREATE GROUP" };

    // --- PAGE 3: SOURCE (Custom Save Folder + Manual 5 Drop Zones) ---
    juce::TextButton chooseDataFolderBtn { "CHOOSE SAVE FOLDER" };
    juce::TextButton openDataFolderBtn   { "OPEN FOLDER" };
    juce::Label dataFolderPathLabel;

    juce::ComboBox sourcePackBox;
    juce::TextEditor newPackNameEditor;
    juce::TextButton newPackBtn    { "+ NEW PACK" };
    juce::TextButton deletePackBtn { "DELETE" };
    juce::TextButton modeDrumsBtn  { "DRUMS (WHITE)" };
    juce::TextButton modePercBtn   { "PERC (BLACK)" };
    bool sourceShowingPerc = false; // false = Categories 0..3, true = Categories 4..7; Box 4 always Cat 8 (FX)

    std::array<std::unique_ptr<ManualDropZoneBox>, 5> dropZones;

    // Creator Preset Manager
    juce::TextEditor presetNameEditor;
    juce::ComboBox presetTargetPackBox;
    juce::TextButton savePresetBtn      { "SAVE" };
    juce::TextButton overwritePresetBtn { "OVERWRITE" };
    juce::TextButton deletePresetBtn    { "DELETE" };

    // Realism Knobs
    juce::Slider rrPitchSlider, rrToneSlider, humanMsSlider, randVolSlider, startOffSlider, velToneSlider;

    std::unique_ptr<juce::FileChooser> fileChooser;
    int lastSeenSelectedGroup = -1;

    void setupKnob(juce::Slider& s, double minV, double maxV, double defV);
    void setupRailSlider(juce::Slider& s, double minV, double maxV, double defV);
    void switchPage(int page);
    void toggleSettingsPopover(bool show);
    void setFullEqVisible(bool show);
    void setLoadUnloadPianoVisible(bool show);
    void applyTheme(int themeIdx);
    void applyUIScale(int scaleMode);
    void refreshDataFolderLabel();
    void refreshPackDropdowns();
    void refreshGlobalPresetDropdown();
    void refreshSourceDropZones();
    void refreshSlotComboChoices();
    void refreshGroupsPageFromState();
    void syncQuickEqSlidersFromProcessor();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessorEditor)
};
