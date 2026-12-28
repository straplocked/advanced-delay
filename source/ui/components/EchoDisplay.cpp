/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "EchoDisplay.h"
#include "../../PluginProcessor.h"
#include "../../utils/ValueNames.h"
#include "../LookAndFeel/ColourPalette.h"

EchoDisplay::EchoDisplay (AdvancedDelayProcessor& p) : processor (p)
{
    setComponentID ("display.echoes");
    params = p.getParameterAttachment().getCurrentParameters();
}

void EchoDisplay::update()
{
    params = processor.getParameterAttachment().getCurrentParameters();
    bpm = processor.getDelayEngine().getTempo();
    // The scale rests while an echo is dragged
    span = dragged >= 0 ? dragSpan : findSpan();
    repaint();
}

double EchoDisplay::findSpan() const
{
    const double left = params.getSeconds (0, bpm), right = params.getSeconds (1, bpm);
    const double round = params.isPingPong() ? 0.5 * (left + right) : std::max (left, right);
    const double loop = juce::jlimit (0.05, 0.9, params.feedback * 0.01);
    // Down to -36 dB, but with room for a few echoes and not for a crowd
    const double repeats = juce::jlimit (3.5, 12.5, 1.5 + std::log (0.0158) / std::log (loop));
    return juce::jlimit (0.02, 24.0, round * repeats);
}

std::vector<EchoDisplay::Echo> EchoDisplay::findEchoes() const
{
    std::vector<Echo> echoes;
    const double seconds[] = { params.getSeconds (0, bpm), params.getSeconds (1, bpm) };
    const float loop = params.feedback * 0.01f;
    const auto follow = [&] (int channel)
    {
        double at = 0.0;
        float level = 1.0f;
        for (int repeat = 1; repeat < 200; ++repeat)
        {
            at += seconds[channel];
            if (at > span || level < 0.004f)
                break;
            echoes.push_back ({ at, level, channel, repeat });
            level = std::min (1.0f, level * loop);
            if (params.routing != DelayParameters::stereo)
                channel = 1 - channel;
        }
    };
    if (params.routing != DelayParameters::pongPing)
        follow (0);
    if (params.routing != DelayParameters::pingPong)
        follow (1);
    return echoes;
}

float EchoDisplay::xFor (double seconds) const { return plot.getX() + (float) (seconds / span) * plot.getWidth(); }

