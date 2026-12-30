/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <juce_core/juce_core.h>
#include <unordered_map>

namespace HelpText
{

inline juce::String getHelpText (const juce::String& componentID)
{
    static const std::unordered_map<std::string, const char*> database = {
        // ---- Header ----
        { "header.prevPreset",   "Previous preset ( [ )" },
        { "header.nextPreset",   "Next preset ( ] )" },
        { "header.presetName",   "Current preset: click to browse factory and own presets." },
        { "header.savePreset",   "Presets: save, rename, import and export, or choose what new instances start with. You can keep the mix when loading presets, for a delay on a return track." },
        { "header.undo",         "Undo the last change (Cmd+Z)." },
        { "header.redo",         "Redo (Cmd+Shift+Z)." },
        { "header.abToggle",     "A/B: switches between two sets of settings." },
        { "header.copyAB",       "Puts the settings you hear into the other A/B slot." },
        { "header.midiLearn",    "MIDI learn: ties a hardware control to a setting, for example a pedal to Freeze. On knobs, right-click is quicker." },
        { "header.view",         "View: window size, and bigger text and controls." },
        { "header.all", "All plugins: the Advanced plugins of every track in one window. Change, bypass and copy any of them from here." },
        { "all.track", "Track: click to keep it at the top." },
        { "all.card", "Plugin: drag or click a value to change it, double-click for its default. Click the name to select it, with Shift or Cmd for several: the same control then moves on all of them. Double-click the name for a large view. The arrow has presets, copy, paste and undo." },
        { "all.filter", "Filter: only shows the tracks with this in their name." },
        { "all.kind", "Type: only shows one kind of plugin." },
        { "all.size", "Size: larger cards with more controls, or more of them at once. Pinching does the same." },
        { "all.close", "Close: back to this plugin. Esc does the same." },
        { "header.bypass",       "Bypass: only the untouched sound." },
        { "header.compact",      "Mini: only the knobs, with Freeze beside the tabs." },

        // ---- Display ----
        { "display.echoes",      "Echoes in time, left above the line and right below. They light up as your sound passes. Drag sideways for the time, up and down for the feedback." },
        { "display.meters",      "Input, output, and D: how far the echoes are ducked." },

        // ---- Tail ----
        { "tail.view",           "The last 16 seconds of echoes. The marked piece is what Freeze holds. Drag to move it." },
        { "tail.freeze",         "Freeze: holds the marked piece of the echoes and keeps playing it until you switch it off." },
        { "tail.reverse",        "Reverse: plays the held piece backwards. A dying tail becomes a swell. Also applies to what you drag out." },
        { "tail.layer",          "Play over: new echoes stay audible on top of the held piece." },
        { "tail.length",         "Length of the held piece. Echo is one round of the delay." },
        { "tail.play",           "Loop repeats it, Back & Forth turns round at the ends, Once plays it a single time." },
        { "tail.quantize",       "Start: Freeze waits for the next beat or bar while the song plays." },
        { "tail.speed",          "Speed of the held piece in semitones, like tape: -12 is half speed and an octave down." },
        { "tail.filter",         "Filter for tails and echoes: left takes away highs, right takes away lows." },
        { "tail.drag",           "Drag onto a track to get the sound as an audio file, with direction and speed as set. A click only saves it. Files go to Music/Advanced Delay/Tails." },

        // ---- Tabs ----
        { "tab.echo",            "Echo: times, feedback, routing, mix." },
        { "tab.colour",          "Color: filters, drive, blur, movement, ducking." },
        { "send",                "Send: feeds your sound into the delay. Off, the echoes ring out and nothing new comes in. Automate it to echo single words." },
        { "freeze",              "Freeze: holds the last echoes and keeps playing them." },
        { "tail_reverse",        "Plays the held piece backwards." },

        // ---- Echo ----
        { "sync",                "Sync: times are notes in the tempo of the song. Off, they are milliseconds." },
        { "link",                "Link: the right side has the same time as the left. The offsets still apply." },
        { "tap",                 "Tap in time to set the echo. Switches Sync off." },
        { "reverse",             "Reverse: every echo plays backwards." },
        { "div_l",               "Time of the left echo as a note. T = triplet, D = dotted. Double-click to type." },
        { "div_r",               "Time of the right echo as a note." },
        { "time_l",              "Time of the left echo (1 ms to 5 s)." },
        { "time_r",              "Time of the right echo (1 ms to 5 s)." },
        { "offset_l",            "Moves the left echo earlier or later, for swing or width." },
        { "offset_r",            "Moves the right echo earlier or later. A few percent make a linked delay wide." },
        { "routing",             "Stereo keeps left and right apart. Ping Pong bounces from left to right, Pong Ping the other way. Swap exchanges the sides with every repeat." },
        { "time_mode",           "What you hear when the time changes: Tape glides in pitch, Fade does not." },
        { "feedback",            "How much of each echo comes back as the next one. Above 100% it builds up; a limit keeps it safe." },
        { "pitch",               "Shifts every repeat, again and again: +12 climbs in octaves." },
        { "mix",                 "Up to 50% your sound stays at full level and echoes are added. Above, your sound fades. 100% is for return tracks." },
        { "output_gain",         "Level at the end." },

        // ---- Colour ----
        { "low_cut",             "Low cut in the feedback: repeats get thinner." },
        { "high_cut",            "High cut in the feedback: repeats get darker, as on tape." },
        { "resonance",           "Emphasis at the two cuts. The feedback is held back so it cannot run away." },
        { "drive",               "Saturation of the echoes. The level is evened out." },
        { "drive_type",          "Tape is soft and rounds off highs, Tube is warm and uneven, Grit is hard, Fold is metallic, Lo-Fi is an old sampler." },
        { "smear",               "Blurs the echoes. With more feedback they turn into a wash like reverb." },
        { "mod_rate",            "Speed of the movement." },
        { "mod_depth",           "Moves the echo time: from chorus to a worn-out tape." },
        { "mod_filter",          "Moves the high cut up and down." },
        { "mod_shape",           "Sine is regular, Drift wanders like an old machine." },
        { "duck",                "Turns the echoes down while you play, so they fill the gaps (up to 30 dB)." },
        { "duck_release",        "How fast the echoes come back." },
        { "width",               "Width of the echoes: 0% is mono, 200% extra wide." },
        { "input_gain",          "Level at the start. More of it reaches the drive." },
    };

    const auto it = database.find (componentID.toStdString());
    return it != database.end() ? juce::String::fromUTF8 (it->second) : juce::String();
}

} // namespace HelpText
