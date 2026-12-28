/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <array>
#include <vector>

/** Blurs an echo with a chain of allpass filters; repeats turn into a wash. */
class Smear
{
public:
    void prepare (double sampleRate)
    {
        static constexpr double ms[2][kStages] = { { 4.7, 7.3, 11.9, 17.9 }, { 5.3, 7.9, 10.7, 19.1 } };
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < kStages; ++i)
                stages[(size_t) ch][(size_t) i].memory.assign ((size_t) std::max (1.0, ms[ch][i] * 0.001 * sampleRate), 0.0f);
        reset();
    }

    void reset()
    {
        for (auto& channel : stages)
            for (auto& s : channel)
            {
                std::fill (s.memory.begin(), s.memory.end(), 0.0f);
                s.position = 0;
            }
        idle = { true, true };
    }

    float process (int channel, float x, float amount)
    {
        auto& chain = stages[(size_t) channel];
        if (amount <= 0.0f)
        {
            if (! idle[(size_t) channel])
                for (auto& s : chain)
                    std::fill (s.memory.begin(), s.memory.end(), 0.0f);
            idle[(size_t) channel] = true;
            return x;
        }
        idle[(size_t) channel] = false;

        constexpr float g = 0.62f;
        float y = x;
        for (auto& s : chain)
        {
            auto& cell = s.memory[(size_t) s.position];
            const float stored = cell;
            const float in = y - g * stored;
            y = stored + g * in;
            cell = in;
            if (++s.position == (int) s.memory.size())
                s.position = 0;
        }
        return x + amount * (y - x);
    }

private:
    static constexpr int kStages = 4;
    struct Stage { std::vector<float> memory; int position = 0; };
    std::array<std::array<Stage, kStages>, 2> stages;
    std::array<bool, 2> idle { true, true };
};
