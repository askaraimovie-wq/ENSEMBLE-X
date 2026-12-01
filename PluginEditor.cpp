#include "PluginEditor.h"

using namespace EnsembleX;

// =========================================================================
// Custom Paper Sketch & Multi-Theme LookAndFeel
// =========================================================================

void EnsembleLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider&)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.43f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius + 2.5f, radius + 2.5f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(theme.sliderTrack);
    g.strokePath(bgArc, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    juce::Path valArc;
    valArc.addCentredArc(cx, cy, radius + 2.5f, radius + 2.5f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(theme.accent);
    g.strokePath(valArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body
    g.setColour(theme.knobFill);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    // Ink outline (double-ring sketch feel)
    g.setColour(theme.border);
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, theme.isPaperSketch ? 1.6f : 1.2f);
    if (theme.isPaperSketch)
    {
        g.setColour(theme.border.withAlpha(0.35f));
        g.drawEllipse(cx - radius + 2.5f, cy - radius + 2.5f, (radius - 2.5f) * 2.0f, (radius - 2.5f) * 2.0f, 0.9f);
    }

    // Pointer line
    juce::Path pointer;
    pointer.startNewSubPath(cx, cy - radius * 0.25f);
    pointer.lineTo(cx, cy - radius * 0.85f);
    g.setColour(theme.ink);
    g.strokePath(pointer, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                 juce::AffineTransform::rotation(angle, cx, cy));
}

void EnsembleLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float, float,
                                           juce::Slider::SliderStyle style, juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height));

    if (style == juce::Slider::LinearVertical)
    {
        const float cx = bounds.getCentreX();
        g.setColour(theme.sliderTrack);
        g.fillRoundedRectangle(cx - 3.0f, bounds.getY() + 4.0f, 6.0f, bounds.getHeight() - 8.0f, 2.5f);
        g.setColour(theme.border.withAlpha(0.6f));
        g.drawRoundedRectangle(cx - 3.0f, bounds.getY() + 4.0f, 6.0f, bounds.getHeight() - 8.0f, 2.5f, 1.0f);

        // Filled lower part
        g.setColour(theme.accent.withAlpha(0.75f));
        g.fillRoundedRectangle(cx - 2.5f, sliderPos, 5.0f, std::max(0.0f, bounds.getBottom() - 4.0f - sliderPos), 2.0f);

        // Fader cap
        juce::Rectangle<float> cap(cx - 11.0f, sliderPos - 6.0f, 22.0f, 12.0f);
        g.setColour(theme.knobFill);
        g.fillRoundedRectangle(cap, 2.0f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(cap, 2.0f, 1.4f);
        g.drawLine(cap.getX() + 3.0f, cap.getCentreY(), cap.getRight() - 3.0f, cap.getCentreY(), 1.5f);
    }
    else
    {
        // Horizontal bar slider (Volume / Pan / Tune / Mix)
        auto bar = bounds.reduced(1.0f, 2.0f);
        g.setColour(theme.sliderTrack);
        g.fillRoundedRectangle(bar, 2.0f);

        const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
        g.setColour(theme.accent.withAlpha(0.85f));
        if (isBipolar)
        {
            const float midX = bar.getCentreX();
            const float leftX = std::min(midX, sliderPos);
            const float w = std::abs(sliderPos - midX);
            g.fillRoundedRectangle(leftX, bar.getY() + 1.0f, w, bar.getHeight() - 2.0f, 1.5f);
            g.setColour(theme.border.withAlpha(0.65f));
            g.drawVerticalLine(static_cast<int>(midX), bar.getY(), bar.getBottom());
        }
        else
        {
            const float w = std::max(0.0f, sliderPos - bar.getX());
            g.fillRoundedRectangle(bar.getX() + 1.0f, bar.getY() + 1.0f, std::min(bar.getWidth() - 2.0f, w), bar.getHeight() - 2.0f, 1.5f);
        }

        g.setColour(theme.border.withAlpha(0.8f));
        g.drawRoundedRectangle(bar, 2.0f, 1.1f);
    }
}

void EnsembleLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto b = button.getLocalBounds().toFloat().reduced(0.8f);
    const bool toggled = button.getToggleState();

    juce::Colour fill = toggled ? theme.accent : theme.panelAlt;
    if (isDown) fill = fill.darker(0.15f);
    else if (isHighlighted) fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, 3.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 3.0f, toggled ? 1.5f : 1.0f);
}

void EnsembleLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox&)
{
    auto b = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
    g.setColour(theme.knobFill);
    g.fillRoundedRectangle(b, 3.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 3.0f, 1.1f);

    // Small dropdown arrow
    juce::Path p;
    const float ax = static_cast<float>(width) - 12.0f;
    const float ay = static_cast<float>(height) * 0.5f - 2.0f;
    p.addTriangle(ax, ay, ax + 7.0f, ay, ax + 3.5f, ay + 5.0f);
    g.setColour(theme.ink);
    g.fillPath(p);
}

// =========================================================================
// PairKeyboardStrip (Interactive Color-Coded Keyboard)
// =========================================================================

PairKeyboardStrip::PairKeyboardStrip(EnsembleXAudioProcessor& p) : proc(p)
{
    rebuildKeyLayout();
}

void PairKeyboardStrip::rebuildKeyLayout()
{
    keys.clear();
    const auto b = getLocalBounds().toFloat();
    if (b.isEmpty()) return;

    // Draw MIDI 36 (C1) to MIDI 63 (D#3) -> 16 white keys
    const int startNote = 36;
    const int endNote = 63;

    auto isBlackNote = [](int note) -> bool {
        const int n = note % 12;
        return (n == 1 || n == 3 || n == 6 || n == 8 || n == 10);
    };

    const auto& pairs = getGroupKeyPairs();
    auto findPairInfo = [&](int note, int& outGrp, bool& outRight, juce::Colour& outCol) {
        outGrp = -1; outRight = false; outCol = juce::Colours::white;
        for (int g = 0; g < kNumGroups; ++g)
        {
            if (pairs[static_cast<size_t>(g)].leftNote == note)
            {
                outGrp = g; outRight = false; outCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB);
                return;
            }
            if (pairs[static_cast<size_t>(g)].rightNote == note)
            {
                outGrp = g; outRight = true; outCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB);
                return;
            }
        }
    };

    int totalWhite = 0;
    for (int n = startNote; n <= endNote; ++n)
        if (!isBlackNote(n)) ++totalWhite;

    const float whiteW = b.getWidth() / static_cast<float>(std::max(1, totalWhite));
    int whiteIdx = 0;

    // First pass: White keys
    for (int n = startNote; n <= endNote; ++n)
    {
        if (isBlackNote(n)) continue;
        int g = -1; bool isR = false; juce::Colour c;
        findPairInfo(n, g, isR, c);
        keys.push_back({ n, g, isR, false,
                         juce::Rectangle<float>(b.getX() + whiteIdx * whiteW, b.getY(), whiteW, b.getHeight()), c });
        ++whiteIdx;
    }

    // Second pass: Black keys
    whiteIdx = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (!isBlackNote(n)) { ++whiteIdx; continue; }
        int g = -1; bool isR = false; juce::Colour c;
        findPairInfo(n, g, isR, c);
        const float bw = whiteW * 0.62f;
        const float bx = b.getX() + (static_cast<float>(whiteIdx) - 0.31f) * whiteW;
        keys.push_back({ n, g, isR, true,
                         juce::Rectangle<float>(bx, b.getY(), bw, b.getHeight() * 0.60f), c });
    }
}

