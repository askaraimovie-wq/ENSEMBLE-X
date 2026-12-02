#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace EnsembleX;

EnsembleXAudioProcessor::EnsembleXAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
    for (int m = 0; m < 4; ++m)
    {
        micMute[static_cast<size_t>(m)].store(false);
        micSolo[static_cast<size_t>(m)].store(false);
    }
    for (int n = 0; n < 128; ++n)
    {
        midiKeyDown[static_cast<size_t>(n)].store(0);
        keyPressPulse[static_cast<size_t>(n)].store(0.0f);
    }

    formatManager.registerBasicFormats();
    loadBootstrapPreferences();
    activeThemeIndex.store(defaultThemeIndex.load());
    loadPackConfigFromDisk();
    rebuildCatalogFromPacks();
    loadDefaultEmptyState();
}

EnsembleXAudioProcessor::~EnsembleXAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout EnsembleXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"drive", 1}, "Drive", 0.0f, 1.0f, 0.15f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"width", 1}, "Width", 0.0f, 2.0f, 1.00f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"velVol", 1}, "Vel to Vol", 0.0f, 1.0f, 0.75f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micClose", 1}, "Close Mic", 0.0f, 1.5f, 1.00f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micMid", 1},   "Mid Mic",   0.0f, 1.5f, 0.72f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micFar", 1},   "Far Mic",   0.0f, 1.5f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micRoom", 1},  "Room Mic",  0.0f, 1.5f, 0.45f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revMix", 1},      "Reverb Mix",    0.0f, 1.0f, 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revPreDelay", 1}, "Pre Delay",     0.0f, 120.0f, 22.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revSize", 1},     "Reverb Size",   0.0f, 1.0f, 0.58f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revFilter", 1},   "Reverb Filter", 0.0f, 1.0f, 0.50f));

    return { p.begin(), p.end() };
}

bool EnsembleXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void EnsembleXAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = (sampleRate > 8000.0 ? sampleRate : 44100.0);

    midMicDelay.prepare(static_cast<int>(currentSampleRate * 0.05));
    farMicDelay.prepare(static_cast<int>(currentSampleRate * 0.08));
    roomMicReverb.prepare(currentSampleRate);
    masterReverb.prepare(currentSampleRate);

    closePunchEQ.reset();
    midMicLP.reset();
    farMicLP.reset();
    farMicHP.reset();
    masterRevHP.reset();
    eqHP1.reset(); eqHP2.reset();
    eqLow.reset(); eqLowMid.reset(); eqHighMid.reset(); eqHigh.reset();
    eqLP1.reset(); eqLP2.reset();

    closePunchEQ.setPeakEQ(140.0f, 0.9f, 2.2f, static_cast<float>(currentSampleRate));
    midMicLP.setLowPass(8800.0f, 0.7f, static_cast<float>(currentSampleRate));
    farMicLP.setLowPass(5200.0f, 0.7f, static_cast<float>(currentSampleRate));
    farMicHP.setHighPass(130.0f, 0.7f, static_cast<float>(currentSampleRate));

    masterEqDirty.store(true);
    lastAppliedRevMode = -1;
    updateMasterEqFilters();
    idleTailSamples = 0;

    for (auto& v : voices)
        v.active = false;
}

void EnsembleXAudioProcessor::releaseResources()
{
    midMicDelay.clear();
    farMicDelay.clear();
    roomMicReverb.clear();
    masterReverb.clear();
}

void EnsembleXAudioProcessor::updateMasterEqFilters()
{
    const float sr = static_cast<float>(currentSampleRate);
    if (masterEqDirty.exchange(false))
    {
        if (masterEQ.hpPole == 0) eqHP1.setHighPass1Pole(masterEQ.hpCutoffHz, sr);
        else                      eqHP1.setHighPass(masterEQ.hpCutoffHz, masterEQ.hpRes, sr);
        eqHP2.setHighPass(masterEQ.hpCutoffHz, masterEQ.hpRes, sr);

        if (masterEQ.lowIsPeak) eqLow.setPeakEQ(masterEQ.lowFreqHz, 1.0f, masterEQ.lowGainDb, sr);
        else                    eqLow.setLowShelf(masterEQ.lowFreqHz, masterEQ.lowGainDb, sr);

        eqLowMid.setPeakEQ(masterEQ.lowMidFreqHz, masterEQ.lowMidQ, masterEQ.lowMidGainDb, sr);
        eqHighMid.setPeakEQ(masterEQ.highMidFreqHz, masterEQ.highMidQ, masterEQ.highMidGainDb, sr);

        if (masterEQ.highIsPeak) eqHigh.setPeakEQ(masterEQ.highFreqHz, 1.0f, masterEQ.highGainDb, sr);
        else                     eqHigh.setHighShelf(masterEQ.highFreqHz, masterEQ.highGainDb, sr);

        if (masterEQ.lpPole == 0) eqLP1.setLowPass1Pole(masterEQ.lpCutoffHz, sr);
        else                      eqLP1.setLowPass(masterEQ.lpCutoffHz, masterEQ.lpRes, sr);
        eqLP2.setLowPass(masterEQ.lpCutoffHz, masterEQ.lpRes, sr);
    }

    const int revIdx = juce::jlimit(0, kNumReverbPresets - 1, reverbMode.load());
    if (revIdx != lastAppliedRevMode)
    {
        lastAppliedRevMode = revIdx;
        const auto& rSpec = getReverbPresets()[static_cast<size_t>(revIdx)];
        masterRevHP.setHighPass(rSpec.lowCutHz, 0.707f, sr);
    }
}

void EnsembleXAudioProcessor::triggerNoteFromUI(int midiNote, float velocity)
{
    if (midiNote < 0 || midiNote >= 128) return;
    midiKeyDown[static_cast<size_t>(midiNote)].store(1);
    keyPressPulse[static_cast<size_t>(midiNote)].store(1.0f);

    int start1, size1, start2, size2;
    triggerFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        triggerBuffer[static_cast<size_t>(start1)] = { 0, midiNote, -1, velocity };
        triggerFifo.finishedWrite(1);
    }
}

void EnsembleXAudioProcessor::releaseNoteFromUI(int midiNote)
{
    if (midiNote >= 0 && midiNote < 128)
        midiKeyDown[static_cast<size_t>(midiNote)].store(0);
}

void EnsembleXAudioProcessor::auditionSlotFromUI(int groupIdx, int slotIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    if (slotIdx < 0 || slotIdx >= kNumSlotsPerGroup) return;
    int start1, size1, start2, size2;
    triggerFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        triggerBuffer[static_cast<size_t>(start1)] = { 1, groupIdx, slotIdx, 0.90f };
        triggerFifo.finishedWrite(1);
    }
}

void EnsembleXAudioProcessor::auditionFileDirectlyFromUI(const juce::File& file)
{
    if (!file.existsAsFile()) return;
    auto audio = getOrLoadSample(file.getFullPathName());
    if (audio == nullptr) return;
    {
        const juce::ScopedLock sl(stateLock);
        pendingAuditionSample = audio;
    }
    int start1, size1, start2, size2;
    triggerFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        triggerBuffer[static_cast<size_t>(start1)] = { 2, 0, 0, 0.90f };
        triggerFifo.finishedWrite(1);
    }
}

