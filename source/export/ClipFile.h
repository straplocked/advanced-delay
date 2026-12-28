/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include "../dsp/TailPlayer.h"

/** Writes captured tails as audio files that stay where a song can find them. */
namespace ClipFile
{
    inline juce::File getFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Advanced Delay").getChildFile ("Tails");
    }

    /** Returns no file if it could not be written. `details` goes into the name. */
    inline juce::File write (const TailPlayer::Clip& clip, const juce::String& details, const juce::File& folder = getFolder())
    {
        if (clip.isEmpty() || ! folder.createDirectory())
            return {};
        const auto name = "Tail " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H.%M.%S") + (details.isEmpty() ? "" : " " + details);
        const auto file = folder.getNonexistentChildFile (juce::File::createLegalFileName (name), ".wav", false);
        bool complete = false;
        {
            std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
            if (stream == nullptr)
                return {};
            juce::WavAudioFormat format;
            const auto options = juce::AudioFormatWriterOptions {}.withSampleRate (clip.sampleRate)
                                                                  .withNumChannels (clip.audio.getNumChannels())
                                                                  .withBitsPerSample (24);
            if (auto writer = format.createWriterFor (stream, options))
                complete = writer->writeFromAudioSampleBuffer (clip.audio, 0, clip.audio.getNumSamples()) && writer->flush();
        }
        if (complete)
            return file;
        file.deleteFile();
        return {};
    }
}
