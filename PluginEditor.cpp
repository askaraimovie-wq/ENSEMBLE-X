#include "PluginEditor.h"

using namespace EnsembleX;

// =========================================================================
// Crisp Hand-Drawn Paper Sketch LookAndFeel
// =========================================================================

void EnsembleLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider&)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.40f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(theme.sliderTrack);
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(theme.accent);
    g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(theme.border.withAlpha(0.14f));
    g.fillEllipse(cx - radius + 1.2f, cy - radius + 1.8f, radius * 2.0f, radius * 2.0f);

    g.setColour(theme.knobFill);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(theme.border);
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.8f);

    juce::Path pointer;
    pointer.startNewSubPath(cx, cy - radius * 0.18f);
    pointer.lineTo(cx, cy - radius * 0.86f);
    g.setColour(theme.ink);
    g.strokePath(pointer, juce::PathStrokeType(2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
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
        g.setColour(theme.border.withAlpha(0.30f));
        for (int i = 0; i <= 8; ++i)
        {
            const float ty = bounds.getY() + 8.0f + static_cast<float>(i) * (bounds.getHeight() - 16.0f) / 8.0f;
            g.drawHorizontalLine(static_cast<int>(ty), cx - 10.0f, cx - 5.5f);
            g.drawHorizontalLine(static_cast<int>(ty), cx + 5.5f, cx + 10.0f);
        }

        g.setColour(theme.border);
        g.fillRoundedRectangle(cx - 2.0f, bounds.getY() + 5.0f, 4.0f, bounds.getHeight() - 10.0f, 2.0f);

        juce::Rectangle<float> cap(cx - 10.0f, sliderPos - 7.0f, 20.0f, 14.0f);
        g.setColour(theme.knobFill);
        g.fillRoundedRectangle(cap, 3.0f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(cap, 3.0f, 1.7f);
        g.drawLine(cap.getX() + 3.0f, cap.getCentreY(), cap.getRight() - 3.0f, cap.getCentreY(), 1.6f);
    }
    else
    {
        const float cy = bounds.getCentreY();
        const float railX = bounds.getX() + 4.0f;
        const float railW = std::max(8.0f, bounds.getWidth() - 8.0f);
        const float clampedPos = juce::jlimit(railX, railX + railW, sliderPos);

        g.setColour(theme.sliderTrack);
        g.fillRoundedRectangle(railX, cy - 2.5f, railW, 5.0f, 2.5f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(railX, cy - 2.5f, railW, 5.0f, 2.5f, 1.1f);

        const bool isBipolar = (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0);
        g.setColour(theme.accent);
        if (isBipolar)
        {
            const float midX = railX + railW * 0.5f;
            const float leftX = std::min(midX, clampedPos);
            g.fillRoundedRectangle(leftX, cy - 2.0f, std::abs(clampedPos - midX), 4.0f, 2.0f);
        }
        else
        {
            g.fillRoundedRectangle(railX, cy - 2.0f, std::max(0.0f, clampedPos - railX), 4.0f, 2.0f);
        }

        juce::Rectangle<float> thumb(clampedPos - 4.5f, cy - 6.5f, 9.0f, 13.0f);
        g.setColour(theme.knobFill);
        g.fillRoundedRectangle(thumb, 2.5f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(thumb, 2.5f, 1.5f);
    }
}

void EnsembleLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto b = button.getLocalBounds().toFloat().reduced(0.9f);
    const bool toggled = button.getToggleState();

    juce::Colour fill = toggled ? theme.accent : theme.panelAlt;
    if (isDown) fill = fill.darker(0.14f);
    else if (isHighlighted) fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 4.0f, 1.6f);
}

void EnsembleLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox&)
{
    auto b = juce::Rectangle<float>(0.8f, 0.8f, static_cast<float>(width) - 1.6f, static_cast<float>(height) - 1.6f);
    g.setColour(theme.knobFill);
    g.fillRoundedRectangle(b, 4.5f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 4.5f, 1.6f);

    const float cx = static_cast<float>(width) - 13.0f;
    const float cy = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path chevron;
    chevron.startNewSubPath(cx - 4.0f, cy);
    chevron.lineTo(cx, cy + 4.5f);
    chevron.lineTo(cx + 4.0f, cy);
    g.setColour(theme.ink);
    g.strokePath(chevron, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void EnsembleLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool isHovered, bool)
{
    const bool on = button.getToggleState();
    auto area = button.getLocalBounds().toFloat();

    const float pillH = std::min(18.0f, area.getHeight() - 2.0f);
    const float pillW = pillH * 1.95f;
    juce::Rectangle<float> pill(area.getX() + 1.0f, area.getCentreY() - pillH * 0.5f, pillW, pillH);

    juce::Colour trackCol = on ? theme.accent : theme.sliderTrack;
    if (isHovered) trackCol = trackCol.brighter(0.08f);

    g.setColour(trackCol);
    g.fillRoundedRectangle(pill, pillH * 0.5f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(pill, pillH * 0.5f, 1.6f);

    const float d = pillH - 4.5f;
    const float thumbX = on ? (pill.getRight() - d - 2.25f) : (pill.getX() + 2.25f);
    const float thumbY = pill.getCentreY() - d * 0.5f;
    g.setColour(theme.knobFill);
    g.fillEllipse(thumbX, thumbY, d, d);
    g.setColour(theme.border);
    g.drawEllipse(thumbX, thumbY, d, d, 1.4f);

    const auto text = button.getButtonText();
    if (text.isNotEmpty())
    {
        g.setColour(theme.ink);
        g.setFont(makeUIFont(10.5f, true));
        g.drawText(text, area.withTrimmedLeft(pillW + 6.0f), juce::Justification::centredLeft);
    }
}

// =========================================================================
// Vector Gear Icon Button
// =========================================================================

void GearIconButton::paintButton(juce::Graphics& g, bool isHovered, bool isDown)
{
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    juce::Colour fill = getToggleState() ? theme.accent : theme.panelAlt;
    if (isDown) fill = fill.darker(0.15f);
    else if (isHovered) fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, 5.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 5.0f, 1.7f);

    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float rOuter = std::min(b.getWidth(), b.getHeight()) * 0.34f;
    const float rInner = rOuter * 0.72f;
    const float rHole  = rOuter * 0.36f;

    juce::Path gear;
    const int teeth = 8;
    for (int i = 0; i < teeth; ++i)
    {
        const float a0 = (static_cast<float>(i) / teeth) * juce::MathConstants<float>::twoPi;
        const float a1 = a0 + 0.22f;
        const float a2 = a0 + 0.42f;
        const float a3 = a0 + 0.62f;
        if (i == 0) gear.startNewSubPath(cx + std::cos(a0) * rInner, cy + std::sin(a0) * rInner);
        else        gear.lineTo(cx + std::cos(a0) * rInner, cy + std::sin(a0) * rInner);
        gear.lineTo(cx + std::cos(a1) * rOuter, cy + std::sin(a1) * rOuter);
        gear.lineTo(cx + std::cos(a2) * rOuter, cy + std::sin(a2) * rOuter);
        gear.lineTo(cx + std::cos(a3) * rInner, cy + std::sin(a3) * rInner);
    }
    gear.closeSubPath();

    g.setColour(getToggleState() ? theme.knobFill : theme.ink);
    g.strokePath(gear, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.drawEllipse(cx - rHole, cy - rHole, rHole * 2.0f, rHole * 2.0f, 1.6f);
}

// =========================================================================
// Animated 3-Octave (FL C4-C6, A# & B Empty) + 10 Red FX Keyboard
// =========================================================================

AnimatedEnsembleKeyboard::AnimatedEnsembleKeyboard(EnsembleXAudioProcessor& p) : proc(p)
{
    animDepth.fill(0.0f);
    rebuildKeyLayout();
}

void AnimatedEnsembleKeyboard::rebuildKeyLayout()
{
    keys.clear();
    const auto b = getLocalBounds().toFloat();
    if (b.isEmpty()) return;

    const int startNote = 48;
    const int endNote = 100;

    auto isBlackNote = [](int note) -> bool {
        const int n = note % 12;
        return (n == 1 || n == 3 || n == 6 || n == 8 || n == 10);
    };

    const auto& pairs = getGroupKeyPairs();
    const auto& fxDefs = getFXKeyDefs();

    auto lookupNote = [&](int note, KeyInfo& ki) {
        ki.note = note;
        ki.groupIdx = -1;
        ki.fxIdx = -1;
        ki.isRight = false;
        ki.baseCol = juce::Colours::white;

        if (note == 48) ki.octaveTag = "C4";
        else if (note == 60) ki.octaveTag = "C5";
        else if (note == 72) ki.octaveTag = "C6";
        else if (note == 84) ki.octaveTag = "C7";

        for (int g = 0; g < kNumDrumGroups; ++g)
        {
            if (pairs[static_cast<size_t>(g)].leftNote == note)
            {
                ki.groupIdx = g; ki.isRight = false;
                ki.baseCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB);
                return;
            }
            if (pairs[static_cast<size_t>(g)].rightNote == note)
            {
                ki.groupIdx = g; ki.isRight = true;
                ki.baseCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB);
                return;
            }
        }

        for (int f = 0; f < kNumFXKeys; ++f)
        {
            if (fxDefs[static_cast<size_t>(f)].midiNote == note)
            {
                ki.groupIdx = kFXGroupIndex;
                ki.fxIdx = f;
                ki.baseCol = juce::Colour(0xFFD64B4B);
                return;
            }
        }
    };

    int totalWhite = 0;
    for (int n = startNote; n <= endNote; ++n)
        if (!isBlackNote(n)) ++totalWhite;

    const float topBarH = 14.0f;
    const float keyTop = b.getY() + topBarH;
    const float keyH = std::max(20.0f, b.getHeight() - topBarH);
    const float whiteW = b.getWidth() / static_cast<float>(std::max(1, totalWhite));

    int whiteIdx = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (isBlackNote(n)) continue;
        KeyInfo ki;
        ki.isBlack = false;
        lookupNote(n, ki);
        ki.rect = juce::Rectangle<float>(b.getX() + static_cast<float>(whiteIdx) * whiteW, keyTop, whiteW, keyH);
        keys.push_back(ki);
        ++whiteIdx;
    }

    whiteIdx = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (!isBlackNote(n)) { ++whiteIdx; continue; }
        KeyInfo ki;
        ki.isBlack = true;
        lookupNote(n, ki);
        const float bw = whiteW * 0.62f;
        const float bx = b.getX() + (static_cast<float>(whiteIdx) - 0.31f) * whiteW;
        ki.rect = juce::Rectangle<float>(bx, keyTop, bw, keyH * 0.58f);
        keys.push_back(ki);
    }
}

