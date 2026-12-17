#include "menu.h"

#include <Audio.h>

#include "defaults.h"
#include "looper.h"
#include "params.h"
#include "patch.h"
#include "synth.h"

enum class MenuState
{
  Idle,         // at a stop that only switches the screen: the face, layout or values
  Title,        // at a page's stop, showing its name until a tap opens it
  Stats,        // at the Stats stop: CPU and memory, kept up to date
  Holding,      // button down, waiting for a knob to move, the encoder to turn, or a release
  ChangingWave, // button down and encoder turned: stepping the oscillators' shapes until release
  KeyCommand,   // button down and a key pressed: the keys are loop commands until release
  List,         // a list screen: turn to choose, tap to act
  Message,      // a result, briefly, then back to the face
};

constexpr uint32_t MENU_HOLD_MS = 300;      // a press longer than this is a hold, not a tap
constexpr uint32_t MENU_HOLD_HELP_MS = 1000; // a hold this long shows what it can do
constexpr uint32_t MENU_TIMEOUT_MS = 30000; // menus close after this long without input
constexpr uint32_t MENU_TITLE_TIMEOUT_MS = 5000; // a page's title, which a stray turn can reach
constexpr uint32_t MENU_MESSAGE_MS = 1000;
constexpr uint32_t MENU_SUMMARY_MS = 2000; // a message with more to read
constexpr uint32_t MENU_LONG_PRESS_MS = 600; // holding this long on a list item is a long press

MenuState menuState = MenuState::Idle;
int menuStop = 0; // where turning has got to around the stops (see menuStops), 0 the face
bool holdHelpShown = false; // whether Holding has gone on long enough to show its help
uint32_t menuChangedMs = 0; // when the button went down (Holding), or the last input
uint32_t menuRevision = 0;  // bumped whenever what the menu shows changes, so the screen redraws

void setMenuState(MenuState state)
{
  menuState = state;
  menuChangedMs = millis();
  ++menuRevision;
}

static int wrapIndex(int index, int count)
{
  return (index % count + count) % count;
}

// --- List screens ---
// Each screen is a list of labelled items with a value apiece, and a function to call with the
// selected item's value when it's tapped. Headings divide the list and can't be selected.

constexpr int MAX_LIST_ITEMS = NUM_PATCH_SLOTS + 2;
constexpr int LIST_BACK = -1; // the value of Back, Cancel and headings

const char *listTitle = nullptr;
const char *listLabels[MAX_LIST_ITEMS];
bool listHeadings[MAX_LIST_ITEMS];
int listValues[MAX_LIST_ITEMS];
int listCount = 0;
int listSelected = 0;
uint32_t listTimeoutMs = MENU_TIMEOUT_MS; // closes to the face after this long without input
void (*listOnTap)(int value) = nullptr;
void (*listOnLongPress)(int value) = nullptr; // optional; fires as soon as the press is long enough
void (*listOnTurn)(int32_t steps) = nullptr;  // optional; takes the turns instead of the selection

bool listButtonDown = false;
uint32_t listPressedMs = 0;

// While assigning, the knob being assigned. It's held back from its param, and needs pickup once
// the menu closes.
int listHeldControl = -1;
// The next release doesn't count as a tap: while assigning, the one that ends the picking hold;
// after a long press, the one that ends it.
bool listIgnoreRelease = false;

void beginList(const char *title, void (*onTap)(int value))
{
  listTitle = title;
  listOnTap = onTap;
  listCount = 0;
  listSelected = 0;
  listTimeoutMs = MENU_TIMEOUT_MS;
  listOnLongPress = nullptr;
  listOnTurn = nullptr;
  listHeldControl = -1;
  listIgnoreRelease = false;
}

// Returns the item's index, for selecting it.
int addListItem(const char *label, int value, bool heading = false)
{
  listLabels[listCount] = label;
  listValues[listCount] = value;
  listHeadings[listCount] = heading;
  return listCount++;
}

void showList()
{
  setMenuState(MenuState::List);
}

// Steps over headings and stops at the ends of the list.
void moveListSelection(int32_t steps)
{
  const int direction = steps > 0 ? 1 : -1;
  for (int32_t n = abs(steps); n > 0; --n)
  {
    int next = listSelected + direction;
    while (next >= 0 && next < listCount && listHeadings[next])
    {
      next += direction;
    }
    if (next < 0 || next >= listCount)
    {
      break;
    }
    listSelected = next;
  }
  menuChangedMs = millis();
  ++menuRevision;
}

char messageTitle[16];
char messageLine[24];
uint8_t messageLineSize = 1; // see MenuReadout's line1Size
uint32_t messageMs = MENU_MESSAGE_MS;

// A message can be a summary instead; see MenuReadout.
bool messageIsSummary = false;
char summaryTop[24];
char summaryLabel[12];
char summaryLeft[8];
char summaryRight[8];

