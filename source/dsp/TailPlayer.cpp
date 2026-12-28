/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "TailPlayer.h"
#include "Interpolation.h"
#include "../utils/Constants.h"

void TailPlayer::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    columnLength = juce::jmax (1, juce::roundToInt (kColumnSeconds * sampleRate));
    // One more second than is ever read, for the clip that the window renders
    const int columns = (int) std::ceil ((Constants::kMaxTailSeconds + 1.0) * sampleRate / columnLength);
    size = (int64_t) columns * columnLength;
    for (auto& channel : memory)
        channel = std::vector<std::atomic<float>> ((size_t) size);
    for (auto& channel : peaks)
        channel = std::vector<std::atomic<float>> ((size_t) columns);

    holdStep = (float) (1.0 / (0.015 * sampleRate));
    declickDecay = (float) std::exp (-1.0 / (0.004 * sampleRate));
    speedStep = 1.0 - std::exp (-1.0 / (0.012 * sampleRate));
    layer.prepare (sampleRate, 10.0);
    reset();
}

void TailPlayer::reset()
{
    for (auto* set : { &memory, &peaks })
        for (auto& channel : *set)
            for (auto& x : channel)
                x.store (0.0f, std::memory_order_relaxed);
    written = 0;
    firstSound = -1;
    declick = last = columnPeak = {};
    lastWanted = target = frozen = false;
    wait = 0;
    hold = oldLevel = 0.0f;
    layer.jump (settings.layer ? 1.0f : 0.0f);
    publish();
}

void TailPlayer::set (const Settings& s, int samplesToGrid)
{
    settings = s;
    const double shortest = 0.005 * sampleRate, longest = Constants::kMaxTailSeconds * sampleRate;
    settings.length = juce::jlimit (shortest, longest, s.length);
    layer.set (s.layer ? 1.0f : 0.0f);
    if (s.freeze != lastWanted)
    {
        lastWanted = s.freeze;
        wait = samplesToGrid;
    }
    if (wait <= 0)
        target = lastWanted;
}

//==============================================================================
void TailPlayer::record (float left, float right)
{
    const auto slot = (size_t) (written % size);
    const float in[] = { left, right };
    for (size_t ch = 0; ch < 2; ++ch)
    {
        // After a freeze the recording goes on without a step
        const float x = in[ch] + declick[ch];
        declick[ch] = std::abs (declick[ch]) > 1.0e-7f ? declick[ch] * declickDecay : 0.0f;
        last[ch] = x;
        memory[ch][slot].store (x, std::memory_order_relaxed);
        columnPeak[ch] = std::max (columnPeak[ch], std::abs (x));
    }
    if (firstSound < 0 && std::max (std::abs (left), std::abs (right)) > 1.0e-5f)
        firstSound = written;

    if (++written % columnLength == 0)
    {
        const auto column = (size_t) (((written - 1) / columnLength) % (int64_t) peaks[0].size());
        for (size_t ch = 0; ch < 2; ++ch)
        {
            peaks[ch][column].store (columnPeak[ch], std::memory_order_relaxed);
            columnPeak[ch] = 0.0f;
        }
    }
}

float TailPlayer::read (int channel, double time) const
{
    const auto whole = (int64_t) std::floor (time);
    const auto at = [&] (int64_t i)
    {
        i = juce::jlimit (std::max<int64_t> (0, written - size), std::max<int64_t> (0, written - 1), i);
        return memory[(size_t) channel][(size_t) (i % size)].load (std::memory_order_relaxed);
    };
    const auto fraction = (float) (time - (double) whole);
    if (fraction == 0.0f)
        return at (whole);
    return interpolate (at (whole - 1), at (whole), at (whole + 1), at (whole + 2), fraction);
}

//==============================================================================
TailPlayer::Window TailPlayer::wantedWindow() const
{
    const double all = std::min ((double) (written - std::max<int64_t> (0, firstSound)), Constants::kMaxTailSeconds * sampleRate);
    const double length = std::min (settings.length, std::max (0.005 * sampleRate, all));
    const double room = std::max (0.0, all - length);
    return { (double) written - length - std::floor (room * settings.position), length };
}

void TailPlayer::engage()
{
    frozen = true;
    speed = settings.reverse ? -settings.ratio : settings.ratio;
    voice.window = wantedWindow();
    voice.play = settings.play;
    voice.bounce = 1.0;
    voice.at = settings.reverse ? voice.window.length : 0.0;
    oldLevel = 0.0f;
}

void TailPlayer::advance (Voice& v) const
{
    const double length = v.window.length;
    v.at += speed * v.bounce;
    switch (v.play)
    {
        case loop:
            while (v.at >= length)
                v.at -= length;
            while (v.at < 0.0)
                v.at += length;
            break;
        case backAndForth:
            if (v.at > length)
            {
                v.at = std::max (0.0, 2.0 * length - v.at);
                v.bounce = -v.bounce;
            }
            else if (v.at < 0.0)
            {
                v.at = std::min (length, -v.at);
                v.bounce = -v.bounce;
            }
            break;
        default:
            v.at = juce::jlimit (0.0, length, v.at);       // stays at the end until the direction changes
            break;
    }
}

void TailPlayer::playVoice (const Voice& v, float& left, float& right) const
{
    const double time = v.window.start + v.at;
    left = read (0, time);
    right = read (1, time);

    const float seam = seamLength (v);
    const auto toEnd = (float) (v.window.length - v.at);
    if (v.play == loop && toEnd < seam)
    {
        // Blend into what came before the start, which leads into the loop
        const float mix = 1.0f - toEnd / seam;
        left += mix * (read (0, time - v.window.length) - left);
        right += mix * (read (1, time - v.window.length) - right);
    }
    else if (v.play == once)
    {
        const float gain = juce::jlimit (0.0f, 1.0f, std::min ((float) v.at, toEnd) / seam);
        left *= gain;
        right *= gain;
    }
}