void AnimatedEnsembleKeyboard::tickAnimation()
{
    bool needsRepaint = false;
    for (int n = 48; n <= 100; ++n)
    {
        const bool isDown = (proc.midiKeyDown[static_cast<size_t>(n)].load() != 0);
        const float pulse = proc.keyPressPulse[static_cast<size_t>(n)].exchange(0.0f);
        float& d = animDepth[static_cast<size_t>(n)];
        const float prev = d;

        if (isDown || pulse > 0.5f)
            d = 1.0f;
        else if (d > 0.005f)
            d *= 0.72f;
        else
            d = 0.0f;

        if (std::abs(d - prev) > 0.002f)
            needsRepaint = true;
    }
    if (needsRepaint)
        repaint();
}

void AnimatedEnsembleKeyboard::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const int selGrp = proc.selectedGroup.load();

    const float splitX = b.getX() + (21.0f / 31.0f) * b.getWidth();
    g.setColour(theme.panelAlt);
    g.fillRect(b.getX(), b.getY(), b.getWidth(), 14.0f);
    g.setColour(theme.border);
    g.drawRect(b.getX(), b.getY(), b.getWidth(), 14.0f, 1.2f);
    g.drawVerticalLine(static_cast<int>(splitX), b.getY(), b.getBottom());

    g.setColour(theme.inkMuted);
    g.setFont(makeUIFont(9.0f, true));
    g.drawText("DRUM ENSEMBLE OCTAVES (FL C4 - C6 | A# & B EMPTY)", b.getX() + 6.0f, b.getY(), splitX - b.getX() - 8.0f, 14.0f, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xFFB53333));
    g.drawText("IMPACTS / FX (10 RED KEYS)", splitX + 4.0f, b.getY(), b.getRight() - splitX - 6.0f, 14.0f, juce::Justification::centred);

    for (const auto& k : keys)
    {
        if (k.isBlack) continue;
        const float press = animDepth[static_cast<size_t>(k.note)];
        const bool selected = (k.groupIdx >= 0 && k.groupIdx == selGrp);

        juce::Colour fill = (k.groupIdx >= 0)
                                ? k.baseCol.withAlpha(selected ? 0.82f : 0.62f)
                                : theme.knobFill;

        if (press > 0.01f)
            fill = fill.interpolatedWith(k.groupIdx >= 0 ? k.baseCol.darker(0.32f) : theme.accent, press);

        auto r = k.rect;
        const float yShift = press * 3.0f;

        g.setColour(fill);
        g.fillRect(r.withTrimmedTop(yShift));

        if (press > 0.02f)
        {
            g.setColour(juce::Colours::black.withAlpha(0.34f * press));
            g.fillRect(r.getX(), r.getY(), r.getWidth(), 3.0f + yShift * 1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.50f * press));
            g.fillRect(r.getX() + 2.0f, r.getBottom() - 4.0f, r.getWidth() - 4.0f, 3.0f);
        }

        g.setColour(theme.border);
        g.drawRect(r, selected ? 1.8f : 1.0f);

        if (k.octaveTag.isNotEmpty())
        {
            g.setColour(theme.ink);
            g.setFont(makeUIFont(8.5f, true));
            g.drawText(k.octaveTag, r.withTrimmedTop(r.getHeight() - 13.0f + yShift * 0.5f), juce::Justification::centred);
        }
    }

    for (const auto& k : keys)
    {
        if (!k.isBlack) continue;
        const float press = animDepth[static_cast<size_t>(k.note)];
        const bool selected = (k.groupIdx >= 0 && k.groupIdx == selGrp);

        juce::Colour fill = (k.groupIdx >= 0)
                                ? k.baseCol.darker(selected ? 0.10f : 0.35f)
                                : juce::Colour(0xFF23201D);

        if (press > 0.01f)
            fill = fill.interpolatedWith(juce::Colours::white.withAlpha(0.9f), press * 0.45f);

        const float yShift = press * 2.5f;
        auto r = k.rect.translated(0.0f, yShift);

        if (press < 0.8f)
        {
            g.setColour(juce::Colours::black.withAlpha(0.28f * (1.0f - press)));
            g.fillRoundedRectangle(k.rect.translated(0.5f, 2.2f), 2.0f);
        }

        g.setColour(fill);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(r, 2.0f, selected ? 1.7f : 1.1f);
    }

    g.setColour(theme.border);
    g.drawRect(b, 1.6f);
}

int AnimatedEnsembleKeyboard::findNoteAt(juce::Point<float> pt, int& outGroup) const
{
    outGroup = -1;
    for (int pass = 0; pass < 2; ++pass)
    {
        const bool wantBlack = (pass == 0);
        for (const auto& k : keys)
        {
            if (k.isBlack != wantBlack) continue;
            if (k.rect.contains(pt))
            {
                outGroup = k.groupIdx;
                return k.note;
            }
        }
    }
    return -1;
}

void AnimatedEnsembleKeyboard::mouseDown(const juce::MouseEvent& e)
{
    int grp = -1;
    const int note = findNoteAt(e.position, grp);
    if (note >= 0)
    {
        mouseHeldNote = note;
        if (grp >= 0)
        {
            proc.selectedGroup.store(grp);
            if (onGroupSelected) onGroupSelected(grp);
        }
        proc.triggerNoteFromUI(note, 0.90f);
        animDepth[static_cast<size_t>(note)] = 1.0f;
        repaint();
    }
}