void showMessage(const char *title, const char *line)
{
  strlcpy(messageTitle, title, sizeof(messageTitle));
  strlcpy(messageLine, line, sizeof(messageLine));
  messageLineSize = 1;
  messageMs = MENU_MESSAGE_MS;
  messageIsSummary = false;
  setMenuState(MenuState::Message);
}

// Shows the summary as it's set in summaryTop and the rest.
void showSummary(uint32_t ms)
{
  messageMs = ms;
  messageIsSummary = true;
  setMenuState(MenuState::Message);
}

// After assigning, the knob being assigned picks up its new param.
void releaseHeldControl()
{
  if (listHeldControl >= 0)
  {
    controlNeedsPickup(listHeldControl);
    listHeldControl = -1;
  }
}

void closeMenu()
{
  releaseHeldControl();
  menuStop = 0;
  setMenuState(MenuState::Idle);
  screenShowFace();
}

// Back to the stop the menu was opened from; defined with the stops.
void returnToStop();

// --- Assigning a knob ---

void onAssignTap(int param)
{
  controlParam[listHeldControl] = param;
  returnToStop();
}

// Every param the knob can take (any but the volume knob's), under section headings, opening on
// its current param.
void showAssignList(int control)
{
  beginList(nullptr, onAssignTap);
  listHeldControl = control;
  listIgnoreRelease = true;
  int lastSection = -1;
  for (int param = 0; param < NUM_PARAMS; ++param)
  {
    if (param == VOLUME_KNOB_PARAM)
    {
      continue;
    }
    if (paramDefs[param].section != lastSection)
    {
      lastSection = paramDefs[param].section;
      addListItem(sectionNames[lastSection], LIST_BACK, true);
    }
    const int item = addListItem(paramDefs[param].name, param);
    if (param == controlParam[control])
    {
      listSelected = item;
    }
  }
  showList();
}

// --- Sliders and Knobs pages ---
// Each puts one of knobSets on its side, the sliders or the pots, in one go, then shows the layout.

constexpr int NUM_KNOB_SETS = sizeof(knobSets) / sizeof(knobSets[0]);
constexpr int KNOB_SET_SIZE = NUM_CONTROLS / 2;

int knobSetFirstControl = 0; // the side the open page sets: 0 the sliders, KNOB_SET_SIZE the pots

// Knobs on the other side keep their params, even ones the set has too.
void applyKnobSet(int set, int firstControl)
{
  for (int i = 0; i < KNOB_SET_SIZE; ++i)
  {
    const int control = firstControl + i;
    controlParam[control] = knobSets[set].params[i];
    controlNeedsPickup(control);
  }
}

// The set after the one the side has now, or the first if it has none of them.
int nextKnobSet(int firstControl)
{
  for (int set = 0; set < NUM_KNOB_SETS; ++set)
  {
    if (memcmp(knobSets[set].params, &controlParam[firstControl], sizeof(knobSets[set].params)) == 0)
    {
      return (set + 1) % NUM_KNOB_SETS;
    }
  }
  return 0;
}

void onKnobSetTap(int set)
{
  if (set == LIST_BACK)
  {
    returnToStop();
    return;
  }
  applyKnobSet(set, knobSetFirstControl);
  closeMenu();
  screenShowLayoutFor(PATCH_LAYOUT_MS);
}

// Every set, then Back.
void showKnobSets(const char *title, int firstControl)
{
  knobSetFirstControl = firstControl;
  beginList(title, onKnobSetTap);
  for (int set = 0; set < NUM_KNOB_SETS; ++set)
  {
    addListItem(knobSets[set].name, set);
  }
  addListItem("Back", LIST_BACK);
  showList();
}

void openSlidersPage()
{
  showKnobSets("Sliders", 0);
}

void openKnobsPage()
{
  showKnobSets("Knobs", KNOB_SET_SIZE);
}

// --- Patches page ---
// Default, then every slot, saved ones marked. Tapping Default or a saved slot loads its sound,
// then offers its knob layout too; tapping an empty one saves the current sound there, and a long
// press on a saved one offers to overwrite it.

constexpr int DEFAULT_PATCH = 0; // its list value: slot 0 isn't a slot

bool patchSlotSaved[NUM_PATCH_SLOTS + 1];
int currentPatchSlot = 0; // the last slot loaded or saved, 0 for none

void showPatches();

enum LayoutChoice
{
  LAYOUT_KEEP,
  LAYOUT_LOAD,
};

int loadedLayout[NUM_CONTROLS]; // the knob layout of the patch just loaded, until it's chosen

void onLayoutTap(int choice)
{
  closeMenu();
  if (choice == LAYOUT_LOAD)
  {
    memcpy(controlParam, loadedLayout, sizeof(controlParam));
    screenShowLayoutFor(PATCH_LAYOUT_MS);
  }
}

