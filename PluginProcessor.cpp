#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <unordered_set>
#include <cstring>
#include <tuple>
#include <utility>

using namespace EnsembleX;

namespace
{
    static constexpr uint32_t kEnxMagic   = 0x34584E45u; // "ENX4" little-endian
    static constexpr uint32_t kEnxVersion = 4u;
    static constexpr int64_t  kEnxHeaderBytes = 24; // magic(4) + ver(4) + manifestOff(8) + manifestSize(8)
}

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

    // Auto-reconnect last used .enx soundbank if it still exists on disk
    if (currentEnxFile.existsAsFile())
    {
        juce::String err;
        loadMonolithEnx(currentEnxFile, err);
    }
    else
    {
        loadDefaultEmptyState();
    }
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
    monoBassSideHP1.reset();
    monoBassSideHP2.reset();
    eqHP1.reset(); eqHP2.reset();
    eqLow.reset(); eqLowMid.reset(); eqHighMid.reset(); eqHigh.reset();
    eqLP1.reset(); eqLP2.reset();

    const float srF = static_cast<float>(currentSampleRate);
    closePunchEQ.setPeakEQ(140.0f, 0.9f, 2.2f, srF);
    midMicLP.setLowPass(8800.0f, 0.7f, srF);
    farMicLP.setLowPass(5200.0f, 0.7f, srF);
    farMicHP.setHighPass(130.0f, 0.7f, srF);

    // 4th-order 150 Hz Side-Channel High-Pass -> Clean Phase-Coherent Mono Bass below 150 Hz
    monoBassSideHP1.setHighPass(150.0f, 0.7071f, srF);
    monoBassSideHP2.setHighPass(150.0f, 0.7071f, srF);

    masterEqDirty.store(true);
    lastAppliedRevMode = -1;
    updateMasterEqFilters();
    idleTailSamples = 0;

    for (auto& v : voices)
        v.active = false;
    for (auto& pr : perfRuntime)
        pr = GroupPerformRuntime{};
}

void EnsembleXAudioProcessor::releaseResources()
{
    midMicDelay.clear();
    farMicDelay.clear();
    roomMicReverb.clear();
    masterReverb.clear();
    for (auto& pr : perfRuntime)
        pr = GroupPerformRuntime{};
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
    if (midiNote < 0 || midiNote >= 128) return;
    midiKeyDown[static_cast<size_t>(midiNote)].store(0);

    int start1, size1, start2, size2;
    triggerFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        triggerBuffer[static_cast<size_t>(start1)] = { 3, midiNote, -1, 0.0f };
        triggerFifo.finishedWrite(1);
    }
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

