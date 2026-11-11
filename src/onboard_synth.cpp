#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include "audio_helpers.h"
#include <Adafruit_seesaw.h>
#include "params.h"
#include "patch.h"
#include "screen.h"

// clang-format off: the Audio System Design Tool only reads "//xy=" with no space
// GUItool: begin automatically generated code
AudioSynthWaveformModulated waveform1; //xy=100,90
AudioSynthWaveformModulated waveform2; //xy=100,200
AudioSynthWaveformModulated waveform3; //xy=100,310
AudioSynthWaveformModulated waveform4; //xy=100,420
AudioSynthWaveformModulated waveform5; //xy=100,530
AudioSynthWaveformModulated waveform6; //xy=100,640
// waveform1-6 and detune1-6 are each voice's two oscillators. Their input 0 takes the LFO, through
// lfoToOsc1 and lfoToOsc2, for pitch modulation.
AudioSynthWaveformModulated detune1; //xy=100,125
AudioSynthWaveformModulated detune2; //xy=100,235
AudioSynthWaveformModulated detune3; //xy=100,345
AudioSynthWaveformModulated detune4; //xy=100,455
AudioSynthWaveformModulated detune5; //xy=100,565
AudioSynthWaveformModulated detune6; //xy=100,675
// Each voice's oscillator pair, summed before its filter (an input only takes one connection).
AudioMixer4 oscMix1; //xy=280,105
AudioMixer4 oscMix2; //xy=280,215
AudioMixer4 oscMix3; //xy=280,325
AudioMixer4 oscMix4; //xy=280,435
AudioMixer4 oscMix5; //xy=280,545
AudioMixer4 oscMix6; //xy=280,655
// The LFO, and how much of it reaches each oscillator's pitch.
AudioSynthWaveform lfo; //xy=280,30
AudioAmplifier lfoToOsc1; //xy=440,0
AudioAmplifier lfoToOsc2; //xy=440,40
// A steady 1, shaped by the filter envelopes and offsetting the tremolo.
AudioSynthWaveformDc constantOne; //xy=100,30
// Each voice's filter, with its own envelope. The envelope shapes constantOne into a control
// signal, which filterMod mixes with the LFO into the filter's cutoff input.
AudioEffectEnvelope filterEnv1; //xy=280,165
AudioEffectEnvelope filterEnv2; //xy=280,275
AudioEffectEnvelope filterEnv3; //xy=280,385
AudioEffectEnvelope filterEnv4; //xy=280,495
AudioEffectEnvelope filterEnv5; //xy=280,605
AudioEffectEnvelope filterEnv6; //xy=280,715
// filterMod: ch0 filter envelope, ch1 LFO
AudioMixer4 filterMod1; //xy=440,160
AudioMixer4 filterMod2; //xy=440,270
AudioMixer4 filterMod3; //xy=440,380
AudioMixer4 filterMod4; //xy=440,490
AudioMixer4 filterMod5; //xy=440,600
AudioMixer4 filterMod6; //xy=440,710
AudioFilterStateVariable voiceFilter1; //xy=600,120
AudioFilterStateVariable voiceFilter2; //xy=600,230
AudioFilterStateVariable voiceFilter3; //xy=600,340
AudioFilterStateVariable voiceFilter4; //xy=600,450
AudioFilterStateVariable voiceFilter5; //xy=600,560
AudioFilterStateVariable voiceFilter6; //xy=600,670
AudioEffectEnvelope envelope1; //xy=760,115
AudioEffectEnvelope envelope2; //xy=760,225
AudioEffectEnvelope envelope3; //xy=760,335
AudioEffectEnvelope envelope4; //xy=760,445
AudioEffectEnvelope envelope5; //xy=760,555
AudioEffectEnvelope envelope6; //xy=760,665
AudioMixer4 voiceMixA; //xy=930,280
AudioMixer4 voiceMixB; //xy=930,590
AudioMixer4 voiceMixMain; //xy=1090,435
AudioEffectWaveshaper waveshape1; //xy=1250,435
// Tremolo: the mix multiplied by tremoloMod, a steady level plus the LFO.
AudioMixer4 tremoloMod; //xy=1090,560
AudioEffectMultiply tremolo; //xy=1250,520
AudioAmplifier amp1; //xy=1400,435
// reverbSend: level into the reverb, see reverbSendGain()
AudioAmplifier reverbSend; //xy=1550,380
AudioEffectFreeverb freeverb1; //xy=1700,380
// outMix: ch0 dry, ch1 reverb
AudioMixer4 outMix; //xy=1850,435
AudioAnalyzeFFT1024 fft1024_1; //xy=2020,500
AudioOutputI2S i2s1; //xy=2020,380
AudioOutputUSB usb1; //xy=2020,440
AudioConnection patchCord1(waveform1, 0, oscMix1, 0);
AudioConnection patchCord2(waveform2, 0, oscMix2, 0);
AudioConnection patchCord3(waveform3, 0, oscMix3, 0);
AudioConnection patchCord4(waveform4, 0, oscMix4, 0);
AudioConnection patchCord5(waveform5, 0, oscMix5, 0);
AudioConnection patchCord6(waveform6, 0, oscMix6, 0);
AudioConnection patchCord7(detune1, 0, oscMix1, 1);
AudioConnection patchCord8(detune2, 0, oscMix2, 1);
AudioConnection patchCord9(detune3, 0, oscMix3, 1);
AudioConnection patchCord10(detune4, 0, oscMix4, 1);
AudioConnection patchCord11(detune5, 0, oscMix5, 1);
AudioConnection patchCord12(detune6, 0, oscMix6, 1);
AudioConnection patchCordOscMix1(oscMix1, 0, voiceFilter1, 0);
AudioConnection patchCordOscMix2(oscMix2, 0, voiceFilter2, 0);
AudioConnection patchCordOscMix3(oscMix3, 0, voiceFilter3, 0);
AudioConnection patchCordOscMix4(oscMix4, 0, voiceFilter4, 0);
AudioConnection patchCordOscMix5(oscMix5, 0, voiceFilter5, 0);
AudioConnection patchCordOscMix6(oscMix6, 0, voiceFilter6, 0);
AudioConnection patchCordFilterEnv1(constantOne, filterEnv1);
AudioConnection patchCordFilterEnv2(constantOne, filterEnv2);
AudioConnection patchCordFilterEnv3(constantOne, filterEnv3);
AudioConnection patchCordFilterEnv4(constantOne, filterEnv4);
AudioConnection patchCordFilterEnv5(constantOne, filterEnv5);
AudioConnection patchCordFilterEnv6(constantOne, filterEnv6);
AudioConnection patchCordFilterEnvMod1(filterEnv1, 0, filterMod1, 0);
AudioConnection patchCordFilterEnvMod2(filterEnv2, 0, filterMod2, 0);
AudioConnection patchCordFilterEnvMod3(filterEnv3, 0, filterMod3, 0);
AudioConnection patchCordFilterEnvMod4(filterEnv4, 0, filterMod4, 0);
AudioConnection patchCordFilterEnvMod5(filterEnv5, 0, filterMod5, 0);
AudioConnection patchCordFilterEnvMod6(filterEnv6, 0, filterMod6, 0);
AudioConnection patchCordFilterMod1(filterMod1, 0, voiceFilter1, 1);
AudioConnection patchCordFilterMod2(filterMod2, 0, voiceFilter2, 1);
AudioConnection patchCordFilterMod3(filterMod3, 0, voiceFilter3, 1);
AudioConnection patchCordFilterMod4(filterMod4, 0, voiceFilter4, 1);
AudioConnection patchCordFilterMod5(filterMod5, 0, voiceFilter5, 1);
AudioConnection patchCordFilterMod6(filterMod6, 0, voiceFilter6, 1);
AudioConnection patchCordVoiceFilter1(voiceFilter1, 0, envelope1, 0);
AudioConnection patchCordVoiceFilter2(voiceFilter2, 0, envelope2, 0);
AudioConnection patchCordVoiceFilter3(voiceFilter3, 0, envelope3, 0);
AudioConnection patchCordVoiceFilter4(voiceFilter4, 0, envelope4, 0);
AudioConnection patchCordVoiceFilter5(voiceFilter5, 0, envelope5, 0);
AudioConnection patchCordVoiceFilter6(voiceFilter6, 0, envelope6, 0);
AudioConnection patchCord13(envelope1, 0, voiceMixA, 0);
AudioConnection patchCord14(envelope2, 0, voiceMixA, 1);
AudioConnection patchCord15(envelope3, 0, voiceMixA, 2);
AudioConnection patchCord16(envelope4, 0, voiceMixA, 3);
AudioConnection patchCord17(envelope5, 0, voiceMixB, 0);
AudioConnection patchCord18(envelope6, 0, voiceMixB, 1);
AudioConnection patchCord19(voiceMixA, 0, voiceMixMain, 0);
AudioConnection patchCord20(voiceMixB, 0, voiceMixMain, 1);
AudioConnection patchCord21(voiceMixMain, waveshape1);
AudioConnection patchCordLfoToOsc1(lfo, lfoToOsc1);
AudioConnection patchCordLfoToOsc2(lfo, lfoToOsc2);
AudioConnection patchCordLfoOsc1(lfoToOsc1, 0, waveform1, 0);
AudioConnection patchCordLfoOsc2(lfoToOsc1, 0, waveform2, 0);
AudioConnection patchCordLfoOsc3(lfoToOsc1, 0, waveform3, 0);
AudioConnection patchCordLfoOsc4(lfoToOsc1, 0, waveform4, 0);
AudioConnection patchCordLfoOsc5(lfoToOsc1, 0, waveform5, 0);
AudioConnection patchCordLfoOsc6(lfoToOsc1, 0, waveform6, 0);
AudioConnection patchCordLfoDetune1(lfoToOsc2, 0, detune1, 0);
AudioConnection patchCordLfoDetune2(lfoToOsc2, 0, detune2, 0);
AudioConnection patchCordLfoDetune3(lfoToOsc2, 0, detune3, 0);
AudioConnection patchCordLfoDetune4(lfoToOsc2, 0, detune4, 0);
AudioConnection patchCordLfoDetune5(lfoToOsc2, 0, detune5, 0);
AudioConnection patchCordLfoDetune6(lfoToOsc2, 0, detune6, 0);
AudioConnection patchCordLfoMod1(lfo, 0, filterMod1, 1);
AudioConnection patchCordLfoMod2(lfo, 0, filterMod2, 1);
AudioConnection patchCordLfoMod3(lfo, 0, filterMod3, 1);
AudioConnection patchCordLfoMod4(lfo, 0, filterMod4, 1);
AudioConnection patchCordLfoMod5(lfo, 0, filterMod5, 1);
AudioConnection patchCordLfoMod6(lfo, 0, filterMod6, 1);
AudioConnection patchCordTremoloDc(constantOne, 0, tremoloMod, 0);
AudioConnection patchCordTremoloLfo(lfo, 0, tremoloMod, 1);
AudioConnection patchCord22(waveshape1, 0, tremolo, 0);
AudioConnection patchCordTremoloMod(tremoloMod, 0, tremolo, 1);
AudioConnection patchCordTremolo(tremolo, 0, amp1, 0);
AudioConnection patchCord25(amp1, reverbSend);
AudioConnection patchCord26(reverbSend, freeverb1);
AudioConnection patchCord27(amp1, 0, outMix, 0);
AudioConnection patchCord28(freeverb1, 0, outMix, 1);
AudioConnection patchCord29(outMix, fft1024_1);
AudioConnection patchCord30(outMix, 0, i2s1, 0);
AudioConnection patchCord31(outMix, 0, i2s1, 1);
AudioConnection patchCord32(outMix, 0, usb1, 0);
AudioConnection patchCord33(outMix, 0, usb1, 1);
AudioRecordQueue scopeQueue; //xy=2020,560
AudioConnection patchCord34(outMix, 0, scopeQueue, 0);
AudioControlSGTL5000 sgtl5000_1; //xy=2020,640
// GUItool: end automatically generated code
// clang-format on

