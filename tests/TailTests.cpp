/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "TestHelpers.h"
#include "export/ClipFile.h"

using namespace TestHelpers;
namespace ID = ParamIDs;

namespace
{
    constexpr float kEcho = 0, kHalfNote = 4, kBar = 5, kFourBars = 7;     // lengths
    constexpr int kSecond = 48000;

    /** One echo, no colour: what is captured is the input, 100 ms later. */
    Settings captureSettings (float length)
    {
        return { { ID::kSync, 0.0f }, { ID::kTimeL, 100.0f }, { ID::kFeedback, 0.0f }, { ID::kTailLength, length } };
    }
    constexpr int kDelay = 4800;
}

class TailTests : public juce::UnitTest
{
public:
    TailTests() : juce::UnitTest ("Tails", "AdvancedDelay") {}

    void runTest() override
    {
        testLoop();
        testReverseAndSpeed();
        testPlayModes();
        testWindow();
        testStart();
        testRelease();
        testClip();
        testFile();
    }

private:
    void testLoop()
    {
        beginTest ("Freeze holds the last bar, note for note, for as long as you like");
        Rig rig (captureSettings (kHalfNote));       // 1 s at 120 bpm
        const auto in = noise (3.0, 0.5f);
        rig.run (in);
        rig.set (ID::kFreeze, 1.0f);
        const auto out = rig.runSilence (60.0);
        expect (rig.tail().getView().frozen);
        // The loop starts with what was heard one second before the button
        const int start = 2 * kSecond - kDelay;
        const int skip = 1000, length = kSecond - 3000;
        expect (similarity (out, skip, in, start + skip, 1, length) > 0.999);
        expect (similarity (out, 59 * kSecond + skip, in, start + skip, 1, length) > 0.999, "after a minute");
        expectWithinAbsoluteError (levelDb (out, 59.0, 1.0), levelDb (in, 1.9, 1.0), 0.3);
        const float seam = pfs::test::maxSecondDifference (out, 0, 5 * kSecond - 2000, 5 * kSecond + 2000);
        const float usual = pfs::test::maxSecondDifference (out, 0, 5 * kSecond + 10000, 5 * kSecond + 30000);
        expect (seam < 1.6f * usual, "the seam clicks: " + juce::String (seam) + " against " + juce::String (usual));
    }

    void testReverseAndSpeed()
    {
        beginTest ("Reverse plays the held piece backwards, also when switched while it plays");
        {
            Rig rig (captureSettings (kHalfNote));
            const auto in = noise (3.0, 0.5f);
            rig.run (in);
            rig.set (ID::kTailReverse, 1.0f);
            rig.set (ID::kFreeze, 1.0f);
            const auto out = rig.runSilence (2.0);
            const int end = 3 * kSecond - kDelay;
            double best = 0.0;
            for (int shift = -3; shift <= 3; ++shift)
                best = std::max (best, similarity (out, 1000, in, end - 1000 + shift, -1, kSecond - 3000));
            expect (best > 0.99, juce::String (best));

            rig.set (ID::kTailReverse, 0.0f);
            const auto turned = rig.runSilence (1.0);
            best = 0.0;
            for (int at = end - kSecond; at < end - 12000; ++at)
                if (std::abs (in.getSample (0, at + 5) - turned.getSample (0, 10005)) < 0.02f)
                    best = std::max (best, similarity (turned, 10000, in, at, 1, 4000));
            expect (best > 0.98, "forwards again: " + juce::String (best));
        }
        beginTest ("Speed changes the pitch like tape");
        {
            Rig rig (captureSettings (kHalfNote));
            rig.run (sine (3.0, 1000.0, 0.4f));
            rig.set (ID::kTailSpeed, -12.0f);
            rig.set (ID::kFreeze, 1.0f);
            const auto out = rig.runSilence (1.5);
            expectWithinAbsoluteError (toneDb (out, 500.0, 0.3, 0.5), -8.0, 0.5);
            expect (toneDb (out, 1000.0, 0.3, 0.5) < -60.0);
        }
    }

