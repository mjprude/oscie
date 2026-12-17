#pragma once

#include <Arduino.h>

#include "controls.h"
#include "screen.h"

// The encoder button's menus, and which screen is up.
// Turning the encoder steps around the stops: the face, the layout, LFO, Sliders, Knobs, Patches,
// Settings, the values, Stats, and back to the face. The ones with lists show their name, and a
// tap opens them; in a list, Back returns to the name. A tap on Stats resets its peaks.
// Holding the button and turning steps the oscillators' shapes. Holding it and pressing a white
// key captures a loop, the leftmost 1 bar up to LOOP_MAX_BARS, and the next white key stops it;
// the keys play no notes while it's held. Holding it and pressing SLIDER_SET_NOTE or
// KNOB_SET_NOTE puts the next of knobSets on the sliders or the pots. Holding it and moving a knob
// assigns that knob: turn the encoder to choose its param and tap to confirm. Holding it and
// letting go without either goes back to the face, and so does a long press in a list (except on
// a saved patch, where it offers to overwrite it).
// On Patches, tapping a saved slot loads it and tapping an empty one saves there. On LFO, picking
// a target shows a summary of the LFO. On Sliders and Knobs, tapping a set puts it on the
// sliders or the pots and shows the layout. On Settings, tapping a setting changes it.
// Lists close after 30s without input and a page's name after 5s; those, the messages after a
// pick, and moving a knob (other than the one being assigned) all go back to the face.

void updateMenu(const ControlsInput &input);

// Whether the encoder is stepping the oscillators' shapes: the button is held and it's been turned.
bool menuEncoderChangesWave();

// Whether a key pressed now is a loop command instead of a note: the button is held. Give each
// such key to menuKeyPressed(), and every loop it's still down, to menuKeyHeld(), even once the
// button's let go: holding a tempo key keeps changing the tempo, faster and faster.
bool menuTakesKeys();
void menuKeyPressed(int note);
void menuKeyHeld(int note);

// While a knob is being picked or assigned, it doesn't drive its param.
bool menuLetsControlDrive(int control);

MenuReadout menuReadout();

void closeMenu();
