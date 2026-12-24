#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace asb {

struct Config {
  bool bypass = false;
  int channel = 0;    // 0 means every channel; 1..16 selects a channel.
  int transpose = 0;  // semitones.
};

struct MidiMessage {
  std::array<uint8_t, 3> bytes{0, 0, 0};
  uint8_t size = 0;
};

bool transform(const MidiMessage& input, const Config& config, MidiMessage& output);
std::vector<MidiMessage> transform_all(const std::vector<MidiMessage>& input, const Config& config);

} // namespace asb
