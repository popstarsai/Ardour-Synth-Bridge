#pragma once

#include <cstdint>

namespace asb {
inline constexpr char kUri[] = "https://popstarsai.com/ardour-synth-bridge";
inline constexpr char kUiUri[] = "https://popstarsai.com/ardour-synth-bridge#synthwave";
enum Port : uint32_t {
  AUDIO_IN, AUDIO_OUT, MIDI_IN, MIDI_OUT, BYPASS, CHANNEL, TRANSPOSE, AUDIO_PEAK, MIDI_ACTIVITY
};
}