void PairKeyboardStrip::paint(juce::Graphics& g)
{
    const int selGrp = proc.selectedGroup.load();

    // Draw whites first, then blacks
    for (const auto& k : keys)
    {
        if (k.isBlack) continue;
        juce::Colour fill = (k.groupIdx >= 0) ? k.col.withAlpha(k.groupIdx == selGrp ? 0.85f : 0.42f) : theme.knobFill;
        g.setColour(fill);
        g.fillRect(k.rect);
        g.setColour(theme.border);
        g.drawRect(k.rect, (k.groupIdx == selGrp ? 2.0f : 1.0f));

        if (k.groupIdx >= 0)
        {
            g.setColour(theme.ink);
            g.setFont(makeUIFont(9.0f, k.groupIdx == selGrp));
            g.drawText(k.isRight ? "R" : "L", k.rect.withTrimmedTop(k.rect.getHeight() - 14.0f), juce::Justification::centred);
        }
    }

    for (const auto& k : keys)
    {
        if (!k.isBlack) continue;
        juce::Colour fill = (k.groupIdx >= 0) ? k.col.darker(k.groupIdx == selGrp ? 0.0f : 0.35f) : juce::Colour(0xFF222222);
        g.setColour(fill);
        g.fillRoundedRectangle(k.rect, 2.0f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(k.rect, 2.0f, (k.groupIdx == selGrp ? 1.8f : 1.0f));
    }
}

void PairKeyboardStrip::mouseDown(const juce::MouseEvent& e)
{
    const auto pt = e.position;
    // Check black keys first (on top)
    for (int pass = 0; pass < 2; ++pass)
    {
        const bool checkBlack = (pass == 0);
        for (const auto& k : keys)
        {
            if (k.isBlack != checkBlack) continue;
            if (k.rect.contains(pt) && k.groupIdx >= 0)
            {
                proc.selectedGroup.store(k.groupIdx);
                proc.triggerGroupFromUI(k.groupIdx, k.isRight, 0.90f);
                if (onGroupClicked) onGroupClicked(k.groupIdx);
                repaint();
                return;
            }
        }
    }
}

// =========================================================================
// Main Plugin Editor (812x600 with 25% / 50% / 100% Scaling)
// =========================================================================

EnsembleXAudioProcessorEditor::EnsembleXAudioProcessorEditor(EnsembleXAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p), keyboardStrip(p)
{
    setLookAndFeel(&lnf);
    addAndMakeVisible(rootCanvas);
    rootCanvas.setBounds(0, 0, kBaseW, kBaseH);

    // --- Header: Pack Selector ---
    const char* packLabels[5] = { "ALL", "TAIKO", "WORLD", "DRAMA", "FOLK" };
    for (int i = 0; i < 5; ++i)
    {
        packButtons[static_cast<size_t>(i)].setButtonText(packLabels[i]);
        packButtons[static_cast<size_t>(i)].setClickingTogglesState(false);
        packButtons[static_cast<size_t>(i)].onClick = [this, i] {
            proc.activePack.store(i);
            for (int k = 0; k < 5; ++k)
                packButtons[static_cast<size_t>(k)].setToggleState(k == i, juce::dontSendNotification);
            refreshSlotComboChoices();
        };
        rootCanvas.addAndMakeVisible(packButtons[static_cast<size_t>(i)]);
    }

    // --- Header: Page Tabs ---
    tabGlobalBtn.onClick = [this] { switchPage(0); };
    tabGroupsBtn.onClick = [this] { switchPage(1); };
    tabSourceBtn.onClick = [this] { switchPage(2); };
    rootCanvas.addAndMakeVisible(tabGlobalBtn);
    rootCanvas.addAndMakeVisible(tabGroupsBtn);
#if ENSEMBLE_CREATOR_MODE
    rootCanvas.addAndMakeVisible(tabSourceBtn);
#endif

    // --- Header: 10 Themes Dropdown ---
    const auto& themes = getEnsembleThemes();
    for (int i = 0; i < static_cast<int>(themes.size()); ++i)
        themeBox.addItem(juce::String(i + 1) + ". " + themes[static_cast<size_t>(i)].name, i + 1);
    themeBox.onChange = [this] {
        applyTheme(themeBox.getSelectedId() - 1);
    };
    rootCanvas.addAndMakeVisible(themeBox);

    // --- Header: UI Scale 25% / 50% / 100% ---
    scale25Btn.onClick  = [this] { applyUIScale(0); };
    scale50Btn.onClick  = [this] { applyUIScale(1); };
    scale100Btn.onClick = [this] { applyUIScale(2); };
    rootCanvas.addAndMakeVisible(scale25Btn);
    rootCanvas.addAndMakeVisible(scale50Btn);
    rootCanvas.addAndMakeVisible(scale100Btn);

    telemetryLabel.setFont(makeUIFont(10.5f, true));
    telemetryLabel.setJustificationType(juce::Justification::centredRight);
    rootCanvas.addAndMakeVisible(telemetryLabel);

    // --- Pages & Keyboard ---
    pageGlobal.setInterceptsMouseClicks(false, true);
    pageGroups.setInterceptsMouseClicks(false, true);
    pageSource.setInterceptsMouseClicks(false, true);
    rootCanvas.addAndMakeVisible(pageGlobal);
    rootCanvas.addAndMakeVisible(pageGroups);
    rootCanvas.addAndMakeVisible(pageSource);
    rootCanvas.addAndMakeVisible(keyboardStrip);

    keyboardStrip.onGroupClicked = [this](int) {
        refreshGroupsPageFromState();
    };

    // =====================================================================
    // PAGE 1: GLOBAL
    // =====================================================================
    presetNameLabel.setFont(makeUIFont(18.0f, true));
    presetNameLabel.setJustificationType(juce::Justification::centred);
    presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);

    presetPrevBtn.onClick = [this] {
        currentFactoryIdx = (currentFactoryIdx - 1 + proc.getNumFactoryPresets()) % proc.getNumFactoryPresets();
        proc.loadFactoryPreset(currentFactoryIdx);
        presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);
        refreshGroupsPageFromState();
    };
    presetNextBtn.onClick = [this] {
        currentFactoryIdx = (currentFactoryIdx + 1) % proc.getNumFactoryPresets();
        proc.loadFactoryPreset(currentFactoryIdx);
        presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);
        refreshGroupsPageFromState();
    };
    masterDiceBtn.onClick = [this] {
        proc.randomizeAllGroups();
        presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);
        refreshGroupsPageFromState();
    };
    presetSaveBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Save ENSEMBLE X Preset", juce::File(), "*.enx");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f != juce::File())
                                     {
                                         if (!f.hasFileExtension(".enx")) f = f.withFileExtension(".enx");
                                         proc.currentPresetName = f.getFileNameWithoutExtension().toUpperCase();
                                         proc.savePresetToFile(f);
                                         presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);
                                     }
                                 });
    };
    presetLoadBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Load ENSEMBLE X Preset", juce::File(), "*.enx");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.existsAsFile() && proc.loadPresetFromFile(f))
                                     {
                                         presetNameLabel.setText(proc.currentPresetName, juce::dontSendNotification);
                                         refreshGroupsPageFromState();
                                     }
                                 });
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &presetPrevBtn, &presetNextBtn, &presetNameLabel, &masterDiceBtn, &presetSaveBtn, &presetLoadBtn })
        pageGlobal.addAndMakeVisible(c);

    // EQ DNA
    eqOnBtn.setToggleState(proc.eqDnaOn.load(), juce::dontSendNotification);
    eqOnBtn.onClick = [this] { proc.eqDnaOn.store(eqOnBtn.getToggleState()); };
    eqModeBox.addItemList({ "CINEMATIC", "TAIKO PUNCH", "WORLD CRISP", "DARK DRAMA", "FOLK RAW", "BRIGHT AIR" }, 1);
    eqModeBox.setSelectedId(proc.eqDnaMode.load() + 1, juce::dontSendNotification);
    eqModeBox.onChange = [this] { proc.eqDnaMode.store(eqModeBox.getSelectedId() - 1); };

    setupBarSlider(eqMixSlider, 0.0, 1.0, 0.70);
    setupKnob(driveSlider, 0.0, 1.0, 0.18);
    setupKnob(widthSlider, 0.0, 2.0, 1.15);
    setupKnob(velVolSlider, 0.0, 1.0, 0.75);

    eqMixAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "eqMix",  eqMixSlider);
    driveAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "drive",  driveSlider);
    widthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "width",  widthSlider);
    velVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "velVol", velVolSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &eqOnBtn, &eqModeBox, &eqMixSlider, &driveSlider, &widthSlider, &velVolSlider })
        pageGlobal.addAndMakeVisible(c);

    // 4 Virtual Mic Mixer
    const char* micParamIds[4] = { "micClose", "micMid", "micFar", "micRoom" };
    for (int m = 0; m < 4; ++m)
    {
        auto& f = micFaders[static_cast<size_t>(m)];
        f.setSliderStyle(juce::Slider::LinearVertical);
        f.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        pageGlobal.addAndMakeVisible(f);
        micAtts[static_cast<size_t>(m)] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, micParamIds[m], f);

        auto& mb = micMuteBtns[static_cast<size_t>(m)];
        mb.setButtonText("M");
        mb.setClickingTogglesState(true);
        mb.onClick = [this, m] { proc.micMute[static_cast<size_t>(m)].store(micMuteBtns[static_cast<size_t>(m)].getToggleState()); };
        pageGlobal.addAndMakeVisible(mb);

        auto& sb = micSoloBtns[static_cast<size_t>(m)];
        sb.setButtonText("S");
        sb.setClickingTogglesState(true);
        sb.onClick = [this, m] { proc.micSolo[static_cast<size_t>(m)].store(micSoloBtns[static_cast<size_t>(m)].getToggleState()); };
        pageGlobal.addAndMakeVisible(sb);
    }

    // Reverb
    revOnBtn.setToggleState(proc.reverbOn.load(), juce::dontSendNotification);
    revOnBtn.onClick = [this] { proc.reverbOn.store(revOnBtn.getToggleState()); };
    revModeBox.addItemList({ "HIGH FLYER", "TAIKO HALL", "WOOD ROOM", "CANYON STAGE", "DARK CHAMBER", "TIGHT STUDIO" }, 1);
    revModeBox.setSelectedId(proc.reverbMode.load() + 1, juce::dontSendNotification);
    revModeBox.onChange = [this] { proc.reverbMode.store(revModeBox.getSelectedId() - 1); };

    setupBarSlider(revMixSlider, 0.0, 1.0, 0.28);
    setupKnob(revPreSlider, 0.0, 120.0, 22.0, " ms");
    setupKnob(revSizeSlider, 0.0, 1.0, 0.58);
    setupKnob(revFilterSlider, 0.0, 1.0, 0.42);

    revMixAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revMix", revMixSlider);
    revPreAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revPreDelay", revPreSlider);
    revSizeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revSize", revSizeSlider);
    revFilterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revFilter", revFilterSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &revOnBtn, &revModeBox, &revMixSlider, &revPreSlider, &revSizeSlider, &revFilterSlider })
        pageGlobal.addAndMakeVisible(c);

    // =====================================================================
    // PAGE 2: GROUPS (10 Drum Slots + Controls + Group Creator Dice)
    // =====================================================================
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& r = slotRows[static_cast<size_t>(s)];

        r.sampleBox.onChange = [this, s] {
            const int selId = slotRows[static_cast<size_t>(s)].sampleBox.getSelectedId();
            const int g = proc.selectedGroup.load();
            if (selId <= 1)
                proc.assignSlotSample(g, s, {});
            else
            {
                const int catIdx = selId - 2;
                juce::String sid;
                {
                    const juce::ScopedLock sl(proc.stateLock);
                    if (catIdx >= 0 && catIdx < static_cast<int>(proc.libraryCatalog.size()))
                        sid = proc.libraryCatalog[static_cast<size_t>(catIdx)].id;
                }
                if (sid.isNotEmpty())
                    proc.assignSlotSample(g, s, sid);
            }
            refreshGroupsPageFromState();
        };

        r.sizeTag.setFont(makeUIFont(9.5f, true));
        r.sizeTag.setJustificationType(juce::Justification::centred);

        r.playBtn.onClick = [this, s] { proc.auditionSlotFromUI(proc.selectedGroup.load(), s); };
        r.muteBtn.setClickingTogglesState(true);
        r.muteBtn.onClick = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].mute =
                slotRows[static_cast<size_t>(s)].muteBtn.getToggleState();
        };
        r.soloBtn.setClickingTogglesState(true);
        r.soloBtn.onClick = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].solo =
                slotRows[static_cast<size_t>(s)].soloBtn.getToggleState();
        };

        setupBarSlider(r.volSlider, 0.0, 1.0, 0.85);
        r.volSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].volume =
                static_cast<float>(slotRows[static_cast<size_t>(s)].volSlider.getValue());
        };

        setupBarSlider(r.panSlider, -1.0, 1.0, 0.0);
        r.panSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].pan =
                static_cast<float>(slotRows[static_cast<size_t>(s)].panSlider.getValue());
        };

        setupBarSlider(r.tuneSlider, -12.0, 12.0, 0.0);
        r.tuneSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].tuneSemi =
                static_cast<float>(slotRows[static_cast<size_t>(s)].tuneSlider.getValue());
        };

        for (auto* c : std::initializer_list<juce::Component*>{ &r.sampleBox, &r.sizeTag, &r.playBtn, &r.muteBtn, &r.soloBtn, &r.volSlider, &r.panSlider, &r.tuneSlider })
            pageGroups.addAndMakeVisible(c);
    }

    // Middle group selector strip
    grpNameLabel.setFont(makeUIFont(12.5f, true));
    grpNameLabel.setJustificationType(juce::Justification::centred);
    grpPrevBtn.onClick = [this] {
        proc.selectedGroup.store((proc.selectedGroup.load() - 1 + kNumGroups) % kNumGroups);
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    };
    grpNextBtn.onClick = [this] {
        proc.selectedGroup.store((proc.selectedGroup.load() + 1) % kNumGroups);
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    };
    grpMuteBtn.setClickingTogglesState(true);
    grpMuteBtn.onClick = [this] {
        const juce::ScopedLock sl(proc.stateLock);
        proc.groups[static_cast<size_t>(proc.selectedGroup.load())].mute = grpMuteBtn.getToggleState();
    };
    grpSoloBtn.setClickingTogglesState(true);
    grpSoloBtn.onClick = [this] {
        const juce::ScopedLock sl(proc.stateLock);
        proc.groups[static_cast<size_t>(proc.selectedGroup.load())].solo = grpSoloBtn.getToggleState();
    };
    grpClearBtn.onClick = [this] { proc.clearGroup(proc.selectedGroup.load()); refreshGroupsPageFromState(); };
    grpCopyBtn.onClick  = [this] { proc.copyGroup(proc.selectedGroup.load()); };
    grpPasteBtn.onClick = [this] { proc.pasteGroup(proc.selectedGroup.load()); refreshGroupsPageFromState(); };
    selectViaMidiBtn.setToggleState(proc.selectGroupViaMidi.load(), juce::dontSendNotification);
    selectViaMidiBtn.onClick = [this] { proc.selectGroupViaMidi.store(selectViaMidiBtn.getToggleState()); };

    for (auto* c : std::initializer_list<juce::Component*>{ &grpPrevBtn, &grpNextBtn, &grpNameLabel, &grpMuteBtn, &grpSoloBtn, &grpClearBtn, &grpCopyBtn, &grpPasteBtn, &selectViaMidiBtn })
        pageGroups.addAndMakeVisible(c);

    // Filter / Env
    grpFilterBtn.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].filterOn = grpFilterBtn.getToggleState(); };
    grpEnvBtn.onClick    = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].envOn = grpEnvBtn.getToggleState(); };

    setupKnob(grpCutSlider, 200.0, 18000.0, 14000.0); grpCutSlider.setSkewFactorFromMidPoint(2500.0);
    setupKnob(grpResSlider, 0.5, 4.5, 0.75);
    setupKnob(grpShelfSlider, -9.0, 9.0, 0.0);
    setupKnob(grpAttSlider, 0.2, 80.0, 0.5);
    setupKnob(grpRelSlider, 40.0, 2000.0, 650.0);

    grpCutSlider.onValueChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].cutoffHz    = static_cast<float>(grpCutSlider.getValue()); };
    grpResSlider.onValueChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].resonance   = static_cast<float>(grpResSlider.getValue()); };
    grpShelfSlider.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].shelfGainDb = static_cast<float>(grpShelfSlider.getValue()); };
    grpAttSlider.onValueChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].attackMs    = static_cast<float>(grpAttSlider.getValue()); };
    grpRelSlider.onValueChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].releaseMs   = static_cast<float>(grpRelSlider.getValue()); };

    // Big 3 + 4 Mic Offsets
    setupKnob(grpPitchSlider, -12.0, 12.0, 0.0);
    setupKnob(grpUnitySlider, 0.0, 1.0, 0.78);
    setupKnob(grpVolSlider, 0.0, 1.5, 0.85);
    grpPitchSlider.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].groupPitch  = static_cast<float>(grpPitchSlider.getValue()); };
    grpUnitySlider.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].unity       = static_cast<float>(grpUnitySlider.getValue()); };
    grpVolSlider.onValueChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].groupVolume = static_cast<float>(grpVolSlider.getValue()); };

    for (int m = 0; m < 4; ++m)
    {
        setupKnob(grpMicOffSliders[static_cast<size_t>(m)], 0.0, 1.5, 0.9);
        grpMicOffSliders[static_cast<size_t>(m)].onValueChange = [this, m] {
            const juce::ScopedLock sl(proc.stateLock);
            auto& g = proc.groups[static_cast<size_t>(proc.selectedGroup.load())];
            const float val = static_cast<float>(grpMicOffSliders[static_cast<size_t>(m)].getValue());
            if (m == 0) g.micClose = val; else if (m == 1) g.micMid = val; else if (m == 2) g.micFar = val; else g.micRoom = val;
        };
        pageGroups.addAndMakeVisible(grpMicOffSliders[static_cast<size_t>(m)]);
    }

    for (auto* c : std::initializer_list<juce::Component*>{ &grpFilterBtn, &grpEnvBtn, &grpCutSlider, &grpResSlider, &grpShelfSlider, &grpAttSlider, &grpRelSlider, &grpPitchSlider, &grpUnitySlider, &grpVolSlider })
        pageGroups.addAndMakeVisible(c);

    // Group Creator Settings + Dice
    for (int i = 1; i <= 10; ++i) createNumBox.addItem("INSTRUMENTS: " + juce::String(i), i);
    createSizeBox.addItemList({ "SIZE: AUTO ROLE", "SIZE: BIG ONLY", "SIZE: MEDIUM ONLY", "SIZE: SMALL ONLY", "SIZE: HIGH ONLY", "SIZE: ALL MIXED" }, 1);
    for (int i = 0; i <= 12; ++i) createPitchBox.addItem("RAND PITCH: +/-" + juce::String(i), i + 1);
    createPanBox.addItemList({ "PAN: EVEN SPREAD", "PAN: CENTER FOCUS", "PAN: WIDE STEREO", "PAN: RANDOM" }, 1);

    createNumBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createNumInstruments = createNumBox.getSelectedId(); };
    createSizeBox.onChange  = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createSizeFilter     = createSizeBox.getSelectedId() - 1; };
    createPitchBox.onChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createRandomPitch    = createPitchBox.getSelectedId() - 1; };
    createPanBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createPanMode        = createPanBox.getSelectedId() - 1; };

    createGroupDiceBtn.onClick = [this] {
        proc.randomizeGroup(proc.selectedGroup.load());
        refreshGroupsPageFromState();
        proc.triggerGroupFromUI(proc.selectedGroup.load(), false, 0.88f);
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &createNumBox, &createSizeBox, &createPitchBox, &createPanBox, &createGroupDiceBtn })
        pageGroups.addAndMakeVisible(c);

    // =====================================================================
    // PAGE 3: SOURCE (Creator Folder Loader & Single-Hit Realism)
    // =====================================================================
    pickRootBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Select Master Library Folder (contains TAIKO/WORLD/DRAMA/FOLK or Big/Med/Small/High)");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.isDirectory())
                                     {
                                         proc.setRootLibraryFolder(f);
                                         refreshSlotComboChoices();
                                         refreshSourcePageLabels();
                                     }
                                 });
    };
    pageSource.addAndMakeVisible(pickRootBtn);
    pageSource.addAndMakeVisible(rootPathLabel);

    const char* sizeBtnNames[4] = { "PICK BIG FOLDER", "PICK MEDIUM FOLDER", "PICK SMALL FOLDER", "PICK HIGH / HAT FOLDER" };
    for (int c = 0; c < 4; ++c)
    {
        pickSizeBtns[static_cast<size_t>(c)].setButtonText(sizeBtnNames[c]);
        pickSizeBtns[static_cast<size_t>(c)].onClick = [this, c] {
            fileChooser = std::make_unique<juce::FileChooser>("Select Folder for " + sizeToShortString(static_cast<SizeCategory>(c)));
            fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                     [this, c](const juce::FileChooser& fc) {
                                         auto f = fc.getResult();
                                         if (f.isDirectory())
                                         {
                                             proc.setDirectSizeFolder(static_cast<SizeCategory>(c), f);
                                             refreshSlotComboChoices();
                                             refreshSourcePageLabels();
                                         }
                                     });
        };
        pageSource.addAndMakeVisible(pickSizeBtns[static_cast<size_t>(c)]);
        pageSource.addAndMakeVisible(sizePathLabels[static_cast<size_t>(c)]);
    }

    rescanBtn.onClick = [this] {
        proc.rescanAllFolders();
        refreshSlotComboChoices();
        refreshSourcePageLabels();
    };
    builtInFallbackBtn.setToggleState(proc.realism.useBuiltInFallback, juce::dontSendNotification);
    builtInFallbackBtn.onClick = [this] {
        proc.realism.useBuiltInFallback = builtInFallbackBtn.getToggleState();
        proc.rescanAllFolders();
        refreshSlotComboChoices();
        refreshSourcePageLabels();
    };
    catalogStatusLabel.setFont(makeUIFont(12.0f, true));

    for (auto* c : std::initializer_list<juce::Component*>{ &rescanBtn, &builtInFallbackBtn, &catalogStatusLabel })
        pageSource.addAndMakeVisible(c);

    // Realism Calibration Knobs
    setupKnob(rrPitchSlider, 0.0, 25.0, proc.realism.fakeRRPitchCents);
    setupKnob(rrToneSlider,  0.0, 1.0,  proc.realism.fakeRRToneAmount);
    setupKnob(humanMsSlider, 0.0, 20.0, proc.realism.humanizeMs);
    setupKnob(randVolSlider, 0.0, 4.0,  proc.realism.randomVolDb);
    setupKnob(startOffSlider,0.0, 5.0,  proc.realism.startOffsetMs);
    setupKnob(velToneSlider, 0.0, 1.0,  proc.realism.velToTone);

    rrPitchSlider.onValueChange  = [this] { proc.realism.fakeRRPitchCents = static_cast<float>(rrPitchSlider.getValue()); };
    rrToneSlider.onValueChange   = [this] { proc.realism.fakeRRToneAmount = static_cast<float>(rrToneSlider.getValue()); };
    humanMsSlider.onValueChange  = [this] { proc.realism.humanizeMs       = static_cast<float>(humanMsSlider.getValue()); };
    randVolSlider.onValueChange  = [this] { proc.realism.randomVolDb      = static_cast<float>(randVolSlider.getValue()); };
    startOffSlider.onValueChange = [this] { proc.realism.startOffsetMs    = static_cast<float>(startOffSlider.getValue()); };
    velToneSlider.onValueChange  = [this] { proc.realism.velToTone        = static_cast<float>(velToneSlider.getValue()); };

    for (auto* c : std::initializer_list<juce::Component*>{ &rrPitchSlider, &rrToneSlider, &humanMsSlider, &randVolSlider, &startOffSlider, &velToneSlider })
        pageSource.addAndMakeVisible(c);

    // Initialize UI state
    packButtons[static_cast<size_t>(juce::jlimit(0, 4, proc.activePack.load()))].setToggleState(true, juce::dontSendNotification);
    themeBox.setSelectedId(proc.activeThemeIndex.load() + 1, juce::dontSendNotification);

    refreshSlotComboChoices();
    refreshGroupsPageFromState();
    refreshSourcePageLabels();
    switchPage(0);
    applyTheme(proc.activeThemeIndex.load());
    applyUIScale(proc.uiScaleMode.load());

    startTimerHz(10);
}

