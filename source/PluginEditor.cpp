/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "PluginEditor.h"
#include "parameters/ParameterIDs.h"
#include "ui/LookAndFeel/ColourPalette.h"
#include "utils/Constants.h"

AdvancedDelayEditor::AdvancedDelayEditor (AdvancedDelayProcessor& p)
    : ScaledEditor (p),
      processor (p),
      headerToolbar (p),
      echoes (p),
      tailPanel (p),
      controls (p),
      presetBrowser (p.getPresetManager()),
      compactAttachment (*p.getAPVTS().getParameter (ParamIDs::kCompactMode), [this] (float value) { setCompact (value >= 0.5f); })
{
    // Read first: laying out writes the size back
    const auto saved = p.getEditorSize();

    setLookAndFeel (&lookAndFeel);
    for (auto* child : std::initializer_list<juce::Component*> { &headerToolbar, &echoes, &tailPanel, &meters, &controls })
        content.addAndMakeVisible (child);
    content.addChildComponent (presetBrowser);
    content.addAndMakeVisible (helpOverlay);

    headerToolbar.onPresetNameClicked = [this]
    {
        if (compact)
            compactAttachment.setValueAsCompleteGesture (0.0f);     // the browser needs the room
        presetBrowser.setVisible (! presetBrowser.isVisible());
    };
    onPresetFiles = [this] (const juce::StringArray& files)
    {
        if (! presetBrowser.isVisible())
            headerToolbar.onPresetNameClicked();
        presetBrowser.importFiles (files);
    };
    headerToolbar.onCompactChanged = [this] (bool on) { compactAttachment.setValueAsCompleteGesture (on ? 1.0f : 0.0f); };
    headerToolbar.onViewClicked = [this] (juce::Component& button)
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&lookAndFeel);
        addViewItems (menu, { { "Small", kMinWidth, kMinHeight },
                              { "Medium", Constants::kDefaultEditorWidth, Constants::kDefaultEditorHeight },
                              { "Large", 1280, 820 } });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&button).withDeletionCheck (*this));
    };

    setWantsKeyboardFocus (true);
    setResizable (true, true);
    updateLimits();
    fullHeight = saved.y > 0 ? juce::jlimit (kMinHeight, kMaxHeight, saved.y) : Constants::kDefaultEditorHeight;
    setContentSize (saved.x > 0 ? saved.x : Constants::kDefaultEditorWidth, fullHeight);
    compactAttachment.sendInitialUpdate();
    addAllPlugins (p.getTrackLink(), ColourPalette::clashColours(), headerToolbar.getAllButton(), headerToolbar, helpOverlay);
    startTimerHz (Constants::kUITimerHz);
}

AdvancedDelayEditor::~AdvancedDelayEditor() { setLookAndFeel (nullptr); }

void AdvancedDelayEditor::timerCallback()
{
    if (! compact)
    {
        echoes.update();
        tailPanel.update();
    }
    auto& frames = processor.getDelayEngine().getMeterData().getBuffer();
    if (frames.swapRead())
        meters.setFrame (*frames.getReadPointer());
}

void AdvancedDelayEditor::updateLimits()
{
    constexpr int compactHeight = kHeaderHeight + ControlPanel::kHeight;
    if (compact)
        setContentLimits (kMinWidth, compactHeight, kMaxWidth, compactHeight);
    else
        setContentLimits (kMinWidth, kMinHeight, kMaxWidth, kMaxHeight);
}

void AdvancedDelayEditor::setCompact (bool shouldBeCompact)
{
    if (compact == shouldBeCompact)
        return;
    const auto size = getChosenSize();
    if (shouldBeCompact)
        fullHeight = size.y;
    compact = shouldBeCompact;

    for (auto* child : std::initializer_list<juce::Component*> { &echoes, &tailPanel, &meters })
        child->setVisible (! compact);
    presetBrowser.setVisible (false);
    headerToolbar.setCompact (compact);
    controls.setCompact (compact);

    updateLimits();
    setContentSize (size.x, fullHeight);
}

void AdvancedDelayEditor::sizePicked (int width, int height)
{
    fullHeight = height;
    setContentSize (width, height);
}

bool AdvancedDelayEditor::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown() && (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z'))
        return mods.isShiftDown() ? processor.getUndoManager().redo() : processor.getUndoManager().undo();
    if (key.getTextCharacter() == '[')
    {
        processor.getPresetManager().previousPreset();
        return true;
    }
    if (key.getTextCharacter() == ']')
    {
        processor.getPresetManager().nextPreset();
        return true;
    }
    return false;
}

void AdvancedDelayEditor::paintContent (juce::Graphics& g) { g.fillAll (ColourPalette::background()); }

void AdvancedDelayEditor::layoutContent()
{
    auto bounds = content.getLocalBounds();
    headerToolbar.setBounds (bounds.removeFromTop (kHeaderHeight));
    controls.setBounds (bounds.removeFromBottom (ControlPanel::kHeight));
    presetBrowser.setBounds (bounds.withTrimmedLeft (juce::jmax (0, bounds.getWidth() - 350)));

    auto display = bounds.reduced (6, 4);
    meters.setBounds (display.removeFromRight (78));
    display.removeFromRight (4);
    echoes.setBounds (display.removeFromTop (juce::jmax (60, (display.getHeight() - 74) * 52 / 100)));
    display.removeFromTop (5);
    tailPanel.setBounds (display);

    const auto size = getChosenSize();
    processor.setEditorSize (size.x, compact ? fullHeight : size.y);

    helpOverlay.setBounds (content.getLocalBounds());
    helpOverlay.toFront (false);
}
