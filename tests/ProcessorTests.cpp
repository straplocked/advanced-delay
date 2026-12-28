/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <juce_audio_processors/juce_audio_processors.h>
#include "TestHelpers.h"
#include "PluginProcessor.h"
#include "parameters/ParameterIDs.h"

using namespace TestHelpers;

class ProcessorTests : public juce::UnitTest
{
public:
    ProcessorTests() : juce::UnitTest ("Processor", "AdvancedDelay") {}

    static void setParam (AdvancedDelayProcessor& p, const char* id, float plainValue)
    {
        auto* param = p.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    }

    void runTest() override
    {
        beginTest ("State round-trip restores every parameter");
        {
            AdvancedDelayProcessor a;
            juce::Random rng (1234);
            for (auto* param : a.getParameters())
                param->setValueNotifyingHost (rng.nextFloat());

            juce::MemoryBlock state;
            a.getStateInformation (state);

            AdvancedDelayProcessor b;
            b.setStateInformation (state.getData(), (int) state.getSize());

            auto pa = a.getParameters();
            auto pb = b.getParameters();
            expectEquals (pa.size(), pb.size());
            for (int i = 0; i < pa.size(); ++i)
            {
                if (pa[i]->isDiscrete() || pa[i]->isBoolean())
                    expectEquals (pb[i]->getCurrentValueAsText(), pa[i]->getCurrentValueAsText(), pa[i]->getName (64));
                else
                    expectWithinAbsoluteError (pb[i]->getValue(), pa[i]->getValue(), 1e-6f, pa[i]->getName (64));
            }
        }

        beginTest ("Garbage state is ignored");
        {
            AdvancedDelayProcessor p;
            const char junk[] = "not a valid state blob";
            p.setStateInformation (junk, (int) sizeof (junk));
            p.setStateInformation (nullptr, 0);
            expect (true);
        }

        beginTest ("Bus layouts: mono and stereo accepted, others rejected");
        {
            AdvancedDelayProcessor p;
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::mono());
            l.outputBuses.add (juce::AudioChannelSet::mono());
            expect (p.checkBusesLayoutSupported (l));
            l.inputBuses.getReference (0) = juce::AudioChannelSet::stereo();
            l.outputBuses.getReference (0) = juce::AudioChannelSet::stereo();
            expect (p.checkBusesLayoutSupported (l));
            l.inputBuses.getReference (0) = juce::AudioChannelSet::create5point1();
            l.outputBuses.getReference (0) = juce::AudioChannelSet::create5point1();
            expect (! p.checkBusesLayoutSupported (l));
        }