    void testPlayModes()
    {
        beginTest ("Once plays a single time, Back & Forth turns round");
        {
            Rig rig (captureSettings (kHalfNote));
            rig.run (noise (3.0, 0.5f));
            rig.set (ID::kTailPlay, 2.0f);
            rig.set (ID::kFreeze, 1.0f);
            const auto out = rig.runSilence (3.0);
            expect (levelDb (out, 0.5, 0.3) > -30.0);
            expect (levelDb (out, 1.1, 1.0) < -100.0, "still sounds: " + juce::String (levelDb (out, 1.1, 1.0)));
            // Turning it round plays it again from its end
            rig.set (ID::kTailReverse, 1.0f);
            const auto back = rig.runSilence (3.0);
            expect (levelDb (back, 0.3, 0.3) > -30.0);
            expect (levelDb (back, 1.5, 1.0) < -100.0);
        }
        {
            Rig rig (captureSettings (kHalfNote));
            rig.run (noise (3.0, 0.5f));
            rig.set (ID::kTailPlay, 1.0f);
            rig.set (ID::kFreeze, 1.0f);
            const auto out = rig.runSilence (4.0);
            double best = 0.0;
            for (int shift = -3; shift <= 3; ++shift)
                best = std::max (best, similarity (out, kSecond + 1000, out, kSecond - 1000 + shift, -1, kSecond - 4000));
            expect (best > 0.99, juce::String (best));
        }
    }

    void testWindow()
    {
        beginTest ("Position and length pick another piece");
        Rig rig (captureSettings (kHalfNote));
        const auto in = noise (5.0, 0.5f);
        rig.run (in);
        rig.set (ID::kTailPosition, 100.0f);
        rig.set (ID::kFreeze, 1.0f);
        auto out = rig.runSilence (1.0);
        double best = 0.0;
        for (int at = 0; at < 2000; ++at)       // the oldest sound begins with the first echo
            best = std::max (best, similarity (out, 5000, in, 5000 + at - 1000, 1, 5000));
        expect (best > 0.99, juce::String (best));

        // Moving it while it plays does not click
        out = rig.host.run (silence (2.0), {}, [&] (int block) { rig.set (ID::kTailPosition, (float) std::abs (100 - block % 200)); });
        const float usual = pfs::test::maxSecondDifference (in, 0, 0, in.getNumSamples());
        expect (pfs::test::maxSecondDifference (out, 0, 0, out.getNumSamples()) < 1.5f * usual);

        // More than was ever heard
        rig.set (ID::kTailLength, kFourBars);
        rig.runSilence (1.0);
        const auto view = rig.tail().getView();
        expectWithinAbsoluteError (view.length, view.available, 0.001);
    }

    void testStart()
    {
        beginTest ("Start waits for the beat while the song plays");
        {
            Rig rig (captureSettings (kEcho));
            rig.set (ID::kTailQuantize, 3.0f);          // 1/4 = 24000 samples
            rig.run (noise (100 * 256 / kRate, 0.5f));  // to sample 25600
            rig.set (ID::kFreeze, 1.0f);
            auto in = noise (1.0, 0.5f, 5);
            const auto out = rig.run (in);
            const int beat = 48000 - 25600;
            // Live until the beat, then a loop of 100 ms
            expect (similarity (out, beat - 4000, in, beat - 4000 - kDelay, 1, 3900) > 0.99, "froze too early");
            expect (similarity (out, beat + 2000, out, beat + 2000 + kDelay, 1, 1800) > 0.99, "did not freeze on the beat");
        }
        {
            Rig rig (captureSettings (kEcho));
            rig.transport.playing = false;
            rig.set (ID::kTailQuantize, 4.0f);
            rig.run (noise (0.5, 0.5f));
            rig.set (ID::kFreeze, 1.0f);
            rig.runSilence (0.02);
            expect (rig.tail().getView().frozen, "a stopped song has no beat to wait for");
        }
        beginTest ("A session that opens frozen listens until it has something to hold");
        {
            auto settings = captureSettings (kHalfNote);
            settings.push_back ({ ID::kFreeze, 1.0f });
            Rig rig (settings);
            rig.runSilence (2.0);
            expect (! rig.tail().getView().frozen);
            rig.run (noise (2.0, 0.5f));
            expect (rig.tail().getView().frozen);
            expect (levelDb (rig.runSilence (2.0), 1.0, 1.0) > -30.0);
        }
    }

