CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -fPIC
CPPFLAGS += -Iinclude -Isrc
LDFLAGS ?=

BUILD := build
PLUGIN_BUNDLE := $(BUILD)/ardour-synth-bridge.lv2

.PHONY: all test clean install

all: $(PLUGIN_BUNDLE)/ardour-synth-bridge.so $(PLUGIN_BUNDLE)/ardour-synth-bridge.ttl $(PLUGIN_BUNDLE)/manifest.ttl

$(BUILD):
	mkdir -p $(BUILD)

$(PLUGIN_BUNDLE):
	mkdir -p $(PLUGIN_BUNDLE)

$(BUILD)/midi_bridge.o: src/midi_bridge.cpp src/midi_bridge.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD)/plugin.o: src/plugin.cpp src/midi_bridge.hpp include/lv2/core/lv2.h include/lv2/atom/atom.h include/lv2/urid/urid.h | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(PLUGIN_BUNDLE)/ardour-synth-bridge.so: $(BUILD)/midi_bridge.o $(BUILD)/plugin.o | $(PLUGIN_BUNDLE)
	$(CXX) -shared $^ $(LDFLAGS) -o $@

$(PLUGIN_BUNDLE)/ardour-synth-bridge.ttl: lv2/ardour-synth-bridge.ttl | $(PLUGIN_BUNDLE)
	cp $< $@

$(PLUGIN_BUNDLE)/manifest.ttl: lv2/manifest.ttl | $(PLUGIN_BUNDLE)
	cp $< $@

$(BUILD)/test_midi_bridge: tests/test_midi_bridge.cpp src/midi_bridge.cpp src/midi_bridge.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< src/midi_bridge.cpp -o $@

test: $(BUILD)/test_midi_bridge
	$(BUILD)/test_midi_bridge

install: all
	mkdir -p "$(DESTDIR)$(HOME)/.lv2"
	cp -r $(PLUGIN_BUNDLE) "$(DESTDIR)$(HOME)/.lv2/"

clean:
	rm -rf $(BUILD)