EnsembleXAudioProcessorEditor::~EnsembleXAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void EnsembleXAudioProcessorEditor::setupKnob(juce::Slider& s, double minV, double maxV, double defV, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
    s.setTextValueSuffix(suffix);
}

void EnsembleXAudioProcessorEditor::setupBarSlider(juce::Slider& s, double minV, double maxV, double defV)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::switchPage(int page)
{
    currentPage = page;
    pageGlobal.setVisible(page == 0);
    pageGroups.setVisible(page == 1);
    pageSource.setVisible(page == 2);
    keyboardStrip.setVisible(page != 2);

    tabGlobalBtn.setToggleState(page == 0, juce::dontSendNotification);
    tabGroupsBtn.setToggleState(page == 1, juce::dontSendNotification);
    tabSourceBtn.setToggleState(page == 2, juce::dontSendNotification);
    repaint();
}

void EnsembleXAudioProcessorEditor::applyTheme(int themeIdx)
{
    themeIdx = juce::jlimit(0, 9, themeIdx);
    proc.activeThemeIndex.store(themeIdx);
    const auto& t = getEnsembleThemes()[static_cast<size_t>(themeIdx)];
    lnf.setTheme(t);
    keyboardStrip.setTheme(t);

    lnf.setColour(juce::Label::textColourId, t.ink);
    lnf.setColour(juce::TextButton::textColourOffId, t.ink);
    lnf.setColour(juce::TextButton::textColourOnId, t.isPaperSketch ? juce::Colours::white : juce::Colour(0xFF141414));
    lnf.setColour(juce::ToggleButton::textColourId, t.ink);
    lnf.setColour(juce::ToggleButton::tickColourId, t.accent);
    lnf.setColour(juce::ComboBox::textColourId, t.ink);
    lnf.setColour(juce::PopupMenu::backgroundColourId, t.panel);
    lnf.setColour(juce::PopupMenu::textColourId, t.ink);
    lnf.setColour(juce::PopupMenu::highlightedBackgroundColourId, t.accent);

    sendLookAndFeelChange();
    repaint();
}

