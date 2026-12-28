/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "ControlPanel.h"
#include "Controls.h"
#include "../../PluginProcessor.h"
#include "../../utils/ValueNames.h"

namespace
{
    juce::String noteName (double index) { return ParamIDs::getDivisionNames()[juce::roundToInt (index)]; }
}

ControlPanel::ControlPanel (AdvancedDelayProcessor& p)
    : processor (p),
      noteL ("Left", noteName), noteR ("Right", noteName), timeL ("Left", ValueNames::time), timeR ("Right", ValueNames::time),
      offsetL ("Offset L", ValueNames::signedPercent), offsetR ("Offset R", ValueNames::signedPercent),
      feedback ("Feedback", ValueNames::percent), pitch ("Pitch", ValueNames::semitones), mix ("Mix", ValueNames::percent), output ("Output", ValueNames::dB),
      lowCut ("Low Cut", ValueNames::lowCut), highCut ("High Cut", ValueNames::highCut), resonance ("Resonance", ValueNames::percent),
      drive ("Drive", ValueNames::percent), smear ("Smear", ValueNames::percent),
      modRate ("Mod Rate", ValueNames::rate), modDepth ("Mod Time", ValueNames::percent), modFilter ("Mod Filter", ValueNames::percent),
      duck ("Duck", ValueNames::percent), duckRelease ("Release", ValueNames::time), width ("Width", ValueNames::percent), input ("Input", ValueNames::dB)
{
    auto& apvts = processor.getAPVTS();
    auto& midi = processor.getMIDILearnManager();
    const auto addKnob = [&] (juce::Component& parent, LabelledKnob& knob, const char* id)
    {
        knob.attach (apvts, id, midi, id);
        parent.addAndMakeVisible (knob);
    };
    const auto addButton = [&] (juce::Component& parent, juce::TextButton& button, const char* id, juce::Colour on = ColourPalette::accent())
    {
        Controls::style (button, id, on);
        parent.addAndMakeVisible (button);
        buttonAttachments.push_back (std::make_unique<APVTS::ButtonAttachment> (apvts, id, button));
    };
    const auto addCombo = [&] (juce::Component& parent, juce::ComboBox& box, juce::Label& label, const char* name, const juce::StringArray& items, const char* id)
    {
        Controls::style (box, items, id);
        Controls::style (label, name);
        parent.addAndMakeVisible (box);
        parent.addAndMakeVisible (label);
        comboAttachments.push_back (std::make_unique<APVTS::ComboBoxAttachment> (apvts, id, box));
    };

    int index = 0;
    for (auto* tab : { &echoTab, &colourTab })
    {
        Controls::style (*tab, index == 0 ? "tab.echo" : "tab.colour", juce::Colours::transparentBlack);
        tab->setClickingTogglesState (false);
        tab->onClick = [this, index] { setActiveTab (index); };
        addAndMakeVisible (*tab);
        ++index;
    }
    addAndMakeVisible (echoPanel);
    addAndMakeVisible (colourPanel);

    addButton (*this, send, ParamIDs::kSend);
    addButton (*this, freeze, ParamIDs::kFreeze, ColourPalette::frozen());
    addButton (*this, tailReverse, ParamIDs::kTailReverse, ColourPalette::frozen());
    freeze.setVisible (false);
    tailReverse.setVisible (false);

    // ---- Echo ----
    addButton (echoPanel, sync, ParamIDs::kSync);
    addButton (echoPanel, link, ParamIDs::kLink);
    addButton (echoPanel, reverse, ParamIDs::kReverse);
    Controls::style (tapButton, "tap", ColourPalette::accent());
    tapButton.setClickingTogglesState (false);
    tapButton.setTriggeredOnMouseDown (true);
    tapButton.onClick = [this] { tap(); };
    echoPanel.addAndMakeVisible (tapButton);
    addKnob (echoPanel, noteL, ParamIDs::kDivL);
    addKnob (echoPanel, noteR, ParamIDs::kDivR);
    addKnob (echoPanel, timeL, ParamIDs::kTimeL);
    addKnob (echoPanel, timeR, ParamIDs::kTimeR);
    addKnob (echoPanel, offsetL, ParamIDs::kOffsetL);
    addKnob (echoPanel, offsetR, ParamIDs::kOffsetR);
    addKnob (echoPanel, feedback, ParamIDs::kFeedback);
    addKnob (echoPanel, pitch, ParamIDs::kPitch);
    addKnob (echoPanel, mix, ParamIDs::kMix);
    addKnob (echoPanel, output, ParamIDs::kOutputGain);
    addCombo (echoPanel, routing, routingLabel, "Routing", ParamIDs::getRoutingNames(), ParamIDs::kRouting);
    addCombo (echoPanel, timeMode, timeModeLabel, "Time change", ParamIDs::getTimeModeNames(), ParamIDs::kTimeMode);

    // ---- Colour ----
    addKnob (colourPanel, lowCut, ParamIDs::kLowCut);
    addKnob (colourPanel, highCut, ParamIDs::kHighCut);
    addKnob (colourPanel, resonance, ParamIDs::kResonance);
    addKnob (colourPanel, drive, ParamIDs::kDrive);
    addKnob (colourPanel, smear, ParamIDs::kSmear);
    addKnob (colourPanel, modRate, ParamIDs::kModRate);
    addKnob (colourPanel, modDepth, ParamIDs::kModDepth);
    addKnob (colourPanel, modFilter, ParamIDs::kModFilter);
    addKnob (colourPanel, duck, ParamIDs::kDuck);
    addKnob (colourPanel, duckRelease, ParamIDs::kDuckRelease);
    addKnob (colourPanel, width, ParamIDs::kWidth);
    addKnob (colourPanel, input, ParamIDs::kInputGain);
    addCombo (colourPanel, driveType, driveTypeLabel, "Drive type", ParamIDs::getDriveTypeNames(), ParamIDs::kDriveType);
    addCombo (colourPanel, modShape, modShapeLabel, "Mod shape", ParamIDs::getModShapeNames(), ParamIDs::kModShape);

    setActiveTab (echo);
    updateTimes();
    startTimerHz (10);
}

