/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <pfs_core/pfs_core.h>
#include <cmath>
#include "../utils/Constants.h"

/** Levels in dB. */
struct MeterFrame
{
    float inputL = Constants::kMeterSilenceDB, inputR = Constants::kMeterSilenceDB;
    float outputL = Constants::kMeterSilenceDB, outputR = Constants::kMeterSilenceDB;
    float duck = 0.0f;
};

struct MeterPeaks
{
    void add (float l, float r)
    {
        left = std::max (left, std::abs (l));
        right = std::max (right, std::abs (r));
    }
    float left = 0.0f, right = 0.0f;
};

/** Carries the levels from the audio thread to the window. */
class LevelMeterData
{
public:
    LevelMeterData() { buffer.resize (1); }

    void push (const MeterPeaks& in, const MeterPeaks& out, float duck)
    {
        const auto dB = [] (float gain) { return juce::Decibels::gainToDecibels (gain, Constants::kMeterSilenceDB); };
        buffer.getWritePointer()[0] = { dB (in.left), dB (in.right), dB (out.left), dB (out.right), duck };
        buffer.finishWrite();
    }

    pfs::TripleBuffer<MeterFrame>& getBuffer() { return buffer; }

private:
    pfs::TripleBuffer<MeterFrame> buffer;
};