void EnsembleXAudioProcessorEditor::applyUIScale(int scaleMode)
{
    scaleMode = juce::jlimit(0, 2, scaleMode);
    proc.uiScaleMode.store(scaleMode);

    scale25Btn.setToggleState(scaleMode == 0, juce::dontSendNotification);
    scale50Btn.setToggleState(scaleMode == 1, juce::dontSendNotification);
    scale100Btn.setToggleState(scaleMode == 2, juce::dontSendNotification);

    // Readable proportional scaling mapped to 25% (Compact Mini), 50% (Medium), 100% (Full 812x600)
    const float factor = (scaleMode == 0) ? 0.58f : (scaleMode == 1 ? 0.78f : 1.0f);
    rootCanvas.setTransform(juce::AffineTransform::scale(factor));
    setSize(static_cast<int>(kBaseW * factor), static_cast<int>(kBaseH * factor));
}

void EnsembleXAudioProcessorEditor::refreshSlotComboChoices()
{
    const juce::ScopedLock sl(proc.stateLock);
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& cb = slotRows[static_cast<size_t>(s)].sampleBox;
        cb.clear(juce::dontSendNotification);
        cb.addItem("-- EMPTY --", 1);
        for (int i = 0; i < static_cast<int>(proc.libraryCatalog.size()); ++i)
        {
            const auto& e = proc.libraryCatalog[static_cast<size_t>(i)];
            cb.addItem("[" + sizeToShortString(e.size) + "] " + e.displayName, i + 2);
        }
    }
    refreshGroupsPageFromState();
}

