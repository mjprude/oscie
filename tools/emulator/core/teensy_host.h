// Force-included ahead of every firmware and library source: what the Teensy toolchain and core
// would otherwise provide before any header is read. The interrupt macros map onto one lock that
// the audio thread holds while the audio graph updates, so AudioNoInterrupts() and
// __disable_irq() keep the audio code out just as they do on the Teensy.
#pragma once

#include <stdint.h>
#include <stddef.h>

#define ARDUINO 10813
#define TEENSYDUINO 159
#define ARDUINO_TEENSY41 1
#define __IMXRT1062__ 1
#define F_CPU 600000000
#define F_CPU_ACTUAL 600000000

#define DMAMEM
#define EXTMEM
#define FLASHMEM
#define FASTRUN
#define PROGMEM

void host_irq_disable();
void host_irq_enable();
uint32_t host_cycle_count();

#define __disable_irq() host_irq_disable()
#define __enable_irq() host_irq_enable()
#define NVIC_DISABLE_IRQ(n) host_irq_disable()
#define NVIC_ENABLE_IRQ(n) host_irq_enable()
#define NVIC_SET_PENDING(n) ((void)0)
#define NVIC_SET_PRIORITY(n, p) ((void)0)
#define IRQ_SOFTWARE 70
#define attachInterruptVector(n, f) ((void)0)
// A 600MHz count from the host's clock, so the library's CPU figures come out as a share of an
// audio block's time. They measure the Mac, not the Teensy.
#define ARM_DWT_CYCCNT (host_cycle_count())

#ifdef __cplusplus
#include "dspinst.h"
#endif
