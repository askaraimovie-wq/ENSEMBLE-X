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
    double getTailLengthSeconds() const override { return 3.2; }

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

    // 15 Drum Groups (0..14) + 1 FX Bank (15 -> 10 Red FX Keys C7..E8)
    std::array<EnsembleX::DrumGroup, EnsembleX::kTotalGroupBanks> groups;
    EnsembleX::DrumGroup clipboardGroup;
    bool hasClipboard = false;

    EnsembleX::RealismSettings realism;

    // User-Selectable Custom Data Folder (Stores Presets/ & packs.xml!)
    juce::File customDataFolder;

    // Dynamic User Packs & Sample Catalog (100% Empty by default — ZERO demo sounds!)
    std::vector<EnsembleX::UserPack> userPacks;
    std::vector<EnsembleX::SampleEntry> libraryCatalog;

    juce::String activePackName { "ALL" };
    juce::String currentPresetName { "DEFAULT" };

    // UI & Mode State
    std::atomic<int> selectedGroup { 0 };
    std::atomic<bool> selectGroupViaMidi { true };
    std::atomic<int> activeThemeIndex { 0 };
    std::atomic<int> uiScaleMode { 2 };

    std::atomic<bool> eqDnaOn { true };
    std::atomic<int> eqDnaMode { 0 };   // 0..9 (10 Tone Presets)
    std::atomic<bool> reverbOn { true };
    std::atomic<int> reverbMode { 0 };  // 0..9 (10 Drum Reverbs)
    std::array<std::atomic<bool>, 4> micMute;
    std::array<std::atomic<bool>, 4> micSolo;

    // Live Telemetry & Key Press Animation State
    std::atomic<float> cpuUsagePercent { 0.0f };
    std::atomic<size_t> loadedRamBytes { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::array<std::atomic<uint8_t>, 128> midiKeyDown;
    std::array<std::atomic<float>, 128> keyPressPulse;

    // --- Custom Data Folder Management ---
    juce::File getActiveDataFolder() const;
    void setCustomDataFolder(const juce::File& newFolder);
    void openDataFolderInExplorer() const;

    // --- Simplified Pack + Auto-Frequency Sort + Drag & Drop Operations ---
    bool addUserPackFromFolder(const juce::File& folder);
    void deleteUserPack(int packIndex);
    int handleDroppedFilesOrFolders(const juce::StringArray& paths, int targetPackIdx, EnsembleX::SizeCategory targetCat);
    void retagSampleCategory(const juce::String& sampleId, EnsembleX::SizeCategory newCat);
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

    // --- Audition & Triggers ---
    void triggerNoteFromUI(int midiNote, float velocity = 0.90f);
    void releaseNoteFromUI(int midiNote);
    void auditionSlotFromUI(int groupIdx, int slotIdx);
    void auditionCatalogSampleFromUI(const juce::String& sampleId);

    // --- Preset Manager (Saved inside Custom Data Folder -> Presets/) ---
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
    std::unordered_map<juce::String, EnsembleX::SizeCategory> autoTagCache;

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
    EnsembleX::FastBiquad masterRevHP;

    // 10 EQ DNA 3-Band + HP/LP Filters
    EnsembleX::FastBiquad eqDnaLow;
    EnsembleX::FastBiquad eqDnaMid;
    EnsembleX::FastBiquad eqDnaHigh;
    EnsembleX::FastBiquad eqDnaHP;
    EnsembleX::FastBiquad eqDnaLP;
    int lastAppliedEqMode = -1;
    int lastAppliedRevMode = -1;

    struct UITriggerEvent
    {
        int type = 0;
        int a = -1;
        int b = -1;
        float velocity = 0.88f;
    };
    static constexpr int kTriggerFifoSize = 64;
    juce::AbstractFifo triggerFifo { kTriggerFifoSize };
    std::array<UITriggerEvent, kTriggerFifoSize> triggerBuffer;
    std::shared_ptr<const EnsembleX::SampleBufferData> pendingAuditionSample;

    double currentSampleRate = 44100.0;
    juce::Random dspRng;
    juce::Random uiRng;

    juce::File getBootstrapPointerFile() const;
    void loadBootstrapDataFolderPath();
    void saveBootstrapDataFolderPath();

    std::shared_ptr<const EnsembleX::SampleBufferData> getOrLoadSample(const juce::String& sampleId);
    void purgeUnusedSamplesFromRam();
    void addSingleFileToCatalog(const juce::File& f, const juce::String& packName, EnsembleX::SizeCategory forcedSize);
    void scanFolderIntoCatalog(const juce::File& dir, const juce::String& packName);
    void handleMidiNoteOnInternal(int note, float vel);
    void triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot = -1);
    void triggerFXKeyVoice(int fxIndex, float velocity);
    void spawnSingleVoice(int groupIdx, const EnsembleX::DrumGroup& grp, const EnsembleX::DrumSlot& sl,
                          bool rightHand, float velocity, float layerNorm,
                          float extraDelayMs, float extraDetuneCents, float extraPanOffset, float extraGainScale);
    void updateGlobalDspFilters(bool force = false);

    juce::XmlElement* createStateXml();
    void applyStateXml(const juce::XmlElement& xml);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessor)
};
