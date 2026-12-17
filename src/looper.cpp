#include "looper.h"

#include "defaults.h"
#include "midi.h"
#include "params.h"
#include "synth.h"

int bpm = DEFAULT_BPM;
bool clickOn = false;

constexpr uint32_t BAR_TICKS = LOOP_TICKS_PER_BEAT * BEATS_PER_BAR;
constexpr int NUM_NOTES = 128;

// A lane is something a loop can move: each param, and the oscillator shapes after them.
constexpr int WAVE_LANE = NUM_PARAMS;
constexpr int NUM_LANES = NUM_PARAMS + 1;

enum EventType : uint8_t
{
  EVENT_NOTE_ON,
  EVENT_NOTE_OFF,
  EVENT_LANE,
};

// In the history, tick is the clock's; in a loop, it's from the loop's start.
struct LoopEvent
{
  uint32_t tick;
  uint8_t type;
  uint8_t index;  // the note, or the lane
  uint16_t value; // a note on's velocity or a param's value, 0-1 as 0-65535; the shapes' pair
};

// --- Clock ---

uint32_t clockTick = 0;
double clockFraction = 0.0; // of a tick, carried so the tempo doesn't drift
uint32_t clockLastMicros = 0;
int clockMode = CLOCK_AUTO;

// MIDI clock. Each pulse is PULSE_TICKS of the clock. Between pulses the clock runs at the
// pulses' average rate, but never past where the next pulse is due, and a pulse that comes before
// the clock reaches it pulls the clock up to it. So it stays locked to the pulses, and only ever
// moves forward.
constexpr uint32_t PULSE_TICKS = LOOP_TICKS_PER_BEAT / 24;
bool synced = false;
uint32_t pulseTick = 0;         // the clock tick of the last pulse
uint32_t lastPulseMicros = 0;
double pulseMicrosAverage = 0.0; // between pulses
bool firstPulseAfterStart = false; // its gap is from the Start, not a pulse, so it's not averaged
int pulsesSinceSync = 0;           // the first gap measured sets the average outright

bool clockSynced()
{
  return synced;
}

double syncedBpm()
{
  return 60e6 / (pulseMicrosAverage * 24.0);
}

int clockBpm()
{
  return synced ? static_cast<int>(lround(syncedBpm())) : bpm;
}

void advanceClock()
{
  const uint32_t now = micros();
  if (synced && (clockMode != CLOCK_AUTO || now - lastPulseMicros > MIDI_CLOCK_TIMEOUT_MS * 1000))
  {
    synced = false;
    bpm = constrain(static_cast<int>(lround(syncedBpm())), MIN_BPM, MAX_BPM);
  }
  const double beatsPerMicro = synced ? 1.0 / (pulseMicrosAverage * 24.0) : bpm / 60e6;
  clockFraction += (now - clockLastMicros) * beatsPerMicro * LOOP_TICKS_PER_BEAT;
  clockLastMicros = now;
  uint32_t whole = static_cast<uint32_t>(clockFraction);
  clockFraction -= whole;
  const uint32_t nextPulseTick = pulseTick + PULSE_TICKS;
  if (synced && clockTick + whole > nextPulseTick)
  {
    whole = clockTick < nextPulseTick ? nextPulseTick - clockTick : 0; // wait for the pulse
    clockFraction = 0.0;
  }
  clockTick += whole;
}

void looperMidiClock()
{
  if (clockMode != CLOCK_AUTO)
  {
    return;
  }
  advanceClock();
  const uint32_t now = micros();
  if (!synced)
  {
    // Picks up from where the clock is, with the average starting at this pulse's spacing if it's
    // close behind the last, or the clock's own tempo.
    const uint32_t gap = now - lastPulseMicros;
    const bool recent = gap < MIDI_CLOCK_TIMEOUT_MS * 1000;
    pulseMicrosAverage = recent ? gap : 60e6 / (bpm * 24.0);
    pulsesSinceSync = recent ? 1 : 0;
    synced = true;
    pulseTick = clockTick;
  }
  else
  {
    const double gap = now - lastPulseMicros;
    if (!firstPulseAfterStart)
    {
      pulseMicrosAverage = pulsesSinceSync == 0 ? gap : pulseMicrosAverage + (gap - pulseMicrosAverage) / MIDI_CLOCK_AVERAGE_PULSES;
      ++pulsesSinceSync;
    }
    firstPulseAfterStart = false;
    pulseTick += PULSE_TICKS;
    if (clockTick < pulseTick)
    {
      clockTick = pulseTick; // running behind: catch up
      clockFraction = 0.0;
    }
  }
  lastPulseMicros = now;
}

