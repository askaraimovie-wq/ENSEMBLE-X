#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <vector>
#include <memory>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <limits>
#include <cstdint>

namespace EnsembleX
{
    static constexpr int kNumDrumGroups = 15;       // 3 Octaves (FL C4, C5, C6; A# & B empty!)
    static constexpr int kNumFXKeys = 10;           // 10 Red White Keys (FL C7..E8)
    static constexpr int kFXGroupIndex = kNumDrumGroups; // 15
    static constexpr int kTotalGroupBanks = kNumDrumGroups + 1; // 16
    static constexpr int kNumSlotsPerGroup = 10;
    static constexpr int kMaxVoices = 80;

    static constexpr int kNumEqDnaPresets = 10;
    static constexpr int kNumReverbPresets = 10;

    enum class SizeCategory : int
    {
        Big = 0,
        Medium = 1,
        Small = 2,
        High = 3,
        ImpactsFX = 4,
        Any = 5
    };

    inline juce::String sizeToShortString(SizeCategory c)
    {
        switch (c)
        {
            case SizeCategory::Big:       return "BIG";
            case SizeCategory::Medium:    return "MED";
            case SizeCategory::Small:     return "SML";
            case SizeCategory::High:      return "HI";
            case SizeCategory::ImpactsFX: return "FX";
            default:                      return "ANY";
        }
    }

    inline juce::String sizeToFolderLabel(SizeCategory c)
    {
        switch (c)
        {
            case SizeCategory::Big:       return "BIG";
            case SizeCategory::Medium:    return "MEDIUM";
            case SizeCategory::Small:     return "SMALL";
            case SizeCategory::High:      return "HIGH";
            case SizeCategory::ImpactsFX: return "IMPACTS / FX";
            default:                      return "ALL";
        }
    }

    // 10 Practical Tone Presets for EQ DNA (3-Band Multi-Curve + Optional Bandpass/HPF)
    struct EqDnaPresetSpec
    {
        const char* name;
        float lowFreq, lowQ, lowDb;
        float midFreq, midQ, midDb;
        float highFreq, highDb;
        bool useHpFilter;
        float hpFreq;
        bool useLpFilter;
        float lpFreq;
    };

    inline const std::array<EqDnaPresetSpec, kNumEqDnaPresets>& getEqDnaPresets()
    {
        static const std::array<EqDnaPresetSpec, kNumEqDnaPresets> presets = {{
            { "CINEMA SUB",    65.0f,  0.85f,  4.8f,  340.0f, 1.1f, -2.5f, 5200.0f,  2.2f, false,  20.0f, false, 18000.0f },
            { "TAIKO THUNDER", 82.0f,  0.90f,  5.2f, 2500.0f, 1.2f,  3.2f, 6500.0f,  1.2f, false,  20.0f, false, 18000.0f },
            { "FOLK PUNCH",   140.0f,  1.00f,  3.8f, 1800.0f, 1.3f,  3.5f, 5800.0f,  1.8f, true,   45.0f, false, 18000.0f },
            { "WORLD CRISP",  120.0f,  0.85f,  1.4f, 3400.0f, 1.1f,  3.8f, 7000.0f,  3.6f, true,   55.0f, false, 18000.0f },
            { "DARK DRAMA",    75.0f,  0.75f,  4.2f,  900.0f, 0.9f, -1.5f, 3600.0f, -4.8f, false,  20.0f, true,   6800.0f },
            { "WARM WOOD",    200.0f,  1.10f,  3.6f,  720.0f, 1.2f,  1.8f, 4500.0f, -2.0f, true,   40.0f, false, 18000.0f },
            { "SMACK & SNAP", 110.0f,  0.80f,  1.5f, 2200.0f, 1.4f,  4.6f, 5000.0f,  3.4f, true,   65.0f, false, 18000.0f },
            { "VINTAGE TAPE", 110.0f,  0.80f,  3.4f,  550.0f, 0.9f,  1.2f, 4800.0f, -3.2f, true,   38.0f, true,   7800.0f },
            { "LO-FI RADIO",  380.0f,  0.90f, -3.0f, 1350.0f, 1.0f,  4.8f, 3200.0f, -5.5f, true,  280.0f, true,   3400.0f },
            { "BRIGHT AIR",    95.0f,  0.80f,  0.8f, 3800.0f, 1.0f,  2.2f, 6200.0f,  5.2f, true,   50.0f, false, 18000.0f }
        }};
        return presets;
    }