void AnimatedEnsembleKeyboard::mouseDrag(const juce::MouseEvent& e)
{
    int grp = -1;
    const int note = findNoteAt(e.position, grp);
    if (note >= 0 && note != mouseHeldNote)
    {
        if (mouseHeldNote >= 0)
            proc.releaseNoteFromUI(mouseHeldNote);
        mouseHeldNote = note;
        if (grp >= 0)
        {
            proc.selectedGroup.store(grp);
            if (onGroupSelected) onGroupSelected(grp);
        }
        proc.triggerNoteFromUI(note, 0.90f);
        animDepth[static_cast<size_t>(note)] = 1.0f;
        repaint();
    }
}

void AnimatedEnsembleKeyboard::mouseUp(const juce::MouseEvent&)
{
    if (mouseHeldNote >= 0)
    {
        proc.releaseNoteFromUI(mouseHeldNote);
        mouseHeldNote = -1;
    }
}

// =========================================================================
// ExplorerListBox
// =========================================================================

void ExplorerListBox::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    if (rowNumber < 0 || rowNumber >= items.size()) return;

    if (rowIsSelected)
    {
        g.setColour(theme.accent.withAlpha(0.24f));
        g.fillRoundedRectangle(2.0f, 1.0f, static_cast<float>(width) - 4.0f, static_cast<float>(height) - 2.0f, 3.0f);
        g.setColour(theme.accent);
        g.drawRoundedRectangle(2.0f, 1.0f, static_cast<float>(width) - 4.0f, static_cast<float>(height) - 2.0f, 3.0f, 1.2f);
    }

    const float iy = static_cast<float>(height) * 0.5f;
    if (mode == IconMode::Folder)
    {
        juce::Path fp;
        fp.startNewSubPath(8.0f, iy - 6.0f);
        fp.lineTo(14.0f, iy - 6.0f);
        fp.lineTo(16.0f, iy - 3.5f);
        fp.lineTo(25.0f, iy - 3.5f);
        fp.lineTo(25.0f, iy + 6.5f);
        fp.lineTo(8.0f, iy + 6.5f);
        fp.closeSubPath();

        g.setColour(rowIsSelected ? theme.accent : theme.panelAlt);
        g.fillPath(fp);
        g.setColour(theme.border);
        g.strokePath(fp, juce::PathStrokeType(1.3f));
    }
    else
    {
        g.setColour(rowIsSelected ? theme.accent : theme.inkMuted);
        g.fillRect(10.0f, iy - 2.0f, 2.0f, 4.0f);
        g.fillRect(14.0f, iy - 6.0f, 2.0f, 12.0f);
        g.fillRect(18.0f, iy - 4.0f, 2.0f, 8.0f);
        g.fillRect(22.0f, iy - 2.0f, 2.0f, 4.0f);
    }

    g.setColour(theme.ink);
    g.setFont(makeUIFont(11.0f, rowIsSelected));
    g.drawText(items[rowNumber], 32, 0, width - 36, height, juce::Justification::centredLeft, true);
}

// =========================================================================
// Main Editor (ENSEMBLE X v1.0.2)
// =========================================================================

