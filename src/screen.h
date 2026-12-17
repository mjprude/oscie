#pragma once

#include <Arduino.h>

// Not one of the Audio library's WAVEFORM_* constants: osc 1's Supersaw, seven saws in one.
constexpr short WAVE_SUPERSAW = 100;

// Current oscillator pair. Types are WAVEFORM_* constants from the Audio library, or WAVE_SUPERSAW
// (osc 1 only).
struct WaveReadout
{
  const char *primaryName;
  short primaryType;
  const char *detuneName;
  short detuneType;
};

// A menu that takes over the screen: a list with one item selected, or a message.
struct MenuReadout
{
  bool active;
  uint32_t revision; // changes whenever the content does

  // With a list, a small heading above it; with a message, the big text.
  const char *title;

  // List, when items is set. headings, if set, marks section headings, drawn small between lines.
  const char *const *items;
  const bool *headings;
  int itemCount;
  int selected;

  // Message otherwise: the title and up to two lines. The first is line1Size (1 small, the
  // default; 2 the title's size, ten characters; 3 bigger, for a number that's the point of the
  // message), the second small.
  const char *line1;
  const char *line2;
  uint8_t line1Size;

  // Instead of either, a summary when summaryTop is set: big text across the top, one line or two
  // split at a newline, ten characters a line; a tiny label in a rule across the middle; and big
  // text in the bottom left and right, five characters each.
  const char *summaryTop;
  const char *summaryLabel;
  const char *summaryLeft;
  const char *summaryRight;

  // Instead of any of those, small text when lines is set: title at the top, then a line apiece,
  // six at most, twenty-one characters each.
  const char *const *lines;
  int lineCount;
};

// Values for screenUpdate's changedControl: 0-7 are the controls (S1-S4, P1-P4).
constexpr int SCREEN_CONTROL_NONE = -1;
constexpr int SCREEN_CONTROL_WAVE = 8;
constexpr int SCREEN_CONTROL_VOLUME = 9; // the volume knob, which drives VOLUME_KNOB_PARAM

// What the screen shows when no menu is up: the face (with the scope), the layout (each knob's
// param, placed like the panel), or the controls list (every knob's value).
enum class ScreenMode
{
  Scope,
  Layout,
  Controls,
};

// Initializes the OLED and starts the scope. Returns false if the OLED didn't respond.
bool screenBegin();

void screenSetMode(ScreenMode mode);

// Back to the face, unless the timed layout is up, which goes back to the face itself.
void screenShowFace();

// Switches to the layout for ms, then back to the face. Setting a mode before then cuts it short.
void screenShowLayoutFor(uint32_t ms);

// Call every loop.
// pickupHint is which way changedControl has to move to reach its param's value: 1 up, -1 down,
// 0 if it's already driving the param. While menu.active, the menu takes over in either mode.
void screenUpdate(int changedControl, int pickupHint, const WaveReadout &wave, const MenuReadout &menu);
