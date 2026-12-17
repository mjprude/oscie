#pragma once

#include <Arduino.h>

#include "params.h"

// Everything worth tuning by hand, in one place. Rebuild after changing anything here.
//
// The startup sound is in real units. It plays until a patch loads (at startup, the last-used
// sound restores over it if there is one), and a patch that's missing a param gets that param's
// default. Patches store real units, so changing a range doesn't change how saved sounds play;
// it only changes how much of each knob's travel goes where.

// --- Startup sound ---

// Amp envelope
constexpr float DEFAULT_AMP_ATTACK_MS = 5.0f;
constexpr float DEFAULT_AMP_DECAY_MS = 80.0f;
// The level a held note settles at after the decay, as a fraction of full: 0.65 is 65%.
constexpr float DEFAULT_AMP_SUSTAIN = 0.65f;
constexpr float DEFAULT_AMP_RELEASE_MS = 200.0f;

// Filter. The envelope amount is 0, so the filter envelope does nothing until it's turned up.
constexpr float DEFAULT_CUTOFF_HZ = 1200.0f;
constexpr float DEFAULT_RESONANCE = 1.1f; // Q
constexpr float DEFAULT_FILTER_ENV_OCTAVES = 0.0f;
constexpr float DEFAULT_FILTER_ATTACK_MS = 5.0f;
constexpr float DEFAULT_FILTER_DECAY_MS = 210.0f;
constexpr float DEFAULT_FILTER_SUSTAIN = 0.5f; // level, 0-1
constexpr float DEFAULT_FILTER_RELEASE_MS = 200.0f;

// Oscillators
constexpr float DEFAULT_OCTAVE = 0.0f;          // whole octaves up or down
constexpr float DEFAULT_PITCH_SEMITONES = 0.0f; // whole semitones up or down, on top of Octave
constexpr float DEFAULT_BEND_OCTAVES = 0.0f;    // octaves up or down, smoothly, on top of Pitch
constexpr float DEFAULT_OSC2_LEVEL = 0.4f;      // Osc Mix: 0 is all osc 1, 1 all osc 2
constexpr float DEFAULT_OSC2_SEMITONES = 0.0f;
constexpr float DEFAULT_DETUNE_CENTS = 3.0f;
constexpr float DEFAULT_PULSE_WIDTH_PERCENT = 50.0f; // Square's duty cycle: 50 is a true square
// Supersaw's knobs, along the JP-8000's: Spread detunes its outer saws from the middle one (barely
// at all across the first half, then fast), and Saw Mix brings them up against it.
constexpr float DEFAULT_SUPERSAW_SPREAD_PERCENT = 50.0f;
constexpr float DEFAULT_SUPERSAW_MIX_PERCENT = 75.0f;
constexpr float DEFAULT_NOISE_PERCENT = 0.0f; // pink noise, on top of the oscillators

// LFOs. A rate of 0 is off. They run from the start, so turning up Amount does something as soon
// as an LFO has a target; they start with none, so they change nothing until they're given one.
constexpr float DEFAULT_LFO1_RATE_HZ = 1.0f;
constexpr float DEFAULT_LFO1_AMOUNT_PERCENT = 5.0f; // 5% on the cutoff is 0.15 octave
constexpr float DEFAULT_LFO2_RATE_HZ = 1.0f;
constexpr float DEFAULT_LFO2_AMOUNT_PERCENT = 5.0f;

// Effects. A mix of 0 is off. Drive at 0 is the gentle saturation the mix has always had.
constexpr float DEFAULT_DRIVE_PERCENT = 0.0f;
constexpr float DEFAULT_TONE_HZ = 16000.0f; // the top of the range: as good as open
// The chorus's rate; 0 is off. The Juno-60's modes: I 0.513Hz, II 0.863Hz, I+II about 10Hz (see
// CHORUS_MAX_WOBBLE).
constexpr float DEFAULT_CHORUS_HZ = 0.0f;
constexpr float DEFAULT_REVERB_MIX = 0.0f;  // 0-1
constexpr float DEFAULT_REVERB_ROOM = 0.5f; // 0-1: bigger rings on longer
constexpr float DEFAULT_DELAY_TIME_MS = 300.0f;
constexpr float DEFAULT_DELAY_MIX = 0.0f; // 0-1
constexpr float DEFAULT_DELAY_FEEDBACK_PERCENT = 40.0f;

