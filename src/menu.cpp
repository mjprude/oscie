#include "menu.h"

#include "params.h"
#include "patch.h"

enum class MenuState
{
  Idle,
  Holding,      // button down, waiting for a knob to move, the encoder to turn, or a release
  ChoosingPage, // button down and encoder turned: choosing a page to open on release
  List,         // a list screen: turn to choose, tap to act
  Message,      // a result, briefly, then back to Idle
};

constexpr uint32_t MENU_HOLD_MS = 300;      // a press longer than this is a hold, not a tap
constexpr uint32_t MENU_TIMEOUT_MS = 30000; // menus close after this long without input
constexpr uint32_t MENU_MESSAGE_MS = 1000;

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

// While assigning, the knob being assigned. It's held back from its param, and needs pickup once
// the menu closes.
int listHeldControl = -1;
// While assigning, the release that ends the picking hold doesn't count as a tap.
bool listIgnoreRelease = false;

void beginList(const char *title, void (*onTap)(int value))
{
  listTitle = title;
  listOnTap = onTap;
  listCount = 0;
  listSelected = 0;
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

void showMessage(const char *title, const char *line)
{
  strlcpy(messageTitle, title, sizeof(messageTitle));
  strlcpy(messageLine, line, sizeof(messageLine));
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

enum PatchAction
{
  PATCH_LOAD,
  PATCH_SAVE,
};

constexpr int PATCH_INIT = 0; // the Init item in the Load list; slots are 1 up

PatchAction patchAction = PATCH_LOAD;
bool patchSlotSaved[NUM_PATCH_SLOTS + 1];
int currentPatchSlot = 0; // the last slot loaded or saved, 0 for none

void showPatchSlots(PatchAction action);

void onPatchActionTap(int action)
{
  if (action == LIST_BACK)
  {
    closeMenu();
  }
  else
  {
    showPatchSlots(static_cast<PatchAction>(action));
  }
}

void showPatchActions()
{
  beginList("Patches", onPatchActionTap);
  addListItem("Load", PATCH_LOAD);
  addListItem("Save", PATCH_SAVE);
  addListItem("Back", LIST_BACK);
  showList();
}

void loadPatchSlot(int slot)
{
  Patch patch;
  char line[24];
  if (slot == PATCH_INIT)
  {
    patchDefaults(patch);
    strlcpy(line, "Init", sizeof(line));
  }
  else
  {
    char name[16];
    patchSlotName(name, sizeof(name), slot);
    snprintf(line, sizeof(line), "Slot %02d", slot);
    if (!loadPatch(name, patch))
    {
      showMessage("Failed", line);
      return;
    }
  }
  applyPatch(patch);
  currentPatchSlot = slot;
  showMessage("Loaded", line);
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
    showPatchSlots(PATCH_SAVE);
  }
  else
  {
    savePatchSlot(slot);
  }
}

void showPatchConfirm(int slot)
{
  static char replaceLabel[12];
  snprintf(replaceLabel, sizeof(replaceLabel), "Replace %02d", slot);
  beginList("Replace?", onReplaceTap);
  addListItem("Cancel", LIST_BACK);
  addListItem(replaceLabel, slot);
  showList();
}

void onPatchSlotTap(int slot)
{
  if (slot == LIST_BACK)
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

// Load lists Init and the saved slots; Save lists every slot, marking the saved ones. Both open on
// the current patch's slot if it's in the list.
void showPatchSlots(PatchAction action)
{
  static char labels[NUM_PATCH_SLOTS + 1][12];
  patchAction = action;
  listSavedSlots(patchSlotSaved);

  beginList(action == PATCH_LOAD ? "Load" : "Save", onPatchSlotTap);
  addListItem("Back", LIST_BACK);
  if (action == PATCH_LOAD)
  {
    addListItem("Init", PATCH_INIT);
  }
  listSelected = 1;

  for (int slot = 1; slot <= NUM_PATCH_SLOTS; ++slot)
  {
    if (action == PATCH_LOAD && !patchSlotSaved[slot])
    {
      continue;
    }
    snprintf(labels[slot], sizeof(labels[slot]), (action == PATCH_SAVE && patchSlotSaved[slot]) ? "%02d saved" : "%02d",
             slot);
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
    showPatchActions();
  }
  else
  {
    showMessage("No SD", "card");
  }
}

// --- LFO page ---

char lfoTargetNames[NUM_LFO_TARGETS][12]; // "Target 1"
int lfoPickSlot = 0;

void showLfoTargets(int selectSlot);

void onLfoPickTap(int dest)
{
  lfoTargets[lfoPickSlot] = dest;
  showLfoTargets(lfoPickSlot);
}

// Every destination, None first, opening on the slot's current one.
void showLfoTargetPick(int slot)
{
  lfoPickSlot = slot;
  beginList(lfoTargetNames[slot], onLfoPickTap);
  for (int dest = 0; dest < NUM_LFO_DESTS; ++dest)
  {
    const int item = addListItem(lfoDestDefs[dest].name, dest);
    if (dest == lfoTargets[slot])
    {
      listSelected = item;
    }
  }
  showList();
}

void onLfoTargetTap(int slot)
{
  if (slot == LIST_BACK)
  {
    closeMenu();
  }
  else
  {
    showLfoTargetPick(slot);
  }
}

// Each target's destination under its own heading, then Back.
void showLfoTargets(int selectSlot)
{
  beginList("LFO", onLfoTargetTap);
  for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
  {
    snprintf(lfoTargetNames[slot], sizeof(lfoTargetNames[slot]), "Target %d", slot + 1);
    addListItem(lfoTargetNames[slot], LIST_BACK, true);
    const int item = addListItem(lfoDestDefs[lfoTargets[slot]].name, slot);
    if (slot == selectSlot)
    {
      listSelected = item;
    }
  }
  addListItem("Back", LIST_BACK);
  showList();
}

void openLfoPage()
{
  showLfoTargets(0);
}

// --- Pages ---

struct MenuPage
{
  const char *name;
  void (*open)();
};

const MenuPage menuPages[] = {
    {"Patches", openPatchesPage},
    {"LFO", openLfoPage},
};

constexpr int NUM_MENU_PAGES = sizeof(menuPages) / sizeof(menuPages[0]);
int menuPage = 0;

// --- Input ---

bool updateMenu(const ControlsInput &input)
{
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

    if (tapped && !listIgnoreRelease)
    {
      listOnTap(listValues[listSelected]);
    }
    else if (input.button != ButtonEvent::None)
    {
      listIgnoreRelease = listIgnoreRelease && !tapped;
      menuChangedMs = millis();
    }
    else if (millis() - menuChangedMs >= MENU_TIMEOUT_MS)
    {
      closeMenu();
    }
    return false;

  case MenuState::Message:
    if (millis() - menuChangedMs >= MENU_MESSAGE_MS)
    {
      closeMenu();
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
    readout.title = messageTitle;
    readout.line1 = messageLine;
    break;
  }
  return readout;
}
