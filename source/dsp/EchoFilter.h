/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

/** Low cut and high cut (12 dB/oct) with resonance, for two channels. */
class EchoFilter
{
public:
    void prepare (double newSampleRate) 
    {
        sampleRate = newSampleRate;
        mixStep = (float) (1.0 / (0.005 * sampleRate));
        reset();
    }

    void reset() { states = {}; fresh = true; }

    /** Both cuts fade out over the last bit of their range, where they are off.
        `resonance` 0 to 1. */
    void set (float lowCutHz, float highCutHz, float resonance)
    {
        const double q = 0.7071 * std::pow (7.0, (double) resonance);
        lowMix = juce::jlimit (0.0f, 1.0f, (lowCutHz - 20.0f) / 5.0f);
        highMix = juce::jlimit (0.0f, 1.0f, (20000.0f - highCutHz) / 2000.0f);
        low.set (lowCutHz, q, sampleRate);
        high.set (highCutHz, q, sampleRate);

        if (fresh)
            for (auto& c : states)
            {
                c.lowMix = lowMix;
                c.highMix = highMix;
            }
        fresh = false;

        const double peak = q > 0.7072 ? q / std::sqrt (1.0 - 1.0 / (4.0 * q * q)) : 1.0;
        loudest = (float) ((1.0 + lowMix * (peak - 1.0)) * (1.0 + highMix * (peak - 1.0)));
    }

    /** Gain at the resonances. The feedback is turned down by this much, so a
        resonance rings on but never builds up by itself. */
    float getLoudestGain() const { return loudest; }

    float process (int channel, float x)
    {
        auto& c = states[(size_t) channel];
        auto& s = c.sections;
        // The filters come and go within 5 ms
        c.lowMix += juce::jlimit (-mixStep, mixStep, lowMix - c.lowMix);
        c.highMix += juce::jlimit (-mixStep, mixStep, highMix - c.highMix);
        if (c.lowMix > 0.0f)
        {
            float lp, hp;
            low.run (s[0], x, lp, hp);
            x += c.lowMix * (hp - x);
        }
        else
        {
            s[0] = {};              // comes in without a step
        }
        if (c.highMix > 0.0f)
        {
            float lp, hp;
            high.run (s[1], x, lp, hp);
            x += c.highMix * (lp - x);
        }
        else
        {
            s[1] = { 0.0f, x };     // follows the signal, for the same reason
        }
        return x;
    }

    struct State { float a = 0.0f, b = 0.0f; };

    /** State variable filter (trapezoidal), stable while it moves. */
    struct Section
    {
        void set (double hz, double q, double rate)
        {
            const double g = std::tan (juce::MathConstants<double>::pi * juce::jlimit (10.0, 0.45 * rate, hz) / rate);
            k = (float) (1.0 / q);
            a1 = (float) (1.0 / (1.0 + g * (g + 1.0 / q)));
            a2 = (float) g * a1;
            a3 = (float) g * a2;
        }

        void run (State& s, float x, float& lowPass, float& highPass) const
        {
            const float v3 = x - s.b;
            const float v1 = a1 * s.a + a2 * v3;
            const float v2 = s.b + a2 * s.a + a3 * v3;
            s.a = 2.0f * v1 - s.a;
            s.b = 2.0f * v2 - s.b;
            lowPass = v2;
            highPass = x - k * v1 - v2;
        }

        float k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    };

private:
    double sampleRate = 48000.0;
    Section low, high;
    float lowMix = 0.0f, highMix = 0.0f, loudest = 1.0f;

    struct Channel
    {
        std::array<State, 2> sections {};
        float lowMix = 0.0f, highMix = 0.0f;
    };
    std::array<Channel, 2> states {};
    float mixStep = 0.004f;
    bool fresh = true;
};
