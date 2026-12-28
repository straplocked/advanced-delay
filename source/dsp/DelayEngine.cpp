/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "DelayEngine.h"
#include "../utils/Constants.h"

namespace
{
    /** Straight up to full scale, then it bends and never passes +6 dB. Holds
        feedback above 100 %. */
    float ceiling (float x)
    {
        const float a = std::abs (x);
        return a <= 1.0f ? x : std::copysign (1.0f + std::tanh (a - 1.0f), x);
    }

    double samplesToGrid (double beat, double grid, double samplesPerBeat)
    {
        const double left = std::ceil (beat / grid - 1.0e-6) * grid - beat;
        return std::max (0.0, left) * samplesPerBeat;
    }
}

void DelayEngine::prepare (double newSampleRate, int, int channels)
{
    sampleRate = newSampleRate;
    numChannels = channels;
    const int reach = (int) ((Constants::kMaxDelaySeconds * EchoReader::kReach + 0.2) * sampleRate);
    for (auto& m : memory)
        m.prepare (reach);
    for (auto& r : readers)
        r.prepare (sampleRate);
    for (auto& d : drive)
        d.prepare (sampleRate);
    filter.prepare (sampleRate);
    tailFilter.prepare (sampleRate);
    smear.prepare (sampleRate);
    modulator.prepare (sampleRate);
    tail.prepare (sampleRate);
    inputPeakLength = juce::jmax (1, juce::roundToInt (TailPlayer::kColumnSeconds * sampleRate));

    for (auto* s : { &send, &feedback, &smearAmount, &width, &dryGain, &wetGain, &inputGain, &outputGain, &monoGain,
                     &driveSetting, &wobble, &filterMove, &lowCut, &highCut, &resonance, &tailTone })
        s->prepare (sampleRate, 20.0);
    for (auto* s : { &driveAmount, &driveGain, &driveMakeUp })
        s->prepare (sampleRate, 5.0);
    duckGain.prepare (sampleRate, 5.0);
    for (auto* matrix : { &inputRoute, &feedbackRoute })
        for (auto& row : *matrix)
            for (auto& s : row)
                s.prepare (sampleRate, 20.0);
    reset();
}

void DelayEngine::reset()
{
    for (auto& m : memory)
        m.clear();
    for (auto& r : readers)
        r.reset();
    for (auto& d : drive)
        d.reset();
    filter.reset();
    tailFilter.reset();
    smear.reset();
    modulator.reset();
    tail.reset();
    controlCounter = 0;
    duckEnvelope = 0.0f;
    duckGain.jump (1.0f);
    for (auto& channel : inputPeaks)
        for (auto& x : channel)
            x.store (0.0f, std::memory_order_relaxed);
    inputPeak = {};
    inputPeakCount = 0;
    first = true;
}

DelayEngine::HostTime DelayEngine::readHost (juce::AudioPlayHead* playHead)
{
    HostTime t;
    if (playHead != nullptr)
        if (const auto position = playHead->getPosition())
        {
            t.bpm = juce::jlimit (20.0, 999.0, position->getBpm().orFallback (120.0));
            t.playing = position->getIsPlaying() && position->getPpqPosition().hasValue();
            t.beat = position->getPpqPosition().orFallback (0.0);
        }
    return t;
}

