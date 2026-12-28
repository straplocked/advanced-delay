/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_core/juce_core.h>

namespace ParamIDs
{
    // Echoes
    constexpr const char* kSync       = "sync";
    constexpr const char* kLink       = "link";
    constexpr const char* kTimeL      = "time_l";
    constexpr const char* kTimeR      = "time_r";
    constexpr const char* kDivL       = "div_l";
    constexpr const char* kDivR       = "div_r";
    constexpr const char* kOffsetL    = "offset_l";
    constexpr const char* kOffsetR    = "offset_r";
    constexpr const char* kTimeMode   = "time_mode";
    constexpr const char* kFeedback   = "feedback";
    constexpr const char* kRouting    = "routing";
    constexpr const char* kReverse    = "reverse";
    constexpr const char* kPitch      = "pitch";
    constexpr const char* kSend       = "send";

    // Colour
    constexpr const char* kLowCut     = "low_cut";
    constexpr const char* kHighCut    = "high_cut";
    constexpr const char* kResonance  = "resonance";
    constexpr const char* kDrive      = "drive";
    constexpr const char* kDriveType  = "drive_type";
    constexpr const char* kSmear      = "smear";
    constexpr const char* kModRate    = "mod_rate";
    constexpr const char* kModDepth   = "mod_depth";
    constexpr const char* kModFilter  = "mod_filter";
    constexpr const char* kModShape   = "mod_shape";
    constexpr const char* kDuck       = "duck";
    constexpr const char* kDuckRelease = "duck_release";
    constexpr const char* kWidth      = "width";

    // Tail
    constexpr const char* kFreeze      = "freeze";
    constexpr const char* kTailReverse = "tail_reverse";
    constexpr const char* kTailLength  = "tail_length";
    constexpr const char* kTailPosition = "tail_position";
    constexpr const char* kTailPlay    = "tail_play";
    constexpr const char* kTailSpeed   = "tail_speed";
    constexpr const char* kTailFilter  = "tail_filter";
    constexpr const char* kTailQuantize = "tail_quantize";
    constexpr const char* kTailLayer   = "tail_layer";

    // Levels
    constexpr const char* kInputGain  = "input_gain";
    constexpr const char* kOutputGain = "output_gain";
    constexpr const char* kMix        = "mix";

    constexpr const char* kBypass      = "bypass";
    constexpr const char* kCompactMode = "compact_mode";

    //==========================================================================
    inline juce::StringArray getDivisionNames()
    {
        return { "1/64", "1/32T", "1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D",
                 "1/4", "1/2T", "1/4D", "1/2", "1/1T", "1/2D", "1/1" };
    }

    /** Length in quarter notes, in the order of the names. */
    inline double divisionToBeats (int index)
    {
        constexpr double beats[] = { 0.0625, 1.0 / 12.0, 0.125, 1.0 / 6.0, 0.1875, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0, 0.75,
                                     1.0, 4.0 / 3.0, 1.5, 2.0, 8.0 / 3.0, 3.0, 4.0 };
        return beats[juce::jlimit (0, (int) std::size (beats) - 1, index)];
    }

    // Order of DelayParameters::Routing
    inline juce::StringArray getRoutingNames()   { return { "Stereo", "Ping Pong", "Pong Ping", "Swap" }; }
    inline juce::StringArray getTimeModeNames()  { return { "Tape", "Fade" }; }
    // Order of DriveType
    inline juce::StringArray getDriveTypeNames() { return { "Tape", "Tube", "Grit", "Fold", "Lo-Fi" }; }
    // Order of DelayParameters::ModShape
    inline juce::StringArray getModShapeNames()  { return { "Sine", "Drift" }; }

    // Order of TailPlayer::Play
    inline juce::StringArray getTailPlayNames()  { return { "Loop", "Back & Forth", "Once" }; }
    inline juce::StringArray getTailLengthNames()
    {
        return { "Echo", "1/16", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" };
    }
    /** Quarter notes; 0 = one round of echoes. */
    inline double tailLengthToBeats (int index)
    {
        constexpr double beats[] = { 0.0, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
        return beats[juce::jlimit (0, (int) std::size (beats) - 1, index)];
    }
    inline juce::StringArray getTailQuantizeNames() { return { "Now", "1/16", "1/8", "1/4", "1 Bar" }; }
    inline double tailQuantizeToBeats (int index)
    {
        constexpr double beats[] = { 0.0, 0.25, 0.5, 1.0, 4.0 };
        return beats[juce::jlimit (0, (int) std::size (beats) - 1, index)];
    }
}
