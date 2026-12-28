/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "TailPanel.h"
#include "Controls.h"
#include "../../PluginProcessor.h"
#include "../../export/ClipFile.h"
#include "../../utils/ValueNames.h"

//==============================================================================
TailView::TailView (AdvancedDelayProcessor& p) : processor (p) { setComponentID ("tail.view"); }

void TailView::update()
{
    const auto next = processor.getDelayEngine().getTail().getView();
    // Room for the piece and a little more; at rest the scale stays put
    if (! dragging)
        span = juce::jlimit (2.0, Constants::kMaxTailSeconds, std::max (next.length * 1.6, next.frozen ? next.start * 1.05 : 0.0));
    view = next;
    repaint();
}

void TailView::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (ColourPalette::curveArea());
    g.fillRoundedRectangle (area, 4.0f);
    const auto plot = area.reduced (4.0f, 5.0f);
    const float middle = plot.getCentreY(), half = plot.getHeight() * 0.5f;
    const auto xFor = [&] (double secondsBeforeEnd) { return plot.getRight() - (float) (secondsBeforeEnd / span) * plot.getWidth(); };
    const auto colour = view.frozen ? ColourPalette::frozen() : ColourPalette::accent();

    // ---- The piece that is held, or would be ----
    const auto piece = juce::Rectangle<float>::leftTopRightBottom (std::max (plot.getX(), xFor (view.start)), plot.getY(),
                                                                   xFor (view.start - view.length), plot.getBottom());
    g.setColour (colour.withAlpha (view.frozen ? 0.13f : 0.05f));
    g.fillRect (piece);

    // ---- Waveform ----
    const auto& tail = processor.getDelayEngine().getTail();
    const double columnsPerPixel = span / TailPlayer::kColumnSeconds / plot.getWidth();
    juce::RectangleList<float> inside, outside;
    float loudest = 0.0f;
    for (int x = 0; x < (int) plot.getWidth(); ++x)
    {
        const int from = (int) (x * columnsPerPixel), to = std::max (from + 1, (int) ((x + 1) * columnsPerPixel));
        float left = 0.0f, right = 0.0f;
        for (int c = from; c < to; ++c)
        {
            left = std::max (left, tail.getColumnPeak (c, 0));
            right = std::max (right, tail.getColumnPeak (c, 1));
        }
        loudest = std::max (loudest, std::max (left, right));
        // The square root keeps the quiet end of a tail visible
        const float up = half * std::sqrt (std::min (1.0f, left)), down = half * std::sqrt (std::min (1.0f, right));
        const float px = plot.getRight() - (float) x - 1.0f;
        if (up + down > 0.6f)
            (px >= piece.getX() && px <= piece.getRight() ? inside : outside).addWithoutMerging ({ px, middle - up, 1.0f, up + down });
    }
    g.setColour (colour.withAlpha (0.28f));
    g.fillRectList (outside);
    g.setColour (colour.withAlpha (view.frozen ? 0.95f : 0.6f));
    g.fillRectList (inside);

    g.setColour (colour.withAlpha (view.frozen ? 0.9f : 0.35f));
    g.fillRect (piece.withWidth (1.5f));
    g.fillRect (piece.withLeft (piece.getRight() - 1.5f));

    // ---- Playhead and direction ----
    if (view.frozen)
    {
        const float x = xFor (view.playhead);
        g.setColour (ColourPalette::textBright());
        g.fillRect (x - 0.75f, plot.getY(), 1.5f, plot.getHeight());
        const bool back = processor.getParameterAttachment().getCurrentParameters().tailReverse;
        juce::Path arrow;
        const float s = back ? -1.0f : 1.0f, y = plot.getY() + 6.0f;
        arrow.addTriangle (x + s * 3.0f, y - 5.0f, x + s * 3.0f, y + 5.0f, x + s * 10.0f, y);
        g.fillPath (arrow);
    }

    // ---- Words ----
    g.setFont (pfs::Fonts::getMono (10.0f));
    g.setColour (ColourPalette::textDim());
    const auto text = plot.reduced (6.0f, 2.0f);
    const bool waiting = processor.getAPVTS().getRawParameterValue (ParamIDs::kFreeze)->load() >= 0.5f && ! view.frozen;
    if (waiting)
        g.drawText ("Waiting for the beat, or for enough sound to hold", text, juce::Justification::centredTop, false);
    else if (loudest < 0.0003f)
        g.drawText ("Your last echoes appear here. Freeze holds the marked piece.", text, juce::Justification::centred, false);
    g.drawText ("-" + ValueNames::time (span * 1000.0), text, juce::Justification::bottomLeft, false);
    g.drawText (view.frozen ? "held" : "now", text, juce::Justification::bottomRight, false);

    g.setColour (ColourPalette::gridLineStrong());
    g.drawRoundedRectangle (area.reduced (0.5f), 4.0f, 1.0f);
}

