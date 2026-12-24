#include "midi_bridge.hpp"
#include "lv2/core/lv2.h"
#include "lv2/atom/atom.h"
#include "lv2/urid/urid.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
constexpr const char* kUri = "https://popstarsai.com/ardour-synth-bridge";
enum Port : uint32_t { AUDIO_IN, AUDIO_OUT, MIDI_IN, MIDI_OUT, BYPASS, CHANNEL, TRANSPOSE, PORT_COUNT };

struct Instance {
  double rate = 48000.0;
  const float* audio_in = nullptr;
  float* audio_out = nullptr;
  const LV2_Atom_Sequence* midi_in = nullptr;
  LV2_Atom_Sequence* midi_out = nullptr;
  const float* bypass = nullptr;
  const float* channel = nullptr;
  const float* transpose = nullptr;
  LV2_URID midi_event = 0;
};

LV2_Handle instantiate(const LV2_Descriptor*, double rate, const char*, const LV2_Feature* const* features) {
  auto* instance = new Instance;
  instance->rate = rate;
  if (features) {
    for (unsigned n = 0; features[n]; ++n) {
      if (std::strcmp(features[n]->URI, "http://lv2plug.in/ns/ext/urid#map") == 0) {
        const auto* map = static_cast<const LV2_URID_Map*>(features[n]->data);
        if (map && map->map) instance->midi_event = map->map(map->handle, "http://lv2plug.in/ns/ext/midi#MidiEvent");
      }
    }
  }
  return instance;
}

void connect_port(LV2_Handle handle, uint32_t port, void* data) {
  auto* i = static_cast<Instance*>(handle);
  switch (port) {
    case AUDIO_IN: i->audio_in = static_cast<const float*>(data); break;
    case AUDIO_OUT: i->audio_out = static_cast<float*>(data); break;
    case MIDI_IN: i->midi_in = static_cast<const LV2_Atom_Sequence*>(data); break;
    case MIDI_OUT: i->midi_out = static_cast<LV2_Atom_Sequence*>(data); break;
    case BYPASS: i->bypass = static_cast<const float*>(data); break;
    case CHANNEL: i->channel = static_cast<const float*>(data); break;
    case TRANSPOSE: i->transpose = static_cast<const float*>(data); break;
    default: break;
  }
}

void run(LV2_Handle handle, uint32_t frames) {
  auto* i = static_cast<Instance*>(handle);
  if (i->audio_in && i->audio_out) std::memcpy(i->audio_out, i->audio_in, sizeof(float) * frames);
  if (!i->midi_in || !i->midi_out) return;
  const uint32_t capacity = i->midi_out->atom.size;
  if (capacity < sizeof(LV2_Atom_Sequence_Body)) return;
  i->midi_out->atom.size = sizeof(LV2_Atom_Sequence_Body);
  i->midi_out->atom.type = i->midi_in->atom.type;
  i->midi_out->body.unit = i->midi_in->body.unit;
  i->midi_out->body.pad = 0;

  const uint8_t* input = reinterpret_cast<const uint8_t*>(i->midi_in) + sizeof(LV2_Atom_Sequence);
  const uint8_t* input_end = reinterpret_cast<const uint8_t*>(i->midi_in) + sizeof(LV2_Atom) + i->midi_in->atom.size;
  uint8_t* output = reinterpret_cast<uint8_t*>(i->midi_out) + sizeof(LV2_Atom_Sequence);
  const uint8_t* output_end = reinterpret_cast<uint8_t*>(i->midi_out) + sizeof(LV2_Atom) + capacity;
  asb::Config config;
  config.bypass = i->bypass && *i->bypass >= 0.5f;
  config.channel = i->channel ? std::clamp(static_cast<int>(std::lround(*i->channel)), 0, 16) : 0;
  config.transpose = i->transpose ? std::clamp(static_cast<int>(std::lround(*i->transpose)), -24, 24) : 0;

  while (input + sizeof(LV2_Atom_Event) <= input_end) {
    const auto* event = reinterpret_cast<const LV2_Atom_Event*>(input);
    const uint32_t padded = (sizeof(LV2_Atom_Event) + event->body.size + 7u) & ~7u;
    if (padded == 0 || input + padded > input_end) break;
    if (event->body.type == i->midi_event && event->body.size > 0 && event->body.size <= 3) {
      asb::MidiMessage message;
      message.size = static_cast<uint8_t>(event->body.size);
      std::memcpy(message.bytes.data(), input + sizeof(LV2_Atom_Event), message.size);
      asb::MidiMessage transformed;
      if (asb::transform(message, config, transformed)) {
        const uint32_t out_size = (sizeof(LV2_Atom_Event) + transformed.size + 7u) & ~7u;
        if (output + out_size > output_end) break;
        auto* out_event = reinterpret_cast<LV2_Atom_Event*>(output);
        out_event->time = event->time;
        out_event->body.size = transformed.size;
        out_event->body.type = i->midi_event;
        std::memcpy(output + sizeof(LV2_Atom_Event), transformed.bytes.data(), transformed.size);
        std::memset(output + sizeof(LV2_Atom_Event) + transformed.size, 0, out_size - sizeof(LV2_Atom_Event) - transformed.size);
        output += out_size;
        i->midi_out->atom.size += out_size;
      }
    }
    input += padded;
  }
}

void cleanup(LV2_Handle handle) { delete static_cast<Instance*>(handle); }
const void* extension_data(const char*) { return nullptr; }

const LV2_Descriptor descriptor{
  kUri, instantiate, connect_port, nullptr, run, nullptr, cleanup, extension_data
};
}

extern "C" const LV2_Descriptor* lv2_descriptor(uint32_t index) {
  return index == 0 ? &descriptor : nullptr;
}