// Whether to take the loaded patch's knob layout as well. Keeping the knobs as they are is the
// default, and what a timeout or a long press does.
void showLayoutChoice(int slot)
{
  static char title[12];
  if (slot == DEFAULT_PATCH)
  {
    strlcpy(title, "Default", sizeof(title));
  }
  else
  {
    snprintf(title, sizeof(title), "Loaded %02d", slot);
  }
  beginList(title, onLayoutTap);
  listTimeoutMs = MENU_TITLE_TIMEOUT_MS;
  addListItem("Keep knobs", LAYOUT_KEEP);
  addListItem("Load knobs", LAYOUT_LOAD);
  showList();
}

void loadPatchSlot(int slot)
{
  Patch patch;
  char name[16];
  char line[24];
  patchSlotName(name, sizeof(name), slot);
  snprintf(line, sizeof(line), "Slot %02d", slot);
  if (slot == DEFAULT_PATCH)
  {
    patchDefaults(patch);
    strlcpy(line, "Default", sizeof(line));
  }
  else if (!loadPatch(name, patch))
  {
    showMessage("Failed", line);
    return;
  }
  applyPatch(patch, false);
  currentPatchSlot = slot;
  if (memcmp(patch.controlParam, controlParam, sizeof(controlParam)) == 0)
  {
    showMessage("Loaded", line);
    return;
  }
  memcpy(loadedLayout, patch.controlParam, sizeof(loadedLayout));
  showLayoutChoice(slot);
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
    showMessage("Failed", line);
    return;
  }
  currentPatchSlot = slot;
  showMessage("Saved", line);
}

void onReplaceTap(int slot)
{
  if (slot == LIST_BACK)
  {
    showPatches();
  }
  else
  {
    savePatchSlot(slot);
  }
}

void showReplaceConfirm(int slot)
{
  static char replaceLabel[12];
  snprintf(replaceLabel, sizeof(replaceLabel), "Replace %02d", slot);
  beginList("Replace?", onReplaceTap);
  addListItem("Cancel", LIST_BACK);
  addListItem(replaceLabel, slot);
  showList();
}

void onPatchTap(int slot)
{
  if (slot == LIST_BACK)
  {
    returnToStop();
  }
  else if (slot == DEFAULT_PATCH || patchSlotSaved[slot])
  {
    loadPatchSlot(slot);
  }
  else
  {
    savePatchSlot(slot);
  }
}

// On a saved slot, offers to overwrite it; anywhere else, goes back to the face like any long press.
void onPatchLongPress(int slot)
{
  if (slot != LIST_BACK && patchSlotSaved[slot])
  {
    showReplaceConfirm(slot);
  }
  else
  {
    closeMenu();
  }
}

// Opens on the current patch's slot, or the first slot.
void showPatches()
{
  static char labels[NUM_PATCH_SLOTS + 1][12];
  listSavedSlots(patchSlotSaved);

  beginList("Patches", onPatchTap);
  listOnLongPress = onPatchLongPress;
  addListItem("Back", LIST_BACK);
  addListItem("Default", DEFAULT_PATCH);
  listSelected = 2;
  for (int slot = 1; slot <= NUM_PATCH_SLOTS; ++slot)
  {
    snprintf(labels[slot], sizeof(labels[slot]), patchSlotSaved[slot] ? "%02d saved" : "%02d", slot);
    const int item = addListItem(labels[slot], slot);
    if (slot == currentPatchSlot)
    {
      listSelected = item;
    }
  }
  showList();
}

void openPatchesPage()
{
  if (patchesReady())
  {
    showPatches();
  }
  else
  {
    showMessage("No SD", "card");
  }
}

// --- LFO page ---
// Both LFOs' targets, each LFO under its own heading. A target's list value is its LFO and slot
// together, lfo * NUM_LFO_TARGETS + slot.

char lfoPickTitle[16]; // "LFO 1 Target 2"
int lfoPickLfo = 0;
int lfoPickSlot = 0;

// The rate in five characters at most, for the LFO summary: "2Hz", "2.5Hz", "12Hz", ".05Hz".
void formatLfoSummaryRate(char *buf, size_t len, float hz)
{
  const int hundredths = static_cast<int>(lroundf(hz * 100.0f));
  const int tenths = static_cast<int>(lroundf(hz * 10.0f));
  if (hz <= 0.0f)
  {
    snprintf(buf, len, "OFF");
  }
  else if (hundredths < 100)
  {
    snprintf(buf, len, ".%02dHz", hundredths);
  }
  else if (tenths < 100 && tenths % 10 != 0)
  {
    snprintf(buf, len, "%d.%dHz", tenths / 10, tenths % 10);
  }
  else
  {
    snprintf(buf, len, "%dHz", static_cast<int>(lroundf(hz)));
  }
}