    // 10 Drum Reverb Presets (Distinct Room/Hall/Plate/Canyon characters, Low-CPU!)
    struct ReverbPresetSpec
    {
        const char* name;
        float sizeScale;
        float dampOffset;
        float preDelayScale;
        float lowCutHz;
        float stereoSpread;
        float wetGain;
    };

    inline const std::array<ReverbPresetSpec, kNumReverbPresets>& getReverbPresets()
    {
        static const std::array<ReverbPresetSpec, kNumReverbPresets> presets = {{
            { "HIGH FLYER",   1.02f, -0.05f, 1.00f, 180.0f, 1.25f, 1.15f },
            { "TAIKO HALL",   1.18f,  0.10f, 1.20f,  90.0f, 1.15f, 1.20f },
            { "EPIC CANYON",  1.34f,  0.02f, 1.65f, 140.0f, 1.40f, 1.25f },
            { "WOOD ROOM",    0.66f,  0.22f, 0.55f, 130.0f, 0.92f, 1.10f },
            { "TIGHT STUDIO", 0.44f,  0.18f, 0.35f, 190.0f, 0.85f, 1.05f },
            { "DARK CHAMBER", 0.92f,  0.42f, 0.95f, 100.0f, 1.05f, 1.18f },
            { "PLATE PUNCH",  0.82f, -0.08f, 0.45f, 260.0f, 1.18f, 1.22f },
            { "TEMPLE COURT", 1.12f,  0.14f, 1.35f, 160.0f, 1.30f, 1.18f },
            { "ARENA STOMP",  1.22f,  0.08f, 1.50f, 120.0f, 1.35f, 1.24f },
            { "SHIMMER AIR",  1.08f, -0.18f, 1.10f, 420.0f, 1.45f, 1.15f }
        }};
        return presets;
    }

    // FL Studio Piano Roll Note Mapping: FL C4 = MIDI 48 | FL C5 = MIDI 60 | FL C6 = MIDI 72 | FL C7 = MIDI 84
    struct GroupKeyPair
    {
        int leftNote;
        int rightNote;
        const char* label;
        const char* roleName;
        SizeCategory defaultSize;
        juce::uint32 keyColourARGB;
        bool isBlackPair;
    };

    inline const std::array<GroupKeyPair, kNumDrumGroups>& getGroupKeyPairs()
    {
        static const std::array<GroupKeyPair, kNumDrumGroups> pairs = {{
            // Octave 1: FL C4 (A#4=58 & B4=59 EMPTY!)
            { 48, 50, "C4 & D4",   "BIG 1",      SizeCategory::Big,    0xFFC9734E, false },
            { 52, 53, "E4 & F4",   "BIG 2",      SizeCategory::Big,    0xFF63A69F, false },
            { 55, 57, "G4 & A4",   "BIG 3",      SizeCategory::Big,    0xFFC7A97B, false },
            { 49, 51, "C#4 & D#4", "LOW RIM 1",  SizeCategory::Medium, 0xFFB05A3B, true  },
            { 54, 56, "F#4 & G#4", "LOW RIM 2",  SizeCategory::Medium, 0xFF47857E, true  },

            // Octave 2: FL C5 (A#5=70 & B5=71 EMPTY!)
            { 60, 62, "C5 & D5",   "MED 1",      SizeCategory::Medium, 0xFFB87F4D, false },
            { 64, 65, "E5 & F5",   "MED 2",      SizeCategory::Medium, 0xFFE3BD59, false },
            { 67, 69, "G5 & A5",   "MED 3",      SizeCategory::Medium, 0xFF6CA5B5, false },
            { 61, 63, "C#5 & D#5", "MED RIM 1",  SizeCategory::Small,  0xFF9C6638, true  },
            { 66, 68, "F#5 & G#5", "MED RIM 2",  SizeCategory::Small,  0xFFC29A3A, true  },

            // Octave 3: FL C6 (A#6=82 & B6=83 EMPTY!)
            { 72, 74, "C6 & D6",   "SMALL 1",    SizeCategory::Small,  0xFF7B93C9, false },
            { 76, 77, "E6 & F6",   "SMALL 2",    SizeCategory::Small,  0xFFA37EB5, false },
            { 79, 81, "G6 & A6",   "HIGH 1",     SizeCategory::High,   0xFF83B376, false },
            { 73, 75, "C#6 & D#6", "SMALL CUT",  SizeCategory::Small,  0xFF5D74AB, true  },
            { 78, 80, "F#6 & G#6", "HIGH METAL", SizeCategory::High,   0xFF845E96, true  }
        }};
        return pairs;
    }

