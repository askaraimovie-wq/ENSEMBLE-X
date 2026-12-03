#include "PluginEditor.h"
#include <initializer_list>

using namespace EnsembleX;

// =========================================================================
// Multi-Style LookAndFeel (10 Classic-to-Modern Themes + WIDTH Center-Out)
// =========================================================================

void EnsembleLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.40f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isCenterOut = static_cast<bool>(slider.getProperties().getWithDefault("centerOut", false));

    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(theme.sliderTrack);
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    if (isCenterOut)
    {
        const float midAngle = 0.5f * (rotaryStartAngle + rotaryEndAngle);
        const float spread = sliderPos * 0.5f * (rotaryEndAngle - rotaryStartAngle);
        if (spread > 0.02f)
            valArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, midAngle - spread, midAngle + spread, true);
    }
    else
    {
        valArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, rotaryStartAngle, angle, true);
    }

    if (theme.style == ThemeVisualStyle::NeonCyber)
    {
        g.setColour(theme.accent.withAlpha(0.30f));
        g.strokePath(valArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(theme.accent);
    g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (theme.style == ThemeVisualStyle::ClassicHardware)
    {
        juce::ColourGradient grad(theme.knobFill.brighter(0.25f), cx - radius * 0.6f, cy - radius * 0.6f,
                                  theme.knobFill.darker(0.35f), cx + radius * 0.7f, cy + radius * 0.7f, false);
        g.setGradientFill(grad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.border);
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.8f);
        g.setColour(juce::Colours::white.withAlpha(0.18f));
        g.drawEllipse(cx - radius + 2.0f, cy - radius + 2.0f, (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f, 1.0f);
    }
    else if (theme.style == ThemeVisualStyle::ModernFlat || theme.style == ThemeVisualStyle::NeonCyber)
    {
        g.setColour(theme.knobFill);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.style == ThemeVisualStyle::NeonCyber ? theme.accent.withAlpha(0.75f) : theme.border);
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);
    }
    else
    {
        g.setColour(theme.border.withAlpha(0.14f));
        g.fillEllipse(cx - radius + 1.2f, cy - radius + 1.8f, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.knobFill);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.border);
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.8f);
    }

    juce::Path pointer;
    pointer.startNewSubPath(cx, cy - radius * 0.18f);
    pointer.lineTo(cx, cy - radius * 0.86f);
    const juce::Colour ptrCol = (theme.style == ThemeVisualStyle::ClassicHardware && !theme.isLightBg && theme.knobFill.getBrightness() > 0.6f)
                                    ? juce::Colour(0xFF1A1A1A)
                                    : (theme.style == ThemeVisualStyle::NeonCyber ? theme.accent : theme.ink);
    g.setColour(ptrCol);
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
        g.setColour(theme.border.withAlpha(0.32f));
        for (int i = 0; i <= 8; ++i)
        {
            const float ty = bounds.getY() + 8.0f + static_cast<float>(i) * (bounds.getHeight() - 16.0f) / 8.0f;
            g.drawHorizontalLine(static_cast<int>(ty), cx - 10.0f, cx - 5.5f);
            g.drawHorizontalLine(static_cast<int>(ty), cx + 5.5f, cx + 10.0f);
        }

        g.setColour(theme.sliderTrack);
        g.fillRoundedRectangle(cx - 2.5f, bounds.getY() + 5.0f, 5.0f, bounds.getHeight() - 10.0f, 2.5f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(cx - 2.5f, bounds.getY() + 5.0f, 5.0f, bounds.getHeight() - 10.0f, 2.5f, 1.0f);

        juce::Rectangle<float> cap(cx - 10.0f, sliderPos - 7.0f, 20.0f, 14.0f);
        g.setColour(theme.knobFill);
        g.fillRoundedRectangle(cap, theme.style == ThemeVisualStyle::ModernFlat ? 4.0f : 2.5f);
        g.setColour(theme.style == ThemeVisualStyle::NeonCyber ? theme.accent : theme.border);
        g.drawRoundedRectangle(cap, theme.style == ThemeVisualStyle::ModernFlat ? 4.0f : 2.5f, 1.6f);
        g.setColour(theme.accent);
        g.drawLine(cap.getX() + 3.0f, cap.getCentreY(), cap.getRight() - 3.0f, cap.getCentreY(), 1.8f);
    }
    else
    {
        const float cy = bounds.getCentreY();
        const float railX = bounds.getX() + 4.0f;
        const float railW = std::max(8.0f, bounds.getWidth() - 8.0f);
        const float clampedPos = juce::jlimit(railX, railX + railW, sliderPos);

        g.setColour(theme.sliderTrack);
        g.fillRoundedRectangle(railX, cy - 2.5f, railW, 5.0f, 2.5f);
        g.setColour(theme.border.withAlpha(0.75f));
        g.drawRoundedRectangle(railX, cy - 2.5f, railW, 5.0f, 2.5f, 1.0f);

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

        juce::Rectangle<float> thumb(clampedPos - 4.5f, cy - 5.5f, 9.0f, 11.0f);
        g.setColour(theme.knobFill);
        g.fillRoundedRectangle(thumb, 2.5f);
        g.setColour(theme.border);
        g.drawRoundedRectangle(thumb, 2.5f, 1.4f);
    }
}

void EnsembleLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto b = button.getLocalBounds().toFloat().reduced(0.8f);
    const bool toggled = button.getToggleState();
    const float rad = (theme.style == ThemeVisualStyle::ModernFlat || theme.style == ThemeVisualStyle::NeonCyber) ? 6.0f : 3.5f;

    juce::Colour fill = toggled ? theme.accent : theme.panelAlt;
    if (isDown) fill = fill.darker(0.14f);
    else if (isHighlighted) fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, rad);
    g.setColour((theme.style == ThemeVisualStyle::NeonCyber && toggled) ? theme.accent.brighter(0.3f) : theme.border);
    g.drawRoundedRectangle(b, rad, theme.style == ThemeVisualStyle::ModernFlat ? 1.2f : 1.5f);
}

void EnsembleLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox&)
{
    auto b = juce::Rectangle<float>(0.8f, 0.8f, static_cast<float>(width) - 1.6f, static_cast<float>(height) - 1.6f);
    const float rad = (theme.style == ThemeVisualStyle::ModernFlat) ? 6.0f : 4.0f;
    g.setColour(theme.knobFill);
    g.fillRoundedRectangle(b, rad);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, rad, 1.4f);

    const float cx = static_cast<float>(width) - 12.0f;
    const float cy = static_cast<float>(height) * 0.5f - 2.0f;
    juce::Path chevron;
    chevron.startNewSubPath(cx - 3.5f, cy);
    chevron.lineTo(cx, cy + 4.0f);
    chevron.lineTo(cx + 3.5f, cy);
    const juce::Colour arrCol = (theme.style == ThemeVisualStyle::ClassicHardware && theme.knobFill.getBrightness() > 0.6f)
                                    ? juce::Colour(0xFF1A1A1A) : theme.ink;
    g.setColour(arrCol);
    g.strokePath(chevron, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void EnsembleLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                           bool isHovered, bool)
{
    const bool on = button.getToggleState();
    auto area = button.getLocalBounds().toFloat();
    const float pillH = std::min(16.0f, area.getHeight() - 2.0f);
    const float pillW = pillH * 1.90f;
    juce::Rectangle<float> pill(area.getX() + 1.0f, area.getCentreY() - pillH * 0.5f, pillW, pillH);

    juce::Colour trackCol = on ? theme.accent : theme.sliderTrack;
    if (isHovered) trackCol = trackCol.brighter(0.08f);

    g.setColour(trackCol);
    g.fillRoundedRectangle(pill, pillH * 0.5f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(pill, pillH * 0.5f, 1.4f);

    const float d = pillH - 4.0f;
    const float thumbX = on ? (pill.getRight() - d - 2.0f) : (pill.getX() + 2.0f);
    const float thumbY = pill.getCentreY() - d * 0.5f;
    g.setColour(theme.knobFill);
    g.fillEllipse(thumbX, thumbY, d, d);
    g.setColour(theme.border);
    g.drawEllipse(thumbX, thumbY, d, d, 1.2f);

    const auto text = button.getButtonText();
    if (text.isNotEmpty())
    {
        g.setColour(theme.ink);
        g.setFont(makeUIFont(9.5f, true));
        g.drawText(text, area.withTrimmedLeft(pillW + 4.0f), juce::Justification::centredLeft);
    }
}

// =========================================================================
// VectorIconButton
// =========================================================================

void VectorIconButton::paintButton(juce::Graphics& g, bool isHovered, bool isDown)
{
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    const bool on = getToggleState();

    if (iconType == IconType::SmallDot)
    {
        const float d = std::min(b.getWidth(), b.getHeight()) - 2.0f;
        juce::Rectangle<float> c(b.getCentreX() - d * 0.5f, b.getCentreY() - d * 0.5f, d, d);
        g.setColour(on ? theme.accent : theme.sliderTrack);
        g.fillEllipse(c);
        g.setColour(theme.border);
        g.drawEllipse(c, 1.4f);
        return;
    }

    if (iconType == IconType::Globe)
    {
        const float d = std::min(b.getWidth(), b.getHeight()) - 2.0f;
        const float cx = b.getCentreX(), cy = b.getCentreY(), r = d * 0.5f;
        g.setColour(on ? theme.accent : theme.panelAlt);
        g.fillEllipse(cx - r, cy - r, d, d);
        g.setColour(on ? (theme.isLightBg ? juce::Colours::white : juce::Colour(0xFF141414)) : theme.ink);
        g.drawEllipse(cx - r, cy - r, d, d, 1.3f);
        g.drawEllipse(cx - r * 0.48f, cy - r, d * 0.48f, d, 1.0f);
        g.drawLine(cx - r, cy, cx + r, cy, 1.0f);
        return;
    }

    juce::Colour fill = on ? theme.accent : theme.panelAlt;
    if (isDown) fill = fill.darker(0.15f);
    else if (isHovered) fill = fill.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(b, 4.5f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 4.5f, 1.5f);

    const juce::Colour fg = on ? (theme.isLightBg ? juce::Colours::white : juce::Colour(0xFF141414)) : theme.ink;
    g.setColour(fg);

    const float cx = b.getCentreX(), cy = b.getCentreY();
    if (iconType == IconType::Gear)
    {
        const float rOuter = std::min(b.getWidth(), b.getHeight()) * 0.34f;
        const float rInner = rOuter * 0.72f;
        const float rHole  = rOuter * 0.35f;
        juce::Path gear;
        for (int i = 0; i < 8; ++i)
        {
            const float a0 = (static_cast<float>(i) / 8.0f) * juce::MathConstants<float>::twoPi;
            if (i == 0) gear.startNewSubPath(cx + std::cos(a0) * rInner, cy + std::sin(a0) * rInner);
            else        gear.lineTo(cx + std::cos(a0) * rInner, cy + std::sin(a0) * rInner);
            gear.lineTo(cx + std::cos(a0 + 0.22f) * rOuter, cy + std::sin(a0 + 0.22f) * rOuter);
            gear.lineTo(cx + std::cos(a0 + 0.42f) * rOuter, cy + std::sin(a0 + 0.42f) * rOuter);
            gear.lineTo(cx + std::cos(a0 + 0.62f) * rInner, cy + std::sin(a0 + 0.62f) * rInner);
        }
        gear.closeSubPath();
        g.strokePath(gear, juce::PathStrokeType(1.6f));
        g.drawEllipse(cx - rHole, cy - rHole, rHole * 2.0f, rHole * 2.0f, 1.5f);
    }
    else if (iconType == IconType::EqWave)
    {
        const float w = b.getWidth() * 0.68f;
        const float x0 = cx - w * 0.5f;
        g.drawLine(x0, cy, x0 + w, cy, 1.0f);
        juce::Path wave;
        wave.startNewSubPath(x0, cy);
        wave.cubicTo(x0 + w * 0.25f, cy - 9.0f, x0 + w * 0.45f, cy - 9.0f, cx, cy);
        wave.cubicTo(x0 + w * 0.60f, cy + 9.0f, x0 + w * 0.80f, cy + 9.0f, x0 + w, cy);
        g.strokePath(wave, juce::PathStrokeType(1.8f));
    }
    else if (iconType == IconType::MiniPiano)
    {
        auto r = b.reduced(4.5f, 5.5f);
        g.drawRect(r, 1.3f);
        const float kw = r.getWidth() / 5.0f;
        for (int i = 1; i < 5; ++i)
            g.drawLine(r.getX() + i * kw, r.getY(), r.getX() + i * kw, r.getBottom(), 1.1f);
        for (int i : { 1, 2, 4 })
            g.fillRect(r.getX() + i * kw - kw * 0.28f, r.getY(), kw * 0.56f, r.getHeight() * 0.58f);
    }
    else if (iconType == IconType::Dice)
    {
        const float s = std::min(b.getWidth(), b.getHeight()) * 0.26f;
        const float dr = 1.6f;
        g.fillEllipse(cx - s - dr, cy - s - dr, dr * 2.0f, dr * 2.0f);
        g.fillEllipse(cx + s - dr, cy - s - dr, dr * 2.0f, dr * 2.0f);
        g.fillEllipse(cx - dr,     cy - dr,     dr * 2.0f, dr * 2.0f);
        g.fillEllipse(cx - s - dr, cy + s - dr, dr * 2.0f, dr * 2.0f);
        g.fillEllipse(cx + s - dr, cy + s - dr, dr * 2.0f, dr * 2.0f);
    }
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

    const int startNote = 48, endNote = 100;
    auto isBlackNote = [](int note) -> bool {
        const int n = note % 12;
        return (n == 1 || n == 3 || n == 6 || n == 8 || n == 10);
    };

    const auto& pairs = getGroupKeyPairs();
    const auto& fxDefs = getFXKeyDefs();

    auto lookupNote = [&](int note, KeyInfo& ki) {
        ki.note = note; ki.groupIdx = -1; ki.fxIdx = -1; ki.isRight = false; ki.baseCol = juce::Colours::white;
        if (note == 48) ki.octaveTag = "C4";
        else if (note == 60) ki.octaveTag = "C5";
        else if (note == 72) ki.octaveTag = "C6";
        else if (note == 84) ki.octaveTag = "C7";

        for (int g = 0; g < kNumDrumGroups; ++g)
        {
            if (pairs[static_cast<size_t>(g)].leftNote == note)
            { ki.groupIdx = g; ki.isRight = false; ki.baseCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB); return; }
            if (pairs[static_cast<size_t>(g)].rightNote == note)
            { ki.groupIdx = g; ki.isRight = true; ki.baseCol = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB); return; }
        }
        for (int f = 0; f < kNumFXKeys; ++f)
        {
            if (fxDefs[static_cast<size_t>(f)].midiNote == note)
            { ki.groupIdx = kFXGroupIndex; ki.fxIdx = f; ki.baseCol = juce::Colour(0xFFD64B4B); return; }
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
        KeyInfo ki; ki.isBlack = false; lookupNote(n, ki);
        ki.rect = juce::Rectangle<float>(b.getX() + static_cast<float>(whiteIdx) * whiteW, keyTop, whiteW, keyH);
        keys.push_back(ki);
        ++whiteIdx;
    }

    whiteIdx = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (!isBlackNote(n)) { ++whiteIdx; continue; }
        KeyInfo ki; ki.isBlack = true; lookupNote(n, ki);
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
        if (isDown || pulse > 0.5f) d = 1.0f;
        else if (d > 0.005f)        d *= 0.72f;
        else                        d = 0.0f;
        if (std::abs(d - prev) > 0.002f) needsRepaint = true;
    }
    if (needsRepaint) repaint();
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
    g.drawText("DRUM ENSEMBLE (FL C4 - C6 | A# & B EMPTY)", b.getX() + 6.0f, b.getY(), splitX - b.getX() - 8.0f, 14.0f, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xFFC94444));
    g.drawText("IMPACTS / FX (10 RED KEYS)", splitX + 4.0f, b.getY(), b.getRight() - splitX - 6.0f, 14.0f, juce::Justification::centred);

    for (const auto& k : keys)
    {
        if (k.isBlack) continue;
        const float press = animDepth[static_cast<size_t>(k.note)];
        const bool selected = (k.groupIdx >= 0 && k.groupIdx == selGrp);
        const bool unloaded = (k.groupIdx >= 0 && proc.groups[static_cast<size_t>(k.groupIdx)].unloadedFromRam);

        juce::Colour fill = (k.groupIdx >= 0)
                                ? k.baseCol.withAlpha(unloaded ? 0.16f : (selected ? 0.85f : 0.62f))
                                : (theme.isLightBg ? theme.knobFill : juce::Colour(0xFFE8E8E6));
        if (press > 0.01f)
            fill = fill.interpolatedWith(k.groupIdx >= 0 ? k.baseCol.darker(0.32f) : theme.accent, press);

        auto r = k.rect;
        const float yShift = press * 3.0f;
        g.setColour(fill);
        g.fillRect(r.withTrimmedTop(yShift));

        if (press > 0.02f)
        {
            g.setColour(juce::Colours::black.withAlpha(0.35f * press));
            g.fillRect(r.getX(), r.getY(), r.getWidth(), 3.0f + yShift * 1.4f);
            g.setColour(juce::Colours::white.withAlpha(0.50f * press));
            g.fillRect(r.getX() + 2.0f, r.getBottom() - 4.0f, r.getWidth() - 4.0f, 3.0f);
        }

        g.setColour(theme.border);
        g.drawRect(r, selected ? 1.8f : 1.0f);

        if (k.octaveTag.isNotEmpty())
        {
            g.setColour(juce::Colour(0xFF1A1A1A));
            g.setFont(makeUIFont(8.5f, true));
            g.drawText(k.octaveTag, r.withTrimmedTop(r.getHeight() - 13.0f + yShift * 0.5f), juce::Justification::centred);
        }
    }

    for (const auto& k : keys)
    {
        if (!k.isBlack) continue;
        const float press = animDepth[static_cast<size_t>(k.note)];
        const bool selected = (k.groupIdx >= 0 && k.groupIdx == selGrp);
        const bool unloaded = (k.groupIdx >= 0 && proc.groups[static_cast<size_t>(k.groupIdx)].unloadedFromRam);

        juce::Colour fill = (k.groupIdx >= 0)
                                ? k.baseCol.darker(unloaded ? 0.7f : (selected ? 0.08f : 0.35f))
                                : juce::Colour(0xFF1F1D1B);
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
            if (k.rect.contains(pt)) { outGroup = k.groupIdx; return k.note; }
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
        if (grp >= 0) { proc.selectedGroup.store(grp); if (onGroupSelected) onGroupSelected(grp); }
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
        if (mouseHeldNote >= 0) proc.releaseNoteFromUI(mouseHeldNote);
        mouseHeldNote = note;
        if (grp >= 0) { proc.selectedGroup.store(grp); if (onGroupSelected) onGroupSelected(grp); }
        proc.triggerNoteFromUI(note, 0.90f);
        animDepth[static_cast<size_t>(note)] = 1.0f;
        repaint();
    }
}