void TailView::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    dragging = true;
    auto* parameter = processor.getAPVTS().getParameter (ParamIDs::kTailPosition);
    startPosition = parameter->convertFrom0to1 (parameter->getValue());
    parameter->beginChangeGesture();
}

void TailView::mouseDrag (const juce::MouseEvent& e)
{
    // The position covers what is left of the memory beside the piece
    const double room = view.available - view.length;
    if (! dragging || room < 0.001)
        return;
    const double seconds = -e.getDistanceFromDragStartX() / (double) getWidth() * span;
    auto* parameter = processor.getAPVTS().getParameter (ParamIDs::kTailPosition);
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (juce::jlimit (0.0f, 100.0f, startPosition + (float) (100.0 * seconds / room))));
}

void TailView::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
        processor.getAPVTS().getParameter (ParamIDs::kTailPosition)->endChangeGesture();
    dragging = false;
}

//==============================================================================
ClipHandle::ClipHandle (AdvancedDelayProcessor& p) : processor (p)
{
    setComponentID ("tail.drag");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void ClipHandle::update()
{
    const auto view = processor.getDelayEngine().getTail().getView();
    const bool nowAvailable = view.available > 0.01;
    const bool expired = message.isNotEmpty() && juce::Time::getMillisecondCounter() > messageUntil;
    if (nowAvailable == available && view.frozen == frozen && ! expired)
        return;
    available = nowAvailable;
    frozen = view.frozen;
    if (expired)
        message = {};
    repaint();
}

void ClipHandle::say (const juce::String& text)
{
    message = text;
    messageUntil = juce::Time::getMillisecondCounter() + 3000;
    repaint();
}

void ClipHandle::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat().reduced (1.0f);
    const auto colour = frozen ? ColourPalette::frozen() : ColourPalette::accent();
    const float alpha = available ? 1.0f : 0.35f;
    g.setColour (colour.withAlpha (alpha * (isMouseOver() ? 0.22f : 0.10f)));
    g.fillRoundedRectangle (area, 5.0f);
    juce::Path outline, dashed;
    outline.addRoundedRectangle (area, 5.0f);
    const float dashes[] = { 4.0f, 3.0f };
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, 2);
    g.setColour (colour.withAlpha (alpha * 0.8f));
    g.fillPath (dashed);

    auto text = area.reduced (4.0f, 6.0f);
    g.setColour (ColourPalette::textBright().withAlpha (alpha));
    g.setFont (pfs::Fonts::getBold (12.0f));
    if (message.isNotEmpty())
    {
        g.drawFittedText (message, text.toNearestInt(), juce::Justification::centred, 2);
        return;
    }
    g.drawText ("Drag to a track", text.removeFromTop (text.getHeight() * 0.55f), juce::Justification::centredBottom, false);
    g.setFont (pfs::Fonts::getBody (10.0f));
    g.setColour (ColourPalette::textDim().withAlpha (alpha));
    g.drawText (frozen ? "the held piece, as it plays" : "all recent echoes", text, juce::Justification::centredTop, false);
}

juce::File ClipHandle::writeClip()
{
    const auto params = processor.getParameterAttachment().getCurrentParameters();
    juce::StringArray details;
    details.add (juce::String (juce::roundToInt (processor.getDelayEngine().getTempo())) + " bpm");
    if (params.tailReverse)
        details.add ("reversed");
    const auto clip = processor.getDelayEngine().getTail().renderClip();
    if (clip.isEmpty())
    {
        say ("Nothing captured yet");
        return {};
    }
    const auto file = ClipFile::write (clip, details.joinIntoString (" "));
    if (file == juce::File())
        say ("Could not write to Music/Advanced Delay");
    return file;
}

