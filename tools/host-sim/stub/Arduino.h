// Host stand-in for the Teensy core: just enough for the audio library sources.
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#define __disable_irq()
#define __enable_irq()
#include <cstdlib>
inline int32_t random(int32_t howbig) { return howbig ? (int32_t)(arc4random() % (uint32_t)howbig) : 0; } // sample & hold only