void AnimatedEnsembleKeyboard::mouseUp(const juce::MouseEvent&)
{
    if (mouseHeldNote >= 0) { proc.releaseNoteFromUI(mouseHeldNote); mouseHeldNote = -1; }
}

// =========================================================================
// LoadUnloadPianoCard
// =========================================================================

LoadUnloadPianoCard::LoadUnloadPianoCard(EnsembleXAudioProcessor& p) : proc(p)
{
    rebuildLayout();
}

void LoadUnloadPianoCard::rebuildLayout()
{
    miniKeys.clear();
    auto area = getLocalBounds().toFloat().reduced(10.0f, 6.0f);
    area.removeFromBottom(16.0f);
    if (area.isEmpty()) return;

    const int startNote = 48, endNote = 100;
    auto isBlackNote = [](int n) { int m = n % 12; return (m == 1 || m == 3 || m == 6 || m == 8 || m == 10); };
    const auto& pairs = getGroupKeyPairs();
    const auto& fxDefs = getFXKeyDefs();

    auto findGrp = [&](int note, juce::Colour& col) -> int {
        for (int g = 0; g < kNumDrumGroups; ++g)
            if (pairs[static_cast<size_t>(g)].leftNote == note || pairs[static_cast<size_t>(g)].rightNote == note)
            { col = juce::Colour(pairs[static_cast<size_t>(g)].keyColourARGB); return g; }
        for (int f = 0; f < kNumFXKeys; ++f)
            if (fxDefs[static_cast<size_t>(f)].midiNote == note)
            { col = juce::Colour(0xFFD64B4B); return kFXGroupIndex; }
        col = juce::Colours::white;
        return -1;
    };

    int totalWhite = 0;
    for (int n = startNote; n <= endNote; ++n) if (!isBlackNote(n)) ++totalWhite;
    const float ww = area.getWidth() / static_cast<float>(std::max(1, totalWhite));

    int wi = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (isBlackNote(n)) continue;
        juce::Colour c; int g = findGrp(n, c);
        miniKeys.push_back({ g, false, juce::Rectangle<float>(area.getX() + wi * ww, area.getY(), ww, area.getHeight()), c });
        ++wi;
    }
    wi = 0;
    for (int n = startNote; n <= endNote; ++n)
    {
        if (!isBlackNote(n)) { ++wi; continue; }
        juce::Colour c; int g = findGrp(n, c);
        miniKeys.push_back({ g, true, juce::Rectangle<float>(area.getX() + (wi - 0.30f) * ww, area.getY(), ww * 0.60f, area.getHeight() * 0.58f), c });
    }
}

void LoadUnloadPianoCard::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(theme.panel);
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 6.0f, 1.6f);

    for (const auto& k : miniKeys)
    {
        if (k.isBlack) continue;
        const bool unld = (k.groupIdx >= 0 && proc.groups[static_cast<size_t>(k.groupIdx)].unloadedFromRam);
        g.setColour(k.groupIdx >= 0 ? k.col.withAlpha(unld ? 0.14f : 0.78f) : theme.knobFill);
        g.fillRect(k.rect);
        g.setColour(theme.border.withAlpha(0.7f));
        g.drawRect(k.rect, 0.9f);
    }
    for (const auto& k : miniKeys)
    {
        if (!k.isBlack) continue;
        const bool unld = (k.groupIdx >= 0 && proc.groups[static_cast<size_t>(k.groupIdx)].unloadedFromRam);
        g.setColour(k.groupIdx >= 0 ? k.col.darker(unld ? 0.75f : 0.2f) : juce::Colour(0xFF282828));
        g.fillRect(k.rect);
        g.setColour(theme.border);
        g.drawRect(k.rect, 0.8f);
    }

    g.setColour(theme.ink);
    g.setFont(makeUIFont(9.5f, true));
    g.drawText("CLICK A KEY TO LOAD/UNLOAD SAMPLES FOR THAT GROUP", b.withTrimmedTop(b.getHeight() - 18.0f), juce::Justification::centred);
}

void LoadUnloadPianoCard::mouseDown(const juce::MouseEvent& e)
{
    for (int pass = 0; pass < 2; ++pass)
    {
        const bool wantBlack = (pass == 0);
        for (const auto& k : miniKeys)
        {
            if (k.isBlack != wantBlack) continue;
            if (k.rect.contains(e.position) && k.groupIdx >= 0)
            {
                proc.toggleGroupRamLoaded(k.groupIdx);
                repaint();
                if (onRamStateChanged) onRamStateChanged();
                return;
            }
        }
    }
}

// =========================================================================
// FullEqualizerPanel (6-Band Parametric Equalizer + Output Gain + Clip LED)
// =========================================================================

FullEqualizerPanel::FullEqualizerPanel(EnsembleXAudioProcessor& p) : proc(p)
{
    eqEnableBtn.onClick = [this] {
        proc.masterEQ.enabled = eqEnableBtn.getToggleState();
        proc.masterEqDirty.store(true);
        if (onQuickBandsChanged) onQuickBandsChanged();
    };
    addAndMakeVisible(eqEnableBtn);

    initKnob(hpCut,   20.0,   2000.0,   24.0,  200.0);
    initKnob(hpRes,    0.5,      4.0,  0.707);
    initKnob(lowFreq, 30.0,    400.0,   90.0,  110.0);
    initKnob(lowGain,-12.0,     12.0,    0.0);
    initKnob(lmFreq, 120.0,   1800.0,  480.0,  500.0);
    initKnob(lmBW,     0.4,      5.0,    1.1);
    initKnob(lmGain, -12.0,     12.0,    0.0);
    initKnob(hmFreq, 800.0,   6500.0, 2400.0, 2200.0);
    initKnob(hmBW,     0.4,      5.0,    1.2);
    initKnob(hmGain, -12.0,     12.0,    0.0);
    initKnob(hiFreq,2500.0,  16000.0, 6500.0, 6000.0);
    initKnob(hiGain, -12.0,     12.0,    0.0);
    initKnob(lpCut, 1200.0,  20000.0,19500.0, 6000.0);
    initKnob(lpRes,    0.5,      4.0,  0.707);
    initKnob(outGain,  0.0,      2.0,    1.0);

    auto bind = [this](juce::Slider& s, float& target, bool notifyQuick) {
        s.onValueChange = [this, &s, &target, notifyQuick] {
            target = static_cast<float>(s.getValue());
            proc.masterEqDirty.store(true);
            if (notifyQuick && onQuickBandsChanged) onQuickBandsChanged();
        };
    };

    bind(hpCut,   proc.masterEQ.hpCutoffHz, false);
    bind(hpRes,   proc.masterEQ.hpRes, false);
    bind(lowFreq, proc.masterEQ.lowFreqHz, false);
    bind(lowGain, proc.masterEQ.lowGainDb, true);
    bind(lmFreq,  proc.masterEQ.lowMidFreqHz, false);
    bind(lmBW,    proc.masterEQ.lowMidQ, false);
    bind(lmGain,  proc.masterEQ.lowMidGainDb, true);
    bind(hmFreq,  proc.masterEQ.highMidFreqHz, false);
    bind(hmBW,    proc.masterEQ.highMidQ, false);
    bind(hmGain,  proc.masterEQ.highMidGainDb, false);
    bind(hiFreq,  proc.masterEQ.highFreqHz, false);
    bind(hiGain,  proc.masterEQ.highGainDb, true);
    bind(lpCut,   proc.masterEQ.lpCutoffHz, false);
    bind(lpRes,   proc.masterEQ.lpRes, false);
    bind(outGain, proc.masterEQ.outputGain, false);

    hpPoleBtn.onClick = [this] {
        proc.masterEQ.hpPole = (proc.masterEQ.hpPole + 1) % 3;
        static const char* pTxt[3] = { "1", "2", "4" };
        hpPoleBtn.setButtonText(pTxt[proc.masterEQ.hpPole]);
        proc.masterEqDirty.store(true);
    };
    lpPoleBtn.onClick = [this] {
        proc.masterEQ.lpPole = (proc.masterEQ.lpPole + 1) % 3;
        static const char* pTxt[3] = { "1", "2", "4" };
        lpPoleBtn.setButtonText(pTxt[proc.masterEQ.lpPole]);
        proc.masterEqDirty.store(true);
    };
    lowShapeBtn.onClick = [this] {
        proc.masterEQ.lowIsPeak = !proc.masterEQ.lowIsPeak;
        lowShapeBtn.setButtonText(proc.masterEQ.lowIsPeak ? "PEAK" : "SHF");
        proc.masterEqDirty.store(true);
    };
    hiShapeBtn.onClick = [this] {
        proc.masterEQ.highIsPeak = !proc.masterEQ.highIsPeak;
        hiShapeBtn.setButtonText(proc.masterEQ.highIsPeak ? "PEAK" : "SHF");
        proc.masterEqDirty.store(true);
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &hpPoleBtn, &lowShapeBtn, &hiShapeBtn, &lpPoleBtn })
        addAndMakeVisible(c);

    syncFromProcessor();
}

void FullEqualizerPanel::initKnob(juce::Slider& s, double mn, double mx, double defV, double skewMid)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(mn, mx, 0.001);
    if (skewMid > mn && skewMid < mx) s.setSkewFactorFromMidPoint(skewMid);
    s.setValue(defV, juce::dontSendNotification);
    s.setDoubleClickReturnValue(true, defV);
    addAndMakeVisible(s);
}

