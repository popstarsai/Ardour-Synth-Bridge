# Ardour Synth Bridge

An Ardour-first LV2 MIDI bridge for DIY hardware synthesizers.

The first milestone is deliberately small and useful: the plugin passes audio through, forwards MIDI, and can transpose or filter MIDI channels. That gives a hardware synth an automation- and session-friendly place inside Ardour without pretending to emulate the hardware.

## Build

The build has no external dependency for the core tests. A C++ compiler is enough:

```sh
make test
make
```

The LV2 bundle is written to `build/ardour-synth-bridge.lv2/`. Install it to an LV2 search path, for example:

```sh
mkdir -p "$HOME/.lv2"
cp -r build/ardour-synth-bridge.lv2 "$HOME/.lv2/"
```

Restart Ardour or rescan plugins. Add **DIY Synth MIDI Bridge** as an LV2 plugin on a MIDI-capable track.

## Current controls

| Control | Meaning |
| --- | --- |
| Bypass | Copy MIDI unchanged when enabled |
| MIDI channel | `0` = all channels, `1`–`16` = only that channel |
| Transpose | Note offset from `-24` to `24` semitones |

The bridge is intentionally non-destructive: unknown MIDI messages are forwarded unchanged, note velocities and controller values are preserved, and audio is copied sample-for-sample.

## Project boundaries

`data/synth-registry.json` is the project’s own schema and initial example data. It does not copy the DIY Synths website’s catalog or metadata. Each future mapping should record its source URL and license explicitly, and third-party data should remain in a separately attributable data package.

## Roadmap

1. MIDI learn and hardware-specific CC/SysEx mapping.
2. Patch snapshot/recall stored in Ardour sessions.
3. Optional mapping packs for individual synths.
4. Faust/DPF emulation plugins only where the upstream license and DSP source permit it.
