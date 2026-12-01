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
    loadBootstrapDataFolderPath();
    loadPackConfigFromDisk();
    rescanAllPacks();

    // 100% Empty Default State (ZERO demo sounds, 0.0 MB RAM, 0.0% idle CPU)
    loadDefaultEmptyState();
}

EnsembleXAudioProcessor::~EnsembleXAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout EnsembleXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"eqMix", 1}, "EQ DNA Mix", 0.0f, 1.0f, 0.70f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"drive", 1}, "Drive", 0.0f, 1.0f, 0.15f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"width", 1}, "Width", 0.0f, 2.0f, 1.10f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"velVol", 1}, "Vel to Vol", 0.0f, 1.0f, 0.75f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micClose", 1}, "Close Mic", 0.0f, 1.5f, 1.00f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micMid", 1},   "Mid Mic",   0.0f, 1.5f, 0.72f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micFar", 1},   "Far Mic",   0.0f, 1.5f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"micRoom", 1},  "Room Mic",  0.0f, 1.5f, 0.45f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revMix", 1},      "Reverb Mix",    0.0f, 1.0f, 0.25f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revPreDelay", 1}, "Pre Delay",     0.0f, 120.0f, 22.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revSize", 1},     "Reverb Size",   0.0f, 1.0f, 0.58f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"revFilter", 1},   "Reverb Filter", 0.0f, 1.0f, 0.48f));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"masterOut", 1}, "Master Output", 0.0f, 1.5f, 0.92f));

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
    eqDnaLow.reset();
    eqDnaMid.reset();
    eqDnaHigh.reset();
    eqDnaHP.reset();
    eqDnaLP.reset();
    masterRevHP.reset();

    closePunchEQ.setPeakEQ(140.0f, 0.9f, 2.2f, static_cast<float>(currentSampleRate));
    midMicLP.setLowPass(8800.0f, 0.7f, static_cast<float>(currentSampleRate));
    farMicLP.setLowPass(5200.0f, 0.7f, static_cast<float>(currentSampleRate));
    farMicHP.setHighPass(130.0f, 0.7f, static_cast<float>(currentSampleRate));

    updateGlobalDspFilters(true);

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

