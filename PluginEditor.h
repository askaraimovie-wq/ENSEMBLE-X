#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "EnsembleThemes.h"
#include <functional>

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

// Pro Split-View Left Category List (Dynamic Unlimited Custom Categories!)
class CustomCategoryListPanel : public juce::Component,
                                public juce::ListBoxModel
{
public:
    struct Item { int catIdxInPack; juce::String name; int sampleCount; };

    CustomCategoryListPanel();
    void setTheme(const EnsembleTheme& t);
    void setItems(const std::vector<Item>& newItems, int selectedCatIdxInPack);
    int getSelectedCatIndexInPack() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

    int getNumRows() override { return static_cast<int>(items.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    void selectedRowsChanged(int lastRowSelected) override;

    std::function<void(int)> onCategorySelected;

private:
    EnsembleTheme theme = getEnsembleThemes()[0];
    juce::ListBox listBox;
    std::vector<Item> items;
    bool suppressCallback = false;
};

// Pro Split-View Right Wide Sample Workspace (Drag & Drop + Play '>' + Remove 'X')
class WideSampleWorkspace : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            public juce::ListBoxModel
{
public:
    struct SampleRow { juce::String uid; juce::String name; bool embedded; };

    WideSampleWorkspace();
    void setTheme(const EnsembleTheme& t);
    void setData(bool hasActiveCategory, const juce::String& catTitle, const std::vector<SampleRow>& rows);

    void paint(juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void fileDragEnter(const juce::StringArray&, int, int) override { dragHover = true; repaint(); }
    void fileDragExit(const juce::StringArray&) override { dragHover = false; repaint(); }
    void filesDropped(const juce::StringArray& files, int, int) override;

    int getNumRows() override { return static_cast<int>(sampleRows.size()); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent& e) override;

    std::function<void(const juce::StringArray&)> onFilesDropped;
    std::function<void(const juce::String&)> onAuditionUid;
    std::function<void(int)> onRemoveRow;
    std::function<void()> onAddWavsClicked;
    std::function<void()> onAddFolderClicked;
    std::function<void()> onClearAllClicked;

private:
    EnsembleTheme theme = getEnsembleThemes()[0];
    bool hasCategory = false;
    bool dragHover = false;
    juce::String headerTitle;
    std::vector<SampleRow> sampleRows;

    juce::ListBox listBox;
    juce::TextButton addWavsBtn   { "+ ADD WAVs" };
    juce::TextButton addFolderBtn { "+ ADD FOLDER" };
    juce::TextButton clearAllBtn  { "CLEAR ALL" };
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

    // --- Settings Popover ---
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
    std::vector<int> listedPresetIndices;

    VectorIconButton leftEqExpandBtn  { VectorIconButton::IconType::EqWave, "Full EQ" };
    VectorIconButton rightPianoRamBtn { VectorIconButton::IconType::MiniPiano, "RAM Load/Unload" };
    LoadUnloadPianoCard loadUnloadPianoCard;
    FullEqualizerPanel fullEqualizerPanel;

    juce::ToggleButton eqQuickOnBtn { "" };
    juce::Slider quickLowSlider, quickMidSlider, quickHighSlider;
    VectorIconButton driveOnDot { VectorIconButton::IconType::SmallDot, "Drive ON" };
    VectorIconButton widthOnDot { VectorIconButton::IconType::SmallDot, "Width ON" };
    juce::Slider driveSlider, widthSlider, velVolSlider;
    juce::TextButton monoBassBtn { "MONO BASS (150Hz)" }; // NEW v1.0.4!
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt, widthAtt, velVolAtt;

    std::array<juce::Slider, 4> micFaders;
    std::array<juce::TextButton, 4> micMuteBtns;
    std::array<juce::TextButton, 4> micSoloBtns;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> micAtts;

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

    // NEW v1.0.4: Per-Group PERFORM Bar (OFF | CRESC | SWELL | FLAM | ROLL | REPEAT + SYNC + RATE + DEPTH)
    std::array<juce::TextButton, 6> perfModeBtns;
    juce::ToggleButton perfSyncBtn { "SYNC" };
    juce::ComboBox perfRateBox;
    juce::Slider perfDepthSlider;

    VectorIconButton lowFilterDot  { VectorIconButton::IconType::SmallDot, "Low Filter" };
    VectorIconButton highFilterDot { VectorIconButton::IconType::SmallDot, "High Filter" };
    juce::ComboBox lowFilterTypeBox, highFilterTypeBox;
    juce::Slider lowFilterFreq, lowFilterGainRes, highFilterFreq, highFilterGainRes;

    juce::ToggleButton grpEnvOnBtn { "" };
    VectorIconButton envGlobeBtn { VectorIconButton::IconType::Globe, "Global Env" };
    juce::Slider grpAttSlider, grpRelSlider;

    VectorIconButton unityOnDot    { VectorIconButton::IconType::SmallDot, "Unity ON" };
    VectorIconButton unityGlobeBtn { VectorIconButton::IconType::Globe, "Global Unity" };
    juce::Slider grpPitchSlider, grpUnitySlider, grpVolSlider;
    std::array<juce::Slider, 4> grpMicOffSliders;

    VectorIconButton diceNumBtn   { VectorIconButton::IconType::Dice, "Dice Num" };
    VectorIconButton diceUseBtn   { VectorIconButton::IconType::Dice, "Dice Use" };
    VectorIconButton dicePitchBtn { VectorIconButton::IconType::Dice, "Dice Pitch" };
    VectorIconButton dicePanBtn   { VectorIconButton::IconType::Dice, "Dice Pan" };
    juce::ComboBox createNumBox, createUseBox, createPitchBox, createPanBox;
    juce::TextButton createGroupDiceBtn { "CREATE GROUP" };

    // --- PAGE 3: PRO SPLIT-VIEW SOURCE (.ENX MONOLITH BUILDER) ---
    juce::TextButton loadEnxBtn   { "LOAD .ENX" };
    juce::TextButton saveEnxBtn   { "SAVE / UPDATE .ENX" };
    juce::TextButton saveAsEnxBtn { "SAVE AS..." };
    juce::Label enxStatusBadge;
    juce::Label enxFileNameLabel;

    juce::ComboBox sourcePackBox;
    juce::TextEditor newPackNameEditor;
    juce::TextButton newPackBtn       { "+ NEW PACK" };
    juce::TextButton deletePackBtn    { "DEL" };
    juce::TextButton openBankDirBtn   { "OPEN FOLDER" };

    juce::TextButton secDrumsBtn { "DRUMS" };
    juce::TextButton secPercBtn  { "PERC" };
    juce::TextButton secFxBtn    { "FX" };
    int activeSourceSection = EnsembleX::kSecDrums;
    int selectedCategoryIdxInPack = -1;

    CustomCategoryListPanel categoryListPanel;
    juce::TextEditor catNameEditor;
    juce::TextButton addCatBtn    { "+ ADD" };
    juce::TextButton renameCatBtn { "REN" };
    juce::TextButton delCatBtn    { "DEL" };

    WideSampleWorkspace sampleWorkspace;

    // Embedded Preset Manager (.enx)
    juce::TextEditor presetNameEditor;
    juce::ComboBox presetTargetPackBox;
    juce::TextButton savePresetBtn      { "SAVE PRESET" };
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

    void triggerSaveEnxFlow(bool forceSaveAs);
    void triggerLoadEnxFlow();
    void refreshEnxStatusBanner();
    void refreshPackDropdowns();
    void refreshGlobalPresetDropdown();
    void refreshSourceWorkspace();
    void refreshSlotComboChoices();
    void refreshGroupsPageFromState();
    void syncQuickEqSlidersFromProcessor();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessorEditor)
};