void EnsembleXAudioProcessor::auditionSampleUidDirectlyFromUI(const juce::String& uid)
{
    if (uid.isEmpty()) return;
    auto audio = loadSampleAudio(uid);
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

// =========================================================================
// Per-Group PERFORM Timing & Voice Spawning
// =========================================================================

int EnsembleXAudioProcessor::computePerformIntervalSamples(const DrumGroup& grp) const
{
    double intervalSec = 0.125;
    if (grp.performSync)
    {
        const double bpm = juce::jlimit(40.0, 260.0, lastHostBpm);
        const double qBeats = getPerformRateQuarterBeats(grp.performRateIdx);
        intervalSec = (60.0 / bpm) * qBeats;
    }
    else
    {
        // Free ms speed mapped from rate dropdown (slow to ultra-fast roll)
        static constexpr double freeSec[6] = { 0.42, 0.24, 0.16, 0.11, 0.08, 0.055 };
        intervalSec = freeSec[juce::jlimit(0, 5, grp.performRateIdx)];
    }
    return std::max(128, static_cast<int>(intervalSec * currentSampleRate));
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

            const auto& grp = groups[static_cast<size_t>(g)];
            auto& pr = perfRuntime[static_cast<size_t>(g)];

            if (grp.performMode == PerfOff)
            {
                pr.holding = false;
                pr.flamPending = false;
                triggerDrumGroupVoices(g, isRight, vel, -1);
            }
            else if (grp.performMode == PerfFlam)
            {
                // Soft grace note immediately on opposite hand, full main hit 16..56ms later!
                const float graceVel = vel * juce::jmap(grp.performDepth, 0.0f, 1.0f, 0.36f, 0.62f);
                const float gapMs    = juce::jmap(grp.performDepth, 0.0f, 1.0f, 16.0f, 56.0f);
                triggerDrumGroupVoices(g, !isRight, graceVel, -1);
                pr.holding = false;
                pr.flamPending = true;
                pr.flamDelaySamples = std::max(64, static_cast<int>(gapMs * 0.001 * currentSampleRate));
                pr.flamMainRightHand = isRight;
                pr.flamMainVelocity = vel;
            }
            else
            {
                // CRESC (1), SWELL (2), ROLL (4), REPEAT (5)
                float firstVel = vel;
                if (grp.performMode == PerfCresc)      firstVel = vel * 0.18f;
                else if (grp.performMode == PerfSwell) firstVel = vel * 0.20f;
                else if (grp.performMode == PerfRoll)  firstVel = vel * 0.78f;

                triggerDrumGroupVoices(g, isRight, firstVel, -1);

                pr.holding = true;
                pr.flamPending = false;
                pr.heldNote = note;
                pr.rightHandNext = !isRight;
                pr.baseVelocity = vel;
                pr.stepCount = 1;
                pr.samplesUntilNextHit = computePerformIntervalSamples(grp);
            }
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

void EnsembleXAudioProcessor::handleMidiNoteOffInternal(int note)
{
    if (note >= 0 && note < 128)
        midiKeyDown[static_cast<size_t>(note)].store(0);

    for (int g = 0; g < kNumDrumGroups; ++g)
    {
        auto& pr = perfRuntime[static_cast<size_t>(g)];
        if (pr.holding && pr.heldNote == note)
        {
            pr.holding = false;
            pr.heldNote = -1;
        }
    }
}

void EnsembleXAudioProcessor::stepPerformRuntimes(int numSamples)
{
    for (int g = 0; g < kNumDrumGroups; ++g)
    {
        auto& pr = perfRuntime[static_cast<size_t>(g)];
        const auto& grp = groups[static_cast<size_t>(g)];

        // 1. One-shot FLAM main hit
        if (pr.flamPending)
        {
            pr.flamDelaySamples -= numSamples;
            if (pr.flamDelaySamples <= 0)
            {
                pr.flamPending = false;
                triggerDrumGroupVoices(g, pr.flamMainRightHand, pr.flamMainVelocity, -1);
            }
        }

        // 2. Sustained CRESC / SWELL / ROLL / REPEAT
        if (pr.holding)
        {
            if (grp.performMode == PerfOff || grp.performMode == PerfFlam)
            {
                pr.holding = false;
                continue;
            }

            pr.samplesUntilNextHit -= numSamples;
            if (pr.samplesUntilNextHit <= 0)
            {
                const int interval = computePerformIntervalSamples(grp);
                const float depth = juce::jlimit(0.05f, 1.0f, grp.performDepth);
                float hitVel = pr.baseVelocity;

                if (grp.performMode == PerfCresc)
                {
                    // Smooth build from 18% -> 100% over 6..24 steps (based on Depth)
                    const float totalSteps = juce::jmap(depth, 0.05f, 1.0f, 6.0f, 24.0f);
                    const float t = juce::jlimit(0.0f, 1.0f, static_cast<float>(pr.stepCount) / totalSteps);
                    hitVel = pr.baseVelocity * (0.18f + 0.82f * (t * t * 0.45f + t * 0.55f));
                }
                else if (grp.performMode == PerfSwell)
                {
                    // Smooth arch: soft -> peak -> soft (continuous sine swell while held)
                    const float cycleSteps = juce::jmap(depth, 0.05f, 1.0f, 8.0f, 28.0f);
                    const float phase = std::fmod(static_cast<float>(pr.stepCount), cycleSteps) / cycleSteps;
                    const float arch = std::sin(phase * juce::MathConstants<float>::pi);
                    hitVel = pr.baseVelocity * (0.18f + 0.82f * arch);
                }
                else if (grp.performMode == PerfRoll)
                {
                    // Natural alternating ensemble roll with subtle accent & humanization
                    const float accent = ((pr.stepCount % 4) == 0) ? 1.0f : (0.76f + 0.16f * depth);
                    const float jitter = (dspRng.nextFloat() * 2.0f - 1.0f) * 0.08f;
                    hitVel = pr.baseVelocity * juce::jlimit(0.25f, 1.0f, accent + jitter);
                }
                else if (grp.performMode == PerfRepeat)
                {
                    // Steady rhythmic ostinato repeat with light downbeat emphasis
                    const float accent = ((pr.stepCount % 4) == 0) ? 1.0f : juce::jmap(depth, 0.05f, 1.0f, 0.96f, 0.78f);
                    hitVel = pr.baseVelocity * accent;
                }

                triggerDrumGroupVoices(g, pr.rightHandNext, hitVel, -1);

                // Pulse key animation on each hit
                if (pr.heldNote >= 0 && pr.heldNote < 128)
                    keyPressPulse[static_cast<size_t>(pr.heldNote)].store(0.85f);

                pr.rightHandNext = !pr.rightHandNext;
                ++pr.stepCount;

                // Tiny organic roll jitter so single-hits feel human
                const float jitterRatio = (grp.performMode == PerfRoll) ? (1.0f + (dspRng.nextFloat() * 2.0f - 1.0f) * 0.05f) : 1.0f;
                pr.samplesUntilNextHit = std::max(128, static_cast<int>(static_cast<float>(interval) * jitterRatio));
            }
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

    // Fetch Host BPM cleanly (JUCE 8 API)
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 400.0)
                    lastHostBpm = *bpm;
        }
    }

    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;

    bool anyPerformRunning = false;

    {
        const juce::ScopedTryLock sl(stateLock);
        if (sl.isLocked())
        {
            int start1, size1, start2, size2;
            triggerFifo.prepareToRead(kTriggerFifoSize, start1, size1, start2, size2);
            auto runEvent = [&](const UITriggerEvent& ev) {
                if (ev.type == 0)
                    handleMidiNoteOnInternal(ev.a, ev.velocity);
                else if (ev.type == 3)
                    handleMidiNoteOffInternal(ev.a);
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
                    handleMidiNoteOffInternal(msg.getNoteNumber());
                else if (msg.isAllNotesOff() || msg.isAllSoundOff())
                {
                    for (auto& pr : perfRuntime) { pr.holding = false; pr.flamPending = false; }
                }
            }

            // Step active Per-Group PERFORM timers (Zero work when none are held/pending)
            for (const auto& pr : perfRuntime)
                if (pr.holding || pr.flamPending) { anyPerformRunning = true; break; }

            if (anyPerformRunning)
                stepPerformRuntimes(numSamples);
        }
    }

    // ACTIVE-ONLY VOICE COMPACTION
    int activeIdx[kMaxVoices];
    int numActive = 0;
    for (int i = 0; i < kMaxVoices; ++i)
        if (voices[static_cast<size_t>(i)].active && voices[static_cast<size_t>(i)].sample != nullptr)
            activeIdx[numActive++] = i;

    // SMART AUTO-SLEEP -> TRUE 0.0% IDLE CPU
    if (numActive > 0 || anyPerformRunning)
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

    const bool doDrive    = driveOn.load();
    const float driveAmt  = doDrive ? apvts.getRawParameterValue("drive")->load() : 0.0f;
    const bool doWidth    = widthOn.load();
    const float widthAmt  = doWidth ? apvts.getRawParameterValue("width")->load() : 1.0f;
    const bool doMonoBass = monoBassOn.load();
    const bool doRev      = reverbOn.load();
    const float revMixAmt = doRev ? apvts.getRawParameterValue("revMix")->load() : 0.0f;
    const bool runMasterRev = (revMixAmt > 0.001f);

    const float revPreMs  = apvts.getRawParameterValue("revPreDelay")->load();
    const float revSize   = apvts.getRawParameterValue("revSize")->load();
    const float revFilter = apvts.getRawParameterValue("revFilter")->load();

    updateMasterEqFilters();

    const bool doEq    = masterEQ.enabled;
    const bool doEqHP  = doEq && (masterEQ.hpCutoffHz > 25.0f);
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

        // Virtual Mic Buses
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

        // Master 6-Band Parametric Equalizer
        if (doEqHP)  { eqHP1.processStereo(mixL, mixR); if (masterEQ.hpPole == 2) eqHP2.processStereo(mixL, mixR); }
        if (doEqLow) eqLow.processStereo(mixL, mixR);
        if (doEqLM)  eqLowMid.processStereo(mixL, mixR);
        if (doEqHM)  eqHighMid.processStereo(mixL, mixR);
        if (doEqHi)  eqHigh.processStereo(mixL, mixR);
        if (doEqLP)  { eqLP1.processStereo(mixL, mixR); if (masterEQ.lpPole == 2) eqLP2.processStereo(mixL, mixR); }

        // Analog Drive
        if (driveAmt > 0.005f)
        {
            const float drv = 1.0f + driveAmt * 3.5f;
            const float inv = 1.0f / fastSoftClip(drv);
            mixL = fastSoftClip(mixL * drv) * inv;
            mixR = fastSoftClip(mixR * drv) * inv;
        }

        // Stereo Width
        if (doWidth && std::abs(widthAmt - 1.0f) > 0.005f)
        {
            const float mid  = 0.5f * (mixL + mixR);
            const float side = 0.5f * (mixL - mixR) * widthAmt;
            mixL = mid + side;
            mixR = mid - side;
        }

        // 20-Space Master Reverb
        if (runMasterRev)
        {
            float rvL = 0.0f, rvR = 0.0f;
            masterReverb.processStereo(mixL, mixR, effRevSize, effRevDamp, effRevPreMs, revSpec.stereoSpread, rvL, rvR);
            masterRevHP.processStereo(rvL, rvR);
            mixL = mixL * (1.0f - revMixAmt * 0.35f) + rvL * revMixAmt * revSpec.wetGain;
            mixR = mixR * (1.0f - revMixAmt * 0.35f) + rvR * revMixAmt * revSpec.wetGain;
        }

        // MONO BASS (150 Hz Side-Channel 4th-Order HPF — keeps sub-150Hz punch dead-center!)
        if (doMonoBass)
        {
            const float mid = 0.5f * (mixL + mixR);
            float side = 0.5f * (mixL - mixR);
            side = monoBassSideHP1.processMono(side);
            side = monoBassSideHP2.processMono(side);
            mixL = mid + side;
            mixR = mid - side;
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
// Bootstrap Preferences (Default Theme, UI Scale, Last .enx Bank Path)
// =========================================================================

juce::File EnsembleXAudioProcessor::getBootstrapPrefsFile() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("NoiseMu6ixStudio");
    dir.createDirectory();
    return dir.getChildFile("EnsembleX_prefs_v104.xml");
}

void EnsembleXAudioProcessor::loadBootstrapPreferences()
{
    auto pf = getBootstrapPrefsFile();
    if (pf.existsAsFile())
    {
        if (auto xml = juce::XmlDocument::parse(pf))
        {
            juce::File enx(xml->getStringAttribute("lastEnxFile"));
            if (enx.existsAsFile()) currentEnxFile = enx;
            defaultThemeIndex.store(juce::jlimit(0, 9, xml->getIntAttribute("defaultTheme", 0)));
            uiScaleMode.store(juce::jlimit(0, 2, xml->getIntAttribute("defaultScale", 1)));
        }
    }
}

void EnsembleXAudioProcessor::saveBootstrapPreferences()
{
    juce::XmlElement xml("EnsembleXPrefs");
    xml.setAttribute("lastEnxFile", currentEnxFile.getFullPathName());
    xml.setAttribute("defaultTheme", defaultThemeIndex.load());
    xml.setAttribute("defaultScale", uiScaleMode.load());
    xml.writeTo(getBootstrapPrefsFile());
}

void EnsembleXAudioProcessor::saveDefaultThemePreference(int themeIdx)
{
    defaultThemeIndex.store(juce::jlimit(0, 9, themeIdx));
    saveBootstrapPreferences();
}

void EnsembleXAudioProcessor::saveScalePreference(int scaleMode)
{
    uiScaleMode.store(juce::jlimit(0, 2, scaleMode));
    saveBootstrapPreferences();
}

void EnsembleXAudioProcessor::openCurrentBankFolderInExplorer() const
{
    juce::File dir = currentEnxFile.existsAsFile()
                         ? currentEnxFile.getParentDirectory()
                         : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("ENSEMBLE_X_BANKS");
    dir.createDirectory();
    dir.revealToUser();
}

// =========================================================================
// Single-File .enx Monolith Soundbank Engine (Audio + Packs + Presets!)
// =========================================================================

bool EnsembleXAudioProcessor::saveMonolithEnx(const juce::File& targetFile, juce::String& outError)
{
    outError.clear();
    if (targetFile == juce::File())
    {
        outError = "Invalid target file.";
        return false;
    }

    targetFile.getParentDirectory().createDirectory();

    // 1. Snapshot metadata quickly under stateLock (zero disk I/O while locked!)
    std::vector<UserPack> packsSnap;
    std::vector<EmbeddedPreset> presetsSnap;
    std::unordered_map<juce::String, SampleBlobInfo> regSnap;
    juce::File prevEnxFile;
    std::unordered_set<juce::String> usedUids;

    {
        const juce::ScopedLock sl(stateLock);
        packsSnap = userPacks;
        presetsSnap = embeddedPresets;
        regSnap = sampleRegistry;
        prevEnxFile = currentEnxFile;

        // Gather all UIDs referenced by any Pack category, any active Group slot, or any embedded Preset
        for (const auto& pk : packsSnap)
            for (const auto& cat : pk.categories)
                for (const auto& uid : cat.sampleUids)
                    usedUids.insert(uid);

        for (const auto& g : groups)
            for (const auto& s : g.slots)
                if (s.sampleId.isNotEmpty()) usedUids.insert(s.sampleId);

        for (const auto& pr : presetsSnap)
        {
            if (auto pXml = juce::XmlDocument::parse(pr.xmlData))
            {
                if (auto* grps = pXml->getChildByName("Groups"))
                    for (auto* gXml : grps->getChildWithTagNameIterator("Group"))
                        for (auto* sXml : gXml->getChildWithTagNameIterator("Slot"))
                        {
                            const auto sid = sXml->getStringAttribute("id");
                            if (sid.isNotEmpty()) usedUids.insert(sid);
                        }
            }
        }
    }

    // 2. Write safely to a temporary file first (never corrupts existing .enx!)
    juce::File tmpFile = targetFile.getSiblingFile(targetFile.getFileName() + ".saving_tmp");
    if (tmpFile.existsAsFile()) tmpFile.deleteFile();

    std::unique_ptr<juce::FileOutputStream> outStream(tmpFile.createOutputStream());
    if (outStream == nullptr || !outStream->openedOk())
    {
        outError = "Cannot create output .enx file.";
        return false;
    }

    std::unique_ptr<juce::FileInputStream> prevInStream;
    if (prevEnxFile.existsAsFile())
        prevInStream = std::make_unique<juce::FileInputStream>(prevEnxFile);

    // Reserve 24-byte header
    outStream->writeInt(static_cast<int>(kEnxMagic));
    outStream->writeInt(static_cast<int>(kEnxVersion));
    outStream->writeInt64(0); // manifestOffset placeholder
    outStream->writeInt64(0); // manifestSize placeholder

    // 3. Write raw audio blobs sequentially and record new offsets
    std::unordered_map<juce::String, SampleBlobInfo> newRegistry;
    juce::MemoryBlock copyBuf;

    for (const auto& uid : usedUids)
    {
        auto it = regSnap.find(uid);
        if (it == regSnap.end()) continue;

        SampleBlobInfo info = it->second;
        copyBuf.reset();

        bool gotBytes = false;
        // Prefer reading from existing embedded .enx blob (works even if original disk WAV was deleted!)
        if (info.isEmbeddedInEnx() && prevInStream != nullptr && prevInStream->openedOk())
        {
            if (prevInStream->setPosition(info.enxByteOffset))
            {
                copyBuf.setSize(static_cast<size_t>(info.enxByteSize), false);
                const int readBytes = prevInStream->read(copyBuf.getData(), static_cast<int>(info.enxByteSize));
                if (readBytes == static_cast<int>(info.enxByteSize))
                    gotBytes = true;
            }
        }
        // Fallback: read from original disk file (for newly added WAVs)
        if (!gotBytes && info.diskFile.existsAsFile())
        {
            if (info.diskFile.loadFileAsData(copyBuf) && copyBuf.getSize() > 0)
                gotBytes = true;
        }

        if (!gotBytes || copyBuf.getSize() == 0)
            continue;

        const int64_t newOffset = outStream->getPosition();
        const int64_t newSize   = static_cast<int64_t>(copyBuf.getSize());
        outStream->write(copyBuf.getData(), copyBuf.getSize());

        info.enxByteOffset = newOffset;
        info.enxByteSize   = newSize;
        newRegistry[uid]   = info;
    }

    prevInStream.reset(); // Release handle before replacing targetFile!

    // 4. Build Manifest XML (Sample Table + Dynamic Packs/Categories + Embedded Presets)
    juce::XmlElement manifest("EnsembleXMonolith");
    manifest.setAttribute("version", "1.0.4");

    auto* regXml = manifest.createNewChildElement("Samples");
    for (const auto& kv : newRegistry)
    {
        auto* sXml = regXml->createNewChildElement("Blob");
        sXml->setAttribute("uid", kv.second.uid);
        sXml->setAttribute("name", kv.second.displayName);
        sXml->setAttribute("ext", kv.second.fileExt);
        sXml->setAttribute("off", juce::String(kv.second.enxByteOffset));
        sXml->setAttribute("sz",  juce::String(kv.second.enxByteSize));
    }

    auto* packsXml = manifest.createNewChildElement("Packs");
    for (const auto& pk : packsSnap)
    {
        auto* pXml = packsXml->createNewChildElement("Pack");
        pXml->setAttribute("name", pk.name);
        for (const auto& cat : pk.categories)
        {
            auto* cXml = pXml->createNewChildElement("Category");
            cXml->setAttribute("name", cat.name);
            cXml->setAttribute("sec", cat.keySection);
            for (const auto& uid : cat.sampleUids)
            {
                if (newRegistry.find(uid) != newRegistry.end())
                {
                    auto* refXml = cXml->createNewChildElement("Ref");
                    refXml->setAttribute("uid", uid);
                }
            }
        }
    }

    auto* presetsXml = manifest.createNewChildElement("Presets");
    for (const auto& pr : presetsSnap)
    {
        auto* prXml = presetsXml->createNewChildElement("Preset");
        prXml->setAttribute("name", pr.name);
        prXml->setAttribute("pack", pr.packName);
        prXml->addTextElement(pr.xmlData);
    }

    const juce::String manifestStr = manifest.toString(juce::XmlElement::TextFormat().singleLine());
    const int64_t manifestOff = outStream->getPosition();
    const auto utf8 = manifestStr.toRawUTF8();
    const int64_t manifestSize = static_cast<int64_t>(std::strlen(utf8));
    outStream->write(utf8, static_cast<size_t>(manifestSize));

    // Patch 24-byte header with exact manifest offset & size
    outStream->setPosition(8);
    outStream->writeInt64(manifestOff);
    outStream->writeInt64(manifestSize);
    outStream->flush();
    outStream.reset();

    if (!tmpFile.moveFileTo(targetFile))
    {
        tmpFile.deleteFile();
        outError = "Could not overwrite target .enx file.";
        return false;
    }

    // 5. Commit updated offsets under stateLock
    {
        const juce::ScopedLock sl(stateLock);
        currentEnxFile = targetFile;
        sampleRegistry = std::move(newRegistry);
        bankHasUnsavedChanges.store(false);
        lastSavedEnxBytes.store(targetFile.getSize());
    }

    rebuildCatalogFromPacks();
    saveBootstrapPreferences();
    return true;
}

bool EnsembleXAudioProcessor::loadMonolithEnx(const juce::File& sourceFile, juce::String& outError)
{
    outError.clear();
    if (!sourceFile.existsAsFile())
    {
        outError = "File does not exist.";
        return false;
    }

    juce::FileInputStream inStream(sourceFile);
    if (!inStream.openedOk() || inStream.getTotalLength() < kEnxHeaderBytes)
    {
        // Try legacy XML single-preset .enx fallback
        if (auto legacyXml = juce::XmlDocument::parse(sourceFile))
        {
            applyStateXml(*legacyXml, false);
            return true;
        }
        outError = "Cannot open .enx file.";
        return false;
    }

    const uint32_t magic = static_cast<uint32_t>(inStream.readInt());
    if (magic != kEnxMagic)
    {
        // Legacy XML preset file fallback (from v1.0.3)
        if (auto legacyXml = juce::XmlDocument::parse(sourceFile))
        {
            applyStateXml(*legacyXml, false);
            return true;
        }
        outError = "Invalid .enx soundbank header.";
        return false;
    }

    const uint32_t ver = static_cast<uint32_t>(inStream.readInt());
    (void)ver;
    const int64_t manifestOff  = inStream.readInt64();
    const int64_t manifestSize = inStream.readInt64();

    if (manifestOff < kEnxHeaderBytes || manifestSize <= 0 || manifestOff + manifestSize > inStream.getTotalLength())
    {
        outError = "Corrupted .enx manifest bounds.";
        return false;
    }

    inStream.setPosition(manifestOff);
    juce::MemoryBlock manifestBuf(static_cast<size_t>(manifestSize) + 1, true);
    if (inStream.read(manifestBuf.getData(), static_cast<int>(manifestSize)) != static_cast<int>(manifestSize))
    {
        outError = "Failed to read .enx manifest.";
        return false;
    }

    auto manifestXml = juce::XmlDocument::parse(juce::String::fromUTF8(static_cast<const char*>(manifestBuf.getData()), static_cast<int>(manifestSize)));
    if (manifestXml == nullptr || !manifestXml->hasTagName("EnsembleXMonolith"))
    {
        outError = "Malformed .enx manifest XML.";
        return false;
    }

    std::unordered_map<juce::String, SampleBlobInfo> loadedReg;
    std::vector<UserPack> loadedPacks;
    std::vector<EmbeddedPreset> loadedPresets;

    if (auto* sRoot = manifestXml->getChildByName("Samples"))
    {
        for (auto* bXml : sRoot->getChildWithTagNameIterator("Blob"))
        {
            SampleBlobInfo info;
            info.uid           = bXml->getStringAttribute("uid");
            info.displayName   = bXml->getStringAttribute("name");
            info.fileExt       = bXml->getStringAttribute("ext", ".wav");
            info.enxByteOffset = bXml->getStringAttribute("off").getLargeIntValue();
            info.enxByteSize   = bXml->getStringAttribute("sz").getLargeIntValue();
            if (info.uid.isNotEmpty() && info.enxByteOffset >= kEnxHeaderBytes && info.enxByteSize > 0)
                loadedReg[info.uid] = info;
        }
    }

    if (auto* pRoot = manifestXml->getChildByName("Packs"))
    {
        for (auto* pXml : pRoot->getChildWithTagNameIterator("Pack"))
        {
            UserPack pk;
            pk.name = pXml->getStringAttribute("name");
            for (auto* cXml : pXml->getChildWithTagNameIterator("Category"))
            {
                CustomCategory cat;
                cat.name = cXml->getStringAttribute("name");
                cat.keySection = juce::jlimit(0, 2, cXml->getIntAttribute("sec", 0));
                for (auto* rXml : cXml->getChildWithTagNameIterator("Ref"))
                {
                    const auto uid = rXml->getStringAttribute("uid");
                    if (loadedReg.find(uid) != loadedReg.end())
                        cat.sampleUids.push_back(uid);
                }
                if (cat.name.isNotEmpty())
                    pk.categories.push_back(cat);
            }
            if (pk.name.isNotEmpty())
                loadedPacks.push_back(pk);
        }
    }

    if (auto* prRoot = manifestXml->getChildByName("Presets"))
    {
        for (auto* prXml : prRoot->getChildWithTagNameIterator("Preset"))
        {
            EmbeddedPreset ep;
            ep.name     = prXml->getStringAttribute("name");
            ep.packName = prXml->getStringAttribute("pack", "ALL");
            ep.xmlData  = prXml->getAllSubText();
            if (ep.name.isNotEmpty() && ep.xmlData.isNotEmpty())
                loadedPresets.push_back(ep);
        }
    }

    {
        const juce::ScopedLock sl(stateLock);
        currentEnxFile = sourceFile;
        sampleRegistry = std::move(loadedReg);
        userPacks = std::move(loadedPacks);
        embeddedPresets = std::move(loadedPresets);
        activePackName = "ALL";
        currentPresetName = "DEFAULT";
        audioCache.clear(); // Direct Streaming: 0.0 MB RAM on bank open!
        loadedRamBytes.store(0);
        for (int g = 0; g < kTotalGroupBanks; ++g)
        {
            groups[static_cast<size_t>(g)] = DrumGroup{};
            if (g == kFXGroupIndex)
                groups[static_cast<size_t>(g)].createNumInstruments = 10;
        }
        bankHasUnsavedChanges.store(false);
        lastSavedEnxBytes.store(sourceFile.getSize());
    }

    rebuildCatalogFromPacks();
    saveBootstrapPreferences();
    return true;
}

// =========================================================================
// Direct Byte Streaming Sample Loader (Low-RAM, works after WAV deletion!)
// =========================================================================

std::shared_ptr<const SampleBufferData> EnsembleXAudioProcessor::loadSampleAudio(const juce::String& uid)
{
    if (uid.isEmpty()) return nullptr;

    SampleBlobInfo info;
    juce::File enxFileSnap;
    {
        const juce::ScopedLock sl(stateLock);
        auto cacheIt = audioCache.find(uid);
        if (cacheIt != audioCache.end())
            return cacheIt->second;

        auto regIt = sampleRegistry.find(uid);
        if (regIt == sampleRegistry.end())
            return nullptr;
        info = regIt->second;
        enxFileSnap = currentEnxFile;
    }

    // Perform Disk / .enx Decoding OUTSIDE stateLock (Zero audio glitch!)
    std::unique_ptr<juce::AudioFormatReader> reader;
    if (info.isEmbeddedInEnx() && enxFileSnap.existsAsFile())
    {
        juce::FileInputStream inStream(enxFileSnap);
        if (inStream.openedOk() && inStream.setPosition(info.enxByteOffset))
        {
            juce::MemoryBlock raw(static_cast<size_t>(info.enxByteSize), false);
            if (inStream.read(raw.getData(), static_cast<int>(info.enxByteSize)) == static_cast<int>(info.enxByteSize))
            {
                auto memStream = std::make_unique<juce::MemoryInputStream>(raw.getData(), raw.getSize(), true);
                reader.reset(formatManager.createReaderFor(std::move(memStream)));
            }
        }
    }

    if (reader == nullptr && info.diskFile.existsAsFile())
        reader.reset(formatManager.createReaderFor(info.diskFile));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return nullptr;

    const int maxSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 12.0)));
    auto loaded = std::make_shared<SampleBufferData>();
    loaded->uid = uid;
    loaded->sampleRate = reader->sampleRate;
    const int numCh = std::min(2, static_cast<int>(reader->numChannels));
    loaded->buffer.setSize(numCh, maxSamples);
    reader->read(&loaded->buffer, 0, maxSamples, 0, true, numCh > 1);

    {
        const juce::ScopedLock sl(stateLock);
        audioCache[uid] = loaded;
        purgeUnusedSamplesFromRamLocked();
    }
    return loaded;
}