#define ENCODER_ADDR 0x36
#define ENCODER_SWITCH_PIN 24 // seesaw pin wired to the encoder's push switch

Adafruit_seesaw encoder(&Wire1);
bool encoderReady = false;
int32_t lastEncoderPosition = 0;

struct WaveShape
{
  const char *name;
  short type;
};

const WaveShape waveShapes[] = {
    {"Square", WAVEFORM_SQUARE},
    {"Saw", WAVEFORM_SAWTOOTH},
    {"Tri", WAVEFORM_TRIANGLE},
    {"Sine", WAVEFORM_SINE},
};

constexpr int NUM_WAVE_SHAPES = sizeof(waveShapes) / sizeof(waveShapes[0]);

struct WaveCombo
{
  int primary;
  int detune;
};

// Every unordered pair of shapes, including doubles (Sine+Sine, Sine+Saw, ...).
constexpr int NUM_WAVE_COMBOS = NUM_WAVE_SHAPES * (NUM_WAVE_SHAPES + 1) / 2;
WaveCombo waveCombos[NUM_WAVE_COMBOS];
int waveComboIndex = 0;

void buildWaveCombos()
{
  int n = 0;
  for (int a = 0; a < NUM_WAVE_SHAPES; ++a)
  {
    for (int b = a; b < NUM_WAVE_SHAPES; ++b)
    {
      waveCombos[n++] = {a, b};
    }
  }
}

void applyWaveCombo(int comboIndex)
{
  const WaveCombo &combo = waveCombos[comboIndex];
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    oscillators[i]->begin(waveShapes[combo.primary].type);
    detuneOscillators[i]->begin(waveShapes[combo.detune].type);
  }
}