EnsembleXAudioProcessorEditor::EnsembleXAudioProcessorEditor(EnsembleXAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p), keyboardStrip(p)
{
    setLookAndFeel(&lnf);
    addAndMakeVisible(rootCanvas);
    rootCanvas.setBounds(0, 0, kBaseW, kBaseH);

    // --- Header ---
    tabGlobalBtn.onClick = [this] { switchPage(0); };
    tabGroupsBtn.onClick = [this] { switchPage(1); };
    tabSourceBtn.onClick = [this] { switchPage(2); };
    rootCanvas.addAndMakeVisible(tabGlobalBtn);
    rootCanvas.addAndMakeVisible(tabGroupsBtn);
#if ENSEMBLE_CREATOR_MODE
    rootCanvas.addAndMakeVisible(tabSourceBtn);
#endif

    telemetryLabel.setFont(makeUIFont(13.0f, true));
    telemetryLabel.setJustificationType(juce::Justification::centredRight);
    rootCanvas.addAndMakeVisible(telemetryLabel);

    settingsGearBtn.onClick = [this] { toggleSettingsPopover(!settingsOpen); };
    rootCanvas.addAndMakeVisible(settingsGearBtn);

    // --- Pages & Keyboard ---
    pageGlobal.setInterceptsMouseClicks(false, true);
    pageGroups.setInterceptsMouseClicks(false, true);
    pageSource.setInterceptsMouseClicks(false, true);
    rootCanvas.addAndMakeVisible(pageGlobal);
    rootCanvas.addAndMakeVisible(pageGroups);
    rootCanvas.addAndMakeVisible(pageSource);
    rootCanvas.addAndMakeVisible(keyboardStrip);

    keyboardStrip.onGroupSelected = [this](int) {
        refreshGroupsPageFromState();
    };

    // =====================================================================
    // PAGE 1: GLOBAL (10 EQ DNA + Virtual Mic Mixer + 10 Drum Reverbs)
    // =====================================================================
    globalPackBox.onChange = [this] {
        const int id = globalPackBox.getSelectedId();
        if (id <= 1)
            proc.activePackName = "ALL";
        else
        {
            const int pIdx = id - 2;
            const juce::ScopedLock sl(proc.stateLock);
            if (pIdx >= 0 && pIdx < static_cast<int>(proc.userPacks.size()))
                proc.activePackName = proc.userPacks[static_cast<size_t>(pIdx)].name;
        }
        refreshGlobalPresetDropdown();
        refreshSlotComboChoices();
    };
    globalPresetBox.onChange = [this] {
        const int id = globalPresetBox.getSelectedId();
        if (id == 1)
        {
            proc.loadDefaultEmptyState();
            refreshGroupsPageFromState();
        }
        else if (id >= 2)
        {
            const int fIdx = id - 2;
            if (fIdx >= 0 && fIdx < static_cast<int>(listedPresetFiles.size()))
            {
                proc.loadPresetFile(listedPresetFiles[static_cast<size_t>(fIdx)]);
                eqModeBox.setSelectedId(proc.eqDnaMode.load() + 1, juce::dontSendNotification);
                revModeBox.setSelectedId(proc.reverbMode.load() + 1, juce::dontSendNotification);
                eqOnBtn.setToggleState(proc.eqDnaOn.load(), juce::dontSendNotification);
                revOnBtn.setToggleState(proc.reverbOn.load(), juce::dontSendNotification);
                refreshGroupsPageFromState();
            }
        }
    };
    pageGlobal.addAndMakeVisible(globalPackBox);
    pageGlobal.addAndMakeVisible(globalPresetBox);

    // 10 EQ DNA Tone Presets
    eqOnBtn.setToggleState(proc.eqDnaOn.load(), juce::dontSendNotification);
    eqOnBtn.onClick = [this] { proc.eqDnaOn.store(eqOnBtn.getToggleState()); };
    const auto& eqList = getEqDnaPresets();
    for (int i = 0; i < kNumEqDnaPresets; ++i)
        eqModeBox.addItem(eqList[static_cast<size_t>(i)].name, i + 1);
    eqModeBox.setSelectedId(proc.eqDnaMode.load() + 1, juce::dontSendNotification);
    eqModeBox.onChange = [this] { proc.eqDnaMode.store(eqModeBox.getSelectedId() - 1); };

    setupRailSlider(eqMixSlider, 0.0, 1.0, 0.70);
    setupKnob(driveSlider, 0.0, 1.0, 0.15);
    setupKnob(widthSlider, 0.0, 2.0, 1.10);
    setupKnob(velVolSlider, 0.0, 1.0, 0.75);

    eqMixAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "eqMix",  eqMixSlider);
    driveAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "drive",  driveSlider);
    widthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "width",  widthSlider);
    velVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "velVol", velVolSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &eqOnBtn, &eqModeBox, &eqMixSlider, &driveSlider, &widthSlider, &velVolSlider })
        pageGlobal.addAndMakeVisible(c);

    // Virtual Mic Mixer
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

    // 10 Drum Reverb Presets
    revOnBtn.setToggleState(proc.reverbOn.load(), juce::dontSendNotification);
    revOnBtn.onClick = [this] { proc.reverbOn.store(revOnBtn.getToggleState()); };
    const auto& revList = getReverbPresets();
    for (int i = 0; i < kNumReverbPresets; ++i)
        revModeBox.addItem(revList[static_cast<size_t>(i)].name, i + 1);
    revModeBox.setSelectedId(proc.reverbMode.load() + 1, juce::dontSendNotification);
    revModeBox.onChange = [this] { proc.reverbMode.store(revModeBox.getSelectedId() - 1); };

    setupRailSlider(revMixSlider, 0.0, 1.0, 0.25);
    setupKnob(revPreSlider, 0.0, 120.0, 22.0);
    setupKnob(revSizeSlider, 0.0, 1.0, 0.58);
    setupKnob(revFilterSlider, 0.0, 1.0, 0.48);

    revMixAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revMix", revMixSlider);
    revPreAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revPreDelay", revPreSlider);
    revSizeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revSize", revSizeSlider);
    revFilterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revFilter", revFilterSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &revOnBtn, &revModeBox, &revMixSlider, &revPreSlider, &revSizeSlider, &revFilterSlider })
        pageGlobal.addAndMakeVisible(c);

    // =====================================================================
    // PAGE 2: GROUPS
    // =====================================================================
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setFont(makeUIFont(10.0f, true));
        r.numLbl.setJustificationType(juce::Justification::centred);
        r.numLbl.setText(juce::String(s + 1), juce::dontSendNotification);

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

        r.sizeTag.setFont(makeUIFont(9.0f, true));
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

        setupRailSlider(r.volSlider, 0.0, 1.0, 0.85);
        r.volSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].volume =
                static_cast<float>(slotRows[static_cast<size_t>(s)].volSlider.getValue());
        };

        setupRailSlider(r.panSlider, -1.0, 1.0, 0.0);
        r.panSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].pan =
                static_cast<float>(slotRows[static_cast<size_t>(s)].panSlider.getValue());
        };

        setupRailSlider(r.tuneSlider, -12.0, 12.0, 0.0);
        r.tuneSlider.onValueChange = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].tuneSemi =
                static_cast<float>(slotRows[static_cast<size_t>(s)].tuneSlider.getValue());
        };

        for (auto* c : std::initializer_list<juce::Component*>{ &r.numLbl, &r.sampleBox, &r.sizeTag, &r.playBtn, &r.muteBtn, &r.soloBtn, &r.volSlider, &r.panSlider, &r.tuneSlider })
            pageGroups.addAndMakeVisible(c);
    }

    grpNameLabel.setFont(makeUIFont(12.0f, true));
    grpNameLabel.setJustificationType(juce::Justification::centred);
    grpPrevBtn.onClick = [this] {
        proc.selectedGroup.store((proc.selectedGroup.load() - 1 + kTotalGroupBanks) % kTotalGroupBanks);
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    };
    grpNextBtn.onClick = [this] {
        proc.selectedGroup.store((proc.selectedGroup.load() + 1) % kTotalGroupBanks);
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    };
    grpMuteBtn.setClickingTogglesState(true);
    grpMuteBtn.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].mute = grpMuteBtn.getToggleState(); };
    grpSoloBtn.setClickingTogglesState(true);
    grpSoloBtn.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].solo = grpSoloBtn.getToggleState(); };
    grpClearBtn.onClick = [this] { proc.clearGroup(proc.selectedGroup.load()); refreshGroupsPageFromState(); };
    grpCopyBtn.onClick  = [this] { proc.copyGroup(proc.selectedGroup.load()); };
    grpPasteBtn.onClick = [this] { proc.pasteGroup(proc.selectedGroup.load()); refreshGroupsPageFromState(); };

    selectViaMidiBtn.setToggleState(proc.selectGroupViaMidi.load(), juce::dontSendNotification);
    selectViaMidiBtn.onClick = [this] { proc.selectGroupViaMidi.store(selectViaMidiBtn.getToggleState()); };

    for (auto* c : std::initializer_list<juce::Component*>{ &grpPrevBtn, &grpNextBtn, &grpNameLabel, &grpMuteBtn, &grpSoloBtn, &grpClearBtn, &grpCopyBtn, &grpPasteBtn, &selectViaMidiBtn })
        pageGroups.addAndMakeVisible(c);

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

    grpUnityOnBtn.setToggleState(true, juce::dontSendNotification);
    grpUnityOnBtn.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].unityOn = grpUnityOnBtn.getToggleState(); };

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

    for (auto* c : std::initializer_list<juce::Component*>{ &grpFilterBtn, &grpEnvBtn, &grpCutSlider, &grpResSlider, &grpShelfSlider, &grpAttSlider, &grpRelSlider, &grpUnityOnBtn, &grpPitchSlider, &grpUnitySlider, &grpVolSlider })
        pageGroups.addAndMakeVisible(c);

    for (int i = 1; i <= 10; ++i) createNumBox.addItem("INST: " + juce::String(i), i);
    createSizeBox.addItemList({ "AUTO ROLE", "BIG ONLY", "MED ONLY", "SMALL ONLY", "HIGH ONLY", "FX ONLY", "ALL MIXED" }, 1);
    for (int i = 0; i <= 12; ++i) createPitchBox.addItem("PITCH: +/-" + juce::String(i), i + 1);
    createPanBox.addItemList({ "EVEN SPREAD", "CENTER", "WIDE STEREO", "RANDOM" }, 1);

    createNumBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createNumInstruments = createNumBox.getSelectedId(); };
    createSizeBox.onChange  = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createSizeFilter     = createSizeBox.getSelectedId() - 1; };
    createPitchBox.onChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createRandomPitch    = createPitchBox.getSelectedId() - 1; };
    createPanBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createPanMode        = createPanBox.getSelectedId() - 1; };

    createGroupDiceBtn.setToggleState(true, juce::dontSendNotification);
    createGroupDiceBtn.onClick = [this] {
        const int g = proc.selectedGroup.load();
        proc.randomizeGroup(g);
        refreshGroupsPageFromState();
        if (g < kNumDrumGroups)
            proc.triggerNoteFromUI(getGroupKeyPairs()[static_cast<size_t>(g)].leftNote, 0.88f);
        else
            proc.triggerNoteFromUI(getFXKeyDefs()[0].midiNote, 0.88f);
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &createNumBox, &createSizeBox, &createPitchBox, &createPanBox, &createGroupDiceBtn })
        pageGroups.addAndMakeVisible(c);

    // =====================================================================
    // PAGE 3: SOURCE (Custom Save Folder + Auto-Sort + Drag & Drop Explorer)
    // =====================================================================
    chooseDataFolderBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Choose Custom Data Folder (Stores Presets & Packs)", proc.getActiveDataFolder());
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.isDirectory())
                                     {
                                         proc.setCustomDataFolder(f);
                                         selectedExplorerPackIdx = proc.userPacks.empty() ? -1 : 0;
                                         refreshDataFolderLabel();
                                         refreshPackDropdowns();
                                         refreshGlobalPresetDropdown();
                                         refreshExplorerUI();
                                         refreshSlotComboChoices();
                                     }
                                 });
    };
    openDataFolderBtn.onClick = [this] { proc.openDataFolderInExplorer(); };
    dataFolderPathLabel.setFont(makeUIFont(10.5f, true));
    dataFolderPathLabel.setJustificationType(juce::Justification::centredLeft);

    for (auto* c : std::initializer_list<juce::Component*>{ &chooseDataFolderBtn, &openDataFolderBtn, &dataFolderPathLabel })
        pageSource.addAndMakeVisible(c);

    packListBox.onRowClicked = [this](int row) {
        selectedExplorerPackIdx = row;
        selectedExplorerSampleIdx = -1;
        refreshExplorerUI();
    };
    categoryListBox.onRowClicked = [this](int row) {
        selectedExplorerCatIdx = juce::jlimit(0, 4, row);
        selectedExplorerSampleIdx = -1;
        refreshExplorerUI();
    };
    sampleListBox.onRowClicked = [this](int row) {
        selectedExplorerSampleIdx = row;
        if (row >= 0 && row < static_cast<int>(currentExplorerSamples.size()))
        {
            const auto& entry = currentExplorerSamples[static_cast<size_t>(row)];
            retagSampleBox.setSelectedId(static_cast<int>(entry.size) + 1, juce::dontSendNotification);
            proc.auditionCatalogSampleFromUI(entry.id);
        }
    };

    addPackBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Add Pack Folder (Auto-Sorts WAVs by Frequency!)");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.isDirectory() && proc.addUserPackFromFolder(f))
                                     {
                                         selectedExplorerPackIdx = static_cast<int>(proc.userPacks.size()) - 1;
                                         refreshPackDropdowns();
                                         refreshExplorerUI();
                                         refreshSlotComboChoices();
                                     }
                                 });
    };
    deletePackBtn.onClick = [this] {
        if (selectedExplorerPackIdx >= 0)
        {
            proc.deleteUserPack(selectedExplorerPackIdx);
            selectedExplorerPackIdx = proc.userPacks.empty() ? -1 : 0;
            refreshPackDropdowns();
            refreshGlobalPresetDropdown();
            refreshExplorerUI();
            refreshSlotComboChoices();
        }
    };

    retagSampleBox.addItemList({ "TAG: BIG", "TAG: MEDIUM", "TAG: SMALL", "TAG: HIGH", "TAG: FX" }, 1);
    retagSampleBox.setTextWhenNothingSelected("RE-TAG SAMPLE");
    retagSampleBox.onChange = [this] {
        if (selectedExplorerSampleIdx >= 0 && selectedExplorerSampleIdx < static_cast<int>(currentExplorerSamples.size()))
        {
            const int sel = retagSampleBox.getSelectedId();
            if (sel >= 1 && sel <= 5)
            {
                proc.retagSampleCategory(currentExplorerSamples[static_cast<size_t>(selectedExplorerSampleIdx)].id,
                                         static_cast<SizeCategory>(sel - 1));
                selectedExplorerSampleIdx = -1;
                refreshExplorerUI();
                refreshSlotComboChoices();
            }
        }
    };

    rescanBtn.onClick = [this] {
        proc.rescanAllPacks();
        refreshExplorerUI();
        refreshSlotComboChoices();
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &packListBox, &categoryListBox, &sampleListBox, &addPackBtn, &deletePackBtn, &retagSampleBox, &rescanBtn })
        pageSource.addAndMakeVisible(c);

    // Creator Preset Manager
    presetNameEditor.setText("NEW PRESET", juce::dontSendNotification);
    presetNameEditor.setFont(makeUIFont(12.0f, true));
    savePresetBtn.onClick = [this] {
        if (proc.saveNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
            refreshGlobalPresetDropdown();
    };
    overwritePresetBtn.setToggleState(true, juce::dontSendNotification);
    overwritePresetBtn.onClick = [this] {
        if (proc.saveNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
            refreshGlobalPresetDropdown();
    };
    deletePresetBtn.onClick = [this] {
        if (proc.deleteNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
            refreshGlobalPresetDropdown();
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &presetNameEditor, &presetTargetPackBox, &savePresetBtn, &overwritePresetBtn, &deletePresetBtn })
        pageSource.addAndMakeVisible(c);

    // Realism Knobs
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

    // --- Floating Settings Popover ---
    const auto& themes = getEnsembleThemes();
    for (int i = 0; i < static_cast<int>(themes.size()); ++i)
        themeBox.addItem(juce::String(i + 1) + ". " + themes[static_cast<size_t>(i)].name, i + 1);
    themeBox.setSelectedId(proc.activeThemeIndex.load() + 1, juce::dontSendNotification);
    themeBox.onChange = [this] { applyTheme(themeBox.getSelectedId() - 1); };

    scale25Btn.onClick  = [this] { applyUIScale(0); };
    scale50Btn.onClick  = [this] { applyUIScale(1); };
    scale100Btn.onClick = [this] { applyUIScale(2); };

    settingsTitleLbl.setFont(makeUIFont(11.5f, true));
    settingsTitleLbl.setJustificationType(juce::Justification::centred);
    settingsThemeLbl.setFont(makeUIFont(9.5f, true));
    settingsScaleLbl.setFont(makeUIFont(9.5f, true));

    for (auto* c : std::initializer_list<juce::Component*>{ &settingsTitleLbl, &settingsThemeLbl, &themeBox, &settingsScaleLbl, &scale25Btn, &scale50Btn, &scale100Btn })
        settingsPopover.addAndMakeVisible(c);

    rootCanvas.addChildComponent(settingsPopover);

    // Initial Sync
    if (!proc.userPacks.empty()) selectedExplorerPackIdx = 0;
    refreshDataFolderLabel();
    refreshPackDropdowns();
    refreshGlobalPresetDropdown();
    refreshExplorerUI();
    refreshSlotComboChoices();
    refreshGroupsPageFromState();
    switchPage(0);
    applyTheme(proc.activeThemeIndex.load());
    applyUIScale(proc.uiScaleMode.load());

    startTimerHz(30);
}

EnsembleXAudioProcessorEditor::~EnsembleXAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

// =========================================================================
// Direct Drag & Drop Handlers (Folders or WAVs straight from Explorer / FL)
// =========================================================================

bool EnsembleXAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray&)
{
#if ENSEMBLE_CREATOR_MODE
    return true;
#else
    return false;
#endif
}