//==============================================================================
void EchoDisplay::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (ColourPalette::curveArea());
    g.fillRoundedRectangle (area, 4.0f);
    plot = area.reduced (14.0f, 6.0f).withTrimmedBottom (14.0f).withTrimmedLeft (10.0f);
    const float middle = plot.getCentreY(), half = plot.getHeight() * 0.5f;

    // ---- Time grid: beats, or parts of a second ----
    double step = params.sync ? 60.0 / bpm : 0.1;
    while (span / step > 16.0)
        step *= 2.0;
    while (span / step < 4.0)
        step *= 0.5;
    g.setFont (pfs::Fonts::getMono (10.0f));
    for (int i = 0; i * step <= span; ++i)
    {
        const float x = xFor (i * step);
        g.setColour (i % 4 == 0 ? ColourPalette::gridLineStrong() : ColourPalette::gridLine());
        g.fillRect (x, plot.getY(), 1.0f, plot.getHeight());
        if (i % 2 == 0)
        {
            const double beats = i * step * bpm / 60.0;
            const auto text = params.sync ? pfs::ValueText::fixed (beats, std::abs (beats - std::round (beats)) < 0.01 ? 0 : 2)
                                          : ValueNames::time (i * step * 1000.0);
            g.setColour (ColourPalette::axisText());
            g.drawText (text, juce::Rectangle<float> (x - 30.0f, plot.getBottom() + 2.0f, 60.0f, 12.0f), juce::Justification::centred, false);
        }
    }
    g.setColour (ColourPalette::gridLineStrong());
    g.fillRect (plot.getX(), middle - 0.5f, plot.getWidth(), 1.0f);
    g.setFont (pfs::Fonts::getBold (11.0f));
    g.setColour (ColourPalette::textDim());
    g.drawText ("L", juce::Rectangle<float> (area.getX() + 6.0f, middle - 18.0f, 14.0f, 14.0f), juce::Justification::centred, false);
    g.drawText ("R", juce::Rectangle<float> (area.getX() + 6.0f, middle + 4.0f, 14.0f, 14.0f), juce::Justification::centred, false);

    // ---- The dry sound and its echoes ----
    const auto& engine = processor.getDelayEngine();
    const auto light = [&] (double seconds, int channel)
    {
        // What came in that long ago is passing this echo now
        const int column = (int) (seconds / TailPlayer::kColumnSeconds);
        const float peak = std::max (engine.getInputPeak (column, channel), engine.getInputPeak (column + 1, channel));
        return juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peak, -60.0f) + 48.0f) / 42.0f);
    };
    const auto bar = [&] (double seconds, float level, int channel, float width, juce::Colour colour, float glow)
    {
        const float height = half * 0.94f * juce::jlimit (0.03f, 1.0f, 1.0f + juce::Decibels::gainToDecibels (level, -60.0f) / 40.0f);
        const float x = xFor (seconds);
        auto r = juce::Rectangle<float> (x - width * 0.5f, channel == 0 ? middle - height : middle, width, height);
        if (glow > 0.02f)
        {
            juce::ColourGradient halo (colour.withAlpha (0.35f * glow), x, 0.0f, colour.withAlpha (0.0f), x + 16.0f, 0.0f, false);
            for (const float side : { -1.0f, 1.0f })
            {
                halo.point2 = { x + side * 18.0f, 0.0f };
                g.setGradientFill (halo);
                g.fillRect (side < 0.0f ? r.withX (x - 18.0f).withWidth (18.0f) : r.withX (x).withWidth (18.0f));
            }
        }
        g.setColour (colour.withAlpha (0.38f).interpolatedWith (colour.brighter (0.5f), glow));
        g.fillRoundedRectangle (r, std::min (2.0f, width * 0.5f));
    };
    for (int ch = 0; ch < 2; ++ch)
        bar (0.0, 1.0f, ch, 4.0f, params.send ? ColourPalette::knobForeground() : ColourPalette::textDim().withAlpha (0.4f), light (0.0, ch));

    // Darker with every pass through the filter, blurred by Smear
    const float cut = juce::jlimit (0.0f, 1.0f, std::log2 (20000.0f / params.highCut) / 6.0f);
    for (const auto& e : findEchoes())
    {
        auto colour = ColourPalette::accent();
        if (params.freeze && ! params.tailLayer)
            colour = colour.withMultipliedSaturation (0.35f);
        colour = colour.withMultipliedBrightness (std::pow (1.0f - 0.35f * cut, (float) std::min (e.repeat, 5) - 1.0f));
        const float width = 5.0f + params.smear * 0.01f * (float) std::min (e.repeat, 8) * 3.0f;
        bar (e.seconds, e.level, e.channel, width, colour, light (e.seconds, params.isPingPong() ? 0 : e.channel));
        if (params.reverse)
        {
            // Points back to where it came from
            juce::Path arrow;
            const float x = xFor (e.seconds), y = middle + (e.channel == 0 ? -8.0f : 8.0f);
            arrow.addTriangle (x - 12.0f, y, x - 5.0f, y - 4.0f, x - 5.0f, y + 4.0f);
            g.setColour (colour.withAlpha (0.7f));
            g.fillPath (arrow);
        }
    }

    // ---- Read-out ----
    const int shown = dragged >= 0 ? dragged : hovered;
    g.setFont (pfs::Fonts::getMono (11.0f));
    const auto describe = [&] (int channel)
    {
        const double seconds = params.getSeconds (channel, bpm);
        auto text = ValueNames::time (seconds * 1000.0);
        if (params.sync)
            text = ParamIDs::getDivisionNames()[channel == 1 && ! params.link ? params.divR : params.divL] + "  " + text;
        return text;
    };
    const auto corner = juce::Rectangle<float> (plot.getRight() - 170.0f, plot.getY(), 166.0f, 14.0f);
    for (int ch = 0; ch < 2; ++ch)
    {
        g.setColour (shown == ch ? ColourPalette::textBright() : ColourPalette::textDim());
        g.drawText ((ch == 0 ? "L  " : "R  ") + describe (ch), ch == 0 ? corner : corner.withY (plot.getBottom() - 14.0f), juce::Justification::centredRight, false);
    }
    g.setColour (ColourPalette::gridLineStrong());
    g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);
}