// Output. Pan is part of the sound and saved in patches; Volume belongs to the instrument and isn't.
constexpr float DEFAULT_PAN = 0.0f;         // -1 hard left, 0 center, 1 hard right
constexpr float DEFAULT_VOLUME_DB = -10.0f; // down to -VOLUME_RANGE_DB
// What the volume knob (VOLUME_KNOB_PIN) drives.
constexpr int VOLUME_KNOB_PARAM = PARAM_VOLUME;

// What each knob drives, S1-S4 then P1-P4, until a patch says otherwise, and in the Default patch.
// Decay is the amp envelope's odd one out: Sustain decides between a pad and a pluck, where Decay
// only sets how long the fall takes.
constexpr int defaultControlParam[NUM_CONTROLS] = {
    PARAM_ATTACK, PARAM_SUSTAIN, PARAM_RELEASE, PARAM_OCTAVE,
    PARAM_CUTOFF, PARAM_RESONANCE, PARAM_REVERB, PARAM_DRIVE};

// The Sliders and Knobs pages' sets, each four params to put on the sliders (S1-S4, left to right) or the pots
// (P1-P4: top left, top right, bottom left, bottom right) in one go. A param another knob already
// has stays there too: two knobs can share one. Names show in big text, so ten characters at most.
// Add or reorder freely. Holding the encoder button, SLIDER_SET_NOTE and KNOB_SET_NOTE step each
// side through them in this order.
struct KnobSet
{
    const char *name;
    int params[NUM_CONTROLS / 2];
};
constexpr KnobSet knobSets[] = {
    {"Amp Env", {PARAM_ATTACK, PARAM_DECAY, PARAM_SUSTAIN, PARAM_RELEASE}},
    {"Filter Env", {PARAM_FILTER_ATTACK, PARAM_FILTER_DECAY, PARAM_FILTER_SUSTAIN, PARAM_FILTER_RELEASE}},
    {"Filter", {PARAM_CUTOFF, PARAM_RESONANCE, PARAM_FILTER_ENV_AMOUNT, PARAM_FILTER_DECAY}},
    {"Oscillator", {PARAM_OSC_MIX, PARAM_OSC2_TUNE, PARAM_DETUNE, PARAM_NOISE}},
    {"Supersaw", {PARAM_SUPERSAW_SPREAD, PARAM_SUPERSAW_MIX, PARAM_OSC_MIX, PARAM_OSC2_TUNE}},
    {"LFOs", {PARAM_LFO1_RATE, PARAM_LFO1_AMOUNT, PARAM_LFO2_RATE, PARAM_LFO2_AMOUNT}},
    {"Effects", {PARAM_REVERB, PARAM_CHORUS, PARAM_DELAY_MIX, PARAM_DELAY_TIME}},
    {"Delay", {PARAM_DELAY_TIME, PARAM_DELAY_MIX, PARAM_DELAY_FEEDBACK, PARAM_REVERB_ROOM}},
    {"Live", {PARAM_CUTOFF, PARAM_RESONANCE, PARAM_LFO1_RATE, PARAM_LFO1_AMOUNT}},
    {"Pitch", {PARAM_OCTAVE, PARAM_PITCH, PARAM_BEND, PARAM_DETUNE}},
    {"Drive", {PARAM_DRIVE, PARAM_TONE, PARAM_NOISE, PARAM_CUTOFF}},
};

