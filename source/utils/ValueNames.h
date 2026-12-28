/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <pfs_core/pfs_core.h>
#include "Constants.h"

/** How values are written, for the knobs and for the host. */
namespace ValueNames
{
    inline juce::String percent (double v) { return juce::String (juce::roundToInt (v)) + "%"; }
    inline juce::String dB (double v)      { return pfs::ValueText::fixed (v, 1) + " dB"; }

    inline juce::String signedPercent (double v)
    {
        const auto text = pfs::ValueText::fixed (v, 1);
        return (v > 0.0 && text != "0.0" ? "+" : "") + text + "%";
    }

    inline juce::String semitones (double v)
    {
        const auto text = pfs::ValueText::fixed (v, std::abs (v - std::round (v)) < 0.005 ? 0 : 2);
        return (v > 0.0 && text != "0" ? "+" : "") + text + " st";
    }

    inline juce::String time (double ms)
    {
        if (ms >= 1000.0)
            return pfs::ValueText::fixed (ms / 1000.0, 2) + " s";
        return pfs::ValueText::fixed (ms, ms < 100.0 ? 1 : 0) + " ms";
    }

    inline juce::String rate (double hz) { return pfs::ValueText::fixed (hz, 2) + " Hz"; }

    inline juce::String frequency (double hz)
    {
        return hz >= 1000.0 ? pfs::ValueText::fixed (hz / 1000.0, hz >= 9950.0 ? 0 : 1) + " kHz"
                            : juce::String (juce::roundToInt (hz)) + " Hz";
    }
    inline juce::String lowCut (double hz)  { return hz <= Constants::kMinLowCut * 1.01 ? juce::String ("Off") : frequency (hz); }
    inline juce::String highCut (double hz) { return hz >= Constants::kMaxHighCut * 0.99 ? juce::String ("Off") : frequency (hz); }

    inline juce::String tailFilter (double v)
    {
        const int amount = juce::roundToInt (std::abs (v));
        return amount == 0 ? juce::String ("Off") : (v < 0.0 ? "LP " : "HP ") + juce::String (amount);
    }

    /** Reads what the functions above write, and plain numbers. */
    inline float parse (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        auto number = t.retainCharacters ("0123456789.-").getFloatValue();
        if (t.contains ("k") || (t.endsWith ("s") && ! t.endsWith ("ms")))
            number *= 1000.0f;
        return t.startsWith ("lp") ? -number : number;
    }
}
