/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Knob.h"
#include "../../dsp/TailPlayer.h"

class AdvancedDelayProcessor;

/** The last seconds of echoes. Shows the piece that Freeze holds; drag to move it. */
class TailView : public juce::Component
{
public:
    explicit TailView (AdvancedDelayProcessor&);

    void update();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    AdvancedDelayProcessor& processor;
    TailPlayer::View view;
    double span = 8.0;                  // seconds shown
    bool dragging = false;
    float startPosition = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TailView)
};

/** Drag it onto a track: the tail becomes an audio file. A click only saves it. */
class ClipHandle : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    explicit ClipHandle (AdvancedDelayProcessor&);

    void update();
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::File writeClip();
    void say (const juce::String& text);

    AdvancedDelayProcessor& processor;
    bool available = false, frozen = false, dragStarted = false;
    juce::String message;
    juce::uint32 messageUntil = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClipHandle)
};

/** Everything about freezing and playing tails. */
class TailPanel : public juce::Component
{
public:
    explicit TailPanel (AdvancedDelayProcessor&);

    void update();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    AdvancedDelayProcessor& processor;
    TailView view;
    juce::TextButton freeze { "FREEZE" }, reverse { "Reverse" }, layer { "Play over" };
    juce::ComboBox length, play, quantize;
    juce::Label lengthLabel, playLabel, quantizeLabel;
    LabelledKnob speed, filter;
    ClipHandle handle;
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<APVTS::ComboBoxAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TailPanel)
};
