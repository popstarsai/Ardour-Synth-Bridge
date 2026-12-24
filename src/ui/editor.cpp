#include "panel.hpp"
#include "../ports.hpp"
#include <lv2/ui/ui.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <cairo-xlib.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>

namespace asb::ui {
namespace {
using Clock = std::chrono::steady_clock;

struct Editor {
  Display* display = nullptr;
  Window window = 0;
  cairo_surface_t* surface = nullptr;
  cairo_surface_t* frame = nullptr;
  LV2UI_Write_Function write = nullptr;
  LV2UI_Controller controller = nullptr;
  const LV2UI_Touch* touch = nullptr;
  Panel panel;
  int w = width, h = height;
  bool dirty = true;
  Clock::time_point last = Clock::now();

  ~Editor() {
    if (frame) cairo_surface_destroy(frame);
    if (surface) cairo_surface_destroy(surface);
    if (window) XDestroyWindow(display, window);
    if (display) XCloseDisplay(display);
  }

  double scale() const { return std::min(double(w)/width, double(h)/height); }

  Button hit(int x, int y) const {
    const double factor = scale();
    const double px = (x - (w - width*factor)/2)/factor, py = (y - (h - height*factor)/2)/factor;
    for (size_t n = 0; n < buttons.size(); ++n)
      if (buttons[n].contains(px, py)) return static_cast<Button>(n);
    return Button::Count;
  }

  void render() {
    if (!frame) frame = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
    cairo_t* cr = cairo_create(frame);
    cairo_set_source_rgb(cr, .067, .071, .114); cairo_paint(cr);
    const double factor = scale();
    cairo_save(cr); cairo_translate(cr, (w-width*factor)/2, (h-height*factor)/2);
    cairo_scale(cr, factor, factor);
    draw(cr, panel);
    cairo_restore(cr); cairo_destroy(cr);
    // Present one completed frame. The terrain is rasterized locally even on
    // remote X servers, and the host never sees partially painted triangles.
    cr = cairo_create(surface);
    cairo_set_source_surface(cr, frame, 0, 0); cairo_paint(cr); cairo_destroy(cr);
    cairo_surface_flush(surface); XFlush(display);
  }

  void edit(Port port, int value) {
    float number = static_cast<float>(value);
    if (touch) touch->touch(touch->handle, port, true);
    write(controller, port, sizeof(number), 0, &number);
    if (touch) touch->touch(touch->handle, port, false);
  }

  void press(Button b, int direction = 0) {
    switch (b) {
      case Button::Terrain: panel.envelope = false; break;
      case Button::Envelope: panel.envelope = true; break;
      case Button::Hold: panel.hold = !panel.hold; break;
      case Button::ChannelDown: case Button::ChannelUp: {
        int step = direction ? direction : (b == Button::ChannelUp ? 1 : -1);
        int value = std::clamp(panel.channel + step, 0, 16);
        if (value != panel.channel) { panel.channel = value; edit(CHANNEL, value); }
        break;
      }
      case Button::PitchDown: case Button::PitchUp: {
        int step = direction ? direction : (b == Button::PitchUp ? 1 : -1);
        int value = std::clamp(panel.transpose + step, -24, 24);
        if (value != panel.transpose) { panel.transpose = value; edit(TRANSPOSE, value); }
        break;
      }
      case Button::Bypass: panel.bypass = !panel.bypass; edit(BYPASS, panel.bypass); break;
      case Button::Count: return;
    }
    dirty = true;
  }

  void key(XKeyEvent& event) {
    KeySym sym = XLookupKeysym(&event, 0);
    if (sym == XK_Tab || sym == XK_ISO_Left_Tab) {
      bool back = (event.state & ShiftMask) || sym == XK_ISO_Left_Tab;
      int count = static_cast<int>(Button::Count);
      int current = panel.focus == Button::Count ? (back ? 0 : -1) : static_cast<int>(panel.focus);
      panel.focus = static_cast<Button>((current + (back ? -1 : 1) + count) % count);
      dirty = true;
    } else if (sym == XK_space || sym == XK_Return || sym == XK_KP_Enter) {
      press(panel.focus);
    } else if (panel.focus >= Button::ChannelDown && panel.focus <= Button::PitchUp) {
      if (sym == XK_Left || sym == XK_Down) press(panel.focus, -1);
      if (sym == XK_Right || sym == XK_Up) press(panel.focus, 1);
    }
  }

