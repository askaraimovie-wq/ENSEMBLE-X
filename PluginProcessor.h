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

    std::array<EnsembleX::DrumGroup, EnsembleX::kTotalGroupBanks> groups;
    EnsembleX::DrumGroup clipboardGroup;
    bool hasClipboard = false;

    EnsembleX::MasterEqualizerSettings masterEQ;
    std::atomic<bool> masterEqDirty { true };
    EnsembleX::RealismSettings realism;

    // --- Single-File .enx Monolith Soundbank State ---
    juce::File currentEnxFile; // Currently loaded / saved .enx soundbank file
    std::atomic<bool> bankHasUnsavedChanges { false };
    std::atomic<int64_t> lastSavedEnxBytes { 0 };

    std::unordered_map<juce::String, EnsembleX::SampleBlobInfo> sampleRegistry;
    std::vector<EnsembleX::UserPack> userPacks;
    std::vector<EnsembleX::EmbeddedPreset> embeddedPresets;
    std::vector<EnsembleX::SampleEntry> libraryCatalog;

    juce::String activePackName { "ALL" };
    juce::String currentPresetName { "DEFAULT" };

    // UI & Global State
    std::atomic<int> selectedGroup { 0 };
    std::atomic<bool> selectGroupViaMidi { true };
    std::atomic<int> activeThemeIndex { 0 };
    std::atomic<int> defaultThemeIndex { 0 };
    std::atomic<int> uiScaleMode { 1 }; // 0=75%, 1=100% (Default Center), 2=125%

    // Global Globe Switches
    std::atomic<bool> globalEnvelopeMode { false };
    std::atomic<bool> globalUnityMode { false };

    // Individual ON/OFF toggles (Skipped for 0% CPU when OFF!)
    std::atomic<bool> driveOn { true };
    std::atomic<bool> widthOn { true };
    std::atomic<bool> monoBassOn { true }; // NEW v1.0.4: Mono Bass below 150 Hz!
    std::atomic<bool> reverbOn { true };
    std::atomic<int> reverbMode { 0 };     // 0..19 (20 Reverbs)
    std::array<std::atomic<bool>, 4> micMute;
    std::array<std::atomic<bool>, 4> micSolo;

    // Live Telemetry & Key Press Animation
    std::atomic<float> cpuUsagePercent { 0.0f };
    std::atomic<size_t> loadedRamBytes { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::atomic<float> outputClipLevel { 0.0f };
    std::array<std::atomic<uint8_t>, 128> midiKeyDown;
    std::array<std::atomic<float>, 128> keyPressPulse;

    // --- Preferences ---
    void saveDefaultThemePreference(int themeIdx);
    void saveScalePreference(int scaleMode);
    void openCurrentBankFolderInExplorer() const;

    // --- Single-File .enx Monolith Save / Load ---
    bool saveMonolithEnx(const juce::File& targetFile, juce::String& outError);
    bool loadMonolithEnx(const juce::File& sourceFile, juce::String& outError);

    // --- Dynamic Pack & Unlimited Custom Category Operations ---
    int createNewUserPack(const juce::String& name);
    void deleteUserPack(int packIndex);
    int addCategoryToPack(int packIndex, int keySection, const juce::String& catName);
    bool renameCategoryInPack(int packIndex, int catIndexInPack, const juce::String& newName);
    void deleteCategoryFromPack(int packIndex, int catIndexInPack);
    int addFilesToPackCategory(int packIndex, int catIndexInPack, const juce::StringArray& paths);
    void removeSampleFromPackCategory(int packIndex, int catIndexInPack, int sampleRowIdx);
    void clearPackCategory(int packIndex, int catIndexInPack);
    void rebuildCatalogFromPacks();
    std::vector<EnsembleX::SampleEntry> getFilteredCatalogForCurrentPack() const;

    // --- Dynamic Non-Repeating USE: Choices for Group Creator ---
    std::vector<EnsembleX::UseFilterChoice> getDynamicUseChoices(int groupIdx) const;

    // --- Group, Load/Unload & No-Repeat Dice Operations ---
    void toggleGroupRamLoaded(int groupIdx);
    void randomizeGroupFull(int groupIdx);
    void diceGroupNumberOfInstruments(int groupIdx);
    void diceGroupUseCategory(int groupIdx);
    void diceGroupPitchOnly(int groupIdx);
    void diceGroupPanOnly(int groupIdx);

    void assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleUid);
    void clearGroup(int groupIdx);
    void clearAllGroups();
    void copyGroup(int groupIdx);
    void pasteGroup(int groupIdx);

    void applyEnvelopeToAllIfGlobal(int sourceGroupIdx);
    void applyUnityToAllIfGlobal(int sourceGroupIdx);

    // --- Triggers & Audition ---
    void triggerNoteFromUI(int midiNote, float velocity = 0.90f);
    void releaseNoteFromUI(int midiNote);
    void auditionSlotFromUI(int groupIdx, int slotIdx);
    void auditionSampleUidDirectlyFromUI(const juce::String& uid);

    // --- Embedded Preset Manager (Stored right inside .enx!) ---
    std::vector<int> getPresetIndicesForActivePack() const;
    bool saveEmbeddedPreset(const juce::String& presetName, const juce::String& targetPack);
    bool deleteEmbeddedPreset(const juce::String& presetName, const juce::String& targetPack);
    bool loadEmbeddedPresetByIndex(int presetIdx);
    void loadDefaultEmptyState();

