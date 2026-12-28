/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <cmath>

/** Follows its target in a few milliseconds and then sits exactly on it. */
class Smooth
{
public:
    void prepare (double sampleRate, double milliseconds)
    {
        coefficient = (float) (1.0 - std::exp (-1.0 / (0.001 * milliseconds * sampleRate)));
    }

    void set (float newTarget)  { target = newTarget; }
    void jump (float newTarget) { target = current = newTarget; }

    float next()
    {
        const float step = target - current;
        if (std::abs (step) < 1.0e-5f * (1.0f + std::abs (target)))
            current = target;
        else
            current += coefficient * step;
        return current;
    }

    float get() const       { return current; }
    float getTarget() const { return target; }

private:
    float current = 0.0f, target = 0.0f, coefficient = 1.0f;
};