//==============================================================================
void DelayEngine::startBlock (const HostTime& host)
{
    using P = DelayParameters;
    const double samplesPerBeat = 60.0 / host.bpm * sampleRate;
    const double ratio = std::exp2 ((double) params.pitch / 12.0);
    std::array<double, 2> times {};
    for (int ch = 0; ch < 2; ++ch)
    {
        const double seconds = juce::jlimit (0.001, Constants::kMaxDelaySeconds, params.getSeconds (ch, host.bpm));
        const double samples = std::round (seconds * sampleRate);       // whole samples keep every repeat bright
        times[(size_t) ch] = samples;
        shownSeconds[(size_t) ch] = (float) seconds;

        EchoReader::Settings s;
        s.delay = std::max (3.0, samples - DriveStage::kLatency);
        s.chunk = samples;
        s.tape = params.timeMode == P::tape;
        s.reverse = params.reverse;
        s.ratio = ratio;
        auto& reader = readers[(size_t) ch];
        reader.set (s);
        if (params.reverse && params.sync && host.playing)
            reader.alignReverse (std::fmod (std::max (0.0, host.beat) * samplesPerBeat, samples));
    }
    shownTempo = (float) host.bpm;

    // One round of echoes: both sides of a ping pong
    const double round = params.isPingPong() ? times[0] + times[1] : std::max (times[0], times[1]);
    TailPlayer::Settings t;
    t.freeze = params.freeze;
    t.reverse = params.tailReverse;
    const double beats = ParamIDs::tailLengthToBeats (params.tailLength);
    t.length = beats > 0.0 ? std::round (beats * samplesPerBeat) : round;
    while (t.length > Constants::kMaxTailSeconds * sampleRate)      // very slow songs: stay on the beat
        t.length *= 0.5;
    t.position = params.tailPosition * 0.01f;
    t.play = params.tailPlay;
    t.ratio = std::exp2 ((double) params.tailSpeed / 12.0);
    t.layer = params.tailLayer;
    const double grid = ParamIDs::tailQuantizeToBeats (params.tailQuantize);
    tail.set (t, grid > 0.0 && host.playing ? (int) samplesToGrid (host.beat, grid, samplesPerBeat) : 0);

    // Until the echoes have fallen by 60 dB
    const double loop = params.feedback * 0.01;
    tailSeconds = params.freeze || loop >= 0.99 ? 120.0
                                                : std::min (120.0, round / sampleRate * (1.0 + (loop > 0.001 ? -3.0 / std::log10 (loop) : 0.0)));

    const float mix = params.mix * 0.01f;
    send.set (params.send ? 1.0f : 0.0f);
    feedback.set ((float) loop);
    smearAmount.set (params.smear * 0.01f);
    width.set (params.width * 0.01f);
    dryGain.set (std::min (1.0f, 2.0f - 2.0f * mix));
    wetGain.set (std::min (1.0f, 2.0f * mix));
    inputGain.set (juce::Decibels::decibelsToGain (params.inputGain));
    outputGain.set (juce::Decibels::decibelsToGain (params.outputGain));
    monoGain.set (params.isPingPong() ? 1.0f : 0.5f);
    lowCut.set (std::log2 (params.lowCut));
    highCut.set (std::log2 (params.highCut));
    resonance.set (params.resonance * 0.01f);
    filterMove.set (params.modFilter * 0.01f);
    tailTone.set (params.tailFilter * 0.01f);

    // The same setting sounds equally strong at every rate: up to 35 cents
    const float depth = params.modDepth * 0.01f;
    const double cycles = juce::MathConstants<double>::twoPi * params.modRate / sampleRate;
    wobble.set ((float) std::min (0.01 * sampleRate, 0.02 * depth * depth / cycles));

    // Another curve comes in with the drive at 0
    const auto wantedType = (DriveType) params.driveType;
    driveSetting.set (wantedType == driveType || first ? params.drive * 0.01f : 0.0f);
    setRouting();

    if (first)
    {
        driveType = wantedType;
        for (auto* s : { &send, &feedback, &smearAmount, &width, &dryGain, &wetGain, &inputGain, &outputGain, &monoGain,
                         &driveSetting, &wobble, &filterMove, &lowCut, &highCut, &resonance, &tailTone })
            s->jump (s->getTarget());
        for (auto* matrix : { &inputRoute, &feedbackRoute })
            for (auto& row : *matrix)
                for (auto& s : row)
                    s.jump (s.getTarget());
        updateControls();
        for (auto* s : { &driveAmount, &driveGain, &driveMakeUp })
            s->jump (s->getTarget());
        first = false;
    }
}

