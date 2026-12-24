#pragma once

#include <array>
#include <cairo.h>
#include <cstddef>

namespace asb::ui {
constexpr int width = 800, height = 510;
struct Rect {
  double x, y, w, h;
  bool contains(double px, double py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

enum class Button { Terrain, Envelope, Hold, ChannelDown, ChannelUp, PitchDown, PitchUp, Bypass, Count };
inline constexpr std::array<Rect, static_cast<size_t>(Button::Count)> buttons{{
  {492, 99, 76, 28}, {568, 99, 82, 28}, {662, 99, 90, 28},
  {166, 419, 34, 34}, {203, 419, 34, 34}, {420, 419, 34, 34}, {457, 419, 34, 34},
  {528, 383, 248, 94}
}};

struct Panel {
  int channel = 0, transpose = 0;
  bool bypass = false, envelope = false, hold = false;
  float peak = 0, activity = 0;
  float scene_peak = 0, scene_activity = 0;
  double phase = 0;
  std::array<float, 151> history{};
  size_t next_sample = 0;
  Button focus = Button::Count, hover = Button::Count;
};

void draw(cairo_t* cr, const Panel& state);
}