int clockBeatInBar()
{
  return (clockTick / LOOP_TICKS_PER_BEAT) % BEATS_PER_BAR;
}

uint32_t clockMsIntoBeat()
{
  return (clockTick % LOOP_TICKS_PER_BEAT) * 60000 / (clockBpm() * LOOP_TICKS_PER_BEAT);
}

float clockBarFraction()
{
  return static_cast<float>(clockTick % BAR_TICKS) / BAR_TICKS;
}

// --- History ---
// A ring of everything played, oldest overwritten first.

DMAMEM LoopEvent history[LOOP_HISTORY_EVENTS];
uint32_t historyCount = 0; // events ever recorded; the newest is at (historyCount - 1) % size
// Each lane's newest event, as its historyCount after recording it; 0 for none yet.
uint32_t laneNewest[NUM_LANES] = {};

void record(uint8_t type, uint8_t index, uint16_t value)
{
  history[historyCount % LOOP_HISTORY_EVENTS] = {clockTick, type, index, value};
  ++historyCount;
}

// Within LOOP_LANE_MIN_TICKS of the lane's last event, that event takes the new value instead.
void recordLane(int lane, uint16_t value)
{
  const uint32_t newest = laneNewest[lane];
  if (newest != 0 && historyCount - newest < LOOP_HISTORY_EVENTS)
  {
    LoopEvent &event = history[(newest - 1) % LOOP_HISTORY_EVENTS];
    if (clockTick - event.tick < LOOP_LANE_MIN_TICKS)
    {
      event.value = value;
      return;
    }
  }
  record(EVENT_LANE, lane, value);
  laneNewest[lane] = historyCount;
}

uint16_t encodeUnit(float value)
{
  return static_cast<uint16_t>(lroundf(constrain(value, 0.0f, 1.0f) * 65535.0f));
}

float decodeUnit(uint16_t value)
{
  return value / 65535.0f;
}

uint16_t laneValue(int lane)
{
  return lane == WAVE_LANE ? synthWaveCombo() : encodeUnit(paramValues[lane]);
}

void setLane(int lane, uint16_t value)
{
  if (lane == WAVE_LANE)
  {
    synthSetWaveCombo(value);
  }
  else
  {
    paramValues[lane] = decodeUnit(value);
  }
}

// How many times each source has each note on. A note sounds until every source has let it go,
// since the synth's note off, like MIDI's, can't tell one of a note's voices from another.
uint8_t noteHeld[NUM_NOTE_SOURCES][NUM_NOTES] = {};

bool sendsMidi(NoteSource source)
{
  return source != SOURCE_MIDI_IN;
}

void looperNoteOn(int note, float velocity, NoteSource source)
{
  uint8_t &held = noteHeld[source][note];
  held = min(held + 1, 255);
  synthNoteOn(note, velocity);
  if (sendsMidi(source))
  {
    sendMidiNote(note, true, static_cast<uint8_t>(lroundf(velocity * 127.0f)));
  }
  record(EVENT_NOTE_ON, note, encodeUnit(velocity));
}

void looperNoteOff(int note, NoteSource source)
{
  uint8_t &held = noteHeld[source][note];
  if (held == 0)
  {
    return; // an off without an on, from MIDI in or a key pressed for the menu
  }
  --held;
  record(EVENT_NOTE_OFF, note, 0);
  const bool sentHeld = noteHeld[SOURCE_KEYS][note] > 0 || noteHeld[SOURCE_LOOP][note] > 0;
  if (!sentHeld && noteHeld[SOURCE_MIDI_IN][note] == 0)
  {
    synthNoteOff(note);
  }
  if (sendsMidi(source) && !sentHeld)
  {
    sendMidiNote(note, false, 0);
  }
}

void looperRecordParam(int param)
{
  recordLane(param, laneValue(param));
}

// --- Loop ---

// Room for the whole history, plus a note on at the start and a note off at the end for every
// note, and a starting value for every lane.
constexpr int LOOP_MAX_EVENTS = LOOP_HISTORY_EVENTS + 2 * NUM_NOTES + NUM_LANES;

