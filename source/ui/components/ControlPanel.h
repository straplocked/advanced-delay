/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Knob.h"

class AdvancedDelayProcessor;

/** The knobs below the display, on two tabs. */
class ControlPanel : public juce::Component,
                     private juce::Timer
{
public:
    static constexpr int kHeight = 186;

    explicit ControlPanel (AdvancedDelayProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    enum Tab { echo = 0, colour };
    void setActiveTab (int tab);

    /** Without the display, Freeze and Reverse appear here. */
    void setCompact (bool);

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    void timerCallback() override;
    void updateTimes();
    void tap();

    AdvancedDelayProcessor& processor;
    juce::TextButton echoTab { "Echo" }, colourTab { "Color" };
    int activeTab = 0;
    juce::Component echoPanel, colourPanel;

    // Always visible
    juce::TextButton send { "Send" }, freeze { "Freeze" }, tailReverse { "Reverse tail" };

    // Echo
    juce::TextButton sync { "Sync" }, link { "Link" }, tapButton { "Tap" }, reverse { "Reverse" };
    LabelledKnob noteL, noteR, timeL, timeR, offsetL, offsetR, feedback, pitch, mix, output;
    juce::ComboBox routing, timeMode;
    juce::Label routingLabel, timeModeLabel;

    // Colour
    LabelledKnob lowCut, highCut, resonance, drive, smear, modRate, modDepth, modFilter, duck, duckRelease, width, input;
    juce::ComboBox driveType, modShape;
    juce::Label driveTypeLabel, modShapeLabel;

    std::vector<double> taps;           // seconds
    std::vector<std::unique_ptr<APVTS::ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<APVTS::ComboBoxAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlPanel)
};