    struct FXKeyDef
    {
        int midiNote;
        const char* noteLabel;
        const char* slotLabel;
    };

    inline const std::array<FXKeyDef, kNumFXKeys>& getFXKeyDefs()
    {
        static const std::array<FXKeyDef, kNumFXKeys> defs = {{
            { 84,  "C7", "FX 1 (C7)"  },
            { 86,  "D7", "FX 2 (D7)"  },
            { 88,  "E7", "FX 3 (E7)"  },
            { 89,  "F7", "FX 4 (F7)"  },
            { 91,  "G7", "FX 5 (G7)"  },
            { 93,  "A7", "FX 6 (A7)"  },
            { 95,  "B7", "FX 7 (B7)"  },
            { 96,  "C8", "FX 8 (C8)"  },
            { 98,  "D8", "FX 9 (D8)"  },
            { 100, "E8", "FX 10 (E8)" }
        }};
        return defs;
    }

    // Simplified User Pack: Single folder (Auto-Frequency Sorted!) + Direct Drag & Drop loose files
    struct DroppedFileEntry
    {
        juce::File file;
        SizeCategory forcedCategory = SizeCategory::Any; // Any = Auto-Frequency Sort
    };

    struct UserPack
    {
        juce::String name;
        juce::File rootFolder; // Optional: single folder auto-sorted into BIG/MED/SMALL/HIGH/FX!
        std::vector<DroppedFileEntry> extraFiles; // Files dropped via Drag & Drop
    };

    struct SampleEntry
    {
        juce::String id;          // Full file path
        juce::String displayName;
        juce::File file;
        juce::String packName;
        SizeCategory size = SizeCategory::Medium;
        bool autoDetected = true;
    };

    struct SampleBufferData
    {
        juce::String id;
        juce::AudioBuffer<float> buffer;
        double sampleRate = 44100.0;
        size_t memoryBytes() const
        {
            return static_cast<size_t>(buffer.getNumChannels()) *
                   static_cast<size_t>(buffer.getNumSamples()) * sizeof(float);
        }
    };

