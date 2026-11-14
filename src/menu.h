#pragma once

#include <Arduino.h>

#include "controls.h"
#include "screen.h"

// The encoder button's menus.
// A tap steps the screen along. Holding the button and moving a knob assigns that knob: turn the
// encoder to choose its param and tap to confirm. Holding the button and turning the encoder picks
// a menu page (LFO, Patches, Settings, Stats), which opens on release. On Patches, tapping a saved slot loads it,
// tapping an empty one saves there, and a long press on a saved one offers to overwrite it. On LFO,
// picking a target closes the menu with a summary of the LFO. On Settings, tapping a setting
// changes it. Stats shows CPU and memory use until a tap, staying up while knobs move. Menus close after 30s without input, or
// when a knob moves (other than the one being assigned).

// Returns true if the button was tapped outside the menus, to toggle the screen.
bool updateMenu(const ControlsInput &input);

bool menuIsOpen();

// While a knob is being picked or assigned, it doesn't drive its param.
bool menuLetsControlDrive(int control);

MenuReadout menuReadout();

void closeMenu();
