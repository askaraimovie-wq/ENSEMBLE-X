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

    // --- Public API for UI ---
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Thread-safe access lock for groups & library metadata
    juce::CriticalSection stateLock;

    std::array<EnsembleX::DrumGroup, EnsembleX::kNumGroups> groups;
    EnsembleX::DrumGroup clipboardGroup;
    bool hasClipboard = false;

    EnsembleX::RealismSettings realism;
    std::vector<EnsembleX::SampleEntry> libraryCatalog;

    // Folder configuration
    juce::File rootLibraryFolder;
    std::array<juce::File, 4> directSizeFolders; // Big, Med, Small, High

    // Active UI / Pack / Theme state
    std::atomic<int> activePack { 0 };       // 0=ALL, 1=TAIKO, 2=WORLD, 3=DRAMA, 4=FOLK
    std::atomic<int> selectedGroup { 0 };    // 0..11
    std::atomic<bool> selectGroupViaMidi { true };
    std::atomic<int> activeThemeIndex { 0 }; // 0..9 (Default 0 = Paper Sketch)
    std::atomic<int> uiScaleMode { 2 };      // 0=25%, 1=50%, 2=100%

    // Global Toggles & Modes
    std::atomic<bool> eqDnaOn { true };
    std::atomic<int> eqDnaMode { 0 };
    std::atomic<bool> reverbOn { true };
    std::atomic<int> reverbMode { 0 };
    std::array<std::atomic<bool>, 4> micMute;
    std::array<std::atomic<bool>, 4> micSolo;

    // Live Telemetry (CPU%, RAM Bytes, Active Voices, Last MIDI note)
    std::atomic<float> cpuUsagePercent { 0.0f };
    std::atomic<size_t> loadedRamBytes { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::atomic<int> lastTriggeredNote { -1 };

    juce::String currentPresetName { "DEFAULT ENSEMBLE" };

    // Actions
    void rescanAllFolders();
    void setRootLibraryFolder(const juce::File& folder);
    void setDirectSizeFolder(EnsembleX::SizeCategory cat, const juce::File& folder);

    void randomizeGroup(int groupIdx);
    void randomizeAllGroups();
    void assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleId);
    void clearGroup(int groupIdx);
    void copyGroup(int groupIdx);
    void pasteGroup(int groupIdx);

    void triggerGroupFromUI(int groupIdx, bool rightHand = false, float velocity = 0.88f);
    void auditionSlotFromUI(int groupIdx, int slotIdx);

    bool savePresetToFile(const juce::File& file);
    bool loadPresetFromFile(const juce::File& file);
    void loadFactoryPreset(int presetIndex);
    int getNumFactoryPresets() const { return 6; }
    juce::String getFactoryPresetName(int idx) const;

    void saveFolderConfigToDisk();
    void loadFolderConfigFromDisk();

    std::array<int, 4> getCatalogCounts() const;

private:
    juce::AudioFormatManager formatManager;
    std::unordered_map<juce::String, std::shared_ptr<const EnsembleX::SampleBufferData>> audioCache;

    std::array<EnsembleX::Voice, EnsembleX::kMaxVoices> voices;
    uint64_t voiceOrderCounter = 0;

    // 4 Virtual Mic Buses DSP (Fake Mics from 1 hit!)
    EnsembleX::StereoDelayLine midMicDelay;
    EnsembleX::StereoDelayLine farMicDelay;
    EnsembleX::FastBiquad closePunchEQ;
    EnsembleX::FastBiquad midMicLP;
    EnsembleX::FastBiquad farMicLP;
    EnsembleX::FastBiquad farMicHP;
    EnsembleX::LightReverb roomMicReverb;
    EnsembleX::LightReverb masterReverb;

    // Global EQ DNA Filters
    EnsembleX::FastBiquad eqDnaLow;
    EnsembleX::FastBiquad eqDnaHigh;
    EnsembleX::FastBiquad masterReverbLP;

    // Lock-free UI trigger FIFO (for mouse clicks on keyboard / audition buttons)
    struct UITriggerEvent
    {
        int groupIndex = -1;
        int slotIndex = -1; // -1 = full group, >=0 = single slot audition
        bool rightHand = false;
        float velocity = 0.85f;
    };
    static constexpr int kTriggerFifoSize = 32;
    juce::AbstractFifo triggerFifo { kTriggerFifoSize };
    std::array<UITriggerEvent, kTriggerFifoSize> triggerBuffer;

    double currentSampleRate = 44100.0;
    juce::Random dspRng;
    juce::Random uiRng;

    std::shared_ptr<const EnsembleX::SampleBufferData> getOrLoadSample(const juce::String& sampleId);
    void purgeUnusedSamplesFromRam();
    void rebuildBuiltInCatalog();
    void scanDirectoryIntoCatalog(const juce::File& dir, EnsembleX::PackType pack, EnsembleX::SizeCategory forcedSize);
    void triggerGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot = -1);
    void updateGlobalDspFilters();

    juce::XmlElement* createStateXml() const;
    void applyStateXml(const juce::XmlElement& xml);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessor)
};
