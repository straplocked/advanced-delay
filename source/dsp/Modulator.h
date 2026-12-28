/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <cmath>

/** Slow movement for the echo time and the filter, a different one per channel. */
class Modulator
{
public:
    void prepare (double newSampleRate) { sampleRate = newSampleRate; reset(); }

    void reset()
    {
        phase = 0.0;
        random.setSeed (7);
        for (auto& c : channels)
            c = { random.nextFloat() * 2.0f - 1.0f, random.nextFloat() * 2.0f - 1.0f };
        value = { 0.0f, 0.0f };
    }

    void advance (float hz, bool drift)
    {
        phase += hz / sampleRate;
        if (phase >= 1.0)
        {
            phase -= 1.0;
            for (auto& c : channels)
                c = { c.to, random.nextFloat() * 2.0f - 1.0f };
        }
        driftMix += ((drift ? 1.0f : 0.0f) - driftMix) * 0.001f;

        const auto angle = (float) (juce::MathConstants<double>::twoPi * phase);
        const float sine = std::sin (angle), cosine = std::cos (angle);
        const float ease = 0.5f - 0.5f * std::cos (0.5f * angle);
        for (size_t i = 0; i < 2; ++i)
        {
            const float wander = channels[i].from + ease * (channels[i].to - channels[i].from);
            const float wave = i == 0 ? sine : cosine;          // a quarter turn apart
            value[i] = wave + driftMix * (wander - wave);
        }
    }

    /** -1 to 1 */
    float get (int channel) const { return value[(size_t) channel]; }

private:
    struct Channel { float from = 0.0f, to = 0.0f; };
    double sampleRate = 48000.0, phase = 0.0;
    float driftMix = 0.0f;
    juce::Random random { 7 };
    std::array<Channel, 2> channels;
    std::array<float, 2> value { 0.0f, 0.0f };
};
