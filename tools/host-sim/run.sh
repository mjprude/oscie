#!/bin/sh
# Builds and runs a host test against the Teensy Audio Library's real source.
#
#   tools/host-sim/run.sh tools/host-sim/tests/resonance_clipping.cpp [library sources...]
#
# Library sources are file names in the Audio library (e.g. effect_envelope.cpp), compiled on top
# of the default set below. They're copied unchanged into a build directory beside stub/utility/
# dspinst.h, so their #include "utility/dspinst.h" finds the portable helpers instead of ARM asm.
set -e

if [ $# -lt 1 ]; then
  echo "usage: $0 test.cpp [library sources...]" >&2
  exit 1
fi

HERE=$(cd "$(dirname "$0")" && pwd)
TEST=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
shift
AUDIO=${PLATFORMIO_CORE_DIR:-$HOME/.platformio}/packages/framework-arduinoteensy/libraries/Audio
BUILD=$HERE/../../.pio/host-sim/$(basename "$TEST" .cpp)

DEFAULT_SOURCES="filter_variable.cpp mixer.cpp synth_dc.cpp synth_pinknoise.cpp synth_waveform.cpp
  data_waveforms.c data_bandlimit_step.c"

rm -rf "$BUILD"
mkdir -p "$BUILD/lib/utility"
cp "$AUDIO"/*.h "$BUILD/lib/"
cp "$HERE/stub/utility/dspinst.h" "$BUILD/lib/utility/"

CXX_SOURCES=""
C_OBJECTS=""
for f in $DEFAULT_SOURCES "$@"; do
  cp "$AUDIO/$f" "$BUILD/lib/"
  case $f in
  *.c)
    # As C: in C++ these const tables would get internal linkage.
    cc -O2 -w -I"$BUILD/lib" -c "$BUILD/lib/$f" -o "$BUILD/${f%.c}.o"
    C_OBJECTS="$C_OBJECTS $BUILD/${f%.c}.o"
    ;;
  *) CXX_SOURCES="$CXX_SOURCES $BUILD/lib/$f" ;;
  esac
done

# __ARM_ARCH_7EM__ selects the Teensy 4 code paths in the library sources.
c++ -std=c++17 -O2 -w -D__ARM_ARCH_7EM__ -I"$HERE/stub" -I"$BUILD/lib" -I"$HERE" \
  "$TEST" $CXX_SOURCES $C_OBJECTS -o "$BUILD/test"
"$BUILD/test"
