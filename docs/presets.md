# Presets

50 factory presets. They never change Freeze, Send, Bypass or the Start setting. On a return track, choose **Keep the mix when loading presets** in the preset menu, and every preset leaves the mix where you set it.

## Essentials

| Preset | |
|---|---|
| **Clean Dotted Eighth** | The delay that fits almost everything. Mix sets how much of it you hear. |
| **Ping Pong** | Echoes jump from left to right. The usual start for wide parts. |
| **Ping Pong Wide Triplets** | A rolling triplet that crosses the speakers. |
| **Quarter Note** | One clear echo per beat. |
| **Slapback** | One short echo, as on old rock and roll records. No tempo needed. |
| **Wide Doubler** | Two very short echoes make one take sound like two. |
| **Two Rhythms** | Eighths on the left, dotted eighths on the right. |

## Vocals

| Preset | |
|---|---|
| **Vocal Quarter Throw** | Turn Send off and automate it on for single words: only they echo. |
| **Vocal Ducked Eighths** | The echoes step back while the singer sings and fill the gaps. |
| **Vocal Slap** | Size without an echo you would notice. |
| **Vocal Halo** | A soft, blurred cloud behind the voice, between a delay and a reverb. |
| **Phone Echo** | A small speaker answers. |

## Talk & Comedy

| Preset | |
|---|---|
| **Punchline Echo** | Turn Send on for the last word only and let it bounce away. |
| **Stadium Speaker** | Announcements across a very large field. |
| **Sinking Feeling** | Every repeat is lower and slower in the head. |
| **Helium** | Every repeat climbs. |
| **Backwards Talk** | Answers in reverse, one beat later. |

## Guitars

| Preset | |
|---|---|
| **Tape Echo** | Warm, a little unsteady, darker with every repeat. |
| **Dotted Eighth Stadium** | Play straight eighths and let the delay fill the holes. |
| **Bucket Brigade** | Dark and soft like an old pedal, with a slow chorus. |
| **Lead Solo** | Fills behind the solo and gets out of its way. |
| **Ambient Swell** | Long, blurred and wide. Fade notes in with the volume. |
| **Surf Drip** | Quick triplets with a bit of tube. |

## Synths

| Preset | |
|---|---|
| **Synth Sixteenths** | A busy ping pong for sequences. |
| **Filter Sweep Echo** | The echoes open and close slowly. |
| **Octave Ladder** | Repeats climb in octaves until they are air. |
| **Fifths Up** | One held note becomes a chord. |
| **Detuned Drift** | Each repeat a little further out of tune. |
| **Folded Metal** | Bends the repeats into bells. Drive changes the pitch of the metal. |

## Drums

| Preset | |
|---|---|
| **Dub Snare** | Put it on a return and send single hits. Play the feedback knob. |
| **Drum Room Slap** | A short, dirty echo that makes a kit larger. |
| **Hat Shuffle** | Late sixteenths fill in a swinging hi-hat. |
| **Lo-Fi Break** | Repeats fall apart like an old sampler. |
| **Reverse Hits** | Every hit is sucked back in before the next beat. |

## Bass

| Preset | |
|---|---|
| **Bass Octave Echo** | Only the upper part of the bass echoes; the low end stays clear. |
| **Bass Growl Repeats** | Driven echoes that step back while you play. |

## Freeze & Tails

| Preset | |
|---|---|
| **Tail: Reverse Swell** | Play, stop, press Freeze: the last bar comes back in reverse and swells into the next part. |
| **Tail: Endless Bar** | Press Freeze and the last bar goes on for ever. Jam over it. |
| **Tail: Half Speed** | Freeze drops the echoes an octave and slows them to half. |
| **Tail: Breathing Pad** | Freeze a chord: it plays forwards and backwards without a seam. |
| **Tail: Stutter** | Freeze repeats the last sixteenth. Set Start to 1/8 or 1/4 to hit the beat. |
| **Tail: Long Capture** | Lets a chord ring for four bars, to freeze or drag out as audio. |

## Creative

| Preset | |
|---|---|
| **Runaway Dub** | Feeds back on itself: turn Feedback down to bring it home. |
| **Broken Cassette** | Wow, flutter and grit. |
| **Reverse Cloud** | Backwards echoes blurred into a pad. |
| **Robot Tube** | So short that the echo becomes a note. |
| **8-Bit Ladder** | Every repeat a fourth higher and coarser. |

## Return Tracks

| Preset | |
|---|---|
| **Return: Ping Pong** | For a return track: echoes only. Lock the mix to keep it at 100 % with other presets. |
| **Return: Tape Quarter** | For a return track: warm quarter notes, echoes only. |
| **Return: Space** | For a return track: long and blurred, echoes only. |

## Your own

Save, rename, delete, export and import from the menu next to the preset name. An export is one JSON file; drop it on the window to import it. Import never overwrites a preset and never changes the sound that is playing.

## Code

Add a factory preset to `source/presets/FactoryPresets.cpp`. The shared preset tests play each one with music and check that it neither blasts nor mutes. The shared preset code is `pfs::PresetLibrary` in `libs/pfs-core`.