  void events() {
    while (XPending(display)) {
      XEvent event; XNextEvent(display, &event);
      switch (event.type) {
        case Expose: dirty = true; break;
        case ConfigureNotify:
          w = std::max(1, event.xconfigure.width); h = std::max(1, event.xconfigure.height);
          if (frame) { cairo_surface_destroy(frame); frame = nullptr; }
          cairo_xlib_surface_set_size(surface, w, h); dirty = true; break;
        case DestroyNotify: window = 0; return;
        case ButtonPress:
          if (event.xbutton.button == Button1) {
            XSetInputFocus(display, window, RevertToParent, event.xbutton.time);
            panel.focus = hit(event.xbutton.x, event.xbutton.y); press(panel.focus); dirty = true;
          }
          break;
        case KeyPress: key(event.xkey); break;
        case MotionNotify: {
          Button next = hit(event.xmotion.x, event.xmotion.y);
          if (next != panel.hover) { panel.hover = next; dirty = true; }
          break;
        }
        case LeaveNotify: panel.hover = Button::Count; dirty = true; break;
        case FocusOut:
          // Switching from implicit pointer focus to explicit keyboard focus
          // delivers a NotifyPointer FocusOut immediately before FocusIn.
          if (event.xfocus.detail != NotifyPointer) { panel.focus = Button::Count; dirty = true; }
          break;
      }
    }
  }
};

LV2UI_Handle instantiate(const LV2UI_Descriptor*, const char* plugin, const char*,
                         LV2UI_Write_Function write, LV2UI_Controller controller,
                         LV2UI_Widget* widget, const LV2_Feature* const* features) {
  if (!plugin || std::strcmp(plugin, kUri) || !widget || !write) return nullptr;
  Window parent = 0;
  const LV2UI_Resize* host_resize = nullptr;
  auto ui = std::make_unique<Editor>();
  for (auto f = features; f && *f; ++f) {
    if (!std::strcmp((*f)->URI, LV2_UI__parent)) parent = reinterpret_cast<uintptr_t>((*f)->data);
    if (!std::strcmp((*f)->URI, LV2_UI__resize)) host_resize = static_cast<const LV2UI_Resize*>((*f)->data);
    if (!std::strcmp((*f)->URI, LV2_UI__touch)) ui->touch = static_cast<const LV2UI_Touch*>((*f)->data);
  }
  if (!parent || !(ui->display = XOpenDisplay(nullptr))) return nullptr;
  XWindowAttributes attr{};
  if (!XGetWindowAttributes(ui->display, parent, &attr)) return nullptr;
  ui->window = XCreateSimpleWindow(ui->display, parent, 0, 0, width, height, 0, 0, 0);
  ui->surface = cairo_xlib_surface_create(ui->display, ui->window, attr.visual, width, height);
  if (cairo_surface_status(ui->surface) != CAIRO_STATUS_SUCCESS) return nullptr;
  ui->write = write; ui->controller = controller;
  XSelectInput(ui->display, ui->window, ExposureMask | StructureNotifyMask | ButtonPressMask |
               KeyPressMask | PointerMotionMask | LeaveWindowMask | FocusChangeMask);
  XStoreName(ui->display, ui->window, "Synth Bridge");
  XMapWindow(ui->display, ui->window);
  ui->render();
  *widget = reinterpret_cast<LV2UI_Widget>(ui->window);
  if (host_resize && host_resize->ui_resize) host_resize->ui_resize(host_resize->handle, width, height);
  return ui.release();
}

void port_event(LV2UI_Handle handle, uint32_t port, uint32_t size, uint32_t format, const void* data) {
  if (!data || size != sizeof(float) || format) return;
  auto& ui = *static_cast<Editor*>(handle);
  float v; std::memcpy(&v, data, sizeof v);
  if (!std::isfinite(v)) return;
  switch (port) {
    case BYPASS: ui.panel.bypass = v >= .5f; break;
    case CHANNEL: ui.panel.channel = static_cast<int>(std::lround(std::clamp(v, 0.f, 16.f))); break;
    case TRANSPOSE: ui.panel.transpose = static_cast<int>(std::lround(std::clamp(v,-24.f,24.f))); break;
    case AUDIO_PEAK:
      v = std::max(0.f,v); if (ui.panel.peak == v) return; ui.panel.peak = v; break;
    case MIDI_ACTIVITY:
      v = std::clamp(v,0.f,1.f); if (ui.panel.activity == v) return; ui.panel.activity = v; break;
    default: return;
  }
  ui.dirty = true;
}

int idle(LV2UI_Handle handle) {
  auto& ui = *static_cast<Editor*>(handle);
  ui.events();
  if (!ui.window) return 1;
  const auto now = Clock::now();
  double elapsed = std::chrono::duration<double>(now - ui.last).count();
  constexpr double period = 1.0 / 30.0;
  if (elapsed < period) return 0;
  const double steps = std::floor(elapsed / period);
  // Retain the fractional time so a 33 ms host timer still draws at 30 Hz.
  ui.last = now - std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(std::fmod(elapsed, period)));
  auto& p = ui.panel;
  if (!p.hold) {
    bool moving = p.peak > .00001f || p.activity > 0;
    bool had_history = p.envelope && std::any_of(p.history.begin(), p.history.end(), [](float v){return v > .001f;});
    p.scene_peak = p.peak; p.scene_activity = p.activity;
    if (moving) p.phase = std::fmod(p.phase + std::min(.15, elapsed) * (p.activity + std::min(1.f,p.peak)), 10*3.141592653589793);
    const size_t count = static_cast<size_t>(std::min(steps, double(p.history.size())));
    const float previous = p.history[(p.next_sample + p.history.size() - 1) % p.history.size()];
    for (size_t n = 0; n < count; ++n) {
      p.history[p.next_sample] = n + 1 == count ? p.peak : previous;
      p.next_sample = (p.next_sample + 1) % p.history.size();
    }
    ui.dirty |= moving || had_history;
  }
  if (ui.dirty) { ui.render(); ui.dirty = false; }
  return 0;
}

int resize(LV2UI_Feature_Handle handle, int w, int h) {
  if (w <= 0 || h <= 0) return 1;
  auto& ui = *static_cast<Editor*>(handle);
  XResizeWindow(ui.display, ui.window, w, h); XFlush(ui.display);
  return 0;
}
void cleanup(LV2UI_Handle handle) { delete static_cast<Editor*>(handle); }
const void* extension(const char* uri) {
  static const LV2UI_Idle_Interface loop{idle};
  static const LV2UI_Resize sizing{nullptr, resize};
  if (!std::strcmp(uri, LV2_UI__idleInterface)) return &loop;
  if (!std::strcmp(uri, LV2_UI__resize)) return &sizing;
  return nullptr;
}
const LV2UI_Descriptor descriptor{kUiUri, instantiate, cleanup, port_event, extension};
} // namespace
} // namespace asb::ui

LV2_SYMBOL_EXPORT const LV2UI_Descriptor* lv2ui_descriptor(uint32_t index) {
  return index == 0 ? &asb::ui::descriptor : nullptr;
}