void FullEqualizerPanel::syncFromProcessor()
{
    eqEnableBtn.setToggleState(proc.masterEQ.enabled, juce::dontSendNotification);
    hpCut.setValue(proc.masterEQ.hpCutoffHz, juce::dontSendNotification);
    hpRes.setValue(proc.masterEQ.hpRes, juce::dontSendNotification);
    lowFreq.setValue(proc.masterEQ.lowFreqHz, juce::dontSendNotification);
    lowGain.setValue(proc.masterEQ.lowGainDb, juce::dontSendNotification);
    lmFreq.setValue(proc.masterEQ.lowMidFreqHz, juce::dontSendNotification);
    lmBW.setValue(proc.masterEQ.lowMidQ, juce::dontSendNotification);
    lmGain.setValue(proc.masterEQ.lowMidGainDb, juce::dontSendNotification);
    hmFreq.setValue(proc.masterEQ.highMidFreqHz, juce::dontSendNotification);
    hmBW.setValue(proc.masterEQ.highMidQ, juce::dontSendNotification);
    hmGain.setValue(proc.masterEQ.highMidGainDb, juce::dontSendNotification);
    hiFreq.setValue(proc.masterEQ.highFreqHz, juce::dontSendNotification);
    hiGain.setValue(proc.masterEQ.highGainDb, juce::dontSendNotification);
    lpCut.setValue(proc.masterEQ.lpCutoffHz, juce::dontSendNotification);
    lpRes.setValue(proc.masterEQ.lpRes, juce::dontSendNotification);
    outGain.setValue(proc.masterEQ.outputGain, juce::dontSendNotification);

    static const char* pTxt[3] = { "1", "2", "4" };
    hpPoleBtn.setButtonText(pTxt[juce::jlimit(0, 2, proc.masterEQ.hpPole)]);
    lpPoleBtn.setButtonText(pTxt[juce::jlimit(0, 2, proc.masterEQ.lpPole)]);
    lowShapeBtn.setButtonText(proc.masterEQ.lowIsPeak ? "PEAK" : "SHF");
    hiShapeBtn.setButtonText(proc.masterEQ.highIsPeak ? "PEAK" : "SHF");
}

void FullEqualizerPanel::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(theme.panel);
    g.fillRoundedRectangle(b, 8.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(b, 8.0f, 1.8f);

    g.setColour(theme.ink);
    g.setFont(makeUIFont(15.0f, true));
    g.drawText("EQUALIZER", 0, 8, getWidth(), 24, juce::Justification::centred);

    const char* colTitles[7] = { "HIGH PASS", "LOW", "LOW - MID", "HIGH - MID", "HIGH", "LOW PASS", "OUTPUT" };
    const int colW = getWidth() / 7;
    g.setFont(makeUIFont(10.5f, true));

    for (int i = 0; i < 7; ++i)
    {
        const int cx = i * colW;
        if (i > 0)
        {
            g.setColour(theme.border.withAlpha(0.28f));
            g.drawVerticalLine(cx, 44.0f, static_cast<float>(getHeight()) - 14.0f);
        }
        g.setColour(theme.ink);
        g.drawText(colTitles[i], cx, 42, colW, 18, juce::Justification::centred);
    }

    g.setColour(theme.inkMuted);
    g.setFont(makeUIFont(9.0f, true));
    g.drawText("CUTOFF",    0 * colW, 130, colW, 14, juce::Justification::centred);
    g.drawText("RESONANCE", 0 * colW, 254, colW, 14, juce::Justification::centred);
    g.drawText("FREQ",      1 * colW, 130, colW, 14, juce::Justification::centred);
    g.drawText("GAIN",      1 * colW, 254, colW, 14, juce::Justification::centred);
    g.drawText("FREQ",      2 * colW + 14, 130, colW - 14, 14, juce::Justification::centred);
    g.drawText("BW",        2 * colW + 4,  198, 42, 14, juce::Justification::centred);
    g.drawText("GAIN",      2 * colW + 14, 254, colW - 14, 14, juce::Justification::centred);
    g.drawText("FREQ",      3 * colW + 14, 130, colW - 14, 14, juce::Justification::centred);
    g.drawText("BW",        3 * colW + 4,  198, 42, 14, juce::Justification::centred);
    g.drawText("GAIN",      3 * colW + 14, 254, colW - 14, 14, juce::Justification::centred);
    g.drawText("FREQ",      4 * colW, 130, colW, 14, juce::Justification::centred);
    g.drawText("GAIN",      4 * colW, 254, colW, 14, juce::Justification::centred);
    g.drawText("CUTOFF",    5 * colW, 130, colW, 14, juce::Justification::centred);
    g.drawText("RESONANCE", 5 * colW, 254, colW, 14, juce::Justification::centred);
    g.drawText("GAIN",      6 * colW, 212, colW, 16, juce::Justification::centred);

    const float clip = proc.outputClipLevel.load();
    const float ledX = static_cast<float>(6 * colW + colW / 2 - 28);
    const float ledY = 236.0f;
    g.setColour(clip > 0.2f ? juce::Colour(0xFFE03333) : theme.sliderTrack);
    g.fillEllipse(ledX, ledY, 10.0f, 10.0f);
    g.setColour(theme.border);
    g.drawEllipse(ledX, ledY, 10.0f, 10.0f, 1.1f);
    g.setColour(theme.inkMuted);
    g.drawText("CLIP", static_cast<int>(ledX + 14), static_cast<int>(ledY - 2), 40, 14, juce::Justification::centredLeft);
}

void FullEqualizerPanel::resized()
{
    const int colW = getWidth() / 7;
    eqEnableBtn.setBounds(getWidth() / 2 + 54, 11, 40, 18);

    auto place = [&](juce::Component& c, int col, int y, int sz, int xOff = 0) {
        c.setBounds(col * colW + (colW - sz) / 2 + xOff, y, sz, sz);
    };

    place(hpCut,   0, 68, 60); hpPoleBtn.setBounds(0 * colW + (colW - 38) / 2, 152, 38, 22); place(hpRes, 0, 190, 60);
    place(lowFreq, 1, 68, 60); lowShapeBtn.setBounds(1 * colW + (colW - 44) / 2, 152, 44, 22); place(lowGain, 1, 190, 60);
    place(lmFreq,  2, 68, 56, 12); lmBW.setBounds(2 * colW + 4, 148, 46, 46); place(lmGain, 2, 190, 56, 12);
    place(hmFreq,  3, 68, 56, 12); hmBW.setBounds(3 * colW + 4, 148, 46, 46); place(hmGain, 3, 190, 56, 12);
    place(hiFreq,  4, 68, 60); hiShapeBtn.setBounds(4 * colW + (colW - 44) / 2, 152, 44, 22); place(hiGain, 4, 190, 60);
    place(lpCut,   5, 68, 60); lpPoleBtn.setBounds(5 * colW + (colW - 38) / 2, 152, 38, 22); place(lpRes, 5, 190, 60);
    place(outGain, 6, 112, 92);
}

// =========================================================================
// CustomCategoryListPanel (Left Sidebar of Pro Split-View SOURCE Page)
// =========================================================================

CustomCategoryListPanel::CustomCategoryListPanel()
{
    listBox.setModel(this);
    listBox.setRowHeight(24);
    addChildComponent(listBox);
}

void CustomCategoryListPanel::setTheme(const EnsembleTheme& t)
{
    theme = t;
    listBox.setColour(juce::ListBox::backgroundColourId, theme.knobFill);
    listBox.setColour(juce::ListBox::outlineColourId, theme.border.withAlpha(0.55f));
    repaint();
}

void CustomCategoryListPanel::setItems(const std::vector<Item>& newItems, int selectedCatIdxInPack)
{
    suppressCallback = true;
    items = newItems;
    listBox.setVisible(!items.empty());
    listBox.updateContent();

    int rowToSelect = -1;
    for (int i = 0; i < static_cast<int>(items.size()); ++i)
        if (items[static_cast<size_t>(i)].catIdxInPack == selectedCatIdxInPack) { rowToSelect = i; break; }
    if (rowToSelect < 0 && !items.empty()) rowToSelect = 0;

    if (rowToSelect >= 0) listBox.selectRow(rowToSelect, false, true);
    else                  listBox.deselectAllRows();
    suppressCallback = false;
    repaint();
}

int CustomCategoryListPanel::getSelectedCatIndexInPack() const
{
    const int row = listBox.getSelectedRow();
    if (row >= 0 && row < static_cast<int>(items.size()))
        return items[static_cast<size_t>(row)].catIdxInPack;
    return -1;
}

void CustomCategoryListPanel::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(theme.knobFill);
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(theme.border.withAlpha(0.6f));
    g.drawRoundedRectangle(b, 4.0f, 1.2f);

    if (items.empty())
    {
        g.setColour(theme.inkMuted);
        g.setFont(makeUIFont(9.5f, true));
        g.drawFittedText("NO CATEGORIES YET\n\nTYPE NAME BELOW\n& CLICK + ADD", getLocalBounds().reduced(10), juce::Justification::centred, 5);
    }
}

void CustomCategoryListPanel::resized()
{
    listBox.setBounds(getLocalBounds().reduced(2));
}

void CustomCategoryListPanel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(items.size())) return;
    const auto& it = items[static_cast<size_t>(row)];

    if (selected)
    {
        g.setColour(theme.accent);
        g.fillRoundedRectangle(2.0f, 1.0f, static_cast<float>(width) - 4.0f, static_cast<float>(height) - 2.0f, 4.0f);
    }
    const juce::Colour txtCol = selected ? (theme.isLightBg ? juce::Colours::white : juce::Colour(0xFF141414)) : theme.ink;
    g.setColour(txtCol);
    g.setFont(makeUIFont(10.5f, true));
    g.drawText(it.name + "  (" + juce::String(it.sampleCount) + ")", 8, 0, width - 16, height, juce::Justification::centredLeft, true);
}

void CustomCategoryListPanel::selectedRowsChanged(int lastRowSelected)
{
    if (suppressCallback) return;
    if (lastRowSelected >= 0 && lastRowSelected < static_cast<int>(items.size()) && onCategorySelected)
        onCategorySelected(items[static_cast<size_t>(lastRowSelected)].catIdxInPack);
}

// =========================================================================
// WideSampleWorkspace (Right Panel of Pro Split-View SOURCE Page)
// =========================================================================

WideSampleWorkspace::WideSampleWorkspace()
{
    listBox.setModel(this);
    listBox.setRowHeight(24);
    addChildComponent(listBox);

    addWavsBtn.onClick   = [this] { if (onAddWavsClicked) onAddWavsClicked(); };
    addFolderBtn.onClick = [this] { if (onAddFolderClicked) onAddFolderClicked(); };
    clearAllBtn.onClick  = [this] { if (onClearAllClicked) onClearAllClicked(); };

    addAndMakeVisible(addWavsBtn);
    addAndMakeVisible(addFolderBtn);
    addAndMakeVisible(clearAllBtn);
}

void WideSampleWorkspace::setTheme(const EnsembleTheme& t)
{
    theme = t;
    listBox.setColour(juce::ListBox::backgroundColourId, theme.knobFill);
    repaint();
}

void WideSampleWorkspace::setData(bool hasActiveCategory, const juce::String& catTitle, const std::vector<SampleRow>& rows)
{
    hasCategory = hasActiveCategory;
    headerTitle = catTitle;
    sampleRows = rows;
    listBox.setVisible(!sampleRows.empty());
    listBox.updateContent();
    addWavsBtn.setEnabled(hasCategory);
    addFolderBtn.setEnabled(hasCategory);
    clearAllBtn.setEnabled(hasCategory && !sampleRows.empty());
    repaint();
}

void WideSampleWorkspace::filesDropped(const juce::StringArray& files, int, int)
{
    dragHover = false;
    if (onFilesDropped) onFilesDropped(files);
    repaint();
}

void WideSampleWorkspace::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(0.8f);
    g.setColour(dragHover ? theme.accent.withAlpha(0.14f) : theme.panel);
    g.fillRoundedRectangle(b, 7.0f);
    g.setColour(dragHover ? theme.accent : theme.border);
    g.drawRoundedRectangle(b, 7.0f, dragHover ? 2.4f : 1.7f);

    g.setColour(theme.ink);
    g.setFont(makeUIFont(11.0f, true));
    g.drawText(headerTitle, 10, 6, getWidth() - 20, 20, juce::Justification::centredLeft, true);

    auto listArea = listBox.getBounds().toFloat();
    g.setColour(theme.knobFill);
    g.fillRoundedRectangle(listArea, 4.0f);
    g.setColour(theme.border.withAlpha(0.55f));
    g.drawRoundedRectangle(listArea, 4.0f, 1.2f);

    if (sampleRows.empty())
    {
        g.setColour(theme.inkMuted);
        g.setFont(makeUIFont(11.0f, true));
        const juce::String msg = hasCategory
                                     ? "DRAG & DROP WAV / FLAC / AIFF FILES OR FOLDERS HERE\n\n(OR CLICK '+ ADD WAVs' / '+ ADD FOLDER' BELOW)"
                                     : "1. CREATE OR SELECT A PACK ABOVE\n2. CLICK '+ ADD' ON THE LEFT TO CREATE A CATEGORY (e.g. KICK, SNARE)\n3. DRAG & DROP YOUR WAV SAMPLES HERE";
        g.drawFittedText(msg, listBox.getBounds().reduced(16), juce::Justification::centred, 5);
    }
}

void WideSampleWorkspace::resized()
{
    auto r = getLocalBounds().reduced(8);
    r.removeFromTop(22);
    auto bottom = r.removeFromBottom(24);
    r.removeFromBottom(6);
    listBox.setBounds(r);

    addWavsBtn.setBounds(bottom.removeFromLeft(106));
    bottom.removeFromLeft(6);
    addFolderBtn.setBounds(bottom.removeFromLeft(114));
    clearAllBtn.setBounds(bottom.removeFromRight(102));
}

void WideSampleWorkspace::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(sampleRows.size())) return;
    const auto& sr = sampleRows[static_cast<size_t>(row)];

    if (selected)
    {
        g.setColour(theme.accent.withAlpha(0.18f));
        g.fillRect(0, 0, width, height);
    }
    g.setColour(theme.border.withAlpha(0.22f));
    g.drawHorizontalLine(height - 1, 2.0f, static_cast<float>(width) - 2.0f);

    // Play '>' button icon on left
    juce::Rectangle<float> playBox(4.0f, 3.0f, 20.0f, static_cast<float>(height) - 6.0f);
    g.setColour(theme.panelAlt);
    g.fillRoundedRectangle(playBox, 3.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(playBox, 3.0f, 1.0f);
    juce::Path tri;
    tri.addTriangle(playBox.getCentreX() - 3.0f, playBox.getCentreY() - 4.0f,
                    playBox.getCentreX() - 3.0f, playBox.getCentreY() + 4.0f,
                    playBox.getCentreX() + 4.0f, playBox.getCentreY());
    g.setColour(theme.ink);
    g.fillPath(tri);

    // Sample name
    g.setColour(theme.ink);
    g.setFont(makeUIFont(10.5f, selected));
    g.drawText(sr.name, 30, 0, width - 108, height, juce::Justification::centredLeft, true);

    // Embedded status badge ([.ENX] vs [NEW])
    juce::Rectangle<float> tagBox(static_cast<float>(width) - 74.0f, 4.0f, 42.0f, static_cast<float>(height) - 8.0f);
    g.setColour(sr.embedded ? theme.accent2.withAlpha(0.25f) : theme.accent.withAlpha(0.22f));
    g.fillRoundedRectangle(tagBox, 3.0f);
    g.setColour(sr.embedded ? theme.accent2 : theme.accent);
    g.setFont(makeUIFont(8.5f, true));
    g.drawText(sr.embedded ? ".ENX" : "NEW", tagBox, juce::Justification::centred);

    // Remove 'X' button on right
    juce::Rectangle<float> delBox(static_cast<float>(width) - 26.0f, 3.0f, 20.0f, static_cast<float>(height) - 6.0f);
    g.setColour(theme.panelAlt);
    g.fillRoundedRectangle(delBox, 3.0f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(delBox, 3.0f, 1.0f);
    g.setColour(theme.ink);
    g.setFont(makeUIFont(10.0f, true));
    g.drawText("X", delBox, juce::Justification::centred);
}

void WideSampleWorkspace::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= static_cast<int>(sampleRows.size())) return;
    if (e.x >= listBox.getWidth() - 32)
    {
        if (onRemoveRow) onRemoveRow(row);
    }
    else
    {
        if (onAuditionUid) onAuditionUid(sampleRows[static_cast<size_t>(row)].uid);
    }
}

