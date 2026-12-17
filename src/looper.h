#pragma once

#include <Arduino.h>

// The tempo clock and the looper. The clock runs from startup, in 4/4 at bpm. Everything played
// goes into a history a little longer than LOOP_MAX_BARS: notes from the keys and MIDI in, knob
// moves and the oscillator shapes. A capture takes the last few whole bars of it, leaving out the
// bar under way, and loops them in step with the clock, picking up from where the clock is in its
// bar. The loop's own notes and moves go into the history too, so capturing again layers whatever
// was played over it.

// MIN_BPM to MAX_BPM; set from Settings or the tempo keys and saved in settings.txt.
extern int bpm;

// Whether the clock follows MIDI clock: CLOCK_AUTO whenever it's coming in, CLOCK_INT never. Set
// from Settings and saved in settings.txt.
enum ClockMode
{
  CLOCK_AUTO,
  CLOCK_INT,
  NUM_CLOCK_MODES
};
extern int clockMode;

// MIDI clock and transport coming in; see defaults.h.
void looperMidiClock();
void looperMidiStart();
void looperMidiStop();
void looperMidiContinue();

// Whether MIDI clock is setting the tempo now, and the tempo the clock is running at, whichever
// sets it.
bool clockSynced();
int clockBpm();

// Whether the click plays on every beat; set from Settings or CLICK_TOGGLE_NOTE, off at startup.
extern bool clickOn;

// Advances the clock and plays whatever of the loop has come due. Call first thing every loop.
void looperUpdate();

// Where the clock is: the beat in its bar (0 is the downbeat), how far into that beat in ms, and
// how far through the bar, 0-1.
int clockBeatInBar();
uint32_t clockMsIntoBeat();
float clockBarFraction();

// Where a note comes from. The keys and the loop go out over USB MIDI, so the loop can sequence
// other gear; MIDI in doesn't go back out.
enum NoteSource
{
  SOURCE_KEYS,
  SOURCE_MIDI_IN,
  SOURCE_LOOP,
  NUM_NOTE_SOURCES
};

// Play a note and record it. The keys and MIDI in play through these. When more than one source
// holds a note, it sounds (and stays on over MIDI) until they've all let go.
void looperNoteOn(int note, float velocity, NoteSource source);
void looperNoteOff(int note, NoteSource source);

// Records param's value after a knob has moved it.
void looperRecordParam(int param);

// While the loop is moving param, its knob shouldn't. Once the knob moves, looperDropParam()
// takes the loop's moves of it out, and the knob has it.
bool looperOwnsParam(int param);
void looperDropParam(int param);

// Records the oscillator shapes after the encoder has changed them, and takes the loop's changes
// of them out.
void looperWaveChanged();

// Loops the last bars whole bars (1 to LOOP_MAX_BARS), replacing any loop.
void looperCapture(int bars);
// Makes now the downbeat of bar 1: the clock jumps ahead to the next bar line, taking the history
// with it, so what was just played leads into it. A loop starts over from its top.
void looperRestart();
// Stops the loop and releases its notes. Stop clears it; pause keeps it, for resume to pick up
// again in step with the clock (or a restart to play from the top).
void looperStop();
void looperPause();
void looperResume();
bool looperPlaying();

// The clock, the history and the loop, for the `loop` serial command.
void looperPrint(Print &out);