void EnsembleXAudioProcessor::purgeUnusedSamplesFromRamLocked()
{
    std::unordered_set<juce::String> inUse;
    for (const auto& g : groups)
    {
        if (g.unloadedFromRam) continue;
        for (const auto& s : g.slots)
            if (s.sampleId.isNotEmpty() && s.cachedAudio != nullptr)
                inUse.insert(s.sampleId);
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

// =========================================================================
// Dynamic Pack & Unlimited Custom Category Management
// =========================================================================

juce::String EnsembleXAudioProcessor::registerDiskFileLocked(const juce::File& file)
{
    // Reuse existing UID if identical disk path was already registered
    for (const auto& kv : sampleRegistry)
        if (kv.second.diskFile == file)
            return kv.first;

    juce::String uid = "S_" + juce::String(juce::Time::currentTimeMillis()) + "_" + juce::String(++uidSequence)
                       + "_" + juce::File::createLegalFileName(file.getFileName());
    SampleBlobInfo info;
    info.uid = uid;
    info.displayName = file.getFileNameWithoutExtension();
    info.fileExt = file.getFileExtension().toLowerCase();
    info.diskFile = file;
    sampleRegistry[uid] = info;
    return uid;
}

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
    userPacks.push_back(pk);
    bankHasUnsavedChanges.store(true);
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
    bankHasUnsavedChanges.store(true);
    rebuildCatalogFromPacks();
}

int EnsembleXAudioProcessor::addCategoryToPack(int packIndex, int keySection, const juce::String& catName)
{
    const juce::ScopedLock sl(stateLock);
    if (userPacks.empty())
        packIndex = createNewUserPack("MY PACK");
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size()))
        packIndex = 0;

    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    juce::String clean = catName.trim().toUpperCase();
    if (clean.isEmpty())
    {
        const char* pfx = (keySection == kSecDrums) ? "DRUM " : (keySection == kSecPerc ? "PERC " : "FX ");
        clean = juce::String(pfx) + juce::String(pk.categories.size() + 1);
    }

    for (size_t i = 0; i < pk.categories.size(); ++i)
        if (pk.categories[i].keySection == keySection && pk.categories[i].name.equalsIgnoreCase(clean))
            return static_cast<int>(i);

    CustomCategory c;
    c.name = clean;
    c.keySection = juce::jlimit(0, 2, keySection);
    pk.categories.push_back(c);
    bankHasUnsavedChanges.store(true);
    return static_cast<int>(pk.categories.size()) - 1;
}