// Where each LFO goes, LFO 1 then LFO 2: LFO_DEST_CUTOFF, LFO_DEST_PITCH and so on, or
// LFO_DEST_NONE.
constexpr int defaultLfoTargets[NUM_LFOS][NUM_LFO_TARGETS] = {
    {LFO_DEST_NONE, LFO_DEST_NONE},
    {LFO_DEST_NONE, LFO_DEST_NONE},
};
// Each LFO's wave: LFO_SHAPE_SINE, LFO_SHAPE_TRIANGLE, LFO_SHAPE_SQUARE or LFO_SHAPE_SAW.
constexpr int defaultLfoShapes[NUM_LFOS] = {LFO_SHAPE_SINE, LFO_SHAPE_SINE};

// --- Knob ranges ---
// Linear from MIN to MAX unless it says otherwise.

constexpr float ATTACK_MIN_MS = 1.0f; // amp and filter envelopes alike
constexpr float ATTACK_MAX_MS = 1000.0f;
constexpr float DECAY_MIN_MS = 10.0f;
constexpr float DECAY_MAX_MS = 1000.0f;
constexpr float RELEASE_MIN_MS = 10.0f;
constexpr float RELEASE_MAX_MS = 5000.0f;

constexpr float CUTOFF_MIN_HZ = 100.0f;
constexpr float CUTOFF_MAX_HZ = 5000.0f;
// The filter only accepts Q from 0.7 to 5.0 (AudioFilterStateVariable::resonance() clamps the
// rest), so the range can narrow but not widen.
constexpr float RESONANCE_MIN = 0.7f;
constexpr float RESONANCE_MAX = 5.0f;
// How far the filter envelope can open the cutoff, at full Env Amount.
constexpr float FILTER_ENV_OCTAVES = 6.0f;

// Chorus: off across the bottom CHORUS_OFF_ZONE of the knob's travel, so it's easy to find, then
// its rate, exponential across the rest.
constexpr float CHORUS_OFF_ZONE = 0.05f;
constexpr float CHORUS_MIN_HZ = 0.1f;
constexpr float CHORUS_MAX_HZ = 10.0f;

// Drive's gain into its curve, exponential across the knob. Its bottom is the gentle saturation the
// mix has always had; the mix reaches about an eighth of full scale per note, so it needs a lot.
constexpr float DRIVE_MIN_GAIN = 1.0f;
constexpr float DRIVE_MAX_GAIN = 40.0f;
// Tone: a low-pass on the whole mix after Drive, exponential. It takes the fizz off Drive, and
// darkens the sound with Drive off too.
constexpr float TONE_MIN_HZ = 200.0f;
constexpr float TONE_MAX_HZ = 16000.0f;

constexpr float OCTAVE_RANGE = 2.0f;       // whole octaves either way
constexpr int PITCH_RANGE = 24;            // whole semitones either way
constexpr float BEND_RANGE = 2.0f;         // octaves either way, smoothly
constexpr float DETUNE_MAX_CENTS = 100.0f; // from 0
// Square's pulse width. It stops short of 0 and 100%, where the oscillator goes silent.
constexpr float PULSE_WIDTH_MIN_PERCENT = 5.0f;
constexpr float PULSE_WIDTH_MAX_PERCENT = 95.0f;

// Exponential, so equal turns of the knob multiply the rate by the same amount. The very bottom
// of the knob is off.
constexpr float LFO_MIN_HZ = 0.05f;
constexpr float LFO_MAX_HZ = 80.0f;
// What full LFO Amount does to each destination: Cutoff and the pitches swing this many octaves
// either way, and PWM swings the pulse width this much either way (0.45 is 45%; past 0 or 100% it
// goes silent for a moment). Amplitude goes from silent to full, and the rest (Osc Mix,
// Resonance, Saw Spread, Pan, Noise, Tone, Filter Env and LFO 2's Rate and Amt) across their whole
// range, so they have no setting here. LFO 2's Rate swings in its knob's exponential steps, and never off.
constexpr float LFO_CUTOFF_OCTAVES = 3.0f;
constexpr float LFO_PITCH_OCTAVES = 1.0f;
constexpr float LFO_PWM_DEPTH = 0.45f;