void EnsembleXAudioProcessor::updateGlobalDspFilters(bool force)
{
    const float sr = static_cast<float>(currentSampleRate);
    const int eqIdx = juce::jlimit(0, kNumEqDnaPresets - 1, eqDnaMode.load());
    if (force || eqIdx != lastAppliedEqMode)
    {
        lastAppliedEqMode = eqIdx;
        const auto& spec = getEqDnaPresets()[static_cast<size_t>(eqIdx)];
        eqDnaLow.setPeakEQ(spec.lowFreq, spec.lowQ, spec.lowDb, sr);
        eqDnaMid.setPeakEQ(spec.midFreq, spec.midQ, spec.midDb, sr);
        eqDnaHigh.setHighShelf(spec.highFreq, spec.highDb, sr);
        if (spec.useHpFilter) eqDnaHP.setHighPass(spec.hpFreq, 0.707f, sr);
        if (spec.useLpFilter) eqDnaLP.setLowPass(spec.lpFreq, 0.707f, sr);
    }

    const int revIdx = juce::jlimit(0, kNumReverbPresets - 1, reverbMode.load());
    if (force || revIdx != lastAppliedRevMode)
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

void EnsembleXAudioProcessor::auditionCatalogSampleFromUI(const juce::String& sampleId)
{
    auto audio = getOrLoadSample(sampleId);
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
    v.groupShelf.reset();

    float velCutoff = 2200.0f + std::pow(juce::jlimit(0.05f, 1.0f, velocity), 1.4f) * 16500.0f;
    velCutoff = juce::jmap(realism.velToTone, 18000.0f, velCutoff);
    if (grp.filterOn)
        velCutoff = std::min(velCutoff, grp.cutoffHz);
    v.toneLP.setLowPass(velCutoff, grp.filterOn ? grp.resonance : 0.707f, srF);

    const float rrFreq = 750.0f + dspRng.nextFloat() * 1950.0f;
    const float rrDb = (dspRng.nextFloat() * 2.0f - 1.0f) * 2.6f * realism.fakeRRToneAmount;
    v.rrBell.setPeakEQ(rrFreq, 1.4f, rrDb, srF);

    v.useGroupShelf = grp.filterOn && std::abs(grp.shelfGainDb) > 0.1f;
    if (v.useGroupShelf)
        v.groupShelf.setHighShelf(2800.0f, grp.shelfGainDb, srF);
}

void EnsembleXAudioProcessor::triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot)
{
    if (groupIdx < 0 || groupIdx >= kNumDrumGroups) return;

    bool anyGroupSolo = false;
    for (int g = 0; g < kNumDrumGroups; ++g)
        if (groups[static_cast<size_t>(g)].solo) { anyGroupSolo = true; break; }

    const auto& grp = groups[static_cast<size_t>(groupIdx)];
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
    if (fxBank.mute) return;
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

    // Ultra-Low-CPU Idle Bypass
    bool anyActiveVoice = false;
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[static_cast<size_t>(i)].active) { anyActiveVoice = true; break; }

    if (!anyActiveVoice && loadedRamBytes.load() == 0)
    {
        activeVoiceCount.store(0);
        cpuUsagePercent.store(cpuUsagePercent.load() * 0.75f);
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

    const float eqMixAmt   = eqDnaOn.load() ? apvts.getRawParameterValue("eqMix")->load() : 0.0f;
    const float driveAmt   = apvts.getRawParameterValue("drive")->load();
    const float widthAmt   = apvts.getRawParameterValue("width")->load();
    const float revMixAmt  = reverbOn.load() ? apvts.getRawParameterValue("revMix")->load() : 0.0f;
    const float revPreMs   = apvts.getRawParameterValue("revPreDelay")->load();
    const float revSize    = apvts.getRawParameterValue("revSize")->load();
    const float revFilter  = apvts.getRawParameterValue("revFilter")->load();
    const float masterGain = apvts.getRawParameterValue("masterOut")->load();

    updateGlobalDspFilters(false);

    const auto& eqSpec  = getEqDnaPresets()[static_cast<size_t>(juce::jlimit(0, kNumEqDnaPresets - 1, eqDnaMode.load()))];
    const auto& revSpec = getReverbPresets()[static_cast<size_t>(juce::jlimit(0, kNumReverbPresets - 1, reverbMode.load()))];

    const int midDelayL = static_cast<int>(0.0075 * currentSampleRate);
    const int midDelayR = static_cast<int>(0.0092 * currentSampleRate);
    const int farDelayL = static_cast<int>(0.0205 * currentSampleRate);
    const int farDelayR = static_cast<int>(0.0245 * currentSampleRate);

    const float effRevSize   = juce::jlimit(0.05f, 0.98f, revSize * revSpec.sizeScale);
    const float effRevDamp   = juce::jlimit(0.04f, 0.88f, (1.0f - revFilter) * 0.68f + revSpec.dampOffset);
    const float effRevPreMs  = juce::jlimit(1.0f, 220.0f, revPreMs * revSpec.preDelayScale);

    int activeCount = 0;

    for (int n = 0; n < numSamples; ++n)
    {
        float busCloseL = 0.0f, busCloseR = 0.0f;
        float busMidL   = 0.0f, busMidR   = 0.0f;
        float busFarL   = 0.0f, busFarR   = 0.0f;
        float busRoomL  = 0.0f, busRoomR  = 0.0f;

        int sampleActive = 0;

        for (int i = 0; i < kMaxVoices; ++i)
        {
            auto& v = voices[static_cast<size_t>(i)];
            if (!v.active || v.sample == nullptr) continue;

            ++sampleActive;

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
            if (v.useGroupShelf)
                v.groupShelf.processStereo(sL, sR);

            sL *= v.gainL * v.envLevel;
            sR *= v.gainR * v.envLevel;

            busCloseL += sL * v.micCloseSend;
            busCloseR += sR * v.micCloseSend;
            busMidL   += sL * v.micMidSend;
            busMidR   += sR * v.micMidSend;
            busFarL   += sL * v.micFarSend;
            busFarR   += sR * v.micFarSend;
            busRoomL  += sL * v.micRoomSend;
            busRoomR  += sR * v.micRoomSend;
        }

        if (n == 0) activeCount = sampleActive;

        // 4 Virtual Mic Buses
        closePunchEQ.processStereo(busCloseL, busCloseR);

        float mL = 0.0f, mR = 0.0f;
        midMicDelay.pushAndRead(busMidL, busMidR, midDelayL, midDelayR, mL, mR);
        midMicLP.processStereo(mL, mR);

        float fL = 0.0f, fR = 0.0f;
        farMicDelay.pushAndRead(busFarL, busFarR, farDelayL, farDelayR, fL, fR);
        farMicHP.processStereo(fL, fR);
        farMicLP.processStereo(fL, fR);

        float rL = 0.0f, rR = 0.0f;
        roomMicReverb.processStereo(busRoomL, busRoomR, 0.52f, 0.35f, 34.0f, 1.10f, rL, rR);

        float mixL = busCloseL * closeGain + mL * midGain * 0.85f + fL * farGain * 0.78f + rL * roomGain * 0.95f;
        float mixR = busCloseR * closeGain + mR * midGain * 0.85f + fR * farGain * 0.78f + rR * roomGain * 0.95f;

        // 10 EQ DNA 3-Band Multi-Curve (Parallel MIX)
        if (eqMixAmt > 0.001f)
        {
            float eqL = mixL, eqR = mixR;
            if (eqSpec.useHpFilter) eqDnaHP.processStereo(eqL, eqR);
            eqDnaLow.processStereo(eqL, eqR);
            eqDnaMid.processStereo(eqL, eqR);
            eqDnaHigh.processStereo(eqL, eqR);
            if (eqSpec.useLpFilter) eqDnaLP.processStereo(eqL, eqR);

            mixL = mixL * (1.0f - eqMixAmt) + eqL * eqMixAmt;
            mixR = mixR * (1.0f - eqMixAmt) + eqR * eqMixAmt;
        }

        // Analog Drive
        if (driveAmt > 0.005f)
        {
            const float drv = 1.0f + driveAmt * 3.8f;
            const float comp = 1.0f / std::tanh(drv);
            mixL = std::tanh(mixL * drv) * comp;
            mixR = std::tanh(mixR * drv) * comp;
        }

        // Clean Stereo Width Enhancer
        const float mid  = 0.5f * (mixL + mixR);
        const float side = 0.5f * (mixL - mixR) * widthAmt;
        mixL = mid + side;
        mixR = mid - side;

        // 10 Drum Reverb Bus
        if (revMixAmt > 0.001f)
        {
            float rvL = 0.0f, rvR = 0.0f;
            masterReverb.processStereo(mixL, mixR, effRevSize, effRevDamp, effRevPreMs, revSpec.stereoSpread, rvL, rvR);
            masterRevHP.processStereo(rvL, rvR);
            mixL = mixL * (1.0f - revMixAmt * 0.35f) + rvL * revMixAmt * revSpec.wetGain;
            mixR = mixR * (1.0f - revMixAmt * 0.35f) + rvR * revMixAmt * revSpec.wetGain;
        }

        outL[n] = std::tanh(mixL * masterGain);
        outR[n] = std::tanh(mixR * masterGain);
    }

    activeVoiceCount.store(activeCount);

    const auto tickEnd = juce::Time::getHighResolutionTicks();
    const double elapsedSec = juce::Time::highResolutionTicksToSeconds(tickEnd - tickStart);
    const double blockSec = static_cast<double>(numSamples) / currentSampleRate;
    const float instantCpu = static_cast<float>((elapsedSec / std::max(1e-6, blockSec)) * 100.0);
    cpuUsagePercent.store(cpuUsagePercent.load() * 0.85f + juce::jlimit(0.0f, 100.0f, instantCpu) * 0.15f);
}