DMAMEM LoopEvent loopEvents[LOOP_MAX_EVENTS];
int loopCount = 0;
bool playing = false;
bool hasLoop = false; // captured and not cleared, playing or paused
int loopBars = 0;
uint32_t loopLength = 0;      // in ticks
uint32_t loopStartTick = 0;   // a clock tick where the loop starts; it repeats every loopLength
uint32_t loopLastPos = 0;     // where in the loop the last update got to
int playIndex = 0;            // the next event to play
bool laneLooping[NUM_LANES] = {}; // the loop moves it, and no knob has taken it back

bool looperPlaying()
{
  return playing;
}

bool looperOwnsParam(int param)
{
  return playing && laneLooping[param];
}

void looperDropParam(int param)
{
  laneLooping[param] = false;
}

void looperWaveChanged()
{
  laneLooping[WAVE_LANE] = false;
  recordLane(WAVE_LANE, laneValue(WAVE_LANE));
}

// Plays it, and records it as if it had been played live, so a capture can take it up.
void playEvent(const LoopEvent &event)
{
  switch (event.type)
  {
  case EVENT_NOTE_ON:
    // A note the loop already has on plays again, but stays one note to let go of.
    if (noteHeld[SOURCE_LOOP][event.index] > 0)
    {
      looperNoteOff(event.index, SOURCE_LOOP);
    }
    looperNoteOn(event.index, decodeUnit(event.value), SOURCE_LOOP);
    break;
  case EVENT_NOTE_OFF:
    looperNoteOff(event.index, SOURCE_LOOP);
    break;
  case EVENT_LANE:
    if (laneLooping[event.index])
    {
      setLane(event.index, event.value);
      recordLane(event.index, event.value);
    }
    break;
  }
}

void looperPause()
{
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    while (noteHeld[SOURCE_LOOP][note] > 0)
    {
      looperNoteOff(note, SOURCE_LOOP);
    }
  }
  playing = false;
}

void looperStop()
{
  looperPause();
  hasLoop = false;
}

void addLoopEvent(uint32_t pos, uint8_t type, uint8_t index, uint16_t value)
{
  if (loopCount < LOOP_MAX_EVENTS)
  {
    loopEvents[loopCount++] = {pos, type, index, value};
  }
}

// By position, keeping the order of events at the same one. They're nearly in order already: only
// the starting values, the early notes and the closing note offs are out of place.
void sortLoop()
{
  for (int i = 1; i < loopCount; ++i)
  {
    const LoopEvent event = loopEvents[i];
    int j = i;
    while (j > 0 && loopEvents[j - 1].tick > event.tick)
    {
      loopEvents[j] = loopEvents[j - 1];
      --j;
    }
    loopEvents[j] = event;
  }
}

