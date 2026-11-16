# Builds the synth-101 emulator: the firmware in src/ and the libraries it uses, unchanged, against
# the host core in core/, with the panel in panel/. Run from anywhere:
#
#   make -C tools/emulator          build
#   make -C tools/emulator run      build and start
#
# Needs SDL2 (brew install sdl2) and the PlatformIO build's libraries (pio run fetches them).

ROOT := $(abspath ../..)
HERE := $(abspath .)
BUILD := $(ROOT)/.pio/emulator
APP := $(BUILD)/synth-101-emulator

PIO_HOME ?= $(or $(PLATFORMIO_CORE_DIR),$(HOME)/.platformio)
TEENSY := $(PIO_HOME)/packages/framework-arduinoteensy
AUDIO := $(TEENSY)/libraries/Audio
LIBDEPS := $(ROOT)/.pio/libdeps/teensy41
HEXEFX := $(LIBDEPS)/hexefx_audiolib_i16/src
# Make can't take paths with spaces, so the GFX library is reached through a link.
GFX := $(BUILD)/links/gfx

FIRMWARE_SRCS := $(wildcard $(ROOT)/src/*.cpp)
AUDIO_SRCS := $(addprefix $(AUDIO)/,synth_waveform.cpp synth_pinknoise.cpp synth_dc.cpp mixer.cpp \
  effect_envelope.cpp filter_variable.cpp effect_waveshaper.cpp filter_biquad.cpp effect_multiply.cpp \
  effect_delay.cpp effect_fade.cpp record_queue.cpp)
AUDIO_C_SRCS := $(addprefix $(AUDIO)/,data_waveforms.c data_bandlimit_step.c)
HEXEFX_SRCS := $(addprefix $(HEXEFX)/,effect_platereverb_i16.cpp basic_DSPutils.cpp)
HEXEFX_C_SRCS := $(HEXEFX)/wavetables.c
HOST_SRCS := $(HERE)/core/host_core.cpp

# The Teensy core's AudioStream, copied beside nothing else of the core's, so the host core's
# Arduino.h is the one every file finds.
TEENSY_CORE := $(BUILD)/teensy
AUDIOSTREAM_H := $(TEENSY_CORE)/AudioStream.h
AUDIOSTREAM_CPP := $(TEENSY_CORE)/AudioStream.cpp

INCLUDES := -I$(HERE)/core -I$(TEENSY_CORE) -I$(AUDIO) -I$(HEXEFX) -I$(GFX)
# __ARM_ARCH_7EM__ picks the libraries' Teensy 4 code paths, which teensy_host.h makes portable.
FIRMWARE_FLAGS := -std=gnu++17 -O2 -g -D__ARM_ARCH_7EM__=1 -DUSB_MIDI_AUDIO_SERIAL -include $(HERE)/core/teensy_host.h $(INCLUDES)
LIBRARY_FLAGS := $(FIRMWARE_FLAGS) -w
SDL_CFLAGS := $(shell sdl2-config --cflags)
SDL_LIBS := $(shell sdl2-config --libs)
PANEL_FLAGS := -std=gnu++17 -O2 -g -Wall -I$(HERE)/core -I$(GFX) $(SDL_CFLAGS)

obj = $(BUILD)/obj/$(1)/$(notdir $(basename $(2))).o
FIRMWARE_OBJS := $(foreach s,$(FIRMWARE_SRCS),$(call obj,firmware,$(s)))
AUDIO_OBJS := $(foreach s,$(AUDIO_SRCS) $(AUDIO_C_SRCS),$(call obj,audio,$(s)))
HEXEFX_OBJS := $(foreach s,$(HEXEFX_SRCS) $(HEXEFX_C_SRCS),$(call obj,hexefx,$(s)))
OTHER_OBJS := $(call obj,core,AudioStream) $(call obj,core,host_core) $(call obj,gfx,Adafruit_GFX) $(call obj,panel,main)
OBJS := $(FIRMWARE_OBJS) $(AUDIO_OBJS) $(HEXEFX_OBJS) $(OTHER_OBJS)

.PHONY: all run clean
all: $(APP)

run: $(APP)
	$(APP)

clean:
	rm -rf $(BUILD)

$(APP): $(OBJS)
	$(CXX) $^ -o $@ $(SDL_LIBS) -framework CoreMIDI -framework CoreFoundation

$(GFX):
	@mkdir -p $(dir $@)
	ln -sfn "$(LIBDEPS)/Adafruit GFX Library" $@

$(TEENSY_CORE)/%: $(TEENSY)/cores/teensy4/%
	@mkdir -p $(dir $@)
	cp $< $@

HEADERS := $(wildcard $(HERE)/core/*.h) $(AUDIOSTREAM_H) | $(GFX)

$(BUILD)/obj/firmware/%.o: $(ROOT)/src/%.cpp $(wildcard $(ROOT)/src/*.h) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(FIRMWARE_FLAGS) -c $< -o $@

$(BUILD)/obj/audio/%.o: $(AUDIO)/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(LIBRARY_FLAGS) -c $< -o $@

$(BUILD)/obj/audio/%.o: $(AUDIO)/%.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -w -DPROGMEM= -c $< -o $@

$(BUILD)/obj/hexefx/%.o: $(HEXEFX)/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(LIBRARY_FLAGS) -c $< -o $@

$(BUILD)/obj/hexefx/%.o: $(HEXEFX)/%.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -w -DPROGMEM= -I$(HERE)/core -c $< -o $@

# The core's AudioStream ends each update with asm("DSB"), an ARM barrier the host doesn't need.
$(BUILD)/obj/core/AudioStream.o: $(AUDIOSTREAM_CPP) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(LIBRARY_FLAGS) '-Dasm(x)=' -c $< -o $@

$(BUILD)/obj/core/host_core.o: $(HERE)/core/host_core.cpp $(wildcard $(ROOT)/src/*.h) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(FIRMWARE_FLAGS) -c $< -o $@

$(BUILD)/obj/gfx/Adafruit_GFX.o: $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(LIBRARY_FLAGS) -c $(GFX)/Adafruit_GFX.cpp -o $@

$(BUILD)/obj/panel/main.o: $(HERE)/panel/main.cpp $(HERE)/core/host.h | $(GFX)
	@mkdir -p $(dir $@)
	$(CXX) $(PANEL_FLAGS) -c $< -o $@