// =========================================================================
// Custom User Data Folder Management (Choose Any Drive / Folder!)
// =========================================================================

juce::File EnsembleXAudioProcessor::getBootstrapPointerFile() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("NoiseMu6ixStudio");
    dir.createDirectory();
    return dir.getChildFile("EnsembleX_data_path.xml");
}

void EnsembleXAudioProcessor::loadBootstrapDataFolderPath()
{
    auto ptrFile = getBootstrapPointerFile();
    if (ptrFile.existsAsFile())
    {
        if (auto xml = juce::XmlDocument::parse(ptrFile))
        {
            juce::File f(xml->getStringAttribute("dataFolder"));
            if (f != juce::File())
                customDataFolder = f;
        }
    }
    if (customDataFolder == juce::File())
    {
        // Friendly visible default: Documents/ENSEMBLE_X_DATA
        customDataFolder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                               .getChildFile("ENSEMBLE_X_DATA");
    }
    customDataFolder.createDirectory();
}

void EnsembleXAudioProcessor::saveBootstrapDataFolderPath()
{
    juce::XmlElement xml("EnsembleXDataPath");
    xml.setAttribute("dataFolder", customDataFolder.getFullPathName());
    xml.writeTo(getBootstrapPointerFile());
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
    saveBootstrapDataFolderPath();

    // If new folder already has packs.xml, load it; otherwise save current packs into new folder!
    auto packsFile = customDataFolder.getChildFile("packs.xml");
    if (packsFile.existsAsFile())
    {
        loadPackConfigFromDisk();
        rescanAllPacks();
    }
    else
    {
        savePackConfigToDisk();
    }
    getPresetsRootDirectory(); // Ensure Presets/ subfolder exists immediately
}

