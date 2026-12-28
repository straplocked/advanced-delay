# How the delay works

No latency. Everything runs sample by sample, and slower changes on a fixed grid of 16 samples, so the sound does not depend on the buffer size.

**Reading the echo** (`EchoLine.h`). Times are rounded to whole samples: with nothing else switched on, a repeat is an exact copy. A new time either glides at no more than twice the speed (Tape) or crossfades in 30 ms (Fade). Pitch uses two reading heads that move at the new speed, half a grain apart. Reverse reads pieces as long as the echo from their end, crossfaded, and lines them up with the beat of the song.

**Filters** (`EchoFilter.h`). Resonance raises the gain at the cuts. The feedback is divided by that gain, so a resonance rings but never builds up on its own.

**Drive** (`DriveStage.h`). Runs at twice the sample rate with a linear phase filter. That takes 23 samples, driven or not, and the echo is read 23 samples earlier to make up for it. All curves have slope 1 at zero, so the feedback knob means the same with and without drive. The level is made up after the loop, not in it. Tape lifts the highs before the curve and lowers them after it, so they saturate first. Lo-Fi is meant to alias and is not oversampled.

**Feedback.** A soft ceiling that starts at 0 dBFS holds feedback above 100 %.

**Tail** (`TailPlayer`). The echoes go into a 16 second memory after the loop. Freeze stops the recording and plays a piece of it; the end is blended into what came before its start, so the loop has no seam. The window reads the same memory for its picture and for the clip you drag out.

**Mix.** The dry sound stays at full level up to 50 %, the echoes are at full level from 50 %.

**Mono tracks** run as two equal channels, so that a ping pong keeps all its echoes.

**Bypass.** The echoes die away unheard, so old ones do not come back later.