void TailPlayer::process (float& left, float& right)
{
    if (wait > 0 && --wait == 0)
        target = lastWanted;

    if (target && ! frozen)
    {
        // With too little to play (a session that opens frozen), listen first
        if (firstSound >= 0 && (double) (written - firstSound) >= settings.length)
            engage();
    }
    else if (! target && frozen)
    {
        frozen = false;
        declick[0] = last[0] - left;
        declick[1] = last[1] - right;
    }

    if (! frozen)
        record (left, right);

    hold = frozen ? std::min (1.0f, hold + holdStep) : std::max (0.0f, hold - holdStep);
    const float over = layer.next();
    if (hold <= 0.0f)
        return;

    if (frozen)
    {
        const auto wanted = wantedWindow();
        if (oldLevel <= 0.0f && (! (wanted == voice.window) || voice.play != settings.play))
        {
            oldVoice = voice;
            oldLevel = 1.0f;
            const bool restart = voice.play != settings.play && settings.play == once;
            voice.window = wanted;
            voice.play = settings.play;
            voice.bounce = 1.0;
            voice.at = restart ? (settings.reverse ? wanted.length : 0.0) : std::fmod (voice.at, wanted.length);
        }
    }

    speed += speedStep * ((settings.reverse ? -settings.ratio : settings.ratio) - speed);
    float tail[2];
    playVoice (voice, tail[0], tail[1]);
    advance (voice);
    if (oldLevel > 0.0f)
    {
        float old[2];
        playVoice (oldVoice, old[0], old[1]);
        advance (oldVoice);
        oldLevel = std::max (0.0f, oldLevel - holdStep);
        for (int ch = 0; ch < 2; ++ch)
            tail[ch] += oldLevel * (old[ch] - tail[ch]);
    }

    const float live = 1.0f - hold * (1.0f - over);
    left = live * left + hold * tail[0];
    right = live * right + hold * tail[1];
}

//==============================================================================
void TailPlayer::publish()
{
    const auto window = frozen ? voice.window : wantedWindow();
    shownFrozen = frozen;
    shownWritten = written;
    shownAvailable = std::min (firstSound < 0 ? 0 : written - firstSound, (int64_t) (Constants::kMaxTailSeconds * sampleRate));
    shownStart = window.start;
    shownLength = window.length;
    shownAt = voice.at;
    shownRatio = settings.ratio;
    shownReverse = settings.reverse;
    shownPlay = settings.play;
}

TailPlayer::View TailPlayer::getView() const
{
    View v;
    v.frozen = shownFrozen;
    const auto end = (double) shownWritten.load();
    v.available = (double) shownAvailable.load() / sampleRate;
    v.start = (end - shownStart) / sampleRate;
    v.length = shownLength / sampleRate;
    if (v.frozen)
        v.playhead = v.start - shownAt / sampleRate;
    return v;
}

float TailPlayer::getColumnPeak (int columnsBack, int channel) const
{
    const auto count = (int64_t) peaks[0].size();
    if (count == 0)
        return 0.0f;
    const int64_t column = shownWritten / columnLength - 1 - columnsBack;
    return column < 0 || columnsBack >= count ? 0.0f
                                              : peaks[(size_t) channel][(size_t) (column % count)].load (std::memory_order_relaxed);
}

TailPlayer::Clip TailPlayer::renderClip() const
{
    const int64_t end = shownWritten;
    const bool isFrozen = shownFrozen;
    double start = shownStart, length = shownLength;
    const auto at = [&] (int ch, int64_t i)
    {
        return i < 0 || i >= end ? 0.0f : memory[(size_t) ch][(size_t) (i % size)].load (std::memory_order_relaxed);
    };

    if (! isFrozen)
    {
        // Everything, without the silence before and after it
        const auto loud = [&] (int64_t i) { return std::max (std::abs (at (0, i)), std::abs (at (1, i))) > 0.0003f; };
        int64_t from = end - shownAvailable, to = end;
        while (from < to && ! loud (from))
            ++from;
        while (to > from && ! loud (to - 1))
            --to;
        start = (double) from;
        length = (double) (to - from);
    }
    if (length < 0.002 * sampleRate)
        return {};

    // Back and forth is one round trip, so that the clip loops
    const double ratio = shownRatio;
    const bool roundTrip = isFrozen && shownPlay == backAndForth, reverse = shownReverse;
    const int samples = (int) (length * (roundTrip ? 2.0 : 1.0) / ratio);
    Clip clip { juce::AudioBuffer<float> (2, samples), sampleRate };
    const int fade = juce::jlimit (1, juce::jmax (1, samples / 4), (int) (0.003 * sampleRate));
    for (int i = 0; i < samples; ++i)
    {
        double p = i * ratio;
        if (p > length)
            p = 2.0 * length - p;
        const double time = start + (reverse ? length - 1.0 - p : p);
        const auto whole = (int64_t) std::floor (time);
        const auto fraction = (float) (time - (double) whole);
        const float gain = std::min (1.0f, (float) std::min (i, samples - 1 - i) / (float) fade);
        for (int ch = 0; ch < 2; ++ch)
            clip.audio.setSample (ch, i, gain * interpolate (at (ch, whole - 1), at (ch, whole), at (ch, whole + 1), at (ch, whole + 2), fraction));
    }
    return clip;
}