void ClipHandle::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 6)
        return;
    dragStarted = true;
    const auto file = writeClip();
    if (file != juce::File())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
}

void ClipHandle::mouseUp (const juce::MouseEvent&)
{
    if (! dragStarted && writeClip() != juce::File())
        say ("Saved in Music/Advanced Delay/Tails");
    dragStarted = false;
}

//==============================================================================
TailPanel::TailPanel (AdvancedDelayProcessor& p)
    : processor (p), view (p), speed ("Speed", ValueNames::semitones), filter ("Filter", ValueNames::tailFilter), handle (p)
{
    auto& apvts = processor.getAPVTS();
    const auto addButton = [&] (juce::TextButton& button, const char* id, const char* helpID)
    {
        Controls::style (button, helpID, ColourPalette::frozen());
        addAndMakeVisible (button);
        buttonAttachments.push_back (std::make_unique<APVTS::ButtonAttachment> (apvts, id, button));
    };
    const auto addCombo = [&] (juce::ComboBox& box, juce::Label& label, const char* name, const juce::StringArray& items, const char* id, const char* helpID)
    {
        Controls::style (box, items, helpID);
        Controls::style (label, name);
        addAndMakeVisible (box);
        addAndMakeVisible (label);
        comboAttachments.push_back (std::make_unique<APVTS::ComboBoxAttachment> (apvts, id, box));
    };
    addAndMakeVisible (view);
    addButton (freeze, ParamIDs::kFreeze, "tail.freeze");
    addButton (reverse, ParamIDs::kTailReverse, "tail.reverse");
    addButton (layer, ParamIDs::kTailLayer, "tail.layer");
    addCombo (length, lengthLabel, "Length", ParamIDs::getTailLengthNames(), ParamIDs::kTailLength, "tail.length");
    addCombo (play, playLabel, "Play", ParamIDs::getTailPlayNames(), ParamIDs::kTailPlay, "tail.play");
    addCombo (quantize, quantizeLabel, "Start", ParamIDs::getTailQuantizeNames(), ParamIDs::kTailQuantize, "tail.quantize");
    speed.attach (apvts, ParamIDs::kTailSpeed, processor.getMIDILearnManager(), "tail.speed");
    filter.attach (apvts, ParamIDs::kTailFilter, processor.getMIDILearnManager(), "tail.filter");
    addAndMakeVisible (speed);
    addAndMakeVisible (filter);
    addAndMakeVisible (handle);
}

void TailPanel::update()
{
    view.update();
    handle.update();
}

void TailPanel::paint (juce::Graphics&) {}

void TailPanel::resized()
{
    auto area = getLocalBounds();
    auto row = area.removeFromBottom (74);
    view.setBounds (area);
    row.removeFromTop (6);

    handle.setBounds (row.removeFromRight (170).reduced (0, 7));
    row.removeFromRight (10);
    freeze.setBounds (row.removeFromLeft (104).reduced (0, 7));
    row.removeFromLeft (10);
    auto buttons = row.removeFromLeft (76).withSizeKeepingCentre (76, 54);
    reverse.setBounds (buttons.removeFromTop (25));
    layer.setBounds (buttons.removeFromBottom (25));
    row.removeFromLeft (8);

    // The rest shares what is left
    const int comboWidth = juce::jlimit (80, 112, (row.getWidth() - 140) / 3);
    const auto place = [&] (juce::ComboBox& box, juce::Label& label)
    {
        auto column = row.removeFromLeft (comboWidth).reduced (4, 0).withSizeKeepingCentre (comboWidth - 8, 42);
        label.setBounds (column.removeFromTop (16));
        box.setBounds (column.removeFromTop (24));
    };
    place (length, lengthLabel);
    place (play, playLabel);
    place (quantize, quantizeLabel);
    speed.setBounds (row.removeFromLeft (70));
    filter.setBounds (row.removeFromLeft (70));
}
