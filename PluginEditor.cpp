#include "PluginEditor.h"

using namespace EnsembleX;

// =========================================================================
// Multi-Style LookAndFeel (Classic-to-Modern Themes + WIDTH Center-Out Ring)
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

    // Outer track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius + 3.2f, radius + 3.2f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(theme.sliderTrack);
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc (ONLY WIDTH expands symmetrically from 12 o'clock Center-Out!)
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

    // Knob Body styled per Classic-to-Modern Theme
    if (theme.style == ThemeVisualStyle::ClassicHardware)
    {
        // Metallic / Analog Hardware Gradient Knob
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
        // Sleek Modern Flat / Neon Knob
        g.setColour(theme.knobFill);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.style == ThemeVisualStyle::NeonCyber ? theme.accent.withAlpha(0.75f) : theme.border);
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.4f);
    }
    else
    {
        // Paper Sketch / Blueprint Draft Ink Knob
        g.setColour(theme.border.withAlpha(0.14f));
        g.fillEllipse(cx - radius + 1.2f, cy - radius + 1.8f, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.knobFill);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(theme.border);
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.8f);
    }

    // Pointer line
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

        juce::Rectangle<float> thumb(clampedPos - 4.5f, cy - 6.0f, 9.0f, 12.0f);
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
    const float pillH = std::min(17.0f, area.getHeight() - 2.0f);
    const float pillW = pillH * 1.95f;
    juce::Rectangle<float> pill(area.getX() + 1.0f, area.getCentreY() - pillH * 0.5f, pillW, pillH);

    juce::Colour trackCol = on ? theme.accent : theme.sliderTrack;
    if (isHovered) trackCol = trackCol.brighter(0.08f);

    g.setColour(trackCol);
    g.fillRoundedRectangle(pill, pillH * 0.5f);
    g.setColour(theme.border);
    g.drawRoundedRectangle(pill, pillH * 0.5f, 1.5f);

    const float d = pillH - 4.2f;
    const float thumbX = on ? (pill.getRight() - d - 2.1f) : (pill.getX() + 2.1f);
    const float thumbY = pill.getCentreY() - d * 0.5f;
    g.setColour(theme.knobFill);
    g.fillEllipse(thumbX, thumbY, d, d);
    g.setColour(theme.border);
    g.drawEllipse(thumbX, thumbY, d, d, 1.3f);

    const auto text = button.getButtonText();
    if (text.isNotEmpty())
    {
        g.setColour(theme.ink);
        g.setFont(makeUIFont(10.0f, true));
        g.drawText(text, area.withTrimmedLeft(pillW + 5.0f), juce::Justification::centredLeft);
    }
}

// =========================================================================
// VectorIconButton (Gear, EQ Wave, Mini Piano, Dice, Globe, Small ON Dot)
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
// LoadUnloadPianoCard (Mini Piano Card to Load/Unload Groups from RAM)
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

    // Clip LED Indicator right beside OUTPUT!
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

    place(lmFreq, 2, 68, 56, 12); lmBW.setBounds(2 * colW + 4, 148, 46, 46); place(lmGain, 2, 190, 56, 12);
    place(hmFreq, 3, 68, 56, 12); hmBW.setBounds(3 * colW + 4, 148, 46, 46); place(hmGain, 3, 190, 56, 12);

    place(hiFreq, 4, 68, 60); hiShapeBtn.setBounds(4 * colW + (colW - 44) / 2, 152, 44, 22); place(hiGain, 4, 190, 60);
    place(lpCut,  5, 68, 60); lpPoleBtn.setBounds(5 * colW + (colW - 38) / 2, 152, 38, 22); place(lpRes, 5, 190, 60);

    place(outGain, 6, 112, 92);
}

// =========================================================================
// ManualDropZoneBox (SOURCE Page 5 Manual Drag & Drop Category Boxes)
// =========================================================================

ManualDropZoneBox::ManualDropZoneBox(int boxSlotIdx, bool isFxBox)
    : boxIdx(boxSlotIdx), fxBox(isFxBox)
{
    titleEditor.setJustification(juce::Justification::centred);
    titleEditor.setFont(makeUIFont(10.5f, true));
    titleEditor.setReadOnly(isFxBox);
    titleEditor.onReturnKey = [this] { if (onTitleRenamed) onTitleRenamed(boxIdx, titleEditor.getText()); };
    titleEditor.onFocusLost = [this] { if (onTitleRenamed) onTitleRenamed(boxIdx, titleEditor.getText()); };
    addAndMakeVisible(titleEditor);

    listBox.setModel(this);
    listBox.setRowHeight(20);
    addChildComponent(listBox); // Shown automatically when samples are added so empty Drag & Drop prompt stays visible!

    countLabel.setFont(makeUIFont(9.0f, true));
    countLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(countLabel);

    addBtn.onClick = [this] { if (onAddClicked) onAddClicked(boxIdx); };
    clrBtn.onClick = [this] { if (onClearClicked) onClearClicked(boxIdx); };
    addAndMakeVisible(addBtn);
    addAndMakeVisible(clrBtn);
}

