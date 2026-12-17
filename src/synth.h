#pragma once

#include <Arduino.h>

#include "screen.h"

// The sound engine: the audio graph, six voices, the oscillator shape pairs and the LFOs. It plays
// whatever paramValues and lfoTargets (params.h) say.

constexpr int NUM_VOICES = 6;

// The audio blocks synthBegin() sets aside. Most go to the delay line.
constexpr int AUDIO_MEMORY_BLOCKS = 500;

// The audio code's CPU use on its last pass, by part, in percent of the time it has.
struct SynthCpu
{
  float voices; // oscillators, filters and envelopes
  float reverb;
  float delay;
};
SynthCpu synthCpu();

// Starts audio and gives the audio objects their fixed settings. Call once, early in setup.
void synthBegin();

// Applies the current params and LFOs to the audio objects. Call every loop.
void synthUpdate();

// Whether the whole mix goes out the left channel, with the right silent; set from Settings and
// saved in settings.txt (patch.h). It suits any mono hookup, including a stereo cable into a
// balanced input, which hears left minus right and would cancel anything sent to both.
extern bool monoOut;

// Whether notes play at their velocity; off, every note plays at full. Set from Settings and saved
// in settings.txt. Loops still record each note's velocity, so turning it back on brings it back.
extern bool velocityOn;

// Plays the click: higher on the downbeat.
void synthClick(bool downbeat);

// Drive's curve, a DriveType; set from Settings and saved in patches.
extern int driveType;

// When an LFO (0 or 1) last peaked, in millis(), or 0 if it hasn't yet: once a cycle, at the top
// of the shape it's playing.
uint32_t synthLfoLastPeakMs(int lfo);

// note is a MIDI note number (60 is middle C), before the Octave param's shift. velocity is 0-1;
// the keyboard has none, so it plays at 1. With all voices busy, the oldest is taken. Off releases
// every voice playing the note.
void synthNoteOn(int note, float velocity);
void synthNoteOff(int note);

// The oscillator shape pairs, which the encoder steps through.
void synthStepWaveCombo(int32_t steps);
int synthWaveCombo(); // which pair, for the looper to record and set back
void synthSetWaveCombo(int combo);
WaveReadout synthWaveReadout();
void synthWaveText(char *buf, size_t len); // "Saw+Tri"
void synthSetWaveText(const char *text);   // anything unrecognized gets the first pair

// What the voice filters were last given at middle C, after stableResonance() has had its say.
void synthPrintFilter(Print &out);
