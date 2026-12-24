# Architecture

```text
Ardour MIDI/audio track
          |
          v
   LV2 bridge shell  ----> audio pass-through
          |
          v
  mapping/transform core ----> future CC and SysEx routing
          |
          v
   physical DIY synthesizer
```

The shell is intentionally thin. `src/midi_bridge.cpp` contains deterministic, host-independent transformation logic, so mapping behavior can be tested without launching Ardour. The LV2 shell uses the standard Atom sequence layout to forward MIDI events; the next implementation step is a small mapping engine that consumes `data/synth-registry.json`.

## Licensing boundary

The registry schema and code are MIT-licensed. Catalog entries, schematics, firmware, logos, and creator metadata remain separate inputs and must carry their own source and license fields. No external catalog data is bundled in this first milestone.