bool EnsembleXAudioProcessor::renameCategoryInPack(int packIndex, int catIndexInPack, const juce::String& newName)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return false;
    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    if (catIndexInPack < 0 || catIndexInPack >= static_cast<int>(pk.categories.size())) return false;

    juce::String clean = newName.trim().toUpperCase();
    if (clean.isEmpty()) return false;
    pk.categories[static_cast<size_t>(catIndexInPack)].name = clean;
    bankHasUnsavedChanges.store(true);
    rebuildCatalogFromPacks();
    return true;
}

void EnsembleXAudioProcessor::deleteCategoryFromPack(int packIndex, int catIndexInPack)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    if (catIndexInPack < 0 || catIndexInPack >= static_cast<int>(pk.categories.size())) return;
    pk.categories.erase(pk.categories.begin() + catIndexInPack);
    bankHasUnsavedChanges.store(true);
    rebuildCatalogFromPacks();
}

int EnsembleXAudioProcessor::addFilesToPackCategory(int packIndex, int catIndexInPack, const juce::StringArray& paths)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return 0;
    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    if (catIndexInPack < 0 || catIndexInPack >= static_cast<int>(pk.categories.size())) return 0;

    auto& list = pk.categories[static_cast<size_t>(catIndexInPack)].sampleUids;
    int added = 0;

    auto addWav = [&](const juce::File& f) {
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext != ".wav" && ext != ".aif" && ext != ".aiff" && ext != ".flac" && ext != ".ogg" && ext != ".mp3")
            return;
        const juce::String uid = registerDiskFileLocked(f);
        for (const auto& ex : list)
            if (ex == uid) return;
        list.push_back(uid);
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
        bankHasUnsavedChanges.store(true);
        rebuildCatalogFromPacks();
    }
    return added;
}