void EnsembleXAudioProcessor::spawnSingleVoice(int groupIdx, const DrumGroup& grp, const DrumSlot& sl,
                                               bool rightHand, float velocity, float layerNorm,
                                               float extraDelayMs, float extraDetuneCents, float extraPanOffset, float extraGainScale)
{
    if (sl.cachedAudio == nullptr) return;

    int vIdx = -1;
    uint64_t oldestOrder = std::numeric_limits<uint64_t>::max();
    for (int i = 0; i < kMaxVoices; ++i)
    {
        if (!voices[static_cast<size_t>(i)].active)
        {
            vIdx = i;
            break;
        }
        if (voices[static_cast<size_t>(i)].ageOrder < oldestOrder)
        {
            oldestOrder = voices[static_cast<size_t>(i)].ageOrder;
            vIdx = i;
        }
    }
    if (vIdx < 0) return;

    auto& v = voices[static_cast<size_t>(vIdx)];
    v.active = true;
    v.groupIndex = groupIdx;
    v.sample = sl.cachedAudio;
    v.ageOrder = ++voiceOrderCounter;
    v.sampleAge = 0;

    const float velVolAmt = apvts.getRawParameterValue("velVol")->load();
    const float effectiveVel = (1.0f - velVolAmt) + velVolAmt * juce::jlimit(0.05f, 1.0f, velocity);

    const float handCents = rightHand ? 7.0f : -7.0f;
    const float rrCents = (dspRng.nextFloat() * 2.0f - 1.0f) * realism.fakeRRPitchCents;
    const float totalSemi = grp.groupPitch + sl.tuneSemi + (handCents + rrCents + extraDetuneCents) * 0.01f;
    const double srRatio = v.sample->sampleRate / currentSampleRate;
    v.pitchRatio = srRatio * std::pow(2.0, static_cast<double>(totalSemi) / 12.0);

    const float offsetMs = (rightHand ? 0.4f : 0.0f) + dspRng.nextFloat() * realism.startOffsetMs * (1.15f - velocity * 0.6f);
    v.readPos = juce::jlimit(0.0, static_cast<double>(std::max(0, v.sample->buffer.getNumSamples() - 64)),
                             static_cast<double>(offsetMs * 0.001) * v.sample->sampleRate);

    v.delaySamplesRemaining = std::max(0, static_cast<int>(extraDelayMs * 0.001 * currentSampleRate));

    const float randDb = (dspRng.nextFloat() * 2.0f - 1.0f) * realism.randomVolDb;
    const float randGain = std::pow(10.0f, randDb / 20.0f);
    const float baseGain = grp.groupVolume * sl.volume * effectiveVel * layerNorm * randGain * extraGainScale;

    const float handPan = rightHand ? 0.05f : -0.05f;
    const float pan = juce::jlimit(-1.0f, 1.0f, sl.pan + handPan + extraPanOffset);
    const float panAngle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
    v.gainL = baseGain * std::cos(panAngle) * 1.414f;
    v.gainR = baseGain * std::sin(panAngle) * 1.414f;

    v.micCloseSend = grp.micClose;
    v.micMidSend   = grp.micMid;
    v.micFarSend   = grp.micFar;
    v.micRoomSend  = grp.micRoom;

    const float attMs = grp.envOn ? std::max(0.2f, grp.attackMs) : 0.2f;
    v.attackSamples = std::max(1, static_cast<int>(attMs * 0.001 * currentSampleRate));
    v.attackInc = 1.0f / static_cast<float>(v.attackSamples);
    v.envLevel = (v.attackSamples > 1) ? 0.0f : 1.0f;

    if (grp.envOn)
    {
        v.releaseStartSample = v.attackSamples + static_cast<int>(0.025 * currentSampleRate);
        const float relSec = std::max(0.03f, grp.releaseMs * 0.001f);
        v.releaseDecay = std::exp(-5.0f / (relSec * static_cast<float>(currentSampleRate)));
    }
    else
    {
        v.releaseStartSample = std::numeric_limits<int>::max();
        v.releaseDecay = 1.0f;
    }

    const float srF = static_cast<float>(currentSampleRate);
    v.toneLP.reset();
    v.rrBell.reset();
    v.grpLow1.reset(); v.grpLow2.reset();
    v.grpHigh1.reset(); v.grpHigh2.reset();

    float velCutoff = 2200.0f + std::pow(juce::jlimit(0.05f, 1.0f, velocity), 1.4f) * 16500.0f;
    velCutoff = juce::jmap(realism.velToTone, 18000.0f, velCutoff);
    v.toneLP.setLowPass(velCutoff, 0.707f, srF);

    const float rrFreq = 750.0f + dspRng.nextFloat() * 1950.0f;
    const float rrDb = (dspRng.nextFloat() * 2.0f - 1.0f) * 2.6f * realism.fakeRRToneAmount;
    v.rrBell.setPeakEQ(rrFreq, 1.4f, rrDb, srF);

    // Dual FILTER / SHELF (Low Filter: HP 1/2/4-pole or Low Shelf)
    v.useGrpLow = grp.lowFilterOn;
    v.useGrpLow2 = false;
    if (grp.lowFilterOn)
    {
        const float qRes = juce::jmap(grp.lowFilterGainRes, -12.0f, 12.0f, 0.55f, 3.8f);
        if (grp.lowFilterMode == 0)      v.grpLow1.setHighPass1Pole(grp.lowFilterFreq, srF);
        else if (grp.lowFilterMode == 1) v.grpLow1.setHighPass(grp.lowFilterFreq, qRes, srF);
        else if (grp.lowFilterMode == 2) { v.grpLow1.setHighPass(grp.lowFilterFreq, qRes, srF); v.grpLow2.setHighPass(grp.lowFilterFreq, 0.707f, srF); v.useGrpLow2 = true; }
        else                             v.grpLow1.setLowShelf(grp.lowFilterFreq, grp.lowFilterGainRes, srF);
    }

    // Dual FILTER / SHELF (High Filter: LP 1/2/4-pole or High Shelf)
    v.useGrpHigh = grp.highFilterOn;
    v.useGrpHigh2 = false;
    if (grp.highFilterOn)
    {
        const float qRes = juce::jmap(grp.highFilterGainRes, -12.0f, 12.0f, 0.55f, 3.8f);
        if (grp.highFilterMode == 0)      v.grpHigh1.setLowPass1Pole(grp.highFilterFreq, srF);
        else if (grp.highFilterMode == 1) v.grpHigh1.setLowPass(grp.highFilterFreq, qRes, srF);
        else if (grp.highFilterMode == 2) { v.grpHigh1.setLowPass(grp.highFilterFreq, qRes, srF); v.grpHigh2.setLowPass(grp.highFilterFreq, 0.707f, srF); v.useGrpHigh2 = true; }
        else                              v.grpHigh1.setHighShelf(grp.highFilterFreq, grp.highFilterGainRes, srF);
    }
}

void EnsembleXAudioProcessor::triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot)
{
    if (groupIdx < 0 || groupIdx >= kNumDrumGroups) return;

    const auto& grp = groups[static_cast<size_t>(groupIdx)];
    if (grp.unloadedFromRam) return;

    bool anyGroupSolo = false;
    for (int g = 0; g < kNumDrumGroups; ++g)
        if (groups[static_cast<size_t>(g)].solo) { anyGroupSolo = true; break; }

    if (onlySlot < 0)
    {
        if (anyGroupSolo && !grp.solo) return;
        if (!anyGroupSolo && grp.mute) return;
    }

    bool anySlotSolo = false;
    if (onlySlot < 0)
    {
        for (int s = 0; s < kNumSlotsPerGroup; ++s)
            if (grp.slots[static_cast<size_t>(s)].solo) { anySlotSolo = true; break; }
    }

    std::vector<int> activeSlots;
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        if (onlySlot >= 0 && s != onlySlot) continue;
        const auto& sl = grp.slots[static_cast<size_t>(s)];
        if (sl.cachedAudio == nullptr) continue;
        if (onlySlot < 0)
        {
            if (anySlotSolo && !sl.solo) continue;
            if (!anySlotSolo && sl.mute) continue;
        }
        activeSlots.push_back(s);
    }
    if (activeSlots.empty()) return;

    const float layerNorm = 1.0f / std::sqrt(static_cast<float>(activeSlots.size()));
    const float looseness = (grp.unityOn && onlySlot < 0) ? (1.0f - juce::jlimit(0.0f, 1.0f, grp.unity)) : 0.0f;
    const float maxUnitySpreadMs = looseness * 110.0f;

    const int virtualExtraPlayers = (onlySlot < 0 && grp.unityOn && looseness > 0.12f && activeSlots.size() < 4)
                                        ? static_cast<int>(std::round(looseness * 3.0f))
                                        : 0;

    for (size_t idx = 0; idx < activeSlots.size(); ++idx)
    {
        const int s = activeSlots[idx];
        const auto& sl = grp.slots[static_cast<size_t>(s)];

        float delayMs = 0.0f;
        float unityDetune = 0.0f;
        float unityPan = 0.0f;

        if (onlySlot < 0)
        {
            if (idx == 0)
                delayMs = dspRng.nextFloat() * realism.humanizeMs * 0.5f;
            else
            {
                const float frac = static_cast<float>(idx) / static_cast<float>(std::max<size_t>(1, activeSlots.size() - 1));
                const float jitter = (0.35f + 0.65f * dspRng.nextFloat());
                delayMs = maxUnitySpreadMs * (0.25f + 0.75f * frac) * jitter + dspRng.nextFloat() * realism.humanizeMs;
                unityDetune = (dspRng.nextFloat() * 2.0f - 1.0f) * looseness * 26.0f;
                unityPan    = (dspRng.nextFloat() * 2.0f - 1.0f) * looseness * 0.45f;
            }
        }

        spawnSingleVoice(groupIdx, grp, sl, rightHand, velocity, layerNorm, delayMs, unityDetune, unityPan, 1.0f);

        for (int vp = 0; vp < virtualExtraPlayers; ++vp)
        {
            const float vpDelay = 12.0f + (static_cast<float>(vp + 1) / static_cast<float>(virtualExtraPlayers + 1)) * maxUnitySpreadMs * (0.65f + 0.55f * dspRng.nextFloat());
            const float vpDetune = (dspRng.nextFloat() * 2.0f - 1.0f) * (14.0f + looseness * 24.0f);
            const float vpPan = ((vp % 2 == 0) ? -1.0f : 1.0f) * (0.25f + looseness * 0.55f);
            const float vpGain = 0.58f + dspRng.nextFloat() * 0.22f;
            spawnSingleVoice(groupIdx, grp, sl, !rightHand, velocity * 0.88f, layerNorm * 0.72f, vpDelay, vpDetune, vpPan, vpGain);
        }
    }
}