// Sets the target and closes the menu, with a summary of its LFO on the way out:
//    OSC2 PITCH
//    RESONANCE
//  ---- LFO1 ----
//    30%  | 2Hz
void onLfoPickTap(int dest)
{
  int *targets = lfoTargets[lfoPickLfo];
  targets[lfoPickSlot] = dest;

  // A line per target, leaving out None and a repeat.
  summaryTop[0] = '\0';
  for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
  {
    const int target = targets[slot];
    if (target == LFO_DEST_NONE || (slot > 0 && target == targets[0]))
    {
      continue;
    }
    if (summaryTop[0])
    {
      strlcat(summaryTop, "\n", sizeof(summaryTop));
    }
    strlcat(summaryTop, lfoDestDefs[target].name, sizeof(summaryTop));
  }
  if (!summaryTop[0])
  {
    strlcpy(summaryTop, "No target", sizeof(summaryTop));
  }
  for (char *c = summaryTop; *c; ++c)
  {
    *c = toupper(*c);
  }

  snprintf(summaryLabel, sizeof(summaryLabel), "LFO%d", lfoPickLfo + 1);
  snprintf(summaryLeft, sizeof(summaryLeft), "%d%%",
           static_cast<int>(lroundf(lfoDepthFromParam(paramValues[lfoAmountParams[lfoPickLfo]]) * 100.0f)));
  formatLfoSummaryRate(summaryRight, sizeof(summaryRight),
                       lfoHzFromParam(paramValues[lfoRateParams[lfoPickLfo]]));
  showSummary(MENU_SUMMARY_MS);
}

// Every destination the LFO can go to, None first, opening on the target's current one.
void showLfoTargetPick(int target)
{
  lfoPickLfo = target / NUM_LFO_TARGETS;
  lfoPickSlot = target % NUM_LFO_TARGETS;
  snprintf(lfoPickTitle, sizeof(lfoPickTitle), "LFO %d Target %d", lfoPickLfo + 1, lfoPickSlot + 1);
  beginList(lfoPickTitle, onLfoPickTap);
  for (int dest = 0; dest < NUM_LFO_DESTS; ++dest)
  {
    if (!lfoCanTarget(lfoPickLfo, dest))
    {
      continue;
    }
    const int item = addListItem(lfoDestDefs[dest].name, dest);
    if (dest == lfoTargets[lfoPickLfo][lfoPickSlot])
    {
      listSelected = item;
    }
  }
  showList();
}

// The LFO page's items: each target is lfo * NUM_LFO_TARGETS + slot, and each LFO's wave comes
// after all the targets.
constexpr int LFO_SHAPE_ITEMS = NUM_LFOS * NUM_LFO_TARGETS;

void showLfoPage(int select);

void onLfoTargetTap(int item)
{
  if (item == LIST_BACK)
  {
    returnToStop();
  }
  else if (item >= LFO_SHAPE_ITEMS)
  {
    // The wave changes in place, a tap at a time.
    int &shape = lfoShapes[item - LFO_SHAPE_ITEMS];
    shape = (shape + 1) % NUM_LFO_SHAPES;
    showLfoPage(item);
  }
  else
  {
    showLfoTargetPick(item);
  }
}

// Each LFO's targets and wave under its own heading, then Back, opening on select.
void showLfoPage(int select)
{
  static char headings[NUM_LFOS][8];    // "LFO 1"
  static char shapeLabels[NUM_LFOS][12]; // "Wave Sine"
  beginList("LFO", onLfoTargetTap);
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    snprintf(headings[lfo], sizeof(headings[lfo]), "LFO %d", lfo + 1);
    addListItem(headings[lfo], LIST_BACK, true);
    for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
    {
      const int value = lfo * NUM_LFO_TARGETS + slot;
      const int item = addListItem(lfoDestDefs[lfoTargets[lfo][slot]].name, value);
      if (value == select)
      {
        listSelected = item;
      }
    }
    snprintf(shapeLabels[lfo], sizeof(shapeLabels[lfo]), "Wave %s", lfoShapeDefs[lfoShapes[lfo]].name);
    const int item = addListItem(shapeLabels[lfo], LFO_SHAPE_ITEMS + lfo);
    if (LFO_SHAPE_ITEMS + lfo == select)
    {
      listSelected = item;
    }
  }
  addListItem("Back", LIST_BACK);
  showList();
}

void openLfoPage()
{
  showLfoPage(0);
}

// --- Settings page ---
// The instrument's own settings, as opposed to the sound's. Tapping one changes it in place.

enum Setting
{
  SETTING_LED,
  SETTING_BPM,
  SETTING_MONO,
  SETTING_VELOCITY,
  SETTING_CLICK,
  SETTING_CLOCK,
  SETTING_DRIVE_TYPE,
};

const char *const ledModeNames[NUM_LED_MODES] = {"Off", "LFO", "Beat"};

