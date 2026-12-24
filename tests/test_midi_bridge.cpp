#include "midi_bridge.hpp"
#include <cassert>
#include <iostream>

using asb::Config;
using asb::MidiMessage;

int main() {
  MidiMessage note{{0x90, 60, 100}, 3};
  MidiMessage cc{{0xB0, 74, 80}, 3};

  auto shifted = asb::transform_all({note, cc}, Config{false, 0, 12});
  assert(shifted.size() == 2);
  assert(shifted[0].bytes[1] == 72);
  assert(shifted[1].bytes[1] == 74);

  auto filtered = asb::transform_all({note, MidiMessage{{0x91, 61, 100}, 3}}, Config{false, 1, 0});
  assert(filtered.size() == 1 && filtered[0].bytes[0] == 0x90);

  auto clipped = asb::transform_all({note}, Config{false, 0, 100});
  assert(clipped[0].bytes[1] == 127);

  auto bypassed = asb::transform_all({note}, Config{true, 0, 12});
  assert(bypassed[0].bytes[1] == 60);

  std::cout << "midi bridge tests passed\n";
}