void EnsembleXAudioProcessorEditor::refreshGroupsPageFromState()
{
    const juce::ScopedLock sl(proc.stateLock);
    const int gIdx = juce::jlimit(0, kNumGroups - 1, proc.selectedGroup.load());
    lastSeenSelectedGroup = gIdx;

    const auto& grp = proc.groups[static_cast<size_t>(gIdx)];
    const auto& pair = getGroupKeyPairs()[static_cast<size_t>(gIdx)];

    grpNameLabel.setText(juce::String(pair.label) + "  (" + pair.roleName + ")", juce::dontSendNotification);
    grpMuteBtn.setToggleState(grp.mute, juce::dontSendNotification);
    grpSoloBtn.setToggleState(grp.solo, juce::dontSendNotification);

    grpFilterBtn.setToggleState(grp.filterOn, juce::dontSendNotification);
    grpEnvBtn.setToggleState(grp.envOn, juce::dontSendNotification);
    grpCutSlider.setValue(grp.cutoffHz, juce::dontSendNotification);
    grpResSlider.setValue(grp.resonance, juce::dontSendNotification);
    grpShelfSlider.setValue(grp.shelfGainDb, juce::dontSendNotification);
    grpAttSlider.setValue(grp.attackMs, juce::dontSendNotification);
    grpRelSlider.setValue(grp.releaseMs, juce::dontSendNotification);

    grpPitchSlider.setValue(grp.groupPitch, juce::dontSendNotification);
    grpUnitySlider.setValue(grp.unity, juce::dontSendNotification);
    grpVolSlider.setValue(grp.groupVolume, juce::dontSendNotification);

    grpMicOffSliders[0].setValue(grp.micClose, juce::dontSendNotification);
    grpMicOffSliders[1].setValue(grp.micMid,   juce::dontSendNotification);
    grpMicOffSliders[2].setValue(grp.micFar,   juce::dontSendNotification);
    grpMicOffSliders[3].setValue(grp.micRoom,  juce::dontSendNotification);

    createNumBox.setSelectedId(juce::jlimit(1, 10, grp.createNumInstruments), juce::dontSendNotification);
    createSizeBox.setSelectedId(juce::jlimit(1, 6, grp.createSizeFilter + 1), juce::dontSendNotification);
    createPitchBox.setSelectedId(juce::jlimit(1, 13, grp.createRandomPitch + 1), juce::dontSendNotification);
    createPanBox.setSelectedId(juce::jlimit(1, 4, grp.createPanMode + 1), juce::dontSendNotification);

    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const auto& slot = grp.slots[static_cast<size_t>(s)];
        auto& row = slotRows[static_cast<size_t>(s)];

        int matchId = 1;
        if (slot.sampleId.isNotEmpty())
        {
            for (int i = 0; i < static_cast<int>(proc.libraryCatalog.size()); ++i)
                if (proc.libraryCatalog[static_cast<size_t>(i)].id == slot.sampleId) { matchId = i + 2; break; }
        }
        row.sampleBox.setSelectedId(matchId, juce::dontSendNotification);
        row.sizeTag.setText(slot.sampleId.isEmpty() ? "-" : sizeToShortString(slot.size), juce::dontSendNotification);
        row.muteBtn.setToggleState(slot.mute, juce::dontSendNotification);
        row.soloBtn.setToggleState(slot.solo, juce::dontSendNotification);
        row.volSlider.setValue(slot.volume, juce::dontSendNotification);
        row.panSlider.setValue(slot.pan, juce::dontSendNotification);
        row.tuneSlider.setValue(slot.tuneSemi, juce::dontSendNotification);
    }
}

