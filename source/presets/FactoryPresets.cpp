/*
 * Advanced Delay - Open-source delay plugin
 * Copyright (C) 2026 Advanced Delay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "FactoryPresets.h"
#include "../dsp/DriveStage.h"
#include "../parameters/DelayParameterAttachment.h"
#include "../parameters/ParameterIDs.h"

namespace
{

using P = DelayParameters;
using Drive = DriveType;

// Positions in ParamIDs::getDivisionNames()
enum Note { n64, n32T, n32, n16T, n32D, n16, n8T, n16D, n8, n4T, n8D, n4, n2T, n4D, n2, n1T, n2D, n1 };
enum Length { oneRound, sixteenth, eighth, quarter, half, oneBar, twoBars, fourBars };
enum Play { loop, backAndForth, once };

/** What a preset sets. A right side of -1 follows the left. */
struct Settings
{
    int note = n8D, noteR = -1;
    float ms = 0, msR = 0;                  // above 0: free time instead of notes
    float offsetL = 0, offsetR = 0;
    float feedback = 35, mix = 30;
    P::Routing routing = P::stereo;
    P::TimeMode change = P::tape;
    bool reverse = false;
    float pitch = 0;
    float lowCut = 20, highCut = 20000, resonance = 0;
    float drive = 0;
    Drive type = Drive::Tape;
    float smear = 0;
    float modRate = 0.5f, modDepth = 0, modFilter = 0;
    P::ModShape modShape = P::sine;
    float duck = 0, duckRelease = 250;
    float width = 100;
    Length tail = oneBar;
    Play play = loop;
    bool tailReverse = false;
    float tailSpeed = 0, tailFilter = 0;
};

} // namespace