// Exponential, so short delays get as much of the knob as long ones. AudioMemory in synthBegin()
// has room for DELAY_MAX_MS; raising it means raising that too (about 345 blocks per second).
constexpr float DELAY_MIN_MS = 20.0f;
constexpr float DELAY_MAX_MS = 1000.0f;
// How much of each echo comes back as the next, at full Feedback. Kept below 1 so the echoes
// always die away.
constexpr float DELAY_MAX_FEEDBACK = 0.9f;

// From mute at the very bottom, -VOLUME_RANGE_DB to 0dB across the rest, in 0.5dB steps.
constexpr float VOLUME_RANGE_DB = 48.0f;

// --- Voice and effects ---

// Each oscillator's level at full velocity.
constexpr float OSC_LEVEL = 0.24f;
// Pink noise's level into each voice at full Noise. The oscillator pair peaks at OSC_LEVEL; this
// puts the noise around as loud as one oscillator, and keeps the sum under full scale (the voice's
// mixer clips there).
constexpr float NOISE_MAX_GAIN = 0.65f;
// How far each voice's cutoff follows its note, as on a Juno's KYBD slider: 1 is all the way (an
// octave up opens the filter an octave), 0 not at all. It follows the note as it sounds, after
// Octave and Pitch, and leaves the cutoff where the knob says at KEY_TRACK_CENTER_NOTE.
constexpr float KEY_TRACK = 0.7f;
constexpr int KEY_TRACK_CENTER_NOTE = 60; // middle C
// Equal temperament, tuned to concert A.
constexpr float TUNING_A4_HZ = 440.0f;
// Velocity sets the level in decibels, from -VELOCITY_RANGE_DB at the softest to full at the
// hardest, so even the softest notes are audible. (General MIDI's curve, velocity squared, goes
// down to -84dB, which is silent in practice.) Before that, velocity (0-1) is raised to
// VELOCITY_CURVE, which below 1 skews it louder without changing the ends: at 0.7, a middling
// velocity of 64 plays at -11dB rather than -15dB.
constexpr float VELOCITY_RANGE_DB = 30.0f;
constexpr float VELOCITY_CURVE = 0.7f;
// Settings can turn velocity off, so every note plays at full whatever it's played at.
constexpr bool DEFAULT_VELOCITY_ON = true;

// The chorus: the Juno-60's, a triangle at the Chorus rate sweeping each side's delay between
// CHORUS_MIN_MS and CHORUS_MAX_MS, the sides opposite. Above about 1Hz the sweep narrows, so the
// pitch never bends more than CHORUS_MAX_WOBBLE (0.008 is 0.8%, about 14 cents): the Juno's I
// (0.38%) and II (0.64%) sweep the whole way, and at 9.75Hz it narrows to I+II's 0.4ms. CHORUS_MIX
// is how much of the sound is delayed; 0.5 is the Juno's even mix, where the dry and delayed
// sounds each play at CHORUS_GAIN. That keeps single notes as loud as with it off and leaves a
// four-note chord 1dB down (tools/host-sim/tests/juno_chorus.cpp); 0.8 clips the chord.
constexpr float CHORUS_MIN_MS = 1.66f;
constexpr float CHORUS_MAX_MS = 5.35f;
constexpr float CHORUS_MAX_WOBBLE = 0.008f;
constexpr float CHORUS_MIX = 0.5f;
constexpr float CHORUS_GAIN = 0.7f;

// The delay's repeats lose treble above this on every pass, like a tape or analog delay.
constexpr float DELAY_TONE_HZ = 4000.0f;
// The level where the soft limiter in the delay's feedback loop starts to ease off, as a fraction
// of full scale. Linear below it, so lower is gentler on loud tails.
constexpr float DELAY_LIMITER_KNEE = 0.7f;

// How fast the reverb's treble dies away compared with its lows, 0-1, as a plate's or room's
// surfaces soak it up. 0 keeps it bright; higher darkens the tail.
constexpr float REVERB_DAMPING = 0.75f;
// Level into the reverb. Its output is as loud as its input, give or take.
constexpr float REVERB_SEND_GAIN = 1.0f;