void ManualDropZoneBox::setTheme(const EnsembleTheme& t)
{
    theme = t;
    titleEditor.setColour(juce::TextEditor::backgroundColourId, fxBox ? theme.accent.withAlpha(0.25f) : theme.panelAlt);
    titleEditor.setColour(juce::TextEditor::textColourId, theme.ink);
    titleEditor.setColour(juce::TextEditor::outlineColourId, theme.border.withAlpha(0.5f));
    listBox.setColour(juce::ListBox::backgroundColourId, theme.knobFill);
    repaint();
}

void ManualDropZoneBox::setCategoryData(const juce::String& title, const std::vector<juce::File>& files)
{
    titleEditor.setText(title, juce::dontSendNotification);
    sampleFiles = files;
    countLabel.setText(juce::String(files.size()) + " WAV", juce::dontSendNotification);
    listBox.setVisible(!sampleFiles.empty());
    listBox.updateContent();
    repaint();
}

void ManualDropZoneBox::filesDropped(const juce::StringArray& files, int, int)
{
    dragHover = false;
    if (onFilesDroppedInBox) onFilesDroppedInBox(boxIdx, files);
    repaint();
}

void ManualDropZoneBox::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= static_cast<int>(sampleFiles.size())) return;
    if (selected)
    {
        g.setColour(theme.accent.withAlpha(0.25f));
        g.fillRect(0, 0, width, height);
    }
    g.setColour(theme.ink);
    g.setFont(makeUIFont(9.5f, selected));
    g.drawText(sampleFiles[static_cast<size_t>(row)].getFileNameWithoutExtension(), 4, 0, width - 8, height, juce::Justification::centredLeft, true);
}

void ManualDropZoneBox::listBoxItemClicked(int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < static_cast<int>(sampleFiles.size()) && onFileAudition)
        onFileAudition(sampleFiles[static_cast<size_t>(row)]);
}

void ManualDropZoneBox::paint(juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(0.8f);
    g.setColour(dragHover ? theme.accent.withAlpha(0.16f) : theme.panel);
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(dragHover ? theme.accent : theme.border);
    g.drawRoundedRectangle(b, 6.0f, dragHover ? 2.4f : 1.5f);

    if (sampleFiles.empty())
    {
        g.setColour(theme.inkMuted.withAlpha(0.75f));
        g.setFont(makeUIFont(9.5f, true));
        g.drawFittedText("DRAG & DROP\nWAVs / FOLDER\nHERE", listBox.getBounds().reduced(6), juce::Justification::centred, 3);
    }
}

void ManualDropZoneBox::resized()
{
    auto r = getLocalBounds().reduced(5);
    titleEditor.setBounds(r.removeFromTop(24));
    r.removeFromTop(3);
    auto bottom = r.removeFromBottom(24);
    r.removeFromBottom(3);
    listBox.setBounds(r);

    countLabel.setBounds(bottom.removeFromLeft(44));
    clrBtn.setBounds(bottom.removeFromRight(36));
    bottom.removeFromRight(3);
    addBtn.setBounds(bottom);
}