void EnsembleXAudioProcessor::openDataFolderInExplorer() const
{
    auto dir = getActiveDataFolder();
    dir.createDirectory();
    dir.revealToUser();
}

// =========================================================================
// Simplified Pack + Auto-Frequency Sort + Direct Drag & Drop
// =========================================================================

bool EnsembleXAudioProcessor::addUserPackFromFolder(const juce::File& folder)
{
    if (!folder.isDirectory()) return false;
    const juce::ScopedLock sl(stateLock);

    juce::String baseName = folder.getFileName().toUpperCase();
    if (baseName.isEmpty()) baseName = "NEW PACK";

    for (const auto& pk : userPacks)
        if (pk.name.equalsIgnoreCase(baseName))
            return false;

    UserPack pk;
    pk.name = baseName;
    pk.rootFolder = folder;
    userPacks.push_back(pk);
    savePackConfigToDisk();
    rescanAllPacks();
    return true;
}

void EnsembleXAudioProcessor::deleteUserPack(int packIndex)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;

    const juce::String removedName = userPacks[static_cast<size_t>(packIndex)].name;
    userPacks.erase(userPacks.begin() + packIndex);
    if (activePackName.equalsIgnoreCase(removedName))
        activePackName = "ALL";

    savePackConfigToDisk();
    rescanAllPacks();
}

int EnsembleXAudioProcessor::handleDroppedFilesOrFolders(const juce::StringArray& paths, int targetPackIdx, SizeCategory targetCat)
{
    const juce::ScopedLock sl(stateLock);
    int addedCount = 0;

    for (const auto& path : paths)
    {
        juce::File f(path);
        if (f.isDirectory())
        {
            // Dropping a folder adds it directly as a new Auto-Sorted Pack!
            juce::String baseName = f.getFileName().toUpperCase();
            bool exists = false;
            for (const auto& pk : userPacks)
                if (pk.name.equalsIgnoreCase(baseName)) { exists = true; break; }
            if (!exists)
            {
                UserPack pk;
                pk.name = baseName.isNotEmpty() ? baseName : "DROPPED PACK";
                pk.rootFolder = f;
                userPacks.push_back(pk);
                ++addedCount;
            }
        }
        else if (f.existsAsFile())
        {
            const juce::String ext = f.getFileExtension().toLowerCase();
            if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac" || ext == ".ogg" || ext == ".mp3")
            {
                // Ensure there is at least one pack to drop loose files into
                if (userPacks.empty())
                {
                    UserPack pk;
                    pk.name = "MY DROPPED KIT";
                    userPacks.push_back(pk);
                    targetPackIdx = 0;
                }
                const int pIdx = juce::jlimit(0, static_cast<int>(userPacks.size()) - 1, targetPackIdx < 0 ? 0 : targetPackIdx);
                auto& pk = userPacks[static_cast<size_t>(pIdx)];

                bool dup = false;
                for (const auto& ef : pk.extraFiles)
                    if (ef.file == f) { dup = true; break; }

                if (!dup)
                {
                    // If user dropped specifically while viewing IMPACTS/FX, assign FX; otherwise Auto-Sort!
                    SizeCategory catToUse = (targetCat == SizeCategory::ImpactsFX) ? SizeCategory::ImpactsFX : SizeCategory::Any;
                    pk.extraFiles.push_back({ f, catToUse });
                    ++addedCount;
                }
            }
        }
    }

    if (addedCount > 0)
    {
        savePackConfigToDisk();
        rescanAllPacks();
    }
    return addedCount;
}