private:
    juce::AudioFormatManager formatManager;
    std::unordered_map<juce::String, std::shared_ptr<const EnsembleX::SampleBufferData>> audioCache;

    std::array<EnsembleX::Voice, EnsembleX::kMaxVoices> voices;
    std::array<EnsembleX::GroupPerformRuntime, EnsembleX::kNumDrumGroups> perfRuntime;
    uint64_t voiceOrderCounter = 0;
    int idleTailSamples = 0;
    uint64_t uidSequence = 1;

    // 4 Virtual Mic Buses DSP + Mono Bass 150 Hz Side HPF
    EnsembleX::StereoDelayLine midMicDelay;
    EnsembleX::StereoDelayLine farMicDelay;
    EnsembleX::FastBiquad closePunchEQ;
    EnsembleX::FastBiquad midMicLP;
    EnsembleX::FastBiquad farMicLP;
    EnsembleX::FastBiquad farMicHP;
    EnsembleX::LightReverb roomMicReverb;
    EnsembleX::LightReverb masterReverb;
    EnsembleX::FastBiquad masterRevHP;
    EnsembleX::FastBiquad monoBassSideHP1, monoBassSideHP2; // 4th-order 150 Hz Side HPF!

    // Master 6-Band Parametric Equalizer DSP
    EnsembleX::FastBiquad eqHP1, eqHP2;
    EnsembleX::FastBiquad eqLow;
    EnsembleX::FastBiquad eqLowMid;
    EnsembleX::FastBiquad eqHighMid;
    EnsembleX::FastBiquad eqHigh;
    EnsembleX::FastBiquad eqLP1, eqLP2;
    int lastAppliedRevMode = -1;

    struct UITriggerEvent
    {
        int type = 0; // 0=NoteOn, 1=AuditionSlot, 2=AuditionDirect, 3=NoteOff
        int a = -1;
        int b = -1;
        float velocity = 0.88f;
    };
    static constexpr int kTriggerFifoSize = 64;
    juce::AbstractFifo triggerFifo { kTriggerFifoSize };
    std::array<UITriggerEvent, kTriggerFifoSize> triggerBuffer;
    std::shared_ptr<const EnsembleX::SampleBufferData> pendingAuditionSample;

    double currentSampleRate = 44100.0;
    double lastHostBpm = 120.0;
    juce::Random dspRng;
    juce::Random uiRng;

    juce::File getBootstrapPrefsFile() const;
    void loadBootstrapPreferences();
    void saveBootstrapPreferences();

    juce::String registerDiskFileLocked(const juce::File& file);
    std::shared_ptr<const EnsembleX::SampleBufferData> loadSampleAudio(const juce::String& uid);
    void purgeUnusedSamplesFromRamLocked();
    void applyPanningToGroupLocked(int groupIdx);
    void applyPitchRandToGroupLocked(int groupIdx);

    void handleMidiNoteOnInternal(int note, float vel);
    void handleMidiNoteOffInternal(int note);
    void stepPerformRuntimes(int numSamples);
    int computePerformIntervalSamples(const EnsembleX::DrumGroup& grp) const;
    void triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot = -1);
    void triggerFXKeyVoice(int fxIndex, float velocity);
    void spawnSingleVoice(int groupIdx, const EnsembleX::DrumGroup& grp, const EnsembleX::DrumSlot& sl,
                          bool rightHand, float velocity, float layerNorm,
                          float extraDelayMs, float extraDetuneCents, float extraPanOffset, float extraGainScale);
    void updateMasterEqFilters();

    juce::XmlElement* createStateXmlLocked();
    void applyStateXml(const juce::XmlElement& xml, bool allowReloadBank);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessor)
};