void EnsembleXAudioProcessor::removeSampleFromPackCategory(int packIndex, int catIndexInPack, int sampleRowIdx)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    if (catIndexInPack < 0 || catIndexInPack >= static_cast<int>(pk.categories.size())) return;
    auto& list = pk.categories[static_cast<size_t>(catIndexInPack)].sampleUids;
    if (sampleRowIdx < 0 || sampleRowIdx >= static_cast<int>(list.size())) return;
    list.erase(list.begin() + sampleRowIdx);
    bankHasUnsavedChanges.store(true);
    rebuildCatalogFromPacks();
}

void EnsembleXAudioProcessor::clearPackCategory(int packIndex, int catIndexInPack)
{
    const juce::ScopedLock sl(stateLock);
    if (packIndex < 0 || packIndex >= static_cast<int>(userPacks.size())) return;
    auto& pk = userPacks[static_cast<size_t>(packIndex)];
    if (catIndexInPack < 0 || catIndexInPack >= static_cast<int>(pk.categories.size())) return;
    pk.categories[static_cast<size_t>(catIndexInPack)].sampleUids.clear();
    bankHasUnsavedChanges.store(true);
    rebuildCatalogFromPacks();
}

void EnsembleXAudioProcessor::rebuildCatalogFromPacks()
{
    const juce::ScopedLock sl(stateLock);
    libraryCatalog.clear();
    for (const auto& pk : userPacks)
    {
        for (const auto& cat : pk.categories)
        {
            for (const auto& uid : cat.sampleUids)
            {
                auto it = sampleRegistry.find(uid);
                if (it == sampleRegistry.end()) continue;
                const auto& info = it->second;
                if (!info.isEmbeddedInEnx() && !info.diskFile.existsAsFile())
                    continue;

                SampleEntry e;
                e.uid          = info.uid;
                e.displayName  = info.displayName;
                e.packName     = pk.name;
                e.keySection   = cat.keySection;
                e.categoryName = cat.name;
                e.isEmbedded   = info.isEmbeddedInEnx();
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
// Dynamic Non-Repeating USE: Choices (Matches Unlimited Custom Categories!)
// =========================================================================

std::vector<UseFilterChoice> EnsembleXAudioProcessor::getDynamicUseChoices(int groupIdx) const
{
    std::vector<UseFilterChoice> choices;
    int targetSec = kSecDrums;
    if (groupIdx == kFXGroupIndex)
        targetSec = kSecFX;
    else if (groupIdx >= 0 && groupIdx < kNumDrumGroups && getGroupKeyPairs()[static_cast<size_t>(groupIdx)].isBlackPair)
        targetSec = kSecPerc;

    // Collect distinct category names that have samples in this section & active pack
    juce::StringArray catNames;
    for (const auto& e : libraryCatalog)
    {
        if (!activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
            continue;
        if (e.keySection != targetSec) continue;
        if (!catNames.contains(e.categoryName, true))
            catNames.add(e.categoryName);
    }

    // Fallback: include defined category names even if empty so menu still reflects user's names
    if (catNames.isEmpty())
    {
        for (const auto& pk : userPacks)
        {
            if (!activePackName.equalsIgnoreCase("ALL") && !pk.name.equalsIgnoreCase(activePackName))
                continue;
            for (const auto& cat : pk.categories)
                if (cat.keySection == targetSec && !catNames.contains(cat.name, true))
                    catNames.add(cat.name);
        }
    }

    // 1. Single categories
    for (const auto& nm : catNames)
    {
        UseFilterChoice uc;
        uc.label = nm;
        uc.matchCategories.add(nm);
        choices.push_back(uc);
    }

    // 2. Non-repeating pairs (A & B, A & C, B & C...)
    const int pairCap = std::min(catNames.size(), 8);
    for (int a = 0; a < pairCap; ++a)
    {
        for (int b = a + 1; b < pairCap; ++b)
        {
            UseFilterChoice uc;
            uc.label = catNames[a] + " & " + catNames[b];
            uc.matchCategories.add(catNames[a]);
            uc.matchCategories.add(catNames[b]);
            choices.push_back(uc);
        }
    }

    // 3. Any in this section
    UseFilterChoice anyChoice;
    anyChoice.label = (targetSec == kSecFX) ? "Any FX" : (targetSec == kSecPerc ? "Any Perc Type" : "Any Size");
    choices.push_back(anyChoice);

    return choices;
}

// =========================================================================
// Group RAM Load/Unload & NO-REPEAT DICE SHUFFLE
// =========================================================================

void EnsembleXAudioProcessor::toggleGroupRamLoaded(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;

    bool nowUnloaded = false;
    std::vector<std::pair<int, juce::String>> toReload;
    {
        const juce::ScopedLock sl(stateLock);
        auto& grp = groups[static_cast<size_t>(groupIdx)];
        grp.unloadedFromRam = !grp.unloadedFromRam;
        nowUnloaded = grp.unloadedFromRam;

        if (nowUnloaded)
        {
            for (auto& s : grp.slots) s.cachedAudio.reset();
            purgeUnusedSamplesFromRamLocked();
        }
        else
        {
            for (int s = 0; s < kNumSlotsPerGroup; ++s)
                if (grp.slots[static_cast<size_t>(s)].sampleId.isNotEmpty())
                    toReload.emplace_back(s, grp.slots[static_cast<size_t>(s)].sampleId);
        }
    }

    if (!nowUnloaded)
    {
        for (const auto& item : toReload)
        {
            auto audio = loadSampleAudio(item.second);
            const juce::ScopedLock sl(stateLock);
            groups[static_cast<size_t>(groupIdx)].slots[static_cast<size_t>(item.first)].cachedAudio = audio;
        }
        const juce::ScopedLock sl(stateLock);
        purgeUnusedSamplesFromRamLocked();
    }
}

void EnsembleXAudioProcessor::applyPanningToGroupLocked(int groupIdx)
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
            case 0: slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.85f, 0.85f); break;
            case 1:
            {
                const bool left = (i % 2 == 0);
                const float mag = 0.38f + uiRng.nextFloat() * 0.55f;
                slot.pan = left ? -mag : mag;
                break;
            }
            case 2: slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.28f, 0.28f); break;
            case 3: slot.pan = 0.0f; break;
            case 4: slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.90f, -0.15f); break;
            case 5: slot.pan = juce::jmap(frac, 0.0f, 1.0f, -0.55f, -0.25f); break;
            case 6: slot.pan = juce::jmap(frac, 0.0f, 1.0f,  0.15f,  0.90f); break;
            default: slot.pan = juce::jmap(frac, 0.0f, 1.0f, 0.25f,  0.55f); break;
        }
    }
}