        beginTest ("MIDI learn: learn, apply CC, persist through state");
        {
            AdvancedDelayProcessor p;
            auto& learn = p.getMIDILearnManager();
            learn.startLearning (ParamIDs::kFeedback);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 0), 0);
            learn.processMidi (midi);
            expect (! learn.isLearning());
            expectEquals (learn.getParamForCC (74), juce::String (ParamIDs::kFeedback));
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 0.0f, 0.01f);

            juce::MemoryBlock state;
            p.getStateInformation (state);
            AdvancedDelayProcessor q;
            q.setStateInformation (state.getData(), (int) state.getSize());
            expectEquals (q.getMIDILearnManager().getParamForCC (74), juce::String (ParamIDs::kFeedback));
        }

        beginTest ("Undo reverts one edit gesture at a time");
        {
            AdvancedDelayProcessor p;
            auto* feedback = p.getAPVTS().getParameter (ParamIDs::kFeedback);
            auto gesture = [&] (float plain)
            {
                feedback->beginChangeGesture();
                feedback->setValueNotifyingHost (feedback->convertTo0to1 (plain));
                feedback->endChangeGesture();
                p.getAPVTS().copyState();   // flushes parameter values into the ValueTree
            };
            gesture (30.0f);
            gesture (45.0f);
            p.getUndoManager().undo();
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 30.0f, 0.05f);
        }

        beginTest ("Host automation and MIDI CC never enter the undo history");
        {
            AdvancedDelayProcessor p;
            auto* feedback = p.getAPVTS().getParameter (ParamIDs::kFeedback);
            auto* drive = p.getAPVTS().getParameter (ParamIDs::kDrive);
            for (int i = 0; i < 200; ++i)   // automation playback: no gestures
            {
                feedback->setValueNotifyingHost ((float) i / 200.0f);
                p.getAPVTS().copyState();
            }
            expect (! p.getUndoManager().canUndo(), "automation was recorded as an undo step");

            // A user gesture, then automation moves the value again: undo
            // returns to the value before the gesture, redo to its end value.
            feedback->setValueNotifyingHost (feedback->convertTo0to1 (12.0f));
            drive->beginChangeGesture();
            drive->setValueNotifyingHost (drive->convertTo0to1 (8.0f));
            drive->endChangeGesture();
            const float driveBefore = 0.0f;
            for (int i = 0; i < 50; ++i)
                feedback->setValueNotifyingHost ((float) i / 50.0f);
            expect (p.getUndoManager().undo());
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kDrive)->load(), driveBefore, 0.01f);
            expect (! p.getUndoManager().canUndo(), "only the gesture should be undoable");
            expect (p.getUndoManager().redo());
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kDrive)->load(), 8.0f, 0.01f);
        }

        beginTest ("A preset load is one undo step");
        {
            AdvancedDelayProcessor p;
            auto& pm = p.getPresetManager();
            expect (pm.getAllPresets().size() > 1);
            setParam (p, ParamIDs::kFeedback, 7.0f);   // not a gesture: not undoable itself
            std::vector<float> before;
            for (auto* prm : p.getParameters())
                before.push_back (prm->getValue());

            pm.applyPreset (1);
            bool changed = false;
            for (size_t i = 0; i < before.size(); ++i)
                changed = changed || p.getParameters()[(int) i]->getValue() != before[i];
            expect (changed, "preset 1 should change something");

            expect (p.getUndoManager().undo());
            for (size_t i = 0; i < before.size(); ++i)
                expectWithinAbsoluteError (p.getParameters()[(int) i]->getValue(), before[i], 1.0e-6f,
                                           p.getParameters()[(int) i]->getName (64));
            expect (! p.getUndoManager().canUndo());
        }

        beginTest ("A/B slots are saved with the session");
        {
            AdvancedDelayProcessor p;
            setParam (p, ParamIDs::kFeedback, 10.0f);
            p.toggleAB();                                  // on B
            setParam (p, ParamIDs::kFeedback, 40.0f);

            juce::MemoryBlock state;
            p.getStateInformation (state);
            AdvancedDelayProcessor q;
            q.setStateInformation (state.getData(), (int) state.getSize());
            expect (! q.isStateA(), "should reload on B");
            expectWithinAbsoluteError (q.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 40.0f, 0.05f);
            q.toggleAB();                                  // back to A
            expectWithinAbsoluteError (q.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 10.0f, 0.05f);

            // Saving again does not nest A/B trees inside each other
            juce::MemoryBlock s2, s3;
            q.getStateInformation (s2);
            AdvancedDelayProcessor r;
            r.setStateInformation (s2.getData(), (int) s2.getSize());
            r.getStateInformation (s3);
            expect (s2 == s3, "A/B state not stable across round trips");
            auto xml = juce::AudioProcessor::getXmlFromBinary (s3.getData(), (int) s3.getSize());
            int abCount = 0;
            std::function<void (const juce::XmlElement&)> count = [&] (const juce::XmlElement& e)
            {
                if (e.hasTagName ("ABCompare")) ++abCount;
                for (auto* c : e.getChildIterator()) count (*c);
            };
            count (*xml);
            expectEquals (abCount, 1);
        }

        beginTest ("A/B toggle swaps and restores");
        {
            AdvancedDelayProcessor p;
            setParam (p, ParamIDs::kFeedback, 10.0f);
            p.toggleAB();      // now on B (B starts as default/unset -> keeps current)
            setParam (p, ParamIDs::kFeedback, 40.0f);
            p.toggleAB();      // back to A
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 10.0f, 0.05f);
            p.toggleAB();      // B again
            expectWithinAbsoluteError (p.getAPVTS().getRawParameterValue (ParamIDs::kFeedback)->load(), 40.0f, 0.05f);
        }
    }
};

static ProcessorTests processorTests;