// Takes the loop from the history. Notes are taken LOOP_EARLY_TICKS early, at both ends, so one
// played just ahead of the first downbeat is in and one just ahead of the bar under way is out;
// lanes are taken on the bar lines. start is the clock tick of the loop's first downbeat.
void buildLoop(int64_t start)
{
  const int64_t end = start + loopLength;
  const int64_t early = LOOP_EARLY_TICKS;
  const uint32_t oldest = historyCount > LOOP_HISTORY_EVENTS ? historyCount - LOOP_HISTORY_EVENTS : 0;

  // What was going on as the loop starts: notes held, and each lane's value. And which lanes the
  // loop moves.
  int32_t heldVelocity[NUM_NOTES];
  int32_t laneStart[NUM_LANES];
  bool laneMoved[NUM_LANES] = {};
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    heldVelocity[note] = -1;
  }
  for (int lane = 0; lane < NUM_LANES; ++lane)
  {
    laneStart[lane] = -1;
  }
  for (uint32_t i = oldest; i < historyCount; ++i)
  {
    const LoopEvent &event = history[i % LOOP_HISTORY_EVENTS];
    const int64_t tick = event.tick;
    if (event.type == EVENT_LANE)
    {
      if (tick < start)
      {
        laneStart[event.index] = event.value;
      }
      else if (tick < end)
      {
        if (!laneMoved[event.index] && laneStart[event.index] < 0)
        {
          laneStart[event.index] = event.value; // nothing earlier, so it starts where it first went
        }
        laneMoved[event.index] = true;
      }
    }
    else if (event.type == EVENT_NOTE_OFF && tick < start)
    {
      heldVelocity[event.index] = -1;
    }
    else if (event.type == EVENT_NOTE_ON && tick < start - early)
    {
      heldVelocity[event.index] = event.value; // a later one, played early, is the loop's own
    }
  }

  loopCount = 0;
  bool noteOpen[NUM_NOTES] = {};
  uint32_t noteOpenedAt[NUM_NOTES] = {};
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    if (heldVelocity[note] >= 0)
    {
      addLoopEvent(0, EVENT_NOTE_ON, note, heldVelocity[note]);
      noteOpen[note] = true;
    }
  }
  for (int lane = 0; lane < NUM_LANES; ++lane)
  {
    laneLooping[lane] = laneMoved[lane];
    if (laneMoved[lane])
    {
      addLoopEvent(0, EVENT_LANE, lane, laneStart[lane]);
    }
  }

  for (uint32_t i = oldest; i < historyCount; ++i)
  {
    const LoopEvent &event = history[i % LOOP_HISTORY_EVENTS];
    const int64_t tick = event.tick;
    if (event.type == EVENT_LANE)
    {
      if (tick >= start && tick < end)
      {
        addLoopEvent(tick - start, EVENT_LANE, event.index, event.value);
      }
      continue;
    }
    if (tick < start - early || tick >= end - early)
    {
      continue;
    }
    // An early note wraps round to the end, just ahead of the start.
    const uint32_t pos = (tick - start + loopLength) % loopLength;
    if (event.type == EVENT_NOTE_ON)
    {
      addLoopEvent(pos, EVENT_NOTE_ON, event.index, event.value);
      noteOpen[event.index] = true;
      noteOpenedAt[event.index] = pos;
    }
    else if (noteOpen[event.index])
    {
      // An off without its on in the loop is left out.
      addLoopEvent(pos, EVENT_NOTE_OFF, event.index, 0);
      noteOpen[event.index] = false;
    }
  }

  // Notes still held at the end let go as the loop comes round. One that went on early, just
  // ahead of the start, is held the whole way round instead, until just before it plays again.
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    if (noteOpen[note])
    {
      const uint32_t openedAt = noteOpenedAt[note];
      const bool wrapped = openedAt >= loopLength - LOOP_EARLY_TICKS;
      addLoopEvent(wrapped ? openedAt - 1 : loopLength - 1, EVENT_NOTE_OFF, note, 0);
    }
  }

  sortLoop();
}

// Starts the loop at pos, as if it had been playing all along: the notes it would have on go on,
// and each lane goes where it would be.
void startLoopAt(uint32_t pos)
{
  int32_t velocity[NUM_NOTES];
  int32_t lane[NUM_LANES];
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    velocity[note] = -1;
  }
  for (int i = 0; i < NUM_LANES; ++i)
  {
    lane[i] = -1;
  }

  // Once round, for what's carried over the end, then up to pos.
  for (int pass = 0; pass < 2; ++pass)
  {
    for (int i = 0; i < loopCount && (pass == 0 || loopEvents[i].tick <= pos); ++i)
    {
      const LoopEvent &event = loopEvents[i];
      if (event.type == EVENT_LANE)
      {
        lane[event.index] = event.value;
      }
      else
      {
        velocity[event.index] = event.type == EVENT_NOTE_ON ? event.value : -1;
      }
    }
  }

  playIndex = 0;
  while (playIndex < loopCount && loopEvents[playIndex].tick <= pos)
  {
    ++playIndex;
  }
  playing = true;
  loopLastPos = pos;
  for (int i = 0; i < NUM_LANES; ++i)
  {
    if (laneLooping[i] && lane[i] >= 0)
    {
      playEvent({pos, EVENT_LANE, static_cast<uint8_t>(i), static_cast<uint16_t>(lane[i])});
    }
  }
  for (int note = 0; note < NUM_NOTES; ++note)
  {
    if (velocity[note] >= 0)
    {
      playEvent({pos, EVENT_NOTE_ON, static_cast<uint8_t>(note), static_cast<uint16_t>(velocity[note])});
    }
  }
}

void looperCapture(int bars)
{
  looperStop();
  loopBars = constrain(bars, 1, LOOP_MAX_BARS);
  loopLength = loopBars * BAR_TICKS;
  const uint32_t barStart = clockTick - clockTick % BAR_TICKS;
  const int64_t start = static_cast<int64_t>(barStart) - loopLength;
  buildLoop(start);
  hasLoop = true;
  loopStartTick = static_cast<uint32_t>(start); // wraps below 0, which the subtraction undoes
  startLoopAt((clockTick - loopStartTick) % loopLength);
}