void ControlPanel::timerCallback() { updateTimes(); }

void ControlPanel::updateTimes()
{
    const bool notes = sync.getToggleState(), linked = link.getToggleState();
    noteL.setVisible (notes);
    noteR.setVisible (notes);
    timeL.setVisible (! notes);
    timeR.setVisible (! notes);
    noteR.setActive (! linked);
    timeR.setActive (! linked);
}

void ControlPanel::tap()
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (! taps.empty() && now - taps.back() > 2.5)
        taps.clear();
    taps.push_back (now);
    if (taps.size() > 5)
        taps.erase (taps.begin());
    if (taps.size() < 2)
        return;

    // The tapped time is a free time
    const double seconds = (taps.back() - taps.front()) / (double) (taps.size() - 1);
    const auto set = [this] (const char* id, float value)
    {
        auto* parameter = processor.getAPVTS().getParameter (id);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
    };
    set (ParamIDs::kSync, 0.0f);
    set (ParamIDs::kTimeL, juce::jlimit (Constants::kMinTimeMs, Constants::kMaxTimeMs, (float) (seconds * 1000.0)));
}

void ControlPanel::setActiveTab (int tab)
{
    activeTab = tab;
    echoPanel.setVisible (tab == echo);
    colourPanel.setVisible (tab == colour);
    echoTab.setToggleState (tab == echo, juce::dontSendNotification);
    colourTab.setToggleState (tab == colour, juce::dontSendNotification);
    repaint();
}

void ControlPanel::setCompact (bool compact)
{
    freeze.setVisible (compact);
    tailReverse.setVisible (compact);
}

void ControlPanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill ({ ColourPalette::panelTop(), 0, 0, ColourPalette::panelBottom(), 0, bounds.getBottom(), false });
    g.fillRect (bounds);
    g.setColour (ColourPalette::bevelLight());
    g.fillRect (bounds.withHeight (1.0f));

    const auto& tab = activeTab == echo ? echoTab : colourTab;
    g.setColour (ColourPalette::accent());
    g.fillRect (tab.getBounds().toFloat().removeFromBottom (2.0f).reduced (14.0f, 0.0f));
}

void ControlPanel::resized()
{
    auto bounds = getLocalBounds();
    auto top = bounds.removeFromTop (34);
    auto tabs = top.withSizeKeepingCentre (176, 28);
    echoTab.setBounds (tabs.removeFromLeft (88));
    colourTab.setBounds (tabs);
    auto edge = top.reduced (12, 5);
    send.setBounds (edge.removeFromLeft (70));
    freeze.setBounds (edge.removeFromRight (80));
    edge.removeFromRight (6);
    tailReverse.setBounds (edge.removeFromRight (92));

    bounds.reduce (12, 6);
    echoPanel.setBounds (bounds);
    colourPanel.setBounds (bounds);
    const auto area = echoPanel.getLocalBounds().withSizeKeepingCentre (juce::jmin (bounds.getWidth(), 1000), juce::jmin (bounds.getHeight(), 116));

    juce::Rectangle<int> row;
    int knobWidth = 70, gap = 10;
    const auto place = [&] (std::initializer_list<LabelledKnob*> knobs)
    {
        for (auto* knob : knobs)
            knob->setBounds (row.removeFromLeft (knobWidth));
        row.removeFromLeft (gap);
    };
    const auto placeCombos = [&] (int comboWidth, juce::ComboBox& a, juce::Label& labelA, juce::ComboBox& b, juce::Label& labelB)
    {
        auto column = row.removeFromLeft (comboWidth).withSizeKeepingCentre (comboWidth, 92);
        labelA.setBounds (column.removeFromTop (16));
        a.setBounds (column.removeFromTop (24));
        column.removeFromTop (12);
        labelB.setBounds (column.removeFromTop (16));
        b.setBounds (column.removeFromTop (24));
        row.removeFromLeft (gap);
    };

    // ---- Echo ----
    {
        constexpr int buttons = 64, combos = 98;
        row = area;
        knobWidth = (row.getWidth() - buttons - combos - 4 * gap) / 8;
        auto column = row.removeFromLeft (buttons).withSizeKeepingCentre (buttons, 112);
        for (auto* button : { &sync, &link, &tapButton, &reverse })
        {
            button->setBounds (column.removeFromTop (25));
            column.removeFromTop (4);
        }
        row.removeFromLeft (gap);
        place ({ &noteL, &noteR, &offsetL, &offsetR });
        timeL.setBounds (noteL.getBounds());
        timeR.setBounds (noteR.getBounds());
        placeCombos (combos, routing, routingLabel, timeMode, timeModeLabel);
        place ({ &feedback, &pitch });
        place ({ &mix, &output });
    }

    // ---- Colour ----
    {
        constexpr int combos = 78;
        row = area;
        gap = 6;
        knobWidth = (row.getWidth() - combos - 5 * gap) / 12;
        place ({ &lowCut, &highCut, &resonance });
        place ({ &drive, &smear });
        placeCombos (combos, driveType, driveTypeLabel, modShape, modShapeLabel);
        place ({ &modRate, &modDepth, &modFilter });
        place ({ &duck, &duckRelease });
        place ({ &width, &input });
    }
}
