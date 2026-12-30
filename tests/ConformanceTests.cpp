/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Runs the shared conformance tests (pfs-core/test) on this plugin.
 */

#define PFS_TEST_IMPLEMENTATION 1
#include <pfs_test/pfs_test.h>
#include <pfs_test/Presets.h>
#include <pfs_test/TrackLink.h>
#include <pfs_test/Window.h>
#include <pfs_test/AllPlugins.h>
#include "PluginProcessor.h"
#include "parameters/ParameterIDs.h"

namespace
{
    using juce::AudioProcessor;
    using pfs::test::setParam;

    pfs::test::Config makeConfig()
    {
        pfs::test::Config c;
        c.category = "AdvancedDelay";
        c.create = [] { return std::make_unique<AdvancedDelayProcessor>(); };

        // The echoes switched off; the tail keeps recording them
        c.neutral = { { "mix at 0", [] (AudioProcessor& p) { setParam (p, ParamIDs::kMix, 0.0f); } } };

        // Short echoes, so that everything is heard in the short test sounds
        auto working = [] (AudioProcessor& p)
        {
            setParam (p, ParamIDs::kSync, 0.0f);
            setParam (p, ParamIDs::kTimeL, 30.0f);
            setParam (p, ParamIDs::kFeedback, 50.0f);
            setParam (p, ParamIDs::kMix, 60.0f);
        };
        c.busy = { { "clean", working },
                   { "ping pong + tape drive + filters", [=] (AudioProcessor& p)
                   {
                       working (p);
                       setParam (p, ParamIDs::kRouting, 1.0f);
                       setParam (p, ParamIDs::kDrive, 60.0f);
                       setParam (p, ParamIDs::kLowCut, 200.0f);
                       setParam (p, ParamIDs::kHighCut, 4000.0f);
                       setParam (p, ParamIDs::kResonance, 40.0f);
                   } },
                   { "reverse + pitch + lo-fi", [=] (AudioProcessor& p)
                   {
                       working (p);
                       setParam (p, ParamIDs::kReverse, 1.0f);
                       setParam (p, ParamIDs::kPitch, -5.0f);
                       setParam (p, ParamIDs::kDrive, 50.0f);
                       setParam (p, ParamIDs::kDriveType, 4.0f);
                   } },
                   { "everything", [=] (AudioProcessor& p)
                   {
                       working (p);
                       setParam (p, ParamIDs::kLink, 0.0f);
                       setParam (p, ParamIDs::kTimeR, 47.0f);
                       setParam (p, ParamIDs::kRouting, 3.0f);
                       setParam (p, ParamIDs::kTimeMode, 1.0f);
                       setParam (p, ParamIDs::kPitch, 7.0f);
                       setParam (p, ParamIDs::kDrive, 40.0f);
                       setParam (p, ParamIDs::kDriveType, 1.0f);
                       setParam (p, ParamIDs::kLowCut, 100.0f);
                       setParam (p, ParamIDs::kHighCut, 9000.0f);
                       setParam (p, ParamIDs::kSmear, 60.0f);
                       setParam (p, ParamIDs::kModDepth, 50.0f);
                       setParam (p, ParamIDs::kModFilter, 40.0f);
                       setParam (p, ParamIDs::kModShape, 1.0f);
                       setParam (p, ParamIDs::kDuck, 40.0f);
                       setParam (p, ParamIDs::kWidth, 150.0f);
                   } } };

        c.sweepBase = working;
        c.silentAfter = 5.0;
        // With feedback these make overtones that look like clicks at full
        // strength. DelayTests looks for real clicks.
        c.mayClick = { ParamIDs::kDrive, ParamIDs::kPitch };
        pfs::test::addFactoryPresets<AdvancedDelayProcessor> (c);
        return c;
    }
}

static pfs::test::ConformanceTests conformanceTests (makeConfig());
static pfs::test::TrackLinkTests<AdvancedDelayProcessor> trackLinkTests ("AdvancedDelay");
static pfs::test::PresetTests<AdvancedDelayProcessor> presetTests ("AdvancedDelay", "feedback");
static pfs::test::WindowTests<AdvancedDelayProcessor> windowTests ("AdvancedDelay");
static pfs::test::AllPluginsTests<AdvancedDelayProcessor> allPluginsTests ("AdvancedDelay");