void looperRestart()
{
  const uint32_t intoBar = clockTick % BAR_TICKS;
  if (intoBar != 0)
  {
    const uint32_t jump = BAR_TICKS - intoBar;
    const uint32_t kept = min(historyCount, static_cast<uint32_t>(LOOP_HISTORY_EVENTS));
    for (uint32_t i = historyCount - kept; i < historyCount; ++i)
    {
      history[i % LOOP_HISTORY_EVENTS].tick += jump;
    }
    clockTick += jump;
    pulseTick += jump; // under MIDI clock, the next pulse is due as far past the bar line
  }
  clockFraction = 0.0;
  if (hasLoop)
  {
    looperPause();
    loopStartTick = clockTick;
    startLoopAt(0);
  }
}

void looperResume()
{
  if (hasLoop && !playing)
  {
    startLoopAt((clockTick - loopStartTick) % loopLength);
  }
}

void looperMidiStart()
{
  if (clockMode != CLOCK_AUTO)
  {
    return;
  }
  looperRestart();
  // The first pulse after Start is the downbeat: hold the clock there until it comes.
  if (!synced)
  {
    // No pulses yet to go on: the clock's own tempo, until the second pulse's gap replaces it.
    pulseMicrosAverage = 60e6 / (bpm * 24.0);
    pulsesSinceSync = 0;
  }
  synced = true;
  pulseTick = clockTick - PULSE_TICKS;
  lastPulseMicros = micros();
  firstPulseAfterStart = true;
}

void looperMidiStop()
{
  if (clockMode == CLOCK_AUTO)
  {
    looperPause();
  }
}

void looperMidiContinue()
{
  if (clockMode == CLOCK_AUTO)
  {
    looperResume();
  }
}

void playUntil(uint32_t pos)
{
  while (playIndex < loopCount && loopEvents[playIndex].tick <= pos)
  {
    playEvent(loopEvents[playIndex++]);
  }
}

void looperUpdate()
{
  advanceClock();
  // Each beat as it starts, including a restart's jump to the downbeat.
  static uint32_t lastBeat = 0;
  const uint32_t beat = clockTick / LOOP_TICKS_PER_BEAT;
  if (beat != lastBeat)
  {
    lastBeat = beat;
    if (clickOn)
    {
      synthClick(clockBeatInBar() == 0);
    }
  }
  if (!playing)
  {
    return;
  }
  const uint32_t pos = (clockTick - loopStartTick) % loopLength;
  if (pos < loopLastPos)
  {
    playUntil(loopLength);
    playIndex = 0;
  }
  playUntil(pos);
  loopLastPos = pos;
}

void looperPrint(Print &out)
{
  out.printf("%d BPM%s, bar %lu beat %d\n", clockBpm(), synced ? " (MIDI clock)" : "", static_cast<unsigned long>(clockTick / BAR_TICKS + 1),
             clockBeatInBar() + 1);
  const uint32_t kept = min(historyCount, static_cast<uint32_t>(LOOP_HISTORY_EVENTS));
  out.printf("History: %lu events of %d", static_cast<unsigned long>(kept), LOOP_HISTORY_EVENTS);
  if (kept > 0)
  {
    const uint32_t oldestTick = history[(historyCount - kept) % LOOP_HISTORY_EVENTS].tick;
    out.printf(", back %.1f bars", static_cast<float>(clockTick - oldestTick) / BAR_TICKS);
  }
  out.println();
  if (!playing)
  {
    out.println("No loop playing");
    return;
  }
  const uint32_t pos = (clockTick - loopStartTick) % loopLength;
  out.printf("Loop: %d bars, %d events, at %lu.%lu\n", loopBars, loopCount,
             static_cast<unsigned long>(pos / BAR_TICKS + 1),
             static_cast<unsigned long>(pos % BAR_TICKS / LOOP_TICKS_PER_BEAT + 1));
  for (int lane = 0; lane < NUM_LANES; ++lane)
  {
    if (laneLooping[lane])
    {
      out.printf("  moves %s\n", lane == WAVE_LANE ? "Wave" : paramDefs[lane].name);
    }
  }
}
