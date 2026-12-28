/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "DriveStage.h"
#include "EchoFilter.h"
#include "EchoLine.h"
#include "Modulator.h"
#include "Smear.h"
#include "Smooth.h"
#include "TailPlayer.h"
#include "../metering/LevelMeterData.h"
#include "../parameters/DelayParameterAttachment.h"

/**
 * The whole sound: echoes with their feedback loop, the tail player, ducking
 * and the mix. No latency. Mono is handled as two equal channels.
 */
class DelayEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void updateParameters (const DelayParameters& p) { params = p; }
    void process (juce::AudioBuffer<float>&, juce::AudioPlayHead*);

    /** How long echoes stay audible after the input stops. */
    double getTailSeconds() const { return tailSeconds; }

    //==========================================================================
    // For the window
    TailPlayer& getTail()             { return tail; }
    LevelMeterData& getMeterData()    { return meters; }
    float getEchoSeconds (int channel) const { return shownSeconds[(size_t) channel]; }
    float getTempo() const            { return shownTempo; }
    float getDuckGainDB() const       { return shownDuck; }
    /** Peak of the input in a 10 ms column, counted back from now. */
    float getInputPeak (int columnsBack, int channel) const;
    static constexpr int kInputColumns = 1600;

private:
    static constexpr int kControlInterval = 16;     // samples between slower updates

    struct HostTime { double bpm = 120.0, beat = 0.0; bool playing = false; };
    static HostTime readHost (juce::AudioPlayHead*);

    void startBlock (const HostTime&);
    void updateControls();
    void setRouting();
    void pushInputPeak (float left, float right);

    DelayParameters params;
    double sampleRate = 48000.0;
    int numChannels = 2;
    bool first = true;              // the next block starts from its settings instead of moving to them

    std::array<EchoMemory, 2> memory;
    std::array<EchoReader, 2> readers;
    std::array<DriveStage, 2> drive;
    EchoFilter filter;
    Smear smear;
    Modulator modulator;
    TailPlayer tail;
    EchoFilter tailFilter;

    int controlCounter = 0;
    DriveType driveType = DriveType::Tape;

    // Follow their settings within some milliseconds
    std::array<std::array<Smooth, 2>, 2> inputRoute, feedbackRoute;     // [to][from]
    Smooth send, feedback, smearAmount, width, dryGain, wetGain, inputGain, outputGain, monoGain;
    Smooth driveSetting, driveAmount, driveGain, driveMakeUp, wobble, filterMove, lowCut, highCut, resonance, tailTone, duckGain;
    float duckEnvelope = 0.0f, loopLoudest = 1.0f;

    std::atomic<double> tailSeconds { 0.0 };
    LevelMeterData meters;
    std::array<std::atomic<float>, 2> shownSeconds { 0.375f, 0.375f };
    std::atomic<float> shownTempo { 120.0f }, shownDuck { 0.0f };
    std::array<std::array<std::atomic<float>, kInputColumns>, 2> inputPeaks {};
    std::atomic<int64_t> inputColumn { 0 };
    std::array<float, 2> inputPeak {};
    int inputPeakCount = 0, inputPeakLength = 480;
};
