/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "TestHelpers.h"

using namespace TestHelpers;
namespace ID = ParamIDs;

namespace
{
    float note (const char* name) { return (float) ID::getDivisionNames().indexOf (name); }
}

class DelayTests : public juce::UnitTest
{
public:
    DelayTests() : juce::UnitTest ("Echoes", "AdvancedDelay") {}

    void runTest() override
    {
        testTimes();
        testRouting();
        testTimeChanges();
        testFeedbackLimits();
        testTone();
        testDrive();
        testPitch();
        testReverse();
        testDuckingAndSend();
        testMix();
        testMono();
        testBypass();
    }

private:
    void expectSample (const Buffer& b, int ch, int at, float value, const juce::String& what, float tolerance = 0.002f)
    {
        expectWithinAbsoluteError (b.getSample (ch, at), value, tolerance, what);
    }

    void testTimes()
    {
        beginTest ("Echoes arrive on the sample, at every rate");
        for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            Rig rig ({ { ID::kDivL, note ("1/4") }, { ID::kFeedback, 50.0f } }, rate);
            const auto out = rig.run (impulse (1.6, 0, 0.5f, 0.5f, rate));
            const int beat = (int) (rate / 2);
            expectSample (out, 0, beat, 0.5f, "first");
            expectSample (out, 1, 2 * beat, 0.25f, "second");
            expectSample (out, 0, 3 * beat, 0.125f, "third");
            expectSample (out, 0, beat / 2, 0.0f, "nothing between");
        }
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kLink, 0.0f }, { ID::kTimeL, 100.0f }, { ID::kTimeR, 250.0f }, { ID::kFeedback, 0.0f } });
            const auto out = rig.run (impulse (0.5));
            expectSample (out, 0, 4800, 0.5f, "free left");
            expectSample (out, 1, 12000, 0.5f, "free right");
        }
        {
            Rig rig ({ { ID::kDivL, note ("1/8") }, { ID::kOffsetR, 10.0f }, { ID::kFeedback, 0.0f } });
            rig.transport.bpm = 100.0;
            const auto out = rig.run (impulse (0.5));
            expectSample (out, 0, 14400, 0.5f, "tempo of the song");
            expectSample (out, 1, 15840, 0.5f, "offset on a linked side");
        }
        {
            // The slowest song and the longest note must not run out of memory
            Rig rig ({ { ID::kDivL, note ("1/1") }, { ID::kFeedback, 0.0f } });
            rig.transport.bpm = 30.0;
            const auto out = rig.run (impulse (6.5));
            expectSample (out, 0, 288000, 0.5f, "limited to 6 s");
        }
    }

    void testRouting()
    {
        beginTest ("Ping pong alternates, swap exchanges the sides");
        const Settings base { { ID::kDivL, note ("1/8") }, { ID::kFeedback, 50.0f } };
        const auto echoes = [&] (DelayParameters::Routing routing, float left, float right)
        {
            Rig rig (base);
            rig.set (ID::kRouting, (float) routing);
            rig.host.prepare (kRate, 256);
            return rig.run (impulse (1.1, 0, left, right));
        };
        auto out = echoes (DelayParameters::pingPong, 0.5f, 0.5f);
        expectSample (out, 0, 12000, 0.5f, "left first");
        expectSample (out, 1, 12000, 0.0f, "right waits");
        expectSample (out, 1, 24000, 0.25f, "then right");
        expectSample (out, 0, 24000, 0.0f, "left waits");
        expectSample (out, 0, 36000, 0.125f, "left again");
        out = echoes (DelayParameters::pongPing, 0.5f, 0.5f);
        expectSample (out, 1, 12000, 0.5f, "right first");
        expectSample (out, 0, 24000, 0.25f, "then left");
        out = echoes (DelayParameters::swap, 0.5f, 0.0f);
        expectSample (out, 0, 12000, 0.5f, "own side");
        expectSample (out, 1, 24000, 0.25f, "other side");
        expectSample (out, 0, 24000, 0.0f, "not both");
    }

    void testTimeChanges()
    {
        beginTest ("A new time glides like tape or fades without a change of pitch");
        for (const bool tape : { true, false })
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 400.0f }, { ID::kFeedback, 0.0f }, { ID::kTimeMode, tape ? 0.0f : 1.0f } });
            const auto in = sine (3.0, 1000.0, 0.5f);
            const auto out = rig.run (in, [&] (int block)
            {
                if (block == 188)       // at 1 s
                    rig.set (ID::kTimeL, 200.0f);
            });
            const double during = toneDb (out, 1000.0, 1.05, 0.1), after = toneDb (out, 1000.0, 2.0, 0.5);
            expectWithinAbsoluteError (after, -6.0, 0.3);
            if (tape)
                expect (during < -20.0, "no glide: " + juce::String (during));
            else
                expectWithinAbsoluteError (during, -6.0, 0.5);

            const auto check = rig.run (impulse (0.4));
            expectSample (check, 0, 9600, 0.5f, "arrives at the new time", 0.05f);
        }
    }

    void testFeedbackLimits()
    {
        beginTest ("Feedback above 100 % builds up to a limit, for every drive");
        for (int type = -1; type < 5; ++type)
        {
            Rig rig ({ { ID::kDivL, note ("1/16") }, { ID::kFeedback, 120.0f }, { ID::kDrive, type < 0 ? 0.0f : 70.0f }, { ID::kDriveType, (float) juce::jmax (0, type) } });
            rig.run (noise (1.0, 0.8f));
            const auto out = rig.runSilence (20.0);
            const float peak = out.getMagnitude (0, out.getNumSamples());
            expect (peak < 2.5f && std::isfinite (peak), "type " + juce::String (type) + ": " + juce::String (peak));
            expect (levelDb (out, 19.0, 1.0) > -40.0, "type " + juce::String (type) + " dies");
        }

        beginTest ("Feedback below 100 % always dies away, also with full resonance");
        for (int type = -1; type < 5; ++type)
        {
            Rig rig ({ { ID::kDivL, note ("1/16") }, { ID::kFeedback, 80.0f }, { ID::kResonance, 100.0f }, { ID::kLowCut, 500.0f }, { ID::kHighCut, 900.0f },
                       { ID::kDrive, type < 0 ? 0.0f : 100.0f }, { ID::kDriveType, (float) juce::jmax (0, type) }, { ID::kSmear, 100.0f } });
            rig.run (noise (1.0, 0.5f));
            const auto out = rig.runSilence (14.0);
            expect (levelDb (out, 13.0, 1.0) < -80.0, "type " + juce::String (type) + ": " + juce::String (levelDb (out, 13.0, 1.0)));
        }
    }

    void testTone()
    {
        beginTest ("Without filters the 20th echo is as bright as the first");
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 100.0f }, { ID::kFeedback, 100.0f } });
            const auto out = rig.run ([] { auto b = silence (2.2); auto tone = sine (0.05, 15000.0, 0.5f); for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, tone, ch, 0, tone.getNumSamples()); return b; }());
            expectWithinAbsoluteError (levelDb (out, 2.0, 0.05), levelDb (out, 0.1, 0.05), 0.05);
        }
        beginTest ("The cuts work on every repeat");
        {
            const auto fall = [] (double hz, Settings settings)
            {
                settings.insert (settings.end(), { { ID::kSync, 0.0f }, { ID::kTimeL, 200.0f }, { ID::kFeedback, 100.0f } });
                Rig rig (settings);
                auto in = silence (0.7);
                const auto tone = sine (0.18, hz, 0.4f);
                for (int ch = 0; ch < 2; ++ch)
                    in.copyFrom (ch, 0, tone, ch, 0, tone.getNumSamples());
                const auto out = rig.run (in);
                return toneDb (out, hz, 0.45, 0.1) - toneDb (out, hz, 0.25, 0.1);
            };
            expectWithinAbsoluteError (fall (4000.0, { { ID::kHighCut, 2000.0f } }), -12.3, 1.5);
            expectWithinAbsoluteError (fall (250.0, { { ID::kLowCut, 500.0f } }), -12.3, 1.5);
            expectWithinAbsoluteError (fall (1000.0, { { ID::kLowCut, 100.0f }, { ID::kHighCut, 10000.0f } }), 0.0, 0.3);
        }
    }

    void testDrive()
    {
        beginTest ("Drive adds harmonics and keeps the level");
        for (int type = 0; type < 5; ++type)
        {
            const auto name = ID::getDriveTypeNames()[type];
            const auto play = [&] (float drive)
            {
                Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 50.0f }, { ID::kFeedback, 0.0f }, { ID::kDrive, drive }, { ID::kDriveType, (float) type } });
                return rig.run (sine (1.0, 440.0, 0.3f));
            };
            const auto clean = play (0.0f), driven = play (60.0f);
            expectWithinAbsoluteError (levelDb (driven, 0.3, 0.6), levelDb (clean, 0.3, 0.6), 4.0, name);
            expect (toneDb (clean, 1320.0, 0.3, 0.6) < -100.0);
            double harmonics = std::max (toneDb (driven, 1320.0, 0.3, 0.6), toneDb (driven, 880.0, 0.3, 0.6));
            if (type == (int) DriveType::LoFi)      // mirrors at its own low sample rate instead
                harmonics = toneDb (driven, 24000.0 * std::pow (8.0, -0.6) - 440.0, 0.3, 0.6);
            expect (harmonics > -45.0, name + ": " + juce::String (harmonics));
        }

        beginTest ("The curves do not alias into the audible range");
        for (int type = 0; type < 3; ++type)
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 50.0f }, { ID::kFeedback, 0.0f }, { ID::kDrive, 50.0f }, { ID::kDriveType, (float) type } });
            const auto out = rig.run (sine (1.0, 7000.0, 0.3f));
            // The 5th and the 7th harmonic (35 and 49 kHz) fold to 13 and 1 kHz without oversampling
            expect (toneDb (out, 13000.0, 0.3, 0.6) < -50.0, ID::getDriveTypeNames()[type] + " 13k " + juce::String (toneDb (out, 13000.0, 0.3, 0.6)));
        }

        beginTest ("Turning the drive and the pitch up and down leaves no clicks");
        {
            // One echo: with feedback the overtones themselves would look like clicks
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 50.0f }, { ID::kFeedback, 0.0f } });
            const auto out = rig.run (sine (3.0, 110.0, 0.4f), [&] (int block)
            {
                if (block > 100)
                    rig.set (ID::kDrive, block % 200 < 100 ? 40.0f : 0.0f);
            });
            const float worst = pfs::test::maxSecondDifference (out, 0, 10000, out.getNumSamples());
            expect (worst < 0.012f, "drive: " + juce::String (worst));
        }
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 200.0f }, { ID::kFeedback, 0.0f } });
            const auto out = rig.run (sine (3.0, 110.0, 0.4f), [&] (int block)
            {
                if (block > 100)
                    rig.set (ID::kPitch, block % 100 < 50 ? 12.0f : -12.0f);
            });
            const float worst = pfs::test::maxSecondDifference (out, 0, 12000, out.getNumSamples());
            expect (worst < 0.012f, "pitch: " + juce::String (worst));
        }

        beginTest ("Another drive type comes in without a step");
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 50.0f }, { ID::kFeedback, 0.0f }, { ID::kDrive, 80.0f } });
            const auto out = rig.run (sine (3.0, 220.0, 0.4f), [&] (int block)
            {
                if (block > 100 && block % 100 == 0)
                    rig.set (ID::kDriveType, (float) ((block / 100) % 4));
            });
            const float steady = pfs::test::maxSecondDifference (out, 0, 10000, 24000);
            const float worst = pfs::test::maxSecondDifference (out, 0, 24000, out.getNumSamples());
            expect (worst < std::max (0.03f, 3.0f * steady), juce::String (worst) + " against " + juce::String (steady));
        }
    }

    void testPitch()
    {
        beginTest ("Pitch moves every repeat by the same interval");
        Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 500.0f }, { ID::kFeedback, 100.0f }, { ID::kPitch, 12.0f } });
        auto in = silence (1.6);
        const auto tone = sine (0.45, 400.0, 0.4f);
        for (int ch = 0; ch < 2; ++ch)
            in.copyFrom (ch, 0, tone, ch, 0, tone.getNumSamples());
        const auto out = rig.run (in);
        const double first = toneDb (out, 800.0, 0.6, 0.25), second = toneDb (out, 1600.0, 1.1, 0.25);
        expect (first > -14.0 && toneDb (out, 400.0, 0.6, 0.25) < first - 20.0, "first echo: " + juce::String (first));
        expect (second > -20.0 && toneDb (out, 800.0, 1.1, 0.25) < second - 15.0, "second echo: " + juce::String (second));
    }

    void testReverse()
    {
        beginTest ("Reverse plays each stretch backwards");
        const int chunk = 24000;
        Rig rig ({ { ID::kDivL, note ("1/4") }, { ID::kFeedback, 0.0f }, { ID::kReverse, 1.0f } });
        const auto in = noise (3.0, 0.5f);
        const auto out = rig.run (in);
        // Between 1 s and 1.5 s it plays 0.5 s to 1 s from the end
        const int from = 2 * chunk + 2000, length = chunk - 4000;
        double best = 0.0;
        for (int shift = -30; shift <= 30; ++shift)
            best = std::max (best, similarity (out, from, in, 2 * chunk - 2000 + shift, -1, length));
        expect (best > 0.99, juce::String (best));

        beginTest ("Reversed twice is forwards again");
        Rig again ({ { ID::kDivL, note ("1/4") }, { ID::kFeedback, 100.0f }, { ID::kReverse, 1.0f } });
        const auto echoed = again.run ([] { auto b = silence (3.0); const auto n = noise (0.5, 0.5f); for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, n, ch, 0, n.getNumSamples()); return b; }());
        const auto original = noise (0.5, 0.5f);
        best = 0.0;
        for (int shift = -60; shift <= 60; ++shift)
            best = std::max (best, similarity (echoed, 2 * chunk + 3000, original, 3000 + shift, 1, chunk - 6000));
        expect (best > 0.98, juce::String (best));
    }

    void testDuckingAndSend()
    {
        beginTest ("Duck lowers the echoes while sound comes in");
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 300.0f }, { ID::kFeedback, 90.0f }, { ID::kDuck, 60.0f }, { ID::kDuckRelease, 100.0f } });
            Rig plain ({ { ID::kSync, 0.0f }, { ID::kTimeL, 300.0f }, { ID::kFeedback, 90.0f } });
            auto in = silence (2.0);
            const auto tone = sine (1.0, 300.0, 0.5f);
            for (int ch = 0; ch < 2; ++ch)
                in.copyFrom (ch, 0, tone, ch, 0, tone.getNumSamples());
            const auto ducked = rig.run (in), usual = plain.run (in);
            expectWithinAbsoluteError (levelDb (ducked, 0.6, 0.3) - levelDb (usual, 0.6, 0.3), -18.0, 1.5);
            expectWithinAbsoluteError (levelDb (ducked, 1.8, 0.2) - levelDb (usual, 1.8, 0.2), 0.0, 0.5);
        }
        beginTest ("Send off lets the echoes ring and takes nothing new");
        {
            Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 100.0f }, { ID::kFeedback, 0.0f }, { ID::kSend, 0.0f } });
            expect (rig.run (sine (0.5, 300.0, 0.5f)).getMagnitude (0, 24000) < 1.0e-6f);
            rig.set (ID::kSend, 1.0f);
            rig.run (sine (0.5, 300.0, 0.5f));
            rig.set (ID::kSend, 0.0f);
            const auto out = rig.run (sine (0.5, 300.0, 0.5f));
            expect (levelDb (out, 0.0, 0.09) > -12.0, "the last echo still sounds");
            expect (levelDb (out, 0.3, 0.1) < -80.0, "then it is quiet");
        }
    }

    void testMix()
    {
        beginTest ("Mix: the dry sound is untouched up to 50 %, and gone at 100 %");
        for (const auto& [mix, dry, wet] : { std::tuple<float, float, float> { 0.0f, 1.0f, 0.0f }, { 25.0f, 1.0f, 0.5f }, { 50.0f, 1.0f, 1.0f }, { 75.0f, 0.5f, 1.0f }, { 100.0f, 0.0f, 1.0f } })
        {
            Rig rig ({ { ID::kDivL, note ("1/8") }, { ID::kFeedback, 0.0f }, { ID::kMix, mix } });
            const auto out = rig.run (impulse (0.4));
            expectSample (out, 0, 0, 0.5f * dry, "dry at " + juce::String (mix), 1.0e-5f);
            expectSample (out, 0, 12000, 0.5f * wet, "wet at " + juce::String (mix), 1.0e-3f);
        }
    }

    void testBypass()
    {
        beginTest ("Old echoes do not come back after a bypass");
        Rig rig ({ { ID::kSync, 0.0f }, { ID::kTimeL, 500.0f }, { ID::kFeedback, 50.0f } });
        rig.run (noise (1.0, 0.5f));
        rig.host.setBypassed (true);
        rig.runSilence (8.0);
        rig.host.setBypassed (false);
        expect (rig.runSilence (1.0).getMagnitude (0, 48000) < 0.001f);
    }

    void testMono()
    {
        beginTest ("On a mono track every echo of a ping pong is heard");
        for (const bool pingPong : { false, true })
        {
            Rig rig ({ { ID::kDivL, note ("1/8") }, { ID::kFeedback, 50.0f }, { ID::kRouting, pingPong ? 1.0f : 0.0f } });
            expect (rig.host.setLayout (juce::AudioChannelSet::mono()));
            rig.host.prepare (kRate, 256);
            juce::AudioBuffer<float> in (1, 40000);
            in.clear();
            in.setSample (0, 0, 0.5f);
            const auto out = rig.run (in);
            expectSample (out, 0, 12000, 0.5f, "first");
            expectSample (out, 0, 24000, 0.25f, "second");
            expectSample (out, 0, 36000, 0.125f, "third");
        }
    }
};

static DelayTests delayTests;
