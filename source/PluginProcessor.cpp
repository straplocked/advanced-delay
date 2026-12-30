/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "parameters/ParameterLayout.h"
#include "parameters/ParameterIDs.h"

AdvancedDelayProcessor::AdvancedDelayProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AdvancedDelayState", ParameterLayout::createLayout()),
      presetManager (apvts),
      midiLearnManager (apvts)
{
    trackLink.setChangeHandler ([this] { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); });
    paramAttachment.init (apvts);
    rawBypass = apvts.getRawParameterValue (ParamIDs::kBypass);
    presetManager.applyUserDefault();
    parameterUndo = std::make_unique<ParameterUndo> (*this, undoManager);
    presetManager.setUndoableChangeHandler ([this] (const std::function<void()>& change)
    {
        parameterUndo->performAsOneStep (change);
    });

    pfs::SettingsPublisher::Plugin plugin;
    plugin.controls = { ParamIDs::kMix, ParamIDs::kFeedback, ParamIDs::kTimeL, ParamIDs::kDivL, ParamIDs::kSync,
                        ParamIDs::kRouting, ParamIDs::kLowCut, ParamIDs::kHighCut, ParamIDs::kWidth, ParamIDs::kDuck,
                        ParamIDs::kDrive, ParamIDs::kOutputGain };
    plugin.shortNames = { "", "", "Time", "Note", "", "", "", "", "", "", "", "Output" };
    plugin.bypass = ParamIDs::kBypass;
    plugin.hostTrack = &hostTrack;
    settingsPublisher = std::make_unique<pfs::SettingsPublisher> (trackLink, apvts, undoManager, presetManager, plugin);
}

AdvancedDelayProcessor::~AdvancedDelayProcessor()
{
    settingsPublisher.reset();
    presetManager.setUndoableChangeHandler (nullptr);
    parameterUndo.reset();
}

const juce::String AdvancedDelayProcessor::getName() const
{
    return JucePlugin_Name;
}

void AdvancedDelayProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int numChannels = juce::jlimit (1, 2, getMainBusNumOutputChannels());

    delayEngine.prepare (sampleRate, samplesPerBlock, numChannels);
    trackLink.prepare (sampleRate);
    hostBypass.prepare (sampleRate, samplesPerBlock, numChannels, 0);
    silence.setSize (numChannels, juce::jmax (1, samplesPerBlock));
    bypassedSamples = 0;
}

void AdvancedDelayProcessor::releaseResources()
{
    delayEngine.reset();
}

bool AdvancedDelayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto mainOutput = layouts.getMainOutputChannelSet();
    auto mainInput = layouts.getMainInputChannelSet();

    if (mainOutput != juce::AudioChannelSet::mono()
        && mainOutput != juce::AudioChannelSet::stereo())
        return false;

    return mainOutput == mainInput;
}

void AdvancedDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& midiMessages)
{
    process (buffer, midiMessages, false);
}

void AdvancedDelayProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer,
                                                          juce::MidiBuffer& midiMessages)
{
    process (buffer, midiMessages, true);
}

void AdvancedDelayProcessor::process (juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    pfs::removeInvalidSamples (buffer);

    auto mainBuffer = getBusBuffer (buffer, true, 0);
    const bool isBypassed = bypassed || rawBypass->load() >= 0.5f;
    bool rendered = false;
    hostBypass.process (mainBuffer, 0, isBypassed,
                        [&] (juce::AudioBuffer<float>& audio) { rendered = true; render (audio, midiMessages, isBypassed); });
    if (rendered)
        bypassedSamples = 0;
    else
        ringOut (mainBuffer.getNumSamples());

    // After the bypass: other tracks see what actually leaves this one
    trackLink.pushOutput (mainBuffer);
}

void AdvancedDelayProcessor::render (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages, bool closed)
{
    midiLearnManager.processMidi (midiMessages);
    auto parameters = paramAttachment.getCurrentParameters();
    parameters.send = parameters.send && ! closed;
    delayEngine.updateParameters (parameters);
    delayEngine.process (buffer, getPlayHead());
}

/** While bypassed the echoes die away unheard. Otherwise they would stand still
    and come back, minutes later, when the bypass ends. */
