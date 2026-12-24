#include "lv2/atom/atom.h"
#include "lv2/core/lv2.h"
#include "ports.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>

// Assemble the feature just as a host would, independently of the bundled URID
// header. Its handle comes first in the public LV2 ABI.
namespace {
struct HostMap { void* handle; uint32_t (*map)(void*, const char*); };
struct Sequence {
  LV2_Atom_Sequence seq;
  LV2_Atom_Event event;
  uint8_t bytes[8];
};
}

int main() {
  int context = 0;
  HostMap mapping{&context, [](void* h, const char* uri) -> uint32_t {
    assert(h && std::strcmp(uri, "http://lv2plug.in/ns/ext/midi#MidiEvent") == 0);
    return 17;
  }};
  LV2_Feature feature{"http://lv2plug.in/ns/ext/urid#map", &mapping};
  const LV2_Feature* features[]{&feature, nullptr};
  const auto* d = lv2_descriptor(0);
  assert(d && !lv2_descriptor(1));
  LV2_Handle instance = d->instantiate(d, 48000, "", features);
  Sequence input{}, output{};
  input.seq.atom = {sizeof(Sequence) - sizeof(LV2_Atom), 5};
  input.event.body = {3,17}; input.event.time = 4;
  input.bytes[0] = 0x90; input.bytes[1] = 60; input.bytes[2] = 88;
  auto restore_capacity = [&]{ output.seq.atom.size = sizeof(Sequence) - sizeof(LV2_Atom); };
  std::array<float, 256> audio{}, copy{};
  audio[5] = -.75f;
  float channel = 2, transpose = 12, peak = 0, activity = 0;
  d->connect_port(instance, asb::AUDIO_IN, audio.data());
  d->connect_port(instance, asb::AUDIO_OUT, copy.data());
  d->connect_port(instance, asb::MIDI_IN, &input);
  d->connect_port(instance, asb::MIDI_OUT, &output);
  d->connect_port(instance, asb::CHANNEL, &channel);
  d->connect_port(instance, asb::TRANSPOSE, &transpose);
  d->connect_port(instance, asb::AUDIO_PEAK, &peak);
  d->connect_port(instance, asb::MIDI_ACTIVITY, &activity);
  restore_capacity(); d->run(instance, audio.size());
  assert(audio == copy && peak == .75f && activity == 0);
  assert(output.seq.atom.size == sizeof(LV2_Atom_Sequence_Body));

  channel = 0; output.seq.atom.size = sizeof(LV2_Atom_Sequence_Body);
  d->run(instance, audio.size());
  assert(activity == 0); // Full output buffer cannot signal a transmitted event.
  restore_capacity(); d->run(instance, audio.size());
  assert(activity == 1 && output.bytes[1] == 72 && output.bytes[2] == 88 && output.event.time == 4);
  input.seq.atom.size = sizeof(LV2_Atom_Sequence_Body); audio.fill(0);
  d->connect_port(instance, asb::AUDIO_OUT, audio.data()); // In-place routing.
  restore_capacity(); d->run(instance, audio.size());
  assert(peak > 0 && peak < .75f && activity > 0 && activity < 1);
  for (int n=0; n<400; ++n) { restore_capacity(); d->run(instance, audio.size()); }
  assert(peak == 0 && activity == 0);
  d->connect_port(instance, asb::AUDIO_PEAK, nullptr);
  d->connect_port(instance, asb::MIDI_ACTIVITY, nullptr);
  restore_capacity(); d->run(instance, audio.size());
  d->cleanup(instance);
}