// Drive's curve, which Settings can change (DRIVE_SOFT, DRIVE_ASYM, DRIVE_HARD or DRIVE_FOLD; see
// DriveType).
constexpr int DEFAULT_DRIVE_TYPE = DRIVE_ASYM;
// How lopsided Asym is: the curve's center moves this far up tanh. 0 is the same as Soft.
constexpr float DRIVE_ASYMMETRY = 0.5f;
// How much Drive turns its level down as it turns its gain up, so it isn't also a volume
// knob: the curve's peak comes down by gain^-this. 0 leaves the peak at full scale, where quiet
// parts get much louder; 1 keeps quiet parts as loud as they were, where loud ones get quieter.
constexpr float DRIVE_LEVEL_COMPENSATION = 0.6f;

// --- Keyboard and MIDI ---

// The lowest key's MIDI note; the rest go up a semitone each. 48 is C3.
constexpr int MIDI_FIRST_NOTE = 48;
// The channel the onboard keys, the loop and the knobs send on over USB MIDI. The keys send full
// velocity, as they play the synth. Incoming notes play on any channel.
constexpr int MIDI_CHANNEL = 1;

// --- Output ---

// Mono puts the whole mix on the left output and leaves the right silent, for a mono amp or input.
// Settings turns it on and off.
constexpr bool DEFAULT_MONO_OUT = false;

// --- Tempo and looper ---

// The clock's tempo at startup, and the range it can be set to. Bars are 4/4, and the clock runs
// from startup.
constexpr int DEFAULT_BPM = 120;
constexpr int MIN_BPM = 40;
constexpr int MAX_BPM = 240;
constexpr int BEATS_PER_BAR = 4;
// With Settings' Clock on Auto (the default), the clock follows MIDI clock coming in over USB, 24
// pulses a beat, and MIDI Start, Stop and Continue: Start makes now bar 1 and plays the loop from
// its top, Stop pauses the loop without clearing it, and Continue picks it up again in step. Once
// no pulse has come for MIDI_CLOCK_TIMEOUT_MS, the clock carries on alone at the last tempo. On
// Int, it ignores them all. The tempo it shows is the average over MIDI_CLOCK_AVERAGE_PULSES.
constexpr uint32_t MIDI_CLOCK_TIMEOUT_MS = 500;
constexpr int MIDI_CLOCK_AVERAGE_PULSES = 24;
// Holding the encoder button, the keys are loop commands. The white keys from the left capture
// each of loopBarChoices bars, then come tempo down, tempo up and stop. The top black key,
// LOOP_RESTART_NOTE, makes now the downbeat of bar 1, and starts the loop over from its top.
constexpr int loopBarChoices[] = {1, 2, 4, 8, 12, 16};
constexpr int NUM_LOOP_BAR_CHOICES = sizeof(loopBarChoices) / sizeof(loopBarChoices[0]);
constexpr int LOOP_MAX_BARS = 16;     // the longest of loopBarChoices
constexpr int LOOP_RESTART_NOTE = 61; // C#4, the top black key
constexpr int CLICK_TOGGLE_NOTE = 58; // Bb3, which turns the click on and off
constexpr int SLIDER_SET_NOTE = 49;   // C#3, which puts the next of knobSets on the sliders
constexpr int KNOB_SET_NOTE = 51;     // D#3, which puts the next of knobSets on the pots
// The click: a short sine blip on every beat, CLICK_DOWNBEAT_HZ on the downbeat and CLICK_BEAT_HZ
// on the rest, CLICK_MS long, at CLICK_LEVEL (a fraction of full scale). It's off at startup;
// Settings or CLICK_TOGGLE_NOTE turns it on. It goes out dry and centered, after the effects, and
// the Volume knob sets its level along with the rest.
constexpr float CLICK_DOWNBEAT_HZ = 1760.0f;
constexpr float CLICK_BEAT_HZ = 880.0f;
constexpr int CLICK_MS = 30;
constexpr float CLICK_LEVEL = 0.2f;
// A tempo key nudges the tempo 1 BPM. Held past TEMPO_HOLD_DELAY_MS, it carries on at
// TEMPO_RAMP_START_BPM_PER_S, doubling every TEMPO_RAMP_DOUBLING_MS up to TEMPO_RAMP_MAX_BPM_PER_S.
constexpr uint32_t TEMPO_HOLD_DELAY_MS = 400;
constexpr float TEMPO_RAMP_START_BPM_PER_S = 4.0f;
constexpr uint32_t TEMPO_RAMP_DOUBLING_MS = 1000;
constexpr float TEMPO_RAMP_MAX_BPM_PER_S = 32.0f;
// The clock's resolution, in ticks per beat. Loops keep time in ticks, so a tempo change speeds a
// loop up or slows it down instead of moving its notes.
constexpr uint32_t LOOP_TICKS_PER_BEAT = 960;
// A note played this far ahead of a loop's first downbeat (120 ticks is a 32nd note) still counts
// as on it, and plays this far ahead of the loop coming round; one this far ahead of the bar under
// way counts as in that bar, so it's left out.
constexpr uint32_t LOOP_EARLY_TICKS = 120;
// A knob's moves go into the history at most once in this many ticks (10 is a 96th of a beat,
// about 5ms at 120 BPM), so a long sweep doesn't fill it.
constexpr uint32_t LOOP_LANE_MIN_TICKS = 10;
// How many events (a note on, a note off, a knob move) the history keeps, at 8 bytes each. Enough
// for LOOP_MAX_BARS and the bar under way, unless several knobs keep moving the whole time; then
// the earliest moves drop out first.
constexpr int LOOP_HISTORY_EVENTS = 16384;