void EnsembleXAudioProcessor::triggerFXKeyVoice(int fxIndex, float velocity)
{
    if (fxIndex < 0 || fxIndex >= kNumFXKeys) return;
    const auto& fxBank = groups[static_cast<size_t>(kFXGroupIndex)];
    if (fxBank.mute || fxBank.unloadedFromRam) return;
    const auto& sl = fxBank.slots[static_cast<size_t>(fxIndex)];
    if (sl.mute || sl.cachedAudio == nullptr) return;

    spawnSingleVoice(kFXGroupIndex, fxBank, sl, false, velocity, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

void EnsembleXAudioProcessor::handleMidiNoteOnInternal(int note, float vel)
{
    if (note >= 0 && note < 128)
    {
        midiKeyDown[static_cast<size_t>(note)].store(1);
        keyPressPulse[static_cast<size_t>(note)].store(1.0f);
    }

    const auto& pairs = getGroupKeyPairs();
    for (int g = 0; g < kNumDrumGroups; ++g)
    {
        if (note == pairs[static_cast<size_t>(g)].leftNote || note == pairs[static_cast<size_t>(g)].rightNote)
        {
            const bool isRight = (note == pairs[static_cast<size_t>(g)].rightNote);
            if (selectGroupViaMidi.load())
                selectedGroup.store(g);
            triggerDrumGroupVoices(g, isRight, vel, -1);
            return;
        }
    }

    const auto& fxDefs = getFXKeyDefs();
    for (int f = 0; f < kNumFXKeys; ++f)
    {
        if (note == fxDefs[static_cast<size_t>(f)].midiNote)
        {
            if (selectGroupViaMidi.load())
                selectedGroup.store(kFXGroupIndex);
            triggerFXKeyVoice(f, vel);
            return;
        }
    }
}

void EnsembleXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const auto tickStart = juce::Time::getHighResolutionTicks();

    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (numSamples <= 0) return;

    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;

    {
        const juce::ScopedTryLock sl(stateLock);
        if (sl.isLocked())
        {
            int start1, size1, start2, size2;
            triggerFifo.prepareToRead(kTriggerFifoSize, start1, size1, start2, size2);
            auto runEvent = [&](const UITriggerEvent& ev) {
                if (ev.type == 0)
                    handleMidiNoteOnInternal(ev.a, ev.velocity);
                else if (ev.type == 1)
                {
                    if (ev.a == kFXGroupIndex) triggerFXKeyVoice(ev.b, ev.velocity);
                    else triggerDrumGroupVoices(ev.a, false, ev.velocity, ev.b);
                }
                else if (ev.type == 2 && pendingAuditionSample != nullptr)
                {
                    DrumSlot tmp;
                    tmp.cachedAudio = pendingAuditionSample;
                    tmp.volume = 0.90f;
                    DrumGroup tmpGrp;
                    tmpGrp.groupVolume = 0.90f;
                    spawnSingleVoice(0, tmpGrp, tmp, false, 0.90f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
                }
            };
            for (int i = 0; i < size1; ++i) runEvent(triggerBuffer[static_cast<size_t>(start1 + i)]);
            for (int i = 0; i < size2; ++i) runEvent(triggerBuffer[static_cast<size_t>(start2 + i)]);
            triggerFifo.finishedRead(size1 + size2);

            for (const auto metadata : midiMessages)
            {
                const auto msg = metadata.getMessage();
                if (msg.isNoteOn() && msg.getVelocity() > 0)
                    handleMidiNoteOnInternal(msg.getNoteNumber(), msg.getFloatVelocity());
                else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0))
                {
                    const int n = msg.getNoteNumber();
                    if (n >= 0 && n < 128)
                        midiKeyDown[static_cast<size_t>(n)].store(0);
                }
            }
        }
    }

    // ACTIVE-ONLY VOICE COMPACTION (Zero wasted loops over inactive voices!)
    int activeIdx[kMaxVoices];
    int numActive = 0;
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[static_cast<size_t>(i)].active && voices[static_cast<size_t>(i)].sample != nullptr)
            activeIdx[numActive++] = i;

    // SMART AUTO-SLEEP -> TRUE 0.0% IDLE CPU regardless of how many samples are loaded!
    if (numActive > 0)
    {
        idleTailSamples = static_cast<int>(currentSampleRate * 2.4);
    }
    else if (idleTailSamples > 0)
    {
        idleTailSamples = std::max(0, idleTailSamples - numSamples);
    }
    else
    {
        activeVoiceCount.store(0);
        outputClipLevel.store(outputClipLevel.load() * 0.8f);
        cpuUsagePercent.store(cpuUsagePercent.load() * 0.65f);
        return;
    }

    const float gClose = apvts.getRawParameterValue("micClose")->load();
    const float gMid   = apvts.getRawParameterValue("micMid")->load();
    const float gFar   = apvts.getRawParameterValue("micFar")->load();
    const float gRoom  = apvts.getRawParameterValue("micRoom")->load();

    bool anyMicSolo = false;
    for (int m = 0; m < 4; ++m)
        if (micSolo[static_cast<size_t>(m)].load()) { anyMicSolo = true; break; }

    auto micGain = [&](int m, float val) -> float {
        if (anyMicSolo) return micSolo[static_cast<size_t>(m)].load() ? val : 0.0f;
        return micMute[static_cast<size_t>(m)].load() ? 0.0f : val;
    };

    const float closeGain = micGain(0, gClose);
    const float midGain   = micGain(1, gMid);
    const float farGain   = micGain(2, gFar);
    const float roomGain  = micGain(3, gRoom);

    const bool runClose = (closeGain > 0.001f);
    const bool runMid   = (midGain   > 0.001f);
    const bool runFar   = (farGain   > 0.001f);
    const bool runRoom  = (roomGain  > 0.001f);

    const bool doDrive = driveOn.load();
    const float driveAmt = doDrive ? apvts.getRawParameterValue("drive")->load() : 0.0f;
    const bool doWidth = widthOn.load();
    const float widthAmt = doWidth ? apvts.getRawParameterValue("width")->load() : 1.0f;
    const bool doRev = reverbOn.load();
    const float revMixAmt = doRev ? apvts.getRawParameterValue("revMix")->load() : 0.0f;
    const bool runMasterRev = (revMixAmt > 0.001f);

    const float revPreMs   = apvts.getRawParameterValue("revPreDelay")->load();
    const float revSize    = apvts.getRawParameterValue("revSize")->load();
    const float revFilter  = apvts.getRawParameterValue("revFilter")->load();

    updateMasterEqFilters();

    const bool doEq = masterEQ.enabled;
    const bool doEqHP = doEq && (masterEQ.hpCutoffHz > 25.0f);
    const bool doEqLow = doEq && (std::abs(masterEQ.lowGainDb) > 0.08f);
    const bool doEqLM  = doEq && (std::abs(masterEQ.lowMidGainDb) > 0.08f);
    const bool doEqHM  = doEq && (std::abs(masterEQ.highMidGainDb) > 0.08f);
    const bool doEqHi  = doEq && (std::abs(masterEQ.highGainDb) > 0.08f);
    const bool doEqLP  = doEq && (masterEQ.lpCutoffHz < 19000.0f);
    const float outGain = masterEQ.outputGain;

    const auto& revSpec = getReverbPresets()[static_cast<size_t>(juce::jlimit(0, kNumReverbPresets - 1, reverbMode.load()))];
    const float effRevSize  = juce::jlimit(0.05f, 0.98f, revSize * revSpec.sizeScale);
    const float effRevDamp  = juce::jlimit(0.04f, 0.88f, (1.0f - revFilter) * 0.68f + revSpec.dampOffset);
    const float effRevPreMs = juce::jlimit(1.0f, 220.0f, revPreMs * revSpec.preDelayScale);

    const int midDelayL = static_cast<int>(0.0075 * currentSampleRate);
    const int midDelayR = static_cast<int>(0.0092 * currentSampleRate);
    const int farDelayL = static_cast<int>(0.0205 * currentSampleRate);
    const int farDelayR = static_cast<int>(0.0245 * currentSampleRate);

    float blockPeak = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        float busCloseL = 0.0f, busCloseR = 0.0f;
        float busMidL   = 0.0f, busMidR   = 0.0f;
        float busFarL   = 0.0f, busFarR   = 0.0f;
        float busRoomL  = 0.0f, busRoomR  = 0.0f;

        for (int k = 0; k < numActive; ++k)
        {
            auto& v = voices[static_cast<size_t>(activeIdx[k])];
            if (!v.active || v.sample == nullptr) continue;

            if (v.delaySamplesRemaining > 0)
            {
                --v.delaySamplesRemaining;
                continue;
            }

            const int totalLen = v.sample->buffer.getNumSamples();
            const int idx0 = static_cast<int>(v.readPos);
            if (idx0 >= totalLen - 1)
            {
                v.active = false;
                v.sample.reset();
                continue;
            }

            const float frac = static_cast<float>(v.readPos - static_cast<double>(idx0));
            const auto* srcL = v.sample->buffer.getReadPointer(0);
            const auto* srcR = v.sample->buffer.getNumChannels() > 1 ? v.sample->buffer.getReadPointer(1) : srcL;

            float sL = srcL[idx0] + frac * (srcL[idx0 + 1] - srcL[idx0]);
            float sR = srcR[idx0] + frac * (srcR[idx0 + 1] - srcR[idx0]);

            if (v.sampleAge < v.attackSamples)
                v.envLevel = std::min(1.0f, v.envLevel + v.attackInc);
            else if (v.sampleAge >= v.releaseStartSample)
                v.envLevel *= v.releaseDecay;

            ++v.sampleAge;
            v.readPos += v.pitchRatio;

            if (v.envLevel < 0.0004f)
            {
                v.active = false;
                v.sample.reset();
                continue;
            }

            v.toneLP.processStereo(sL, sR);
            v.rrBell.processStereo(sL, sR);
            if (v.useGrpLow)
            {
                v.grpLow1.processStereo(sL, sR);
                if (v.useGrpLow2) v.grpLow2.processStereo(sL, sR);
            }
            if (v.useGrpHigh)
            {
                v.grpHigh1.processStereo(sL, sR);
                if (v.useGrpHigh2) v.grpHigh2.processStereo(sL, sR);
            }

            sL *= v.gainL * v.envLevel;
            sR *= v.gainR * v.envLevel;

            if (runClose) { busCloseL += sL * v.micCloseSend; busCloseR += sR * v.micCloseSend; }
            if (runMid)   { busMidL   += sL * v.micMidSend;   busMidR   += sR * v.micMidSend; }
            if (runFar)   { busFarL   += sL * v.micFarSend;   busFarR   += sR * v.micFarSend; }
            if (runRoom)  { busRoomL  += sL * v.micRoomSend;  busRoomR  += sR * v.micRoomSend; }
        }

        // Virtual Mic Buses (Bypassed completely when muted or at 0!)
        float mixL = 0.0f, mixR = 0.0f;

        if (runClose)
        {
            closePunchEQ.processStereo(busCloseL, busCloseR);
            mixL += busCloseL * closeGain;
            mixR += busCloseR * closeGain;
        }
        if (runMid)
        {
            float mL = 0.0f, mR = 0.0f;
            midMicDelay.pushAndRead(busMidL, busMidR, midDelayL, midDelayR, mL, mR);
            midMicLP.processStereo(mL, mR);
            mixL += mL * midGain * 0.85f;
            mixR += mR * midGain * 0.85f;
        }
        if (runFar)
        {
            float fL = 0.0f, fR = 0.0f;
            farMicDelay.pushAndRead(busFarL, busFarR, farDelayL, farDelayR, fL, fR);
            farMicHP.processStereo(fL, fR);
            farMicLP.processStereo(fL, fR);
            mixL += fL * farGain * 0.78f;
            mixR += fR * farGain * 0.78f;
        }
        if (runRoom)
        {
            float rL = 0.0f, rR = 0.0f;
            roomMicReverb.processStereo(busRoomL, busRoomR, 0.52f, 0.35f, 34.0f, 1.10f, rL, rR);
            mixL += rL * roomGain * 0.95f;
            mixR += rR * roomGain * 0.95f;
        }

        // Master 6-Band Parametric Equalizer (Zero CPU when flat or OFF!)
        if (doEqHP)  { eqHP1.processStereo(mixL, mixR); if (masterEQ.hpPole == 2) eqHP2.processStereo(mixL, mixR); }
        if (doEqLow) eqLow.processStereo(mixL, mixR);
        if (doEqLM)  eqLowMid.processStereo(mixL, mixR);
        if (doEqHM)  eqHighMid.processStereo(mixL, mixR);
        if (doEqHi)  eqHigh.processStereo(mixL, mixR);
        if (doEqLP)  { eqLP1.processStereo(mixL, mixR); if (masterEQ.lpPole == 2) eqLP2.processStereo(mixL, mixR); }

        // Analog Drive (Fast Soft-Clip, Zero CPU when OFF)
        if (driveAmt > 0.005f)
        {
            const float drv = 1.0f + driveAmt * 3.5f;
            const float inv = 1.0f / fastSoftClip(drv);
            mixL = fastSoftClip(mixL * drv) * inv;
            mixR = fastSoftClip(mixR * drv) * inv;
        }

        // Stereo Width (Zero CPU when OFF)
        if (doWidth && std::abs(widthAmt - 1.0f) > 0.005f)
        {
            const float mid  = 0.5f * (mixL + mixR);
            const float side = 0.5f * (mixL - mixR) * widthAmt;
            mixL = mid + side;
            mixR = mid - side;
        }

        // 20-Space Master Reverb (Zero CPU when OFF or MIX=0)
        if (runMasterRev)
        {
            float rvL = 0.0f, rvR = 0.0f;
            masterReverb.processStereo(mixL, mixR, effRevSize, effRevDamp, effRevPreMs, revSpec.stereoSpread, rvL, rvR);
            masterRevHP.processStereo(rvL, rvR);
            mixL = mixL * (1.0f - revMixAmt * 0.35f) + rvL * revMixAmt * revSpec.wetGain;
            mixR = mixR * (1.0f - revMixAmt * 0.35f) + rvR * revMixAmt * revSpec.wetGain;
        }

        // Master Output Gain + Auto Soft-Limiter + Clip Detection
        mixL *= outGain;
        mixR *= outGain;
        const float prePeak = std::max(std::abs(mixL), std::abs(mixR));
        if (prePeak > blockPeak) blockPeak = prePeak;

        outL[n] = fastSoftClip(mixL);
        outR[n] = fastSoftClip(mixR);
    }

    activeVoiceCount.store(numActive);
    const float prevClip = outputClipLevel.load();
    outputClipLevel.store(blockPeak > 0.98f ? 1.0f : prevClip * 0.88f);

    const auto tickEnd = juce::Time::getHighResolutionTicks();
    const double elapsedSec = juce::Time::highResolutionTicksToSeconds(tickEnd - tickStart);
    const double blockSec = static_cast<double>(numSamples) / currentSampleRate;
    const float instantCpu = static_cast<float>((elapsedSec / std::max(1e-6, blockSec)) * 100.0);
    cpuUsagePercent.store(cpuUsagePercent.load() * 0.85f + juce::jlimit(0.0f, 100.0f, instantCpu) * 0.15f);
}

