# Code overview

```
input ─┬──────────────────────────────────────────────────────────── dry ─┐
       └ send ─ routing ─(+)─ ceiling ─ memory ─ reader ─ filter ─ drive ─ smear ─┬─ make-up ─ tail ─ tail filter ─ width ─ duck ─ mix ─ output
                          └──────────── routing ─ feedback ──────────────────────┘
```

| Path | Purpose |
|---|---|
| `source/PluginProcessor` | Host interface, state, A/B, bypass, track link |
| `source/PluginEditor` | Window layout |
| `source/dsp/DelayEngine` | The whole audio path |
| `source/dsp/EchoLine.h` | Memory and reader: time changes, pitch, reverse |
| `source/dsp/EchoFilter.h`, `DriveStage.h`, `Smear.h`, `Modulator.h` | What happens to each repeat |
| `source/dsp/TailPlayer` | Freeze, and the clip to drag out |
| `source/export/ClipFile.h` | Writes the clip as a WAV file |
| `source/parameters/` | IDs, ranges, the atomics the audio thread reads |
| `source/presets/FactoryPresets.cpp` | The factory presets |
| `source/ui/components/EchoDisplay`, `TailPanel`, `ControlPanel` | The three parts of the window |
| `source/ui/help/HelpTextDatabase.h` | Help on hover |
| `source/utils/Constants.h`, `ValueNames.h` | Ranges; values as text |

## Tests

| File | Checks |
|---|---|
| `DelayTests` | Times to the sample, routing, time changes, feedback limits, filters, drive, pitch, reverse, ducking, mix, mono, bypass |
| `TailTests` | Freeze, reverse, speed, play modes, start on the beat, the clip and its file |
| `ConformanceTests` | The shared kit of pfs-core, track link, presets, window |
| `ProcessorTests` | State, undo, A/B, MIDI learn, layouts |