// =========================================================================
// Main Plugin Editor (ENSEMBLE X v1.0.3)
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
            const int fIdx = id - 2;
            if (fIdx >= 0 && fIdx < static_cast<int>(listedPresetFiles.size()))
            {
                proc.loadPresetFile(listedPresetFiles[static_cast<size_t>(fIdx)]);
                syncQuickEqSlidersFromProcessor();
                fullEqualizerPanel.syncFromProcessor();
                revModeBox.setSelectedId(proc.reverbMode.load() + 1, juce::dontSendNotification);
                revOnBtn.setToggleState(proc.reverbOn.load(), juce::dontSendNotification);
                driveOnDot.setToggleState(proc.driveOn.load(), juce::dontSendNotification);
                widthOnDot.setToggleState(proc.widthOn.load(), juce::dontSendNotification);
                refreshGroupsPageFromState();
            }
        }
    };
    pageGlobal.addAndMakeVisible(globalPackBox);
    pageGlobal.addAndMakeVisible(globalPresetBox);

    // Side Icon Toggles (Full 6-Band EQ & Mini-Piano RAM Load/Unload!)
    leftEqExpandBtn.onClick  = [this] { setFullEqVisible(!fullEqOpen); };
    rightPianoRamBtn.onClick = [this] { setLoadUnloadPianoVisible(!loadUnloadPianoOpen); };
    pageGlobal.addAndMakeVisible(leftEqExpandBtn);
    pageGlobal.addAndMakeVisible(rightPianoRamBtn);

    loadUnloadPianoCard.onRamStateChanged = [this] { keyboardStrip.repaint(); };
    fullEqualizerPanel.onQuickBandsChanged = [this] { syncQuickEqSlidersFromProcessor(); };

    // Quick EQUALIZER (Direct LOW / MID / HIGH + DRIVE [ON dot] + WIDTH [ON dot, Center-Out] + VEL > VOL)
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

    driveAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "drive",  driveSlider);
    widthAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "width",  widthSlider);
    velVolAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "velVol", velVolSlider);

    for (auto* c : std::initializer_list<juce::Component*>{ &eqQuickOnBtn, &quickLowSlider, &quickMidSlider, &quickHighSlider, &driveOnDot, &widthOnDot, &driveSlider, &widthSlider, &velVolSlider })
        pageGlobal.addAndMakeVisible(c);

    // MIXER (CLOSE / MID / FAR / ROOM + M/S only)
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

    // Add expandable cards ON TOP of pageGlobal
    pageGlobal.addChildComponent(loadUnloadPianoCard);
    pageGlobal.addChildComponent(fullEqualizerPanel);

    // =====================================================================
    // PAGE 2: GROUPS (Lock, Dual Filter/Shelf, Globe Env/Unity, 4 Dice)
    // =====================================================================
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setFont(makeUIFont(9.5f, true));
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
                    proc.assignSlotSample(g, s, activeSlotCatalog[static_cast<size_t>(idx)].id);
            }
            refreshGroupsPageFromState();
        };

        r.sizeTag.setFont(makeUIFont(8.5f, true));
        r.sizeTag.setJustificationType(juce::Justification::centred);

        r.lockBtn.setClickingTogglesState(true);
        r.lockBtn.setTooltip("Lock slot so Dice will not replace it");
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

    grpNameLabel.setFont(makeUIFont(11.5f, true));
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

    // ENVELOPE with Global Globe Button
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

    // Center Big 3 + UNITY (ON dot + Globe) + 4 Mic Offsets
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

    // DRUM / PERC GROUP CREATOR (4 Individual Dice + Full Pitch/Pan Lists)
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
    // PAGE 3: SOURCE (Custom Save Folder + 5 Manual Drop-Zone Boxes)
    // =====================================================================
    chooseDataFolderBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Choose Custom Data Folder (Stores Presets & Packs)", proc.getActiveDataFolder());
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc) {
                                     auto f = fc.getResult();
                                     if (f.isDirectory())
                                     {
                                         proc.setCustomDataFolder(f);
                                         refreshDataFolderLabel();
                                         refreshPackDropdowns();
                                         refreshGlobalPresetDropdown();
                                         refreshSourceDropZones();
                                         refreshSlotComboChoices();
                                     }
                                 });
    };
    openDataFolderBtn.onClick = [this] { proc.openDataFolderInExplorer(); };
    dataFolderPathLabel.setFont(makeUIFont(10.5f, true));
    dataFolderPathLabel.setJustificationType(juce::Justification::centredLeft);

    sourcePackBox.onChange = [this] { refreshSourceDropZones(); };
    newPackNameEditor.setTextToShowWhenEmpty("Pack Name (e.g. THAPPU)", juce::Colours::grey);
    newPackNameEditor.setFont(makeUIFont(11.0f, true));
    newPackBtn.onClick = [this] {
        const int idx = proc.createNewUserPack(newPackNameEditor.getText());
        newPackNameEditor.clear();
        refreshPackDropdowns();
        sourcePackBox.setSelectedId(idx + 1, juce::dontSendNotification);
        refreshSourceDropZones();
        refreshSlotComboChoices();
    };
    deletePackBtn.onClick = [this] {
        const int idx = sourcePackBox.getSelectedId() - 1;
        if (idx >= 0)
        {
            proc.deleteUserPack(idx);
            refreshPackDropdowns();
            refreshGlobalPresetDropdown();
            refreshSourceDropZones();
            refreshSlotComboChoices();
        }
    };

    modeDrumsBtn.setToggleState(true, juce::dontSendNotification);
    modeDrumsBtn.onClick = [this] {
        sourceShowingPerc = false;
        modeDrumsBtn.setToggleState(true, juce::dontSendNotification);
        modePercBtn.setToggleState(false, juce::dontSendNotification);
        refreshSourceDropZones();
    };
    modePercBtn.onClick = [this] {
        sourceShowingPerc = true;
        modeDrumsBtn.setToggleState(false, juce::dontSendNotification);
        modePercBtn.setToggleState(true, juce::dontSendNotification);
        refreshSourceDropZones();
    };

    for (auto* c : std::initializer_list<juce::Component*>{ &chooseDataFolderBtn, &openDataFolderBtn, &dataFolderPathLabel, &sourcePackBox, &newPackNameEditor, &newPackBtn, &deletePackBtn, &modeDrumsBtn, &modePercBtn })
        pageSource.addAndMakeVisible(c);

    // 5 Manual Drop Zones (Boxes 0..3 = Drums 0..3 or Perc 4..7; Box 4 = IMPACTS/FX Cat 8)
    for (int i = 0; i < 5; ++i)
    {
        dropZones[static_cast<size_t>(i)] = std::make_unique<ManualDropZoneBox>(i, i == 4);
        auto* dz = dropZones[static_cast<size_t>(i)].get();

        auto mapCat = [this](int boxIdx) -> int {
            if (boxIdx == 4) return kFXCategoryIndex;
            return (sourceShowingPerc ? 4 : 0) + boxIdx;
        };

        dz->onTitleRenamed = [this, mapCat](int boxIdx, const juce::String& newTitle) {
            const int pIdx = sourcePackBox.getSelectedId() - 1;
            if (pIdx >= 0)
            {
                proc.setPackCategoryName(pIdx, mapCat(boxIdx), newTitle);
                refreshSlotComboChoices();
            }
        };
        dz->onFilesDroppedInBox = [this, mapCat](int boxIdx, const juce::StringArray& paths) {
            int pIdx = sourcePackBox.getSelectedId() - 1;
            if (proc.addFilesToPackCategory(pIdx, mapCat(boxIdx), paths) > 0)
            {
                refreshPackDropdowns();
                if (sourcePackBox.getSelectedId() <= 0 && !proc.userPacks.empty())
                    sourcePackBox.setSelectedId(1, juce::dontSendNotification);
                refreshSourceDropZones();
                refreshSlotComboChoices();
            }
        };
        dz->onAddClicked = [this, mapCat](int boxIdx) {
            const int catIdx = mapCat(boxIdx);
            fileChooser = std::make_unique<juce::FileChooser>("Add WAV / AIFF / FLAC Samples", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
            fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
                                     [this, catIdx](const juce::FileChooser& fc) {
                                         juce::StringArray paths;
                                         for (const auto& f : fc.getResults())
                                             paths.add(f.getFullPathName());
                                         if (!paths.isEmpty())
                                         {
                                             int pIdx = sourcePackBox.getSelectedId() - 1;
                                             proc.addFilesToPackCategory(pIdx, catIdx, paths);
                                             refreshPackDropdowns();
                                             if (sourcePackBox.getSelectedId() <= 0 && !proc.userPacks.empty())
                                                 sourcePackBox.setSelectedId(1, juce::dontSendNotification);
                                             refreshSourceDropZones();
                                             refreshSlotComboChoices();
                                         }
                                     });
        };
        dz->onClearClicked = [this, mapCat](int boxIdx) {
            const int pIdx = sourcePackBox.getSelectedId() - 1;
            if (pIdx >= 0)
            {
                proc.clearPackCategory(pIdx, mapCat(boxIdx));
                refreshSourceDropZones();
                refreshSlotComboChoices();
            }
        };
        dz->onFileAudition = [this](const juce::File& f) { proc.auditionFileDirectlyFromUI(f); };

        pageSource.addAndMakeVisible(dz);
    }

    // Creator Preset Manager
    presetNameEditor.setText("NEW PRESET", juce::dontSendNotification);
    presetNameEditor.setFont(makeUIFont(11.5f, true));
    savePresetBtn.onClick = [this] { if (proc.saveNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText())) refreshGlobalPresetDropdown(); };
    overwritePresetBtn.setToggleState(true, juce::dontSendNotification);
    overwritePresetBtn.onClick = [this] { if (proc.saveNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText())) refreshGlobalPresetDropdown(); };
    deletePresetBtn.onClick = [this] { if (proc.deleteNamedPreset(presetNameEditor.getText(), presetTargetPackBox.getText())) refreshGlobalPresetDropdown(); };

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
        const int idx = proc.activeThemeIndex.load();
        proc.saveDefaultThemePreference(idx);
        setDefaultThemeBtn.setButtonText("SAVED!");
    };

    scale75Btn.onClick  = [this] { applyUIScale(0); };
    scale100Btn.onClick = [this] { applyUIScale(1); };
    scale125Btn.onClick = [this] { applyUIScale(2); };

    settingsTitleLbl.setFont(makeUIFont(11.5f, true));
    settingsTitleLbl.setJustificationType(juce::Justification::centred);
    settingsThemeLbl.setFont(makeUIFont(9.0f, true));
    settingsScaleLbl.setFont(makeUIFont(9.0f, true));

    for (auto* c : std::initializer_list<juce::Component*>{ &settingsTitleLbl, &settingsThemeLbl, &themeBox, &setDefaultThemeBtn, &settingsScaleLbl, &scale75Btn, &scale100Btn, &scale125Btn })
        settingsPopover.addAndMakeVisible(c);

    rootCanvas.addChildComponent(settingsPopover);

    // Initial Sync
    refreshDataFolderLabel();
    refreshPackDropdowns();
    refreshGlobalPresetDropdown();
    refreshSourceDropZones();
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
    if (show) setDefaultThemeBtn.setButtonText("SET DEFAULT");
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
    for (auto* c : std::initializer_list<juce::Component*>{ &eqQuickOnBtn, &quickLowSlider, &quickMidSlider, &quickHighSlider, &driveOnDot, &widthOnDot, &driveSlider, &widthSlider, &velVolSlider, &revOnBtn, &revModeBox, &revMixSlider, &revPreSlider, &revSizeSlider, &revFilterSlider })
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

    for (auto* btn : { &leftEqExpandBtn, &rightPianoRamBtn, &driveOnDot, &widthOnDot, &lowFilterDot, &highFilterDot, &envGlobeBtn, &unityOnDot, &unityGlobeBtn, &diceNumBtn, &diceUseBtn, &dicePitchBtn, &dicePanBtn })
        btn->setTheme(t);
    for (auto& dz : dropZones)
        if (dz != nullptr) dz->setTheme(t);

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

