#include "midi_bridge.hpp"
#include <algorithm>

namespace asb {

bool transform(const MidiMessage& input, const Config& config, MidiMessage& output) {
  output = input;
  if (input.size == 0) return false;
  const uint8_t status = input.bytes[0];
  if (status < 0x80 || status >= 0xF0) return true;

  const int message_channel = (status & 0x0F) + 1;
  if (config.channel != 0 && config.channel != message_channel) return false;
  if (config.bypass) return true;

  const uint8_t kind = status & 0xF0;
  if ((kind == 0x80 || kind == 0x90) && input.size >= 2) {
    const int note = std::clamp(static_cast<int>(input.bytes[1]) + config.transpose, 0, 127);
    output.bytes[1] = static_cast<uint8_t>(note);
  }
  return true;
}

std::vector<MidiMessage> transform_all(const std::vector<MidiMessage>& input, const Config& config) {
  std::vector<MidiMessage> result;
  result.reserve(input.size());
  for (const auto& message : input) {
    MidiMessage transformed;
    if (transform(message, config, transformed)) result.push_back(transformed);
  }
  return result;
}

} // namespace asb