void DelayEngine::setRouting()
{
    using P = DelayParameters;
    float in[2][2] = { { 1.0f, 0.0f }, { 0.0f, 1.0f } }, back[2][2] = { { 1.0f, 0.0f }, { 0.0f, 1.0f } };     // [to][from]
    if (params.routing != P::stereo)
    {
        back[0][0] = back[1][1] = 0.0f;
        back[0][1] = back[1][0] = 1.0f;
    }
    if (params.isPingPong())
    {
        // Everything enters on one side
        const int side = params.routing == P::pingPong ? 0 : 1;
        in[side][0] = in[side][1] = 0.5f;
        in[1 - side][0] = in[1 - side][1] = 0.0f;
    }
    for (size_t to = 0; to < 2; ++to)
        for (size_t from = 0; from < 2; ++from)
        {
            inputRoute[to][from].set (in[to][from]);
            feedbackRoute[to][from].set (back[to][from]);
        }
}

/** Runs every few samples, always at the same distance, so that the sound does
    not depend on the block size of the host. */
void DelayEngine::updateControls()
{
    const float setting = driveSetting.get();
    if (setting <= 0.0005f && (DriveType) params.driveType != driveType)
        driveType = (DriveType) params.driveType;
    const float gain = DriveCurve::inputGain (driveType, setting);
    driveAmount.set (juce::jlimit (0.0f, 1.0f, setting / 0.04f));
    driveGain.set (gain);
    driveMakeUp.set (DriveCurve::makeUp (gain));

    // Both channels share the movement of the filter
    const float move = filterMove.get() * modulator.get (0) * 2.0f;         // octaves
    filter.set (juce::jlimit (Constants::kMinLowCut, 8000.0f, std::exp2 (lowCut.get())),
                juce::jlimit (60.0f, Constants::kMaxHighCut, std::exp2 (highCut.get() + move - std::abs (filterMove.get()))),
                resonance.get());
    loopLoudest = filter.getLoudestGain();

    const float tone = tailTone.get();
    tailFilter.set (tone > 0.0f ? 20.0f * std::pow (300.0f, tone) : 20.0f,
                    tone < 0.0f ? 20000.0f * std::pow (0.006f, -tone) : 20000.0f, 0.15f);

    // Ducking follows the dry sound: from -45 dB on, all of it at -15 dB
    const float level = juce::Decibels::gainToDecibels (duckEnvelope, -100.0f);
    const float reduction = params.duck * 0.01f * 30.0f * juce::jlimit (0.0f, 1.0f, (level + 45.0f) / 30.0f);
    duckGain.set (juce::Decibels::decibelsToGain (-reduction));
    shownDuck.store (-reduction, std::memory_order_relaxed);
}

