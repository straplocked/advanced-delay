/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>
#include "Interpolation.h"

/** One channel of delay memory. */
class EchoMemory
{
public:
    void prepare (int minimumSize)
    {
        const int size = juce::nextPowerOfTwo (minimumSize + 8);
        data.assign ((size_t) size, 0.0f);
        mask = size - 1;
        position = 0;
    }

    void clear() { std::fill (data.begin(), data.end(), 0.0f); }

    void write (float x)
    {
        data[(size_t) position] = x;
        position = (position + 1) & mask;
    }

    /** The sample written `delay` writes ago (1 = the newest). Whole numbers are exact. */
    float read (double delay) const
    {
        delay = juce::jlimit (1.0, (double) mask - 4.0, delay);
        const int whole = (int) delay;
        const float fraction = (float) (delay - whole);
        if (fraction == 0.0f)
            return at (whole);
        return interpolate (at (whole > 1 ? whole - 1 : 1), at (whole), at (whole + 1), at (whole + 2), fraction);
    }

private:
    float at (int delay) const { return data[(size_t) ((position - delay) & mask)]; }

    std::vector<float> data;
    int mask = 0, position = 0;
};

/**
 * Reads the echo of one channel: forwards or backwards, at any pitch, and moves
 * to a new time by gliding (tape) or fading.
 */
class EchoReader
{
public:
    /** Longest distance the reader looks back, in echo times: backwards an octave up. */
    static constexpr double kReach = 3.3;

    struct Settings
    {
        double delay = 1000.0;      // samples to look back for a forward echo
        double chunk = 1000.0;      // length of a backward piece
        bool tape = true, reverse = false;
        double ratio = 1.0;         // pitch
    };

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        fadeStep = (float) (1.0 / (0.03 * sampleRate));
        reset();
    }

    void reset()
    {
        started = false;
        fade = -1.0f;
        speed = 0.0;
        grain = 0.0;
        pitchMix = reverseMix = 0.0f;
        clock = 0.0;
        for (auto& v : voices)
            v = {};
    }

    void set (const Settings& s)
    {
        settings = s;
        if (! started)
        {
            started = true;
            current = s.delay;
            pitchMix = isShifting() ? 1.0f : 0.0f;
            reverseMix = s.reverse ? 1.0f : 0.0f;
            if (s.reverse)
                startVoice (0.0);
        }
    }

    /** Puts the backward pieces on the beat. `phase`: samples since the last grid line. */
    void alignReverse (double phase)
    {
        if (reverseMix <= 0.0f)
            return;
        double error = std::abs (phase - clock);
        error = std::min (error, settings.chunk - error);
        if (error > 0.003 * sampleRate && sinceStart > fadeLength())
        {
            clock = phase;
            startVoice (phase);
        }
    }

    /** `wobble` is added to every reading distance. */
    float next (const EchoMemory& memory, double wobble)
    {
        moveTime();
        pitchMix = approach (pitchMix, isShifting());
        if (pitchMix > 0.0f)
        {
            grain += (1.0 - settings.ratio) / grainLength (current);
            grain -= std::floor (grain);
        }

        const bool wasReversing = reverseMix > 0.0f;
        reverseMix = approach (reverseMix, settings.reverse);
        if (! wasReversing && reverseMix > 0.0f)
        {
            clock = 0.0;
            startVoice (0.0);
        }

        float out = 0.0f;
        if (reverseMix < 1.0f)
        {
            float forward = readForward (memory, current, wobble);
            if (fade >= 0.0f)
                forward += fade * (readForward (memory, upcoming, wobble) - forward);
            out = forward;
        }
        if (reverseMix > 0.0f)
            out += reverseMix * (readBackward (memory, wobble) - out);
        return out;
    }

    double getCurrentDelay() const { return current; }

private:
    struct Voice { double phase = 0.0; float level = 0.0f; bool on = false; };

    bool isShifting() const { return std::abs (settings.ratio - 1.0) > 1.0e-4; }

    float approach (float value, bool up) const
    {
        return up ? std::min (1.0f, value + fadeStep) : std::max (0.0f, value - fadeStep);
    }

    void moveTime()
    {
        if (fade >= 0.0f)       // a fade that began is finished first
        {
            fade += fadeStep;
            if (fade >= 1.0f)
            {
                current = upcoming;
                fade = -1.0f;
            }
            return;
        }
        if (current == settings.delay)
        {
            speed = 0.0;
            return;
        }
        if (! settings.tape)
        {
            upcoming = settings.delay;
            fade = 0.0f;
            speed = 0.0;
            return;
        }
        // The tape runs at most twice as fast and never slower than half
        const double distance = settings.delay - current;
        const double wanted = juce::jlimit (-1.0, 0.5, distance / (0.08 * sampleRate));
        speed += (wanted - speed) / (0.008 * sampleRate);
        current += speed;
        if (std::abs (distance) < 0.01 && std::abs (speed) < 0.001)
            current = settings.delay;
    }

    double grainLength (double delay) const { return juce::jlimit (32.0, 0.08 * sampleRate, 1.6 * delay); }

    float readForward (const EchoMemory& memory, double delay, double wobble) const
    {
        if (pitchMix <= 0.0f)
            return memory.read (delay + wobble);

        // Two heads that move at the new speed, half a grain apart
        const double length = grainLength (delay);
        const double other = grain < 0.5 ? grain + 0.5 : grain - 0.5;
        const double s = std::sin (juce::MathConstants<double>::pi * grain);
        const float weight = (float) (s * s);
        const float shifted = weight * memory.read (delay + wobble + (grain - 0.5) * length)
                              + (1.0f - weight) * memory.read (delay + wobble + (other - 0.5) * length);
        if (pitchMix >= 1.0f)
            return shifted;
        const float plain = memory.read (delay + wobble);
        return plain + pitchMix * (shifted - plain);
    }

    double fadeLength() const { return std::min (0.02 * sampleRate, 0.25 * settings.chunk); }

    void startVoice (double phase)
    {
        // The other one fades out from here
        newest = 1 - newest;
        voices[(size_t) newest] = { phase, 0.0f, true };
        sinceStart = 0.0;
    }

    float readBackward (const EchoMemory& memory, double wobble)
    {
        if (clock >= settings.chunk && sinceStart > fadeLength())
        {
            clock = 0.0;
            startVoice (0.0);
        }
        clock += 1.0;
        sinceStart += 1.0;

        const auto step = (float) (1.0 / fadeLength());
        float out = 0.0f;
        for (int i = 0; i < 2; ++i)
        {
            auto& v = voices[(size_t) i];
            if (! v.on)
                continue;
            v.level = i == newest ? std::min (1.0f, v.level + step) : v.level - step;
            if (v.level <= 0.0f)
            {
                v.on = false;
                continue;
            }
            // The write position runs away while the reader runs back
            out += v.level * memory.read (2.0 + (1.0 + settings.ratio) * v.phase + wobble);
            v.phase += 1.0;
        }
        return out;
    }

    Settings settings;
    double sampleRate = 48000.0;
    float fadeStep = 0.001f;
    bool started = false;

    double current = 1000.0, upcoming = 1000.0, speed = 0.0;
    float fade = -1.0f;             // below 0: no fade

    double grain = 0.0;
    float pitchMix = 0.0f;

    float reverseMix = 0.0f;
    double clock = 0.0, sinceStart = 1.0e9;
    std::array<Voice, 2> voices;
    int newest = 0;
};
