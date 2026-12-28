/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <pfs_core/pfs_core.h>
#include "../LookAndFeel/ColourPalette.h"

/** Sets up the plain controls the same way everywhere. */
namespace Controls
{
    inline void style (juce::TextButton& button, const juce::String& helpID, juce::Colour onColour)
    {
        button.setClickingTogglesState (true);
        button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        button.setColour (juce::TextButton::textColourOffId, ColourPalette::textDim());
        button.setColour (juce::TextButton::buttonOnColourId, onColour.withAlpha (0.35f));
        button.setColour (juce::TextButton::textColourOnId, ColourPalette::textBright());
        button.setComponentID (helpID);
    }

    inline void style (juce::ComboBox& box, const juce::StringArray& items, const juce::String& helpID)
    {
        box.addItemList (items, 1);
        box.setJustificationType (juce::Justification::centred);
        box.setComponentID (helpID);
    }

    inline void style (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (pfs::Fonts::getBody (10.0f));
        label.setColour (juce::Label::textColourId, ColourPalette::textDim());
        label.setBorderSize ({});
    }
}