void EnsembleXAudioProcessor::retagSampleCategory(const juce::String& sampleId, SizeCategory newCat)
{
    const juce::ScopedLock sl(stateLock);
    autoTagCache[sampleId] = newCat;
    for (auto& e : libraryCatalog)
    {
        if (e.id == sampleId)
        {
            e.size = newCat;
            e.autoDetected = false;
        }
    }
    for (auto& g : groups)
        for (auto& s : g.slots)
            if (s.sampleId == sampleId)
                s.size = newCat;
    savePackConfigToDisk();
}

void EnsembleXAudioProcessor::addSingleFileToCatalog(const juce::File& f, const juce::String& packName, SizeCategory forcedSize)
{
    if (!f.existsAsFile()) return;
    const juce::String fPath = f.getFullPathName();
    for (const auto& ex : libraryCatalog)
        if (ex.id == fPath) return;

    SizeCategory sz = forcedSize;
    bool isAuto = false;
    if (sz == SizeCategory::Any)
    {
        auto it = autoTagCache.find(fPath);
        if (it != autoTagCache.end())
        {
            sz = it->second;
            isAuto = false;
        }
        else
        {
            sz = classifyAudioSampleFast(formatManager, f);
            autoTagCache[fPath] = sz;
            isAuto = true;
        }
    }

    SampleEntry e;
    e.id = fPath;
    e.displayName = f.getFileNameWithoutExtension();
    e.file = f;
    e.packName = packName;
    e.size = sz;
    e.autoDetected = isAuto;
    libraryCatalog.push_back(e);
}

void EnsembleXAudioProcessor::scanFolderIntoCatalog(const juce::File& dir, const juce::String& packName)
{
    if (!dir.isDirectory()) return;
    juce::Array<juce::File> files;
    dir.findChildFiles(files, juce::File::findFiles, true, "*.wav;*.WAV;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
    files.sort();

    for (const auto& f : files)
        addSingleFileToCatalog(f, packName, SizeCategory::Any);
}

void EnsembleXAudioProcessor::rescanAllPacks()
{
    const juce::ScopedLock sl(stateLock);
    libraryCatalog.clear();

    for (const auto& pk : userPacks)
    {
        if (pk.rootFolder.isDirectory())
            scanFolderIntoCatalog(pk.rootFolder, pk.name);
        for (const auto& ef : pk.extraFiles)
            addSingleFileToCatalog(ef.file, pk.name, ef.forcedCategory);
    }
}

std::vector<SampleEntry> EnsembleXAudioProcessor::getSamplesForPackAndCategory(const juce::String& packName, SizeCategory cat)
{
    const juce::ScopedLock sl(stateLock);
    std::vector<SampleEntry> res;
    for (const auto& e : libraryCatalog)
    {
        if (packName.isNotEmpty() && !packName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(packName))
            continue;
        if (cat != SizeCategory::Any && e.size != cat)
            continue;
        res.push_back(e);
    }
    return res;
}

int EnsembleXAudioProcessor::countSamplesInPackCategory(const juce::String& packName, SizeCategory cat)
{
    const juce::ScopedLock sl(stateLock);
    int cnt = 0;
    for (const auto& e : libraryCatalog)
    {
        if (packName.isNotEmpty() && !packName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(packName))
            continue;
        if (cat != SizeCategory::Any && e.size != cat)
            continue;
        ++cnt;
    }
    return cnt;
}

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
        for (const auto& s : g.slots)
            if (s.sampleId.isNotEmpty())
                inUse[s.sampleId] = true;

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

void EnsembleXAudioProcessor::assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleId)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks || slotIdx < 0 || slotIdx >= kNumSlotsPerGroup) return;

    const juce::ScopedLock sl(stateLock);
    std::shared_ptr<const SampleBufferData> audio;
    juce::String dispName = "EMPTY";
    SizeCategory sz = (groupIdx == kFXGroupIndex)
                          ? SizeCategory::ImpactsFX
                          : getGroupKeyPairs()[static_cast<size_t>(groupIdx)].defaultSize;

    if (sampleId.isNotEmpty())
    {
        for (const auto& e : libraryCatalog)
            if (e.id == sampleId) { dispName = e.displayName; sz = e.size; break; }
        audio = getOrLoadSample(sampleId);
    }

    auto& slot = groups[static_cast<size_t>(groupIdx)].slots[static_cast<size_t>(slotIdx)];
    slot.sampleId = (audio != nullptr ? sampleId : juce::String());
    slot.sampleName = (audio != nullptr ? dispName : juce::String("EMPTY"));
    slot.size = sz;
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
        slot.sampleId.clear();
        slot.sampleName = "EMPTY";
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