void EnsembleXAudioProcessorEditor::refreshSourcePageLabels()
{
    rootPathLabel.setText(proc.rootLibraryFolder.isDirectory() ? proc.rootLibraryFolder.getFullPathName() : "Not set (optional master folder with TAIKO/WORLD/DRAMA/FOLK)", juce::dontSendNotification);
    for (int c = 0; c < 4; ++c)
    {
        const auto& f = proc.directSizeFolders[static_cast<size_t>(c)];
        sizePathLabels[static_cast<size_t>(c)].setText(f.isDirectory() ? f.getFullPathName() : "Not set (drop one-shot WAV/AIFF/FLAC files here)", juce::dontSendNotification);
    }
    const auto counts = proc.getCatalogCounts();
    const int totalUser = counts[0] + counts[1] + counts[2] + counts[3];
    catalogStatusLabel.setText(
        "USER SAMPLES LOADED -> BIG: " + juce::String(counts[0]) +
        "  |  MEDIUM: " + juce::String(counts[1]) +
        "  |  SMALL: " + juce::String(counts[2]) +
        "  |  HIGH: " + juce::String(counts[3]) +
        "  (TOTAL: " + juce::String(totalUser) + ")",
        juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::timerCallback()
{
    const float cpu = proc.cpuUsagePercent.load();
    const double ramMb = static_cast<double>(proc.loadedRamBytes.load()) / (1024.0 * 1024.0);
    const int voices = proc.activeVoiceCount.load();

    telemetryLabel.setText(
        "CPU " + juce::String(cpu, 1) + "%  |  RAM " + juce::String(ramMb, 1) + " MB  |  V:" + juce::String(voices),
        juce::dontSendNotification);

    if (proc.selectedGroup.load() != lastSeenSelectedGroup)
    {
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    }
}

void EnsembleXAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto& t = lnf.getTheme();
    const float scale = (proc.uiScaleMode.load() == 0) ? 0.58f : (proc.uiScaleMode.load() == 1 ? 0.78f : 1.0f);
    g.addTransform(juce::AffineTransform::scale(scale));

    // Paper / Studio background
    g.fillAll(t.bg);

    // Subtle Noise+Paper Sketch grain lines
    if (t.isPaperSketch)
    {
        g.setColour(t.border.withAlpha(0.06f));
        for (int y = 0; y < kBaseH; y += 6)
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(kBaseW));
    }

    // --- Top Header Frame ---
    g.setColour(t.panel);
    g.fillRect(0, 0, kBaseW, 74);
    g.setColour(t.border);
    g.drawHorizontalLine(74, 0.0f, static_cast<float>(kBaseW));

    // N6 Brand Badge (Separate from Plugin Name!)
    juce::Rectangle<float> badge(12.0f, 10.0f, 36.0f, 34.0f);
    g.setColour(t.ink);
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(t.bg);
    g.setFont(makeUIFont(18.0f, true));
    g.drawText("N6", badge, juce::Justification::centred);

    // Brand Name + Plugin Name (ENSEMBLE X v1.0.0)
    g.setColour(t.inkMuted);
    g.setFont(makeUIFont(9.5f, true));
    g.drawText("NOISE MU6IX STUDIO", 54, 10, 150, 12, juce::Justification::centredLeft);

    g.setColour(t.ink);
    g.setFont(makeUIFont(21.0f, true));
    g.drawText("ENSEMBLE X", 54, 21, 165, 24, juce::Justification::centredLeft);

    g.setColour(t.accent);
    g.setFont(makeUIFont(10.5f, true));
    g.drawText("v1.0.0", 202, 27, 50, 16, juce::Justification::centredLeft);

    // Pack label
    g.setColour(t.inkMuted);
    g.setFont(makeUIFont(9.5f, true));
    g.drawText("PACK:", 14, 51, 38, 16, juce::Justification::centredLeft);

    // --- Page-Specific Architectural Panels & Labels ---
    if (currentPage == 0)
    {
        // Hero Banner Box
        juce::Rectangle<float> hero(14.0f, 84.0f, 784.0f, 160.0f);
        g.setColour(t.panel);
        g.fillRoundedRectangle(hero, 6.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(hero, 6.0f, 1.3f);

        // Decorative sketch soundwave lines inside hero
        g.setColour(t.accent.withAlpha(0.14f));
        for (int i = 0; i < 42; ++i)
        {
            const float x = 32.0f + static_cast<float>(i) * 18.0f;
            const float h = 14.0f + 26.0f * std::abs(std::sin(static_cast<float>(i) * 0.45f));
            g.fillRoundedRectangle(x, 164.0f - h * 0.5f, 4.0f, h, 2.0f);
        }

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(11.0f, true));
        g.drawText("ALL-IN-ONE MULTI-PACK ENSEMBLE PERCUSSION ENGINE", 14, 96, 784, 16, juce::Justification::centred);

        // Bottom 3 Modules: EQ DNA | VIRTUAL MIC MIXER | REVERB
        juce::Rectangle<float> eqBox(14.0f, 254.0f, 246.0f, 260.0f);
        juce::Rectangle<float> micBox(270.0f, 254.0f, 272.0f, 260.0f);
        juce::Rectangle<float> revBox(552.0f, 254.0f, 246.0f, 260.0f);

        for (const auto& box : { eqBox, micBox, revBox })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 6.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 6.0f, 1.3f);
        }

        g.setColour(t.ink);
        g.setFont(makeUIFont(12.5f, true));
        g.drawText("VIRTUAL MIC MIXER (4 FAKE MICS)", micBox.withHeight(24.0f), juce::Justification::centred);

        g.setFont(makeUIFont(10.0f, true));
        g.setColour(t.inkMuted);
        g.drawText("MIX", 24, 320, 32, 16, juce::Justification::centredLeft);
        g.drawText("DRIVE",     24, 482, 72, 16, juce::Justification::centred);
        g.drawText("WIDTH",    101, 482, 72, 16, juce::Justification::centred);
        g.drawText("VEL > VOL",178, 482, 72, 16, juce::Justification::centred);

        const char* micNames[4] = { "CLOSE", "MID", "FAR", "ROOM" };
        for (int m = 0; m < 4; ++m)
            g.drawText(micNames[m], 284 + m * 64, 280, 56, 16, juce::Justification::centred);

        g.drawText("MIX", 562, 320, 32, 16, juce::Justification::centredLeft);
        g.drawText("PRE DELAY", 562, 482, 72, 16, juce::Justification::centred);
        g.drawText("SIZE",      639, 482, 72, 16, juce::Justification::centred);
        g.drawText("FILTER",    716, 482, 72, 16, juce::Justification::centred);
    }
    else if (currentPage == 1)
    {
        // Top 10-Layer Rack Box
        juce::Rectangle<float> rack(14.0f, 82.0f, 784.0f, 250.0f);
        g.setColour(t.panel);
        g.fillRoundedRectangle(rack, 6.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(rack, 6.0f, 1.2f);

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(10.0f, true));
        g.drawText("10 DRUM LAYERS (ONE-SHOT STACK)", 22, 86, 230, 16, juce::Justification::centredLeft);
        g.drawText("SIZE",   276, 86, 36, 16, juce::Justification::centred);
        g.drawText("VOLUME", 386, 86, 125, 16, juce::Justification::centred);
        g.drawText("PAN",    522, 86, 125, 16, juce::Justification::centred);
        g.drawText("TUNE",   658, 86, 125, 16, juce::Justification::centred);

        // Middle Group Bar
        juce::Rectangle<float> midBar(14.0f, 338.0f, 784.0f, 30.0f);
        g.setColour(t.panelAlt);
        g.fillRoundedRectangle(midBar, 4.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(midBar, 4.0f, 1.0f);

        // Bottom 3 Group Sub-Panels
        juce::Rectangle<float> bLeft(14.0f, 374.0f, 224.0f, 140.0f);
        juce::Rectangle<float> bMid(246.0f, 374.0f, 294.0f, 140.0f);
        juce::Rectangle<float> bRight(548.0f, 374.0f, 250.0f, 140.0f);
        for (const auto& box : { bLeft, bMid, bRight })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 6.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 6.0f, 1.2f);
        }

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(9.0f, true));
        g.drawText("CUTOFF",  22, 434, 60, 12, juce::Justification::centred);
        g.drawText("SHELF",   92, 434, 60, 12, juce::Justification::centred);
        g.drawText("ATTACK", 162, 434, 60, 12, juce::Justification::centred);
        g.drawText("RES",     22, 498, 60, 12, juce::Justification::centred);
        g.drawText("RELEASE",162, 498, 60, 12, juce::Justification::centred);

        g.drawText("PITCH",  260, 380, 82, 12, juce::Justification::centred);
        g.drawText("UNITY",  352, 380, 82, 12, juce::Justification::centred);
        g.drawText("VOLUME", 444, 380, 82, 12, juce::Justification::centred);
        g.drawText("MIC VOLUME OFFSET: CLOSE / MID / FAR / ROOM", 252, 456, 282, 12, juce::Justification::centred);

        g.setColour(t.ink);
        g.setFont(makeUIFont(10.5f, true));
        g.drawText("DRUM GROUP CREATOR (DICE)", 556, 378, 234, 16, juce::Justification::centred);
    }
    else if (currentPage == 2)
    {
        // SOURCE Page Panels
        juce::Rectangle<float> fBox(14.0f, 86.0f, 784.0f, 290.0f);
        juce::Rectangle<float> rBox(14.0f, 386.0f, 784.0f, 200.0f);
        for (const auto& box : { fBox, rBox })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 6.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 6.0f, 1.3f);
        }

        g.setColour(t.ink);
        g.setFont(makeUIFont(13.5f, true));
        g.drawText("CREATOR SOURCE MANAGER (FOLDER LOADER - HIDDEN IN COMMERCIAL BUILD)", 26, 94, 740, 20, juce::Justification::centredLeft);
        g.drawText("SINGLE-HIT REALISM ENGINE (NO ROUND-ROBIN NEEDED)", 26, 396, 740, 20, juce::Justification::centredLeft);

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(10.0f, true));
        const char* rLabels[6] = { "FAKE RR PITCH", "FAKE RR TONE", "HUMANIZE MS", "RANDOM VOL", "START OFFSET", "VEL TO TONE" };
        for (int i = 0; i < 6; ++i)
            g.drawText(rLabels[i], 34 + i * 124, 530, 114, 18, juce::Justification::centred);
    }
}