void EnsembleXAudioProcessor::applyPitchRandToGroupLocked(int groupIdx)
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

    // 1. Collect deduplicated eligible sample pool under stateLock
    std::vector<SampleEntry> pool;
    std::unordered_set<juce::String> lockedUids;
    int numInst = 4;

    {
        const juce::ScopedLock sl(stateLock);
        if (libraryCatalog.empty()) return;

        auto& grp = groups[static_cast<size_t>(groupIdx)];
        numInst = juce::jlimit(1, kNumSlotsPerGroup, grp.createNumInstruments);
        for (const auto& s : grp.slots)
            if (s.locked && s.sampleId.isNotEmpty())
                lockedUids.insert(s.sampleId);

        const auto useChoices = getDynamicUseChoices(groupIdx);
        const int useIdx = juce::jlimit(0, std::max(0, static_cast<int>(useChoices.size()) - 1), grp.createUseIndex);
        const auto matchCats = useChoices.empty() ? juce::StringArray{} : useChoices[static_cast<size_t>(useIdx)].matchCategories;

        int targetSec = kSecDrums;
        if (groupIdx == kFXGroupIndex) targetSec = kSecFX;
        else if (getGroupKeyPairs()[static_cast<size_t>(groupIdx)].isBlackPair) targetSec = kSecPerc;

        auto collectPool = [&](bool strictPack, bool strictSec, bool strictCat) -> std::vector<SampleEntry> {
            std::vector<SampleEntry> out;
            std::unordered_set<juce::String> seen;
            for (const auto& e : libraryCatalog)
            {
                if (strictPack && !activePackName.equalsIgnoreCase("ALL") && !e.packName.equalsIgnoreCase(activePackName))
                    continue;
                if (strictSec && e.keySection != targetSec)
                    continue;
                if (strictCat && !matchCats.isEmpty() && !matchCats.contains(e.categoryName, true))
                    continue;
                if (seen.insert(e.uid).second)
                    out.push_back(e);
            }
            return out;
        };

        pool = collectPool(true, true, true);
        if (pool.empty()) pool = collectPool(true, true, false);
        if (pool.empty()) pool = collectPool(true, false, false);
        if (pool.empty()) pool = collectPool(false, true, true);
        if (pool.empty()) pool = collectPool(false, false, false);
    }

    if (pool.empty()) return;

    // 2. NO-REPEAT FISHER-YATES SHUFFLE!
    // Exclude already-locked sample UIDs first (unless that empties the pool)
    std::vector<SampleEntry> uniqueDeck;
    for (const auto& e : pool)
        if (lockedUids.find(e.uid) == lockedUids.end())
            uniqueDeck.push_back(e);
    if (uniqueDeck.empty())
        uniqueDeck = pool;

    auto shuffleDeck = [&](std::vector<SampleEntry>& deck) {
        for (int i = static_cast<int>(deck.size()) - 1; i > 0; --i)
        {
            const int j = uiRng.nextInt(i + 1);
            std::swap(deck[static_cast<size_t>(i)], deck[static_cast<size_t>(j)]);
        }
    };

    shuffleDeck(uniqueDeck);

    // Pick sequentially from shuffled deck: ZERO duplicates while deck has unique items!
    // Only reshuffles and wraps when numInst > uniqueDeck.size() (e.g. 6 slots with 5 snares).
    std::array<std::pair<bool, SampleEntry>, kNumSlotsPerGroup> picks;
    size_t deckCursor = 0;
    juce::String lastPickedUid;

    {
        const juce::ScopedLock sl(stateLock);
        const auto& grp = groups[static_cast<size_t>(groupIdx)];
        for (int s = 0; s < kNumSlotsPerGroup; ++s)
        {
            if (grp.slots[static_cast<size_t>(s)].locked || s >= numInst)
            {
                picks[static_cast<size_t>(s)].first = false;
                continue;
            }
            if (deckCursor >= uniqueDeck.size())
            {
                // All unique samples exhausted -> reshuffle full pool for remaining extra slots
                uniqueDeck = pool;
                shuffleDeck(uniqueDeck);
                if (uniqueDeck.size() > 1 && uniqueDeck[0].uid == lastPickedUid)
                    std::swap(uniqueDeck[0], uniqueDeck[1]);
                deckCursor = 0;
            }
            picks[static_cast<size_t>(s)] = { true, uniqueDeck[deckCursor++] };
            lastPickedUid = picks[static_cast<size_t>(s)].second.uid;
        }
    }

    // 3. Pre-load chosen audio buffers OUTSIDE stateLock
    std::array<std::shared_ptr<const SampleBufferData>, kNumSlotsPerGroup> loadedBufs;
    for (int s = 0; s < kNumSlotsPerGroup; ++s)
        if (picks[static_cast<size_t>(s)].first)
            loadedBufs[static_cast<size_t>(s)] = loadSampleAudio(picks[static_cast<size_t>(s)].second.uid);

    // 4. Commit atomically under stateLock
    {
        const juce::ScopedLock sl(stateLock);
        auto& grp = groups[static_cast<size_t>(groupIdx)];
        grp.unloadedFromRam = false;

        for (int s = 0; s < kNumSlotsPerGroup; ++s)
        {
            auto& slot = grp.slots[static_cast<size_t>(s)];
            if (slot.locked) continue;

            slot.mute = false;
            slot.solo = false;

            if (picks[static_cast<size_t>(s)].first && loadedBufs[static_cast<size_t>(s)] != nullptr)
            {
                const auto& pick = picks[static_cast<size_t>(s)].second;
                slot.sampleId    = pick.uid;
                slot.sampleName  = pick.displayName;
                slot.categoryTag = pick.categoryName;
                slot.cachedAudio = loadedBufs[static_cast<size_t>(s)];
                slot.volume      = 0.76f + uiRng.nextFloat() * 0.24f;
            }
            else if (s >= numInst)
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
            applyPanningToGroupLocked(groupIdx);
            applyPitchRandToGroupLocked(groupIdx);
        }
        purgeUnusedSamplesFromRamLocked();
    }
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
    applyPitchRandToGroupLocked(groupIdx);
}

