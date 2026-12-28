# Controls

## Echo

| Control | Range | |
|---|---|---|
| **Send** | on, off | Feeds your sound into the delay. Off, the echoes ring out and nothing new comes in. Automate it to echo single words |
| **Sync** | on, off | Times are notes in the tempo of the song, or milliseconds |
| **Link** | on, off | The right side has the same time as the left. The offsets still apply |
| **Tap** | | Tap in time to set the echo. Switches Sync off |
| **Reverse** | on, off | Every echo plays backwards |
| **Left, Right** | 1/64 to 1/1 with triplets (T) and dotted notes (D), or 1 ms to 5 s | Time of the echo |
| **Offset L, R** | -33.3 to 33.3 % | Earlier or later, for swing or width |
| **Routing** | Stereo, Ping Pong, Pong Ping, Swap | Sides apart; bouncing from the left or from the right; or changing sides with every repeat |
| **Time change** | Tape, Fade | A new time glides in pitch, or fades over |
| **Feedback** | 0 to 120 % | How much of each echo comes back. Above 100 % it builds up to a limit |
| **Pitch** | -12 to 12 semitones | Shifts every repeat, again and again |
| **Mix** | 0 to 100 % | Up to 50 % your sound stays at full level and echoes are added. Above, your sound fades. 100 % is for return tracks |
| **Output** | -30 to 30 dB | |

## Color

Everything except Duck and Width sits inside the feedback, so each repeat gets more of it.

| Control | Range | |
|---|---|---|
| **Low Cut, High Cut** | Off, up to 2 kHz; Off, down to 200 Hz | 12 dB/oct |
| **Resonance** | 0 to 100 % | Emphasis at the two cuts |
| **Drive** | 0 to 100 % | Saturation; the level is evened out |
| **Drive type** | Tape, Tube, Grit, Fold, Lo-Fi | Soft; warm and uneven; hard; metallic; an old sampler |
| **Smear** | 0 to 100 % | Blurs the echoes, up to a wash like reverb |
| **Mod Rate, Mod Time** | 0.05 to 10 Hz, 0 to 100 % | Moves the echo time, from chorus to a worn-out tape |
| **Mod Filter** | 0 to 100 % | Moves the high cut |
| **Mod shape** | Sine, Drift | Regular, or wandering like an old machine |
| **Duck, Release** | 0 to 100 % (30 dB), 20 ms to 2 s | Turns the echoes down while you play |
| **Width** | 0 to 200 % | Width of the echoes |
| **Input** | -30 to 30 dB | More of it reaches the drive |

## Tail

| Control | Range | |
|---|---|---|
| **Freeze** | on, off | Holds the marked piece of the echoes and keeps playing it |
| **Reverse** | on, off | Plays the held piece backwards |
| **Play over** | on, off | New echoes stay audible on top |
| **Length** | Echo, 1/16 to 4 bars | Echo is one round of the delay |
| **Play** | Loop, Back & Forth, Once | |
| **Start** | Now, 1/16 to 1 bar | Freeze waits for the beat while the song plays |
| **Speed** | -24 to 24 semitones | Like tape: -12 is half speed and an octave down |
| **Filter** | LP 100 to HP 100 | Left takes away highs, right takes away lows |

The held audio is not saved with the session. If a session opens with Freeze on, the plugin listens until it has heard enough, then holds that. To keep a tail, drag it out.
