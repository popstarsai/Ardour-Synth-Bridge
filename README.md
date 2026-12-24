# Ardour Synth Bridge

An Ardour-first LV2 MIDI bridge for DIY hardware synthesizers.

The first milestone is deliberately small and useful: the plugin passes audio through, forwards MIDI, and can transpose or filter MIDI channels. That gives a hardware synth an automation- and session-friendly place inside Ardour without pretending to emulate the hardware.

## Synthwave editor

![The Synth Bridge editor showing its sunset terrain, audio peak and MIDI output meters, channel filter, transpose and pitch bypass controls](docs/synthwave-editor.png)

Open the plugin editor on an Ardour MIDI track. **Terrain** draws a wireframe valley whose ridges rise with the mono audio level. Forwarded MIDI messages pulse the sun and set the terrain in motion, including on MIDI-only tracks. **Envelope** plots five seconds of audio peak history from −60 to 0 dBFS. **Hold** freezes the picture while routing, automation and the two meters continue.

Use the step buttons to select a channel or semitone offset. **Pitch bypass** skips transposition while the channel filter stays active. Click a control to focus the editor, use Tab or Shift+Tab to move between controls, and press Space or Enter to activate one. Arrow keys adjust the focused channel or pitch stepper.

## Build

For the native Linux/X11 editor, install a C++17 compiler, Make, pkg-config, and the X11, Cairo and LV2 development packages. The following commands build it on Debian or Ubuntu.

```sh
sudo apt install build-essential pkg-config libx11-dev libcairo2-dev lv2-dev
make WITH_UI=1
make test
```

With a display available, `make test-ui` exercises the embedded editor. For a headless test machine with Xvfb installed, run `xvfb-run -a make test-ui`.

A plain `make` automatically includes the editor when its development packages are available. The core build and MIDI/monitor tests need only Make and a C++17 compiler. Build with `WITH_UI=0` to use the host’s generic controls.

```sh
make test
make WITH_UI=0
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
| Bypass | Skip pitch transposition on the channels selected by the filter |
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
