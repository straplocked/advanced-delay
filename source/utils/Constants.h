/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace Constants
{
    // Editor
    constexpr int kDefaultEditorWidth = 960;
    constexpr int kDefaultEditorHeight = 640;
    constexpr int kUITimerHz = 30;

    // Times
    constexpr float kMinTimeMs = 1.0f;
    constexpr float kMaxTimeMs = 5000.0f;
    constexpr double kMaxDelaySeconds = 6.0;        // also with the slowest tempo
    constexpr double kMaxTailSeconds = 16.0;        // what Freeze can reach back to

    // Tone
    constexpr float kMinLowCut = 20.0f;             // off
    constexpr float kMaxLowCut = 2000.0f;
    constexpr float kMinHighCut = 200.0f;
    constexpr float kMaxHighCut = 20000.0f;         // off

    constexpr float kMinGainDB = -30.0f;
    constexpr float kMaxGainDB = 30.0f;

    // Meters
    constexpr float kMeterMinDB = -60.0f;
    constexpr float kMeterMaxDB = 6.0f;
    constexpr float kMeterSilenceDB = -100.0f;
    constexpr float kPeakHoldTimeMs = 1500.0f;
    constexpr float kPeakDecayDBPerSec = 20.0f;
}