// =========================================================================
// Main Plugin Editor (ENSEMBLE X v1.0.4)
// =========================================================================

EnsembleXAudioProcessorEditor::EnsembleXAudioProcessorEditor(EnsembleXAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p), keyboardStrip(p), loadUnloadPianoCard(p), fullEqualizerPanel(p)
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

    keyboardStrip.onGroupSelected = [this](int) { refreshGroupsPageFromState(); };

    // =====================================================================
    // PAGE 1: GLOBAL
    // =====================================================================
    globalPackBox.onChange = [this] {
        const int id = globalPackBox.getSelectedId();
        if (id <= 1) proc.activePackName = "ALL";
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
            syncQuickEqSlidersFromProcessor();
            fullEqualizerPanel.syncFromProcessor();
            refreshGroupsPageFromState();
        }
        else if (id >= 2)
        {
            const int idx = id - 2;
            if (idx >= 0 && idx < static_cast<int>(listedPresetIndices.size()))
            {
                proc.loadEmbeddedPresetByIndex(listedPresetIndices[static_cast<size_t>(idx)]);
                syncQuickEqSlidersFromProcessor();
                fullEqualizerPanel.syncFromProcessor();
                revModeBox.setSelectedId(proc.reverbMode.load() + 1, juce::dontSendNotification);
                revOnBtn.setToggleState(proc.reverbOn.load(), juce::dontSendNotification);
                driveOnDot.setToggleState(proc.driveOn.load(), juce::dontSendNotification);
                widthOnDot.setToggleState(proc.widthOn.load(), juce::dontSendNotification);
                monoBassBtn.setToggleState(proc.monoBassOn.load(), juce::dontSendNotification);
                refreshGroupsPageFromState();
            }
        }
    };
    pageGlobal.addAndMakeVisible(globalPackBox);
    pageGlobal.addAndMakeVisible(globalPresetBox);

    leftEqExpandBtn.onClick  = [this] { setFullEqVisible(!fullEqOpen); };
    rightPianoRamBtn.onClick = [this] { setLoadUnloadPianoVisible(!loadUnloadPianoOpen); };
    pageGlobal.addAndMakeVisible(leftEqExpandBtn);
    pageGlobal.addAndMakeVisible(rightPianoRamBtn);

    loadUnloadPianoCard.onRamStateChanged  = [this] { keyboardStrip.repaint(); };
    fullEqualizerPanel.onQuickBandsChanged = [this] { syncQuickEqSlidersFromProcessor(); };

    // Quick EQUALIZER + DRIVE + WIDTH (Center-Out) + VEL > VOL + MONO BASS (150Hz)
    eqQuickOnBtn.setToggleState(proc.masterEQ.enabled, juce::dontSendNotification);
    eqQuickOnBtn.onClick = [this] {
        proc.masterEQ.enabled = eqQuickOnBtn.getToggleState();
        proc.masterEqDirty.store(true);
        fullEqualizerPanel.syncFromProcessor();
    };
    setupKnob(quickLowSlider,  -12.0, 12.0, 0.0);
    setupKnob(quickMidSlider,  -12.0, 12.0, 0.0);
    setupKnob(quickHighSlider, -12.0, 12.0, 0.0);
    quickLowSlider.onValueChange  = [this] { proc.masterEQ.lowGainDb    = static_cast<float>(quickLowSlider.getValue());  proc.masterEqDirty.store(true); fullEqualizerPanel.syncFromProcessor(); };
    quickMidSlider.onValueChange  = [this] { proc.masterEQ.lowMidGainDb = static_cast<float>(quickMidSlider.getValue());  proc.masterEqDirty.store(true); fullEqualizerPanel.syncFromProcessor(); };
    quickHighSlider.onValueChange = [this] { proc.masterEQ.highGainDb   = static_cast<float>(quickHighSlider.getValue()); proc.masterEqDirty.store(true); fullEqualizerPanel.syncFromProcessor(); };

    driveOnDot.setClickingTogglesState(true);
    driveOnDot.setToggleState(proc.driveOn.load(), juce::dontSendNotification);
    driveOnDot.onClick = [this] { proc.driveOn.store(driveOnDot.getToggleState()); };

    widthOnDot.setClickingTogglesState(true);
    widthOnDot.setToggleState(proc.widthOn.load(), juce::dontSendNotification);
    widthOnDot.onClick = [this] { proc.widthOn.store(widthOnDot.getToggleState()); };

    setupKnob(driveSlider,  0.0, 1.0, 0.15);
    setupKnob(widthSlider,  0.0, 2.0, 1.00);
    widthSlider.getProperties().set("centerOut", true); // ONLY WIDTH expands from 12 o'clock center-out!
    setupKnob(velVolSlider, 0.0, 1.0, 0.75);

    monoBassBtn.setClickingTogglesState(true);
    monoBassBtn.setToggleState(proc.monoBassOn.load(), juce::dontSendNotification);
    monoBassBtn.onClick = [this] { proc.monoBassOn.store(monoBassBtn.getToggleState()); };

    driveAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "drive",  driveSlider);
    widthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "width",  widthSlider);
    velVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "velVol", velVolSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &eqQuickOnBtn, &quickLowSlider, &quickMidSlider, &quickHighSlider, &driveOnDot, &widthOnDot, &driveSlider, &widthSlider, &velVolSlider, &monoBassBtn })
        pageGlobal.addAndMakeVisible(c);

    // MIXER (CLOSE / MID / FAR / ROOM + M/S)
    const char* micParamIds[4] = { "micClose", "micMid", "micFar", "micRoom" };
    const double micDefaults[4] = { 1.0, 0.72, 0.55, 0.45 };
    for (int m = 0; m < 4; ++m)
    {
        auto& f = micFaders[static_cast<size_t>(m)];
        f.setSliderStyle(juce::Slider::LinearVertical);
        f.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        f.setDoubleClickReturnValue(true, micDefaults[m]);
        pageGlobal.addAndMakeVisible(f);
        micAtts[static_cast<size_t>(m)] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, micParamIds[m], f);

        auto& mb = micMuteBtns[static_cast<size_t>(m)];
        mb.setButtonText("M"); mb.setClickingTogglesState(true);
        mb.onClick = [this, m] { proc.micMute[static_cast<size_t>(m)].store(micMuteBtns[static_cast<size_t>(m)].getToggleState()); };
        pageGlobal.addAndMakeVisible(mb);

        auto& sb = micSoloBtns[static_cast<size_t>(m)];
        sb.setButtonText("S"); sb.setClickingTogglesState(true);
        sb.onClick = [this, m] { proc.micSolo[static_cast<size_t>(m)].store(micSoloBtns[static_cast<size_t>(m)].getToggleState()); };
        pageGlobal.addAndMakeVisible(sb);
    }

    // 20 REVERBS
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
    setupKnob(revFilterSlider, 0.0, 1.0, 0.50);

    revMixAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revMix", revMixSlider);
    revPreAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revPreDelay", revPreSlider);
    revSizeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revSize", revSizeSlider);
    revFilterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "revFilter", revFilterSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &revOnBtn, &revModeBox, &revMixSlider, &revPreSlider, &revSizeSlider, &revFilterSlider })
        pageGlobal.addAndMakeVisible(c);

    pageGlobal.addChildComponent(loadUnloadPianoCard);
    pageGlobal.addChildComponent(fullEqualizerPanel);

    // =====================================================================
    // PAGE 2: GROUPS (+ Per-Group PERFORM Bar!)
    // =====================================================================
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setFont(makeUIFont(9.0f, true));
        r.numLbl.setJustificationType(juce::Justification::centred);
        r.numLbl.setText(juce::String(s + 1), juce::dontSendNotification);

        r.playBtn.onClick = [this, s] { proc.auditionSlotFromUI(proc.selectedGroup.load(), s); };

        r.sampleBox.onChange = [this, s] {
            const int selId = slotRows[static_cast<size_t>(s)].sampleBox.getSelectedId();
            const int g = proc.selectedGroup.load();
            if (selId <= 1)
                proc.assignSlotSample(g, s, {});
            else
            {
                const int idx = selId - 2;
                if (idx >= 0 && idx < static_cast<int>(activeSlotCatalog.size()))
                    proc.assignSlotSample(g, s, activeSlotCatalog[static_cast<size_t>(idx)].uid);
            }
            refreshGroupsPageFromState();
        };

        r.sizeTag.setFont(makeUIFont(8.0f, true));
        r.sizeTag.setJustificationType(juce::Justification::centred);

        r.lockBtn.setClickingTogglesState(true);
        r.lockBtn.onClick = [this, s] {
            const juce::ScopedLock sl(proc.stateLock);
            proc.groups[static_cast<size_t>(proc.selectedGroup.load())].slots[static_cast<size_t>(s)].locked =
                slotRows[static_cast<size_t>(s)].lockBtn.getToggleState();
        };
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

        for (auto* c : std::initializer_list<juce::Component*>{ &r.numLbl, &r.playBtn, &r.sampleBox, &r.sizeTag, &r.lockBtn, &r.muteBtn, &r.soloBtn, &r.volSlider, &r.panSlider, &r.tuneSlider })
            pageGroups.addAndMakeVisible(c);
    }

    grpNameLabel.setFont(makeUIFont(11.0f, true));
    grpNameLabel.setJustificationType(juce::Justification::centred);
    grpPrevBtn.onClick = [this] { proc.selectedGroup.store((proc.selectedGroup.load() - 1 + kTotalGroupBanks) % kTotalGroupBanks); refreshGroupsPageFromState(); keyboardStrip.repaint(); };
    grpNextBtn.onClick = [this] { proc.selectedGroup.store((proc.selectedGroup.load() + 1) % kTotalGroupBanks); refreshGroupsPageFromState(); keyboardStrip.repaint(); };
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

    // Per-Group PERFORM Bar (OFF | CRESC | SWELL | FLAM | ROLL | REPEAT + SYNC + RATE + DEPTH)
    const char* perfLabels[6] = { "OFF", "CRESC", "SWELL", "FLAM", "ROLL", "REPEAT" };
    for (int m = 0; m < 6; ++m)
    {
        auto& btn = perfModeBtns[static_cast<size_t>(m)];
        btn.setButtonText(perfLabels[m]);
        btn.onClick = [this, m] {
            const int g = proc.selectedGroup.load();
            {
                const juce::ScopedLock sl(proc.stateLock);
                proc.groups[static_cast<size_t>(g)].performMode = m;
            }
            for (int i = 0; i < 6; ++i)
                perfModeBtns[static_cast<size_t>(i)].setToggleState(i == m, juce::dontSendNotification);
        };
        pageGroups.addAndMakeVisible(btn);
    }

    perfSyncBtn.onClick = [this] {
        const juce::ScopedLock sl(proc.stateLock);
        proc.groups[static_cast<size_t>(proc.selectedGroup.load())].performSync = perfSyncBtn.getToggleState();
    };
    const auto& rateNames = getPerformRateNames();
    for (int i = 0; i < rateNames.size(); ++i)
        perfRateBox.addItem(rateNames[i], i + 1);
    perfRateBox.onChange = [this] {
        const juce::ScopedLock sl(proc.stateLock);
        proc.groups[static_cast<size_t>(proc.selectedGroup.load())].performRateIdx = std::max(0, perfRateBox.getSelectedId() - 1);
    };
    setupRailSlider(perfDepthSlider, 0.0, 1.0, 0.65);
    perfDepthSlider.onValueChange = [this] {
        const juce::ScopedLock sl(proc.stateLock);
        proc.groups[static_cast<size_t>(proc.selectedGroup.load())].performDepth = static_cast<float>(perfDepthSlider.getValue());
    };
    for (auto* c : std::initializer_list<juce::Component*>{ &perfSyncBtn, &perfRateBox, &perfDepthSlider })
        pageGroups.addAndMakeVisible(c);

    // Dual FILTER / SHELF
    lowFilterDot.setClickingTogglesState(true);
    lowFilterDot.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].lowFilterOn = lowFilterDot.getToggleState(); };
    highFilterDot.setClickingTogglesState(true);
    highFilterDot.onClick = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].highFilterOn = highFilterDot.getToggleState(); };

    lowFilterTypeBox.addItemList({ "HP 1-pole", "HP 2-pole", "HP 4-pole", "Low Shelf" }, 1);
    lowFilterTypeBox.onChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].lowFilterMode = lowFilterTypeBox.getSelectedId() - 1; };

    highFilterTypeBox.addItemList({ "LP 1-pole", "LP 2-pole", "LP 4-pole", "High Shelf" }, 1);
    highFilterTypeBox.onChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].highFilterMode = highFilterTypeBox.getSelectedId() - 1; };

    setupKnob(lowFilterFreq,     20.0,  2000.0,   120.0); lowFilterFreq.setSkewFactorFromMidPoint(240.0);
    setupKnob(lowFilterGainRes, -12.0,    12.0,     0.0);
    setupKnob(highFilterFreq,   800.0, 18000.0, 12000.0); highFilterFreq.setSkewFactorFromMidPoint(4500.0);
    setupKnob(highFilterGainRes,-12.0,    12.0,     0.0);

    lowFilterFreq.onValueChange     = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].lowFilterFreq     = static_cast<float>(lowFilterFreq.getValue()); };
    lowFilterGainRes.onValueChange  = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].lowFilterGainRes  = static_cast<float>(lowFilterGainRes.getValue()); };
    highFilterFreq.onValueChange    = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].highFilterFreq    = static_cast<float>(highFilterFreq.getValue()); };
    highFilterGainRes.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].highFilterGainRes = static_cast<float>(highFilterGainRes.getValue()); };

    // ENVELOPE with Globe
    grpEnvOnBtn.onClick = [this] {
        const int g = proc.selectedGroup.load();
        { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(g)].envOn = grpEnvOnBtn.getToggleState(); }
        proc.applyEnvelopeToAllIfGlobal(g);
    };
    envGlobeBtn.setClickingTogglesState(true);
    envGlobeBtn.setToggleState(proc.globalEnvelopeMode.load(), juce::dontSendNotification);
    envGlobeBtn.onClick = [this] { proc.globalEnvelopeMode.store(envGlobeBtn.getToggleState()); proc.applyEnvelopeToAllIfGlobal(proc.selectedGroup.load()); };

    setupKnob(grpAttSlider, 0.2, 80.0, 0.5);
    setupKnob(grpRelSlider, 40.0, 2000.0, 650.0);
    grpAttSlider.onValueChange = [this] {
        const int g = proc.selectedGroup.load();
        { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(g)].attackMs = static_cast<float>(grpAttSlider.getValue()); }
        proc.applyEnvelopeToAllIfGlobal(g);
    };
    grpRelSlider.onValueChange = [this] {
        const int g = proc.selectedGroup.load();
        { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(g)].releaseMs = static_cast<float>(grpRelSlider.getValue()); }
        proc.applyEnvelopeToAllIfGlobal(g);
    };

    // Center Big 3 + UNITY (Dot + Globe) + 4 Mic Offsets
    unityOnDot.setClickingTogglesState(true);
    unityOnDot.onClick = [this] {
        const int g = proc.selectedGroup.load();
        { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(g)].unityOn = unityOnDot.getToggleState(); }
        proc.applyUnityToAllIfGlobal(g);
    };
    unityGlobeBtn.setClickingTogglesState(true);
    unityGlobeBtn.setToggleState(proc.globalUnityMode.load(), juce::dontSendNotification);
    unityGlobeBtn.onClick = [this] { proc.globalUnityMode.store(unityGlobeBtn.getToggleState()); proc.applyUnityToAllIfGlobal(proc.selectedGroup.load()); };

    setupKnob(grpPitchSlider, -12.0, 12.0, 0.0);
    setupKnob(grpUnitySlider, 0.0, 1.0, 0.78);
    setupKnob(grpVolSlider, 0.0, 1.5, 0.85);
    grpPitchSlider.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].groupPitch = static_cast<float>(grpPitchSlider.getValue()); };
    grpUnitySlider.onValueChange = [this] {
        const int g = proc.selectedGroup.load();
        { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(g)].unity = static_cast<float>(grpUnitySlider.getValue()); }
        proc.applyUnityToAllIfGlobal(g);
    };
    grpVolSlider.onValueChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].groupVolume = static_cast<float>(grpVolSlider.getValue()); };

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

    for (auto* c : std::initializer_list<juce::Component*>{ &lowFilterDot, &highFilterDot, &lowFilterTypeBox, &highFilterTypeBox, &lowFilterFreq, &lowFilterGainRes, &highFilterFreq, &highFilterGainRes, &grpEnvOnBtn, &envGlobeBtn, &grpAttSlider, &grpRelSlider, &unityOnDot, &unityGlobeBtn, &grpPitchSlider, &grpUnitySlider, &grpVolSlider })
        pageGroups.addAndMakeVisible(c);

    // DRUM / PERC GROUP CREATOR (No-Repeat Shuffle + 4 Individual Dice!)
    for (int i = 1; i <= 10; ++i) createNumBox.addItem("INSTRUMENTS: " + juce::String(i), i);
    const auto& pSpecs = getPitchRandSpecs();
    for (int i = 0; i < static_cast<int>(pSpecs.size()); ++i)
        createPitchBox.addItem("PITCH: " + pSpecs[static_cast<size_t>(i)].label, i + 1);
    const auto& panNames = getPanningModeNames();
    for (int i = 0; i < panNames.size(); ++i)
        createPanBox.addItem(panNames[i], i + 1);

    createNumBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createNumInstruments = createNumBox.getSelectedId(); };
    createUseBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createUseIndex       = std::max(0, createUseBox.getSelectedId() - 1); };
    createPitchBox.onChange = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createPitchIdx       = std::max(0, createPitchBox.getSelectedId() - 1); };
    createPanBox.onChange   = [this] { const juce::ScopedLock sl(proc.stateLock); proc.groups[static_cast<size_t>(proc.selectedGroup.load())].createPanMode        = std::max(0, createPanBox.getSelectedId() - 1); };

    auto auditionCurrentGroup = [this] {
        const int g = proc.selectedGroup.load();
        if (g < kNumDrumGroups) proc.triggerNoteFromUI(getGroupKeyPairs()[static_cast<size_t>(g)].leftNote, 0.88f);
        else                    proc.triggerNoteFromUI(getFXKeyDefs()[0].midiNote, 0.88f);
    };

    diceNumBtn.onClick   = [this, auditionCurrentGroup] { proc.diceGroupNumberOfInstruments(proc.selectedGroup.load()); refreshGroupsPageFromState(); auditionCurrentGroup(); };
    diceUseBtn.onClick   = [this, auditionCurrentGroup] { proc.diceGroupUseCategory(proc.selectedGroup.load()); refreshGroupsPageFromState(); auditionCurrentGroup(); };
    dicePitchBtn.onClick = [this, auditionCurrentGroup] { proc.diceGroupPitchOnly(proc.selectedGroup.load()); refreshGroupsPageFromState(); auditionCurrentGroup(); };
    dicePanBtn.onClick   = [this, auditionCurrentGroup] { proc.diceGroupPanOnly(proc.selectedGroup.load()); refreshGroupsPageFromState(); auditionCurrentGroup(); };

    createGroupDiceBtn.setToggleState(true, juce::dontSendNotification);
    createGroupDiceBtn.onClick = [this, auditionCurrentGroup] { proc.randomizeGroupFull(proc.selectedGroup.load()); refreshGroupsPageFromState(); auditionCurrentGroup(); };

    for (auto* c : std::initializer_list<juce::Component*>{ &diceNumBtn, &diceUseBtn, &dicePitchBtn, &dicePanBtn, &createNumBox, &createUseBox, &createPitchBox, &createPanBox, &createGroupDiceBtn })
        pageGroups.addAndMakeVisible(c);

    // =====================================================================
    // PAGE 3: PRO SPLIT-VIEW SOURCE (.ENX MONOLITH BUILDER)
    // =====================================================================
    loadEnxBtn.onClick   = [this] { triggerLoadEnxFlow(); };
    saveEnxBtn.setToggleState(true, juce::dontSendNotification);
    saveEnxBtn.onClick   = [this] { triggerSaveEnxFlow(false); };
    saveAsEnxBtn.onClick = [this] { triggerSaveEnxFlow(true); };

    enxStatusBadge.setFont(makeUIFont(10.0f, true));
    enxStatusBadge.setJustificationType(juce::Justification::centred);
    enxFileNameLabel.setFont(makeUIFont(10.0f, true));
    enxFileNameLabel.setJustificationType(juce::Justification::centredRight);

    sourcePackBox.onChange = [this] { selectedCategoryIdxInPack = -1; refreshSourceWorkspace(); };
    newPackNameEditor.setTextToShowWhenEmpty("Pack Name (e.g. THAPPU)", juce::Colours::grey);
    newPackNameEditor.setFont(makeUIFont(10.5f, true));
    auto createPackAction = [this] {
        const int idx = proc.createNewUserPack(newPackNameEditor.getText());
        newPackNameEditor.clear();
        selectedCategoryIdxInPack = -1;
        refreshPackDropdowns();
        sourcePackBox.setSelectedId(idx + 1, juce::dontSendNotification);
        refreshSourceWorkspace();
        refreshSlotComboChoices();
        refreshEnxStatusBanner();
    };
    newPackBtn.onClick = createPackAction;
    newPackNameEditor.onReturnKey = createPackAction;

    deletePackBtn.onClick = [this] {
        const int idx = sourcePackBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            proc.deleteUserPack(idx);
            selectedCategoryIdxInPack = -1;
            refreshPackDropdowns();
            refreshGlobalPresetDropdown();
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };
    openBankDirBtn.onClick = [this] { proc.openCurrentBankFolderInExplorer(); };

    // Section tabs: DRUMS | PERC | FX
    auto setSection = [this](int sec) {
        activeSourceSection = sec;
        selectedCategoryIdxInPack = -1;
        secDrumsBtn.setToggleState(sec == kSecDrums, juce::dontSendNotification);
        secPercBtn.setToggleState(sec == kSecPerc, juce::dontSendNotification);
        secFxBtn.setToggleState(sec == kSecFX, juce::dontSendNotification);
        refreshSourceWorkspace();
    };
    secDrumsBtn.setToggleState(true, juce::dontSendNotification);
    secDrumsBtn.onClick = [setSection] { setSection(kSecDrums); };
    secPercBtn.onClick  = [setSection] { setSection(kSecPerc); };
    secFxBtn.onClick    = [setSection] { setSection(kSecFX); };

    categoryListPanel.onCategorySelected = [this](int catIdx) {
        selectedCategoryIdxInPack = catIdx;
        refreshSourceWorkspace();
    };

    catNameEditor.setTextToShowWhenEmpty("Category (e.g. KICK)", juce::Colours::grey);
    catNameEditor.setFont(makeUIFont(10.0f, true));
    auto addCatAction = [this] {
        int pIdx = sourcePackBox.getSelectedId() - 1;
        const int newCatIdx = proc.addCategoryToPack(pIdx, activeSourceSection, catNameEditor.getText());
        catNameEditor.clear();
        refreshPackDropdowns();
        if (sourcePackBox.getSelectedId() <= 0 && !proc.userPacks.empty())
            sourcePackBox.setSelectedId(1, juce::dontSendNotification);
        selectedCategoryIdxInPack = newCatIdx;
        refreshSourceWorkspace();
        refreshSlotComboChoices();
        refreshEnxStatusBanner();
    };
    addCatBtn.onClick = addCatAction;
    catNameEditor.onReturnKey = addCatAction;

    renameCatBtn.onClick = [this] {
        const int pIdx = sourcePackBox.getSelectedId() - 1;
        const int cIdx = categoryListPanel.getSelectedCatIndexInPack();
        if (pIdx >= 0 && cIdx >= 0 && proc.renameCategoryInPack(pIdx, cIdx, catNameEditor.getText()))
        {
            catNameEditor.clear();
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };
    delCatBtn.onClick = [this] {
        const int pIdx = sourcePackBox.getSelectedId() - 1;
        const int cIdx = categoryListPanel.getSelectedCatIndexInPack();
        if (pIdx >= 0 && cIdx >= 0)
        {
            proc.deleteCategoryFromPack(pIdx, cIdx);
            selectedCategoryIdxInPack = -1;
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };

    // Wide Sample Workspace Callbacks
    auto ensureValidCategoryAndAdd = [this](const juce::StringArray& paths) {
        if (paths.isEmpty()) return;
        int pIdx = sourcePackBox.getSelectedId() - 1;
        if (pIdx < 0 || proc.userPacks.empty())
        {
            pIdx = proc.createNewUserPack("MY PACK");
            refreshPackDropdowns();
            sourcePackBox.setSelectedId(pIdx + 1, juce::dontSendNotification);
        }
        int cIdx = categoryListPanel.getSelectedCatIndexInPack();
        if (cIdx < 0)
        {
            // Auto-create a category named after dropped folder or default name if user drops directly!
            juce::File firstF(paths[0]);
            juce::String autoName = firstF.isDirectory() ? firstF.getFileName() : catNameEditor.getText();
            cIdx = proc.addCategoryToPack(pIdx, activeSourceSection, autoName);
            selectedCategoryIdxInPack = cIdx;
        }
        if (proc.addFilesToPackCategory(pIdx, cIdx, paths) > 0)
        {
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };

    sampleWorkspace.onFilesDropped = ensureValidCategoryAndAdd;
    sampleWorkspace.onAuditionUid  = [this](const juce::String& uid) { proc.auditionSampleUidDirectlyFromUI(uid); };
    sampleWorkspace.onRemoveRow    = [this](int rowIdx) {
        const int pIdx = sourcePackBox.getSelectedId() - 1;
        const int cIdx = categoryListPanel.getSelectedCatIndexInPack();
        if (pIdx >= 0 && cIdx >= 0)
        {
            proc.removeSampleFromPackCategory(pIdx, cIdx, rowIdx);
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };
    sampleWorkspace.onAddWavsClicked = [this, ensureValidCategoryAndAdd] {
        fileChooser = std::make_unique<juce::FileChooser>("Add WAV / AIFF / FLAC Samples", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                                 [ensureValidCategoryAndAdd](const juce::FileChooser& fc) {
                                     juce::StringArray paths;
                                     for (const auto& f : fc.getResults()) paths.add(f.getFullPathName());
                                     ensureValidCategoryAndAdd(paths);
                                 });
    };
    sampleWorkspace.onAddFolderClicked = [this, ensureValidCategoryAndAdd] {
        fileChooser = std::make_unique<juce::FileChooser>("Add Sample Folder", juce::File());
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [ensureValidCategoryAndAdd](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.isDirectory()) ensureValidCategoryAndAdd({ f.getFullPathName() });
                                 });
    };
    sampleWorkspace.onClearAllClicked = [this] {
        const int pIdx = sourcePackBox.getSelectedId() - 1;
        const int cIdx = categoryListPanel.getSelectedCatIndexInPack();
        if (pIdx >= 0 && cIdx >= 0)
        {
            proc.clearPackCategory(pIdx, cIdx);
            refreshSourceWorkspace();
            refreshSlotComboChoices();
            refreshEnxStatusBanner();
        }
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &loadEnxBtn, &saveEnxBtn, &saveAsEnxBtn, &enxStatusBadge, &enxFileNameLabel, &sourcePackBox, &newPackNameEditor, &newPackBtn, &deletePackBtn, &openBankDirBtn, &secDrumsBtn, &secPercBtn, &secFxBtn, &categoryListPanel, &catNameEditor, &addCatBtn, &renameCatBtn, &delCatBtn, &sampleWorkspace })
        pageSource.addAndMakeVisible(c);

    // Embedded Preset Manager (.enx)
    presetNameEditor.setText("NEW PRESET", juce::dontSendNotification);
    presetNameEditor.setFont(makeUIFont(11.0f, true));
    savePresetBtn.onClick = [this] {
        if (proc.saveEmbeddedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
        {
            refreshGlobalPresetDropdown();
            refreshEnxStatusBanner();
        }
    };
    overwritePresetBtn.setToggleState(true, juce::dontSendNotification);
    overwritePresetBtn.onClick = [this] {
        if (proc.saveEmbeddedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
        {
            refreshGlobalPresetDropdown();
            refreshEnxStatusBanner();
        }
    };
    deletePresetBtn.onClick = [this] {
        if (proc.deleteEmbeddedPreset(presetNameEditor.getText(), presetTargetPackBox.getText()))
        {
            refreshGlobalPresetDropdown();
            refreshEnxStatusBanner();
        }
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

    // =====================================================================
    // Settings Popover (10 Classic-to-Modern Themes + SET DEFAULT + 75% / 100% / 125%)
    // =====================================================================
    const auto& themes = getEnsembleThemes();
    for (int i = 0; i < static_cast<int>(themes.size()); ++i)
        themeBox.addItem(juce::String(i + 1) + ". " + themes[static_cast<size_t>(i)].name, i + 1);
    themeBox.setSelectedId(proc.activeThemeIndex.load() + 1, juce::dontSendNotification);
    themeBox.onChange = [this] { applyTheme(themeBox.getSelectedId() - 1); };

    setDefaultThemeBtn.onClick = [this] {
        proc.saveDefaultThemePreference(proc.activeThemeIndex.load());
        setDefaultThemeBtn.setButtonText("SAVED!");
    };

    scale75Btn.onClick  = [this] { applyUIScale(0); proc.saveScalePreference(0); };
    scale100Btn.onClick = [this] { applyUIScale(1); proc.saveScalePreference(1); };
    scale125Btn.onClick = [this] { applyUIScale(2); proc.saveScalePreference(2); };

    settingsTitleLbl.setFont(makeUIFont(11.5f, true));
    settingsTitleLbl.setJustificationType(juce::Justification::centred);
    settingsThemeLbl.setFont(makeUIFont(9.0f, true));
    settingsScaleLbl.setFont(makeUIFont(9.0f, true));

    for (auto* c : std::initializer_list<juce::Component*>{ &settingsTitleLbl, &settingsThemeLbl, &themeBox, &setDefaultThemeBtn, &settingsScaleLbl, &scale75Btn, &scale100Btn, &scale125Btn })
        settingsPopover.addAndMakeVisible(c);

    rootCanvas.addChildComponent(settingsPopover);

    // Initial Sync
    refreshEnxStatusBanner();
    refreshPackDropdowns();
    refreshGlobalPresetDropdown();
    refreshSourceWorkspace();
    refreshSlotComboChoices();
    syncQuickEqSlidersFromProcessor();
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

void EnsembleXAudioProcessorEditor::setupKnob(juce::Slider& s, double minV, double maxV, double defV)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
    s.setDoubleClickReturnValue(true, defV);
}

void EnsembleXAudioProcessorEditor::setupRailSlider(juce::Slider& s, double minV, double maxV, double defV)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setRange(minV, maxV, 0.001);
    s.setValue(defV, juce::dontSendNotification);
    s.setDoubleClickReturnValue(true, defV);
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
    if (show) setDefaultThemeBtn.setButtonText(proc.activeThemeIndex.load() == proc.defaultThemeIndex.load() ? "DEFAULT" : "SET DEFAULT");
    settingsPopover.setVisible(show);
    if (show) settingsPopover.toFront(true);
    repaint();
}

void EnsembleXAudioProcessorEditor::setFullEqVisible(bool show)
{
    fullEqOpen = show;
    leftEqExpandBtn.setToggleState(show, juce::dontSendNotification);
    fullEqualizerPanel.setVisible(show);
    if (show) { fullEqualizerPanel.syncFromProcessor(); fullEqualizerPanel.toFront(true); }

    const bool showStd = !show;
    for (auto* c : std::initializer_list<juce::Component*>{ &eqQuickOnBtn, &quickLowSlider, &quickMidSlider, &quickHighSlider, &driveOnDot, &widthOnDot, &driveSlider, &widthSlider, &velVolSlider, &monoBassBtn, &revOnBtn, &revModeBox, &revMixSlider, &revPreSlider, &revSizeSlider, &revFilterSlider })
        c->setVisible(showStd);
    for (int m = 0; m < 4; ++m)
    {
        micFaders[static_cast<size_t>(m)].setVisible(showStd);
        micMuteBtns[static_cast<size_t>(m)].setVisible(showStd);
        micSoloBtns[static_cast<size_t>(m)].setVisible(showStd);
    }
    repaint();
}

void EnsembleXAudioProcessorEditor::setLoadUnloadPianoVisible(bool show)
{
    loadUnloadPianoOpen = show;
    rightPianoRamBtn.setToggleState(show, juce::dontSendNotification);
    loadUnloadPianoCard.setVisible(show);
    globalPresetBox.setVisible(!show);
    if (show) loadUnloadPianoCard.toFront(true);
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
    loadUnloadPianoCard.setTheme(t);
    fullEqualizerPanel.setTheme(t);
    categoryListPanel.setTheme(t);
    sampleWorkspace.setTheme(t);

    for (auto* btn : { &leftEqExpandBtn, &rightPianoRamBtn, &driveOnDot, &widthOnDot, &lowFilterDot, &highFilterDot, &envGlobeBtn, &unityOnDot, &unityGlobeBtn, &diceNumBtn, &diceUseBtn, &dicePitchBtn, &dicePanBtn })
        btn->setTheme(t);

    const juce::Colour comboText = (t.style == ThemeVisualStyle::ClassicHardware && t.knobFill.getBrightness() > 0.6f)
                                       ? juce::Colour(0xFF1A1A1A) : t.ink;

    lnf.setColour(juce::Label::textColourId, t.ink);
    lnf.setColour(juce::TextButton::textColourOffId, t.ink);
    lnf.setColour(juce::TextButton::textColourOnId, t.isLightBg ? juce::Colours::white : juce::Colour(0xFF121212));
    lnf.setColour(juce::ToggleButton::textColourId, t.ink);
    lnf.setColour(juce::ComboBox::textColourId, comboText);
    lnf.setColour(juce::PopupMenu::backgroundColourId, t.panel);
    lnf.setColour(juce::PopupMenu::textColourId, t.ink);
    lnf.setColour(juce::PopupMenu::highlightedBackgroundColourId, t.accent);
    lnf.setColour(juce::TextEditor::backgroundColourId, t.knobFill);
    lnf.setColour(juce::TextEditor::textColourId, comboText);
    lnf.setColour(juce::TextEditor::outlineColourId, t.border);

    setDefaultThemeBtn.setButtonText(themeIdx == proc.defaultThemeIndex.load() ? "DEFAULT" : "SET DEFAULT");
    refreshEnxStatusBanner();
    sendLookAndFeelChange();
    repaint();
}

void EnsembleXAudioProcessorEditor::applyUIScale(int scaleMode)
{
    scaleMode = juce::jlimit(0, 2, scaleMode);
    proc.uiScaleMode.store(scaleMode);

    scale75Btn.setToggleState(scaleMode == 0, juce::dontSendNotification);
    scale100Btn.setToggleState(scaleMode == 1, juce::dontSendNotification);
    scale125Btn.setToggleState(scaleMode == 2, juce::dontSendNotification);

    const float factor = (scaleMode == 0) ? 0.75f : (scaleMode == 1 ? 1.0f : 1.25f);
    rootCanvas.setTransform(juce::AffineTransform::scale(factor));
    setSize(static_cast<int>(kBaseW * factor), static_cast<int>(kBaseH * factor));
}

// =========================================================================
// .ENX Single-File Monolith Save / Load Flows
// =========================================================================

void EnsembleXAudioProcessorEditor::triggerSaveEnxFlow(bool forceSaveAs)
{
    if (!forceSaveAs && proc.currentEnxFile.existsAsFile())
    {
        juce::String err;
        if (proc.saveMonolithEnx(proc.currentEnxFile, err))
        {
            refreshEnxStatusBanner();
            refreshSourceWorkspace();
        }
        return;
    }

    juce::File startDir = proc.currentEnxFile.existsAsFile()
                              ? proc.currentEnxFile.getParentDirectory()
                              : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("ENSEMBLE_X_BANKS");
    startDir.createDirectory();
    juce::File suggested = startDir.getChildFile("MySoundbank.enx");

    fileChooser = std::make_unique<juce::FileChooser>("Save Single-File ENSEMBLE X Soundbank (.enx)", suggested, "*.enx");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                             [this](const juce::FileChooser& fc) {
                                 auto f = fc.getResult();
                                 if (f != juce::File())
                                 {
                                     if (!f.hasFileExtension(".enx")) f = f.withFileExtension(".enx");
                                     juce::String err;
                                     if (proc.saveMonolithEnx(f, err))
                                     {
                                         refreshEnxStatusBanner();
                                         refreshSourceWorkspace();
                                     }
                                 }
                             });
}

void EnsembleXAudioProcessorEditor::triggerLoadEnxFlow()
{
    juce::File startDir = proc.currentEnxFile.existsAsFile()
                              ? proc.currentEnxFile.getParentDirectory()
                              : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("ENSEMBLE_X_BANKS");
    fileChooser = std::make_unique<juce::FileChooser>("Load ENSEMBLE X Soundbank (.enx)", startDir, "*.enx");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                             [this](const juce::FileChooser& fc) {
                                 auto f = fc.getResult();
                                 if (f.existsAsFile())
                                 {
                                     juce::String err;
                                     if (proc.loadMonolithEnx(f, err))
                                     {
                                         selectedCategoryIdxInPack = -1;
                                         refreshEnxStatusBanner();
                                         refreshPackDropdowns();
                                         refreshGlobalPresetDropdown();
                                         refreshSourceWorkspace();
                                         refreshSlotComboChoices();
                                         syncQuickEqSlidersFromProcessor();
                                         fullEqualizerPanel.syncFromProcessor();
                                         refreshGroupsPageFromState();
                                         keyboardStrip.repaint();
                                     }
                                 }
                             });
}