    void testRelease()
    {
        beginTest ("Letting go returns to the live echoes; Play over keeps them on top");
        Rig rig (captureSettings (kHalfNote));
        rig.run (sine (3.0, 200.0, 0.4f));
        rig.set (ID::kFreeze, 1.0f);
        auto out = rig.run (sine (1.0, 300.0, 0.4f));
        expect (toneDb (out, 200.0, 0.4, 0.5) > -9.0 && toneDb (out, 300.0, 0.4, 0.5) < -80.0);
        rig.set (ID::kTailLayer, 1.0f);
        out = rig.run (sine (1.0, 300.0, 0.4f));
        expect (toneDb (out, 200.0, 0.4, 0.5) > -9.0 && toneDb (out, 300.0, 0.4, 0.5) > -9.0);
        rig.set (ID::kFreeze, 0.0f);
        out = rig.run (sine (1.0, 300.0, 0.4f));
        expect (toneDb (out, 200.0, 0.4, 0.5) < -80.0 && toneDb (out, 300.0, 0.4, 0.5) > -9.0);
        // The recording went on without a click
        rig.set (ID::kFreeze, 1.0f);
        rig.set (ID::kTailLayer, 0.0f);
        rig.set (ID::kTailLength, kBar);
        out = rig.runSilence (2.0);
        expect (pfs::test::maxSecondDifference (out, 0, 1000, out.getNumSamples()) < 0.04f);
    }

    void testClip()
    {
        beginTest ("The clip is what plays");
        Rig rig (captureSettings (kHalfNote));
        const auto in = noise (3.0, 0.5f);
        rig.run (in);
        auto clip = rig.tail().renderClip();
        expectWithinAbsoluteError (clip.audio.getNumSamples(), 3 * kSecond - kDelay, 20, "everything so far, without the silence in front");
        expect (similarity (clip.audio, 2000, in, 2000 + (int) (in.getNumSamples() - kDelay - clip.audio.getNumSamples()), 1, kSecond) > 0.999);

        for (const bool reverse : { false, true })
            for (const float speed : { 0.0f, -12.0f })
            {
                Rig r (captureSettings (kHalfNote));
                r.run (in);
                r.set (ID::kTailReverse, reverse ? 1.0f : 0.0f);
                r.set (ID::kTailSpeed, speed);
                r.set (ID::kFreeze, 1.0f);
                const auto out = r.runSilence (2.0);
                clip = r.tail().renderClip();
                expectWithinAbsoluteError (clip.audio.getNumSamples(), speed < 0.0f ? 2 * kSecond : kSecond, 2);
                double best = 0.0;
                for (int shift = -4; shift <= 4; ++shift)
                    best = std::max (best, similarity (clip.audio, 2000, out, 2000 + shift, 1, 30000));
                expect (best > 0.99, juce::String (reverse ? "reversed " : "") + juce::String (speed) + ": " + juce::String (best));
            }

        Rig empty (captureSettings (kHalfNote));
        empty.runSilence (1.0);
        expect (empty.tail().renderClip().isEmpty());
    }

    void testFile()
    {
        beginTest ("Clips become files that open again");
        const auto folder = juce::File::createTempFile ("tails");
        Rig rig (captureSettings (kHalfNote));
        rig.run (noise (2.0, 0.5f));
        const auto clip = rig.tail().renderClip();
        const auto a = ClipFile::write (clip, "120 bpm reversed", folder), b = ClipFile::write (clip, "120 bpm reversed", folder);
        expect (a.existsAsFile() && b.existsAsFile() && a != b, "two files with names of their own");
        juce::WavAudioFormat format;
        std::unique_ptr<juce::AudioFormatReader> reader (format.createReaderFor (a.createInputStream().release(), true));
        expect (reader != nullptr);
        if (reader != nullptr)
        {
            expectEquals ((int) reader->lengthInSamples, clip.audio.getNumSamples());
            expectEquals (reader->sampleRate, kRate);
            Buffer loaded (2, clip.audio.getNumSamples());
            reader->read (&loaded, 0, loaded.getNumSamples(), 0, true, true);
            expect (similarity (loaded, 0, clip.audio, 0, 1, loaded.getNumSamples()) > 0.99999);
        }
        reader.reset();
        expect (ClipFile::write ({}, "", folder) == juce::File());
        folder.deleteRecursively();
    }
};

static TailTests tailTests;