void AdvancedDelayProcessor::ringOut (int numSamples)
{
    if ((double) bypassedSamples > 2.0 * delayEngine.getTailSeconds() * getSampleRate())
        return;
    bypassedSamples += numSamples;

    auto parameters = paramAttachment.getCurrentParameters();
    parameters.send = false;
    delayEngine.updateParameters (parameters);
    for (int done = 0; done < numSamples; done += silence.getNumSamples())
    {
        const int n = std::min (numSamples - done, silence.getNumSamples());
        juce::AudioBuffer<float> part (silence.getArrayOfWritePointers(), silence.getNumChannels(), n);
        part.clear();
        delayEngine.process (part, getPlayHead());
    }
}

juce::AudioProcessorEditor* AdvancedDelayProcessor::createEditor()
{
    return new AdvancedDelayEditor (*this);
}

void AdvancedDelayProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    midiLearnManager.saveToState (state);
    presetManager.writeSelection (state);
    state.setProperty ("editorWidth", editorWidth.load(), nullptr);
    state.setProperty ("editorHeight", editorHeight.load(), nullptr);
    state.setProperty ("lockMix", presetManager.isMixLocked(), nullptr);

    // The inactive A/B slot (and the active one, if stored) travel with the
    // session, so A/B comparisons survive save/reload.
    if (auto old = state.getChildWithName (kABTreeType); old.isValid())
        state.removeChild (old, nullptr);
    {
        const juce::ScopedLock sl (abLock);
        if (stateA.isValid() || stateB.isValid())
        {
            juce::ValueTree ab (kABTreeType);
            ab.setProperty ("current", currentIsA ? "A" : "B", nullptr);
            for (auto [name, tree] : { std::pair<const char*, const juce::ValueTree*> { "A", &stateA }, { "B", &stateB } })
            {
                if (! tree->isValid())
                    continue;
                juce::ValueTree slot (name);
                auto copy = tree->createCopy();
                if (auto nested = copy.getChildWithName (kABTreeType); nested.isValid())
                    copy.removeChild (nested, nullptr);
                slot.addChild (copy, -1, nullptr);
                ab.addChild (slot, -1, nullptr);
            }
            state.addChild (ab, -1, nullptr);
        }
    }
    state.appendChild (trackLink.toValueTree(), nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AdvancedDelayProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (xml->hasTagName (apvts.state.getType()))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        editorWidth = state.getProperty ("editorWidth", 0);
        editorHeight = state.getProperty ("editorHeight", 0);
        presetManager.setMixLocked (state.getProperty ("lockMix", false));
        midiLearnManager.loadFromState (state);

        // Name and priority on the track link
        auto linkTree = state.getChildWithName (pfs::TrackLink::stateType);
        trackLink.fromValueTree (linkTree);
        if (linkTree.isValid())
            state.removeChild (linkTree, nullptr);

        {
            const juce::ScopedLock sl (abLock);
            stateA = {};
            stateB = {};
            currentIsA = true;
            if (auto ab = state.getChildWithName (kABTreeType); ab.isValid())
            {
                if (auto a = ab.getChildWithName ("A"); a.isValid() && a.getNumChildren() > 0)
                    stateA = a.getChild (0).createCopy();
                if (auto b = ab.getChildWithName ("B"); b.isValid() && b.getNumChildren() > 0)
                    stateB = b.getChild (0).createCopy();
                currentIsA = ab.getProperty ("current", "A").toString() != "B";
                state.removeChild (ab, nullptr);
            }
        }

        apvts.replaceState (state);
        presetManager.readSelection (state);
    }
}

void AdvancedDelayProcessor::toggleAB()
{
    const juce::ScopedLock sl (abLock);
    if (currentIsA)
    {
        stateA = apvts.copyState();
        if (stateB.isValid())
            apvts.replaceState (stateB);
    }
    else
    {
        stateB = apvts.copyState();
        if (stateA.isValid())
            apvts.replaceState (stateA);
    }
    currentIsA = !currentIsA;
}

void AdvancedDelayProcessor::copyToOtherSlot()
{
    const juce::ScopedLock sl (abLock);
    (currentIsA ? stateB : stateA) = apvts.copyState();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AdvancedDelayProcessor();
}