void EnsembleXAudioProcessor::diceGroupPanOnly(int groupIdx)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks) return;
    const juce::ScopedLock sl(stateLock);
    groups[static_cast<size_t>(groupIdx)].createPanMode = uiRng.nextInt(getPanningModeNames().size());
    applyPanningToGroupLocked(groupIdx);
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

void EnsembleXAudioProcessor::assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleUid)
{
    if (groupIdx < 0 || groupIdx >= kTotalGroupBanks || slotIdx < 0 || slotIdx >= kNumSlotsPerGroup) return;

    auto audio = sampleUid.isNotEmpty() ? loadSampleAudio(sampleUid) : nullptr;

    const juce::ScopedLock sl(stateLock);
    auto& grp = groups[static_cast<size_t>(groupIdx)];
    grp.unloadedFromRam = false;

    juce::String dispName = "EMPTY";
    juce::String catTag = "-";
    if (sampleUid.isNotEmpty())
    {
        for (const auto& e : libraryCatalog)
            if (e.uid == sampleUid) { dispName = e.displayName; catTag = e.categoryName; break; }
    }

    auto& slot = grp.slots[static_cast<size_t>(slotIdx)];
    slot.sampleId    = (audio != nullptr ? sampleUid : juce::String());
    slot.sampleName  = (audio != nullptr ? dispName : juce::String("EMPTY"));
    slot.categoryTag = (audio != nullptr ? catTag : juce::String("-"));
    slot.cachedAudio = audio;
    purgeUnusedSamplesFromRamLocked();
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
    purgeUnusedSamplesFromRamLocked();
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
    for (auto& pr : perfRuntime) pr = GroupPerformRuntime{};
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
    purgeUnusedSamplesFromRamLocked();
}

// =========================================================================
// Embedded Preset Manager (Stored Right Inside the .enx Soundbank!)
// =========================================================================