void EnsembleXAudioProcessor::randomizeGroup(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    if (libraryCatalog.empty()) return;

    auto& grp = groups[static_cast<size_t>(groupIdx)];

    SizeCategory targetSize = (groupIdx == kFXGroupIndex)
                                  ? SizeCategory::ImpactsFX
                                  : getGroupKeyPairs()[static_cast<size_t>(groupIdx)].defaultSize;

    if (grp.createSizeFilter == 1) targetSize = SizeCategory::Big;
    else if (grp.createSizeFilter == 2) targetSize = SizeCategory::Medium;
    else if (grp.createSizeFilter == 3) targetSize = SizeCategory::Small;
    else if (grp.createSizeFilter == 4) targetSize = SizeCategory::High;
    else if (grp.createSizeFilter == 5) targetSize = SizeCategory::ImpactsFX;
    else if (grp.createSizeFilter == 6) targetSize = SizeCategory::Any;

    auto collectPool = [&](bool matchPack, bool matchSize) -> std::vector<const SampleEntry*> {
        std::vector<const SampleEntry*> pool;
        for (const auto& e : libraryCatalog)
        {
            if (matchPack && !activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
                continue;
            if (matchSize && targetSize != SizeCategory::Any && e.size != targetSize)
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
        slot.mute = false;
        slot.solo = false;

        if (s < numInst)
        {
            const auto* pick = pool[static_cast<size_t>(uiRng.nextInt(static_cast<int>(pool.size())))];
            slot.sampleId = pick->id;
            slot.sampleName = pick->displayName;
            slot.size = pick->size;
            slot.cachedAudio = getOrLoadSample(pick->id);
            slot.volume = 0.75f + uiRng.nextFloat() * 0.25f;

            if (groupIdx == kFXGroupIndex)
            {
                slot.pan = 0.0f;
                slot.tuneSemi = 0.0f;
            }
            else
            {
                if (numInst == 1 || grp.createPanMode == 1)
                    slot.pan = (uiRng.nextFloat() * 2.0f - 1.0f) * 0.16f;
                else if (grp.createPanMode == 0)
                    slot.pan = juce::jmap(static_cast<float>(s), 0.0f, static_cast<float>(numInst - 1), -0.75f, 0.75f);
                else if (grp.createPanMode == 2)
                    slot.pan = (s % 2 == 0 ? -1.0f : 1.0f) * (0.55f + uiRng.nextFloat() * 0.40f);
                else
                    slot.pan = uiRng.nextFloat() * 2.0f - 1.0f;

                const float maxP = static_cast<float>(grp.createRandomPitch);
                slot.tuneSemi = (maxP > 0.0f) ? ((uiRng.nextFloat() * 2.0f - 1.0f) * maxP * 0.5f) : 0.0f;
            }
        }
        else
        {
            slot.sampleId.clear();
            slot.sampleName = "EMPTY";
            slot.cachedAudio.reset();
            slot.volume = 0.85f;
            slot.pan = 0.0f;
            slot.tuneSemi = 0.0f;
        }
    }
    purgeUnusedSamplesFromRam();
}

// =========================================================================
// Creator Preset Manager (Stored inside Custom Data Folder -> Presets/)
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
    for (const auto& f : files)
        result.push_back(f);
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
    if (file.existsAsFile())
        return file.deleteFile();
    return false;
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
    root->setAttribute("version", "1.0.2");
    root->setAttribute("presetName", currentPresetName);
    root->setAttribute("activePackName", activePackName);
    root->setAttribute("activeTheme", activeThemeIndex.load());
    root->setAttribute("uiScale", uiScaleMode.load());
    root->setAttribute("eqDnaOn", eqDnaOn.load());
    root->setAttribute("eqDnaMode", eqDnaMode.load());
    root->setAttribute("reverbOn", reverbOn.load());
    root->setAttribute("reverbMode", reverbMode.load());

    if (auto apvtsXml = apvts.copyState().createXml())
        root->addChildElement(apvtsXml.release());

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
        gXml->setAttribute("mute", grp.mute);
        gXml->setAttribute("solo", grp.solo);
        gXml->setAttribute("fOn", grp.filterOn);
        gXml->setAttribute("cut", grp.cutoffHz);
        gXml->setAttribute("res", grp.resonance);
        gXml->setAttribute("shf", grp.shelfGainDb);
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
        gXml->setAttribute("cSz", grp.createSizeFilter);
        gXml->setAttribute("cPit", grp.createRandomPitch);
        gXml->setAttribute("cPan", grp.createPanMode);

        for (int s = 0; s < kNumSlotsPerGroup; ++s)
        {
            const auto& sl = grp.slots[static_cast<size_t>(s)];
            auto* sXml = gXml->createNewChildElement("Slot");
            sXml->setAttribute("idx", s);
            sXml->setAttribute("id", sl.sampleId);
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
    activeThemeIndex.store(juce::jlimit(0, 9, xml.getIntAttribute("activeTheme", 0)));
    uiScaleMode.store(juce::jlimit(0, 2, xml.getIntAttribute("uiScale", 2)));
    eqDnaOn.store(xml.getBoolAttribute("eqDnaOn", true));
    eqDnaMode.store(juce::jlimit(0, kNumEqDnaPresets - 1, xml.getIntAttribute("eqDnaMode", 0)));
    reverbOn.store(xml.getBoolAttribute("reverbOn", true));
    reverbMode.store(juce::jlimit(0, kNumReverbPresets - 1, xml.getIntAttribute("reverbMode", 0)));

    if (auto* paramsXml = xml.getChildByName(apvts.state.getType().toString()))
        apvts.replaceState(juce::ValueTree::fromXml(*paramsXml));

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
            grp.mute        = gXml->getBoolAttribute("mute", false);
            grp.solo        = gXml->getBoolAttribute("solo", false);
            grp.filterOn    = gXml->getBoolAttribute("fOn", false);
            grp.cutoffHz    = static_cast<float>(gXml->getDoubleAttribute("cut", 14000.0));
            grp.resonance   = static_cast<float>(gXml->getDoubleAttribute("res", 0.75));
            grp.shelfGainDb = static_cast<float>(gXml->getDoubleAttribute("shf", 0.0));
            grp.envOn       = gXml->getBoolAttribute("eOn", false);
            grp.attackMs    = static_cast<float>(gXml->getDoubleAttribute("att", 0.5));
            grp.releaseMs   = static_cast<float>(gXml->getDoubleAttribute("rel", 650.0));
            grp.groupPitch  = static_cast<float>(gXml->getDoubleAttribute("pit", 0.0));
            grp.unityOn     = gXml->getBoolAttribute("uOn", true);
            grp.unity       = static_cast<float>(gXml->getDoubleAttribute("uni", 0.78));
            grp.groupVolume = static_cast<float>(gXml->getDoubleAttribute("vol", 0.85));
            grp.micClose    = static_cast<float>(gXml->getDoubleAttribute("mC", 1.0));
            grp.micMid      = static_cast<float>(gXml->getDoubleAttribute("mM", 0.9));
            grp.micFar      = static_cast<float>(gXml->getDoubleAttribute("mF", 0.75));
            grp.micRoom     = static_cast<float>(gXml->getDoubleAttribute("mR", 0.65));
            grp.createNumInstruments = gXml->getIntAttribute("cNum", 4);
            grp.createSizeFilter     = gXml->getIntAttribute("cSz", 0);
            grp.createRandomPitch    = gXml->getIntAttribute("cPit", 4);
            grp.createPanMode        = gXml->getIntAttribute("cPan", 0);

            for (auto* sXml : gXml->getChildWithTagNameIterator("Slot"))
            {
                const int s = sXml->getIntAttribute("idx", -1);
                if (s < 0 || s >= kNumSlotsPerGroup) continue;
                auto& slot = grp.slots[static_cast<size_t>(s)];
                slot.mute     = sXml->getBoolAttribute("mute", false);
                slot.solo     = sXml->getBoolAttribute("solo", false);
                slot.volume   = static_cast<float>(sXml->getDoubleAttribute("vol", 0.85));
                slot.pan      = static_cast<float>(sXml->getDoubleAttribute("pan", 0.0));
                slot.tuneSemi = static_cast<float>(sXml->getDoubleAttribute("tune", 0.0));

                const juce::String sid = sXml->getStringAttribute("id");
                if (sid.isNotEmpty())
                {
                    slot.cachedAudio = getOrLoadSample(sid);
                    slot.sampleId = (slot.cachedAudio != nullptr ? sid : juce::String());
                    slot.sampleName = (slot.cachedAudio != nullptr ? juce::File(sid).getFileNameWithoutExtension() : juce::String("EMPTY"));
                }
                else
                {
                    slot.sampleId.clear();
                    slot.sampleName = "EMPTY";
                    slot.cachedAudio.reset();
                }
            }
        }
    }
    purgeUnusedSamplesFromRam();
}