void EnsembleXAudioProcessorEditor::refreshEnxStatusBanner()
{
    const auto& t = lnf.getTheme();
    const bool unsaved = proc.bankHasUnsavedChanges.load();
    const bool hasFile = proc.currentEnxFile.existsAsFile();
    const double mb = static_cast<double>(proc.lastSavedEnxBytes.load()) / (1024.0 * 1024.0);

    if (!hasFile && !unsaved)
    {
        enxStatusBadge.setText("NEW BANK (EMPTY)", juce::dontSendNotification);
        enxStatusBadge.setColour(juce::Label::backgroundColourId, t.panelAlt);
        enxStatusBadge.setColour(juce::Label::textColourId, t.inkMuted);
        enxFileNameLabel.setText("NO .ENX FILE SAVED YET", juce::dontSendNotification);
    }
    else if (unsaved)
    {
        enxStatusBadge.setText("* UNSAVED CHANGES", juce::dontSendNotification);
        enxStatusBadge.setColour(juce::Label::backgroundColourId, t.accent.withAlpha(0.28f));
        enxStatusBadge.setColour(juce::Label::textColourId, t.accent);
        enxFileNameLabel.setText(hasFile ? proc.currentEnxFile.getFileName() : "CLICK 'SAVE / UPDATE .ENX'", juce::dontSendNotification);
    }
    else
    {
        enxStatusBadge.setText("SAVED (" + juce::String(mb, 1) + " MB)", juce::dontSendNotification);
        enxStatusBadge.setColour(juce::Label::backgroundColourId, t.accent2.withAlpha(0.28f));
        enxStatusBadge.setColour(juce::Label::textColourId, t.accent2);
        enxFileNameLabel.setText(proc.currentEnxFile.getFileName(), juce::dontSendNotification);
    }
}

