#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "EnsembleEngine.h"

class EnsembleXAudioProcessor : public juce::AudioProcessor
{
public:
    EnsembleXAudioProcessor();
    ~EnsembleXAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ENSEMBLE X"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return currentPresetName; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // --- Public API ---
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::CriticalSection stateLock;

    // 15 Drum Groups (0..14) + 1 FX Bank (15, whose 10 slots map to the 10 Red FX Keys C7..E8!)
    std::array<EnsembleX::DrumGroup, EnsembleX::kTotalGroupBanks> groups;
    EnsembleX::DrumGroup clipboardGroup;
    bool hasClipboard = false;

    EnsembleX::RealismSettings realism;

    // Dynamic User Packs & Sample Catalog (100% Empty by default — ZERO demo sounds!)
    std::vector<EnsembleX::UserPack> userPacks;
    std::vector<EnsembleX::SampleEntry> libraryCatalog;

    // Active Pack Name ("ALL" or specific user pack name)
    juce::String activePackName { "ALL" };
    juce::String currentPresetName { "DEFAULT" };

    // UI & Mode State
    std::atomic<int> selectedGroup { 0 };    // 0..14 = Drum Groups, 15 = IMPACTS/FX (10 Red Keys)
    std::atomic<bool> selectGroupViaMidi { true };
    std::atomic<int> activeThemeIndex { 0 }; // 0..9 (0 = Paper Sketch)
    std::atomic<int> uiScaleMode { 2 };      // 0=25%, 1=50%, 2=100%

    std::atomic<bool> eqDnaOn { true };
    std::atomic<int> eqDnaMode { 0 };
    std::atomic<bool> reverbOn { true };
    std::atomic<int> reverbMode { 0 };
    std::array<std::atomic<bool>, 4> micMute;
    std::array<std::atomic<bool>, 4> micSolo;

    // Live Telemetry & Real-time MIDI Key Press Animation State
    std::atomic<float> cpuUsagePercent { 0.0f };
    std::atomic<size_t> loadedRamBytes { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::array<std::atomic<uint8_t>, 128> midiKeyDown;
    std::array<std::atomic<float>, 128> keyPressPulse;

    // --- Pack & Explorer Operations (SOURCE Page) ---
    bool addUserPackFromFolder(const juce::File& folder);
    void deleteUserPack(int packIndex);
    void linkCategoryFolderToPack(int packIndex, EnsembleX::SizeCategory cat, const juce::File& folder);
    void rescanAllPacks();
    std::vector<EnsembleX::SampleEntry> getSamplesForPackAndCategory(const juce::String& packName, EnsembleX::SizeCategory cat);
    int countSamplesInPackCategory(const juce::String& packName, EnsembleX::SizeCategory cat);

    // --- Group & Slot Operations ---
    void randomizeGroup(int groupIdx);
    void assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleId);
    void clearGroup(int groupIdx);
    void clearAllGroups();
    void copyGroup(int groupIdx);
    void pasteGroup(int groupIdx);

    // --- Audition & Interactive Triggers ---
    void triggerNoteFromUI(int midiNote, float velocity = 0.90f);
    void releaseNoteFromUI(int midiNote);
    void auditionSlotFromUI(int groupIdx, int slotIdx);
    void auditionCatalogSampleFromUI(const juce::String& sampleId);

    // --- Preset Manager (Saved per Pack in AppData, loaded from GLOBAL dropdown) ---
    juce::File getPresetsRootDirectory() const;
    std::vector<juce::File> getPresetsForActivePack() const;
    bool saveNamedPreset(const juce::String& presetName, const juce::String& targetPack);
    bool deleteNamedPreset(const juce::String& presetName, const juce::String& targetPack);
    bool loadPresetFile(const juce::File& file);
    void loadDefaultEmptyState();

    void savePackConfigToDisk();
    void loadPackConfigFromDisk();

private:
    juce::AudioFormatManager formatManager;
    std::unordered_map<juce::String, std::shared_ptr<const EnsembleX::SampleBufferData>> audioCache;

    std::array<EnsembleX::Voice, EnsembleX::kMaxVoices> voices;
    uint64_t voiceOrderCounter = 0;

    // 4 Virtual Mic Buses DSP
    EnsembleX::StereoDelayLine midMicDelay;
    EnsembleX::StereoDelayLine farMicDelay;
    EnsembleX::FastBiquad closePunchEQ;
    EnsembleX::FastBiquad midMicLP;
    EnsembleX::FastBiquad farMicLP;
    EnsembleX::FastBiquad farMicHP;
    EnsembleX::LightReverb roomMicReverb;
    EnsembleX::LightReverb masterReverb;

    EnsembleX::FastBiquad eqDnaLow;
    EnsembleX::FastBiquad eqDnaHigh;

    // Lock-free UI trigger FIFO
    struct UITriggerEvent
    {
        int type = 0; // 0=midiNoteOn, 1=slotAudition, 2=catalogAudition
        int a = -1;   // midiNote or groupIdx
        int b = -1;   // slotIdx
        float velocity = 0.88f;
    };
    static constexpr int kTriggerFifoSize = 64;
    juce::AbstractFifo triggerFifo { kTriggerFifoSize };
    std::array<UITriggerEvent, kTriggerFifoSize> triggerBuffer;
    std::shared_ptr<const EnsembleX::SampleBufferData> pendingAuditionSample;

    double currentSampleRate = 44100.0;
    juce::Random dspRng;
    juce::Random uiRng;

    std::shared_ptr<const EnsembleX::SampleBufferData> getOrLoadSample(const juce::String& sampleId);
    void purgeUnusedSamplesFromRam();
    void scanFolderIntoCatalog(const juce::File& dir, const juce::String& packName, EnsembleX::SizeCategory forcedSize);
    void handleMidiNoteOnInternal(int note, float vel);
    void triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot = -1);
    void triggerFXKeyVoice(int fxIndex, float velocity);
    void spawnSingleVoice(int groupIdx, const EnsembleX::DrumGroup& grp, const EnsembleX::DrumSlot& sl,
                          bool rightHand, float velocity, float layerNorm,
                          float extraDelayMs, float extraDetuneCents, float extraPanOffset, float extraGainScale);
    void updateGlobalDspFilters();

    juce::XmlElement* createStateXml();
    void applyStateXml(const juce::XmlElement& xml);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessor)
};