// Ten characters at most each, to fit the big text.
char ledLabel[12];       // "LED Beat"
char bpmLabel[12];       // "BPM 120", or "BPM [120]" while it's being set
char monoLabel[12];      // "Mono On"
char velocityLabel[12];  // "Vel Off"
char clickLabel[12];     // "Click On"
char clockLabel[12];     // "Clock Auto"
char driveTypeLabel[12]; // "Drive Soft"

// A tap on BPM starts setting it: turning changes it, and another tap finishes.
bool settingBpm = false;

void showSettings(int select);

void onBpmTurn(int32_t steps)
{
  bpm = constrain(bpm + static_cast<int>(steps), MIN_BPM, MAX_BPM);
  showSettings(SETTING_BPM);
}

void onSettingsTap(int setting)
{
  if (setting == LIST_BACK)
  {
    returnToStop();
    return;
  }
  if (setting == SETTING_LED)
  {
    ledMode = (ledMode + 1) % NUM_LED_MODES;
  }
  else if (setting == SETTING_BPM)
  {
    settingBpm = !settingBpm && !clockSynced(); // MIDI clock sets it
  }
  else if (setting == SETTING_MONO)
  {
    monoOut = !monoOut;
  }
  else if (setting == SETTING_VELOCITY)
  {
    velocityOn = !velocityOn;
  }
  else if (setting == SETTING_CLICK)
  {
    clickOn = !clickOn;
  }
  else if (setting == SETTING_CLOCK)
  {
    clockMode = (clockMode + 1) % NUM_CLOCK_MODES;
  }
  else if (setting == SETTING_DRIVE_TYPE)
  {
    driveType = (driveType + 1) % NUM_DRIVE_TYPES;
  }
  showSettings(setting);
}

// Each setting with its value, then Back, opening on select.
void showSettings(int select)
{
  beginList("Settings", onSettingsTap);
  listOnTurn = settingBpm ? onBpmTurn : nullptr;
  snprintf(ledLabel, sizeof(ledLabel), "LED %s", ledModeNames[ledMode]);
  if (clockSynced())
  {
    settingBpm = false;
    snprintf(bpmLabel, sizeof(bpmLabel), "BPM Ext");
  }
  else
  {
    snprintf(bpmLabel, sizeof(bpmLabel), settingBpm ? "BPM [%d]" : "BPM %d", bpm);
  }
  snprintf(monoLabel, sizeof(monoLabel), "Mono %s", monoOut ? "On" : "Off");
  snprintf(velocityLabel, sizeof(velocityLabel), "Vel %s", velocityOn ? "On" : "Off");
  snprintf(clickLabel, sizeof(clickLabel), "Click %s", clickOn ? "On" : "Off");
  snprintf(clockLabel, sizeof(clockLabel), "Clock %s", clockMode == CLOCK_INT ? "Int" : "Auto");
  snprintf(driveTypeLabel, sizeof(driveTypeLabel), "Drive %s", driveTypeDefs[driveType].name);
  const int items[] = {addListItem(ledLabel, SETTING_LED), addListItem(bpmLabel, SETTING_BPM),
                       addListItem(monoLabel, SETTING_MONO), addListItem(velocityLabel, SETTING_VELOCITY),
                       addListItem(clickLabel, SETTING_CLICK), addListItem(clockLabel, SETTING_CLOCK),
                       addListItem(driveTypeLabel, SETTING_DRIVE_TYPE)};
  listSelected = items[select];
  addListItem("Back", LIST_BACK);
  showList();
}

void openSettingsPage()
{
  settingBpm = false;
  showSettings(SETTING_LED);
}

// --- Stats page ---
// How hard the audio code is working, refreshed every MENU_STATS_MS. It stays up while knobs move
// and doesn't time out, so it can be watched while playing. A tap resets the peaks.

constexpr uint32_t MENU_STATS_MS = 500;
constexpr int NUM_STATS_LINES = 6;
char statsText[NUM_STATS_LINES][24];
const char *const statsLines[NUM_STATS_LINES] = {statsText[0], statsText[1], statsText[2],
                                                 statsText[3], statsText[4], statsText[5]};
uint32_t loopsCounted = 0;
uint32_t loopsPerSecond = 0;

// Counts loops, for the loop rate. Called every loop.
void countLoop()
{
  static uint32_t secondStartMs = 0;
  ++loopsCounted;
  if (millis() - secondStartMs >= 1000)
  {
    loopsPerSecond = loopsCounted;
    loopsCounted = 0;
    secondStartMs = millis();
  }
}

void refreshStats()
{
  const SynthCpu cpu = synthCpu();
  snprintf(statsText[0], sizeof(statsText[0]), "CPU %.1f%% peak %.1f%%", AudioProcessorUsage(),
           AudioProcessorUsageMax());
  snprintf(statsText[1], sizeof(statsText[1]), "Voices %.1f", cpu.voices);
  snprintf(statsText[2], sizeof(statsText[2]), "Reverb %.1f Delay %.1f", cpu.reverb, cpu.delay);
  snprintf(statsText[3], sizeof(statsText[3]), "Mem %d pk %d of %d", AudioMemoryUsage(), AudioMemoryUsageMax(),
           AUDIO_MEMORY_BLOCKS);
  snprintf(statsText[4], sizeof(statsText[4]), "Loop %lu/s", static_cast<unsigned long>(loopsPerSecond));
  snprintf(statsText[5], sizeof(statsText[5]), "Tap: reset peaks");
  ++menuRevision;
}