//==============================================================================
void DelayEngine::process (juce::AudioBuffer<float>& buffer, juce::AudioPlayHead* playHead)
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0)
        return;
    startBlock (readHost (playHead));

    const bool isStereo = buffer.getNumChannels() > 1 && numChannels > 1;
    float* channels[] = { buffer.getWritePointer (0), isStereo ? buffer.getWritePointer (1) : nullptr };
    const bool drift = params.modShape == DelayParameters::drift;
    const float duckRelease = (float) std::exp (-1.0 / (0.001 * params.duckRelease * sampleRate));
    const float duckAttack = (float) std::exp (-1.0 / (0.003 * sampleRate));

    MeterPeaks inPeaks, outPeaks;
    for (int i = 0; i < numSamples; ++i)
    {
        for (auto* s : { &driveSetting, &filterMove, &lowCut, &highCut, &resonance, &tailTone })
            s->next();
        modulator.advance (params.modRate, drift);
        if (--controlCounter <= 0)
        {
            controlCounter = kControlInterval;
            updateControls();
        }

        const float gainIn = inputGain.next();
        const float in[] = { channels[0][i] * gainIn, isStereo ? channels[1][i] * gainIn : channels[0][i] * gainIn };
        inPeaks.add (in[0], in[1]);
        pushInputPeak (in[0], in[1]);
        const float loud = std::max (std::abs (in[0]), std::abs (in[1]));
        duckEnvelope = loud + (loud > duckEnvelope ? duckAttack : duckRelease) * (duckEnvelope - loud);

        // ---- Read the echoes and colour them ----
        const float amount = driveAmount.next(), driveIn = driveGain.next(), makeUp = driveMakeUp.next();
        const float smearing = smearAmount.next(), wobbling = wobble.next();
        float echo[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto c = (size_t) ch;
            const double swing = std::min ((double) wobbling, 0.4 * readers[c].getCurrentDelay());
            float x = readers[c].next (memory[c], swing * modulator.get (ch));
            x = filter.process (ch, x);
            x = drive[c].process (x, driveType, amount, driveIn, driveSetting.get());
            echo[ch] = smear.process (ch, x, smearing);
        }

        // ---- Feed them back ----
        const float back = feedback.next() / loopLoudest, open = send.next();
        for (size_t to = 0; to < 2; ++to)
        {
            const float fresh = inputRoute[to][0].next() * in[0] + inputRoute[to][1].next() * in[1];
            const float repeat = feedbackRoute[to][0].next() * echo[0] + feedbackRoute[to][1].next() * echo[1];
            float x = ceiling (open * fresh + back * repeat);
            if (std::abs (x) < 1.0e-15f)
                x = 0.0f;
            memory[to].write (x);
        }

        // ---- Tail, width, ducking, mix ----
        float wet[] = { echo[0] * makeUp, echo[1] * makeUp };
        tail.process (wet[0], wet[1]);
        wet[0] = tailFilter.process (0, wet[0]);
        wet[1] = tailFilter.process (1, wet[1]);

        const float mid = 0.5f * (wet[0] + wet[1]), side = 0.5f * (wet[0] - wet[1]) * width.next();
        const float wetLevel = wetGain.next() * duckGain.next(), dryLevel = dryGain.next(), gainOut = outputGain.next();
        const float monoLevel = monoGain.next();
        float out[2];
        if (isStereo)
        {
            out[0] = gainOut * (dryLevel * in[0] + wetLevel * (mid + side));
            out[1] = gainOut * (dryLevel * in[1] + wetLevel * (mid - side));
            channels[1][i] = out[1];
        }
        else
        {
            out[0] = out[1] = gainOut * (dryLevel * in[0] + wetLevel * 2.0f * mid * monoLevel);
        }
        channels[0][i] = out[0];
        outPeaks.add (out[0], out[1]);
    }
    tail.publish();
    meters.push (inPeaks, outPeaks, shownDuck.load (std::memory_order_relaxed));
}

void DelayEngine::pushInputPeak (float left, float right)
{
    inputPeak[0] = std::max (inputPeak[0], std::abs (left));
    inputPeak[1] = std::max (inputPeak[1], std::abs (right));
    if (++inputPeakCount < inputPeakLength)
        return;
    const auto column = inputColumn.load (std::memory_order_relaxed);
    for (size_t ch = 0; ch < 2; ++ch)
        inputPeaks[ch][(size_t) (column % kInputColumns)].store (inputPeak[ch], std::memory_order_relaxed);
    inputColumn.store (column + 1, std::memory_order_release);
    inputPeak = {};
    inputPeakCount = 0;
}

float DelayEngine::getInputPeak (int columnsBack, int channel) const
{
    const auto column = inputColumn.load (std::memory_order_acquire) - 1 - columnsBack;
    return column < 0 || columnsBack >= kInputColumns ? 0.0f
        : inputPeaks[(size_t) channel][(size_t) (column % kInputColumns)].load (std::memory_order_relaxed);
}