// =========================================================================
// Custom Data Folder & User Default Theme Persistence
// =========================================================================

juce::File EnsembleXAudioProcessor::getBootstrapPrefsFile() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("NoiseMu6ixStudio");
    dir.createDirectory();
    return dir.getChildFile("EnsembleX_prefs_v103.xml");
}

void EnsembleXAudioProcessor::loadBootstrapPreferences()
{
    auto pf = getBootstrapPrefsFile();
    if (pf.existsAsFile())
    {
        if (auto xml = juce::XmlDocument::parse(pf))
        {
            juce::File f(xml->getStringAttribute("dataFolder"));
            if (f != juce::File()) customDataFolder = f;
            defaultThemeIndex.store(juce::jlimit(0, 9, xml->getIntAttribute("defaultTheme", 0)));
            uiScaleMode.store(juce::jlimit(0, 2, xml->getIntAttribute("defaultScale", 1)));
        }
    }
    if (customDataFolder == juce::File())
    {
        customDataFolder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                               .getChildFile("ENSEMBLE_X_DATA");
    }
    customDataFolder.createDirectory();
}

void EnsembleXAudioProcessor::saveBootstrapPreferences()
{
    juce::XmlElement xml("EnsembleXPrefs");
    xml.setAttribute("dataFolder", customDataFolder.getFullPathName());
    xml.setAttribute("defaultTheme", defaultThemeIndex.load());
    xml.setAttribute("defaultScale", uiScaleMode.load());
    xml.writeTo(getBootstrapPrefsFile());
}

void EnsembleXAudioProcessor::saveDefaultThemePreference(int themeIdx)
{
    defaultThemeIndex.store(juce::jlimit(0, 9, themeIdx));
    saveBootstrapPreferences();
}

juce::File EnsembleXAudioProcessor::getActiveDataFolder() const
{
    juce::File f = customDataFolder;
    if (f == juce::File())
        f = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("ENSEMBLE_X_DATA");
    f.createDirectory();
    return f;
}

void EnsembleXAudioProcessor::setCustomDataFolder(const juce::File& newFolder)
{
    if (newFolder == juce::File()) return;
    newFolder.createDirectory();
    customDataFolder = newFolder;
    saveBootstrapPreferences();

    auto packsFile = customDataFolder.getChildFile("packs_v103.xml");
    if (packsFile.existsAsFile())
    {
        loadPackConfigFromDisk();
        rebuildCatalogFromPacks();
    }
    else
    {
        savePackConfigToDisk();
    }
    getPresetsRootDirectory();
}

void EnsembleXAudioProcessor::openDataFolderInExplorer() const
{
    auto dir = getActiveDataFolder();
    dir.createDirectory();
    dir.revealToUser();
}

// =========================================================================
// Manual Pack & 5 Drop-Zone Category Management
// =========================================================================

int EnsembleXAudioProcessor::createNewUserPack(const juce::String& name)
{
    const juce::ScopedLock sl(stateLock);
    juce::String clean = name.trim().toUpperCase();
    if (clean.isEmpty()) clean = "PACK " + juce::String(userPacks.size() + 1);

    for (size_t i = 0; i < userPacks.size(); ++i)
        if (userPacks[i].name.equalsIgnoreCase(clean))
            return static_cast<int>(i);

    UserPack pk;
    pk.name = clean;
    pk.categoryNames = getDefaultCategoryNames();
    userPacks.push_back(pk);
    savePackConfigToDisk();
    return static_cast<int>(userPacks.size()) - 1;
}

void EnsembleXAudioProcessor::deleteUserPack(int packIndex)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    const auto removed = userPacks[static_cast<size_t>(packIndex)].name;
    userPacks.erase(userPacks.begin() + packIndex);
    if (activePackName.equalsIgnoreCase(removed))
        activePackName = "ALL";
    savePackConfigToDisk();
    rebuildCatalogFromPacks();
}

void EnsembleXAudioProcessor::setPackCategoryName(int packIndex, int catIdx, const juce::String& newName)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    if (catIdx < 0 || catIdx >= kNumPackCategories) return;
    juce::String clean = newName.trim().toUpperCase();
    if (clean.isEmpty()) clean = getDefaultCategoryNames()[static_cast<size_t>(catIdx)];
    userPacks[static_cast<size_t>(packIndex)].categoryNames[static_cast<size_t>(catIdx)] = clean;
    savePackConfigToDisk();
    rebuildCatalogFromPacks();
}

