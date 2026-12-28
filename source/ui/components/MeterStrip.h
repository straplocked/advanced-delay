/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "LevelMeterComponent.h"
#include "../../metering/LevelMeterData.h"
#include "../../metering/PeakHoldCalculator.h"

/** Input and output, and how far the echoes are ducked. */
class MeterStrip : public juce::Component
{
public:
    MeterStrip()
    {
        setComponentID ("display.meters");
        input.setLabel ("IN");
        output.setLabel ("OUT");
        addAndMakeVisible (input);
        addAndMakeVisible (output);
        for (auto& p : peaks)
            p.prepare ((double) Constants::kUITimerHz);
    }

    void setFrame (const MeterFrame& frame)
    {
        input.setPeakHold (peaks[0].process (frame.inputL), peaks[1].process (frame.inputR));
        output.setPeakHold (peaks[2].process (frame.outputL), peaks[3].process (frame.outputR));
        input.setLevels (frame.inputL, frame.inputR);
        output.setLevels (frame.outputL, frame.outputR);
        duck = frame.duck;
        repaint (duckArea);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        duckArea = area.removeFromRight (18).reduced (2);
        input.setBounds (area.removeFromLeft (area.getWidth() / 2).reduced (2));
        output.setBounds (area.reduced (2));
    }

    void paint (juce::Graphics& g) override
    {
        auto area = duckArea.toFloat();
        g.setColour (ColourPalette::axisText());
        g.setFont (pfs::Fonts::getBody (10.0f));
        g.drawText ("D", area.removeFromTop (12.0f), juce::Justification::centred, false);
        g.setColour (ColourPalette::curveArea());
        g.fillRoundedRectangle (area, 2.0f);
        g.setColour (ColourPalette::duck());
        g.fillRect (area.withHeight (area.getHeight() * juce::jlimit (0.0f, 1.0f, -duck / 30.0f)));
        g.setColour (ColourPalette::gridLine());
        g.drawRoundedRectangle (area, 2.0f, 0.5f);
    }

private:
    LevelMeterComponent input, output;
    std::array<PeakHoldCalculator, 4> peaks;
    juce::Rectangle<int> duckArea;
    float duck = 0.0f;
};
