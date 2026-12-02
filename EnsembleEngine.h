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
    static constexpr int kNumDrumGroups = 15;          // 3 Octaves (FL C4, C5, C6; A# & B empty!)
    static constexpr int kNumFXKeys = 10;              // 10 Red White Keys (FL C7..E8)
    static constexpr int kFXGroupIndex = kNumDrumGroups; // 15
    static constexpr int kTotalGroupBanks = kNumDrumGroups + 1; // 16
    static constexpr int kNumSlotsPerGroup = 10;
    static constexpr int kMaxVoices = 80;
    static constexpr int kNumReverbPresets = 20;

    // 9 manual category buckets per Pack:
    // 0..3 = DRUMS (White Keys: 4 custom-named categories, e.g. LOW/BIG, MEDIUM, SMALL, SNARE)
    // 4..7 = PERC  (Black Keys: 4 custom-named categories, e.g. WOOD, HAND, METALS, SHAKEN)
    // 8    = IMPACTS / FX (10 Red White Keys)
    static constexpr int kNumPackCategories = 9;
    static constexpr int kFXCategoryIndex = 8;

    // Ultra-fast smooth analog soft-clipper (10x faster than std::tanh on low-end CPUs)
    inline float fastSoftClip(float x) noexcept
    {
        if (x > 3.0f) return 1.0f;
        if (x < -3.0f) return -1.0f;
        const float x2 = x * x;
        return x * (27.0f + x2) / (27.0f + 9.0f * x2);
    }

    // 20 Reverbs: 10 Common Studio + 10 Architectural / Atmospheric Spaces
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
            // 10 Common Studio Reverbs
            { "Room",         0.56f,  0.18f, 0.45f, 150.0f, 0.95f, 1.08f },
            { "Studio",       0.42f,  0.22f, 0.30f, 180.0f, 0.86f, 1.05f },
            { "Wood Room",    0.64f,  0.26f, 0.55f, 120.0f, 0.94f, 1.12f },
            { "Chamber",      0.84f,  0.30f, 0.85f, 130.0f, 1.08f, 1.16f },
            { "Stage",        0.94f,  0.08f, 0.95f, 140.0f, 1.20f, 1.15f },
            { "Hall",         1.08f,  0.10f, 1.10f, 110.0f, 1.24f, 1.18f },
            { "Large Hall",   1.22f,  0.12f, 1.30f,  95.0f, 1.30f, 1.22f },
            { "Plate",        0.80f, -0.10f, 0.40f, 260.0f, 1.18f, 1.20f },
            { "Arena",        1.26f,  0.06f, 1.50f, 120.0f, 1.38f, 1.24f },
            { "Space",        1.36f, -0.06f, 1.40f, 220.0f, 1.48f, 1.22f },

            // 10 Architectural / Atmospheric Spaces
            { "Temple",       1.16f,  0.16f, 1.25f, 115.0f, 1.32f, 1.22f },
            { "Watch Tower",  1.10f,  0.04f, 1.60f, 190.0f, 1.28f, 1.20f },
            { "Stone Cave",   1.24f,  0.38f, 1.35f,  85.0f, 1.14f, 1.25f },
            { "Canyon",       1.38f,  0.00f, 1.85f, 150.0f, 1.44f, 1.26f },
            { "Cathedral",    1.42f,  0.14f, 1.45f, 105.0f, 1.36f, 1.24f },
            { "Courtyard",    0.76f,  0.10f, 0.90f, 170.0f, 1.26f, 1.14f },
            { "Warehouse",    1.02f,  0.18f, 1.15f, 145.0f, 1.22f, 1.18f },
            { "Palace Dome",  1.28f,  0.08f, 1.30f, 125.0f, 1.38f, 1.22f },
            { "Underground",  0.96f,  0.46f, 0.90f,  80.0f, 1.02f, 1.20f },
            { "Forest Air",   0.72f, -0.14f, 1.05f, 340.0f, 1.42f, 1.12f }
        }};
        return presets;
    }

    // 8 Exact Panning Modes (matching In Session Audio photos)
    inline const juce::StringArray& getPanningModeNames()
    {
        static const juce::StringArray names = {
            "Wide, Even Spread",
            "Wide, Center Empty",
            "Narrow",
            "Center",
            "Left, Even Spread",
            "Left, Narrow",
            "Right, Even Spread",
            "Right, Narrow"
        };
        return names;
    }

    // 37 Exact Randomize Pitch Options: Off, +/-1..+/-12, +1..+12, -1..-12
    struct PitchRandSpec
    {
        juce::String label;
        float minSemi;
        float maxSemi;
    };

    inline const std::vector<PitchRandSpec>& getPitchRandSpecs()
    {
        static const std::vector<PitchRandSpec> specs = [] {
            std::vector<PitchRandSpec> v;
            v.push_back({ "Off", 0.0f, 0.0f });
            for (int i = 1; i <= 12; ++i)
                v.push_back({ "+/- " + juce::String(i), -static_cast<float>(i), static_cast<float>(i) });
            for (int i = 1; i <= 12; ++i)
                v.push_back({ "+" + juce::String(i), 0.0f, static_cast<float>(i) });
            for (int i = 1; i <= 12; ++i)
                v.push_back({ "-" + juce::String(i), -static_cast<float>(i), 0.0f });
            return v;
        }();
        return specs;
    }

    // FL Studio Piano Roll Note Mapping: FL C4 = MIDI 48 | FL C5 = MIDI 60 | FL C6 = MIDI 72 | FL C7 = MIDI 84
    struct GroupKeyPair
    {
        int leftNote;
        int rightNote;
        const char* label;
        const char* roleName;
        int defaultCatIndex; // 0..3 for white keys (Drums), 4..7 for black keys (Perc)
        juce::uint32 keyColourARGB;
        bool isBlackPair;
    };

    inline const std::array<GroupKeyPair, kNumDrumGroups>& getGroupKeyPairs()
    {
        static const std::array<GroupKeyPair, kNumDrumGroups> pairs = {{
            // Octave 1: FL C4 (A#4=58 & B4=59 EMPTY!)
            { 48, 50, "C4 & D4",   "DRUM 1",  0, 0xFFC9734E, false },
            { 52, 53, "E4 & F4",   "DRUM 2",  0, 0xFF63A69F, false },
            { 55, 57, "G4 & A4",   "DRUM 3",  1, 0xFFC7A97B, false },
            { 49, 51, "C#4 & D#4", "PERC 1",  4, 0xFFB05A3B, true  },
            { 54, 56, "F#4 & G#4", "PERC 2",  5, 0xFF47857E, true  },

            // Octave 2: FL C5 (A#5=70 & B5=71 EMPTY!)
            { 60, 62, "C5 & D5",   "DRUM 4",  1, 0xFFB87F4D, false },
            { 64, 65, "E5 & F5",   "DRUM 5",  1, 0xFFE3BD59, false },
            { 67, 69, "G5 & A5",   "DRUM 6",  2, 0xFF6CA5B5, false },
            { 61, 63, "C#5 & D#5", "PERC 3",  5, 0xFF9C6638, true  },
            { 66, 68, "F#5 & G#5", "PERC 4",  6, 0xFFC29A3A, true  },

            // Octave 3: FL C6 (A#6=82 & B6=83 EMPTY!)
            { 72, 74, "C6 & D6",   "DRUM 7",  2, 0xFF7B93C9, false },
            { 76, 77, "E6 & F6",   "DRUM 8",  2, 0xFFA37EB5, false },
            { 79, 81, "G6 & A6",   "DRUM 9",  3, 0xFF83B376, false },
            { 73, 75, "C#6 & D#6", "PERC 5",  6, 0xFF5D74AB, true  },
            { 78, 80, "F#6 & G#6", "PERC 6",  7, 0xFF845E96, true  }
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

    inline std::array<juce::String, kNumPackCategories> getDefaultCategoryNames()
    {
        return {
            "LOW / BIG", "MEDIUM", "SMALL", "SNARE / EXTRA",
            "WOOD", "HAND", "METALS", "SHAKEN",
            "IMPACTS / FX"
        };
    }

    // Dynamic Non-Repeating USE: Choice (Single, Pair, or Any)
    struct UseFilterChoice
    {
        juce::String label;
        int mask = 0; // Bitmask over category indices 0..8
    };

    struct UserPack
    {
        juce::String name;
        std::array<juce::String, kNumPackCategories> categoryNames = getDefaultCategoryNames();
        std::array<std::vector<juce::File>, kNumPackCategories> categoryFiles;
    };

    struct SampleEntry
    {
        juce::String id;          // Full file path
        juce::String displayName;
        juce::File file;
        juce::String packName;
        int categoryIndex = 0;    // 0..3 Drums, 4..7 Perc, 8 FX
        juce::String categoryLabel;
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

    // Ultra-lightweight inline Biquad Filter (Zero heap allocations)
    struct FastBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1L = 0.0f, z2L = 0.0f, z1R = 0.0f, z2R = 0.0f;

        void reset() { z1L = z2L = z1R = z2R = 0.0f; }

        void setLowPass1Pole(float freq, float sr)
        {
            freq = juce::jlimit(40.0f, sr * 0.45f, freq);
            const float x = std::exp(-2.0f * juce::MathConstants<float>::pi * freq / sr);
            b0 = 1.0f - x; b1 = 0.0f; b2 = 0.0f; a1 = -x; a2 = 0.0f;
        }

        void setHighPass1Pole(float freq, float sr)
        {
            freq = juce::jlimit(20.0f, sr * 0.45f, freq);
            const float x = std::exp(-2.0f * juce::MathConstants<float>::pi * freq / sr);
            b0 = (1.0f + x) * 0.5f; b1 = -b0; b2 = 0.0f; a1 = -x; a2 = 0.0f;
        }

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
            freq = juce::jlimit(30.0f, sr * 0.45f, freq);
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

        void setLowShelf(float freq, float gainDb, float sr)
        {
            freq = juce::jlimit(30.0f, sr * 0.45f, freq);
            const float A = std::pow(10.0f, gainDb / 40.0f);
            const float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sr;
            const float c = std::cos(w0);
            const float s = std::sin(w0);
            const float alpha = s * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / 0.7f - 1.0f) + 2.0f);
            const float twoSqrtA = 2.0f * std::sqrt(A) * alpha;
            const float a0 = (A + 1.0f) + (A - 1.0f) * c + twoSqrtA;
            b0 = (A * ((A + 1.0f) - (A - 1.0f) * c + twoSqrtA)) / a0;
            b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * c)) / a0;
            b2 = (A * ((A + 1.0f) - (A - 1.0f) * c - twoSqrtA)) / a0;
            a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * c)) / a0;
            a2 = ((A + 1.0f) + (A - 1.0f) * c - twoSqrtA) / a0;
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

        inline void processStereo(float& l, float& r) noexcept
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

        inline void pushAndRead(float inL, float inR, int delayL, int delayR, float& outL, float& outR) noexcept
        {
            if (bufL.empty()) { outL = inL; outR = inR; return; }
            bufL[static_cast<size_t>(writePos)] = inL;
            bufR[static_cast<size_t>(writePos)] = inR;
            outL = bufL[static_cast<size_t>((writePos - delayL) & mask)];
            outR = bufR[static_cast<size_t>((writePos - delayR) & mask)];
            writePos = (writePos + 1) & mask;
        }
    };

    struct LightReverb
    {
        struct Comb
        {
            std::vector<float> buf;
            int idx = 0;
            float filterStore = 0.0f;
            void init(int len) { buf.assign(static_cast<size_t>(std::max(16, len)), 0.0f); idx = 0; filterStore = 0.0f; }
            void clear() { std::fill(buf.begin(), buf.end(), 0.0f); filterStore = 0.0f; }
            inline float process(float in, float fb, float damp) noexcept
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
            inline float process(float in) noexcept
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

        inline void processStereo(float inL, float inR, float size, float damp, float preDelayMs, float stereoSpread, float& outL, float& outR) noexcept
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

    // Full 6-Band Parametric Equalizer Settings (Synced with Quick LOW / MID / HIGH on GLOBAL)
    struct MasterEqualizerSettings
    {
        bool enabled = true;

        float hpCutoffHz = 24.0f;   // 20..2000 Hz
        int hpPole = 0;             // 0=1-pole, 1=2-pole, 2=4-pole
        float hpRes = 0.707f;

        float lowFreqHz = 90.0f;
        bool lowIsPeak = false;     // false=Low Shelf, true=Peak
        float lowGainDb = 0.0f;     // -12..+12 dB

        float lowMidFreqHz = 480.0f;
        float lowMidQ = 1.1f;
        float lowMidGainDb = 0.0f;  // -12..+12 dB

        float highMidFreqHz = 2400.0f;
        float highMidQ = 1.2f;
        float highMidGainDb = 0.0f; // -12..+12 dB

        float highFreqHz = 6500.0f;
        bool highIsPeak = false;    // false=High Shelf, true=Peak
        float highGainDb = 0.0f;    // -12..+12 dB

        float lpCutoffHz = 19500.0f;// 1200..20000 Hz
        int lpPole = 0;             // 0=1-pole, 1=2-pole, 2=4-pole
        float lpRes = 0.707f;

        float outputGain = 1.0f;    // 0.0..2.0
    };

    struct DrumSlot
    {
        juce::String sampleId;
        juce::String sampleName { "EMPTY" };
        int categoryIndex = 0;
        juce::String categoryTag { "-" };
        bool locked = false; // Slot Lock (stays untouched when Dice is rolled!)
        bool mute = false;
        bool solo = false;
        float volume = 0.85f;
        float pan = 0.0f;
        float tuneSemi = 0.0f;
        std::shared_ptr<const SampleBufferData> cachedAudio;
    };

    // Dual Group Filter Modes (Exact match to user's photos!)
    // Low Filter:  0=HP 1-pole, 1=HP 2-pole, 2=HP 4-pole, 3=Low Shelf
    // High Filter: 0=LP 1-pole, 1=LP 2-pole, 2=LP 4-pole, 3=High Shelf
    struct DrumGroup
    {
        std::array<DrumSlot, kNumSlotsPerGroup> slots;
        bool unloadedFromRam = false; // Controlled by Mini-Piano Load/Unload panel!
        bool mute = false;
        bool solo = false;

        // Dual FILTER / SHELF
        bool lowFilterOn = false;
        int lowFilterMode = 0;       // 0..3
        float lowFilterFreq = 120.0f;
        float lowFilterGainRes = 0.0f; // -12..+12 dB for Shelf, or mapped to Res for HP

        bool highFilterOn = false;
        int highFilterMode = 1;      // 0..3
        float highFilterFreq = 12000.0f;
        float highFilterGainRes = 0.0f;

        // Envelope
        bool envOn = false;
        float attackMs = 0.5f;
        float releaseMs = 650.0f;

        // Big 3
        float groupPitch = 0.0f;
        bool unityOn = true;
        float unity = 0.78f;
        float groupVolume = 0.85f;

        // Per-Group Mic Offsets
        float micClose = 1.0f;
        float micMid = 0.90f;
        float micFar = 0.75f;
        float micRoom = 0.65f;

        // Group Creator Settings (with 4 individual Dice + 1 Master Dice!)
        int createNumInstruments = 4;
        int createUseIndex = 0;      // Index into dynamic UseFilterChoice list
        int createPitchIdx = 5;      // Index into getPitchRandSpecs() (default +/- 5)
        int createPanMode = 0;       // 0..7 (8 exact Panning modes)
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
        FastBiquad grpLow1, grpLow2;
        FastBiquad grpHigh1, grpHigh2;
        bool useGrpLow = false;
        bool useGrpLow2 = false;
        bool useGrpHigh = false;
        bool useGrpHigh2 = false;

        uint64_t ageOrder = 0;
    };
}