int wrapIndex(int index, int count)
{
  return (index % count + count) % count;
}

// Returns how many detents the encoder has turned since the last call.
int32_t pollEncoder()
{
  if (!encoderReady)
  {
    return 0;
  }

  const int32_t position = encoder.getEncoderPosition();
  const int32_t delta = position - lastEncoderPosition;
  lastEncoderPosition = position;
  return delta;
}

enum class ButtonEvent
{
  None,
  Pressed,
  Released,
};

// Reports each debounced press and release of the encoder's push switch.
ButtonEvent pollEncoderButton()
{
  if (!encoderReady)
  {
    return ButtonEvent::None;
  }

  static bool wasPressed = false;
  static uint32_t lastChangeMs = 0;

  const bool pressed = !encoder.digitalRead(ENCODER_SWITCH_PIN);
  if (pressed != wasPressed && millis() - lastChangeMs > 30)
  {
    wasPressed = pressed;
    lastChangeMs = millis();
    return pressed ? ButtonEvent::Pressed : ButtonEvent::Released;
  }
  return ButtonEvent::None;
}

void scanI2C()
{
  Serial.println("Scanning I2C bus...");
  for (uint8_t addr = 0x08; addr < 0x78; ++addr)
  {
    Wire1.beginTransmission(addr);
    if (Wire1.endTransmission() == 0)
    {
      Serial.print("I2C device found at 0x");
      Serial.println(addr, HEX);
    }
  }
}

struct ControlDef
{
  int pin;
  uint8_t midiCC;
};

// Order: S1-S4, P1-P4.
const ControlDef controlDefs[NUM_CONTROLS] = {
    {A13, 5},
    {A12, 6},
    {A11, 7},
    {A10, 8},
    {A17, 1},
    {A16, 2},
    {A15, 3},
    {A14, 4}};

KeyDefinition layout[] = {
    {"C", 2, 130.81f},
    {"C#", 3, 138.59f},
    {"D", 4, 146.83f},
    {"D#", 5, 155.56f},
    {"E", 9, 164.81f},
    {"F", 32, 174.61f},
    {"F#", 31, 185.00f},
    {"G", 30, 196.00f},
    {"G#", 29, 207.65f},
    {"A", 28, 220.00f},
    {"A#", 33, 233.08f},
    {"B", 34, 246.94f},
    {"C2", 35, 261.63f},
    {"C#2", 36, 277.18f},
    {"D2", 37, 293.66f}};

constexpr size_t NUM_KEYS = sizeof(layout) / sizeof(layout[0]);
constexpr float ADC_MAX = 4095.0f;

const int TABLE_SIZE = 257;
float activeTable[TABLE_SIZE];

struct ControlChangeState
{
  float lastValue;
  bool initialized;
};

// Order: S1-S4, P1-P4.
ControlChangeState controlStates[NUM_CONTROLS] = {};

// Returns the index (S1-S4, P1-P4) of the control that moved the most, or SCREEN_CONTROL_NONE.
// The first reading of each control just records it, so startup doesn't count as a move.
int updateChangedControls(const float controls[NUM_CONTROLS])
{
  int changedIndex = SCREEN_CONTROL_NONE;
  float largestDelta = 0.0f;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (!controlStates[i].initialized)
    {
      controlStates[i].lastValue = controls[i];
      controlStates[i].initialized = true;
      continue;
    }

    const float delta = fabsf(controls[i] - controlStates[i].lastValue);
    if (delta > 0.01f)
    {
      controlStates[i].lastValue = controls[i];
      if (changedIndex == SCREEN_CONTROL_NONE || delta > largestDelta)
      {
        changedIndex = i;
        largestDelta = delta;
      }
    }
  }
  return changedIndex;
}

// Pickup: after a knob is assigned, its position won't match its new param's value, so the param
// ignores the knob until the knob reaches the value. That way nothing jumps.
constexpr float PICKUP_WINDOW = 0.02f;

bool controlPickedUp[NUM_CONTROLS] = {true, true, true, true, true, true, true, true};
float controlLastReading[NUM_CONTROLS] = {};

void updateParamFromControl(int control, float reading)
{
  const int param = controlParam[control];
  if (!controlPickedUp[control])
  {
    const float target = paramValues[param];
    const bool crossed = (controlLastReading[control] - target) * (reading - target) <= 0.0f;
    if (!crossed && fabsf(reading - target) > PICKUP_WINDOW)
    {
      return;
    }
    controlPickedUp[control] = true;
  }

  paramValues[param] = reading;
}

// Which way control has to move to pick up its param: 1 up, -1 down, 0 if it already has.
int pickupHint(int control, float reading)
{
  if (control < 0 || control >= NUM_CONTROLS || controlPickedUp[control])
  {
    return 0;
  }
  return paramValues[controlParam[control]] > reading ? 1 : -1;
}

// The encoder button's menus.
// Assigning a knob: hold the button and move a knob to pick it, then turn the encoder to choose
// its param and tap to confirm. The list has every param under section headings and opens on the
// knob's current param. The picked knob changes nothing until then. Params another knob already
// drives aren't offered.
// Menu pages (Patches, LFO): hold the button and turn the encoder to pick a page, then let go to
// open it.
enum class MenuState
{
  Idle,
  Holding,      // button down, waiting for a knob to move, the encoder to turn, or a release
  Assigning,    // knob picked, encoder chooses its param
  ChoosingPage, // button down and encoder turned: choosing a menu page to open on release
  PatchAction,  // Load / Save
  PatchSlot,    // which slot to load or save
  PatchConfirm, // overwrite a saved slot?
  PatchMessage, // the result, briefly, then back to Idle
  LfoTargets,    // the LFO's targets
  LfoTargetPick, // choosing a param for one target
};

constexpr uint32_t MENU_HOLD_MS = 300;      // a press longer than this is a hold, not a tap
constexpr uint32_t MENU_TIMEOUT_MS = 30000; // menus close after this long without input
constexpr uint32_t MENU_MESSAGE_MS = 1000;
constexpr uint32_t PATCH_CONTROLS_MS = 5000; // the controls list shows this long after a load

MenuState menuState = MenuState::Idle;
uint32_t menuChangedMs = 0; // when the button went down (Holding), or the last input
uint32_t menuRevision = 0;  // bumped whenever what the menu shows changes, so the screen redraws

// The list on screen, in the states that show one. Headings can't be selected.
constexpr int MAX_MENU_ITEMS = NUM_PATCH_SLOTS + 2;
const char *menuItems[MAX_MENU_ITEMS];
bool menuHeadings[MAX_MENU_ITEMS];
int menuItemCount = 0;
int menuSelected = 0;

constexpr int MAX_ASSIGN_ITEMS = NUM_PARAMS + NUM_SECTIONS;

int assignControl = SCREEN_CONTROL_NONE;
bool assignHoldReleased = false; // the release that ends the picking hold doesn't confirm
int assignItems[MAX_ASSIGN_ITEMS]; // the param behind each item, or -1 for a heading