int EnsembleXAudioProcessor::addFilesToPackCategory(int packIndex, int catIdx, const juce::StringArray& paths)
{
    const juce::ScopedLock sl(stateLock);
    if (catIdx < 0 || catIdx >= kNumPackCategories) return 0;

    if (userPacks.empty())
        packIndex = createNewUserPack("MY PACK");
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size()))
        packIndex = 0;

    auto& list = userPacks[static_cast<size_t>(packIndex)].categoryFiles[static_cast<size_t>(catIdx)];
    int added = 0;

    auto addWav = [&](const juce::File& f) {
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext != ".wav" && ext != ".aif" && ext != ".aiff" && ext != ".flac" && ext != ".ogg" && ext != ".mp3")
            return;
        for (const auto& ex : list)
            if (ex == f) return;
        list.push_back(f);
        ++added;
    };

    for (const auto& p : paths)
    {
        juce::File f(p);
        if (f.isDirectory())
        {
            juce::Array<juce::File> sub;
            f.findChildFiles(sub, juce::File::findFiles, true, "*.wav;*.WAV;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
            sub.sort();
            for (const auto& sf : sub) addWav(sf);
        }
        else if (f.existsAsFile())
        {
            addWav(f);
        }
    }

    if (added > 0)
    {
        savePackConfigToDisk();
        rebuildCatalogFromPacks();
    }
    return added;
}

void EnsembleXAudioProcessor::clearPackCategory(int packIndex, int catIdx)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    if (catIdx < 0 || catIdx >= kNumPackCategories) return;
    userPacks[static_cast<size_t>(packIndex)].categoryFiles[static_cast<size_t>(catIdx)].clear();
    savePackConfigToDisk();
    rebuildCatalogFromPacks();
}

void EnsembleXAudioProcessor::rebuildCatalogFromPacks()
{
    const juce::ScopedLock sl(stateLock);
    libraryCatalog.clear();
    for (const auto& pk : userPacks)
    {
        for (int c = 0; c < kNumPackCategories; ++c)
        {
            const auto& catLbl = pk.categoryNames[static_cast<size_t>(c)];
            for (const auto& f : pk.categoryFiles[static_cast<size_t>(c)])
            {
                if (!f.existsAsFile()) continue;
                SampleEntry e;
                e.id = f.getFullPathName();
                e.displayName = f.getFileNameWithoutExtension();
                e.file = f;
                e.packName = pk.name;
                e.categoryIndex = c;
                e.categoryLabel = catLbl;
                libraryCatalog.push_back(e);
            }
        }
    }
}

std::vector<SampleEntry> EnsembleXAudioProcessor::getFilteredCatalogForCurrentPack() const
{
    std::vector<SampleEntry> res;
    for (const auto& e : libraryCatalog)
    {
        if (!activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
            continue;
        res.push_back(e);
    }
    return res;
}

// =========================================================================
// Dynamic Non-Repeating USE: Choices (White Keys = Drums, Black Keys = Perc)
// =========================================================================

std::vector<UseFilterChoice> EnsembleXAudioProcessor::getDynamicUseChoices(int groupIdx) const
{
    std::vector<UseFilterChoice> choices;
    if (groupIdx == kFXGroupIndex)
    {
        choices.push_back({ "IMPACTS / FX", (1 << kFXCategoryIndex) });
        return choices;
    }

    const bool isBlackPerc = (groupIdx >= 0 && groupIdx < kNumDrumGroups) &&
                             getGroupKeyPairs()[static_cast<size_t>(groupIdx)].isBlackPair;
    const int baseCat = isBlackPerc ? 4 : 0;

    // Determine category labels & which of the 4 buckets actually contain samples
    std::array<juce::String, 4> names;
    std::array<bool, 4> hasSamples = { false, false, false, false };

    const auto defNames = getDefaultCategoryNames();
    for (int i = 0; i < 4; ++i)
        names[static_cast<size_t>(i)] = defNames[static_cast<size_t>(baseCat + i)];

    // If a specific pack is active, use its exact custom category names!
    if (!activePackName.equalsIgnoreCase("ALL"))
    {
        for (const auto& pk : userPacks)
        {
            if (pk.name.equalsIgnoreCase(activePackName))
            {
                for (int i = 0; i < 4; ++i)
                    names[static_cast<size_t>(i)] = pk.categoryNames[static_cast<size_t>(baseCat + i)];
                break;
            }
        }
    }

    for (const auto& e : libraryCatalog)
    {
        if (!activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
            continue;
        if (e.categoryIndex >= baseCat && e.categoryIndex < baseCat + 4)
            hasSamples[static_cast<size_t>(e.categoryIndex - baseCat)] = true;
    }

    // Collect non-empty indices (if all empty, show all 4 so menu isn't blank)
    std::vector<int> present;
    for (int i = 0; i < 4; ++i)
        if (hasSamples[static_cast<size_t>(i)]) present.push_back(i);
    if (present.empty())
        present = { 0, 1, 2, 3 };

    // 1. Single categories (A, B, C, D)
    for (int idx : present)
        choices.push_back({ names[static_cast<size_t>(idx)], (1 << (baseCat + idx)) });

    // 2. Non-repeating pairs (A & B, A & C, B & C...)
    for (size_t a = 0; a < present.size(); ++a)
    {
        for (size_t b = a + 1; b < present.size(); ++b)
        {
            const int ia = present[a];
            const int ib = present[b];
            choices.push_back({ names[static_cast<size_t>(ia)] + " & " + names[static_cast<size_t>(ib)],
                                (1 << (baseCat + ia)) | (1 << (baseCat + ib)) });
        }
    }

    // 3. Any Size / Any Type
    int allMask = 0;
    for (int i = 0; i < 4; ++i) allMask |= (1 << (baseCat + i));
    choices.push_back({ isBlackPerc ? "Any Perc Type" : "Any Size", allMask });

    return choices;
}

// =========================================================================
// Group Load/Unload RAM, Individual Dice & Global Globe Sync
// =========================================================================

std::shared_ptr<const SampleBufferData> EnsembleXAudioProcessor::getOrLoadSample(const juce::String& sampleId)
{
    if (sampleId.isEmpty()) return nullptr;

    auto it = audioCache.find(sampleId);
    if (it != audioCache.end())
        return it->second;

    juce::File targetFile(sampleId);
    if (!targetFile.existsAsFile()) return nullptr;

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(targetFile));
    if (reader == nullptr || reader->lengthInSamples <= 0) return nullptr;

    const int maxSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 12.0)));
    auto loaded = std::make_shared<SampleBufferData>();
    loaded->id = sampleId;
    loaded->sampleRate = reader->sampleRate;
    const int numCh = std::min(2, static_cast<int>(reader->numChannels));
    loaded->buffer.setSize(numCh, maxSamples);
    reader->read(&loaded->buffer, 0, maxSamples, 0, true, numCh > 1);

    audioCache[sampleId] = loaded;
    purgeUnusedSamplesFromRam();
    return loaded;
}

void EnsembleXAudioProcessor::purgeUnusedSamplesFromRam()
{
    std::unordered_map<juce::String, bool> inUse;
    for (const auto& g : groups)
    {
        if (g.unloadedFromRam) continue;
        for (const auto& s : g.slots)
            if (s.sampleId.isNotEmpty() && s.cachedAudio != nullptr)
                inUse[s.sampleId] = true;
    }

    for (auto it = audioCache.begin(); it != audioCache.end(); )
    {
        if (inUse.find(it->first) == inUse.end())
            it = audioCache.erase(it);
        else
            ++it;
    }

    size_t totalBytes = 0;
    for (const auto& kv : audioCache)
        if (kv.second != nullptr)
            totalBytes += kv.second->memoryBytes();
    loadedRamBytes.store(totalBytes);
}

void EnsembleXAudioProcessor::toggleGroupRamLoaded(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    auto& grp = groups[static_cast<size_t>(groupIdx)];
    grp.unloadedFromRam = !grp.unloadedFromRam;

    if (grp.unloadedFromRam)
    {
        for (auto& s : grp.slots)
            s.cachedAudio.reset();
    }
    else
    {
        for (auto& s : grp.slots)
            if (s.sampleId.isNotEmpty())
                s.cachedAudio = getOrLoadSample(s.sampleId);
    }
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::applyPanningToGroup(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    auto& grp = groups[static_cast<size_t>(groupIdx)];

    std::vector<int> unlockedActive;
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
        if (!grp.slots[static_cast<size_t>(s)].locked && grp.slots[static_cast<size_t>(s)].sampleId.isNotEmpty())
            unlockedActive.push_back(s);

    const int n = static_cast<int>(unlockedActive.size());
    if (n == 0) return;

    for (int i = 0; i < n; ++i)
    {
        auto& slot = grp.slots[static_cast<size_t>(unlockedActive[static_cast<size_t>(i)])];
        const float frac = (n == 1) ? 0.5f : static_cast<float>(i) / static_cast<float>(n - 1);

        switch (grp.createPanMode)
        {
            case 0: // Wide, Even Spread (-0.85 .. +0.85)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.85f, 0.85f);
                break;
            case 1: // Wide, Center Empty (Pushes all layers outside center: -0.9..-0.35 or +0.35..+0.9)
            {
                const bool left = (i % 2 == 0);
                const float mag = 0.38f + uiRng.nextFloat() * 0.55f;
                slot.pan = left ? -mag : mag;
                break;
            }
            case 2: // Narrow (-0.28 .. +0.28)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.28f, 0.28f);
                break;
            case 3: // Center
                slot.pan = 0.0f;
                break;
            case 4: // Left, Even Spread (-0.90 .. -0.15)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.90f, -0.15f);
                break;
            case 5: // Left, Narrow (-0.55 .. -0.25)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.55f, -0.25f);
                break;
            case 6: // Right, Even Spread (+0.15 .. +0.90)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, 0.15f, 0.90f);
                break;
            default: // Right, Narrow (+0.25 .. +0.55)
                slot.pan = juce::jmap(frac, 0.0f, 1.0f, 0.25f, 0.55f);
                break;
        }
    }
}

void EnsembleXAudioProcessor::applyPitchRandToGroup(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    auto& grp = groups[static_cast<size_t>(groupIdx)];
    const auto& specs = getPitchRandSpecs();
    const auto& sp = specs[static_cast<size_t>(juce::jlimit(0, static_cast<int>(specs.size()) - 1, grp.createPitchIdx))];

    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& slot = grp.slots[static_cast<size_t>(s)];
        if (slot.locked || slot.sampleId.isEmpty()) continue;
        if (std::abs(sp.maxSemi - sp.minSemi) < 0.01f)
            slot.tuneSemi = 0.0f;
        else
            slot.tuneSemi = sp.minSemi + uiRng.nextFloat() * (sp.maxSemi - sp.minSemi);
    }
}