void openStatsPage()
{
  refreshStats();
  setMenuState(MenuState::Stats);
}

// --- Stops ---
// Turning the encoder steps around these, from the face back to the face. A stop with a name shows
// it as a title, and a tap opens its page; one with only a page opens it as soon as it's reached;
// the rest just switch the screen.

struct MenuStop
{
  const char *name;
  void (*open)();
  ScreenMode screen;
};

const MenuStop menuStops[] = {
    {nullptr, nullptr, ScreenMode::Scope},
    {nullptr, nullptr, ScreenMode::Layout},
    {"LFO", openLfoPage, ScreenMode::Scope},
    {"Sliders", openSlidersPage, ScreenMode::Scope},
    {"Knobs", openKnobsPage, ScreenMode::Scope},
    {"Patches", openPatchesPage, ScreenMode::Scope},
    {"Settings", openSettingsPage, ScreenMode::Scope},
    {nullptr, nullptr, ScreenMode::Controls},
    {nullptr, openStatsPage, ScreenMode::Scope},
};

constexpr int NUM_MENU_STOPS = sizeof(menuStops) / sizeof(menuStops[0]);

void goToStop(int stop)
{
  menuStop = wrapIndex(stop, NUM_MENU_STOPS);
  const MenuStop &target = menuStops[menuStop];
  if (target.name)
  {
    setMenuState(MenuState::Title);
  }
  else if (target.open)
  {
    target.open();
  }
  else
  {
    setMenuState(MenuState::Idle);
    screenSetMode(target.screen);
  }
}

void returnToStop()
{
  releaseHeldControl();
  goToStop(menuStop);
}

// A short press: opens a titled page, resets the peaks on Stats, and otherwise stays put (which
// also cuts short the timed layout).
void tapStop()
{
  const MenuStop &stop = menuStops[menuStop];
  if (stop.name)
  {
    stop.open();
    return;
  }
  if (stop.open == openStatsPage)
  {
    AudioProcessorUsageMaxReset();
    AudioMemoryUsageMaxReset();
  }
  goToStop(menuStop);
}

// --- Input ---

void updateMenu(const ControlsInput &input)
{
  countLoop();

  // Moving a knob leaves whatever menu is open for the face, where its value shows. While
  // assigning, the knob being assigned doesn't count: it's held back from its param.
  const bool menuOpen = menuState == MenuState::Title || menuState == MenuState::List ||
                        menuState == MenuState::Message;
  if (menuOpen && input.changedControl != SCREEN_CONTROL_NONE && input.changedControl != listHeldControl)
  {
    closeMenu();
    return;
  }

  const bool tapped = (input.button == ButtonEvent::Released);
  switch (menuState)
  {
  case MenuState::Idle:
  case MenuState::Title:
  case MenuState::Stats:
    if (input.button == ButtonEvent::Pressed)
    {
      holdHelpShown = false;
      setMenuState(MenuState::Holding);
    }
    else if (input.encoderDelta != 0)
    {
      goToStop(menuStop + input.encoderDelta);
    }
    else if (menuState == MenuState::Title && millis() - menuChangedMs >= MENU_TITLE_TIMEOUT_MS)
    {
      closeMenu();
    }
    else if (menuState == MenuState::Stats)
    {
      static uint32_t refreshedMs = 0;
      if (millis() - refreshedMs >= MENU_STATS_MS)
      {
        refreshStats();
        refreshedMs = millis();
      }
    }
    return;

  case MenuState::Holding:
    if (input.changedControl != SCREEN_CONTROL_NONE)
    {
      showAssignList(input.changedControl);
    }
    else if (input.encoderDelta != 0)
    {
      setMenuState(MenuState::ChangingWave);
    }
    else if (tapped)
    {
      // A long hold with nothing else goes back to the face.
      if (millis() - menuChangedMs < MENU_HOLD_MS)
      {
        tapStop();
      }
      else
      {
        closeMenu();
      }
    }
    else if (!holdHelpShown && millis() - menuChangedMs >= MENU_HOLD_HELP_MS)
    {
      holdHelpShown = true;
      ++menuRevision;
    }
    return;

  case MenuState::ChangingWave:
    // main.cpp steps the shapes; the release ends it without counting as a tap.
    if (tapped)
    {
      goToStop(menuStop);
    }
    return;

  case MenuState::KeyCommand:
    // The release ends it without counting as a tap, and leaves what the last key did showing.
    if (tapped)
    {
      messageMs = MENU_MESSAGE_MS;
      messageIsSummary = false;
      setMenuState(MenuState::Message);
    }
    return;

  case MenuState::List:
    if (input.encoderDelta != 0 && listOnTurn)
    {
      menuChangedMs = millis();
      listOnTurn(input.encoderDelta);
    }
    else if (input.encoderDelta != 0)
    {
      moveListSelection(input.encoderDelta);
    }

    if (input.button == ButtonEvent::Pressed)
    {
      listButtonDown = true;
      listPressedMs = millis();
    }
    else if (tapped)
    {
      listButtonDown = false;
    }

    if (tapped && !listIgnoreRelease)
    {
      listOnTap(listValues[listSelected]);
    }
    else if (input.button != ButtonEvent::None)
    {
      listIgnoreRelease = listIgnoreRelease && !tapped;
      menuChangedMs = millis();
    }
    else if (listButtonDown && !listIgnoreRelease && millis() - listPressedMs >= MENU_LONG_PRESS_MS)
    {
      // Acts while still held; the release that follows is ignored, by whatever list the long
      // press opened (so this comes after the call, since opening a list resets the flag). Without
      // a long press of its own, a list goes back to the face, where Idle ignores the release.
      if (listOnLongPress)
      {
        listOnLongPress(listValues[listSelected]);
        listIgnoreRelease = true;
      }
      else
      {
        closeMenu();
      }
    }
    else if (millis() - menuChangedMs >= listTimeoutMs)
    {
      closeMenu();
    }
    return;

  case MenuState::Message:
    if (millis() - menuChangedMs >= messageMs)
    {
      closeMenu();
    }
    return;
  }
}