enum PatchAction
{
  PATCH_LOAD,
  PATCH_SAVE,
};

// What each item is while PatchSlot: a slot number, or one of these.
constexpr int PATCH_ITEM_BACK = -1;
constexpr int PATCH_ITEM_INIT = 0;

PatchAction patchAction = PATCH_LOAD;
int patchSlots[MAX_MENU_ITEMS];
bool patchSlotSaved[NUM_PATCH_SLOTS + 1];
char patchSlotLabels[NUM_PATCH_SLOTS + 1][12];
int patchConfirmSlot = 0;
int currentPatchSlot = 0; // the last slot loaded or saved, 0 for none
char menuMessageTitle[16];
char menuMessageLine[24];
const char *menuTitle = nullptr; // shown above the list, if set

enum MenuPage
{
  MENU_PAGE_PATCHES,
  MENU_PAGE_LFO,
  NUM_MENU_PAGES
};

const char *const menuPageNames[NUM_MENU_PAGES] = {"Patches", "LFO"};

// What each item is in the LFO lists: a target slot (LfoTargets) or destination (LfoTargetPick),
// or one of these.
constexpr int LFO_ITEM_HEADING = -2;
constexpr int LFO_ITEM_BACK = -1;
int lfoItems[2 * NUM_LFO_TARGETS + 1 + NUM_LFO_DESTS];
int lfoPickSlot = 0;
char lfoTargetHeadings[NUM_LFO_TARGETS][12];
int menuPage = 0;

void capturePatch(Patch &patch);
void applyPatch(const Patch &patch);

void setMenuState(MenuState state)
{
  menuState = state;
  menuChangedMs = millis();
  ++menuRevision;
}

void addMenuItem(const char *label, bool heading = false)
{
  menuHeadings[menuItemCount] = heading;
  menuItems[menuItemCount++] = label;
}

// Steps over headings and stops at the ends of the list.
void moveMenuSelection(int32_t steps)
{
  const int direction = steps > 0 ? 1 : -1;
  for (int32_t n = abs(steps); n > 0; --n)
  {
    int next = menuSelected + direction;
    while (next >= 0 && next < menuItemCount && menuHeadings[next])
    {
      next += direction;
    }
    if (next < 0 || next >= menuItemCount)
    {
      break;
    }
    menuSelected = next;
  }
  menuChangedMs = millis();
  ++menuRevision;
}

bool menuTimedOut()
{
  return millis() - menuChangedMs >= MENU_TIMEOUT_MS;
}

void showMenuMessage(const char *title, const char *line)
{
  strlcpy(menuMessageTitle, title, sizeof(menuMessageTitle));
  strlcpy(menuMessageLine, line, sizeof(menuMessageLine));
  setMenuState(MenuState::PatchMessage);
}

bool paramAvailableToAssign(int param)
{
  return controlOwningParam(param, assignControl) < 0;
}

void addAssignItem(const char *label, int param, bool heading = false)
{
  assignItems[menuItemCount] = param;
  addMenuItem(label, heading);
}

// Every param this knob can take, under its section's heading, opening on the current param.
// Sections with nothing available are left out.
void showAssignList(int control)
{
  menuTitle = nullptr;
  assignControl = control;
  assignHoldReleased = false;
  menuItemCount = 0;
  menuSelected = 0;
  int lastSection = -1;
  for (int param = 0; param < NUM_PARAMS; ++param)
  {
    if (!paramAvailableToAssign(param))
    {
      continue;
    }
    if (paramDefs[param].section != lastSection)
    {
      lastSection = paramDefs[param].section;
      addAssignItem(sectionNames[lastSection], -1, true);
    }
    if (param == controlParam[control])
    {
      menuSelected = menuItemCount;
    }
    addAssignItem(paramDefs[param].name, param);
  }
  setMenuState(MenuState::Assigning);
}

// Leaves assign mode without changing the knob's param. It may have moved while it was picked.
void cancelAssign()
{
  controlPickedUp[assignControl] = false;
  setMenuState(MenuState::Idle);
}

void addLfoItem(const char *label, int item, bool heading = false)
{
  lfoItems[menuItemCount] = item;
  addMenuItem(label, heading);
}

// Each target under its own heading, then Back. Opens on selectSlot's target.
void showLfoTargets(int selectSlot)
{
  menuTitle = "LFO";
  menuItemCount = 0;
  for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
  {
    snprintf(lfoTargetHeadings[slot], sizeof(lfoTargetHeadings[slot]), "Target %d", slot + 1);
    addLfoItem(lfoTargetHeadings[slot], LFO_ITEM_HEADING, true);
    if (slot == selectSlot)
    {
      menuSelected = menuItemCount;
    }
    addLfoItem(lfoDestDefs[lfoTargets[slot]].name, slot);
  }
  addLfoItem("Back", LFO_ITEM_BACK);
  setMenuState(MenuState::LfoTargets);
}

// Every destination, None first, opening on the slot's current one.
void showLfoTargetPick(int slot)
{
  menuTitle = lfoTargetHeadings[slot];
  lfoPickSlot = slot;
  menuItemCount = 0;
  for (int dest = 0; dest < NUM_LFO_DESTS; ++dest)
  {
    if (dest == lfoTargets[slot])
    {
      menuSelected = menuItemCount;
    }
    addLfoItem(lfoDestDefs[dest].name, dest);
  }
  setMenuState(MenuState::LfoTargetPick);
}

void showPatchActions()
{
  menuTitle = "Patches";
  menuItemCount = 0;
  addMenuItem("Load");
  addMenuItem("Save");
  addMenuItem("Back");
  menuSelected = 0;
  setMenuState(MenuState::PatchAction);
}

void addPatchItem(const char *label, int slot)
{
  patchSlots[menuItemCount] = slot;
  addMenuItem(label);
}

// Load lists Init and the saved slots; Save lists every slot, marking the saved ones. Both open on
// the current patch's slot if it's in the list.
void showPatchSlots(PatchAction action)
{
  menuTitle = (action == PATCH_LOAD) ? "Load" : "Save";
  patchAction = action;
  listSavedSlots(patchSlotSaved);

  menuItemCount = 0;
  addPatchItem("Back", PATCH_ITEM_BACK);
  if (action == PATCH_LOAD)
  {
    addPatchItem("Init", PATCH_ITEM_INIT);
  }
  menuSelected = 1;

  for (int slot = 1; slot <= NUM_PATCH_SLOTS; ++slot)
  {
    if (action == PATCH_LOAD && !patchSlotSaved[slot])
    {
      continue;
    }
    snprintf(patchSlotLabels[slot], sizeof(patchSlotLabels[slot]),
             (action == PATCH_SAVE && patchSlotSaved[slot]) ? "%02d saved" : "%02d", slot);
    if (slot == currentPatchSlot)
    {
      menuSelected = menuItemCount;
    }
    addPatchItem(patchSlotLabels[slot], slot);
  }
  setMenuState(MenuState::PatchSlot);
}