void EnsembleXAudioProcessor::randomizeGroupFull(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    if (libraryCatalog.empty()) return;

    auto& grp = groups[static_cast<size_t>(groupIdx)];
    grp.unloadedFromRam = false;

    const auto useChoices = getDynamicUseChoices(groupIdx);
    const int useIdx = juce::jlimit(0, std::max(0, static_cast<int>(useChoices.size()) - 1), grp.createUseIndex);
    const int mask = useChoices.empty() ? 0x1FF : useChoices[static_cast<size_t>(useIdx)].mask;

    auto collectPool = [&](bool strictPack, bool strictMask) -> std::vector<const SampleEntry*> {
        std::vector<const SampleEntry*> pool;
        for (const auto& e : libraryCatalog)
        {
            if (strictPack && !activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
                continue;
            if (strictMask && ((mask & (1 << e.categoryIndex)) == 0))
                continue;
            pool.push_back(&e);
        }
        return pool;
    };

    auto pool = collectPool(true, true);
    if (pool.empty()) pool = collectPool(true, false);
    if (pool.empty()) pool = collectPool(false, true);
    if (pool.empty()) pool = collectPool(false, false);
    if (pool.empty()) return;

    const int numInst = juce::jlimit(1, kNumSlotsPerGroup, grp.createNumInstruments);

    for (int s = 0; s < kNumSlotsPerGroup; ++s)
    {
        auto& slot = grp.slots[static_cast<size_t>(s)];
        if (slot.locked) continue; // Respect Slot Lock!

        slot.mute = false;
        slot.solo = false;

        if (s < numInst)
        {
            const auto* pick = pool[static_cast<size_t>(uiRng.nextInt(static_cast<int>(pool.size())))];
            slot.sampleId = pick->id;
            slot.sampleName = pick->displayName;
            slot.categoryIndex = pick->categoryIndex;
            slot.categoryTag = pick->categoryLabel;
            slot.cachedAudio = getOrLoadSample(pick->id);
            slot.volume = 0.76f + uiRng.nextFloat() * 0.24f;
        }
        else
        {
            slot.sampleId.clear();
            slot.sampleName = "EMPTY";
            slot.categoryTag = "-";
            slot.cachedAudio.reset();
            slot.volume = 0.85f;
            slot.pan = 0.0f;
            slot.tuneSemi = 0.0f;
        }
    }

    if (groupIdx != kFXGroupIndex)
    {
        applyPanningToGroup(groupIdx);
        applyPitchRandToGroup(groupIdx);
    }
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::diceGroupNumberOfInstruments(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    {
        const juce::ScopedLock sl(stateLock);
        groups[static_cast<size_t>(groupIdx)].createNumInstruments = uiRng.nextInt(juce::Range<int>(2, 9));
    }
    randomizeGroupFull(groupIdx);
}

void EnsembleXAudioProcessor::diceGroupUseCategory(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    {
        const juce::ScopedLock sl(stateLock);
        const auto choices = getDynamicUseChoices(groupIdx);
        if (!choices.empty())
            groups[static_cast<size_t>(groupIdx)].createUseIndex = uiRng.nextInt(static_cast<int>(choices.size()));
    }
    randomizeGroupFull(groupIdx);
}

void EnsembleXAudioProcessor::diceGroupPitchOnly(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    const auto& specs = getPitchRandSpecs();
    groups[static_cast<size_t>(groupIdx)].createPitchIdx = uiRng.nextInt(static_cast<int>(specs.size()));
    applyPitchRandToGroup(groupIdx);
}

void EnsembleXAudioProcessor::diceGroupPanOnly(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    groups[static_cast<size_t>(groupIdx)].createPanMode = uiRng.nextInt(getPanningModeNames().size());
    applyPanningToGroup(groupIdx);
}

void EnsembleXAudioProcessor::applyEnvelopeToAllIfGlobal(int sourceGroupIdx)
{
    if (!globalEnvelopeMode.load()) return;
    if (sourceGroupIdx < 0 || sourceGroupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    const auto& src = groups[static_cast<size_t>(sourceGroupIdx)];
    for (int g = 0; g < kTotalGroupBanks; ++g)
    {
        groups[static_cast<size_t>(g)].envOn     = src.envOn;
        groups[static_cast<size_t>(g)].attackMs  = src.attackMs;
        groups[static_cast<size_t>(g)].releaseMs = src.releaseMs;
    }
}

void EnsembleXAudioProcessor::applyUnityToAllIfGlobal(int sourceGroupIdx)
{
    if (!globalUnityMode.load()) return;
    if (sourceGroupIdx < 0 || sourceGroupIdx >= kNumDrumGroups) return;
    const juce::ScopedLock sl(stateLock);
    const auto& src = groups[static_cast<size_t>(sourceGroupIdx)];
    for (int g = 0; g < kNumDrumGroups; ++g)
    {
        groups[static_cast<size_t>(g)].unityOn = src.unityOn;
        groups[static_cast<size_t>(g)].unity   = src.unity;
    }
}

void EnsembleXAudioProcessor::assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleId)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks || slotIdx < 0 || slotIdx >= kNumSlotsPerGroup) return;
    const juce::ScopedLock sl(stateLock);

    auto& grp = groups[static_cast<size_t>(groupIdx)];
    grp.unloadedFromRam = false;

    std::shared_ptr<const SampleBufferData> audio;
    juce::String dispName = "EMPTY";
    juce::String catTag = "-";
    int catIdx = 0;

    if (sampleId.isNotEmpty())
    {
        for (const auto& e : libraryCatalog)
            if (e.id == sampleId) { dispName = e.displayName; catIdx = e.categoryIndex; catTag = e.categoryLabel; break; }
        audio = getOrLoadSample(sampleId);
    }

    auto& slot = grp.slots[static_cast<size_t>(slotIdx)];
    slot.sampleId = (audio != nullptr ? sampleId : juce::String());
    slot.sampleName = (audio != nullptr ? dispName : juce::String("EMPTY"));
    slot.categoryIndex = catIdx;
    slot.categoryTag = (audio != nullptr ? catTag : juce::String("-"));
    slot.cachedAudio = audio;
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::clearGroup(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    auto& grp = groups[static_cast<size_t>(groupIdx)];
    for (auto& slot : grp.slots)
    {
        if (slot.locked) continue;
        slot.sampleId.clear();
        slot.sampleName = "EMPTY";
        slot.categoryTag = "-";
        slot.cachedAudio.reset();
        slot.mute = false;
        slot.solo = false;
        slot.volume = 0.85f;
        slot.pan = 0.0f;
        slot.tuneSemi = 0.0f;
    }
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::clearAllGroups()
{
    const juce::ScopedLock sl(stateLock);
    for (int g = 0; g < kTotalGroupBanks; ++g)
    {
        groups[static_cast<size_t>(g)] = DrumGroup{};
        if (g == kFXGroupIndex)
            groups[static_cast<size_t>(g)].createNumInstruments = 10;
    }
    audioCache.clear();
    loadedRamBytes.store(0);
}

void EnsembleXAudioProcessor::loadDefaultEmptyState()
{
    clearAllGroups();
    masterEQ = MasterEqualizerSettings{};
    masterEqDirty.store(true);
    currentPresetName = "DEFAULT";
}

void EnsembleXAudioProcessor::copyGroup(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    clipboardGroup = groups[static_cast<size_t>(groupIdx)];
    hasClipboard = true;
}

void EnsembleXAudioProcessor::pasteGroup(int groupIdx)
{
    if (!hasClipboard || groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    groups[static_cast<size_t>(groupIdx)] = clipboardGroup;
    purgeUnusedSamplesFromRam();
}

// =========================================================================
// Preset Manager & XML State
// =========================================================================

juce::File EnsembleXAudioProcessor::getPresetsRootDirectory() const
{
    auto dir = getActiveDataFolder().getChildFile("Presets");
    dir.createDirectory();
    return dir;
}

std::vector<juce::File> EnsembleXAudioProcessor::getPresetsForActivePack() const
{
    std::vector<juce::File> result;
    auto root = getPresetsRootDirectory();
    juce::Array<juce::File> files;
    if (activePackName.equalsIgnoreCase("ALL"))
        root.findChildFiles(files, juce::File::findFiles, true, "*.enx");
    else
    {
        auto packDir = root.getChildFile(activePackName);
        if (packDir.isDirectory())
            packDir.findChildFiles(files, juce::File::findFiles, false, "*.enx");
    }
    files.sort();
    for (const auto& f : files) result.push_back(f);
    return result;
}

bool EnsembleXAudioProcessor::saveNamedPreset(const juce::String& presetName, const juce::String& targetPack)
{
    juce::String clean = juce::File::createLegalFileName(presetName.trim());
    if (clean.isEmpty()) clean = "UNTITLED";
    juce::String folderName = targetPack.trim().isEmpty() ? "ALL" : juce::File::createLegalFileName(targetPack.trim());
    auto dir = getPresetsRootDirectory().getChildFile(folderName);
    dir.createDirectory();
    auto file = dir.getChildFile(clean + ".enx");
    currentPresetName = clean.toUpperCase();
    std::unique_ptr<juce::XmlElement> xml(createStateXml());
    return xml != nullptr && xml->writeTo(file);
}

bool EnsembleXAudioProcessor::deleteNamedPreset(const juce::String& presetName, const juce::String& targetPack)
{
    juce::String clean = juce::File::createLegalFileName(presetName.trim());
    if (clean.isEmpty()) return false;
    juce::String folderName = targetPack.trim().isEmpty() ? "ALL" : juce::File::createLegalFileName(targetPack.trim());
    auto file = getPresetsRootDirectory().getChildFile(folderName).getChildFile(clean + ".enx");
    return file.existsAsFile() && file.deleteFile();
}

bool EnsembleXAudioProcessor::loadPresetFile(const juce::File& file)
{
    if (!file.existsAsFile()) return false;
    std::unique_ptr<juce::XmlElement> xml(juce::XmlDocument::parse(file));
    if (xml == nullptr) return false;
    applyStateXml(*xml);
    return true;
}

juce::XmlElement* EnsembleXAudioProcessor::createStateXml()
{
    auto* root = new juce::XmlElement("EnsembleXState");
    root->setAttribute("version", "1.0.3");
    root->setAttribute("presetName", currentPresetName);
    root->setAttribute("activePackName", activePackName);
    root->setAttribute("activeTheme", activeThemeIndex.load());
    root->setAttribute("uiScale", uiScaleMode.load());
    root->setAttribute("driveOn", driveOn.load());
    root->setAttribute("widthOn", widthOn.load());
    root->setAttribute("reverbOn", reverbOn.load());
    root->setAttribute("reverbMode", reverbMode.load());
    root->setAttribute("globEnv", globalEnvelopeMode.load());
    root->setAttribute("globUni", globalUnityMode.load());

    if (auto apvtsXml = apvts.copyState().createXml())
        root->addChildElement(apvtsXml.release());

    auto* eqXml = root->createNewChildElement("MasterEQ");
    eqXml->setAttribute("en", masterEQ.enabled);
    eqXml->setAttribute("hpC", masterEQ.hpCutoffHz);
    eqXml->setAttribute("hpP", masterEQ.hpPole);
    eqXml->setAttribute("hpR", masterEQ.hpRes);
    eqXml->setAttribute("lF", masterEQ.lowFreqHz);
    eqXml->setAttribute("lPk", masterEQ.lowIsPeak);
    eqXml->setAttribute("lG", masterEQ.lowGainDb);
    eqXml->setAttribute("lmF", masterEQ.lowMidFreqHz);
    eqXml->setAttribute("lmQ", masterEQ.lowMidQ);
    eqXml->setAttribute("lmG", masterEQ.lowMidGainDb);
    eqXml->setAttribute("hmF", masterEQ.highMidFreqHz);
    eqXml->setAttribute("hmQ", masterEQ.highMidQ);
    eqXml->setAttribute("hmG", masterEQ.highMidGainDb);
    eqXml->setAttribute("hF", masterEQ.highFreqHz);
    eqXml->setAttribute("hPk", masterEQ.highIsPeak);
    eqXml->setAttribute("hG", masterEQ.highGainDb);
    eqXml->setAttribute("lpC", masterEQ.lpCutoffHz);
    eqXml->setAttribute("lpP", masterEQ.lpPole);
    eqXml->setAttribute("lpR", masterEQ.lpRes);
    eqXml->setAttribute("outG", masterEQ.outputGain);

    auto* rXml = root->createNewChildElement("Realism");
    rXml->setAttribute("rrPitch", realism.fakeRRPitchCents);
    rXml->setAttribute("rrTone", realism.fakeRRToneAmount);
    rXml->setAttribute("humanMs", realism.humanizeMs);
    rXml->setAttribute("randVol", realism.randomVolDb);
    rXml->setAttribute("startMs", realism.startOffsetMs);
    rXml->setAttribute("velTone", realism.velToTone);

    auto* groupsXml = root->createNewChildElement("Groups");
    for (int g = 0; g < kTotalGroupBanks; ++g)
    {
        const auto& grp = groups[static_cast<size_t>(g)];
        auto* gXml = groupsXml->createNewChildElement("Group");
        gXml->setAttribute("idx", g);
        gXml->setAttribute("unld", grp.unloadedFromRam);
        gXml->setAttribute("mute", grp.mute);
        gXml->setAttribute("solo", grp.solo);
        gXml->setAttribute("lfOn", grp.lowFilterOn);
        gXml->setAttribute("lfMd", grp.lowFilterMode);
        gXml->setAttribute("lfFr", grp.lowFilterFreq);
        gXml->setAttribute("lfGr", grp.lowFilterGainRes);
        gXml->setAttribute("hfOn", grp.highFilterOn);
        gXml->setAttribute("hfMd", grp.highFilterMode);
        gXml->setAttribute("hfFr", grp.highFilterFreq);
        gXml->setAttribute("hfGr", grp.highFilterGainRes);
        gXml->setAttribute("eOn", grp.envOn);
        gXml->setAttribute("att", grp.attackMs);
        gXml->setAttribute("rel", grp.releaseMs);
        gXml->setAttribute("pit", grp.groupPitch);
        gXml->setAttribute("uOn", grp.unityOn);
        gXml->setAttribute("uni", grp.unity);
        gXml->setAttribute("vol", grp.groupVolume);
        gXml->setAttribute("mC", grp.micClose);
        gXml->setAttribute("mM", grp.micMid);
        gXml->setAttribute("mF", grp.micFar);
        gXml->setAttribute("mR", grp.micRoom);
        gXml->setAttribute("cNum", grp.createNumInstruments);
        gXml->setAttribute("cUse", grp.createUseIndex);
        gXml->setAttribute("cPit", grp.createPitchIdx);
        gXml->setAttribute("cPan", grp.createPanMode);

        for (int s = 0; s < kNumSlotsPerGroup; ++s)
        {
            const auto& sl = grp.slots[static_cast<size_t>(s)];
            auto* sXml = gXml->createNewChildElement("Slot");
            sXml->setAttribute("idx", s);
            sXml->setAttribute("id", sl.sampleId);
            sXml->setAttribute("lck", sl.locked);
            sXml->setAttribute("mute", sl.mute);
            sXml->setAttribute("solo", sl.solo);
            sXml->setAttribute("vol", sl.volume);
            sXml->setAttribute("pan", sl.pan);
            sXml->setAttribute("tune", sl.tuneSemi);
        }
    }
    return root;
}

void EnsembleXAudioProcessor::applyStateXml(const juce::XmlElement& xml)
{
    if (!xml.hasTagName("EnsembleXState")) return;

    const juce::ScopedLock sl(stateLock);
    currentPresetName = xml.getStringAttribute("presetName", "DEFAULT");
    activePackName    = xml.getStringAttribute("activePackName", "ALL");
    activeThemeIndex.store(juce::jlimit(0, 9, xml.getIntAttribute("activeTheme", defaultThemeIndex.load())));
    uiScaleMode.store(juce::jlimit(0, 2, xml.getIntAttribute("uiScale", 1)));
    driveOn.store(xml.getBoolAttribute("driveOn", true));
    widthOn.store(xml.getBoolAttribute("widthOn", true));
    reverbOn.store(xml.getBoolAttribute("reverbOn", true));
    reverbMode.store(juce::jlimit(0, kNumReverbPresets - 1, xml.getIntAttribute("reverbMode", 0)));
    globalEnvelopeMode.store(xml.getBoolAttribute("globEnv", false));
    globalUnityMode.store(xml.getBoolAttribute("globUni", false));

    if (auto* paramsXml = xml.getChildByName(apvts.state.getType().toString()))
        apvts.replaceState(juce::ValueTree::fromXml(*paramsXml));

    if (auto* eqXml = xml.getChildByName("MasterEQ"))
    {
        masterEQ.enabled       = eqXml->getBoolAttribute("en", true);
        masterEQ.hpCutoffHz    = static_cast<float>(eqXml->getDoubleAttribute("hpC", 24.0));
        masterEQ.hpPole        = juce::jlimit(0, 2, eqXml->getIntAttribute("hpP", 0));
        masterEQ.hpRes         = static_cast<float>(eqXml->getDoubleAttribute("hpR", 0.707));
        masterEQ.lowFreqHz     = static_cast<float>(eqXml->getDoubleAttribute("lF", 90.0));
        masterEQ.lowIsPeak     = eqXml->getBoolAttribute("lPk", false);
        masterEQ.lowGainDb     = static_cast<float>(eqXml->getDoubleAttribute("lG", 0.0));
        masterEQ.lowMidFreqHz  = static_cast<float>(eqXml->getDoubleAttribute("lmF", 480.0));
        masterEQ.lowMidQ       = static_cast<float>(eqXml->getDoubleAttribute("lmQ", 1.1));
        masterEQ.lowMidGainDb  = static_cast<float>(eqXml->getDoubleAttribute("lmG", 0.0));
        masterEQ.highMidFreqHz = static_cast<float>(eqXml->getDoubleAttribute("hmF", 2400.0));
        masterEQ.highMidQ      = static_cast<float>(eqXml->getDoubleAttribute("hmQ", 1.2));
        masterEQ.highMidGainDb = static_cast<float>(eqXml->getDoubleAttribute("hmG", 0.0));
        masterEQ.highFreqHz    = static_cast<float>(eqXml->getDoubleAttribute("hF", 6500.0));
        masterEQ.highIsPeak    = eqXml->getBoolAttribute("hPk", false);
        masterEQ.highGainDb    = static_cast<float>(eqXml->getDoubleAttribute("hG", 0.0));
        masterEQ.lpCutoffHz    = static_cast<float>(eqXml->getDoubleAttribute("lpC", 19500.0));
        masterEQ.lpPole        = juce::jlimit(0, 2, eqXml->getIntAttribute("lpP", 0));
        masterEQ.lpRes         = static_cast<float>(eqXml->getDoubleAttribute("lpR", 0.707));
        masterEQ.outputGain    = static_cast<float>(eqXml->getDoubleAttribute("outG", 1.0));
        masterEqDirty.store(true);
    }

    if (auto* rXml = xml.getChildByName("Realism"))
    {
        realism.fakeRRPitchCents = static_cast<float>(rXml->getDoubleAttribute("rrPitch", 8.0));
        realism.fakeRRToneAmount = static_cast<float>(rXml->getDoubleAttribute("rrTone", 0.55));
        realism.humanizeMs       = static_cast<float>(rXml->getDoubleAttribute("humanMs", 5.0));
        realism.randomVolDb      = static_cast<float>(rXml->getDoubleAttribute("randVol", 1.6));
        realism.startOffsetMs    = static_cast<float>(rXml->getDoubleAttribute("startMs", 1.5));
        realism.velToTone        = static_cast<float>(rXml->getDoubleAttribute("velTone", 0.65));
    }

    if (auto* groupsXml = xml.getChildByName("Groups"))
    {
        for (auto* gXml : groupsXml->getChildWithTagNameIterator("Group"))
        {
            const int g = gXml->getIntAttribute("idx", -1);
            if (g < 0 || g >= kTotalGroupBanks) continue;
            auto& grp = groups[static_cast<size_t>(g)];
            grp.unloadedFromRam   = gXml->getBoolAttribute("unld", false);
            grp.mute              = gXml->getBoolAttribute("mute", false);
            grp.solo              = gXml->getBoolAttribute("solo", false);
            grp.lowFilterOn       = gXml->getBoolAttribute("lfOn", false);
            grp.lowFilterMode     = juce::jlimit(0, 3, gXml->getIntAttribute("lfMd", 0));
            grp.lowFilterFreq     = static_cast<float>(gXml->getDoubleAttribute("lfFr", 120.0));
            grp.lowFilterGainRes  = static_cast<float>(gXml->getDoubleAttribute("lfGr", 0.0));
            grp.highFilterOn      = gXml->getBoolAttribute("hfOn", false);
            grp.highFilterMode    = juce::jlimit(0, 3, gXml->getIntAttribute("hfMd", 1));
            grp.highFilterFreq    = static_cast<float>(gXml->getDoubleAttribute("hfFr", 12000.0));
            grp.highFilterGainRes = static_cast<float>(gXml->getDoubleAttribute("hfGr", 0.0));
            grp.envOn             = gXml->getBoolAttribute("eOn", false);
            grp.attackMs          = static_cast<float>(gXml->getDoubleAttribute("att", 0.5));
            grp.releaseMs         = static_cast<float>(gXml->getDoubleAttribute("rel", 650.0));
            grp.groupPitch        = static_cast<float>(gXml->getDoubleAttribute("pit", 0.0));
            grp.unityOn           = gXml->getBoolAttribute("uOn", true);
            grp.unity             = static_cast<float>(gXml->getDoubleAttribute("uni", 0.78));
            grp.groupVolume       = static_cast<float>(gXml->getDoubleAttribute("vol", 0.85));
            grp.micClose          = static_cast<float>(gXml->getDoubleAttribute("mC", 1.0));
            grp.micMid            = static_cast<float>(gXml->getDoubleAttribute("mM", 0.9));
            grp.micFar            = static_cast<float>(gXml->getDoubleAttribute("mF", 0.75));
            grp.micRoom           = static_cast<float>(gXml->getDoubleAttribute("mR", 0.65));
            grp.createNumInstruments = gXml->getIntAttribute("cNum", 4);
            grp.createUseIndex       = gXml->getIntAttribute("cUse", 0);
            grp.createPitchIdx       = gXml->getIntAttribute("cPit", 5);
            grp.createPanMode        = gXml->getIntAttribute("cPan", 0);

            for (auto* sXml : gXml->getChildWithTagNameIterator("Slot"))
            {
                const int s = sXml->getIntAttribute("idx", -1);
                if (s < 0 || s >= kNumSlotsPerGroup) continue;
                auto& slot = grp.slots[static_cast<size_t>(s)];
                slot.locked   = sXml->getBoolAttribute("lck", false);
                slot.mute     = sXml->getBoolAttribute("mute", false);
                slot.solo     = sXml->getBoolAttribute("solo", false);
                slot.volume   = static_cast<float>(sXml->getDoubleAttribute("vol", 0.85));
                slot.pan      = static_cast<float>(sXml->getDoubleAttribute("pan", 0.0));
                slot.tuneSemi = static_cast<float>(sXml->getDoubleAttribute("tune", 0.0));

                const juce::String sid = sXml->getStringAttribute("id");
                if (sid.isNotEmpty())
                {
                    slot.sampleId = sid;
                    slot.sampleName = juce::File(sid).getFileNameWithoutExtension();
                    slot.cachedAudio = grp.unloadedFromRam ? nullptr : getOrLoadSample(sid);
                    slot.categoryTag = "-";
                    for (const auto& e : libraryCatalog)
                        if (e.id == sid) { slot.categoryIndex = e.categoryIndex; slot.categoryTag = e.categoryLabel; break; }
                }
                else
                {
                    slot.sampleId.clear();
                    slot.sampleName = "EMPTY";
                    slot.categoryTag = "-";
                    slot.cachedAudio.reset();
                }
            }
        }
    }
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::savePackConfigToDisk()
{
    auto cfgFile = getActiveDataFolder().getChildFile("packs_v103.xml");
    juce::XmlElement xml("EnsembleXPacks");
    xml.setAttribute("version", "1.0.3");

    for (const auto& pk : userPacks)
    {
        auto* pXml = xml.createNewChildElement("Pack");
        pXml->setAttribute("name", pk.name);
        for (int c = 0; c < kNumPackCategories; ++c)
        {
            auto* cXml = pXml->createNewChildElement("Cat");
            cXml->setAttribute("idx", c);
            cXml->setAttribute("label", pk.categoryNames[static_cast<size_t>(c)]);
            for (const auto& f : pk.categoryFiles[static_cast<size_t>(c)])
            {
                auto* fXml = cXml->createNewChildElement("File");
                fXml->setAttribute("path", f.getFullPathName());
            }
        }
    }
    xml.writeTo(cfgFile);
}

void EnsembleXAudioProcessor::loadPackConfigFromDisk()
{
    auto cfgFile = getActiveDataFolder().getChildFile("packs_v103.xml");
    if (!cfgFile.existsAsFile()) return;
    if (auto xml = juce::XmlDocument::parse(cfgFile))
    {
        userPacks.clear();
        for (auto* pXml : xml->getChildWithTagNameIterator("Pack"))
        {
            UserPack pk;
            pk.name = pXml->getStringAttribute("name");
            pk.categoryNames = getDefaultCategoryNames();
            for (auto* cXml : pXml->getChildWithTagNameIterator("Cat"))
            {
                const int c = cXml->getIntAttribute("idx", -1);
                if (c < 0 || c >= kNumPackCategories) continue;
                const auto lbl = cXml->getStringAttribute("label");
                if (lbl.isNotEmpty()) pk.categoryNames[static_cast<size_t>(c)] = lbl;
                for (auto* fXml : cXml->getChildWithTagNameIterator("File"))
                {
                    juce::File f(fXml->getStringAttribute("path"));
                    if (f.existsAsFile())
                        pk.categoryFiles[static_cast<size_t>(c)].push_back(f);
                }
            }
            if (pk.name.isNotEmpty())
                userPacks.push_back(pk);
        }
    }
}

void EnsembleXAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    std::unique_ptr<juce::XmlElement> xml(createStateXml());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void EnsembleXAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr)
        applyStateXml(*xml);
}

juce::AudioProcessorEditor* EnsembleXAudioProcessor::createEditor()
{
    return new EnsembleXAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EnsembleXAudioProcessor();
}