bool menuEncoderChangesWave()
{
  return menuState == MenuState::ChangingWave;
}

bool menuTakesKeys()
{
  return menuState == MenuState::Holding || menuState == MenuState::KeyCommand;
}

static bool isWhiteKey(int note)
{
  const int pitchClass = note % 12;
  return pitchClass != 1 && pitchClass != 3 && pitchClass != 6 && pitchClass != 8 && pitchClass != 10;
}

// The white keys after the bar choices.
constexpr int TEMPO_DOWN_KEY = NUM_LOOP_BAR_CHOICES;
constexpr int TEMPO_UP_KEY = NUM_LOOP_BAR_CHOICES + 1;
constexpr int LOOP_STOP_KEY = NUM_LOOP_BAR_CHOICES + 2;

// Counting the white keys from the left, 0 the first; -1 for a black key.
static int whiteKeyIndex(int note)
{
  int whiteKey = -1;
  for (int n = MIDI_FIRST_NOTE; n <= note && isWhiteKey(note); ++n)
  {
    if (isWhiteKey(n))
    {
      ++whiteKey;
    }
  }
  return whiteKey;
}

// The tempo key being held, as -1 for down or 1 for up, when it went down, and how far the ramp
// has got towards its next step.
int tempoDirection = 0;
uint32_t tempoPressedMs = 0;
uint32_t tempoLastMs = 0;
float tempoRampCarry = 0.0f;

// Puts the tempo in the message, and keeps a message showing it up while it changes.
void showTempo()
{
  strlcpy(messageTitle, clockSynced() ? "Ext tempo" : "Tempo", sizeof(messageTitle));
  snprintf(messageLine, sizeof(messageLine), "%d BPM", clockBpm());
  messageLineSize = 3;
  if (menuState == MenuState::Message)
  {
    menuChangedMs = millis();
  }
  ++menuRevision;
}

void menuKeyHeld(int note)
{
  const int whiteKey = whiteKeyIndex(note);
  const int direction = whiteKey == TEMPO_DOWN_KEY ? -1 : whiteKey == TEMPO_UP_KEY ? 1 : 0;
  if (direction == 0 || direction != tempoDirection || clockSynced())
  {
    return;
  }
  const uint32_t now = millis();
  const uint32_t heldMs = now - tempoPressedMs;
  if (heldMs > TEMPO_HOLD_DELAY_MS)
  {
    const float doublings = static_cast<float>(heldMs - TEMPO_HOLD_DELAY_MS) / TEMPO_RAMP_DOUBLING_MS;
    const float rate = min(TEMPO_RAMP_START_BPM_PER_S * powf(2.0f, doublings), TEMPO_RAMP_MAX_BPM_PER_S);
    tempoRampCarry += rate * (now - tempoLastMs) / 1000.0f;
    const int steps = static_cast<int>(tempoRampCarry);
    if (steps > 0)
    {
      tempoRampCarry -= steps;
      bpm = constrain(bpm + direction * steps, MIN_BPM, MAX_BPM);
      showTempo();
    }
  }
  tempoLastMs = now;
}