void showPatchConfirm(int slot)
{
  menuTitle = "Replace?";
  static char replaceLabel[12];
  snprintf(replaceLabel, sizeof(replaceLabel), "Replace %02d", slot);
  patchConfirmSlot = slot;
  menuItemCount = 0;
  addMenuItem("Cancel");
  addMenuItem(replaceLabel);
  menuSelected = 0;
  setMenuState(MenuState::PatchConfirm);
}

void loadPatchSlot(int slot)
{
  Patch patch;
  char line[24];
  if (slot == PATCH_ITEM_INIT)
  {
    patchDefaults(patch);
    applyPatch(patch);
    currentPatchSlot = 0;
    showMenuMessage("Loaded", "Init");
    screenShowControlsFor(MENU_MESSAGE_MS + PATCH_CONTROLS_MS);
    return;
  }

  char name[16];
  patchSlotName(name, sizeof(name), slot);
  snprintf(line, sizeof(line), "Slot %02d", slot);
  if (!loadPatch(name, patch))
  {
    showMenuMessage("Failed", line);
    return;
  }
  applyPatch(patch);
  currentPatchSlot = slot;
  showMenuMessage("Loaded", line);
  screenShowControlsFor(MENU_MESSAGE_MS + PATCH_CONTROLS_MS);
}

void savePatchSlot(int slot)
{
  Patch patch;
  char name[16];
  char line[24];
  capturePatch(patch);
  patchSlotName(name, sizeof(name), slot);
  snprintf(line, sizeof(line), "Slot %02d", slot);
  if (!savePatch(name, patch))
  {
    showMenuMessage("Failed", line);
    return;
  }
  currentPatchSlot = slot;
  showMenuMessage("Saved", line);
}

// Returns true if the button was tapped outside the menus and the screen should toggle.
bool updateMenu(ButtonEvent button, int32_t encoderDelta, int changedControl)
{
  const bool tapped = (button == ButtonEvent::Released);
  switch (menuState)
  {
  case MenuState::Idle:
    if (button == ButtonEvent::Pressed)
    {
      setMenuState(MenuState::Holding);
    }
    return false;

  case MenuState::Holding:
    if (changedControl != SCREEN_CONTROL_NONE)
    {
      showAssignList(changedControl);
    }
    else if (encoderDelta != 0)
    {
      menuPage = 0;
      setMenuState(MenuState::ChoosingPage);
    }
    else if (tapped)
    {
      // A long hold with nothing else just backs out.
      const bool shortTap = millis() - menuChangedMs < MENU_HOLD_MS;
      setMenuState(MenuState::Idle);
      return shortTap;
    }
    return false;

  case MenuState::ChoosingPage:
    if (encoderDelta != 0)
    {
      menuPage = wrapIndex(menuPage + encoderDelta, NUM_MENU_PAGES);
      ++menuRevision;
    }

    if (tapped)
    {
      switch (menuPage)
      {
      case MENU_PAGE_PATCHES:
        if (patchesReady())
        {
          showPatchActions();
        }
        else
        {
          showMenuMessage("No SD", "card");
        }
        break;
      case MENU_PAGE_LFO:
        showLfoTargets(0);
        break;
      }
    }
    return false;

  case MenuState::Assigning:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped && assignHoldReleased)
    {
      controlParam[assignControl] = assignItems[menuSelected];
      controlPickedUp[assignControl] = false;
      setMenuState(MenuState::Idle);
    }
    else if (button != ButtonEvent::None)
    {
      assignHoldReleased = assignHoldReleased || tapped;
      menuChangedMs = millis();
    }
    else if (menuTimedOut())
    {
      cancelAssign();
    }
    return false;

  case MenuState::PatchAction:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped)
    {
      if (menuSelected == 0)
      {
        showPatchSlots(PATCH_LOAD);
      }
      else if (menuSelected == 1)
      {
        showPatchSlots(PATCH_SAVE);
      }
      else
      {
        setMenuState(MenuState::Idle);
      }
    }
    else if (menuTimedOut())
    {
      setMenuState(MenuState::Idle);
    }
    return false;

  case MenuState::PatchSlot:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped)
    {
      const int slot = patchSlots[menuSelected];
      if (slot == PATCH_ITEM_BACK)
      {
        showPatchActions();
      }
      else if (patchAction == PATCH_LOAD)
      {
        loadPatchSlot(slot);
      }
      else if (patchSlotSaved[slot])
      {
        showPatchConfirm(slot);
      }
      else
      {
        savePatchSlot(slot);
      }
    }
    else if (menuTimedOut())
    {
      setMenuState(MenuState::Idle);
    }
    return false;

  case MenuState::PatchConfirm:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped)
    {
      if (menuSelected == 1)
      {
        savePatchSlot(patchConfirmSlot);
      }
      else
      {
        showPatchSlots(PATCH_SAVE);
      }
    }
    else if (menuTimedOut())
    {
      setMenuState(MenuState::Idle);
    }
    return false;

  case MenuState::PatchMessage:
    if (millis() - menuChangedMs >= MENU_MESSAGE_MS)
    {
      setMenuState(MenuState::Idle);
    }
    return false;

  case MenuState::LfoTargets:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped)
    {
      const int item = lfoItems[menuSelected];
      if (item == LFO_ITEM_BACK)
      {
        setMenuState(MenuState::Idle);
      }
      else
      {
        showLfoTargetPick(item);
      }
    }
    else if (menuTimedOut())
    {
      setMenuState(MenuState::Idle);
    }
    return false;

  case MenuState::LfoTargetPick:
    if (encoderDelta != 0)
    {
      moveMenuSelection(encoderDelta);
    }

    if (tapped)
    {
      lfoTargets[lfoPickSlot] = lfoItems[menuSelected];
      showLfoTargets(lfoPickSlot);
    }
    else if (menuTimedOut())
    {
      setMenuState(MenuState::Idle);
    }
    return false;
  }
  return false;
}

// While holding, no knob changes anything (the first one to move gets picked); while selecting,
// only the picked knob is held back.
bool controlDrivesParam(int control)
{
  switch (menuState)
  {
  case MenuState::Holding:
    return false;
  case MenuState::Assigning:
    return control != assignControl;
  default:
    return true;
  }
}

MenuReadout menuReadout()
{
  MenuReadout readout = {};
  readout.revision = menuRevision;
  switch (menuState)
  {
  case MenuState::Idle:
    break;
  case MenuState::Holding:
    readout.active = millis() - menuChangedMs >= MENU_HOLD_MS;
    readout.title = "Menu";
    readout.line1 = "move a knob: assign";
    readout.line2 = "turn: menus";
    break;
  case MenuState::ChoosingPage:
    readout.active = true;
    readout.title = menuPageNames[menuPage];
    readout.line1 = "let go to open";
    break;
  case MenuState::PatchMessage:
    readout.active = true;
    readout.title = menuMessageTitle;
    readout.line1 = menuMessageLine;
    break;
  default:
    readout.active = true;
    readout.title = menuTitle;
    readout.items = menuItems;
    readout.headings = menuHeadings;
    readout.itemCount = menuItemCount;
    readout.selected = menuSelected;
    break;
  }
  return readout;
}