void EnsembleXAudioProcessorEditor::fileDragEnter(const juce::StringArray&, int, int)
{
    isDragHovering = true;
    repaint();
}

void EnsembleXAudioProcessorEditor::fileDragExit(const juce::StringArray&)
{
    isDragHovering = false;
    repaint();
}

void EnsembleXAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    isDragHovering = false;
    const auto targetCat = static_cast<SizeCategory>(juce::jlimit(0, 4, selectedExplorerCatIdx));
    const int added = proc.handleDroppedFilesOrFolders(files, selectedExplorerPackIdx, targetCat);
    if (added > 0)
    {
        if (selectedExplorerPackIdx < 0 && !proc.userPacks.empty())
            selectedExplorerPackIdx = static_cast<int>(proc.userPacks.size()) - 1;
        refreshPackDropdowns();
        refreshExplorerUI();
        refreshSlotComboChoices();
        switchPage(2); // Show user their auto-sorted samples immediately!
    }
    repaint();
}

void EnsembleXAudioProcessorEditor::setupKnob(juce::Slider& s, double minV, double maxV, double defV)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::setupRailSlider(juce::Slider& s, double minV, double maxV, double defV)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::switchPage(int page)
{
    if (settingsOpen) toggleSettingsPopover(false);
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

void EnsembleXAudioProcessorEditor::toggleSettingsPopover(bool show)
{
    settingsOpen = show;
    settingsGearBtn.setToggleState(show, juce::dontSendNotification);
    settingsPopover.setVisible(show);
    if (show) settingsPopover.toFront(true);
    repaint();
}

void EnsembleXAudioProcessorEditor::applyTheme(int themeIdx)
{
    themeIdx = juce::jlimit(0, 9, themeIdx);
    proc.activeThemeIndex.store(themeIdx);
    const auto& t = getEnsembleThemes()[static_cast<size_t>(themeIdx)];

    lnf.setTheme(t);
    settingsGearBtn.setTheme(t);
    settingsPopover.setTheme(t);
    keyboardStrip.setTheme(t);
    packListBox.setTheme(t);
    categoryListBox.setTheme(t);
    sampleListBox.setTheme(t);

    lnf.setColour(juce::Label::textColourId, t.ink);
    lnf.setColour(juce::TextButton::textColourOffId, t.ink);
    lnf.setColour(juce::TextButton::textColourOnId, t.isPaperSketch ? juce::Colours::white : juce::Colour(0xFF141414));
    lnf.setColour(juce::ToggleButton::textColourId, t.ink);
    lnf.setColour(juce::ComboBox::textColourId, t.ink);
    lnf.setColour(juce::PopupMenu::backgroundColourId, t.panel);
    lnf.setColour(juce::PopupMenu::textColourId, t.ink);
    lnf.setColour(juce::PopupMenu::highlightedBackgroundColourId, t.accent);
    lnf.setColour(juce::TextEditor::backgroundColourId, t.knobFill);
    lnf.setColour(juce::TextEditor::textColourId, t.ink);
    lnf.setColour(juce::TextEditor::outlineColourId, t.border);
    lnf.setColour(juce::ListBox::backgroundColourId, t.knobFill);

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

    const float factor = (scaleMode == 0) ? 0.60f : (scaleMode == 1 ? 0.80f : 1.0f);
    rootCanvas.setTransform(juce::AffineTransform::scale(factor));
    setSize(static_cast<int>(kBaseW * factor), static_cast<int>(kBaseH * factor));
}

void EnsembleXAudioProcessorEditor::refreshDataFolderLabel()
{
    dataFolderPathLabel.setText("DATA FOLDER:  " + proc.getActiveDataFolder().getFullPathName(), juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshPackDropdowns()
{
    const juce::ScopedLock sl(proc.stateLock);
    globalPackBox.clear(juce::dontSendNotification);
    presetTargetPackBox.clear(juce::dontSendNotification);

    globalPackBox.addItem("PACK: ALL", 1);
    presetTargetPackBox.addItem("ALL", 1);

    int selId = 1;
    for (int i = 0; i < static_cast<int>(proc.userPacks.size()); ++i)
    {
        const auto& name = proc.userPacks[static_cast<size_t>(i)].name;
        globalPackBox.addItem("PACK: " + name, i + 2);
        presetTargetPackBox.addItem(name, i + 2);
        if (proc.activePackName.equalsIgnoreCase(name))
            selId = i + 2;
    }
    globalPackBox.setSelectedId(selId, juce::dontSendNotification);
    presetTargetPackBox.setSelectedId(selId, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshGlobalPresetDropdown()
{
    listedPresetFiles = proc.getPresetsForActivePack();
    globalPresetBox.clear(juce::dontSendNotification);
    globalPresetBox.addItem("DEFAULT", 1);

    int selId = 1;
    for (int i = 0; i < static_cast<int>(listedPresetFiles.size()); ++i)
    {
        const auto disp = listedPresetFiles[static_cast<size_t>(i)].getFileNameWithoutExtension().toUpperCase();
        globalPresetBox.addItem(disp, i + 2);
        if (proc.currentPresetName.equalsIgnoreCase(disp))
            selId = i + 2;
    }
    globalPresetBox.setSelectedId(selId, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshExplorerUI()
{
    const juce::ScopedLock sl(proc.stateLock);

    juce::StringArray packItems;
    for (const auto& pk : proc.userPacks)
        packItems.add(pk.name);
    packListBox.setItems(packItems);

    juce::String selPackName = "ALL";
    if (selectedExplorerPackIdx >= 0 && selectedExplorerPackIdx < static_cast<int>(proc.userPacks.size()))
    {
        packListBox.selectRow(selectedExplorerPackIdx);
        selPackName = proc.userPacks[static_cast<size_t>(selectedExplorerPackIdx)].name;
    }

    juce::StringArray catItems;
    for (int c = 0; c < 5; ++c)
    {
        const auto cat = static_cast<SizeCategory>(c);
        const int cnt = proc.countSamplesInPackCategory(selPackName, cat);
        catItems.add(sizeToFolderLabel(cat) + " (" + juce::String(cnt) + ")");
    }
    categoryListBox.setItems(catItems);
    categoryListBox.selectRow(selectedExplorerCatIdx);

    currentExplorerSamples = proc.getSamplesForPackAndCategory(selPackName, static_cast<SizeCategory>(selectedExplorerCatIdx));
    juce::StringArray sampItems;
    for (const auto& e : currentExplorerSamples)
        sampItems.add(e.displayName);
    sampleListBox.setItems(sampItems);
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
    const int gIdx = juce::jlimit(0, kTotalGroupBanks - 1, proc.selectedGroup.load());
    lastSeenSelectedGroup = gIdx;

    const auto& grp = proc.groups[static_cast<size_t>(gIdx)];

    if (gIdx == kFXGroupIndex)
        grpNameLabel.setText("C7..E8  (IMPACTS / FX)", juce::dontSendNotification);
    else
    {
        const auto& pair = getGroupKeyPairs()[static_cast<size_t>(gIdx)];
        grpNameLabel.setText(juce::String(pair.label) + "  (" + pair.roleName + ")", juce::dontSendNotification);
    }

    grpMuteBtn.setToggleState(grp.mute, juce::dontSendNotification);
    grpSoloBtn.setToggleState(grp.solo, juce::dontSendNotification);

    grpFilterBtn.setToggleState(grp.filterOn, juce::dontSendNotification);
    grpEnvBtn.setToggleState(grp.envOn, juce::dontSendNotification);
    grpCutSlider.setValue(grp.cutoffHz, juce::dontSendNotification);
    grpResSlider.setValue(grp.resonance, juce::dontSendNotification);
    grpShelfSlider.setValue(grp.shelfGainDb, juce::dontSendNotification);
    grpAttSlider.setValue(grp.attackMs, juce::dontSendNotification);
    grpRelSlider.setValue(grp.releaseMs, juce::dontSendNotification);

    grpUnityOnBtn.setToggleState(grp.unityOn, juce::dontSendNotification);
    grpPitchSlider.setValue(grp.groupPitch, juce::dontSendNotification);
    grpUnitySlider.setValue(grp.unity, juce::dontSendNotification);
    grpVolSlider.setValue(grp.groupVolume, juce::dontSendNotification);

    grpMicOffSliders[0].setValue(grp.micClose, juce::dontSendNotification);
    grpMicOffSliders[1].setValue(grp.micMid,   juce::dontSendNotification);
    grpMicOffSliders[2].setValue(grp.micFar,   juce::dontSendNotification);
    grpMicOffSliders[3].setValue(grp.micRoom,  juce::dontSendNotification);

    createNumBox.setSelectedId(juce::jlimit(1, 10, grp.createNumInstruments), juce::dontSendNotification);
    createSizeBox.setSelectedId(juce::jlimit(1, 7, grp.createSizeFilter + 1), juce::dontSendNotification);
    createPitchBox.setSelectedId(juce::jlimit(1, 13, grp.createRandomPitch + 1), juce::dontSendNotification);
    createPanBox.setSelectedId(juce::jlimit(1, 4, grp.createPanMode + 1), juce::dontSendNotification);

    const auto& fxDefs = getFXKeyDefs();
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const auto& slot = grp.slots[static_cast<size_t>(s)];
        auto& row = slotRows[static_cast<size_t>(s)];

        row.numLbl.setText(gIdx == kFXGroupIndex ? fxDefs[static_cast<size_t>(s)].noteLabel : juce::String(s + 1), juce::dontSendNotification);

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

void EnsembleXAudioProcessorEditor::timerCallback()
{
    keyboardStrip.tickAnimation();

    const float cpu = proc.cpuUsagePercent.load();
    const double ramMb = static_cast<double>(proc.loadedRamBytes.load()) / (1024.0 * 1024.0);

    telemetryLabel.setText(
        "CPU " + juce::String(cpu, 1) + "%  |  RAM " + juce::String(ramMb, 1) + " MB",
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
    const float scale = (proc.uiScaleMode.load() == 0) ? 0.60f : (proc.uiScaleMode.load() == 1 ? 0.80f : 1.0f);
    g.addTransform(juce::AffineTransform::scale(scale));

    g.fillAll(t.bg);

    if (t.isPaperSketch)
    {
        g.setColour(t.border.withAlpha(0.045f));
        for (int y = 0; y < kBaseH; y += 5)
            g.drawHorizontalLine(y, 0.0f, static_cast<float>(kBaseW));
    }

    // --- Header (Height 58px) ---
    g.setColour(t.panel);
    g.fillRect(0, 0, kBaseW, 58);
    g.setColour(t.border);
    g.drawHorizontalLine(58, 0.0f, static_cast<float>(kBaseW));

    // N6 Logo Badge ONLY
    juce::Rectangle<float> badge(14.0f, 11.0f, 36.0f, 36.0f);
    g.setColour(t.ink);
    g.fillRoundedRectangle(badge, 6.0f);
    g.setColour(t.bg);
    g.setFont(makeUIFont(19.0f, true));
    g.drawText("N6", badge, juce::Justification::centred);

    // Large Bold ENSEMBLE X + snug v1.0.2
    g.setColour(t.ink);
    g.setFont(makeUIFont(26.0f, true));
    g.drawText("ENSEMBLE X", 58, 13, 162, 32, juce::Justification::centredLeft);

    g.setColour(t.accent);
    g.setFont(makeUIFont(12.0f, true));
    g.drawText("v1.0.2", 214, 24, 48, 18, juce::Justification::centredLeft);

    // --- Page-Specific Panels ---
    if (currentPage == 0)
    {
        g.setColour(t.border.withAlpha(0.16f));
        const float midY = 128.0f;
        for (int i = 0; i < 64; ++i)
        {
            const float x = 24.0f + static_cast<float>(i) * 12.0f;
            if (x > 260.0f && x < 552.0f) continue;
            const float env = std::sin(static_cast<float>(i) * 0.25f) * std::cos(static_cast<float>(i) * 0.13f);
            const float h = 8.0f + 42.0f * std::abs(env);
            g.drawLine(x, midY - h, x, midY + h, 1.3f);
        }

        juce::Rectangle<float> eqBox(14.0f, 198.0f, 248.0f, 294.0f);
        juce::Rectangle<float> micBox(272.0f, 198.0f, 268.0f, 294.0f);
        juce::Rectangle<float> revBox(550.0f, 198.0f, 248.0f, 294.0f);

        for (const auto& box : { eqBox, micBox, revBox })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 8.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 8.0f, 1.8f);
        }

        g.setColour(t.ink);
        g.setFont(makeUIFont(15.5f, true));
        g.drawText("EQ DNA",            eqBox.withHeight(32.0f),  juce::Justification::centred);
        g.drawText("VIRTUAL MIC MIXER", micBox.withHeight(32.0f), juce::Justification::centred);
        g.drawText("REVERB",            revBox.withHeight(32.0f), juce::Justification::centred);

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(10.5f, true));
        g.drawText("MIX",       24, 308, 228, 16, juce::Justification::centred);
        g.drawText("DRIVE",     24, 458,  72, 18, juce::Justification::centred);
        g.drawText("WIDTH",    102, 458,  72, 18, juce::Justification::centred);
        g.drawText("VEL > VOL",180, 458,  72, 18, juce::Justification::centred);

        const char* micNames[4] = { "CLOSE", "MID", "FAR", "ROOM" };
        for (int m = 0; m < 4; ++m)
            g.drawText(micNames[m], 286 + m * 62, 234, 54, 16, juce::Justification::centred);

        g.drawText("MIX",      560, 308, 228, 16, juce::Justification::centred);
        g.drawText("PRE DELAY",560, 458,  72, 18, juce::Justification::centred);
        g.drawText("SIZE",     638, 458,  72, 18, juce::Justification::centred);
        g.drawText("FILTER",   716, 458,  72, 18, juce::Justification::centred);
    }
    else if (currentPage == 1)
    {
        juce::Rectangle<float> rack(14.0f, 66.0f, 784.0f, 248.0f);
        g.setColour(t.panel);
        g.fillRoundedRectangle(rack, 7.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(rack, 7.0f, 1.8f);

        g.setColour(t.ink);
        g.setFont(makeUIFont(10.0f, true));
        g.drawText("10 DRUM LAYERS", 22, 70, 230, 16, juce::Justification::centredLeft);
        g.drawText("SIZE",   296, 70, 36, 16, juce::Justification::centred);
        g.drawText("M  S",   354, 70, 46, 16, juce::Justification::centred);
        g.drawText("VOLUME", 408, 70, 122, 16, juce::Justification::centred);
        g.drawText("PAN",    538, 70, 122, 16, juce::Justification::centred);
        g.drawText("TUNE",   668, 70, 122, 16, juce::Justification::centred);

        juce::Rectangle<float> midBar(14.0f, 320.0f, 784.0f, 32.0f);
        g.setColour(t.panelAlt);
        g.fillRoundedRectangle(midBar, 6.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(midBar, 6.0f, 1.5f);

        juce::Rectangle<float> bLeft(14.0f, 358.0f, 232.0f, 136.0f);
        juce::Rectangle<float> bMid(254.0f, 358.0f, 290.0f, 136.0f);
        juce::Rectangle<float> bRight(552.0f, 358.0f, 246.0f, 136.0f);
        for (const auto& box : { bLeft, bMid, bRight })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 7.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 7.0f, 1.8f);
        }

        g.setColour(t.ink);
        g.setFont(makeUIFont(11.0f, true));
        g.drawText("FILTER & ENV", bLeft.withHeight(24.0f), juce::Justification::centred);
        g.drawText("DRUM GROUP CREATOR", bRight.withHeight(24.0f), juce::Justification::centred);

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(9.0f, true));
        g.drawText("CUTOFF",  20, 424, 62, 12, juce::Justification::centred);
        g.drawText("SHELF",   98, 424, 62, 12, juce::Justification::centred);
        g.drawText("ATTACK", 174, 424, 62, 12, juce::Justification::centred);
        g.drawText("RES",     20, 480, 62, 12, juce::Justification::centred);
        g.drawText("RELEASE",174, 480, 62, 12, juce::Justification::centred);

        g.drawText("PITCH",  264, 364, 82, 14, juce::Justification::centred);
        g.drawText("UNITY",  346, 364, 72, 14, juce::Justification::centred);
        g.drawText("VOLUME", 450, 364, 82, 14, juce::Justification::centred);
        g.drawText("MIC OFFSET (CLOSE / MID / FAR / ROOM)", 260, 480, 278, 12, juce::Justification::centred);
    }
    else if (currentPage == 2)
    {
        // Top Custom Data Folder Bar
        juce::Rectangle<float> dfBar(14.0f, 66.0f, 784.0f, 40.0f);
        g.setColour(t.panelAlt);
        g.fillRoundedRectangle(dfBar, 6.0f);
        g.setColour(t.border);
        g.drawRoundedRectangle(dfBar, 6.0f, 1.6f);

        // 3-Column Auto-Sort & Drag-Drop Explorer
        juce::Rectangle<float> c1(14.0f, 114.0f, 224.0f, 238.0f);
        juce::Rectangle<float> c2(246.0f, 114.0f, 222.0f, 238.0f);
        juce::Rectangle<float> c3(476.0f, 114.0f, 322.0f, 238.0f);
        juce::Rectangle<float> pm(14.0f, 360.0f, 784.0f, 74.0f);
        juce::Rectangle<float> rl(14.0f, 442.0f, 784.0f, 146.0f);

        for (const auto& box : { c1, c2, c3, pm, rl })
        {
            g.setColour(t.panel);
            g.fillRoundedRectangle(box, 7.0f);
            g.setColour(t.border);
            g.drawRoundedRectangle(box, 7.0f, 1.8f);
        }

        g.setColour(t.ink);
        g.setFont(makeUIFont(10.5f, true));
        g.drawText("PACKS (DRAG & DROP FOLDERS)", c1.withHeight(22.0f), juce::Justification::centred);
        g.drawText("AUTO-SORTED CATEGORIES",      c2.withHeight(22.0f), juce::Justification::centred);
        g.drawText("SAMPLES (DRAG WAVs / CLICK TO PLAY)", c3.withHeight(22.0f), juce::Justification::centred);
        g.drawText("CREATOR PRESET MANAGER (SAVES TO YOUR CHOSEN DATA FOLDER)", pm.withHeight(22.0f), juce::Justification::centred);
        g.drawText("SINGLE-HIT REALISM ENGINE", rl.withHeight(22.0f), juce::Justification::centred);

        g.setColour(t.inkMuted);
        g.setFont(makeUIFont(9.5f, true));
        const char* rLabels[6] = { "FAKE RR PITCH", "FAKE RR TONE", "HUMANIZE MS", "RANDOM VOL", "START OFFSET", "VEL TO TONE" };
        for (int i = 0; i < 6; ++i)
            g.drawText(rLabels[i], 30 + i * 126, 560, 118, 16, juce::Justification::centred);
    }

    // Visual Drag & Drop Overlay Highlight!
    if (isDragHovering)
    {
        g.setColour(t.accent.withAlpha(0.18f));
        g.fillRoundedRectangle(10.0f, 62.0f, kBaseW - 20.0f, kBaseH - 72.0f, 10.0f);
        g.setColour(t.accent);
        g.drawRoundedRectangle(10.0f, 62.0f, kBaseW - 20.0f, kBaseH - 72.0f, 10.0f, 3.0f);
        g.setFont(makeUIFont(20.0f, true));
        g.drawText("DROP FOLDER OR WAV FILES TO AUTO-SORT!", 10, 260, kBaseW - 20, 40, juce::Justification::centred);
    }
}

void EnsembleXAudioProcessorEditor::resized()
{
    // --- Header ---
    tabGlobalBtn.setBounds(284, 15, 76, 28);
    tabGroupsBtn.setBounds(364, 15, 76, 28);
    tabSourceBtn.setBounds(444, 15, 76, 28);

    telemetryLabel.setBounds(530, 17, 224, 24);
    settingsGearBtn.setBounds(762, 11, 36, 36);

    // --- Settings Popover ---
    settingsPopover.setBounds(588, 54, 210, 128);
    settingsTitleLbl.setBounds(8, 6, 194, 20);
    settingsThemeLbl.setBounds(12, 28, 186, 14);
    themeBox.setBounds(12, 44, 186, 26);
    settingsScaleLbl.setBounds(12, 76, 186, 14);
    scale25Btn.setBounds(12, 92, 58, 24);
    scale50Btn.setBounds(76, 92, 58, 24);
    scale100Btn.setBounds(140, 92, 58, 24);

    // --- Pages & Keyboard ---
    pageGlobal.setBounds(0, 0, kBaseW, kBaseH);
    pageGroups.setBounds(0, 0, kBaseW, kBaseH);
    pageSource.setBounds(0, 0, kBaseW, kBaseH);
    keyboardStrip.setBounds(14, 502, 784, 88);

    // --- PAGE 1: GLOBAL ---
    globalPackBox.setBounds(316, 78, 180, 30);
    globalPresetBox.setBounds(268, 118, 276, 38);

    eqOnBtn.setBounds(26, 238, 44, 22);
    eqModeBox.setBounds(78, 236, 172, 26);
    eqMixSlider.setBounds(28, 282, 220, 24);
    driveSlider.setBounds(24, 376, 72, 78);
    widthSlider.setBounds(102, 376, 72, 78);
    velVolSlider.setBounds(180, 376, 72, 78);

    for (int m = 0; m < 4; ++m)
    {
        const int mx = 286 + m * 62;
        micFaders[static_cast<size_t>(m)].setBounds(mx + 12, 254, 30, 194);
        micMuteBtns[static_cast<size_t>(m)].setBounds(mx + 2, 456, 24, 24);
        micSoloBtns[static_cast<size_t>(m)].setBounds(mx + 28, 456, 24, 24);
    }

    revOnBtn.setBounds(562, 238, 44, 22);
    revModeBox.setBounds(614, 236, 172, 26);
    revMixSlider.setBounds(564, 282, 220, 24);
    revPreSlider.setBounds(560, 376, 72, 78);
    revSizeSlider.setBounds(638, 376, 72, 78);
    revFilterSlider.setBounds(716, 376, 72, 78);

    // --- PAGE 2: GROUPS ---
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const int ry = 88 + s * 22;
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setBounds(18, ry, 24, 20);
        r.sampleBox.setBounds(44, ry, 248, 20);
        r.sizeTag.setBounds(296, ry, 34, 20);
        r.playBtn.setBounds(333, ry, 20, 20);
        r.muteBtn.setBounds(356, ry, 20, 20);
        r.soloBtn.setBounds(379, ry, 20, 20);
        r.volSlider.setBounds(406, ry, 124, 20);
        r.panSlider.setBounds(536, ry, 124, 20);
        r.tuneSlider.setBounds(666, ry, 124, 20);
    }

    grpPrevBtn.setBounds(20, 325, 26, 22);
    grpNameLabel.setBounds(48, 325, 186, 22);
    grpNextBtn.setBounds(236, 325, 26, 22);
    grpMuteBtn.setBounds(272, 325, 26, 22);
    grpSoloBtn.setBounds(302, 325, 26, 22);
    grpClearBtn.setBounds(342, 325, 62, 22);
    grpCopyBtn.setBounds(410, 325, 62, 22);
    grpPasteBtn.setBounds(478, 325, 62, 22);
    selectViaMidiBtn.setBounds(632, 325, 158, 22);

    grpFilterBtn.setBounds(22, 362, 40, 18);
    grpEnvBtn.setBounds(196, 362, 40, 18);
    grpCutSlider.setBounds(28, 382, 46, 42);
    grpShelfSlider.setBounds(106, 382, 46, 42);
    grpAttSlider.setBounds(182, 382, 46, 42);
    grpResSlider.setBounds(28, 438, 46, 42);
    grpRelSlider.setBounds(182, 438, 46, 42);

    grpUnityOnBtn.setBounds(410, 363, 36, 16);
    grpPitchSlider.setBounds(274, 380, 62, 54);
    grpUnitySlider.setBounds(368, 380, 62, 54);
    grpVolSlider.setBounds(460, 380, 62, 54);

    for (int m = 0; m < 4; ++m)
        grpMicOffSliders[static_cast<size_t>(m)].setBounds(268 + m * 68, 438, 44, 40);

    createNumBox.setBounds(562, 384, 110, 22);
    createSizeBox.setBounds(678, 384, 110, 22);
    createPitchBox.setBounds(562, 412, 110, 22);
    createPanBox.setBounds(678, 412, 110, 22);
    createGroupDiceBtn.setBounds(562, 444, 226, 38);

    // --- PAGE 3: SOURCE ---
    chooseDataFolderBtn.setBounds(22, 72, 156, 28);
    openDataFolderBtn.setBounds(184, 72, 102, 28);
    dataFolderPathLabel.setBounds(296, 72, 492, 28);

    packListBox.setBounds(22, 138, 208, 174);
    addPackBtn.setBounds(22, 318, 114, 26);
    deletePackBtn.setBounds(142, 318, 88, 26);

    categoryListBox.setBounds(254, 138, 206, 206);

    sampleListBox.setBounds(484, 138, 306, 174);
    retagSampleBox.setBounds(484, 318, 184, 26);
    rescanBtn.setBounds(674, 318, 116, 26);

    presetNameEditor.setBounds(26, 388, 240, 32);
    presetTargetPackBox.setBounds(276, 388, 164, 32);
    savePresetBtn.setBounds(452, 388, 114, 32);
    overwritePresetBtn.setBounds(574, 388, 114, 32);
    deletePresetBtn.setBounds(696, 388, 88, 32);

    rrPitchSlider.setBounds(44, 474, 86, 82);
    rrToneSlider.setBounds(170, 474, 86, 82);
    humanMsSlider.setBounds(296, 474, 86, 82);
    randVolSlider.setBounds(422, 474, 86, 82);
    startOffSlider.setBounds(548, 474, 86, 82);
    velToneSlider.setBounds(674, 474, 86, 82);
}
