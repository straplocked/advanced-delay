/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../../parameters/DelayParameterAttachment.h"

class AdvancedDelayProcessor;

/**
 * The echoes in time: left above the line, right below it. They light up as
 * the sound passes through them. Drag an echo sideways for its time, up and
 * down for the feedback.
 */
class EchoDisplay : public juce::Component
{
public:
    explicit EchoDisplay (AdvancedDelayProcessor&);

    void update();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Echo { double seconds; float level; int channel; int repeat; };
    std::vector<Echo> findEchoes() const;
    double findSpan() const;
    float xFor (double seconds) const;
    juce::RangedAudioParameter& timeParameter (int channel) const;
    juce::RangedAudioParameter& feedbackParameter() const;
    void setTime (double seconds);

    AdvancedDelayProcessor& processor;
    DelayParameters params;
    double bpm = 120.0, span = 2.0;
    juce::Rectangle<float> plot;

    int hovered = -1, dragged = -1;         // channel
    float dragX = 0.0f, dragY = 0.0f, startFeedback = 0.0f;
    double startSeconds = 0.0, dragSpan = 1.0;
    int dragRepeat = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoDisplay)
};