int shapeFromName(const char *name, size_t length)
{
  for (int i = 0; i < NUM_WAVE_SHAPES; ++i)
  {
    if (strlen(waveShapes[i].name) == length && strncmp(waveShapes[i].name, name, length) == 0)
    {
      return i;
    }
  }
  return -1;
}

// "Saw+Tri" -> combo index, or the default combo if the text doesn't match one.
int waveComboFromText(const char *text)
{
  const char *plus = strchr(text, '+');
  if (plus == nullptr)
  {
    return 0;
  }
  const int primary = shapeFromName(text, plus - text);
  const int detune = shapeFromName(plus + 1, strlen(plus + 1));
  for (int i = 0; i < NUM_WAVE_COMBOS; ++i)
  {
    if (waveCombos[i].primary == primary && waveCombos[i].detune == detune)
    {
      return i;
    }
  }
  return 0;
}

void capturePatch(Patch &patch)
{
  memcpy(patch.paramValues, paramValues, sizeof(patch.paramValues));
  memcpy(patch.controlParam, controlParam, sizeof(patch.controlParam));
  const WaveCombo &combo = waveCombos[waveComboIndex];
  snprintf(patch.wave, sizeof(patch.wave), "%s+%s", waveShapes[combo.primary].name, waveShapes[combo.detune].name);
  memcpy(patch.lfoTargets, lfoTargets, sizeof(patch.lfoTargets));
}

// The knobs stay where they are physically, so each one has to pick up its new value.
void applyPatch(const Patch &patch)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (paramDefs[i].inPatches)
    {
      paramValues[i] = patch.paramValues[i];
    }
  }
  memcpy(controlParam, patch.controlParam, sizeof(controlParam));
  memcpy(lfoTargets, patch.lfoTargets, sizeof(lfoTargets));
  waveComboIndex = waveComboFromText(patch.wave);
  applyWaveCombo(waveComboIndex);

  menuState = MenuState::Idle;
  ++menuRevision;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    controlPickedUp[i] = false;
  }
}

// "3" -> "03", "last" -> LAST_USED_PATCH. Returns false for anything else.
bool patchNameFromArg(const char *arg, char *name, size_t len)
{
  if (strcmp(arg, "last") == 0)
  {
    strlcpy(name, LAST_USED_PATCH, len);
    return true;
  }
  const int slot = atoi(arg);
  if (slot < 1 || slot > NUM_PATCH_SLOTS)
  {
    return false;
  }
  patchSlotName(name, len, slot);
  return true;
}

void runSerialCommand(char *line)
{
  char *arg = strchr(line, ' ');
  if (arg)
  {
    *arg++ = '\0';
  }

  if (strcmp(line, "ls") == 0)
  {
    listPatches(Serial);
    return;
  }

  if (strcmp(line, "cpu") == 0)
  {
    Serial.printf("Audio CPU %.1f%% (max %.1f%%), blocks %d (max %d)\n", AudioProcessorUsage(),
                  AudioProcessorUsageMax(), AudioMemoryUsage(), AudioMemoryUsageMax());
    return;
  }

  char name[16];
  if (arg == nullptr || !patchNameFromArg(arg, name, sizeof(name)))
  {
    Serial.println("Commands: save N, load N, dump N (N is 1-99 or last), ls, cpu");
    return;
  }

  Patch patch;
  if (strcmp(line, "save") == 0)
  {
    capturePatch(patch);
    Serial.println(savePatch(name, patch) ? "Saved" : "Save failed");
  }
  else if (strcmp(line, "load") == 0)
  {
    if (loadPatch(name, patch))
    {
      applyPatch(patch);
      screenShowControlsFor(PATCH_CONTROLS_MS);
      Serial.println("Loaded");
    }
    else
    {
      Serial.println("Load failed");
    }
  }
  else if (strcmp(line, "dump") == 0)
  {
    if (!dumpPatch(name, Serial))
    {
      Serial.println("Dump failed");
    }
  }
  else
  {
    Serial.println("Commands: save N, load N, dump N (N is 1-99 or last), ls, cpu");
  }
}

// Serial commands for testing patches before there's a menu for them.
void pollSerialCommands()
{
  static char line[32];
  static size_t length = 0;
  while (Serial.available() > 0)
  {
    const char c = Serial.read();
    if (c == '\n' || c == '\r')
    {
      if (length > 0)
      {
        line[length] = '\0';
        runSerialCommand(line);
        length = 0;
      }
    }
    else if (length < sizeof(line) - 1)
    {
      line[length++] = c;
    }
  }
}

// last_used: the current sound, saved once it has stopped changing for a while so turning a knob
// doesn't write to the card on every step, and loaded at startup. Checked a few times a second.
constexpr uint32_t LAST_USED_SAVE_DELAY_MS = 5000;
constexpr uint32_t LAST_USED_CHECK_MS = 250;
constexpr float PATCH_CHANGE_THRESHOLD = 0.01f; // ignores knob noise

Patch lastUsedSaved;   // what's on the card
Patch lastUsedPending; // the sound as of the last change
uint32_t lastUsedChangedMs = 0;

bool patchesDiffer(const Patch &a, const Patch &b)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (paramDefs[i].inPatches && fabsf(a.paramValues[i] - b.paramValues[i]) > PATCH_CHANGE_THRESHOLD)
    {
      return true;
    }
  }
  return memcmp(a.controlParam, b.controlParam, sizeof(a.controlParam)) != 0 || strcmp(a.wave, b.wave) != 0 ||
         memcmp(a.lfoTargets, b.lfoTargets, sizeof(a.lfoTargets)) != 0;
}

void updateLastUsed()
{
  static uint32_t lastCheckMs = 0;
  const uint32_t now = millis();
  if (!patchesReady() || now - lastCheckMs < LAST_USED_CHECK_MS)
  {
    return;
  }
  lastCheckMs = now;

  Patch current;
  capturePatch(current);
  if (patchesDiffer(current, lastUsedPending))
  {
    lastUsedPending = current;
    lastUsedChangedMs = now;
  }
  else if (now - lastUsedChangedMs >= LAST_USED_SAVE_DELAY_MS && patchesDiffer(lastUsedPending, lastUsedSaved))
  {
    if (savePatch(LAST_USED_PATCH, lastUsedPending))
    {
      lastUsedSaved = lastUsedPending;
      Serial.println("Saved last used patch");
    }
    else
    {
      lastUsedChangedMs = now; // try again after another delay
      Serial.println("Saving last used patch failed");
    }
  }
}

