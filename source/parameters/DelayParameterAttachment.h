/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterIDs.h"

struct DelayParameters
{
    enum Routing { stereo = 0, pingPong, pongPing, swap };
    enum TimeMode { tape = 0, fade };
    enum ModShape { sine = 0, drift };

    bool  sync = true, link = true;
    float timeL = 375.0f, timeR = 375.0f;       // ms
    int   divL = 10, divR = 10;
    float offsetL = 0.0f, offsetR = 0.0f;       // percent
    int   timeMode = tape;
    float feedback = 35.0f;
    int   routing = stereo;
    bool  reverse = false;
    float pitch = 0.0f;                         // semitones
    bool  send = true;

    float lowCut = 20.0f, highCut = 20000.0f, resonance = 0.0f;
    float drive = 0.0f;
    int   driveType = 0;
    float smear = 0.0f;
    float modRate = 0.5f, modDepth = 0.0f, modFilter = 0.0f;
    int   modShape = sine;
    float duck = 0.0f, duckRelease = 250.0f;
    float width = 100.0f;

    bool  freeze = false, tailReverse = false;
    int   tailLength = 5;
    float tailPosition = 0.0f;
    int   tailPlay = 0;
    float tailSpeed = 0.0f, tailFilter = 0.0f;
    int   tailQuantize = 0;
    bool  tailLayer = false;

    float inputGain = 0.0f, outputGain = 0.0f, mix = 30.0f;

    /** Time of one echo in seconds, before it is limited to what fits. */
    double getSeconds (int channel, double bpm) const
    {
        const bool right = channel == 1 && ! link;
        const double plain = sync ? ParamIDs::divisionToBeats (right ? divR : divL) * 60.0 / bpm
                                  : (double) (right ? timeR : timeL) * 0.001;
        // The offsets stay apart when the times are linked: that is how a
        // linked delay gets wide
        return plain * (1.0 + 0.01 * (double) (channel == 1 ? offsetR : offsetL));
    }

    bool isPingPong() const { return routing == pingPong || routing == pongPing; }
};

/** Reads all parameters without locks, on any thread. */
class DelayParameterAttachment
{
public:
    void init (juce::AudioProcessorValueTreeState& state)
    {
        int next = 0;
        for (const auto* id : kIds)
        {
            values[(size_t) next] = state.getRawParameterValue (id);
            jassert (values[(size_t) next] != nullptr);
            ++next;
        }
    }

    DelayParameters getCurrentParameters() const
    {
        DelayParameters p;
        size_t next = 0;
        // On Apple silicon JUCE returns -0.0000008 where a range has 0 in its middle
        auto read = [&] (float& target)
        {
            const float v = values[next++]->load();
            target = std::abs (v) < 1.0e-4f ? 0.0f : v;
        };
        auto readBool  = [&] (bool& target) { target = values[next++]->load() >= 0.5f; };
        auto readIndex = [&] (int& target)  { target = (int) (values[next++]->load() + 0.5f); };

        // Same order as kIds
        readBool (p.sync); readBool (p.link); read (p.timeL); read (p.timeR); readIndex (p.divL); readIndex (p.divR);
        read (p.offsetL); read (p.offsetR); readIndex (p.timeMode); read (p.feedback); readIndex (p.routing);
        readBool (p.reverse); read (p.pitch); readBool (p.send);
        read (p.lowCut); read (p.highCut); read (p.resonance); read (p.drive); readIndex (p.driveType); read (p.smear);
        read (p.modRate); read (p.modDepth); read (p.modFilter); readIndex (p.modShape); read (p.duck); read (p.duckRelease); read (p.width);
        readBool (p.freeze); readBool (p.tailReverse); readIndex (p.tailLength); read (p.tailPosition); readIndex (p.tailPlay);
        read (p.tailSpeed); read (p.tailFilter); readIndex (p.tailQuantize); readBool (p.tailLayer);
        read (p.inputGain); read (p.outputGain); read (p.mix);
        jassert (next == std::size (kIds));
        return p;
    }

private:
    static constexpr const char* kIds[] = {
        ParamIDs::kSync, ParamIDs::kLink, ParamIDs::kTimeL, ParamIDs::kTimeR, ParamIDs::kDivL, ParamIDs::kDivR,
        ParamIDs::kOffsetL, ParamIDs::kOffsetR, ParamIDs::kTimeMode, ParamIDs::kFeedback, ParamIDs::kRouting,
        ParamIDs::kReverse, ParamIDs::kPitch, ParamIDs::kSend,
        ParamIDs::kLowCut, ParamIDs::kHighCut, ParamIDs::kResonance, ParamIDs::kDrive, ParamIDs::kDriveType, ParamIDs::kSmear,
        ParamIDs::kModRate, ParamIDs::kModDepth, ParamIDs::kModFilter, ParamIDs::kModShape, ParamIDs::kDuck, ParamIDs::kDuckRelease, ParamIDs::kWidth,
        ParamIDs::kFreeze, ParamIDs::kTailReverse, ParamIDs::kTailLength, ParamIDs::kTailPosition, ParamIDs::kTailPlay,
        ParamIDs::kTailSpeed, ParamIDs::kTailFilter, ParamIDs::kTailQuantize, ParamIDs::kTailLayer,
        ParamIDs::kInputGain, ParamIDs::kOutputGain, ParamIDs::kMix };

    std::array<std::atomic<float>*, std::size (kIds)> values {};
};