    // Fast Auto-Frequency Classifier (Zero-Crossing + Sub-Bass Energy Ratio in <1ms)
    // Automatically sorts any one-shot WAV into BIG / MEDIUM / SMALL / HIGH / IMPACTS_FX!
    inline SizeCategory classifyAudioSampleFast(juce::AudioFormatManager& fm, const juce::File& file)
    {
        const juce::String pLow = file.getFullPathName().toLowerCase();
        // 1. Respect explicit folder/file naming cues first
        if (pLow.contains("impact") || pLow.contains("riser") || pLow.contains("whoosh") || pLow.contains("boom_fx") || pLow.contains("\\fx\\") || pLow.contains("/fx/"))
            return SizeCategory::ImpactsFX;
        if (pLow.contains("\\big\\") || pLow.contains("/big/") || pLow.contains("\\large\\") || pLow.contains("odaiko") || pLow.contains("sub_bass"))
            return SizeCategory::Big;
        if (pLow.contains("\\high\\") || pLow.contains("/high/") || pLow.contains("shaker") || pLow.contains("hihat") || pLow.contains("hi-hat") || pLow.contains("cymbal"))
            return SizeCategory::High;
        if (pLow.contains("\\small\\") || pLow.contains("/small/") || pLow.contains("snare") || pLow.contains("rim") || pLow.contains("clap") || pLow.contains("stick"))
            return SizeCategory::Small;
        if (pLow.contains("\\medium\\") || pLow.contains("/medium/") || pLow.contains("\\med\\") || pLow.contains("/med/"))
            return SizeCategory::Medium;

        // 2. Fast acoustic analysis on first ~120ms of audio!
        std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
        if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
            return SizeCategory::Medium;

        const double durSec = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
        if (durSec > 2.6)
            return SizeCategory::ImpactsFX;

        const int analyzeLen = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, static_cast<juce::int64>(reader->sampleRate * 0.14)));
        if (analyzeLen < 64)
            return SizeCategory::High;

        juce::AudioBuffer<float> tmp(1, analyzeLen);
        reader->read(&tmp, 0, analyzeLen, 0, true, false);
        const float* x = tmp.getReadPointer(0);

        // Compute Zero-Crossing Rate (estimates dominant frequency) + 1-pole lowpass energy ratio
        int zc = 0;
        double totalEnergy = 1e-12;
        double lowEnergy = 0.0;
        float lp = 0.0f;
        const float alpha = juce::jlimit(0.01f, 0.25f, static_cast<float>(2.0 * 3.14159 * 220.0 / reader->sampleRate));

        for (int i = 1; i < analyzeLen; ++i)
        {
            const float s = x[i];
            if ((s >= 0.0f && x[i - 1] < 0.0f) || (s < 0.0f && x[i - 1] >= 0.0f))
                ++zc;
            lp += alpha * (s - lp);
            totalEnergy += static_cast<double>(s * s);
            lowEnergy   += static_cast<double>(lp * lp);
        }

        const double estHz = (static_cast<double>(zc) * reader->sampleRate) / (2.0 * static_cast<double>(analyzeLen));
        const double bassRatio = lowEnergy / totalEnergy;

        if (bassRatio > 0.34 || estHz < 260.0)
            return SizeCategory::Big;
        if (estHz > 2400.0 && bassRatio < 0.06)
            return SizeCategory::High;
        if (estHz > 950.0 && bassRatio < 0.16)
            return SizeCategory::Small;
        return SizeCategory::Medium;
    }

    // Ultra-lightweight inline Biquad Filter (Zero heap allocations)
    struct FastBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1L = 0.0f, z2L = 0.0f, z1R = 0.0f, z2R = 0.0f;

        void reset() { z1L = z2L = z1R = z2R = 0.0f; }

        void setLowPass(float freq, float q, float sr)
        {
            freq = juce::jlimit(40.0f, sr * 0.45f, freq);
            q = juce::jlimit(0.4f, 6.0f, q);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sr;
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * q);
            const float a0 = 1.0f + alpha;
            b0 = ((1.0f - c) * 0.5f) / a0;
            b1 = (1.0f - c) / a0;
            b2 = b0;
            a1 = (-2.0f * c) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void setHighPass(float freq, float q, float sr)
        {
            freq = juce::jlimit(20.0f, sr * 0.45f, freq);
            q = juce::jlimit(0.4f, 6.0f, q);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sr;
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * q);
            const float a0 = 1.0f + alpha;
            b0 = ((1.0f + c) * 0.5f) / a0;
            b1 = -(1.0f + c) / a0;
            b2 = b0;
            a1 = (-2.0f * c) / a0;
            a2 = (1.0f - alpha) / a0;
        }

        void setPeakEQ(float freq, float q, float gainDb, float sr)
        {
            freq = juce::jlimit(50.0f, sr * 0.45f, freq);
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sr;
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s / (2.0f * juce::jlimit(0.3f, 8.0f, q));
            const float a0 = 1.0f + alpha / A;
            b0 = (1.0f + alpha * A) / a0;
            b1 = (-2.0f * c) / a0;
            b2 = (1.0f - alpha * A) / a0;
            a1 = (-2.0f * c) / a0;
            a2 = (1.0f - alpha / A) / a0;
        }

        void setHighShelf(float freq, float gainDb, float sr)
        {
            freq = juce::jlimit(100.0f, sr * 0.45f, freq);
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sr;
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / 0.7f - 1.0f) + 2.0f);
            const float twoSqrtA = 2.0f * std::sqrt(A) * alpha;
            const float a0 = (A + 1.0f) - (A - 1.0f) * c + twoSqrtA;
            b0 = (A * ((A + 1.0f) + (A - 1.0f) * c + twoSqrtA)) / a0;
            b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
            b2 = (A * ((A + 1.0f) + (A - 1.0f) * c - twoSqrtA)) / a0;
            a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
            a2 = ((A + 1.0f) - (A - 1.0f) * c - twoSqrtA) / a0;
        }

        inline void processStereo(float& l, float& r)
        {
            const float outL = b0 * l + z1L;
            z1L = b1 * l - a1 * outL + z2L;
            z2L = b2 * l - a2 * outL;
            l = outL;

            const float outR = b0 * r + z1R;
            z1R = b1 * r - a1 * outR + z2R;
            z2R = b2 * r - a2 * outR;
            r = outR;
        }
    };

    struct StereoDelayLine
    {
        std::vector<float> bufL, bufR;
        int writePos = 0;
        int mask = 0;

        void prepare(int maxSamplesPowerOf2)
        {
            int sz = 1;
            while (sz < maxSamplesPowerOf2) sz <<= 1;
            bufL.assign(static_cast<size_t>(sz), 0.0f);
            bufR.assign(static_cast<size_t>(sz), 0.0f);
            mask = sz - 1;
            writePos = 0;
        }

        void clear()
        {
            std::fill(bufL.begin(), bufL.end(), 0.0f);
            std::fill(bufR.begin(), bufR.end(), 0.0f);
            writePos = 0;
        }

        inline void pushAndRead(float inL, float inR, int delayL, int delayR, float& outL, float& outR)
        {
            if (bufL.empty()) { outL = inL; outR = inR; return; }
            bufL[static_cast<size_t>(writePos)] = inL;
            bufR[static_cast<size_t>(writePos)] = inR;
            outL = bufL[static_cast<size_t>((writePos - delayL) & mask)];
            outR = bufR[static_cast<size_t>((writePos - delayR) & mask)];
            writePos = (writePos + 1) & mask;
        }
    };

    // Ultra-Low-CPU Algorithmic Stage/Hall/Plate Reverb (4 Comb + 2 Allpass per channel)
    struct LightReverb
    {
        struct Comb
        {
            std::vector<float> buf;
            int idx = 0;
            float filterStore = 0.0f;
            void init(int len) { buf.assign(static_cast<size_t>(std::max(16, len)), 0.0f); idx = 0; filterStore = 0.0f; }
            void clear() { std::fill(buf.begin(), buf.end(), 0.0f); filterStore = 0.0f; }
            inline float process(float in, float fb, float damp)
            {
                float out = buf[static_cast<size_t>(idx)];
                filterStore = out * (1.0f - damp) + filterStore * damp;
                buf[static_cast<size_t>(idx)] = in + filterStore * fb;
                if (++idx >= static_cast<int>(buf.size())) idx = 0;
                return out;
            }
        };

        struct Allpass
        {
            std::vector<float> buf;
            int idx = 0;
            void init(int len) { buf.assign(static_cast<size_t>(std::max(16, len)), 0.0f); idx = 0; }
            void clear() { std::fill(buf.begin(), buf.end(), 0.0f); }
            inline float process(float in)
            {
                float bufOut = buf[static_cast<size_t>(idx)];
                float out = -in + bufOut;
                buf[static_cast<size_t>(idx)] = in + bufOut * 0.5f;
                if (++idx >= static_cast<int>(buf.size())) idx = 0;
                return out;
            }
        };

        Comb combL[4], combR[4];
        Allpass apL[2], apR[2];
        StereoDelayLine preDelay;
        double sampleRate = 44100.0;

        void prepare(double sr)
        {
            sampleRate = sr;
            const double scale = sr / 44100.0;
            const int cLens[4] = { 1116, 1277, 1422, 1617 };
            const int aLens[2] = { 225, 556 };
            for (int i = 0; i < 4; ++i)
            {
                combL[i].init(static_cast<int>(cLens[i] * scale));
                combR[i].init(static_cast<int>((cLens[i] + 23) * scale));
            }
            for (int i = 0; i < 2; ++i)
            {
                apL[i].init(static_cast<int>(aLens[i] * scale));
                apR[i].init(static_cast<int>((aLens[i] + 19) * scale));
            }
            preDelay.prepare(static_cast<int>(sr * 0.30));
        }

        void clear()
        {
            for (int i = 0; i < 4; ++i) { combL[i].clear(); combR[i].clear(); }
            for (int i = 0; i < 2; ++i) { apL[i].clear(); apR[i].clear(); }
            preDelay.clear();
        }

        inline void processStereo(float inL, float inR, float size, float damp, float preDelayMs, float stereoSpread, float& outL, float& outR)
        {
            const int pdSamp = juce::jlimit(1, static_cast<int>(sampleRate * 0.25), static_cast<int>(preDelayMs * 0.001 * sampleRate));
            float pdL = 0.0f, pdR = 0.0f;
            preDelay.pushAndRead(inL, inR, pdSamp, pdSamp, pdL, pdR);

            const float monoIn = (pdL + pdR) * 0.35f;
            const float fb = juce::jlimit(0.30f, 0.94f, 0.42f + size * 0.50f);
            const float d = juce::jlimit(0.04f, 0.88f, damp);

            float sumL = 0.0f, sumR = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                sumL += combL[i].process(monoIn, fb, d);
                sumR += combR[i].process(monoIn, fb, d);
            }
            for (int i = 0; i < 2; ++i)
            {
                sumL = apL[i].process(sumL);
                sumR = apR[i].process(sumR);
            }
            sumL *= 0.35f;
            sumR *= 0.35f;
            const float mid  = 0.5f * (sumL + sumR);
            const float side = 0.5f * (sumL - sumR) * stereoSpread;
            outL = mid + side;
            outR = mid - side;
        }
    };

    struct DrumSlot
    {
        juce::String sampleId;
        juce::String sampleName { "EMPTY" };
        SizeCategory size = SizeCategory::Medium;
        bool mute = false;
        bool solo = false;
        float volume = 0.85f;
        float pan = 0.0f;
        float tuneSemi = 0.0f;
        std::shared_ptr<const SampleBufferData> cachedAudio;
    };

    struct DrumGroup
    {
        std::array<DrumSlot, kNumSlotsPerGroup> slots;
        bool mute = false;
        bool solo = false;

        bool filterOn = false;
        float cutoffHz = 14000.0f;
        float resonance = 0.75f;
        float shelfGainDb = 0.0f;

        bool envOn = false;
        float attackMs = 0.5f;
        float releaseMs = 650.0f;

        float groupPitch = 0.0f;
        bool unityOn = true;
        float unity = 0.78f;
        float groupVolume = 0.85f;

        float micClose = 1.0f;
        float micMid = 0.90f;
        float micFar = 0.75f;
        float micRoom = 0.65f;

        int createNumInstruments = 4;
        int createSizeFilter = 0;
        int createRandomPitch = 4;
        int createPanMode = 0;
    };

    struct RealismSettings
    {
        float fakeRRPitchCents = 8.0f;
        float fakeRRToneAmount = 0.55f;
        float humanizeMs = 5.0f;
        float randomVolDb = 1.6f;
        float startOffsetMs = 1.5f;
        float velToTone = 0.65f;
    };

    struct Voice
    {
        bool active = false;
        int groupIndex = 0;
        std::shared_ptr<const SampleBufferData> sample;
        double readPos = 0.0;
        double pitchRatio = 1.0;
        int delaySamplesRemaining = 0;

        float gainL = 1.0f;
        float gainR = 1.0f;
        float micCloseSend = 1.0f;
        float micMidSend = 0.8f;
        float micFarSend = 0.6f;
        float micRoomSend = 0.5f;

        float envLevel = 1.0f;
        float attackInc = 1.0f;
        float releaseDecay = 1.0f;
        int sampleAge = 0;
        int attackSamples = 0;
        int releaseStartSample = 0;

        FastBiquad toneLP;
        FastBiquad rrBell;
        FastBiquad groupShelf;
        bool useGroupShelf = false;

        uint64_t ageOrder = 0;
    };
}