// Loads last_used if there is one; the knobs then pick up its values.
void restoreLastUsed()
{
  Patch patch;
  if (loadPatch(LAST_USED_PATCH, patch))
  {
    applyPatch(patch);
    Serial.println("Restored last used patch");
  }
  else if (patchesReady())
  {
    Serial.println("No last used patch");
  }
  capturePatch(lastUsedSaved);
  lastUsedPending = lastUsedSaved;
}

// Freeverb's comb filters ring louder as room size (feedback) goes up, and with several notes
// held they saturate inside the effect and crackle. Scale the send into the reverb by the combs'
// power gain so the level stays roughly constant across the room-size range.
constexpr float REVERB_SEND_GAIN = 1.0f;
constexpr float REVERB_MIN_ROOM = 0.05f;

float reverbCombFeedback(float room)
{
  // Mirrors AudioEffectFreeverb::roomsize().
  return (constrain(room, 0.0f, 1.0f) * 9175.04f + 22937.0f) / 32768.0f;
}

float reverbSendGain(float room)
{
  const float g = reverbCombFeedback(room);
  const float g0 = reverbCombFeedback(REVERB_MIN_ROOM);
  return REVERB_SEND_GAIN * sqrtf((1.0f - g * g) / (1.0f - g0 * g0));
}

AudioMixer4 *const oscMixes[] = {&oscMix1, &oscMix2, &oscMix3, &oscMix4, &oscMix5, &oscMix6};

// Osc 2 Tune in semitones, with hysteresis so a knob resting on a boundary doesn't flip between
// two pitches. The screen rounds plainly, so right at a boundary it can be one off.
int osc2Semitones(float value)
{
  static int current = 0;
  const float target = value * 2.0f * OSC2_TUNE_RANGE - OSC2_TUNE_RANGE;
  if (fabsf(target - current) > 0.6f)
  {
    current = osc2SemitonesFromParam(value);
  }
  return current;
}

void updateWaveshape(float morphParam)
{
  float preGain = 1.0f + (morphParam * 19.0f);
  for (int i = 0; i < TABLE_SIZE; i++)
  {
    float inputVal = ((float)i / (TABLE_SIZE - 1)) * 2.0f - 1.0f;
    float drivenInput = inputVal * preGain;
    float saturatedValue = tanh(drivenInput);
    activeTable[i] = saturatedValue / tanh(preGain);
  }
  waveshape1.shape(activeTable, TABLE_SIZE);
}

void setup()
{
  Serial.begin(115200);
  usbMIDI.begin();
  AudioMemory(120);

  Wire1.begin();
  scanI2C();

  buildWaveCombos();
  paramsBegin();
  patchesBegin();
  restoreLastUsed();

  if (encoder.begin(ENCODER_ADDR))
  {
    encoderReady = true;
    lastEncoderPosition = encoder.getEncoderPosition();
    encoder.pinMode(ENCODER_SWITCH_PIN, INPUT_PULLUP);
    Serial.println("Encoder initialized");
  }
  else
  {
    Serial.print("Encoder init failed at 0x");
    Serial.println(ENCODER_ADDR, HEX);
  }

  if (!screenBegin())
  {
    return;
  }
  screenShowControlsFor(PATCH_CONTROLS_MS);

  sgtl5000_1.enable();
  // The headphone amp sits at 0dB; the Volume param works through the DAC, which ramps smoothly.
  sgtl5000_1.volume(0.8f);
  sgtl5000_1.dacVolumeRamp();
  analogReadResolution(12);

  for (size_t i = 0; i < NUM_KEYS; i++)
  {
    pinMode(layout[i].pin, INPUT_PULLUP);
    keyToVoice[i] = -1;
  }

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    voices[i].active = false;
    voices[i].keyIndex = -1;
    voices[i].stamp = 0;

    oscillators[i]->amplitude(0.22f);
    oscillators[i]->frequencyModulation(LFO_PITCH_OCTAVES);
    detuneOscillators[i]->amplitude(0.24f); // matches the primary; Osc Mix balances them
    detuneOscillators[i]->frequencyModulation(LFO_PITCH_OCTAVES);

    envelopes[i]->attack(5.0f);
    envelopes[i]->decay(80.0f);
    envelopes[i]->sustain(0.65f);
    envelopes[i]->release(200.0f);
  }

  applyWaveCombo(waveComboIndex);

  for (int ch = 0; ch < 4; ++ch)
  {
    voiceMixA.gain(ch, 0.35f);
    voiceMixB.gain(ch, 0.35f);
    voiceMixMain.gain(ch, 0.80f);
  }


  updateWaveshape(0.0);

  constantOne.amplitude(1.0f);
  lfo.begin(WAVEFORM_SINE);
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    voiceFilters[i]->octaveControl(FILTER_ENV_OCTAVES);
  }

  amp1.gain(0.90f);
  reverbSend.gain(0.0f);
  freeverb1.roomsize(REVERB_MIN_ROOM);
  freeverb1.damping(0.25f);
}

