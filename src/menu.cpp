#include "menu.h"

#include <Audio.h>

#include "params.h"
#include "patch.h"
#include "synth.h"

enum class MenuState
{
  Idle,
  Holding,      // button down, waiting for a knob to move, the encoder to turn, or a release
  ChoosingPage, // button down and encoder turned: choosing a page to open on release
  List,         // a list screen: turn to choose, tap to act
  Message,      // a result, briefly, then back to Idle
  Stats,        // CPU and memory, kept up to date until a tap
};

constexpr uint32_t MENU_HOLD_MS = 300;      // a press longer than this is a hold, not a tap
constexpr uint32_t MENU_TIMEOUT_MS = 30000; // menus close after this long without input
constexpr uint32_t MENU_MESSAGE_MS = 1000;
constexpr uint32_t MENU_SUMMARY_MS = 2000; // a message with more to read
constexpr uint32_t MENU_LONG_PRESS_MS = 600; // holding this long on a list item is a long press

MenuState menuState = MenuState::Idle;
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
void (*listOnTap)(int value) = nullptr;
void (*listOnLongPress)(int value) = nullptr; // optional; fires as soon as the press is long enough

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
  listOnLongPress = nullptr;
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

void closeMenu()
{
  if (listHeldControl >= 0)
  {
    controlNeedsPickup(listHeldControl);
    listHeldControl = -1;
  }
  setMenuState(MenuState::Idle);
}

// --- Assigning a knob ---

void onAssignTap(int param)
{
  controlParam[listHeldControl] = param;
  closeMenu();
}

