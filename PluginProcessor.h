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

    // User-Selectable Custom Data Folder
    juce::File customDataFolder;

    // Dynamic User Packs & Catalog (100% Empty by default — ZERO demo sounds!)
    std::vector<EnsembleX::UserPack> userPacks;
    std::vector<EnsembleX::SampleEntry> libraryCatalog;

    juce::String activePackName { "ALL" };
    juce::String currentPresetName { "DEFAULT" };

    // UI & Global State
    std::atomic<int> selectedGroup { 0 };
    std::atomic<bool> selectGroupViaMidi { true };
    std::atomic<int> activeThemeIndex { 0 };
    std::atomic<int> defaultThemeIndex { 0 };
    std::atomic<int> uiScaleMode { 1 }; // 0=75%, 1=100% (Default Center!), 2=125%

    // Global Globe Switches (Apply Envelope / Unity to ALL groups!)
    std::atomic<bool> globalEnvelopeMode { false };
    std::atomic<bool> globalUnityMode { false };

    // Individual ON/OFF toggles (Skipped for 0% CPU when OFF!)
    std::atomic<bool> driveOn { true };
    std::atomic<bool> widthOn { true };
    std::atomic<bool> reverbOn { true };
    std::atomic<int> reverbMode { 0 }; // 0..19 (20 Reverbs)
    std::array<std::atomic<bool>, 4> micMute;
    std::array<std::atomic<bool>, 4> micSolo;

    // Live Telemetry & Key Press Animation
    std::atomic<float> cpuUsagePercent { 0.0f };
    std::atomic<size_t> loadedRamBytes { 0 };
    std::atomic<int> activeVoiceCount { 0 };
    std::atomic<float> outputClipLevel { 0.0f };
    std::array<std::atomic<uint8_t>, 128> midiKeyDown;
    std::array<std::atomic<float>, 128> keyPressPulse;

    // --- Custom Data Folder & User Preferences (Default Theme!) ---
    juce::File getActiveDataFolder() const;
    void setCustomDataFolder(const juce::File& newFolder);
    void openDataFolderInExplorer() const;
    void saveDefaultThemePreference(int themeIdx);

    // --- Manual Pack & 5 Drop-Zone Category Operations ---
    int createNewUserPack(const juce::String& name);
    void deleteUserPack(int packIndex);
    void setPackCategoryName(int packIndex, int catIdx, const juce::String& newName);
    int addFilesToPackCategory(int packIndex, int catIdx, const juce::StringArray& paths);
    void clearPackCategory(int packIndex, int catIdx);
    void rebuildCatalogFromPacks();
    std::vector<EnsembleX::SampleEntry> getFilteredCatalogForCurrentPack() const;

    // --- Dynamic Non-Repeating USE: Choices for Group Creator ---
    std::vector<EnsembleX::UseFilterChoice> getDynamicUseChoices(int groupIdx) const;

    // --- Group, Load/Unload & Individual Dice Operations ---
    void toggleGroupRamLoaded(int groupIdx);
    void randomizeGroupFull(int groupIdx);
    void diceGroupNumberOfInstruments(int groupIdx);
    void diceGroupUseCategory(int groupIdx);
    void diceGroupPitchOnly(int groupIdx);
    void diceGroupPanOnly(int groupIdx);

    void assignSlotSample(int groupIdx, int slotIdx, const juce::String& sampleId);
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
    void auditionFileDirectlyFromUI(const juce::File& file);

    // --- Preset Manager (Saved in Custom Data Folder -> Presets/) ---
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
    int idleTailSamples = 0; // Smart Auto-Sleep -> True 0.0% Idle CPU!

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

    juce::File getBootstrapPrefsFile() const;
    void loadBootstrapPreferences();
    void saveBootstrapPreferences();

    std::shared_ptr<const EnsembleX::SampleBufferData> getOrLoadSample(const juce::String& sampleId);
    void purgeUnusedSamplesFromRam();
    void applyPanningToGroup(int groupIdx);
    void applyPitchRandToGroup(int groupIdx);
    void handleMidiNoteOnInternal(int note, float vel);
    void triggerDrumGroupVoices(int groupIdx, bool rightHand, float velocity, int onlySlot = -1);
    void triggerFXKeyVoice(int fxIndex, float velocity);
    void spawnSingleVoice(int groupIdx, const EnsembleX::DrumGroup& grp, const EnsembleX::DrumSlot& sl,
                          bool rightHand, float velocity, float layerNorm,
                          float extraDelayMs, float extraDetuneCents, float extraPanOffset, float extraGainScale);
    void updateMasterEqFilters();

    juce::XmlElement* createStateXml();
    void applyStateXml(const juce::XmlElement& xml);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnsembleXAudioProcessor)
};