void loop()
{
  pollSerialCommands();

  float controls[NUM_CONTROLS];
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    controls[i] = readPotNorm(controlDefs[i].pin);
    sendMidiCCIfChanged(controlDefs[i].midiCC, controls[i]);
  }

  const ButtonEvent button = pollEncoderButton();
  const int32_t encoderDelta = pollEncoder();
  const int changedControl = updateChangedControls(controls);
  const bool toggleScreen = updateMenu(button, encoderDelta, changedControl);

  // Outside assign mode the encoder cycles the wave combo.
  bool waveChanged = false;
  if (menuState == MenuState::Idle && encoderDelta != 0)
  {
    waveComboIndex = wrapIndex(waveComboIndex + encoderDelta, NUM_WAVE_COMBOS);
    applyWaveCombo(waveComboIndex);
    waveChanged = true;
  }

  // The first pass only records where the knobs are, so pickup has a real previous reading.
  static bool controlsRead = false;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (controlsRead && controlDrivesParam(i))
    {
      updateParamFromControl(i, controls[i]);
    }
    controlLastReading[i] = controls[i];
  }
  controlsRead = true;
  updateLastUsed();

  // The LFO. Cutoff, the pitches and Amplitude take the audio LFO through their mod inputs; Osc
  // Mix and Resonance are nudged here from a software phase at the same rate. The two aren't
  // phase-locked (the audio LFO can't be reset without a jump, which clicks), so they only share
  // a rate. The sound uses a copy of the values with the nudges, while the knobs, screen and
  // patches keep the unmodulated ones.
  static float lfoPhase = 0.0f;
  static uint32_t lastLfoMicros = 0;
  const uint32_t nowMicros = micros();
  const float lfoHz = lfoHzFromParam(paramValues[PARAM_LFO_RATE]);
  if (lfoHz > 0.0f)
  {
    lfoPhase = fmodf(lfoPhase + 2.0f * PI * lfoHz * (nowMicros - lastLfoMicros) * 1e-6f, 2.0f * PI);
    lfo.frequency(lfoHz);
    lfo.amplitude(1.0f);
  }
  else
  {
    lfoPhase = 0.0f;
    lfo.amplitude(0.0f);
  }
  lastLfoMicros = nowMicros;

  // Both targets on one destination add up.
  float lfoDepth[NUM_LFO_DESTS] = {};
  for (int i = 0; i < NUM_LFO_TARGETS; ++i)
  {
    lfoDepth[lfoTargets[i]] += lfoDepthFromParam(paramValues[PARAM_LFO_AMOUNT]);
  }

  lfoToOsc1.gain(lfoDepth[LFO_DEST_PITCH]);
  lfoToOsc2.gain(lfoDepth[LFO_DEST_PITCH] + lfoDepth[LFO_DEST_OSC2_PITCH]);
  const float tremoloDepth = min(lfoDepth[LFO_DEST_AMPLITUDE], 1.0f);
  tremoloMod.gain(0, 1.0f - 0.5f * tremoloDepth);
  tremoloMod.gain(1, 0.5f * tremoloDepth);

  float soundValues[NUM_PARAMS];
  memcpy(soundValues, paramValues, sizeof(soundValues));
  const float lfoValue = (lfoHz > 0.0f) ? sinf(lfoPhase) : 0.0f;
  soundValues[PARAM_OSC_MIX] = constrain(soundValues[PARAM_OSC_MIX] + 0.5f * lfoDepth[LFO_DEST_OSC_MIX] * lfoValue, 0.0f, 1.0f);
  soundValues[PARAM_RESONANCE] =
      constrain(soundValues[PARAM_RESONANCE] + 0.5f * lfoDepth[LFO_DEST_RESONANCE] * lfoValue, 0.0f, 1.0f);

  float cutoff = cutoffHzFromParam(soundValues[PARAM_CUTOFF]);
  float resonance = resonanceFromParam(soundValues[PARAM_RESONANCE]);
  float reverbMix = reverbMixFromParam(soundValues[PARAM_REVERB]);
  float room = REVERB_MIN_ROOM + (reverbMix * 0.90f);
  float octaveShift = octaveShiftFromSlider(soundValues[PARAM_OCTAVE]);
  float osc2Ratio = powf(2.0f, osc2Semitones(soundValues[PARAM_OSC2_TUNE]) / 12.0f) *
                    detuneRatioFromParam(soundValues[PARAM_DETUNE]);

  const float osc2Level = osc2LevelFromParam(soundValues[PARAM_OSC_MIX]);
  for (AudioMixer4 *mix : oscMixes)
  {
    mix->gain(0, 1.0f - osc2Level);
    mix->gain(1, osc2Level);
  }

  // The filters' control input spans FILTER_ENV_OCTAVES, so scale each source's octaves into it.
  const float filterEnvGain = filterEnvOctavesFromParam(soundValues[PARAM_FILTER_ENV_AMOUNT]) / FILTER_ENV_OCTAVES;
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    voiceFilters[i]->frequency(cutoff);
    voiceFilters[i]->resonance(resonance);
    filterMods[i]->gain(0, filterEnvGain);
    filterMods[i]->gain(1, lfoDepth[LFO_DEST_CUTOFF] * LFO_CUTOFF_OCTAVES / FILTER_ENV_OCTAVES);
  }
  freeverb1.roomsize(room);
  reverbSend.gain(reverbMix > 0.0f ? reverbSendGain(room) : 0.0f);
  outMix.gain(0, 1.0f - (0.5f * reverbMix));
  outMix.gain(1, reverbMix);

  // Each call is a few I2C transfers, so ignore single-step jitter from the knob.
  static int lastVolumeStep = -1;
  const int volumeStep = dacVolumeStepFromParam(soundValues[PARAM_VOLUME]);
  if (lastVolumeStep < 0 || abs(volumeStep - lastVolumeStep) >= 2 || (volumeStep == 0) != (lastVolumeStep == 0))
  {
    lastVolumeStep = volumeStep;
    sgtl5000_1.dacVolume(static_cast<float>(volumeStep) / DAC_VOLUME_MAX_STEP);
  }

  float attackMs = attackMsFromParam(soundValues[PARAM_ATTACK]);
  float decayMs = decayMsFromParam(soundValues[PARAM_DECAY]);
  float sustainLevel = sustainLevelFromParam(soundValues[PARAM_SUSTAIN]);
  float releaseMs = releaseMsFromParam(soundValues[PARAM_RELEASE]);
  float filterAttackMs = attackMsFromParam(soundValues[PARAM_FILTER_ATTACK]);
  float filterDecayMs = decayMsFromParam(soundValues[PARAM_FILTER_DECAY]);
  float filterSustainLevel = filterSustainLevelFromParam(soundValues[PARAM_FILTER_SUSTAIN]);
  float filterReleaseMs = releaseMsFromParam(soundValues[PARAM_FILTER_RELEASE]);

  const WaveCombo &combo = waveCombos[waveComboIndex];
  const WaveReadout wave = {waveShapes[combo.primary].name, waveShapes[combo.primary].type,
                            waveShapes[combo.detune].name, waveShapes[combo.detune].type};
  const int hint = pickupHint(changedControl, changedControl >= 0 ? controls[changedControl] : 0.0f);
  screenUpdate(toggleScreen, waveChanged ? SCREEN_CONTROL_WAVE : changedControl, hint, wave, menuReadout());

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    envelopes[i]->attack(attackMs);
    envelopes[i]->decay(decayMs);
    envelopes[i]->sustain(sustainLevel);
    envelopes[i]->release(releaseMs);
    filterEnvelopes[i]->attack(filterAttackMs);
    filterEnvelopes[i]->decay(filterDecayMs);
    filterEnvelopes[i]->sustain(filterSustainLevel);
    filterEnvelopes[i]->release(filterReleaseMs);

    if (voices[i].active && voices[i].keyIndex >= 0)
    {
      const float freq = layout[voices[i].keyIndex].frequency * powf(2.0f, octaveShift);
      oscillators[i]->frequency(freq);
      detuneOscillators[i]->frequency(freq * osc2Ratio);
    }
  }

  bool keyDown[NUM_KEYS] = {};
  for (size_t k = 0; k < NUM_KEYS; ++k)
  {
    keyDown[k] = (digitalRead(layout[k].pin) == LOW);

    if (keyDown[k] && !prevKeyDown[k])
    {
      int voiceIndex = allocateVoice();
      startVoice(voiceIndex, static_cast<int>(k), octaveShift, osc2Ratio);
      sendMidiNote(static_cast<int>(k), true);
    }

    if (!keyDown[k] && prevKeyDown[k])
    {
      releaseVoiceForKey(static_cast<int>(k));
      sendMidiNote(static_cast<int>(k), false);
    }

    prevKeyDown[k] = keyDown[k];
  }

  delay(2);
}