// Every param the knob can take (not ones another knob drives), under section headings, opening
// on its current param.
void showAssignList(int control)
{
  beginList(nullptr, onAssignTap);
  listHeldControl = control;
  listIgnoreRelease = true;
  int lastSection = -1;
  for (int param = 0; param < NUM_PARAMS; ++param)
  {
    if (controlOwningParam(param, control) >= 0)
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

// --- Patches page ---
// Every slot, saved ones marked. Tapping a saved slot loads it, tapping an empty one saves the
// current sound there, and a long press on a saved one offers to overwrite it.

bool patchSlotSaved[NUM_PATCH_SLOTS + 1];
int currentPatchSlot = 0; // the last slot loaded or saved, 0 for none

void showPatches();

void loadPatchSlot(int slot)
{
  Patch patch;
  char name[16];
  char line[24];
  patchSlotName(name, sizeof(name), slot);
  snprintf(line, sizeof(line), "Slot %02d", slot);
  if (!loadPatch(name, patch))
  {
    showMessage("Failed", line);
    return;
  }
  applyPatch(patch);
  currentPatchSlot = slot;
  showMessage("Loaded", line);
  screenShowLayoutFor(MENU_MESSAGE_MS + PATCH_LAYOUT_MS);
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
    closeMenu();
  }
  else if (patchSlotSaved[slot])
  {
    loadPatchSlot(slot);
  }
  else
  {
    savePatchSlot(slot);
  }
}

// On a saved slot, offers to overwrite it; anywhere else, the same as a tap.
void onPatchLongPress(int slot)
{
  if (slot != LIST_BACK && patchSlotSaved[slot])
  {
    showReplaceConfirm(slot);
  }
  else
  {
    onPatchTap(slot);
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
  listSelected = 1;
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

// Every destination, None first, opening on the target's current one.
void showLfoTargetPick(int target)
{
  lfoPickLfo = target / NUM_LFO_TARGETS;
  lfoPickSlot = target % NUM_LFO_TARGETS;
  snprintf(lfoPickTitle, sizeof(lfoPickTitle), "LFO %d Target %d", lfoPickLfo + 1, lfoPickSlot + 1);
  beginList(lfoPickTitle, onLfoPickTap);
  for (int dest = 0; dest < NUM_LFO_DESTS; ++dest)
  {
    const int item = addListItem(lfoDestDefs[dest].name, dest);
    if (dest == lfoTargets[lfoPickLfo][lfoPickSlot])
    {
      listSelected = item;
    }
  }
  showList();
}

void onLfoTargetTap(int target)
{
  if (target == LIST_BACK)
  {
    closeMenu();
  }
  else
  {
    showLfoTargetPick(target);
  }
}

// Each LFO's targets under its own heading, then Back, opening on the first.
void openLfoPage()
{
  static char headings[NUM_LFOS][8]; // "LFO 1"
  beginList("LFO", onLfoTargetTap);
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    snprintf(headings[lfo], sizeof(headings[lfo]), "LFO %d", lfo + 1);
    addListItem(headings[lfo], LIST_BACK, true);
    for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
    {
      const int item = addListItem(lfoDestDefs[lfoTargets[lfo][slot]].name, lfo * NUM_LFO_TARGETS + slot);
      if (lfo == 0 && slot == 0)
      {
        listSelected = item;
      }
    }
  }
  addListItem("Back", LIST_BACK);
  showList();
}

// --- Settings page ---
// The instrument's own settings, as opposed to the sound's. Tapping one changes it in place.

enum Setting
{
  SETTING_LFO_LED,
};

char lfoLedLabel[12]; // "LED On", ten characters at most to fit the big text

void showSettings(int select);

void onSettingsTap(int setting)
{
  if (setting == LIST_BACK)
  {
    closeMenu();
    return;
  }
  if (setting == SETTING_LFO_LED)
  {
    lfoLedEnabled = !lfoLedEnabled;
  }
  showSettings(setting);
}

// Each setting with its value, then Back, opening on select.
void showSettings(int select)
{
  beginList("Settings", onSettingsTap);
  snprintf(lfoLedLabel, sizeof(lfoLedLabel), "LED %s", lfoLedEnabled ? "On" : "Off");
  const int item = addListItem(lfoLedLabel, SETTING_LFO_LED);
  if (select == SETTING_LFO_LED)
  {
    listSelected = item;
  }
  addListItem("Back", LIST_BACK);
  showList();
}

void openSettingsPage()
{
  showSettings(SETTING_LFO_LED);
}

// --- Stats page ---
// How hard the audio code is working, refreshed every MENU_STATS_MS. It stays up while knobs move
// and doesn't time out, so it can be watched while playing. Turning the encoder resets the peaks.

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
  snprintf(statsText[5], sizeof(statsText[5]), "Turn: reset peaks");
  ++menuRevision;
}

void openStatsPage()
{
  refreshStats();
  setMenuState(MenuState::Stats);
}

// --- Pages ---

struct MenuPage
{
  const char *name;
  void (*open)();
};

const MenuPage menuPages[] = {
    {"LFO", openLfoPage},
    {"Patches", openPatchesPage},
    {"Settings", openSettingsPage},
    {"Stats", openStatsPage},
};

constexpr int NUM_MENU_PAGES = sizeof(menuPages) / sizeof(menuPages[0]);
int menuPage = 0;

// --- Input ---

bool updateMenu(const ControlsInput &input)
{
  countLoop();

  // Moving a knob leaves whatever menu is open, so its value shows on the screen underneath.
  // While assigning, the knob being assigned doesn't count: it's held back from its param.
  const bool menuOpen = menuState == MenuState::ChoosingPage || menuState == MenuState::List ||
                        menuState == MenuState::Message;
  if (menuOpen && input.changedControl != SCREEN_CONTROL_NONE && input.changedControl != listHeldControl)
  {
    closeMenu();
    return false;
  }

  const bool tapped = (input.button == ButtonEvent::Released);
  switch (menuState)
  {
  case MenuState::Idle:
    if (input.button == ButtonEvent::Pressed)
    {
      setMenuState(MenuState::Holding);
    }
    return false;

  case MenuState::Holding:
    if (input.changedControl != SCREEN_CONTROL_NONE)
    {
      showAssignList(input.changedControl);
    }
    else if (input.encoderDelta != 0)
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
    if (input.encoderDelta != 0)
    {
      menuPage = wrapIndex(menuPage + input.encoderDelta, NUM_MENU_PAGES);
      ++menuRevision;
    }
    if (tapped)
    {
      menuPages[menuPage].open();
    }
    return false;

  case MenuState::List:
    if (input.encoderDelta != 0)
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
    else if (listButtonDown && listOnLongPress && !listIgnoreRelease &&
             millis() - listPressedMs >= MENU_LONG_PRESS_MS)
    {
      // Acts while still held; the release that follows is ignored, by whatever list the long
      // press opened (so this comes after the call, since opening a list resets the flag).
      listOnLongPress(listValues[listSelected]);
      listIgnoreRelease = true;
    }
    else if (millis() - menuChangedMs >= MENU_TIMEOUT_MS)
    {
      closeMenu();
    }
    return false;

  case MenuState::Message:
    if (millis() - menuChangedMs >= messageMs)
    {
      closeMenu();
    }
    return false;

  case MenuState::Stats:
    if (tapped)
    {
      closeMenu();
    }
    else
    {
      if (input.encoderDelta != 0)
      {
        AudioProcessorUsageMaxReset();
        AudioMemoryUsageMaxReset();
      }
      static uint32_t refreshedMs = 0;
      if (input.encoderDelta != 0 || millis() - refreshedMs >= MENU_STATS_MS)
      {
        refreshStats();
        refreshedMs = millis();
      }
    }
    return false;
  }
  return false;
}

bool menuIsOpen()
{
  return menuState != MenuState::Idle;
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
    readout.title = menuPages[menuPage].name;
    readout.line1 = "let go to open";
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
    }
    break;
  case MenuState::Stats:
    readout.active = true;
    readout.title = "Stats";
    readout.lines = statsLines;
    readout.lineCount = NUM_STATS_LINES;
    break;
  }
  return readout;
}