//==============================================================================
juce::RangedAudioParameter& EchoDisplay::timeParameter (int channel) const
{
    const bool right = channel == 1 && ! params.link;
    return *processor.getAPVTS().getParameter (params.sync ? (right ? ParamIDs::kDivR : ParamIDs::kDivL)
                                                           : (right ? ParamIDs::kTimeR : ParamIDs::kTimeL));
}

juce::RangedAudioParameter& EchoDisplay::feedbackParameter() const { return *processor.getAPVTS().getParameter (ParamIDs::kFeedback); }

void EchoDisplay::mouseMove (const juce::MouseEvent& e)
{
    hovered = e.position.y < plot.getCentreY() ? 0 : 1;
    setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor);
}

void EchoDisplay::mouseExit (const juce::MouseEvent&) { hovered = -1; }

void EchoDisplay::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || plot.isEmpty())
        return;
    // Take the nearest echo of that side
    const int side = e.position.y < plot.getCentreY() ? 0 : 1;
    const Echo* nearest = nullptr;
    const auto echoes = findEchoes();
    for (const auto& echo : echoes)
        if (echo.channel == side && (nearest == nullptr || std::abs (xFor (echo.seconds) - e.position.x) < std::abs (xFor (nearest->seconds) - e.position.x)))
            nearest = &echo;
    if (nearest == nullptr)
        return;

    dragSpan = span;
    dragged = side;
    startSeconds = nearest->seconds;
    dragRepeat = nearest->repeat;
    dragX = e.position.x;
    dragY = e.position.y;
    startFeedback = params.feedback;
    timeParameter (dragged).beginChangeGesture();
    feedbackParameter().beginChangeGesture();
}

void EchoDisplay::setTime (double seconds)
{
    auto& parameter = timeParameter (dragged);
    const double perEcho = std::max (0.001, seconds / dragRepeat);
    float value = (float) (perEcho * 1000.0);
    if (params.sync)
    {
        // The note value that comes closest
        const double beats = perEcho * bpm / 60.0;
        const int count = ParamIDs::getDivisionNames().size();
        int best = 0;
        for (int i = 1; i < count; ++i)
            if (std::abs (std::log (ParamIDs::divisionToBeats (i) / beats)) < std::abs (std::log (ParamIDs::divisionToBeats (best) / beats)))
                best = i;
        value = (float) best;
    }
    parameter.setValueNotifyingHost (parameter.convertTo0to1 (value));
}

void EchoDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged < 0)
        return;
    if (std::abs (e.position.x - dragX) > 3.0f)
        setTime (startSeconds + (e.position.x - dragX) / plot.getWidth() * dragSpan);
    const float up = (dragged == 0 ? dragY - e.position.y : e.position.y - dragY);
    if (std::abs (up) > 4.0f)
    {
        auto& parameter = feedbackParameter();
        const auto range = parameter.getNormalisableRange();
        parameter.setValueNotifyingHost (parameter.convertTo0to1 (juce::jlimit (range.start, range.end, startFeedback + up * 0.5f)));
    }
}

void EchoDisplay::mouseUp (const juce::MouseEvent&)
{
    if (dragged < 0)
        return;
    timeParameter (dragged).endChangeGesture();
    feedbackParameter().endChangeGesture();
    dragged = -1;
}
