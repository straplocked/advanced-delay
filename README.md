# Advanced Delay

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](LICENSE)
[![Build](https://github.com/straplocked/advanced-delay/actions/workflows/build.yml/badge.svg)](https://github.com/straplocked/advanced-delay/actions/workflows/build.yml)

A delay plugin built with [JUCE 8](https://juce.com/), with two halves. The first is a full digital delay: ping pong, tape and reverse echoes, filters, drive and movement in the feedback. The second is about what is left over: freeze the tail of the echoes, turn it round, slow it down, and drag it onto a track as an audio file. A sister of Advanced EQ, Compressor, Limiter and MB.

![Advanced Delay](docs/images/plugin-screenshot.png)

*Top: each echo in time, left above the line and right below. Middle: the last seconds of echoes, with the piece that Freeze holds.*

![Freeze, reverse, pick another piece](docs/images/freeze-reverse.gif)

## Features

- **Tails:** Freeze holds the last echoes for as long as you like. Reverse, half speed, back and forth, filter, start on the beat
- **Drag to a track:** the tail becomes an audio file, as you hear it
- **Echoes in notes or milliseconds,** up to 5 s, separate for left and right, with offsets and tap tempo
- **Ping Pong, Pong Ping, Swap and Stereo**
- **Reverse echoes** in time with the song, and pitch that climbs or falls with every repeat
- **Feedback up to 120%** with a limit that keeps it safe
- **Drive in the feedback:** Tape, Tube, Grit, Fold and Lo-Fi
- **Low cut and high cut with resonance, smear, movement, ducking, width**
- **Time changes like tape,** or without a change of pitch
- **Send button** for throws: echo one word, then let it ring
- **50 presets** for vocals, talk and comedy, guitars, synths, drums, bass, tails and return tracks. Save, share and import your own
- **No latency**
- **Undo, A/B, MIDI learn, Mini view, resizable window, help on hover**
- **Track link:** shares its spectrum, so Advanced EQ and Advanced MB can show where tracks mask each other
- **[All plugins in one window](https://github.com/straplocked/pfs-core/blob/main/docs/all-plugins.md):** see and change the Advanced plugins of every track from here

![Dragging time and feedback](docs/images/echo-drag.gif)

## Formats

VST3, CLAP and Standalone on macOS, Windows and Linux; AU on macOS. AAX if you have the Avid SDK.

## Building

CMake 3.25+ and a C++20 compiler (Clang 14+, GCC 12+, MSVC 2022).

```bash
git clone --recurse-submodules https://github.com/straplocked/advanced-delay.git
cd advanced-delay
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

More in [docs/building.md](docs/building.md).

## Documentation

- [Controls](docs/parameters.md)
- [Window and display](docs/ui.md)
- [Presets](docs/presets.md)
- [How the delay works](docs/dsp.md)
- [Code overview](docs/architecture.md)

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[GNU General Public License v3.0 or later](LICENSE).
