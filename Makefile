CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -fPIC
CPPFLAGS += -Iinclude -Isrc
LDFLAGS ?=
PKG_CONFIG ?= pkg-config
WITH_UI ?= auto
UI_PACKAGES := x11 cairo-xlib lv2
ifeq ($(WITH_UI),auto)
  ENABLE_UI := $(shell $(PKG_CONFIG) --exists $(UI_PACKAGES) 2>/dev/null && echo 1)
else
  ENABLE_UI := $(WITH_UI)
endif
UI_CFLAGS = $(shell $(PKG_CONFIG) --cflags $(UI_PACKAGES))
UI_LIBS = $(shell $(PKG_CONFIG) --libs $(UI_PACKAGES))

BUILD := build
PLUGIN_BUNDLE := $(BUILD)/ardour-synth-bridge.lv2

.PHONY: all test test-ui clean install FORCE

ifeq ($(ENABLE_UI),1)
  UI_TARGET := $(PLUGIN_BUNDLE)/synthwave-ui.so
  UI_METADATA := lv2/synthwave-ui.ttl
endif

all: $(PLUGIN_BUNDLE)/ardour-synth-bridge.so $(PLUGIN_BUNDLE)/ardour-synth-bridge.ttl $(PLUGIN_BUNDLE)/manifest.ttl $(UI_TARGET)

$(BUILD):
	mkdir -p $(BUILD)

$(PLUGIN_BUNDLE):
	mkdir -p $(PLUGIN_BUNDLE)

$(BUILD)/midi_bridge.o: src/midi_bridge.cpp src/midi_bridge.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/plugin.o: src/plugin.cpp src/midi_bridge.hpp src/ports.hpp include/lv2/core/lv2.h include/lv2/atom/atom.h include/lv2/urid/urid.h | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(PLUGIN_BUNDLE)/ardour-synth-bridge.so: $(BUILD)/midi_bridge.o $(BUILD)/plugin.o | $(PLUGIN_BUNDLE)
	$(CXX) -shared $^ $(LDFLAGS) -o $@

# Re-evaluate the metadata when switching between full and core-only builds.
$(PLUGIN_BUNDLE)/ardour-synth-bridge.ttl: lv2/ardour-synth-bridge.ttl $(UI_METADATA) FORCE | $(PLUGIN_BUNDLE)
	cat $< $(UI_METADATA) > $@.tmp
	@cmp -s $@.tmp $@ || cp $@.tmp $@
	@rm $@.tmp

$(PLUGIN_BUNDLE)/synthwave-ui.so: src/ui/editor.cpp src/ui/panel.cpp src/ui/panel.hpp src/ports.hpp | $(PLUGIN_BUNDLE)
	$(CXX) $(UI_CFLAGS) $(CXXFLAGS) -shared src/ui/editor.cpp src/ui/panel.cpp $(LDFLAGS) $(UI_LIBS) -o $@

$(PLUGIN_BUNDLE)/manifest.ttl: lv2/manifest.ttl | $(PLUGIN_BUNDLE)
	cp $< $@

$(BUILD)/test_midi_bridge: tests/test_midi_bridge.cpp src/midi_bridge.cpp src/midi_bridge.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< src/midi_bridge.cpp -o $@

$(BUILD)/test_monitor: tests/test_monitor.cpp $(BUILD)/midi_bridge.o $(BUILD)/plugin.o src/ports.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(BUILD)/midi_bridge.o $(BUILD)/plugin.o -o $@

test: $(BUILD)/test_midi_bridge $(BUILD)/test_monitor
	$(BUILD)/test_midi_bridge
	$(BUILD)/test_monitor

$(BUILD)/test_ui: tests/test_ui.cpp $(PLUGIN_BUNDLE)/synthwave-ui.so src/ports.hpp
	$(CXX) $(UI_CFLAGS) $(CXXFLAGS) $< -L$(PLUGIN_BUNDLE) -l:synthwave-ui.so -Wl,-rpath,'$$ORIGIN/ardour-synth-bridge.lv2' $(UI_LIBS) -o $@

test-ui: $(BUILD)/test_ui
	$(BUILD)/test_ui

install: all
	mkdir -p "$(DESTDIR)$(HOME)/.lv2"
	cp -r $(PLUGIN_BUNDLE) "$(DESTDIR)$(HOME)/.lv2/"

clean:
	rm -rf $(BUILD)
