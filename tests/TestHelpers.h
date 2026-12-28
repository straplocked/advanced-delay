/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <pfs_test/Host.h>
#include "PluginProcessor.h"
#include "parameters/ParameterIDs.h"

namespace TestHelpers
{
    using Buffer = juce::AudioBuffer<float>;
    constexpr double kRate = 48000.0;

    /** A transport the test can move. */
    struct Transport : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setIsPlaying (playing);
            info.setPpqPosition (beat);
            return info;
        }
        double bpm = 120.0, beat = 0.0;
        bool playing = true;
    };

    using Settings = std::vector<std::pair<const char*, float>>;

    /** The plugin in a host, with only echoes to hear and no colour. */
    struct Rig
    {
        explicit Rig (const Settings& settings = {}, double rate = kRate) : host (std::make_unique<AdvancedDelayProcessor>()), sampleRate (rate)
        {
            host.proc->setPlayHead (&transport);
            set (ParamIDs::kMix, 100.0f);
            for (const auto& [id, value] : settings)
                set (id, value);
            host.prepare (rate, 256);
        }
        ~Rig() { host.proc->setPlayHead (nullptr); }

        void set (const char* id, float value) { pfs::test::setParam (*host.proc, id, value); }
        AdvancedDelayProcessor& processor() { return static_cast<AdvancedDelayProcessor&> (*host.proc); }
        TailPlayer& tail() { return processor().getDelayEngine().getTail(); }

        /** Plays on from where the last call ended. */
        Buffer run (const Buffer& in, const std::function<void (int block)>& before = {})
        {
            return host.run (in, {}, [&] (int block)
            {
                if (before)
                    before (block);
                transport.beat = (double) position / sampleRate * transport.bpm / 60.0;
                position += 256;
            });
        }
        Buffer runSilence (double seconds)
        {
            Buffer quiet (2, (int) (seconds * sampleRate));
            quiet.clear();
            return run (quiet);
        }

        Transport transport;
        pfs::test::Host host;
        double sampleRate;
        juce::int64 position = 0;
    };

    inline Buffer silence (double seconds, double rate = kRate)
    {
        Buffer b (2, (int) (seconds * rate));
        b.clear();
        return b;
    }

    inline Buffer impulse (double seconds, int at = 0, float left = 0.5f, float right = 0.5f, double rate = kRate)
    {
        auto b = silence (seconds, rate);
        b.setSample (0, at, left);
        b.setSample (1, at, right);
        return b;
    }

    inline Buffer sine (double seconds, double hz, float level, double rate = kRate)
    {
        Buffer b (2, (int) (seconds * rate));
        for (int i = 0; i < b.getNumSamples(); ++i)
            for (int ch = 0; ch < 2; ++ch)
                b.setSample (ch, i, level * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / rate));
        return b;
    }

    /** Never repeats, so every position can be recognised. */
    inline Buffer noise (double seconds, float level, int seed = 1, double rate = kRate)
    {
        Buffer b (2, (int) (seconds * rate));
        juce::Random random (seed);
        for (int ch = 0; ch < 2; ++ch)
        {
            float low = 0.0f;
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                low += 0.2f * (random.nextFloat() * 2.0f - 1.0f - low);
                b.setSample (ch, i, level * low);
            }
        }
        return b;
    }

    inline double levelDb (const Buffer& b, double from, double seconds, int ch = 0, double rate = kRate)
    {
        return pfs::test::toDb (b.getRMSLevel (ch, (int) (from * rate), (int) (seconds * rate)));
    }

    /** Strength of one frequency, in dB of its peak level. */
    inline double toneDb (const Buffer& b, double hz, double from, double seconds, int ch = 0, double rate = kRate)
    {
        const int start = (int) (from * rate), n = (int) (seconds * rate);
        double re = 0.0, im = 0.0, sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double window = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n);
            const double w = juce::MathConstants<double>::twoPi * hz * i / rate;
            re += window * b.getSample (ch, start + i) * std::cos (w);
            im += window * b.getSample (ch, start + i) * std::sin (w);
            sum += window;
        }
        return pfs::test::toDb (2.0 * std::hypot (re, im) / sum);
    }

    /** Correlation of a[from...] with b[fromB...], read in direction `step`. */
    inline double similarity (const Buffer& a, int from, const Buffer& b, int fromB, int step, int n, int ch = 0)
    {
        double ab = 0.0, aa = 1.0e-20, bb = 1.0e-20;
        for (int i = 0; i < n; ++i)
        {
            const double x = a.getSample (ch, from + i), y = b.getSample (ch, fromB + step * i);
            ab += x * y;
            aa += x * x;
            bb += y * y;
        }
        return ab / std::sqrt (aa * bb);
    }
}