// --- Encoder LED ---

// Settings picks what the encoder's LED shows: nothing, the LFOs or the beat.
// With the LFOs, it flashes at each peak of each LFO, while that LFO has a target, in its color.
// Colors are 0xRRGGBB, 0-255 each; 0x000100 is green at its dimmest and 0x000001 blue. When both
// flash at once, their colors add.
constexpr uint32_t lfoLedColors[NUM_LFOS] = {0x000100, 0x000001};
constexpr uint32_t LFO_LED_FLASH_MS = 30;
// With the beat, it flashes on every beat, brighter and red on the downbeat.
constexpr uint32_t BEAT_LED_COLOR = 0x020202;
constexpr uint32_t DOWNBEAT_LED_COLOR = 0x200000;
constexpr uint32_t BEAT_LED_FLASH_MS = 60;

// --- Knob feel ---

// A knob at rest has to move further to count than one that's moving, so a noisy one sitting
// still doesn't keep popping up its readout (or closing menus). It's moving until it's been still
// CONTROL_SETTLE_MS. Both are fractions of the knob's travel.
constexpr float CONTROL_WAKE_DELTA = 0.03f;
constexpr float CONTROL_MOVE_DELTA = 0.01f;
constexpr uint32_t CONTROL_SETTLE_MS = 1000;
// A knob that needs pickup takes over its param once it gets this close to the param's value, or
// crosses it.
constexpr float PICKUP_WINDOW = 0.02f;
// The last SLIDER_END_ZONE of each slider's travel (S1-S4) at either end reads all 0 or all 1, so
// the ends are easy to reach; the travel between stretches evenly to fill the range.
constexpr int NUM_SLIDERS = 4; // the first four controls
constexpr float SLIDER_END_ZONE = 0.04f;
// How far either side of the middle of its travel the Pan knob stays at center, as a fraction of
// the travel.
constexpr float PAN_CENTER_DETENT = 0.03f;
// The volume knob's wires pick up noise, so it averages VOLUME_KNOB_SAMPLES reads and needs bigger
// moves than the other knobs to count. The last VOLUME_KNOB_END_ZONE of its travel at either end
// is all mute or all full, so the ends are easy to hit.
constexpr int VOLUME_KNOB_SAMPLES = 8;
constexpr float VOLUME_KNOB_WAKE_DELTA = 0.06f;
constexpr float VOLUME_KNOB_MOVE_DELTA = 0.02f;
constexpr float VOLUME_KNOB_END_ZONE = 0.05f;