std::vector<int> EnsembleXAudioProcessor::getPresetIndicesForActivePack() const
{
    std::vector<int> res;
    for (int i = 0; i < static_cast<int>(embeddedPresets.size()); ++i)
    {
        const auto& pr = embeddedPresets[static_cast<size_t>(i)];
        if (activePackName.equalsIgnoreCase("ALL") || pr.packName.equalsIgnoreCase(activePackName) || pr.packName.equalsIgnoreCase("ALL"))
            res.push_back(i);
    }
    return res;
}

bool EnsembleXAudioProcessor::saveEmbeddedPreset(const juce::String& presetName, const juce::String& targetPack)
{
    juce::String clean = presetName.trim().toUpperCase();
    if (clean.isEmpty() || clean == "DEFAULT") clean = "UNTITLED";
    juce::String pkName = targetPack.trim().isEmpty() ? "ALL" : targetPack.trim().toUpperCase();

    {
        const juce::ScopedLock sl(stateLock);
        currentPresetName = clean;
        std::unique_ptr<juce::XmlElement> xml(createStateXmlLocked());
        if (xml == nullptr) return false;
        const juce::String xmlStr = xml->toString(juce::XmlElement::TextFormat().singleLine());

        bool replaced = false;
        for (auto& ep : embeddedPresets)
        {
            if (ep.name.equalsIgnoreCase(clean) && ep.packName.equalsIgnoreCase(pkName))
            {
                ep.xmlData = xmlStr;
                replaced = true;
                break;
            }
        }
        if (!replaced)
            embeddedPresets.push_back({ clean, pkName, xmlStr });
        bankHasUnsavedChanges.store(true);
    }

    // Auto-update the loaded .enx monolith immediately if one is already saved on disk
    if (currentEnxFile.existsAsFile())
    {
        juce::String err;
        saveMonolithEnx(currentEnxFile, err);
    }
    return true;
}

bool EnsembleXAudioProcessor::deleteEmbeddedPreset(const juce::String& presetName, const juce::String& targetPack)
{
    juce::String clean = presetName.trim().toUpperCase();
    juce::String pkName = targetPack.trim().isEmpty() ? "ALL" : targetPack.trim().toUpperCase();
    bool removed = false;

    {
        const juce::ScopedLock sl(stateLock);
        for (auto it = embeddedPresets.begin(); it != embeddedPresets.end(); ++it)
        {
            if (it->name.equalsIgnoreCase(clean) && (pkName == "ALL" || it->packName.equalsIgnoreCase(pkName)))
            {
                embeddedPresets.erase(it);
                removed = true;
                bankHasUnsavedChanges.store(true);
                break;
            }
        }
    }

    if (removed && currentEnxFile.existsAsFile())
    {
        juce::String err;
        saveMonolithEnx(currentEnxFile, err);
    }
    return removed;
}

bool EnsembleXAudioProcessor::loadEmbeddedPresetByIndex(int presetIdx)
{
    juce::String xmlStr;
    {
        const juce::ScopedLock sl(stateLock);
        if (presetIdx < 0 || presetIdx >= static_cast<int>(embeddedPresets.size())) return false;
        xmlStr = embeddedPresets[static_cast<size_t>(presetIdx)].xmlData;
    }
    if (auto xml = juce::XmlDocument::parse(xmlStr))
    {
        applyStateXml(*xml, false);
        return true;
    }
    return false;
}

// =========================================================================
// XML State Serialization (Preserves Mono Bass, Per-Group PERFORM, EQ, Bank Link)
// =========================================================================

juce::XmlElement* EnsembleXAudioProcessor::createStateXmlLocked()
{
    auto* root = new juce::XmlElement("EnsembleXState");
    root->setAttribute("version", "1.0.4");
    root->setAttribute("enxFile", currentEnxFile.getFullPathName());
    root->setAttribute("presetName", currentPresetName);
    root->setAttribute("activePackName", activePackName);
    root->setAttribute("activeTheme", activeThemeIndex.load());
    root->setAttribute("uiScale", uiScaleMode.load());
    root->setAttribute("driveOn", driveOn.load());
    root->setAttribute("widthOn", widthOn.load());
    root->setAttribute("monoBassOn", monoBassOn.load());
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
        gXml->setAttribute("pMd", grp.performMode);
        gXml->setAttribute("pSy", grp.performSync);
        gXml->setAttribute("pRt", grp.performRateIdx);
        gXml->setAttribute("pDp", grp.performDepth);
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

void EnsembleXAudioProcessor::applyStateXml(const juce::XmlElement& xml, bool allowReloadBank)
{
    if (!xml.hasTagName("EnsembleXState")) return;

    if (allowReloadBank)
    {
        const juce::File savedEnx(xml.getStringAttribute("enxFile"));
        if (savedEnx.existsAsFile() && savedEnx != currentEnxFile)
        {
            juce::String err;
            loadMonolithEnx(savedEnx, err);
        }
    }

    // Collect needed sample UIDs to pre-load OUTSIDE stateLock
    std::vector<std::tuple<int, int, juce::String>> samplesToLoad;

    {
        const juce::ScopedLock sl(stateLock);
        currentPresetName = xml.getStringAttribute("presetName", "DEFAULT");
        activePackName    = xml.getStringAttribute("activePackName", "ALL");
        activeThemeIndex.store(juce::jlimit(0, 9, xml.getIntAttribute("activeTheme", defaultThemeIndex.load())));
        uiScaleMode.store(juce::jlimit(0, 2, xml.getIntAttribute("uiScale", uiScaleMode.load())));
        driveOn.store(xml.getBoolAttribute("driveOn", true));
        widthOn.store(xml.getBoolAttribute("widthOn", true));
        monoBassOn.store(xml.getBoolAttribute("monoBassOn", true));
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
                grp.performMode       = juce::jlimit(0, 5, gXml->getIntAttribute("pMd", 0));
                grp.performSync       = gXml->getBoolAttribute("pSy", true);
                grp.performRateIdx    = juce::jlimit(0, 5, gXml->getIntAttribute("pRt", 3));
                grp.performDepth      = static_cast<float>(gXml->getDoubleAttribute("pDp", 0.65));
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
                        slot.sampleName = "EMPTY";
                        slot.categoryTag = "-";
                        slot.cachedAudio.reset();
                        for (const auto& e : libraryCatalog)
                            if (e.uid == sid) { slot.sampleName = e.displayName; slot.categoryTag = e.categoryName; break; }
                        if (!grp.unloadedFromRam)
                            samplesToLoad.emplace_back(g, s, sid);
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
    }

    for (const auto& req : samplesToLoad)
    {
        auto audio = loadSampleAudio(std::get<2>(req));
        const juce::ScopedLock sl(stateLock);
        auto& slot = groups[static_cast<size_t>(std::get<0>(req))].slots[static_cast<size_t>(std::get<1>(req))];
        slot.cachedAudio = audio;
    }

    const juce::ScopedLock sl(stateLock);
    purgeUnusedSamplesFromRamLocked();
}

void EnsembleXAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const juce::ScopedLock sl(stateLock);
    std::unique_ptr<juce::XmlElement> xml(createStateXmlLocked());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void EnsembleXAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr)
        applyStateXml(*xml, true);
}

juce::AudioProcessorEditor* EnsembleXAudioProcessor::createEditor()
{
    return new EnsembleXAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EnsembleXAudioProcessor();
}
