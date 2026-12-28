/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>

enum class DriveType { Tape = 0, Tube, Grit, Fold, LoFi };

/** The curves. All have slope 1 at 0, so quiet echoes pass at their own level. */
namespace DriveCurve
{
    inline float shape (DriveType type, float x)
    {
        switch (type)
        {
            case DriveType::Tape: return std::tanh (x);
            case DriveType::Tube: return x > 0.0f ? std::tanh (x) : 2.0f * std::tanh (0.5f * x);     // even harmonics
            case DriveType::Grit: { const float s = x * x; return x / std::sqrt (std::sqrt (1.0f + s * s)); }
            case DriveType::Fold: return std::sin (x);
            case DriveType::LoFi: break;
        }
        return x;
    }

    /** `drive` 0 to 1 */
    inline float inputGain (DriveType type, float drive)
    {
        if (type == DriveType::LoFi)
            return 1.0f;
        return juce::Decibels::decibelsToGain (drive * (type == DriveType::Fold ? 22.0f : 30.0f), -200.0f);
    }

    /** Brings the driven echo back to about the level it had. */
    inline float makeUp (float inputGain)
    {
        const float level = 0.3f * inputGain;       // peaks of a usual track
        const float reference = 0.3f;
        return std::pow ((1.0f + level * level) / (1.0f + reference * reference), 0.4f);
    }
}

/**
 * Saturation for one channel inside the feedback loop, at twice the sample
 * rate. The signal always leaves kLatency samples late, driven or not; the
 * delay reads that much earlier.
 */
class DriveStage
{
public:
    static constexpr int kLatency = 23;

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        designHalfband();
        toneCoefficient = onePole (3000.0, 2.0 * sampleRate);
        dcCoefficient = onePole (8.0, sampleRate);
        reset();
    }

    void reset()
    {
        dry.fill (0.0f);
        up.fill (0.0f);
        downEven.fill (0.0f);
        downOdd.fill (0.0f);
        index = 0;
        preTone = postTone = dc = held = 0.0f;
        holdPhase = 1.0f;
        idle = true;
    }

    /** `amount`: 0 = clean, 1 = driven. `crush`: strength of Lo-Fi, 0 to 1. */
    float process (float x, DriveType type, float amount, float gain, float crush)
    {
        index = (index + kTaps - 1) % kTaps;
        push (dry, x);
        push (up, x);
        const float clean = dry[(size_t) (index + kLatency)];

        if (amount <= 0.0f)
        {
            idle = true;
            return clean;
        }
        if (idle)
        {
            downEven.fill (0.0f);
            downOdd.fill (0.0f);
            preTone = postTone = dc = 0.0f;
            idle = false;
        }

        float driven;
        if (type == DriveType::LoFi)
        {
            // Aliasing and steps are the point here
            holdPhase += std::pow (8.0f, -crush) * (float) (24000.0 / sampleRate);
            if (holdPhase >= 1.0f)
            {
                holdPhase -= std::floor (holdPhase);
                const float steps = std::exp2 (11.0f - 7.0f * crush);
                held = std::round (clean * steps) / steps;
            }
            driven = held;
        }
        else
        {
            float even = 0.0f;
            for (int k = 0; k < kTaps; ++k)
                even += taps[(size_t) k] * up[(size_t) (index + k)];
            push (downEven, saturate (type, even, gain));
            push (downOdd, saturate (type, up[(size_t) (index + 11)], gain));

            float sum = downOdd[(size_t) (index + 12)];
            for (int k = 0; k < kTaps; ++k)
                sum += taps[(size_t) k] * downEven[(size_t) (index + k)];
            driven = 0.5f * sum;

            dc += dcCoefficient * (driven - dc);        // the tube curve is lopsided
            driven -= dc;
        }
        return clean + amount * (driven - clean);
    }

private:
    static constexpr int kTaps = 24;                    // of each half of a 47 tap filter
    using History = std::array<float, 2 * kTaps>;       // every value twice, so that reading never wraps

    static float onePole (double hz, double rate) { return (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * hz / rate)); }

    // Newest value at `index`; older ones after it
    void push (History& h, float x)
    {
        h[(size_t) index] = x;
        h[(size_t) (index + kTaps)] = x;
    }

    float saturate (DriveType type, float x, float gain)
    {
        if (type != DriveType::Tape)
            return DriveCurve::shape (type, gain * x) / gain;

        // Tape gives in sooner at high frequencies: lift them before the curve
        // and lower them by the same amount after it.
        constexpr float lift = 1.5f;
        const float k = lift * (1.0f - toneCoefficient);
        const float lifted = x + k * (x - preTone);
        preTone += toneCoefficient * (x - preTone);
        const float bent = std::tanh (gain * lifted) / gain;
        const float y = (bent + k * postTone) / (1.0f + k);
        postTone += toneCoefficient * (y - postTone);
        return y;
    }

    void designHalfband()
    {
        // Windowed sinc; every second tap but the middle one is 0
        double sum = 0.0;
        for (int k = 0; k < kTaps; ++k)
        {
            const double t = 2.0 * k - 23.0;
            const double x = juce::MathConstants<double>::halfPi * t;
            const double window = juce::dsp::SpecialFunctions::besselI0 (6.0 * std::sqrt (std::max (0.0, 1.0 - t * t / (24.0 * 24.0))));
            taps[(size_t) k] = (float) (std::sin (x) / x * window);
            sum += taps[(size_t) k];
        }
        for (auto& t : taps)
            t = (float) (t / sum);
    }

    double sampleRate = 48000.0;
    std::array<float, kTaps> taps {};
    History dry {}, up {}, downEven {}, downOdd {};
    int index = 0;
    float toneCoefficient = 0.1f, dcCoefficient = 0.001f;
    float preTone = 0.0f, postTone = 0.0f, dc = 0.0f;
    float held = 0.0f, holdPhase = 1.0f;
    bool idle = true;
};
