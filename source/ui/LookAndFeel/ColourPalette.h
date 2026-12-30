/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <pfs_core/pfs_core.h>
#include <juce_graphics/juce_graphics.h>

namespace ColourPalette
{
    // Background / Grid
    inline juce::Colour background()       { return juce::Colour (0xff040408); }
    inline juce::Colour curveArea()         { return juce::Colour (0xff0e0e18); }
    inline juce::Colour gridLine()          { return juce::Colour (0xff141420); }
    inline juce::Colour gridLineStrong()    { return juce::Colour (0xff1e1e2c); }
    inline juce::Colour axisText()          { return juce::Colour (0xff7f8f7f); }

    // Accent
    inline juce::Colour accent()            { return juce::Colour (0xffff6ab0); }
    inline juce::Colour accentDark()        { return juce::Colour (0xffd8488f); }
    inline juce::Colour frozen()            { return juce::Colour (0xff7fd4ff); }
    inline juce::Colour duck()              { return juce::Colour (0xffffb347); }
    inline juce::Colour meterGreen()        { return juce::Colour (0xff4caf50); }
    inline juce::Colour meterYellow()       { return juce::Colour (0xffffeb3b); }
    inline juce::Colour meterRed()          { return juce::Colour (0xffff5252); }

    // UI Elements
    inline juce::Colour controlBar()       { return juce::Colour (0xff040408); }
    inline juce::Colour presetBar()        { return juce::Colour (0xff080810); }
    inline juce::Colour knobBackground()   { return juce::Colour (0xff141422); }
    inline juce::Colour knobForeground()   { return juce::Colour (0xffbbbbcc); }
    inline juce::Colour textBright()       { return juce::Colour (0xffe8e8e8); }
    inline juce::Colour textDim()          { return juce::Colour (0xff8a9a8a); }

    // Panel gradients
    inline juce::Colour panelTop()         { return juce::Colour (0xff0a0a14); }
    inline juce::Colour panelBottom()      { return juce::Colour (0xff030306); }

    // Bevels
    inline juce::Colour bevelLight()       { return juce::Colour (0x14ffffff); }
    inline juce::Colour bevelDark()        { return juce::Colour (0x38000000); }
    inline juce::Colour screenShadow()     { return juce::Colour (0x58000000); }
    inline juce::Colour screenHighlight()  { return juce::Colour (0x06ffffff); }

    // Knob metallic
    inline juce::Colour knobEdge()         { return juce::Colour (0xff1e1e34); }
    inline juce::Colour knobShadow()       { return juce::Colour (0x40020204); }
    inline juce::Colour knobIndicator()    { return accent(); }

    /** Colours for the shared window with the plugins of all tracks. */
    inline pfs::ClashColours clashColours()
    {
        return { panelTop(), knobBackground(), gridLineStrong(), textBright(), textDim(), accent() };
    }
}