void EnsembleXAudioProcessor::savePackConfigToDisk()
{
    auto cfgFile = getActiveDataFolder().getChildFile("packs.xml");
    juce::XmlElement xml("EnsembleXPacks");
    xml.setAttribute("version", "1.0.2");

    for (const auto& pk : userPacks)
    {
        auto* pXml = xml.createNewChildElement("Pack");
        pXml->setAttribute("name", pk.name);
        pXml->setAttribute("root", pk.rootFolder.getFullPathName());
        for (const auto& ef : pk.extraFiles)
        {
            auto* fXml = pXml->createNewChildElement("ExtraFile");
            fXml->setAttribute("path", ef.file.getFullPathName());
            fXml->setAttribute("cat", static_cast<int>(ef.forcedCategory));
        }
    }

    auto* tagsXml = xml.createNewChildElement("AutoTags");
    for (const auto& kv : autoTagCache)
    {
        auto* tXml = tagsXml->createNewChildElement("Tag");
        tXml->setAttribute("id", kv.first);
        tXml->setAttribute("cat", static_cast<int>(kv.second));
    }

    xml.writeTo(cfgFile);
}

void EnsembleXAudioProcessor::loadPackConfigFromDisk()
{
    auto cfgFile = getActiveDataFolder().getChildFile("packs.xml");
    if (!cfgFile.existsAsFile()) return;
    if (auto xml = juce::XmlDocument::parse(cfgFile))
    {
        userPacks.clear();
        autoTagCache.clear();
        for (auto* pXml : xml->getChildWithTagNameIterator("Pack"))
        {
            UserPack pk;
            pk.name = pXml->getStringAttribute("name");
            pk.rootFolder = juce::File(pXml->getStringAttribute("root"));
            for (auto* fXml : pXml->getChildWithTagNameIterator("ExtraFile"))
            {
                DroppedFileEntry d;
                d.file = juce::File(fXml->getStringAttribute("path"));
                d.forcedCategory = static_cast<SizeCategory>(fXml->getIntAttribute("cat", static_cast<int>(SizeCategory::Any)));
                if (d.file.existsAsFile())
                    pk.extraFiles.push_back(d);
            }
            if (pk.name.isNotEmpty())
                userPacks.push_back(pk);
        }
        if (auto* tagsXml = xml->getChildByName("AutoTags"))
        {
            for (auto* tXml : tagsXml->getChildWithTagNameIterator("Tag"))
            {
                const auto sid = tXml->getStringAttribute("id");
                const int cat = tXml->getIntAttribute("cat", static_cast<int>(SizeCategory::Medium));
                if (sid.isNotEmpty())
                    autoTagCache[sid] = static_cast<SizeCategory>(juce::jlimit(0, 4, cat));
            }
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