void EnsembleXAudioProcessorEditor::refreshDataFolderLabel()
{
    dataFolderPathLabel.setText("DATA FOLDER:  " + proc.getActiveDataFolder().getFullPathName(), juce::dontSendNotification);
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
        sourcePackBox.addItem(name, i + 1);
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
    listedPresetFiles = proc.getPresetsForActivePack();
    globalPresetBox.clear(juce::dontSendNotification);
    globalPresetBox.addItem("DEFAULT", 1);

    int selId = 1;
    for (int i = 0; i < static_cast<int>(listedPresetFiles.size()); ++i)
    {
        const auto disp = listedPresetFiles[static_cast<size_t>(i)].getFileNameWithoutExtension().toUpperCase();
        globalPresetBox.addItem(disp, i + 2);
        if (proc.currentPresetName.equalsIgnoreCase(disp)) selId = i + 2;
    }
    globalPresetBox.setSelectedId(selId, juce::dontSendNotification);
}

void EnsembleXAudioProcessorEditor::refreshSourceDropZones()
{
    const juce::ScopedLock sl(proc.stateLock);
    const int pIdx = sourcePackBox.getSelectedId() - 1;
    const auto defNames = getDefaultCategoryNames();

    for (int i = 0; i < 5; ++i)
    {
        const int catIdx = (i == 4) ? kFXCategoryIndex : ((sourceShowingPerc ? 4 : 0) + i);
        if (pIdx >= 0 && pIdx < static_cast<int>(proc.userPacks.size()))
        {
            const auto& pk = proc.userPacks[static_cast<size_t>(pIdx)];
            dropZones[static_cast<size_t>(i)]->setCategoryData(pk.categoryNames[static_cast<size_t>(catIdx)],
                                                               pk.categoryFiles[static_cast<size_t>(catIdx)]);
        }
        else
        {
            dropZones[static_cast<size_t>(i)]->setCategoryData(defNames[static_cast<size_t>(catIdx)], {});
        }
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
                        sub.addItem(i + 2, "[" + e.categoryLabel + "] " + e.displayName);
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
                cb.addItem("[" + e.categoryLabel + "] " + e.displayName, i + 2);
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

    if (gIdx == kFXGroupIndex)
        grpNameLabel.setText("C7..E8  (IMPACTS / FX)", juce::dontSendNotification);
    else
    {
        const auto& pair = getGroupKeyPairs()[static_cast<size_t>(gIdx)];
        grpNameLabel.setText(juce::String(pair.label) + "  (" + pair.roleName + ")", juce::dontSendNotification);
    }

    grpMuteBtn.setToggleState(grp.mute, juce::dontSendNotification);
    grpSoloBtn.setToggleState(grp.solo, juce::dontSendNotification);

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

    // Dynamic Non-Repeating USE: Dropdown synced to active pack + white/black key!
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

        row.numLbl.setText(gIdx == kFXGroupIndex ? fxDefs[static_cast<size_t>(s)].noteLabel : juce::String(s + 1), juce::dontSendNotification);

        int matchId = 1;
        if (slot.sampleId.isNotEmpty())
        {
            for (int i = 0; i < static_cast<int>(activeSlotCatalog.size()); ++i)
                if (activeSlotCatalog[static_cast<size_t>(i)].id == slot.sampleId) { matchId = i + 2; break; }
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
    if (fullEqOpen) fullEqualizerPanel.repaint(); // Updates Clip LED smoothly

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

    // Distinct Theme Background Textures (Classic vs Modern!)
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

    // N6 Badge + Large ENSEMBLE X + Snug v1.0.3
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
    g.drawText("v1.0.3", 214, 24, 48, 18, juce::Justification::centredLeft);

    const float panelRad = (t.style == ThemeVisualStyle::ModernFlat || t.style == ThemeVisualStyle::NeonCyber) ? 9.0f : 7.0f;

    if (currentPage == 0)
    {
        // Decorative waveform behind PACK/DEFAULT
        g.setColour(t.border.withAlpha(0.16f));
        const float midY = 126.0f;
        for (int i = 0; i < 64; ++i)
        {
            const float x = 24.0f + static_cast<float>(i) * 12.0f;
            if (x > 220.0f && x < 592.0f) continue;
            const float env = std::sin(static_cast<float>(i) * 0.25f) * std::cos(static_cast<float>(i) * 0.13f);
            const float h = 8.0f + 38.0f * std::abs(env);
            g.drawLine(x, midY - h, x, midY + h, 1.3f);
        }

        if (!fullEqOpen)
        {
            // Tightly spaced 3 Modules: EQUALIZER | MIXER | REVERB
            juce::Rectangle<float> eqBox(14.0f, 198.0f, 254.0f, 294.0f);
            juce::Rectangle<float> micBox(274.0f, 198.0f, 264.0f, 294.0f);
            juce::Rectangle<float> revBox(544.0f, 198.0f, 254.0f, 294.0f);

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
            g.setFont(makeUIFont(10.0f, true));
            g.drawText("LOW",       24, 326, 74, 16, juce::Justification::centred);
            g.drawText("MID",      104, 326, 74, 16, juce::Justification::centred);
            g.drawText("HIGH",     184, 326, 74, 16, juce::Justification::centred);
            g.drawText("DRIVE",     24, 462, 74, 16, juce::Justification::centred);
            g.drawText("WIDTH",    104, 462, 74, 16, juce::Justification::centred);
            g.drawText("VEL > VOL",184, 462, 74, 16, juce::Justification::centred);

            const char* micNames[4] = { "CLOSE", "MID", "FAR", "ROOM" };
            for (int m = 0; m < 4; ++m)
                g.drawText(micNames[m], 284 + m * 62, 234, 54, 16, juce::Justification::centred);

            g.drawText("MIX",       554, 314, 234, 16, juce::Justification::centred);
            g.drawText("PRE DELAY", 554, 462,  74, 16, juce::Justification::centred);
            g.drawText("SIZE",      634, 462,  74, 16, juce::Justification::centred);
            g.drawText("FILTER",    714, 462,  74, 16, juce::Justification::centred);
        }
    }
    else if (currentPage == 1)
    {
        juce::Rectangle<float> rack(14.0f, 64.0f, 784.0f, 248.0f);
        g.setColour(t.panel); g.fillRoundedRectangle(rack, panelRad);
        g.setColour(t.border); g.drawRoundedRectangle(rack, panelRad, 1.7f);

        g.setColour(t.ink); g.setFont(makeUIFont(9.5f, true));
        g.drawText("10 DRUM LAYERS", 22, 68, 220, 16, juce::Justification::centredLeft);
        g.drawText("TAG",    294, 68, 42, 16, juce::Justification::centred);
        g.drawText("L  M  S",340, 68, 66, 16, juce::Justification::centred);
        g.drawText("VOLUME", 412, 68, 120, 16, juce::Justification::centred);
        g.drawText("PAN",    540, 68, 120, 16, juce::Justification::centred);
        g.drawText("TUNE",   668, 68, 120, 16, juce::Justification::centred);

        juce::Rectangle<float> midBar(14.0f, 318.0f, 784.0f, 32.0f);
        g.setColour(t.panelAlt); g.fillRoundedRectangle(midBar, 6.0f);
        g.setColour(t.border); g.drawRoundedRectangle(midBar, 6.0f, 1.4f);

        juce::Rectangle<float> bLeft(14.0f, 356.0f, 250.0f, 138.0f);
        juce::Rectangle<float> bMid(270.0f, 356.0f, 272.0f, 138.0f);
        juce::Rectangle<float> bRight(548.0f, 356.0f, 250.0f, 138.0f);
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
        g.drawText("FILTER / SHELF", 20, 360, 152, 18, juce::Justification::centred);
        g.drawText("ENVELOPE",      174, 360,  70, 18, juce::Justification::centredLeft);
        g.drawText(creatorTitle,     bRight.withHeight(22.0f), juce::Justification::centred);

        g.setColour(t.border.withAlpha(0.28f));
        g.drawVerticalLine(172, 364.0f, 488.0f);

        g.setColour(t.inkMuted); g.setFont(makeUIFont(8.5f, true));
        g.drawText("FREQ",    24, 412, 66, 12, juce::Justification::centred);
        g.drawText("GAIN/R",  24, 480, 66, 12, juce::Justification::centred);
        g.drawText("FREQ",    98, 412, 66, 12, juce::Justification::centred);
        g.drawText("GAIN/R",  98, 480, 66, 12, juce::Justification::centred);
        g.drawText("ATTACK", 180, 424, 78, 12, juce::Justification::centred);
        g.drawText("RELEASE",180, 480, 78, 12, juce::Justification::centred);

        g.drawText("PITCH",  276, 362, 82, 14, juce::Justification::centred);
        g.drawText("UNITY",  362, 362, 68, 14, juce::Justification::centred);
        g.drawText("VOLUME", 454, 362, 82, 14, juce::Justification::centred);
        g.drawText("MIC OFFSET (CLOSE / MID / FAR / ROOM)", 274, 480, 264, 12, juce::Justification::centred);
    }
    else if (currentPage == 2)
    {
        juce::Rectangle<float> dfBar(14.0f, 64.0f, 784.0f, 36.0f);
        juce::Rectangle<float> pkBar(14.0f, 106.0f, 784.0f, 36.0f);
        juce::Rectangle<float> pm(14.0f, 376.0f, 784.0f, 68.0f);
        juce::Rectangle<float> rl(14.0f, 450.0f, 784.0f, 138.0f);

        for (const auto& box : { dfBar, pkBar })
        {
            g.setColour(t.panelAlt); g.fillRoundedRectangle(box, 6.0f);
            g.setColour(t.border); g.drawRoundedRectangle(box, 6.0f, 1.5f);
        }
        for (const auto& box : { pm, rl })
        {
            g.setColour(t.panel); g.fillRoundedRectangle(box, panelRad);
            g.setColour(t.border); g.drawRoundedRectangle(box, panelRad, 1.7f);
        }

        g.setColour(t.ink); g.setFont(makeUIFont(10.5f, true));
        g.drawText("CREATOR PRESET MANAGER (SAVES TO YOUR CHOSEN DATA FOLDER)", pm.withHeight(20.0f), juce::Justification::centred);
        g.drawText("SINGLE-HIT REALISM ENGINE", rl.withHeight(20.0f), juce::Justification::centred);

        g.setColour(t.inkMuted); g.setFont(makeUIFont(9.0f, true));
        const char* rLabels[6] = { "FAKE RR PITCH", "FAKE RR TONE", "HUMANIZE MS", "RANDOM VOL", "START OFFSET", "VEL TO TONE" };
        for (int i = 0; i < 6; ++i)
            g.drawText(rLabels[i], 30 + i * 126, 566, 118, 16, juce::Justification::centred);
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

    // --- Settings Popover (Themes + SET DEFAULT + 75% / 100% / 125%) ---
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
    keyboardStrip.setBounds(14, 502, 784, 88);

    // --- PAGE 1: GLOBAL ---
    globalPackBox.setBounds(316, 72, 180, 28);
    globalPresetBox.setBounds(268, 112, 276, 38);

    leftEqExpandBtn.setBounds(16, 156, 36, 34);
    rightPianoRamBtn.setBounds(760, 156, 36, 34);
    loadUnloadPianoCard.setBounds(206, 106, 400, 84);
    fullEqualizerPanel.setBounds(14, 198, 784, 294);

    // Quick EQUALIZER
    eqQuickOnBtn.setBounds(210, 206, 42, 20);
    quickLowSlider.setBounds(26, 250, 70, 74);
    quickMidSlider.setBounds(106, 250, 70, 74);
    quickHighSlider.setBounds(186, 250, 70, 74);

    driveOnDot.setBounds(52, 368, 16, 16);
    widthOnDot.setBounds(132, 368, 16, 16);
    driveSlider.setBounds(26, 386, 70, 74);
    widthSlider.setBounds(106, 386, 70, 74);
    velVolSlider.setBounds(186, 386, 70, 74);

    // MIXER
    for (int m = 0; m < 4; ++m)
    {
        const int mx = 284 + m * 62;
        micFaders[static_cast<size_t>(m)].setBounds(mx + 12, 254, 30, 196);
        micMuteBtns[static_cast<size_t>(m)].setBounds(mx + 2, 458, 24, 24);
        micSoloBtns[static_cast<size_t>(m)].setBounds(mx + 28, 458, 24, 24);
    }

    // 20 REVERBS
    revOnBtn.setBounds(740, 206, 42, 20);
    revModeBox.setBounds(556, 244, 230, 28);
    revMixSlider.setBounds(556, 288, 230, 24);
    revPreSlider.setBounds(556, 386, 70, 74);
    revSizeSlider.setBounds(636, 386, 70, 74);
    revFilterSlider.setBounds(716, 386, 70, 74);

    // --- PAGE 2: GROUPS ---
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        const int ry = 86 + s * 22;
        auto& r = slotRows[static_cast<size_t>(s)];
        r.numLbl.setBounds(18, ry, 22, 20);
        r.playBtn.setBounds(41, ry, 20, 20);
        r.sampleBox.setBounds(63, ry, 228, 20);
        r.sizeTag.setBounds(294, ry, 42, 20);
        r.lockBtn.setBounds(340, ry, 20, 20);
        r.muteBtn.setBounds(362, ry, 20, 20);
        r.soloBtn.setBounds(384, ry, 20, 20);
        r.volSlider.setBounds(410, ry, 124, 20);
        r.panSlider.setBounds(538, ry, 124, 20);
        r.tuneSlider.setBounds(666, ry, 124, 20);
    }

    grpPrevBtn.setBounds(20, 323, 26, 22);
    grpNameLabel.setBounds(48, 323, 186, 22);
    grpNextBtn.setBounds(236, 323, 26, 22);
    grpMuteBtn.setBounds(272, 323, 26, 22);
    grpSoloBtn.setBounds(302, 323, 26, 22);
    grpClearBtn.setBounds(342, 323, 62, 22);
    grpCopyBtn.setBounds(410, 323, 62, 22);
    grpPasteBtn.setBounds(478, 323, 62, 22);
    selectViaMidiBtn.setBounds(632, 323, 158, 22);

    // Dual FILTER / SHELF + ENVELOPE
    lowFilterDot.setBounds(20, 378, 14, 14);
    lowFilterFreq.setBounds(36, 376, 42, 36);
    lowFilterTypeBox.setBounds(22, 424, 70, 18);
    lowFilterGainRes.setBounds(36, 444, 42, 36);

    highFilterDot.setBounds(96, 378, 14, 14);
    highFilterFreq.setBounds(112, 376, 42, 36);
    highFilterTypeBox.setBounds(98, 424, 70, 18);
    highFilterGainRes.setBounds(112, 444, 42, 36);

    envGlobeBtn.setBounds(240, 360, 18, 18);
    grpEnvOnBtn.setBounds(178, 378, 34, 16);
    grpAttSlider.setBounds(200, 384, 42, 38);
    grpRelSlider.setBounds(200, 440, 42, 38);

    // Center Big 3 + UNITY (Dot + Globe) + 4 Mic Offsets
    unityOnDot.setBounds(354, 361, 14, 14);
    unityGlobeBtn.setBounds(424, 359, 18, 18);
    grpPitchSlider.setBounds(286, 378, 60, 56);
    grpUnitySlider.setBounds(376, 378, 60, 56);
    grpVolSlider.setBounds(466, 378, 60, 56);

    for (int m = 0; m < 4; ++m)
        grpMicOffSliders[static_cast<size_t>(m)].setBounds(284 + m * 64, 438, 44, 40);

    // DRUM / PERC GROUP CREATOR (4 Individual Dice + Master Button)
    diceNumBtn.setBounds(556, 382, 22, 20);   createNumBox.setBounds(582, 382, 208, 20);
    diceUseBtn.setBounds(556, 405, 22, 20);   createUseBox.setBounds(582, 405, 208, 20);
    dicePitchBtn.setBounds(556, 428, 22, 20); createPitchBox.setBounds(582, 428, 208, 20);
    dicePanBtn.setBounds(556, 451, 22, 20);   createPanBox.setBounds(582, 451, 208, 20);
    createGroupDiceBtn.setBounds(556, 474, 234, 17);

    // --- PAGE 3: SOURCE ---
    chooseDataFolderBtn.setBounds(22, 69, 152, 26);
    openDataFolderBtn.setBounds(180, 69, 98, 26);
    dataFolderPathLabel.setBounds(286, 69, 502, 26);

    sourcePackBox.setBounds(22, 111, 156, 26);
    newPackNameEditor.setBounds(184, 111, 166, 26);
    newPackBtn.setBounds(356, 111, 96, 26);
    deletePackBtn.setBounds(458, 111, 68, 26);
    modeDrumsBtn.setBounds(540, 111, 122, 26);
    modePercBtn.setBounds(666, 111, 122, 26);

    // 5 Side-by-Side Manual Drop-Zone Boxes
    const int boxW = 152;
    const int boxGap = 6;
    for (int i = 0; i < 5; ++i)
        dropZones[static_cast<size_t>(i)]->setBounds(14 + i * (boxW + boxGap), 148, boxW, 222);

    // Preset Manager
    presetNameEditor.setBounds(26, 402, 240, 32);
    presetTargetPackBox.setBounds(276, 402, 164, 32);
    savePresetBtn.setBounds(452, 402, 110, 32);
    overwritePresetBtn.setBounds(570, 402, 114, 32);
    deletePresetBtn.setBounds(692, 402, 92, 32);

    // Realism Knobs
    rrPitchSlider.setBounds(44, 480, 86, 82);
    rrToneSlider.setBounds(170, 480, 86, 82);
    humanMsSlider.setBounds(296, 480, 86, 82);
    randVolSlider.setBounds(422, 480, 86, 82);
    startOffSlider.setBounds(548, 480, 86, 82);
    velToneSlider.setBounds(674, 480, 86, 82);
}
