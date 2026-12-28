/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "PluginProcessor.h"
#include "ui/components/ControlPanel.h"
#include "ui/components/EchoDisplay.h"
#include "ui/components/HeaderToolbar.h"
#include "ui/components/MeterStrip.h"
#include "ui/components/PresetBrowserPanel.h"
#include "ui/components/TailPanel.h"
#include "ui/help/HelpOverlay.h"
#include "ui/LookAndFeel/AdvancedDelayLookAndFeel.h"

class AdvancedDelayEditor : public pfs::ScaledEditor,
                            public pfs::PresetDropTarget,
                            private juce::Timer
{
public:
    explicit AdvancedDelayEditor (AdvancedDelayProcessor&);
    ~AdvancedDelayEditor() override;

    bool keyPressed (const juce::KeyPress&) override;

    /** Compact: only the header and the knobs. */
    void setCompact (bool);

private:
    void paintContent (juce::Graphics&) override;
    void layoutContent() override;
    void sizePicked (int width, int height) override;
    void timerCallback() override;
    void updateLimits();

    AdvancedDelayProcessor& processor;
    AdvancedDelayLookAndFeel lookAndFeel;

    HeaderToolbar headerToolbar;
    EchoDisplay echoes;
    TailPanel tailPanel;
    MeterStrip meters;
    ControlPanel controls;
    PresetBrowserPanel presetBrowser;
    HelpOverlay helpOverlay;

    bool compact = false;
    juce::ParameterAttachment compactAttachment;
    int fullHeight = 0;             // to go back to from compact mode

    static constexpr int kHeaderHeight = 36;
    static constexpr int kMinWidth = 880, kMaxWidth = 1800, kMinHeight = 540, kMaxHeight = 1350;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdvancedDelayEditor)
};
