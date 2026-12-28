/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <vector>
#include "Smooth.h"

/**
 * Remembers the last seconds of echoes. Freeze stops the recording and plays a
 * piece of it: as a loop, back and forth or once, in either direction and at
 * any speed.
 *
 * The audio thread writes, the window reads the pictures and can render the
 * piece as a clip. All shared data is atomic; the memory is somewhat longer
 * than what is ever read, so the writer stays clear of the reader.
 */
class TailPlayer
{
public:
    enum Play { loop = 0, backAndForth, once };

    struct Settings
    {
        bool freeze = false, reverse = false;
        double length = 48000.0;        // samples
        float position = 0.0f;          // 0 = the newest piece, 1 = the oldest
        int play = loop;
        double ratio = 1.0;             // playback speed
        bool layer = false;             // new echoes stay audible over the tail
    };

    void prepare (double sampleRate);
    void reset();

    /** `samplesToGrid`: when a change of freeze takes effect. */
    void set (const Settings&, int samplesToGrid);

    /** In: the live echoes. Out: what is heard. */
    void process (float& left, float& right);

    /** Shows the window what has happened. After each block. */
    void publish();

    //==========================================================================
    // For the window
    struct View
    {
        bool frozen = false;
        double available = 0.0;         // seconds that can be shown
        double start = 0.0, length = 0.0;   // the piece, in seconds before the end of the memory
        double playhead = -1.0;         // seconds before the end; below 0: not playing
    };
    View getView() const;

    static constexpr double kColumnSeconds = 0.01;
    /** Peak of a 10 ms column, counted back from the end of the memory. */
    float getColumnPeak (int columnsBack, int channel) const;

    struct Clip
    {
        juce::AudioBuffer<float> audio;
        double sampleRate = 0.0;
        bool isEmpty() const { return audio.getNumSamples() == 0; }
    };
    /** While frozen: the piece, as it plays. Otherwise everything in memory
        without the silence around it. Not for the audio thread. */
    Clip renderClip() const;

private:
    struct Window
    {
        double start = 0.0, length = 0.0;   // start counts samples since reset
        bool operator== (const Window& o) const { return std::abs (start - o.start) < 0.5 && std::abs (length - o.length) < 0.5; }
    };
    struct Voice
    {
        Window window;
        double at = 0.0;            // position in the window
        double bounce = 1.0;
        int play = loop;
    };

    void record (float left, float right);
    void engage();
    Window wantedWindow() const;
    void advance (Voice&) const;
    void playVoice (const Voice&, float& left, float& right) const;
    float read (int channel, double time) const;
    float seamLength (const Voice& v) const { return (float) std::min (0.015 * sampleRate, 0.25 * v.window.length); }

    double sampleRate = 48000.0;
    std::array<std::vector<std::atomic<float>>, 2> memory;
    std::array<std::vector<std::atomic<float>>, 2> peaks;
    int64_t size = 0;               // of the memory
    int columnLength = 480;
    int64_t written = 0;            // samples since reset
    int64_t firstSound = -1;
    std::array<float, 2> declick {}, last {};
    std::array<float, 2> columnPeak {};

    Settings settings;
    bool lastWanted = false, target = false, frozen = false;
    int wait = 0;
    float hold = 0.0f, holdStep = 0.001f, declickDecay = 0.99f;
    Smooth layer;
    double speed = 1.0, speedStep = 0.01;
    Voice voice, oldVoice;
    float oldLevel = 0.0f;

    std::atomic<bool> shownFrozen { false };
    std::atomic<int64_t> shownWritten { 0 }, shownAvailable { 0 };
    std::atomic<double> shownStart { 0.0 }, shownLength { 0.0 }, shownAt { 0.0 }, shownRatio { 1.0 };
    std::atomic<bool> shownReverse { false };
    std::atomic<int> shownPlay { 0 };
};