void EnsembleXAudioProcessorEditor::refreshPackDropdowns()
{
    const juce::ScopedLock sl(proc.stateLock);
    const int prevSourceId = sourcePackBox.getSelectedId();

    globalPackBox.clear(juce::dontSendNotification);
    presetTargetPackBox.clear(juce::dontSendNotification);
    sourcePackBox.clear(juce::dontSendNotification);

    globalPackBox.addItem("PACK: ALL", 1);
    presetTargetPackBox.addItem("ALL", 1);

    int selGlobalId = 1;
    for (int i = 0; i < static_cast<int>(proc.userPacks.size()); ++i)
    {
        const auto& name = proc.userPacks[static_cast<size_t>(i)].name;
        globalPackBox.addItem("PACK: " + name, i + 2);
        presetTargetPackBox.addItem(name, i + 2);
        sourcePackBox.addItem("PACK: " + name, i + 1);
        if (proc.activePackName.equalsIgnoreCase(name))
            selGlobalId = i + 2;
    }
    globalPackBox.setSelectedId(selGlobalId, juce::dontSendNotification);
    presetTargetPackBox.setSelectedId(selGlobalId, juce::dontSendNotification);

    if (!proc.userPacks.empty())
        sourcePackBox.setSelectedId(juce::jlimit(1, static_cast<int>(proc.userPacks.size()), prevSourceId > 0 ? prevSourceId : 1), juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshGlobalPresetDropdown()
{
    const juce::ScopedLock sl(proc.stateLock);
    listedPresetIndices = proc.getPresetIndicesForActivePack();
    globalPresetBox.clear(juce::dontSendNotification);
    globalPresetBox.addItem("DEFAULT", 1);

    int selId = 1;
    for (int i = 0; i < static_cast<int>(listedPresetIndices.size()); ++i)
    {
        const auto& pr = proc.embeddedPresets[static_cast<size_t>(listedPresetIndices[static_cast<size_t>(i)])];
        globalPresetBox.addItem(pr.name, i + 2);
        if (proc.currentPresetName.equalsIgnoreCase(pr.name)) selId = i + 2;
    }
    globalPresetBox.setSelectedId(selId, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshSourceWorkspace()
{
    const juce::ScopedLock sl(proc.stateLock);
    const int pIdx = sourcePackBox.getSelectedId() - 1;

    std::vector<CustomCategoryListPanel::Item> catItems;
    if (pIdx >= 0 && pIdx < static_cast<int>(proc.userPacks.size()))
    {
        const auto& pk = proc.userPacks[static_cast<size_t>(pIdx)];
        for (int i = 0; i < static_cast<int>(pk.categories.size()); ++i)
        {
            const auto& c = pk.categories[static_cast<size_t>(i)];
            if (c.keySection == activeSourceSection)
                catItems.push_back({ i, c.name, static_cast<int>(c.sampleUids.size()) });
        }
    }

    categoryListPanel.setItems(catItems, selectedCategoryIdxInPack);
    selectedCategoryIdxInPack = categoryListPanel.getSelectedCatIndexInPack();

    if (pIdx >= 0 && pIdx < static_cast<int>(proc.userPacks.size()) &&
        selectedCategoryIdxInPack >= 0 && selectedCategoryIdxInPack < static_cast<int>(proc.userPacks[static_cast<size_t>(pIdx)].categories.size()))
    {
        const auto& cat = proc.userPacks[static_cast<size_t>(pIdx)].categories[static_cast<size_t>(selectedCategoryIdxInPack)];
        std::vector<WideSampleWorkspace::SampleRow> rows;
        for (const auto& uid : cat.sampleUids)
        {
            auto it = proc.sampleRegistry.find(uid);
            if (it != proc.sampleRegistry.end())
                rows.push_back({ uid, it->second.displayName + it->second.fileExt, it->second.isEmbeddedInEnx() });
        }
        const juce::String hdr = cat.name + "  —  " + juce::String(rows.size()) + " SAMPLES  (DRAG & DROP WAVs OR FOLDER)";
        sampleWorkspace.setData(true, hdr, rows);
    }
    else
    {
        sampleWorkspace.setData(false, "NO CATEGORY SELECTED", {});
    }
}

void EnsembleXAudioProcessorEditor::refreshSlotComboChoices()
{
    const juce::ScopedLock sl(proc.stateLock);
    activeSlotCatalog = proc.getFilteredCatalogForCurrentPack();
    const bool showPackSubMenus = proc.activePackName.equalsIgnoreCase("ALL") && proc.userPacks.size() > 1;

    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& cb = slotRows[static_cast<size_t>(s)].sampleBox;
        cb.clear(juce::dontSendNotification);
        cb.addItem("-- EMPTY --", 1);

        if (showPackSubMenus)
        {
            auto* rootMenu = cb.getRootMenu();
            for (const auto& pk : proc.userPacks)
            {
                juce::PopupMenu sub;
                for (int i = 0; i < static_cast<int>(activeSlotCatalog.size()); ++i)
                {
                    const auto& e = activeSlotCatalog[static_cast<size_t>(i)];
                    if (e.packName.equalsIgnoreCase(pk.name))
                        sub.addItem(i + 2, "[" + e.categoryName + "] " + e.displayName);
                }
                if (sub.getNumItems() > 0)
                    rootMenu->addSubMenu(pk.name, sub);
            }
        }
        else
        {
            for (int i = 0; i < static_cast<int>(activeSlotCatalog.size()); ++i)
            {
                const auto& e = activeSlotCatalog[static_cast<size_t>(i)];
                cb.addItem("[" + e.categoryName + "] " + e.displayName, i + 2);
            }
        }
    }
    refreshGroupsPageFromState();
}

void EnsembleXAudioProcessorEditor::syncQuickEqSlidersFromProcessor()
{
    eqQuickOnBtn.setToggleState(proc.masterEQ.enabled, juce::dontSendNotification);
    quickLowSlider.setValue(proc.masterEQ.lowGainDb, juce::dontSendNotification);
    quickMidSlider.setValue(proc.masterEQ.lowMidGainDb, juce::dontSendNotification);
    quickHighSlider.setValue(proc.masterEQ.highGainDb, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshGroupsPageFromState()
{
    const juce::ScopedLock sl(proc.stateLock);
    const int gIdx = juce::jlimit(0, kTotalGroupBanks - 1, proc.selectedGroup.load());
    lastSeenSelectedGroup = gIdx;

    const auto& grp = proc.groups[static_cast<size_t>(gIdx)];
    const bool isFxBank = (gIdx == kFXGroupIndex);

    if (isFxBank)
        grpNameLabel.setText("C7..E8  (IMPACTS / FX)", juce::dontSendNotification);
    else
    {
        const auto& pair = getGroupKeyPairs()[static_cast<size_t>(gIdx)];
        grpNameLabel.setText(juce::String(pair.label) + "  (" + pair.roleName + ")", juce::dontSendNotification);
    }

    grpMuteBtn.setToggleState(grp.mute, juce::dontSendNotification);
    grpSoloBtn.setToggleState(grp.solo, juce::dontSendNotification);

    // Sync Per-Group PERFORM Bar
    for (int m = 0; m < 6; ++m)
    {
        perfModeBtns[static_cast<size_t>(m)].setToggleState(!isFxBank && grp.performMode == m, juce::dontSendNotification);
        perfModeBtns[static_cast<size_t>(m)].setEnabled(!isFxBank);
    }
    perfSyncBtn.setToggleState(grp.performSync, juce::dontSendNotification);
    perfSyncBtn.setEnabled(!isFxBank);
    perfRateBox.setSelectedId(juce::jlimit(1, 6, grp.performRateIdx + 1), juce::dontSendNotification);
    perfRateBox.setEnabled(!isFxBank);
    perfDepthSlider.setValue(grp.performDepth, juce::dontSendNotification);
    perfDepthSlider.setEnabled(!isFxBank);

    lowFilterDot.setToggleState(grp.lowFilterOn, juce::dontSendNotification);
    lowFilterTypeBox.setSelectedId(grp.lowFilterMode + 1, juce::dontSendNotification);
    lowFilterFreq.setValue(grp.lowFilterFreq, juce::dontSendNotification);
    lowFilterGainRes.setValue(grp.lowFilterGainRes, juce::dontSendNotification);

    highFilterDot.setToggleState(grp.highFilterOn, juce::dontSendNotification);
    highFilterTypeBox.setSelectedId(grp.highFilterMode + 1, juce::dontSendNotification);
    highFilterFreq.setValue(grp.highFilterFreq, juce::dontSendNotification);
    highFilterGainRes.setValue(grp.highFilterGainRes, juce::dontSendNotification);

    grpEnvOnBtn.setToggleState(grp.envOn, juce::dontSendNotification);
    grpAttSlider.setValue(grp.attackMs, juce::dontSendNotification);
    grpRelSlider.setValue(grp.releaseMs, juce::dontSendNotification);

    unityOnDot.setToggleState(grp.unityOn, juce::dontSendNotification);
    grpPitchSlider.setValue(grp.groupPitch, juce::dontSendNotification);
    grpUnitySlider.setValue(grp.unity, juce::dontSendNotification);
    grpVolSlider.setValue(grp.groupVolume, juce::dontSendNotification);

    grpMicOffSliders[0].setValue(grp.micClose, juce::dontSendNotification);
    grpMicOffSliders[1].setValue(grp.micMid,   juce::dontSendNotification);
    grpMicOffSliders[2].setValue(grp.micFar,   juce::dontSendNotification);
    grpMicOffSliders[3].setValue(grp.micRoom,  juce::dontSendNotification);

    // Dynamic Non-Repeating USE: Dropdown synced to unlimited custom categories!
    const auto useChoices = proc.getDynamicUseChoices(gIdx);
    createUseBox.clear(juce::dontSendNotification);
    for (int i = 0; i < static_cast<int>(useChoices.size()); ++i)
        createUseBox.addItem("USE: " + useChoices[static_cast<size_t>(i)].label, i + 1);

    createNumBox.setSelectedId(juce::jlimit(1, 10, grp.createNumInstruments), juce::dontSendNotification);
    if (!useChoices.empty())
        createUseBox.setSelectedId(juce::jlimit(1, static_cast<int>(useChoices.size()), grp.createUseIndex + 1), juce::dontSendNotification);
    createPitchBox.setSelectedId(juce::jlimit(1, static_cast<int>(getPitchRandSpecs().size()), grp.createPitchIdx + 1), juce::dontSendNotification);
    createPanBox.setSelectedId(juce::jlimit(1, getPanningModeNames().size(), grp.createPanMode + 1), juce::dontSendNotification);

    const auto& fxDefs = getFXKeyDefs();
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const auto& slot = grp.slots[static_cast<size_t>(s)];
        auto& row = slotRows[static_cast<size_t>(s)];

        row.numLbl.setText(isFxBank ? fxDefs[static_cast<size_t>(s)].noteLabel : juce::String(s + 1), juce::dontSendNotification);

        int matchId = 1;
        if (slot.sampleId.isNotEmpty())
        {
            for (int i = 0; i < static_cast<int>(activeSlotCatalog.size()); ++i)
                if (activeSlotCatalog[static_cast<size_t>(i)].uid == slot.sampleId) { matchId = i + 2; break; }
        }
        row.sampleBox.setSelectedId(matchId, juce::dontSendNotification);
        row.sizeTag.setText(slot.categoryTag.substring(0, 6), juce::dontSendNotification);
        row.lockBtn.setToggleState(slot.locked, juce::dontSendNotification);
        row.muteBtn.setToggleState(slot.mute, juce::dontSendNotification);
        row.soloBtn.setToggleState(slot.solo, juce::dontSendNotification);
        row.volSlider.setValue(slot.volume, juce::dontSendNotification);
        row.panSlider.setValue(slot.pan, juce::dontSendNotification);
        row.tuneSlider.setValue(slot.tuneSemi, juce::dontSendNotification);
    }
    repaint();
}

void EnsembleXAudioProcessorEditor::timerCallback()
{
    keyboardStrip.tickAnimation();
    if (fullEqOpen) fullEqualizerPanel.repaint();

    const float cpu = proc.cpuUsagePercent.load();
    const double ramMb = static_cast<double>(proc.loadedRamBytes.load()) / (1024.0 * 1024.0);
    telemetryLabel.setText("CPU " + juce::String(cpu, 1) + "%  |  RAM " + juce::String(ramMb, 1) + " MB", juce::dontSendNotification);

    if (proc.selectedGroup.load() != lastSeenSelectedGroup)
    {
        refreshGroupsPageFromState();
        keyboardStrip.repaint();
    }
}

void EnsembleXAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto& t = lnf.getTheme();
    const float scale = (proc.uiScaleMode.load() == 0) ? 0.75f : (proc.uiScaleMode.load() == 1 ? 1.0f : 1.25f);
    g.addTransform(juce::AffineTransform::scale(scale));

    g.fillAll(t.bg);

    if (t.style == ThemeVisualStyle::PaperSketch)
    {
        g.setColour(t.border.withAlpha(0.045f));
        for (int y = 0; y < kBaseH; y += 5) g.drawHorizontalLine(y, 0.0f, static_cast<float>(kBaseW));
    }
    else if (t.style == ThemeVisualStyle::TechnicalGrid)
    {
        g.setColour(t.border.withAlpha(0.14f));
        for (int y = 0; y < kBaseH; y += 20) g.drawHorizontalLine(y, 0.0f, static_cast<float>(kBaseW));
        for (int x = 0; x < kBaseW; x += 20) g.drawVerticalLine(x, 0.0f, static_cast<float>(kBaseH));
    }

    // --- Header (Height 58px) ---
    g.setColour(t.panel);
    g.fillRect(0, 0, kBaseW, 58);
    g.setColour(t.border);
    g.drawHorizontalLine(58, 0.0f, static_cast<float>(kBaseW));

    juce::Rectangle<float> badge(14.0f, 11.0f, 36.0f, 36.0f);
    g.setColour(t.style == ThemeVisualStyle::NeonCyber ? t.accent : t.ink);
    g.fillRoundedRectangle(badge, 6.0f);
    g.setColour(t.bg);
    g.setFont(makeUIFont(19.0f, true));
    g.drawText("N6", badge, juce::Justification::centred);

    g.setColour(t.ink);
    g.setFont(makeUIFont(26.0f, true));
    g.drawText("ENSEMBLE X", 58, 13, 162, 32, juce::Justification::centredLeft);

    g.setColour(t.accent);
    g.setFont(makeUIFont(12.0f, true));
    g.drawText("v1.0.4", 214, 24, 48, 18, juce::Justification::centredLeft);

    const float panelRad = (t.style == ThemeVisualStyle::ModernFlat || t.style == ThemeVisualStyle::NeonCyber) ? 9.0f : 7.0f;

    if (currentPage == 0)
    {
        g.setColour(t.border.withAlpha(0.16f));
        const float midY = 124.0f;
        for (int i = 0; i < 64; ++i)
        {
            const float x = 24.0f + static_cast<float>(i) * 12.0f;
            if (x > 220.0f && x < 592.0f) continue;
            const float env = std::sin(static_cast<float>(i) * 0.25f) * std::cos(static_cast<float>(i) * 0.13f);
            const float h = 8.0f + 36.0f * std::abs(env);
            g.drawLine(x, midY - h, x, midY + h, 1.3f);
        }

        if (!fullEqOpen)
        {
            juce::Rectangle<float> eqBox(14.0f, 194.0f, 254.0f, 298.0f);
            juce::Rectangle<float> micBox(274.0f, 194.0f, 264.0f, 298.0f);
            juce::Rectangle<float> revBox(544.0f, 194.0f, 254.0f, 298.0f);

            for (const auto& box : { eqBox, micBox, revBox })
            {
                g.setColour(t.panel);
                g.fillRoundedRectangle(box, panelRad);
                g.setColour(t.border);
                g.drawRoundedRectangle(box, panelRad, 1.7f);
            }

            g.setColour(t.ink);
            g.setFont(makeUIFont(15.0f, true));
            g.drawText("EQUALIZER", eqBox.withHeight(34.0f).withTrimmedRight(30.0f), juce::Justification::centred);
            g.drawText("MIXER",     micBox.withHeight(34.0f), juce::Justification::centred);
            g.drawText("REVERB",    revBox.withHeight(34.0f).withTrimmedRight(30.0f), juce::Justification::centred);

            g.setColour(t.inkMuted);
            g.setFont(makeUIFont(9.5f, true));
            g.drawText("LOW",       24, 304, 74, 14, juce::Justification::centred);
            g.drawText("MID",      104, 304, 74, 14, juce::Justification::centred);
            g.drawText("HIGH",     184, 304, 74, 14, juce::Justification::centred);
            g.drawText("DRIVE",     24, 418, 74, 14, juce::Justification::centred);
            g.drawText("WIDTH",    104, 418, 74, 14, juce::Justification::centred);
            g.drawText("VEL > VOL",184, 418, 74, 14, juce::Justification::centred);

            const char* micNames[4] = { "CLOSE", "MID", "FAR", "ROOM" };
            for (int m = 0; m < 4; ++m)
                g.drawText(micNames[m], 284 + m * 62, 228, 54, 16, juce::Justification::centred);

            g.drawText("MIX",       554, 308, 234, 16, juce::Justification::centred);
            g.drawText("PRE DELAY", 554, 434,  74, 16, juce::Justification::centred);
            g.drawText("SIZE",      634, 434,  74, 16, juce::Justification::centred);
            g.drawText("FILTER",    714, 434,  74, 16, juce::Justification::centred);
        }
    }
    else if (currentPage == 1)
    {
        juce::Rectangle<float> rack(14.0f, 62.0f, 784.0f, 214.0f);
        g.setColour(t.panel); g.fillRoundedRectangle(rack, panelRad);
        g.setColour(t.border); g.drawRoundedRectangle(rack, panelRad, 1.7f);

        g.setColour(t.ink); g.setFont(makeUIFont(9.0f, true));
        g.drawText("10 DRUM LAYERS", 22, 65, 220, 14, juce::Justification::centredLeft);
        g.drawText("TAG",    294, 65, 42, 14, juce::Justification::centred);
        g.drawText("L  M  S",340, 65, 66, 14, juce::Justification::centred);
        g.drawText("VOLUME", 412, 65, 120, 14, juce::Justification::centred);
        g.drawText("PAN",    540, 65, 120, 14, juce::Justification::centred);
        g.drawText("TUNE",   668, 65, 120, 14, juce::Justification::centred);

        juce::Rectangle<float> midBar(14.0f, 280.0f, 784.0f, 28.0f);
        g.setColour(t.panelAlt); g.fillRoundedRectangle(midBar, 6.0f);
        g.setColour(t.border); g.drawRoundedRectangle(midBar, 6.0f, 1.4f);

        // Per-Group PERFORM Bar Background
        juce::Rectangle<float> perfBar(14.0f, 312.0f, 784.0f, 30.0f);
        g.setColour(t.panel); g.fillRoundedRectangle(perfBar, 6.0f);
        g.setColour(t.border); g.drawRoundedRectangle(perfBar, 6.0f, 1.5f);

        g.setColour(t.ink); g.setFont(makeUIFont(10.5f, true));
        g.drawText("PERFORM", 22, 316, 62, 22, juce::Justification::centredLeft);
        g.setColour(t.inkMuted); g.setFont(makeUIFont(9.0f, true));
        g.drawText("DEPTH", 610, 316, 46, 22, juce::Justification::centredRight);

        juce::Rectangle<float> bLeft(14.0f, 346.0f, 250.0f, 146.0f);
        juce::Rectangle<float> bMid(270.0f, 346.0f, 272.0f, 146.0f);
        juce::Rectangle<float> bRight(548.0f, 346.0f, 250.0f, 146.0f);
        for (const auto& box : { bLeft, bMid, bRight })
        {
            g.setColour(t.panel); g.fillRoundedRectangle(box, panelRad);
            g.setColour(t.border); g.drawRoundedRectangle(box, panelRad, 1.7f);
        }

        const int gIdx = proc.selectedGroup.load();
        const bool isBlackPerc = (gIdx < kNumDrumGroups) && getGroupKeyPairs()[static_cast<size_t>(gIdx)].isBlackPair;
        const juce::String creatorTitle = (gIdx == kFXGroupIndex) ? "IMPACTS / FX CREATOR"
                                        : (isBlackPerc ? "PERC GROUP CREATOR" : "DRUM GROUP CREATOR");

        g.setColour(t.ink); g.setFont(makeUIFont(10.5f, true));
        g.drawText("FILTER / SHELF", 20, 350, 152, 18, juce::Justification::centred);
        g.drawText("ENVELOPE",      174, 350,  70, 18, juce::Justification::centredLeft);
        g.drawText(creatorTitle,     bRight.withHeight(22.0f), juce::Justification::centred);

        g.setColour(t.border.withAlpha(0.28f));
        g.drawVerticalLine(172, 354.0f, 486.0f);

        g.setColour(t.inkMuted); g.setFont(makeUIFont(8.5f, true));
        g.drawText("FREQ",    24, 408, 66, 12, juce::Justification::centred);
        g.drawText("GAIN/R",  24, 478, 66, 12, juce::Justification::centred);
        g.drawText("FREQ",    98, 408, 66, 12, juce::Justification::centred);
        g.drawText("GAIN/R",  98, 478, 66, 12, juce::Justification::centred);
        g.drawText("ATTACK", 180, 418, 78, 12, juce::Justification::centred);
        g.drawText("RELEASE",180, 478, 78, 12, juce::Justification::centred);

        g.drawText("PITCH",  276, 352, 82, 14, juce::Justification::centred);
        g.drawText("UNITY",  362, 352, 68, 14, juce::Justification::centred);
        g.drawText("VOLUME", 454, 352, 82, 14, juce::Justification::centred);
        g.drawText("MIC OFFSET (CLOSE / MID / FAR / ROOM)", 274, 477, 264, 12, juce::Justification::centred);
    }
    else if (currentPage == 2)
    {
        juce::Rectangle<float> bankBar(14.0f, 64.0f, 784.0f, 34.0f);
        juce::Rectangle<float> pkBar(14.0f, 102.0f, 784.0f, 34.0f);
        juce::Rectangle<float> leftCatPanel(14.0f, 142.0f, 236.0f, 250.0f);
        juce::Rectangle<float> pm(14.0f, 398.0f, 784.0f, 48.0f);
        juce::Rectangle<float> rl(14.0f, 452.0f, 784.0f, 138.0f);

        for (const auto& box : { bankBar, pkBar })
        {
            g.setColour(t.panelAlt); g.fillRoundedRectangle(box, 6.0f);
            g.setColour(t.border); g.drawRoundedRectangle(box, 6.0f, 1.5f);
        }
        for (const auto& box : { leftCatPanel, pm, rl })
        {
            g.setColour(t.panel); g.fillRoundedRectangle(box, panelRad);
            g.setColour(t.border); g.drawRoundedRectangle(box, panelRad, 1.7f);
        }

        g.setColour(t.ink); g.setFont(makeUIFont(10.5f, true));
        g.drawText("CATEGORIES (CUSTOM)", leftCatPanel.withHeight(22.0f), juce::Justification::centred);
        g.drawText("PRESET MANAGER (EMBEDDED INSIDE .ENX SOUNDBANK)", pm.withHeight(18.0f), juce::Justification::centred);
        g.drawText("SINGLE-HIT REALISM ENGINE", rl.withHeight(20.0f), juce::Justification::centred);

        g.setColour(t.inkMuted); g.setFont(makeUIFont(9.0f, true));
        const char* rLabels[6] = { "FAKE RR PITCH", "FAKE RR TONE", "HUMANIZE MS", "RANDOM VOL", "START OFFSET", "VEL TO TONE" };
        for (int i = 0; i < 6; ++i)
            g.drawText(rLabels[i], 30 + i * 126, 568, 118, 16, juce::Justification::centred);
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
    settingsPopover.setBounds(556, 54, 242, 162);
    settingsTitleLbl.setBounds(8, 6, 226, 18);
    settingsThemeLbl.setBounds(12, 26, 218, 14);
    themeBox.setBounds(12, 42, 218, 26);
    setDefaultThemeBtn.setBounds(12, 74, 218, 24);
    settingsScaleLbl.setBounds(12, 104, 218, 14);
    scale75Btn.setBounds(12, 122, 68, 26);
    scale100Btn.setBounds(87, 122, 68, 26);
    scale125Btn.setBounds(162, 122, 68, 26);

    // --- Pages & Keyboard ---
    pageGlobal.setBounds(0, 0, kBaseW, kBaseH);
    pageGroups.setBounds(0, 0, kBaseW, kBaseH);
    pageSource.setBounds(0, 0, kBaseW, kBaseH);
    keyboardStrip.setBounds(14, 498, 784, 92);

    // --- PAGE 1: GLOBAL ---
    globalPackBox.setBounds(316, 70, 180, 26);
    globalPresetBox.setBounds(268, 106, 276, 36);

    leftEqExpandBtn.setBounds(16, 154, 36, 34);
    rightPianoRamBtn.setBounds(760, 154, 36, 34);
    loadUnloadPianoCard.setBounds(206, 102, 400, 86);
    fullEqualizerPanel.setBounds(14, 194, 784, 298);

    eqQuickOnBtn.setBounds(210, 202, 42, 20);
    quickLowSlider.setBounds(29, 238, 64, 64);
    quickMidSlider.setBounds(109, 238, 64, 64);
    quickHighSlider.setBounds(189, 238, 64, 64);

    driveOnDot.setBounds(54, 336, 14, 14);
    widthOnDot.setBounds(134, 336, 14, 14);
    driveSlider.setBounds(29, 352, 64, 64);
    widthSlider.setBounds(109, 352, 64, 64);
    velVolSlider.setBounds(189, 352, 64, 64);
    monoBassBtn.setBounds(32, 452, 218, 28);

    for (int m = 0; m < 4; ++m)
    {
        const int mx = 284 + m * 62;
        micFaders[static_cast<size_t>(m)].setBounds(mx + 12, 248, 30, 198);
        micMuteBtns[static_cast<size_t>(m)].setBounds(mx + 2, 454, 24, 24);
        micSoloBtns[static_cast<size_t>(m)].setBounds(mx + 28, 454, 24, 24);
    }

    revOnBtn.setBounds(740, 202, 42, 20);
    revModeBox.setBounds(556, 238, 230, 28);
    revMixSlider.setBounds(556, 280, 230, 24);
    revPreSlider.setBounds(558, 362, 66, 66);
    revSizeSlider.setBounds(638, 362, 66, 66);
    revFilterSlider.setBounds(718, 362, 66, 66);

    // --- PAGE 2: GROUPS ---
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const int ry = 81 + s * 19;
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setBounds(18, ry, 22, 17);
        r.playBtn.setBounds(41, ry, 20, 17);
        r.sampleBox.setBounds(63, ry, 228, 17);
        r.sizeTag.setBounds(294, ry, 42, 17);
        r.lockBtn.setBounds(340, ry, 20, 17);
        r.muteBtn.setBounds(362, ry, 20, 17);
        r.soloBtn.setBounds(384, ry, 20, 17);
        r.volSlider.setBounds(410, ry, 124, 17);
        r.panSlider.setBounds(538, ry, 124, 17);
        r.tuneSlider.setBounds(666, ry, 124, 17);
    }

    grpPrevBtn.setBounds(20, 283, 24, 22);
    grpNameLabel.setBounds(46, 283, 186, 22);
    grpNextBtn.setBounds(234, 283, 24, 22);
    grpMuteBtn.setBounds(266, 283, 24, 22);
    grpSoloBtn.setBounds(294, 283, 24, 22);
    grpClearBtn.setBounds(330, 283, 58, 22);
    grpCopyBtn.setBounds(394, 283, 58, 22);
    grpPasteBtn.setBounds(458, 283, 58, 22);
    selectViaMidiBtn.setBounds(634, 283, 156, 22);

    // Per-Group PERFORM Bar
    for (int m = 0; m < 6; ++m)
        perfModeBtns[static_cast<size_t>(m)].setBounds(88 + m * 60, 316, 56, 22);
    perfSyncBtn.setBounds(456, 317, 68, 20);
    perfRateBox.setBounds(528, 316, 74, 22);
    perfDepthSlider.setBounds(658, 317, 130, 20);

    // Bottom 3 Panels
    lowFilterDot.setBounds(20, 372, 14, 14);
    lowFilterFreq.setBounds(36, 370, 42, 38);
    lowFilterTypeBox.setBounds(22, 420, 70, 18);
    lowFilterGainRes.setBounds(36, 440, 42, 38);

    highFilterDot.setBounds(96, 372, 14, 14);
    highFilterFreq.setBounds(112, 370, 42, 38);
    highFilterTypeBox.setBounds(98, 420, 70, 18);
    highFilterGainRes.setBounds(112, 440, 42, 38);

    envGlobeBtn.setBounds(240, 350, 18, 18);
    grpEnvOnBtn.setBounds(178, 370, 34, 16);
    grpAttSlider.setBounds(200, 376, 44, 40);
    grpRelSlider.setBounds(200, 436, 44, 40);

    unityOnDot.setBounds(354, 351, 14, 14);
    unityGlobeBtn.setBounds(424, 349, 18, 18);
    grpPitchSlider.setBounds(286, 370, 60, 58);
    grpUnitySlider.setBounds(376, 370, 60, 58);
    grpVolSlider.setBounds(466, 370, 60, 58);

    for (int m = 0; m < 4; ++m)
        grpMicOffSliders[static_cast<size_t>(m)].setBounds(284 + m * 64, 434, 44, 42);

    diceNumBtn.setBounds(556, 372, 22, 20);   createNumBox.setBounds(582, 372, 208, 20);
    diceUseBtn.setBounds(556, 396, 22, 20);   createUseBox.setBounds(582, 396, 208, 20);
    dicePitchBtn.setBounds(556, 420, 22, 20); createPitchBox.setBounds(582, 420, 208, 20);
    dicePanBtn.setBounds(556, 444, 22, 20);   createPanBox.setBounds(582, 444, 208, 20);
    createGroupDiceBtn.setBounds(556, 468, 234, 20);

    // --- PAGE 3: PRO SPLIT-VIEW SOURCE ---
    loadEnxBtn.setBounds(20, 68, 88, 26);
    saveEnxBtn.setBounds(114, 68, 148, 26);
    saveAsEnxBtn.setBounds(268, 68, 78, 26);
    enxStatusBadge.setBounds(354, 68, 168, 26);
    enxFileNameLabel.setBounds(530, 68, 260, 26);

    sourcePackBox.setBounds(20, 106, 174, 26);
    newPackNameEditor.setBounds(200, 106, 176, 26);
    newPackBtn.setBounds(382, 106, 94, 26);
    deletePackBtn.setBounds(482, 106, 48, 26);
    openBankDirBtn.setBounds(650, 106, 140, 26);

    secDrumsBtn.setBounds(20, 166, 72, 24);
    secPercBtn.setBounds(96, 166, 72, 24);
    secFxBtn.setBounds(172, 166, 72, 24);
    categoryListPanel.setBounds(20, 194, 224, 134);
    catNameEditor.setBounds(20, 332, 224, 24);
    addCatBtn.setBounds(20, 360, 74, 24);
    renameCatBtn.setBounds(98, 360, 76, 24);
    delCatBtn.setBounds(178, 360, 66, 24);

    sampleWorkspace.setBounds(256, 142, 542, 250);

    presetNameEditor.setBounds(22, 417, 256, 24);
    presetTargetPackBox.setBounds(284, 417, 150, 24);
    savePresetBtn.setBounds(442, 417, 112, 24);
    overwritePresetBtn.setBounds(560, 417, 112, 24);
    deletePresetBtn.setBounds(678, 417, 112, 24);

    rrPitchSlider.setBounds(44, 482, 86, 82);
    rrToneSlider.setBounds(170, 482, 86, 82);
    humanMsSlider.setBounds(296, 482, 86, 82);
    randVolSlider.setBounds(422, 482, 86, 82);
    startOffSlider.setBounds(548, 482, 86, 82);
    velToneSlider.setBounds(674, 482, 86, 82);
}