void menuKeyPressed(int note)
{
  const int whiteKey = whiteKeyIndex(note);
  messageLineSize = 1; // showTempo() and the set keys set it again

  if (whiteKey >= 0 && whiteKey < NUM_LOOP_BAR_CHOICES)
  {
    const int bars = loopBarChoices[whiteKey];
    looperCapture(bars);
    strlcpy(messageTitle, "Loop", sizeof(messageTitle));
    snprintf(messageLine, sizeof(messageLine), bars == 1 ? "%d bar" : "%d bars", bars);
  }
  else if (whiteKey == TEMPO_DOWN_KEY || whiteKey == TEMPO_UP_KEY)
  {
    tempoDirection = whiteKey == TEMPO_UP_KEY ? 1 : -1;
    tempoPressedMs = tempoLastMs = millis();
    tempoRampCarry = 0.0f;
    if (!clockSynced()) // MIDI clock sets it: the press only shows it
    {
      bpm = constrain(bpm + tempoDirection, MIN_BPM, MAX_BPM);
    }
    showTempo();
  }
  else if (whiteKey == LOOP_STOP_KEY)
  {
    looperStop();
    strlcpy(messageTitle, "Loop", sizeof(messageTitle));
    strlcpy(messageLine, "Stopped", sizeof(messageLine));
  }
  else if (note == CLICK_TOGGLE_NOTE)
  {
    clickOn = !clickOn;
    strlcpy(messageTitle, "Click", sizeof(messageTitle));
    strlcpy(messageLine, clickOn ? "On" : "Off", sizeof(messageLine));
  }
  else if (note == SLIDER_SET_NOTE || note == KNOB_SET_NOTE)
  {
    const bool sliders = note == SLIDER_SET_NOTE;
    const int firstControl = sliders ? 0 : KNOB_SET_SIZE;
    const int set = nextKnobSet(firstControl);
    applyKnobSet(set, firstControl);
    strlcpy(messageTitle, sliders ? "Sliders" : "Knobs", sizeof(messageTitle));
    strlcpy(messageLine, knobSets[set].name, sizeof(messageLine));
    messageLineSize = 2;
  }
  else if (note == LOOP_RESTART_NOTE)
  {
    looperRestart();
    strlcpy(messageTitle, "Loop", sizeof(messageTitle));
    strlcpy(messageLine, "From the top", sizeof(messageLine));
  }
  else if (menuState == MenuState::Holding)
  {
    return; // not a loop key, so the hold goes on as it was
  }
  setMenuState(MenuState::KeyCommand);
}

bool menuLetsControlDrive(int control)
{
  switch (menuState)
  {
  case MenuState::Holding:
    return false; // the first knob to move gets picked
  case MenuState::List:
    return control != listHeldControl;
  default:
    return true;
  }
}

constexpr int NUM_HOLD_HELP_LINES = 4;
const char *const holdHelpLines[NUM_HOLD_HELP_LINES] = {"Knob: assign it", "Turn: waveforms",
                                                        "Keys: loop, tempo", "Let go: face"};

// What the current stop shows: its title, Stats, or nothing over the screen.
void stopReadout(MenuReadout &readout)
{
  const MenuStop &stop = menuStops[menuStop];
  if (stop.name)
  {
    readout.active = true;
    readout.title = stop.name;
    readout.line1 = "tap: open";
  }
  else if (stop.open == openStatsPage)
  {
    readout.active = true;
    readout.title = "Stats";
    readout.lines = statsLines;
    readout.lineCount = NUM_STATS_LINES;
  }
}

MenuReadout menuReadout()
{
  MenuReadout readout = {};
  readout.revision = menuRevision;
  switch (menuState)
  {
  case MenuState::Idle:
  case MenuState::Title:
  case MenuState::Stats:
    stopReadout(readout);
    break;
  case MenuState::Holding:
    if (holdHelpShown)
    {
      readout.active = true;
      readout.title = "Hold";
      readout.lines = holdHelpLines;
      readout.lineCount = NUM_HOLD_HELP_LINES;
    }
    else
    {
      stopReadout(readout); // a tap, so far
    }
    break;
  case MenuState::ChangingWave:
    break; // the shapes show on the screen underneath
  case MenuState::KeyCommand:
    readout.active = true;
    readout.title = messageTitle;
    readout.line1 = messageLine;
    readout.line1Size = messageLineSize;
    break;
  case MenuState::List:
    readout.active = true;
    readout.title = listTitle;
    readout.items = listLabels;
    readout.headings = listHeadings;
    readout.itemCount = listCount;
    readout.selected = listSelected;
    break;
  case MenuState::Message:
    readout.active = true;
    if (messageIsSummary)
    {
      readout.summaryTop = summaryTop;
      readout.summaryLabel = summaryLabel;
      readout.summaryLeft = summaryLeft;
      readout.summaryRight = summaryRight;
    }
    else
    {
      readout.title = messageTitle;
      readout.line1 = messageLine;
    readout.line1Size = messageLineSize;
    }
    break;
  }
  return readout;
}
