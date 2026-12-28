/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "../utils/Constants.h"
#include "../utils/ValueNames.h"

namespace ParameterLayout
{

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace Constants;
    using Range = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout] (const char* id, const juce::String& name, Range range, float def,
                               juce::AudioParameterFloatAttributes attributes = {})
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attributes));
    };
    auto addBool = [&layout] (const char* id, const juce::String& name, bool def)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    };
    auto addChoice = [&layout] (const char* id, const juce::String& name, const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };
    // Hosts show the same text as the knobs
    auto shown = [] (juce::String (*format) (double), float off = 0.0f)
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([format] (float v, int) { return format (v); })
            .withValueFromStringFunction ([off] (const juce::String& text) { return text.containsIgnoreCase ("off") ? off : ValueNames::parse (text); });
    };
    const Range percent (0.0f, 100.0f, 0.1f);
    const Range times (kMinTimeMs, kMaxTimeMs, 0.01f, 0.3f);
    const auto divisions = ParamIDs::getDivisionNames();
    const int dottedEighth = divisions.indexOf ("1/8D");

    // New parameters go to the end, so that hosts keep the order of the old ones.

    // ---- Echoes ----
    addBool (ParamIDs::kSync, "Sync", true);
    addBool (ParamIDs::kLink, "Link L/R", true);
    addFloat (ParamIDs::kTimeL, "Time Left", times, 375.0f, shown (ValueNames::time));
    addFloat (ParamIDs::kTimeR, "Time Right", times, 375.0f, shown (ValueNames::time));
    addChoice (ParamIDs::kDivL, "Note Left", divisions, dottedEighth);
    addChoice (ParamIDs::kDivR, "Note Right", divisions, dottedEighth);
    addFloat (ParamIDs::kOffsetL, "Offset Left", { -33.3f, 33.3f, 0.1f }, 0.0f, shown (ValueNames::signedPercent));
    addFloat (ParamIDs::kOffsetR, "Offset Right", { -33.3f, 33.3f, 0.1f }, 0.0f, shown (ValueNames::signedPercent));
    addChoice (ParamIDs::kTimeMode, "Time Change", ParamIDs::getTimeModeNames(), 0);
    addFloat (ParamIDs::kFeedback, "Feedback", { 0.0f, 120.0f, 0.1f }, 35.0f, shown (ValueNames::percent));
    addChoice (ParamIDs::kRouting, "Routing", ParamIDs::getRoutingNames(), 0);
    addBool (ParamIDs::kReverse, "Reverse Echoes", false);
    addFloat (ParamIDs::kPitch, "Pitch", { -12.0f, 12.0f, 0.01f }, 0.0f, shown (ValueNames::semitones));
    addBool (ParamIDs::kSend, "Send", true);

    // ---- Colour ----
    addFloat (ParamIDs::kLowCut, "Low Cut", { kMinLowCut, kMaxLowCut, 0.1f, 0.4f }, kMinLowCut, shown (ValueNames::lowCut, kMinLowCut));
    addFloat (ParamIDs::kHighCut, "High Cut", { kMinHighCut, kMaxHighCut, 1.0f, 0.35f }, kMaxHighCut, shown (ValueNames::highCut, kMaxHighCut));
    addFloat (ParamIDs::kResonance, "Resonance", percent, 0.0f, shown (ValueNames::percent));
    addFloat (ParamIDs::kDrive, "Drive", percent, 0.0f, shown (ValueNames::percent));
    addChoice (ParamIDs::kDriveType, "Drive Type", ParamIDs::getDriveTypeNames(), 0);
    addFloat (ParamIDs::kSmear, "Smear", percent, 0.0f, shown (ValueNames::percent));
    addFloat (ParamIDs::kModRate, "Mod Rate", { 0.05f, 10.0f, 0.01f, 0.4f }, 0.5f, shown (ValueNames::rate));
    addFloat (ParamIDs::kModDepth, "Mod Depth", percent, 0.0f, shown (ValueNames::percent));
    addFloat (ParamIDs::kModFilter, "Mod Filter", percent, 0.0f, shown (ValueNames::percent));
    addChoice (ParamIDs::kModShape, "Mod Shape", ParamIDs::getModShapeNames(), 0);
    addFloat (ParamIDs::kDuck, "Duck", percent, 0.0f, shown (ValueNames::percent));
    addFloat (ParamIDs::kDuckRelease, "Duck Release", { 20.0f, 2000.0f, 1.0f, 0.4f }, 250.0f, shown (ValueNames::time));
    addFloat (ParamIDs::kWidth, "Width", { 0.0f, 200.0f, 0.1f }, 100.0f, shown (ValueNames::percent));

    // ---- Tail ----
    addBool (ParamIDs::kFreeze, "Freeze", false);
    addBool (ParamIDs::kTailReverse, "Tail Reverse", false);
    addChoice (ParamIDs::kTailLength, "Tail Length", ParamIDs::getTailLengthNames(), 5);
    addFloat (ParamIDs::kTailPosition, "Tail Position", percent, 0.0f, shown (ValueNames::percent));
    addChoice (ParamIDs::kTailPlay, "Tail Play", ParamIDs::getTailPlayNames(), 0);
    addFloat (ParamIDs::kTailSpeed, "Tail Speed", { -24.0f, 24.0f, 0.01f }, 0.0f, shown (ValueNames::semitones));
    addFloat (ParamIDs::kTailFilter, "Tail Filter", { -100.0f, 100.0f, 0.1f }, 0.0f, shown (ValueNames::tailFilter));
    addChoice (ParamIDs::kTailQuantize, "Freeze On", ParamIDs::getTailQuantizeNames(), 0);
    addBool (ParamIDs::kTailLayer, "Play Over Tail", false);

    // ---- Levels, display ----
    addFloat (ParamIDs::kInputGain, "Input Gain", { kMinGainDB, kMaxGainDB, 0.01f }, 0.0f, shown (ValueNames::dB));
    addFloat (ParamIDs::kOutputGain, "Output Gain", { kMinGainDB, kMaxGainDB, 0.01f }, 0.0f, shown (ValueNames::dB));
    addFloat (ParamIDs::kMix, "Mix", percent, 30.0f, shown (ValueNames::percent));
    addBool (ParamIDs::kBypass, "Bypass", false);
    addBool (ParamIDs::kCompactMode, "Compact Mode", false);

    return layout;
}

} // namespace ParameterLayout