std::vector<pfs::Preset> FactoryPresets::getAll()
{
    std::vector<pfs::Preset> presets;
    auto add = [&presets] (const char* name, const char* category, const char* hint, const Settings& s)
    {
        const bool free = s.ms > 0;
        const auto on = [] (bool b) { return b ? 1.0f : 0.0f; };
        presets.push_back ({ name, category, hint, true, {},
            { { ParamIDs::kSync, on (! free) }, { ParamIDs::kLink, on (free ? s.msR <= 0 : s.noteR < 0) },
              { ParamIDs::kDivL, (float) s.note }, { ParamIDs::kDivR, (float) (s.noteR < 0 ? s.note : s.noteR) },
              { ParamIDs::kTimeL, free ? s.ms : 375.0f }, { ParamIDs::kTimeR, free ? (s.msR > 0 ? s.msR : s.ms) : 375.0f },
              { ParamIDs::kOffsetL, s.offsetL }, { ParamIDs::kOffsetR, s.offsetR },
              { ParamIDs::kFeedback, s.feedback }, { ParamIDs::kMix, s.mix }, { ParamIDs::kRouting, (float) s.routing },
              { ParamIDs::kTimeMode, (float) s.change }, { ParamIDs::kReverse, on (s.reverse) }, { ParamIDs::kPitch, s.pitch },
              { ParamIDs::kLowCut, s.lowCut }, { ParamIDs::kHighCut, s.highCut }, { ParamIDs::kResonance, s.resonance },
              { ParamIDs::kDrive, s.drive }, { ParamIDs::kDriveType, (float) s.type }, { ParamIDs::kSmear, s.smear },
              { ParamIDs::kModRate, s.modRate }, { ParamIDs::kModDepth, s.modDepth }, { ParamIDs::kModFilter, s.modFilter },
              { ParamIDs::kModShape, (float) s.modShape }, { ParamIDs::kDuck, s.duck }, { ParamIDs::kDuckRelease, s.duckRelease },
              { ParamIDs::kWidth, s.width }, { ParamIDs::kTailLength, (float) s.tail }, { ParamIDs::kTailPlay, (float) s.play },
              { ParamIDs::kTailReverse, on (s.tailReverse) }, { ParamIDs::kTailSpeed, s.tailSpeed }, { ParamIDs::kTailFilter, s.tailFilter } } });
    };

    //==========================================================================
    add ("Clean Dotted Eighth", "Essentials", "The delay that fits almost everything. Mix sets how much of it you hear.",
         { .note = n8D, .feedback = 35, .mix = 25, .lowCut = 120, .highCut = 9000 });
    add ("Ping Pong", "Essentials", "Echoes jump from left to right. The usual start for wide parts.",
         { .note = n8, .feedback = 45, .mix = 28, .routing = P::pingPong, .lowCut = 150, .highCut = 8000 });
    add ("Ping Pong Wide Triplets", "Essentials", "A rolling triplet that crosses the speakers.",
         { .note = n4T, .feedback = 45, .mix = 26, .routing = P::pingPong, .lowCut = 150, .highCut = 7000 });
    add ("Quarter Note", "Essentials", "One clear echo per beat.",
         { .note = n4, .feedback = 30, .mix = 24, .lowCut = 120, .highCut = 8000 });
    add ("Slapback", "Essentials", "One short echo, as on old rock and roll records. No tempo needed.",
         { .ms = 115, .feedback = 6, .mix = 30, .lowCut = 150, .highCut = 5500, .drive = 25 });
    add ("Wide Doubler", "Essentials", "Two very short echoes make one take sound like two.",
         { .ms = 17, .msR = 26, .feedback = 0, .mix = 40, .lowCut = 150, .modRate = 0.4f, .modDepth = 45, .modShape = P::drift });
    add ("Two Rhythms", "Essentials", "Eighths on the left, dotted eighths on the right.",
         { .note = n8, .noteR = n8D, .feedback = 38, .mix = 26, .lowCut = 150, .highCut = 8000 });

    //==========================================================================
    add ("Vocal Quarter Throw", "Vocals", "Turn Send off and automate it on for single words: only they echo.",
         { .note = n4, .feedback = 45, .mix = 35, .lowCut = 300, .highCut = 5000, .smear = 15 });
    add ("Vocal Ducked Eighths", "Vocals", "The echoes step back while the singer sings and fill the gaps.",
         { .note = n8D, .feedback = 40, .mix = 35, .lowCut = 250, .highCut = 6000, .duck = 60, .duckRelease = 300 });
    add ("Vocal Slap", "Vocals", "Size without an echo you would notice.",
         { .ms = 95, .msR = 120, .feedback = 5, .mix = 22, .lowCut = 250, .highCut = 5000, .drive = 15 });
    add ("Vocal Halo", "Vocals", "A soft, blurred cloud behind the voice, between a delay and a reverb.",
         { .note = n4, .noteR = n4D, .feedback = 50, .mix = 25, .lowCut = 350, .highCut = 5500, .smear = 80, .modDepth = 25, .duck = 40, .width = 140 });
    add ("Phone Echo", "Vocals", "A small speaker answers.",
         { .note = n4, .feedback = 35, .mix = 32, .lowCut = 700, .highCut = 2800, .resonance = 25, .drive = 45, .type = Drive::Grit });

    //==========================================================================
    add ("Punchline Echo", "Talk & Comedy", "Turn Send on for the last word only and let it bounce away.",
         { .note = n4, .feedback = 60, .mix = 40, .routing = P::pingPong, .lowCut = 300, .highCut = 4000 });
    add ("Stadium Speaker", "Talk & Comedy", "Announcements across a very large field.",
         { .ms = 420, .msR = 610, .feedback = 38, .mix = 38, .lowCut = 400, .highCut = 3200, .drive = 40, .type = Drive::Grit, .smear = 45 });
    add ("Sinking Feeling", "Talk & Comedy", "Every repeat is lower and slower in the head.",
         { .note = n4, .feedback = 65, .mix = 40, .pitch = -3, .lowCut = 80, .highCut = 5000 });
    add ("Helium", "Talk & Comedy", "Every repeat climbs.",
         { .note = n8, .feedback = 65, .mix = 40, .pitch = 4, .lowCut = 200, .highCut = 9000 });
    add ("Backwards Talk", "Talk & Comedy", "Answers in reverse, one beat later.",
         { .note = n2, .feedback = 15, .mix = 45, .reverse = true, .lowCut = 150, .highCut = 8000 });

    //==========================================================================
    add ("Tape Echo", "Guitars", "Warm, a little unsteady, darker with every repeat.",
         { .note = n4, .feedback = 45, .mix = 28, .lowCut = 120, .highCut = 4200, .drive = 40, .modRate = 0.8f, .modDepth = 35, .modShape = P::drift });
    add ("Dotted Eighth Stadium", "Guitars", "Play straight eighths and let the delay fill the holes.",
         { .note = n8D, .noteR = n8D, .offsetR = 2, .feedback = 42, .mix = 38, .lowCut = 150, .highCut = 7000, .drive = 15 });
    add ("Bucket Brigade", "Guitars", "Dark and soft like an old pedal, with a slow chorus.",
         { .ms = 340, .feedback = 40, .mix = 30, .lowCut = 150, .highCut = 2600, .drive = 30, .type = Drive::Tube, .modRate = 0.9f, .modDepth = 45 });
    add ("Lead Solo", "Guitars", "Fills behind the solo and gets out of its way.",
         { .note = n4, .noteR = n8D, .feedback = 38, .mix = 30, .lowCut = 200, .highCut = 5000, .drive = 25, .duck = 45, .duckRelease = 350 });
    add ("Ambient Swell", "Guitars", "Long, blurred and wide. Fade notes in with the volume.",
         { .note = n4D, .noteR = n2, .feedback = 68, .mix = 45, .routing = P::swap, .lowCut = 200, .highCut = 5000, .smear = 90, .modDepth = 35, .width = 150 });
    add ("Surf Drip", "Guitars", "Quick triplets with a bit of tube.",
         { .note = n8T, .feedback = 32, .mix = 28, .lowCut = 250, .highCut = 5500, .drive = 35, .type = Drive::Tube });

    //==========================================================================
    add ("Synth Sixteenths", "Synths", "A busy ping pong for sequences.",
         { .note = n16D, .feedback = 50, .mix = 30, .routing = P::pingPong, .lowCut = 250, .highCut = 9000 });
    add ("Filter Sweep Echo", "Synths", "The echoes open and close slowly.",
         { .note = n8D, .feedback = 60, .mix = 35, .lowCut = 150, .highCut = 6000, .resonance = 45, .modRate = 0.15f, .modFilter = 65 });
    add ("Octave Ladder", "Synths", "Repeats climb in octaves until they are air.",
         { .note = n8D, .feedback = 55, .mix = 32, .pitch = 12, .lowCut = 200, .highCut = 8000, .smear = 30 });
    add ("Fifths Up", "Synths", "One held note becomes a chord.",
         { .note = n4, .feedback = 50, .mix = 30, .pitch = 7, .lowCut = 150, .highCut = 7000, .smear = 25 });
    add ("Detuned Drift", "Synths", "Each repeat a little further out of tune.",
         { .note = n8, .noteR = n8D, .feedback = 60, .mix = 32, .pitch = 0.12f, .lowCut = 150, .highCut = 7000, .modDepth = 50, .modShape = P::drift, .width = 140 });
    add ("Folded Metal", "Synths", "Bends the repeats into bells. Drive changes the pitch of the metal.",
         { .note = n16, .feedback = 55, .mix = 28, .lowCut = 300, .highCut = 6000, .drive = 70, .type = Drive::Fold });

    //==========================================================================
    add ("Dub Snare", "Drums", "Put it on a return and send single hits. Play the feedback knob.",
         { .note = n8D, .feedback = 72, .mix = 40, .lowCut = 350, .highCut = 3000, .resonance = 25, .drive = 45 });
    add ("Drum Room Slap", "Drums", "A short, dirty echo that makes a kit larger.",
         { .ms = 62, .msR = 78, .feedback = 18, .mix = 24, .lowCut = 200, .highCut = 5000, .drive = 40, .type = Drive::Grit, .smear = 40 });
    add ("Hat Shuffle", "Drums", "Late sixteenths fill in a swinging hi-hat.",
         { .note = n16, .offsetL = 16, .offsetR = 16, .feedback = 20, .mix = 28, .lowCut = 1500 });
    add ("Lo-Fi Break", "Drums", "Repeats fall apart like an old sampler.",
         { .note = n8, .feedback = 50, .mix = 32, .lowCut = 150, .drive = 65, .type = Drive::LoFi });
    add ("Reverse Hits", "Drums", "Every hit is sucked back in before the next beat.",
         { .note = n4, .feedback = 0, .mix = 40, .reverse = true, .lowCut = 150 });

    //==========================================================================
    add ("Bass Octave Echo", "Bass", "Only the upper part of the bass echoes; the low end stays clear.",
         { .note = n8D, .feedback = 35, .mix = 25, .lowCut = 400, .highCut = 5000, .drive = 35, .type = Drive::Tube });
    add ("Bass Growl Repeats", "Bass", "Driven echoes that step back while you play.",
         { .note = n8, .feedback = 40, .mix = 28, .lowCut = 250, .highCut = 3500, .drive = 75, .type = Drive::Grit, .duck = 60 });

    //==========================================================================
    add ("Tail: Reverse Swell", "Freeze & Tails", "Play, stop, press Freeze: the last bar comes back in reverse and swells into the next part.",
         { .note = n8D, .feedback = 62, .mix = 40, .routing = P::pingPong, .lowCut = 150, .highCut = 7000, .smear = 25, .tail = oneBar, .play = once, .tailReverse = true });
    add ("Tail: Endless Bar", "Freeze & Tails", "Press Freeze and the last bar goes on for ever. Jam over it.",
         { .note = n8, .feedback = 60, .mix = 45, .routing = P::pingPong, .lowCut = 150, .highCut = 8000, .tail = oneBar });
    add ("Tail: Half Speed", "Freeze & Tails", "Freeze drops the echoes an octave and slows them to half.",
         { .note = n4, .feedback = 65, .mix = 42, .lowCut = 80, .highCut = 7000, .smear = 40, .tail = twoBars, .tailSpeed = -12 });
    add ("Tail: Breathing Pad", "Freeze & Tails", "Freeze a chord: it plays forwards and backwards without a seam.",
         { .note = n4, .noteR = n4D, .feedback = 78, .mix = 45, .routing = P::swap, .lowCut = 150, .highCut = 5000, .smear = 100, .modDepth = 25, .width = 140,
           .tail = half, .play = backAndForth });
    add ("Tail: Stutter", "Freeze & Tails", "Freeze repeats the last sixteenth. Set Start to 1/8 or 1/4 to hit the beat.",
         { .note = n16, .feedback = 40, .mix = 50, .tail = sixteenth });
    add ("Tail: Long Capture", "Freeze & Tails", "Lets a chord ring for four bars, to freeze or drag out as audio.",
         { .note = n4D, .noteR = n2, .feedback = 80, .mix = 45, .lowCut = 150, .highCut = 6000, .smear = 70, .modDepth = 20, .width = 130, .tail = fourBars, .tailReverse = true });

    //==========================================================================
    add ("Runaway Dub", "Creative", "Feeds back on itself: turn Feedback down to bring it home.",
         { .note = n8D, .feedback = 104, .mix = 32, .lowCut = 250, .highCut = 2500, .resonance = 20, .drive = 55, .modDepth = 20, .modShape = P::drift });
    add ("Broken Cassette", "Creative", "Wow, flutter and grit.",
         { .note = n8D, .feedback = 45, .mix = 40, .lowCut = 250, .highCut = 3500, .drive = 60, .modRate = 1.6f, .modDepth = 85, .modShape = P::drift });
    add ("Reverse Cloud", "Creative", "Backwards echoes blurred into a pad.",
         { .note = n2, .noteR = n2D, .feedback = 50, .mix = 42, .reverse = true, .lowCut = 200, .highCut = 6000, .smear = 85, .width = 150 });
    add ("Robot Tube", "Creative", "So short that the echo becomes a note.",
         { .ms = 8, .feedback = 85, .mix = 35, .change = P::fade, .lowCut = 80, .highCut = 7000 });
    add ("8-Bit Ladder", "Creative", "Every repeat a fourth higher and coarser.",
         { .note = n16, .feedback = 65, .mix = 32, .routing = P::pingPong, .pitch = 5, .lowCut = 200, .drive = 75, .type = Drive::LoFi });

    //==========================================================================
    add ("Return: Ping Pong", "Return Tracks", "For a return track: echoes only. Lock the mix to keep it at 100 % with other presets.",
         { .note = n8, .feedback = 48, .mix = 100, .routing = P::pingPong, .lowCut = 200, .highCut = 7000 });
    add ("Return: Tape Quarter", "Return Tracks", "For a return track: warm quarter notes, echoes only.",
         { .note = n4, .feedback = 48, .mix = 100, .lowCut = 180, .highCut = 4500, .drive = 40, .modDepth = 25, .modShape = P::drift });
    add ("Return: Space", "Return Tracks", "For a return track: long and blurred, echoes only.",
         { .note = n4, .noteR = n4D, .feedback = 66, .mix = 100, .routing = P::swap, .lowCut = 250, .highCut = 5500, .smear = 80, .modDepth = 25, .width = 140 });
    return presets;
}
