#pragma once

#include <Arduino.h>

// Commands typed into the serial monitor, for checking patches and audio load from a computer:
// save N, load N, dump N (N is 1-99 or "last"), ls, cpu, midi (toggles logging MIDI in).

// Reads whatever has arrived and runs each complete line. Call every loop.
void pollSerialCommands();
