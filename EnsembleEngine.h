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
    static constexpr int kNumGroups = 12;
    static constexpr int kNumSlotsPerGroup = 10;
    static constexpr int kMaxVoices = 64; // Low-CPU cap with clean voice stealing

    enum class SizeCategory : int
    {
        Big = 0,
        Medium = 1,
        Small = 2,
        High = 3,
        Any = 4
    };

    enum class PackType : int
    {
        All = 0,
        Taiko = 1,
        World = 2,
        Drama = 3,
        Folk = 4
    };

    inline juce::String sizeToShortString(SizeCategory c)
    {
        switch (c)
        {
            case SizeCategory::Big:    return "BIG";
            case SizeCategory::Medium: return "MED";
            case SizeCategory::Small:  return "SML";
            case SizeCategory::High:   return "HI";
            default:                   return "ANY";
        }
    }

    inline juce::String packToString(PackType p)
    {
        switch (p)
        {
            case PackType::All:   return "ALL";
            case PackType::Taiko: return "TAIKO";
            case PackType::World: return "WORLD";
            case PackType::Drama: return "DRAMA";
            case PackType::Folk:  return "FOLK";
            default:              return "ALL";
        }
    }

    // Group MIDI Pair Definitions (In Session Audio style Left/Right hand pairs)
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

    inline const std::array<GroupKeyPair, kNumGroups>& getGroupKeyPairs()
    {
        static const std::array<GroupKeyPair, kNumGroups> pairs = {{
            { 36, 38, "C1 & D1",   "BIG 1",      SizeCategory::Big,    0xFFD9534F, false },
            { 40, 41, "E1 & F1",   "BIG 2",      SizeCategory::Big,    0xFFE67E22, false },
            { 43, 45, "G1 & A1",   "MED 1",      SizeCategory::Medium, 0xFFF1C40F, false },
            { 47, 48, "B1 & C2",   "MED 2",      SizeCategory::Medium, 0xFF8BC34A, false },
            { 50, 52, "D2 & E2",   "MED 3",      SizeCategory::Medium, 0xFF26A69A, false },
            { 53, 55, "F2 & G2",   "SMALL 1",    SizeCategory::Small,  0xFF29B6F6, false },
            { 57, 59, "A2 & B2",   "SMALL 2",    SizeCategory::Small,  0xFF5C6BC0, false },
            { 60, 62, "C3 & D3",   "HIGH 1",     SizeCategory::High,   0xFFAB47BC, false },
            { 37, 39, "C#1 & D#1", "LOW RIM",    SizeCategory::Medium, 0xFFEC407A, true  },
            { 42, 44, "F#1 & G#1", "STICK/CLAP", SizeCategory::Small,  0xFFFF7043, true  },
            { 46, 49, "A#1 & C#2", "SMALL CUT",  SizeCategory::Small,  0xFF26C6DA, true  },
            { 51, 54, "D#2 & F#2", "HIGH METAL", SizeCategory::High,   0xFF9575CD, true  }
        }};
        return pairs;
    }

    struct SampleEntry
    {
        juce::String id;          // Unique key (file path or "BUILTIN:...")
        juce::String displayName;
        juce::File file;
        PackType pack = PackType::All;
        SizeCategory size = SizeCategory::Medium;
        bool isBuiltIn = false;
        int builtInVariant = 0;
    };

    // Decoded audio in RAM (shared_ptr for thread-safe lock-free audio access & lazy unloading)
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

    // Generate compact, punchy procedural one-shots so user can test immediately before loading WAVs
    inline std::shared_ptr<SampleBufferData> generateBuiltInOneShot(const SampleEntry& entry, double sr = 44100.0)
    {
        auto data = std::make_shared<SampleBufferData>();
        data->id = entry.id;
        data->sampleRate = sr;

        int numSamples = static_cast<int>(sr * 0.55);
        if (entry.size == SizeCategory::Big) numSamples = static_cast<int>(sr * 0.85);
        else if (entry.size == SizeCategory::High) numSamples = static_cast<int>(sr * 0.25);

        data->buffer.setSize(2, numSamples);
        data->buffer.clear();

        auto* L = data->buffer.getWritePointer(0);
        auto* R = data->buffer.getWritePointer(1);

        uint32_t rng = static_cast<uint32_t>(entry.builtInVariant * 2654435761u + static_cast<int>(entry.size) * 1013904223u + 17u);
        auto nextNoise = [&rng]() -> float {
            rng = rng * 1664525u + 1013904223u;
            return (static_cast<float>(rng & 0xFFFF) / 32768.0f) - 1.0f;
        };

        const float variantRatio = 0.88f + 0.06f * static_cast<float>(entry.builtInVariant % 5);
        float phase = 0.0f;
        float phase2 = 0.0f;
        float lpStateL = 0.0f, lpStateR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(sr);
            float sL = 0.0f, sR = 0.0f;

            if (entry.size == SizeCategory::Big)
            {
                // Deep Taiko / Dhol Bass
                float baseF = 58.0f * variantRatio;
                float pitchEnv = std::exp(-t * 28.0f);
                float freq = baseF + 95.0f * pitchEnv;
                phase += 2.0f * juce::MathConstants<float>::pi * freq / static_cast<float>(sr);
                phase2 += 2.0f * juce::MathConstants<float>::pi * (freq * 1.52f) / static_cast<float>(sr);
                float body = std::sin(phase) * std::exp(-t * 4.2f) + 0.28f * std::sin(phase2) * std::exp(-t * 9.0f);
                float slap = nextNoise() * std::exp(-t * 55.0f) * 0.45f;
                lpStateL += 0.25f * (slap - lpStateL);
                lpStateR += 0.23f * (nextNoise() * std::exp(-t * 55.0f) * 0.45f - lpStateR);
                sL = std::tanh((body + lpStateL) * 1.45f) * 0.88f;
                sR = std::tanh((body + lpStateR) * 1.45f) * 0.88f;
            }
            else if (entry.size == SizeCategory::Medium)
            {
                // Darbuka / Tom / Cajon / Djembe
                float baseF = 115.0f * variantRatio;
                float pitchEnv = std::exp(-t * 36.0f);
                float freq = baseF + 140.0f * pitchEnv;
                phase += 2.0f * juce::MathConstants<float>::pi * freq / static_cast<float>(sr);
                phase2 += 2.0f * juce::MathConstants<float>::pi * (freq * 2.13f) / static_cast<float>(sr);
                float body = std::sin(phase) * std::exp(-t * 7.8f) + 0.35f * std::sin(phase2) * std::exp(-t * 16.0f);
                float clickL = nextNoise() * std::exp(-t * 75.0f) * 0.50f;
                float clickR = nextNoise() * std::exp(-t * 75.0f) * 0.50f;
                sL = std::tanh((body + clickL) * 1.35f) * 0.82f;
                sR = std::tanh((body + clickR) * 1.35f) * 0.82f;
            }
            else if (entry.size == SizeCategory::Small)
            {
                // Crisp Snare / Rim / Folk Cut / Plate
                float baseF = 240.0f * variantRatio;
                float freq = baseF + 180.0f * std::exp(-t * 55.0f);
                phase += 2.0f * juce::MathConstants<float>::pi * freq / static_cast<float>(sr);
                float tone = std::sin(phase) * std::exp(-t * 18.0f) * 0.55f;
                float snapL = nextNoise() * std::exp(-t * 22.0f) * 0.68f;
                float snapR = nextNoise() * std::exp(-t * 22.0f) * 0.68f;
                sL = std::tanh((tone + snapL) * 1.3f) * 0.78f;
                sR = std::tanh((tone + snapR) * 1.3f) * 0.78f;
            }
            else
            {
                // High / Shaker / Hi-Hat / Metal
                float env = std::exp(-t * (26.0f + 8.0f * (entry.builtInVariant % 3)));
                float nL = nextNoise();
                float nR = nextNoise();
                // Simple highpass diff for crisp shimmer
                float hpL = nL - lpStateL; lpStateL = nL * 0.65f + lpStateL * 0.35f;
                float hpR = nR - lpStateR; lpStateR = nR * 0.65f + lpStateR * 0.35f;
                phase += 2.0f * juce::MathConstants<float>::pi * (3800.0f * variantRatio) / static_cast<float>(sr);
                float metal = std::sin(phase) * 0.12f * std::exp(-t * 35.0f);
                sL = (hpL * 0.55f + metal) * env * 0.72f;
                sR = (hpR * 0.55f + metal) * env * 0.72f;
            }

            // Tiny fade-out at tail end to prevent clicks
            if (i > numSamples - 64)
            {
                float fade = static_cast<float>(numSamples - i) / 64.0f;
                sL *= fade;
                sR *= fade;
            }
            L[i] = sL;
            R[i] = sR;
        }
        return data;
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
            freq = juce::jlimit(60.0f, sr * 0.45f, freq);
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

    // Compact stereo delay line for Fake MID/FAR/ROOM mic buses & Pre-Delay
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

    // Ultra-Low-CPU Algorithmic Stage/Room Reverb (4 Comb + 2 Allpass per channel)
    struct LightReverb
    {
        struct Comb
        {
            std::vector<float> buf;
            int idx = 0;
            float filterStore = 0.0f;

            void init(int len)
            {
                buf.assign(static_cast<size_t>(std::max(16, len)), 0.0f);
                idx = 0;
                filterStore = 0.0f;
            }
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
            void init(int len)
            {
                buf.assign(static_cast<size_t>(std::max(16, len)), 0.0f);
                idx = 0;
            }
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
            preDelay.prepare(static_cast<int>(sr * 0.25));
        }

        void clear()
        {
            for (int i = 0; i < 4; ++i) { combL[i].clear(); combR[i].clear(); }
            for (int i = 0; i < 2; ++i) { apL[i].clear(); apR[i].clear(); }
            preDelay.clear();
        }

        inline void processStereo(float inL, float inR, float size, float damp, float preDelayMs, float& outL, float& outR)
        {
            int pdSamp = juce::jlimit(1, static_cast<int>(sampleRate * 0.20), static_cast<int>(preDelayMs * 0.001 * sampleRate));
            float pdL = 0.0f, pdR = 0.0f;
            preDelay.pushAndRead(inL, inR, pdSamp, pdSamp, pdL, pdR);

            const float monoIn = (pdL + pdR) * 0.35f;
            const float fb = juce::jlimit(0.35f, 0.93f, 0.45f + size * 0.47f);
            const float d = juce::jlimit(0.05f, 0.85f, damp);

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
            outL = sumL * 0.35f;
            outR = sumR * 0.35f;
        }
    };

    // Per-Slot Data (10 slots inside each of the 12 Groups)
    struct DrumSlot
    {
        juce::String sampleId;
        juce::String sampleName { "EMPTY" };
        SizeCategory size = SizeCategory::Medium;
        bool mute = false;
        bool solo = false;
        float volume = 0.85f;   // 0..1
        float pan = 0.0f;       // -1..+1
        float tuneSemi = 0.0f;  // -12..+12 semitones
        std::shared_ptr<const SampleBufferData> cachedAudio;
    };

    // Per-Group Data (12 playable groups)
    struct DrumGroup
    {
        std::array<DrumSlot, kNumSlotsPerGroup> slots;
        bool mute = false;
        bool solo = false;

        // Filter / Shelf & Envelope
        bool filterOn = false;
        float cutoffHz = 14000.0f;
        float resonance = 0.75f;
        float shelfGainDb = 0.0f;

        bool envOn = false;
        float attackMs = 0.5f;
        float releaseMs = 650.0f;

        // Big 3 Knobs
        float groupPitch = 0.0f;  // -12..+12
        float unity = 0.78f;      // 1.0 = tight, 0.0 = wide human ensemble flam
        float groupVolume = 0.85f;

        // Per-Group Virtual Mic Volume Offset (0..1.5, default 1.0)
        float micClose = 1.0f;
        float micMid = 0.90f;
        float micFar = 0.75f;
        float micRoom = 0.65f;

        // Group Creator Dice Settings
        int createNumInstruments = 4;
        int createSizeFilter = 0; // 0=Auto, 1=Big, 2=Med, 3=Small, 4=High, 5=Mixed
        int createRandomPitch = 4; // 0..12
        int createPanMode = 0;     // 0=Even Spread, 1=Center Focus, 2=Wide Stereo, 3=Random
    };

    // Single-Hit Realism Calibration (Editable in SOURCE page)
    struct RealismSettings
    {
        float fakeRRPitchCents = 8.0f;    // +- cents per hit
        float fakeRRToneAmount = 0.55f;   // 0..1 micro-EQ shift
        float humanizeMs = 6.0f;          // random front/back timing jitter
        float randomVolDb = 1.8f;         // +- dB random volume
        float startOffsetMs = 1.8f;       // subtle transient start offset
        float velToTone = 0.65f;          // soft hit low-pass darkening
        bool useBuiltInFallback = true;
    };

    // Active Voice for Sample Playback
    struct Voice
    {
        bool active = false;
        int groupIndex = 0;
        std::shared_ptr<const SampleBufferData> sample;
        double readPos = 0.0;
        double pitchRatio = 1.0;
        int delaySamplesRemaining = 0; // For UNITY flam & humanize front/back!

        float gainL = 1.0f;
        float gainR = 1.0f;
        float micCloseSend = 1.0f;
        float micMidSend = 0.8f;
        float micFarSend = 0.6f;
        float micRoomSend = 0.5f;

        // Envelope
        float envLevel = 1.0f;
        float attackInc = 1.0f;
        float releaseDecay = 1.0f;
        int sampleAge = 0;
        int attackSamples = 0;
        int releaseStartSample = 0;

        // Per-hit Anti-Machine-Gun Fake RR & Velocity Tone Filters
        FastBiquad toneLP;
        FastBiquad rrBell;
        FastBiquad groupShelf;
        bool useGroupShelf = false;

        uint64_t ageOrder = 0;
    };
}
