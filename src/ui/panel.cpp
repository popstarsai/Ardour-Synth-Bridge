#include "panel.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace asb::ui {
namespace {
constexpr double pi = 3.141592653589793;
constexpr unsigned ice = 0xf1edff, muted = 0xb9b5d4, mint = 0x7efce2, coral = 0xffaa84;
void ink(cairo_t* cr, unsigned rgb, double alpha = 1) {
  cairo_set_source_rgba(cr, ((rgb >> 16) & 255) / 255., ((rgb >> 8) & 255) / 255., (rgb & 255) / 255., alpha);
}
void stop(cairo_pattern_t* p, double offset, unsigned rgb, double alpha = 1) {
  cairo_pattern_add_color_stop_rgba(p, offset, ((rgb >> 16) & 255) / 255.,
                                    ((rgb >> 8) & 255) / 255., (rgb & 255) / 255., alpha);
}
void rounded(cairo_t* cr, Rect b, double r) {
  cairo_new_sub_path(cr);
  cairo_arc(cr, b.x + b.w - r, b.y + r, r, -pi / 2, 0);
  cairo_arc(cr, b.x + b.w - r, b.y + b.h - r, r, 0, pi / 2);
  cairo_arc(cr, b.x + r, b.y + b.h - r, r, pi / 2, pi);
  cairo_arc(cr, b.x + r, b.y + r, r, pi, 1.5 * pi);
  cairo_close_path(cr);
}
void box(cairo_t* cr, Rect b, double radius, unsigned fill, unsigned edge) {
  rounded(cr, b, radius); ink(cr, fill); cairo_fill_preserve(cr);
  ink(cr, edge); cairo_set_line_width(cr, 1); cairo_stroke(cr);
}
void line(cairo_t* cr, double x, double y, double x2, double y2, unsigned color, double alpha = 1, double weight = 1) {
  cairo_move_to(cr, x, y); cairo_line_to(cr, x2, y2);
  ink(cr, color, alpha); cairo_set_line_width(cr, weight); cairo_stroke(cr);
}
void disc(cairo_t* cr, double x, double y, double r, unsigned color, double alpha = 1) {
  cairo_arc(cr, x, y, r, 0, 2 * pi); ink(cr, color, alpha); cairo_fill(cr);
}
void label(cairo_t* cr, double x, double baseline, const char* text, double size,
           unsigned color = ice, bool mono = false, bool bold = false) {
  cairo_select_font_face(cr, mono ? "monospace" : "sans-serif", CAIRO_FONT_SLANT_NORMAL,
                         bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
  cairo_set_font_size(cr, size); ink(cr, color);
  cairo_move_to(cr, x, baseline); cairo_show_text(cr, text); cairo_new_path(cr);
}

// Project an open valley onto a perspective grid. The same vertices form the
// filled facets and their wireframe so the silhouettes follow the live surface.
struct Point { double x, y; };
Point vertex(int col, double depth, const Panel& s) {
  double x = col / 14.;
  double shoulder = std::min(1.0, std::max(0.0, (std::abs(x) - .16) * 2.4));
  double ridge = .54 + .23 * std::sin(col * .93 + depth * 5.2 + s.phase)
                     + .17 * std::cos(col * 1.53 - depth * 8.3 + s.phase * .6)
                     + .09 * std::sin(col * 2.8 + depth * 13.0);
  double z = .17 + depth * depth * 1.21;
  double lift = 124 * shoulder * ridge * (.75 + std::min(1.f, s.scene_peak) * .55);
  return {400 + x * (350 + 520 * depth), 251 + 87 * depth * depth - lift * (1.14 - .65 * depth) + z * 3};
}
void landscape(cairo_t* cr, const Panel& s) {
  auto* sky = cairo_pattern_create_linear(0, 85, 0, 333);
  stop(sky, 0, 0x13182e); stop(sky, .35, 0x382655); stop(sky, .67, 0xc95180);
  stop(sky, .79, 0xff887e); stop(sky, 1, 0x452657);
  cairo_set_source(cr, sky); cairo_paint(cr); cairo_pattern_destroy(sky);
  for (int n = 0; n < 83; ++n) {
    double x = 26 + (n * 197 + n * n * 13) % 749, y = 93 + (n * 181 + n * n * 7) % 134;
    disc(cr, x, y, n % 8 ? .65 : 1.1, 0xfff1de, .3 + (n % 5) * .10);
  }
  double radius = 61 + s.scene_activity * 3;
  auto* haze = cairo_pattern_create_radial(406, 207, 10, 406, 207, 122);
  stop(haze, 0, 0xffad74, .55); stop(haze, .53, 0xff835f, .20); stop(haze, 1, 0xff647d, 0);
  cairo_set_source(cr, haze); cairo_paint(cr); cairo_pattern_destroy(haze);
  cairo_save(cr); cairo_arc(cr, 406, 211, radius, 0, 2*pi); cairo_clip(cr);
  auto* sun = cairo_pattern_create_linear(0, 148, 0, 268);
  stop(sun, 0, 0xffe6aa); stop(sun, .48, 0xffb375); stop(sun, 1, 0xff488d);
  cairo_set_source(cr, sun); cairo_rectangle(cr, 337, 144, 139, 62); cairo_fill(cr);
  for (double y = 207; y < 277;) {
    double gap = 1.3 + (y - 207) * .079;
    cairo_rectangle(cr, 336, y, 141, 5); cairo_fill(cr); y += 5 + gap;
  }
  cairo_pattern_destroy(sun); cairo_restore(cr);

  // Distant ridges sit behind the illuminated foreground mesh.
  for (int layer = 0; layer < 2; ++layer) {
    cairo_move_to(cr, 24, 268);
    for (int n = 0; n <= 94; ++n) {
      double y = 245 + layer*5 + 6*std::sin(n*.19 + layer) + 2.4*std::sin(n*.81);
      cairo_line_to(cr, 24 + n*8, y);
    }
    cairo_line_to(cr, 776, 268); cairo_close_path(cr);
    ink(cr, layer ? 0x7d4771 : 0xb06688, .85); cairo_fill(cr);
  }
  for (int row = 0; row < 13; ++row) {
    double back = row / 12., front = (row + 1) / 12.;
    for (int col = -18; col < 18; ++col) {
      auto a = vertex(col, back, s), b = vertex(col+1, back, s);
      auto c = vertex(col+1, front, s), d = vertex(col, front, s);
      if (std::max(b.x,c.x) < 22 || std::min(a.x,d.x) > 778) continue;
      cairo_move_to(cr, a.x, a.y); cairo_line_to(cr, b.x, b.y);
      cairo_line_to(cr, c.x, c.y); cairo_line_to(cr, d.x, d.y); cairo_close_path(cr);
      unsigned fill = row < 3 ? 0x51315f : row < 7 ? 0x30234d : 0x191b38;
      ink(cr, fill); cairo_fill_preserve(cr);
      unsigned wire = col < -2 ? 0xd28aff : col > 2 ? 0x66e4e6 : 0xff9bbf;
      ink(cr, wire, .39 + .27 * (1-back) + .13 * s.scene_activity);
      cairo_set_line_width(cr, .7); cairo_stroke(cr);
      if (std::abs(col) > 2) {
        cairo_move_to(cr, a.x, a.y); cairo_line_to(cr, b.x, b.y); cairo_line_to(cr, c.x, c.y);
        cairo_close_path(cr); ink(cr, wire, .025 + .04 * std::abs(std::sin(col + row))); cairo_fill(cr);
        line(cr, a.x, a.y, c.x, c.y, wire, .31, .65);
      }
    }
  }
}
double normalized_db(float peak) {
  return peak > .001f ? std::clamp((20. * std::log10(peak) + 60.) / 60., 0., 1.) : 0.;
}
void envelope(cairo_t* cr, const Panel& s) {
  ink(cr, 0x16172c); cairo_paint(cr);
  constexpr double left = 94, right = 750, top = 155, bottom = 302;
  for (int n = 0; n <= 4; ++n) {
    double y = top + (bottom-top)*n/4.;
    char db[12]; std::snprintf(db, sizeof db, "%d dB", -15*n);
    label(cr, 40, y+4, db, 11, muted, true); line(cr, left, y, right, y, 0x584667, .7);
  }
  for (int n = 0; n <= 10; ++n)
    line(cr, left + (right-left)*n/10, top, left + (right-left)*n/10, bottom, 0x48415b, .6);
  label(cr, left, 319, "−5 s", 10, muted, true);
  label(cr, right-19, 319, "Now", 10, muted, true);
  for (size_t n = 0; n < s.history.size(); ++n) {
    double x = left + (right-left)*n/(s.history.size()-1);
    double y = bottom - (bottom-top)*normalized_db(s.history[(s.next_sample+n)%s.history.size()]);
    if (n == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
  }
  cairo_path_t* trace = cairo_copy_path(cr);
  cairo_line_to(cr, right, bottom); cairo_line_to(cr, left, bottom); cairo_close_path(cr);
  auto* fill = cairo_pattern_create_linear(0, top, 0, bottom);
  stop(fill, 0, mint, .43); stop(fill, 1, 0xbf73ea, .04);
  cairo_set_source(cr, fill); cairo_fill(cr); cairo_pattern_destroy(fill);
  cairo_append_path(cr, trace); cairo_path_destroy(trace);
  ink(cr, mint); cairo_set_line_width(cr, 1.8); cairo_stroke(cr);
}
void stepper(cairo_t* cr, const Panel& s, Button id, bool plus, bool enabled) {
  Rect r = buttons[static_cast<size_t>(id)];
  box(cr, r, 6, s.hover == id && enabled ? 0x38354e : 0x252436, 0x464259);
  double x = r.x + 17, y = r.y + 17;
  unsigned color = enabled ? ice : 0x69667b;
  line(cr, x-4.5, y, x+4.5, y, color, 1, 1.5);
  if (plus) line(cr, x, y-4.5, x, y+4.5, color, 1, 1.5);
}
void meters(cairo_t* cr, const Panel& s) {
  ink(cr, 0x111320); cairo_rectangle(cr, 24, 326, 752, 40); cairo_fill(cr);
  label(cr, 42, 350, "AUDIO PEAK", 11, muted, true, true);
  char value[24] = "−∞ dBFS";
  if (s.peak > .000001f) std::snprintf(value, sizeof value, "%+.1f dBFS", 20.*std::log10(s.peak));
  label(cr, 126, 351, value, 13, ice, true);
  double level = normalized_db(s.peak);
  for (int n = 0; n < 31; ++n) {
    unsigned color = (n+.5)/31. <= level ? (n < 22 ? mint : coral) : 0x333246;
    ink(cr, color); cairo_rectangle(cr, 237+n*8, 342, 5.5, 8); cairo_fill(cr);
  }
  line(cr, 516, 335, 516, 357, 0x393448);
  label(cr, 539, 350, "MIDI OUT", 11, muted, true, true);
  for (int n = 0; n < 9; ++n) {
    double h = 4+n*1.25;
    ink(cr, (n+.5)/9. <= s.activity ? coral : 0x393447);
    cairo_rectangle(cr, 653+n*11, 350-h, 6, h); cairo_fill(cr);
  }
}
} // namespace

void draw(cairo_t* cr, const Panel& s) {
  ink(cr, 0x11121d); cairo_paint(cr);
  // A slotted rising-sun mark shares the palette and contour of the display.
  box(cr, {24, 21, 46, 45}, 10, 0x272235, 0x514056);
  for (int n=0; n<4; ++n) {
    double span = 5+n*2.7;
    line(cr, 47-span, 33+n*5, 47+span, 33+n*5, n<2 ? 0xffba87 : 0xee87ad, 1, 2.7);
  }
  line(cr, 33, 54, 61, 54, mint, 1, 2);
  label(cr, 84, 32, "ARDOUR  /  MIDI UTILITY", 10.5, 0xc4b9ce, true, true);
  label(cr, 82, 61, "Synth Bridge", 30, ice, false, true);
  disc(cr, 607, 46, 3.3, mint);
  label(cr, 620, 50, "MIDI IN", 11, muted, true, true);
  line(cr, 678, 46, 698, 46, 0x8e899f);
  line(cr, 694, 42, 698, 46, 0x8e899f); line(cr, 694, 50, 698, 46, 0x8e899f);
  label(cr, 714, 50, "MIDI OUT", 11, muted, true, true);

  Rect display{24, 80, 752, 286};
  cairo_save(cr); rounded(cr, display, 12); cairo_clip(cr);
  if (s.envelope) envelope(cr, s); else landscape(cr, s);
  // Keep the instruments legible across the bright horizon.
  auto* shade = cairo_pattern_create_linear(0, 80, 0, 147);
  stop(shade, 0, 0x111324, .84); stop(shade, 1, 0x111324, 0);
  cairo_set_source(cr, shade); cairo_paint(cr); cairo_pattern_destroy(shade);
  line(cr, 43, 107, 48, 107, mint, 1, 1.6); line(cr, 48, 107, 51, 101, mint, 1, 1.6);
  line(cr, 51, 101, 55, 112, mint, 1, 1.6); line(cr, 55, 112, 58, 106, mint, 1, 1.6);
  label(cr, 65, 110, "SIGNAL VIEW", 10.5, mint, true, true);
  label(cr, 41, 136, s.envelope ? "Peak history" : "Neon horizon", 23, ice, false, true);
  box(cr, {492, 99, 158, 28}, 6, 0x191828, 0x55495e);
  for (int n=0; n<2; ++n) {
    Rect b = buttons[n];
    if (s.envelope == static_cast<bool>(n) || s.hover == static_cast<Button>(n)) {
      rounded(cr, {b.x+2,b.y+2,b.w-4,b.h-4}, 4);
      ink(cr, s.envelope == static_cast<bool>(n) ? 0x4a3e57 : 0x2d293b); cairo_fill(cr);
    }
    label(cr, b.x + 13, 118, n ? "Envelope" : "Terrain", 12, ice, false, true);
  }
  box(cr, buttons[2], 6, s.hold || s.hover == Button::Hold ? 0x463747 : 0x191828, 0x55495e);
  if (s.hold) {
    cairo_move_to(cr, 676,108); cairo_line_to(cr,682,113); cairo_line_to(cr,676,118);
    cairo_close_path(cr); ink(cr, coral); cairo_fill(cr);
  } else {
    line(cr, 678, 108, 678, 118, mint, 1, 2); line(cr, 682, 108, 682, 118, mint, 1, 2);
  }
  label(cr, 692, 118, s.hold ? "Resume" : "Hold", 12, ice, false, true);
  meters(cr, s); cairo_restore(cr);
  rounded(cr, display, 12); ink(cr, 0x51465c); cairo_set_line_width(cr, 1); cairo_stroke(cr);

  box(cr, {24, 383, 234, 94}, 9, 0x1d1d2b, 0x393747);
  box(cr, {270, 383, 246, 94}, 9, 0x1d1d2b, 0x393747);
  box(cr, buttons[7], 9, s.hover == Button::Bypass ? 0x302735 : 0x201e2b, 0x423747);
  label(cr, 41, 407, "CHANNEL FILTER", 11, muted, true, true);
  label(cr, 287, 407, "TRANSPOSE", 11, muted, true, true);
  label(cr, 546, 407, "PITCH BYPASS", 11, muted, true, true);
  char channel[12] = "All";
  if (s.channel) std::snprintf(channel, sizeof channel, "%02d", s.channel);
  label(cr, 40, 452, channel, 28, ice, false, true);
  char pitch[12]; std::snprintf(pitch, sizeof pitch, "%+d", s.transpose);
  label(cr, 286, 452, s.transpose ? pitch : "0", 28, s.bypass ? muted : ice, false, true);
  label(cr, 361, 450, "st", 13, muted, true);
  stepper(cr,s,Button::ChannelDown,false,s.channel>0); stepper(cr,s,Button::ChannelUp,true,s.channel<16);
  stepper(cr,s,Button::PitchDown,false,s.transpose>-24); stepper(cr,s,Button::PitchUp,true,s.transpose<24);
  label(cr, 545, 452, s.bypass ? "On" : "Off", 28, s.bypass ? coral : ice, false, true);
  box(cr, {698, 424, 57, 27}, 13.5, s.bypass ? 0x8f4b52 : 0x333243, s.bypass ? coral : 0x5c576c);
  disc(cr, s.bypass ? 741.5 : 711.5, 437.5, 9.5, s.bypass ? 0xffceb7 : 0xd5cfdf);
  label(cr, 25, 496, "AUDIO THRU  /  MONO", 10, 0xa39eb5, true);
  label(cr, 686, 496, "LV2  /  ASB", 10, 0xa39eb5, true);
  if (s.focus != Button::Count) {
    Rect b = buttons[static_cast<size_t>(s.focus)];
    rounded(cr, {b.x+1.5,b.y+1.5,b.w-3,b.h-3}, 5);
    ink(cr, mint); cairo_set_line_width(cr, 1.6); cairo_stroke(cr);
  }
}
} // namespace asb::ui