void EnsembleXAudioProcessorEditor::resized()
{
    // Layout is always in fixed 812x600 virtual coordinates inside rootCanvas!
    // --- Header ---
    for (int i = 0; i < 5; ++i)
        packButtons[static_cast<size_t>(i)].setBounds(52 + i * 58, 49, 54, 20);

    tabGlobalBtn.setBounds(376, 12, 76, 26);
    tabGroupsBtn.setBounds(456, 12, 76, 26);
    tabSourceBtn.setBounds(536, 12, 76, 26);

    themeBox.setBounds(624, 12, 174, 24);
    scale25Btn.setBounds(624, 42, 54, 22);
    scale50Btn.setBounds(684, 42, 54, 22);
    scale100Btn.setBounds(744, 42, 54, 22);
    telemetryLabel.setBounds(360, 44, 254, 20);

    // --- Page Bounds & Keyboard ---
    pageGlobal.setBounds(0, 0, kBaseW, kBaseH);
    pageGroups.setBounds(0, 0, kBaseW, kBaseH);
    pageSource.setBounds(0, 0, kBaseW, kBaseH);
    keyboardStrip.setBounds(14, 522, 784, 68);

    // --- PAGE 1: GLOBAL ---
    presetPrevBtn.setBounds(160, 134, 34, 34);
    presetNameLabel.setBounds(198, 134, 416, 34);
    presetNextBtn.setBounds(618, 134, 34, 34);

    masterDiceBtn.setBounds(252, 186, 160, 38);
    presetSaveBtn.setBounds(424, 186, 76, 38);
    presetLoadBtn.setBounds(508, 186, 76, 38);

    // EQ DNA
    eqOnBtn.setBounds(24, 260, 96, 22);
    eqModeBox.setBounds(24, 286, 226, 26);
    eqMixSlider.setBounds(60, 320, 190, 18);
    driveSlider.setBounds(24, 396, 72, 82);
    widthSlider.setBounds(101, 396, 72, 82);
    velVolSlider.setBounds(178, 396, 72, 82);

    // 4 Virtual Mic Mixer
    for (int m = 0; m < 4; ++m)
    {
        const int mx = 284 + m * 64;
        micFaders[static_cast<size_t>(m)].setBounds(mx + 12, 300, 32, 174);
        micMuteBtns[static_cast<size_t>(m)].setBounds(mx + 2, 480, 24, 22);
        micSoloBtns[static_cast<size_t>(m)].setBounds(mx + 30, 480, 24, 22);
    }

    // Reverb
    revOnBtn.setBounds(562, 260, 96, 22);
    revModeBox.setBounds(562, 286, 226, 26);
    revMixSlider.setBounds(598, 320, 190, 18);
    revPreSlider.setBounds(562, 396, 72, 82);
    revSizeSlider.setBounds(639, 396, 72, 82);
    revFilterSlider.setBounds(716, 396, 72, 82);

    // --- PAGE 2: GROUPS ---
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const int ry = 104 + s * 22;
        auto& r = slotRows[static_cast<size_t>(s)];
        r.sampleBox.setBounds(22, ry, 250, 20);
        r.sizeTag.setBounds(276, ry, 36, 20);
        r.playBtn.setBounds(315, ry, 20, 20);
        r.muteBtn.setBounds(338, ry, 20, 20);
        r.soloBtn.setBounds(361, ry, 20, 20);
        r.volSlider.setBounds(386, ry, 128, 20);
        r.panSlider.setBounds(522, ry, 128, 20);
        r.tuneSlider.setBounds(658, ry, 128, 20);
    }

    grpPrevBtn.setBounds(20, 342, 26, 22);
    grpNameLabel.setBounds(48, 342, 176, 22);
    grpNextBtn.setBounds(226, 342, 26, 22);
    grpMuteBtn.setBounds(262, 342, 26, 22);
    grpSoloBtn.setBounds(292, 342, 26, 22);
    grpClearBtn.setBounds(334, 342, 62, 22);
    grpCopyBtn.setBounds(402, 342, 62, 22);
    grpPasteBtn.setBounds(470, 342, 62, 22);
    selectViaMidiBtn.setBounds(644, 342, 146, 22);

    grpFilterBtn.setBounds(22, 378, 86, 18);
    grpEnvBtn.setBounds(150, 378, 76, 18);
    grpCutSlider.setBounds(28, 396, 48, 40);
    grpShelfSlider.setBounds(98, 396, 48, 40);
    grpAttSlider.setBounds(168, 396, 48, 40);
    grpResSlider.setBounds(28, 456, 48, 40);
    grpRelSlider.setBounds(168, 456, 48, 40);

    grpPitchSlider.setBounds(268, 392, 66, 60);
    grpUnitySlider.setBounds(360, 392, 66, 60);
    grpVolSlider.setBounds(452, 392, 66, 60);

    for (int m = 0; m < 4; ++m)
        grpMicOffSliders[static_cast<size_t>(m)].setBounds(262 + m * 68, 468, 46, 42);

    createNumBox.setBounds(558, 398, 230, 20);
    createSizeBox.setBounds(558, 421, 230, 20);
    createPitchBox.setBounds(558, 444, 230, 20);
    createPanBox.setBounds(558, 467, 230, 20);
    createGroupDiceBtn.setBounds(558, 490, 230, 21);

    // --- PAGE 3: SOURCE ---
    pickRootBtn.setBounds(26, 126, 240, 28);
    rootPathLabel.setBounds(276, 126, 510, 28);

    for (int c = 0; c < 4; ++c)
    {
        const int y = 166 + c * 36;
        pickSizeBtns[static_cast<size_t>(c)].setBounds(26, y, 240, 28);
        sizePathLabels[static_cast<size_t>(c)].setBounds(276, y, 510, 28);
    }

    rescanBtn.setBounds(26, 318, 200, 30);
    builtInFallbackBtn.setBounds(240, 320, 540, 26);
    catalogStatusLabel.setBounds(26, 352, 756, 20);

    rrPitchSlider.setBounds(46, 434, 90, 90);
    rrToneSlider.setBounds(170, 434, 90, 90);
    humanMsSlider.setBounds(294, 434, 90, 90);
    randVolSlider.setBounds(418, 434, 90, 90);
    startOffSlider.setBounds(542, 434, 90, 90);
    velToneSlider.setBounds(666, 434, 90, 90);
}
