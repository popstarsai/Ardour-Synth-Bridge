// Run with make test-ui under X11 (or xvfb-run -a make test-ui).
#include "../src/ports.hpp"
#include <lv2/ui/ui.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <cassert>
#include <chrono>
#include <cstring>
#include <thread>

using namespace asb;

struct Host {
  int writes = 0;
  uint32_t port = 0;
  float value = 0;
  bool grabbed = false;
};

int main() {
  Display* display = XOpenDisplay(nullptr);
  assert(display && "test-ui needs an X11 display");
  Window parent = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1000, 700, 0, 0, 0);
  XMapWindow(display, parent); XSync(display, False);
  Host host;
  const auto* d = lv2ui_descriptor(0);
  assert(d && !lv2ui_descriptor(1));
  LV2UI_Touch touch{&host, [](void* handle, uint32_t, bool grabbed) {
    auto* h = static_cast<Host*>(handle); assert(h->grabbed != grabbed); h->grabbed = grabbed;
  }};
  LV2_Feature parent_feature{LV2_UI__parent, reinterpret_cast<void*>(parent)};
  LV2_Feature touch_feature{LV2_UI__touch, &touch};
  const LV2_Feature* features[]{&parent_feature, &touch_feature, nullptr};
  auto write = [](void* handle, uint32_t port, uint32_t size, uint32_t format, const void* data) {
    auto* h = static_cast<Host*>(handle);
    assert(h->grabbed && size == sizeof(float) && format == 0);
    ++h->writes; h->port = port; std::memcpy(&h->value, data, size);
  };
  LV2UI_Widget widget{};
  assert(!d->instantiate(d, kUri, "", write, &host, &widget, nullptr));
  LV2UI_Handle ui = d->instantiate(d, kUri, "", write, &host, &widget, features);
  assert(ui && widget);
  Window child = reinterpret_cast<uintptr_t>(widget);
  const auto* loop = static_cast<const LV2UI_Idle_Interface*>(d->extension_data(LV2_UI__idleInterface));
  const auto* resize = static_cast<const LV2UI_Resize*>(d->extension_data(LV2_UI__resize));
  assert(loop && resize);
  auto tick = [&]{
    XSync(display, False); std::this_thread::sleep_for(std::chrono::milliseconds(36));
    assert(loop->idle(ui) == 0);
  };
  auto click = [&](int x, int y) {
    XEvent e{}; e.xbutton.type = ButtonPress; e.xbutton.display = display; e.xbutton.window = child;
    e.xbutton.button = Button1; e.xbutton.x = x; e.xbutton.y = y;
    XSendEvent(display, child, False, ButtonPressMask, &e); tick();
  };
  auto key = [&](KeySym sym) {
    XEvent e{}; e.xkey.type = KeyPress; e.xkey.display = display; e.xkey.window = child;
    e.xkey.keycode = XKeysymToKeycode(display, sym);
    XSendEvent(display, child, False, KeyPressMask, &e); tick();
  };
  auto send = [&](uint32_t port, float value){d->port_event(ui, port, sizeof value, 0, &value);};
  send(CHANNEL, 14); send(TRANSPOSE, -12); send(BYPASS, 0); send(AUDIO_PEAK, .5f); send(MIDI_ACTIVITY, 1);
  tick(); assert(host.writes == 0);
  click(220,435); assert(host.port == CHANNEL && host.value == 15);
  key(XK_Right); assert(host.value == 16);
  key(XK_Right); assert(host.writes == 2);
  click(434,435); assert(host.port == TRANSPOSE && host.value == -13);
  click(720,435); assert(host.port == BYPASS && host.value == 1);
  key(XK_space); assert(host.value == 0 && !host.grabbed);
  int previous = host.writes;
  click(598,113); click(701,113); click(520,113); // All visual options stay local.
  assert(host.writes == previous);
  assert(resize->ui_resize(ui, 0, 0) != 0 && resize->ui_resize(ui, 960, 612) == 0);
  XWindowAttributes attr{};
  for (int attempt = 0; attempt < 20; ++attempt) {
    tick(); XGetWindowAttributes(display, child, &attr);
    if (attr.width == 960 && attr.height == 612) break;
  }
  assert(attr.width == 960 && attr.height == 612);
  click(220*1.2,435*1.2); assert(host.writes == previous); // Channel already at 16.
  click(183*1.2,435*1.2); assert(host.port == CHANNEL && host.value == 15);
  d->cleanup(ui); XDestroyWindow(display, parent); XCloseDisplay(display);
}
