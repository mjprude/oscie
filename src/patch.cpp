#include "patch.h"

#include <SD.h>

#include "controls.h"
#include "defaults.h"
#include "looper.h"
#include "synth.h"

constexpr const char *PATCH_DIR = "/patches";
// Values are stored in real units (see ParamDef::toUnits). Version 1 stored normalized 0-1
// values and is no longer read.
constexpr int PATCH_FORMAT_VERSION = 2;

bool sdReady = false;

bool patchesBegin()
{
  sdReady = SD.begin(BUILTIN_SDCARD);
  if (!sdReady)
  {
    Serial.println("No SD card; patches are disabled");
    return false;
  }

  if (!SD.exists(PATCH_DIR))
  {
    SD.mkdir(PATCH_DIR);
  }
  Serial.println("SD card ready");
  return true;
}

bool patchesReady()
{
  return sdReady;
}

void patchDefaults(Patch &patch)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    patch.paramValues[i] = paramDefs[i].defaultValue;
  }
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    patch.controlParam[i] = defaultControlParam[i];
  }
  patch.wave[0] = '\0';
  memcpy(patch.lfoTargets, defaultLfoTargets, sizeof(patch.lfoTargets));
  memcpy(patch.lfoShapes, defaultLfoShapes, sizeof(patch.lfoShapes));
  patch.driveType = DEFAULT_DRIVE_TYPE;
}

void patchSlotName(char *buf, size_t len, int slot)
{
  snprintf(buf, len, "%02d", slot);
}

void patchPath(char *buf, size_t len, const char *name, const char *extension)
{
  snprintf(buf, len, "%s/%s.%s", PATCH_DIR, name, extension);
}

int paramFromKey(const char *key)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (strcmp(paramDefs[i].key, key) == 0)
    {
      return i;
    }
  }
  return -1;
}

int controlFromName(const char *name)
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (strcmp(controlNames[i], name) == 0)
    {
      return i;
    }
  }
  return -1;
}

// Each LFO's prefix for its target keys: "lfo.target1" for LFO 1, which keeps the key from when
// there was only one LFO, and "lfo2.target1" for LFO 2.
const char *const lfoPatchKeys[NUM_LFOS] = {"lfo", "lfo2"};

// Whether key is one of the LFOs' target keys, and if so, whose and which.
bool lfoTargetFromKey(const char *key, int *lfo, int *slot)
{
  for (int i = 0; i < NUM_LFOS; ++i)
  {
    const size_t prefixLength = strlen(lfoPatchKeys[i]);
    if (strncmp(key, lfoPatchKeys[i], prefixLength) == 0 && strncmp(key + prefixLength, ".target", 7) == 0)
    {
      *lfo = i;
      *slot = atoi(key + prefixLength + 7) - 1;
      return *slot >= 0 && *slot < NUM_LFO_TARGETS;
    }
  }
  return false;
}

// Whether key is one of the LFOs' shape keys, "lfo.shape" or "lfo2.shape", and if so, whose.
bool isLfoShapeKey(const char *key, int *lfo)
{
  for (int i = 0; i < NUM_LFOS; ++i)
  {
    const size_t prefixLength = strlen(lfoPatchKeys[i]);
    if (strncmp(key, lfoPatchKeys[i], prefixLength) == 0 && strcmp(key + prefixLength, ".shape") == 0)
    {
      *lfo = i;
      return true;
    }
  }
  return false;
}

bool savePatch(const char *name, const Patch &patch)
{
  if (!sdReady)
  {
    return false;
  }

  char path[40];
  char tempPath[40];
  patchPath(path, sizeof(path), name, "txt");
  patchPath(tempPath, sizeof(tempPath), name, "tmp");

  SD.remove(tempPath);
  File file = SD.open(tempPath, FILE_WRITE);
  if (!file)
  {
    return false;
  }

  file.println("# synth-101 patch");
  file.printf("version=%d\n", PATCH_FORMAT_VERSION);
  if (patch.wave[0] != '\0')
  {
    file.printf("wave=%s\n", patch.wave);
  }
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (!paramDefs[i].inPatches)
    {
      continue;
    }
    file.print(paramDefs[i].key);
    file.print('=');
    file.println(paramDefs[i].toUnits(patch.paramValues[i]), 4);
  }
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    file.printf("knob.%s=%s\n", controlNames[i], paramDefs[patch.controlParam[i]].key);
  }
  for (int lfo = 0; lfo < NUM_LFOS; ++lfo)
  {
    for (int i = 0; i < NUM_LFO_TARGETS; ++i)
    {
      file.printf("%s.target%d=%s\n", lfoPatchKeys[lfo], i + 1, lfoDestDefs[patch.lfoTargets[lfo][i]].key);
    }
    file.printf("%s.shape=%s\n", lfoPatchKeys[lfo], lfoShapeDefs[patch.lfoShapes[lfo]].key);
  }
  file.printf("drive_type=%s\n", driveTypeDefs[patch.driveType].key);
  file.close();

  // FAT can't rename over an existing file.
  SD.remove(path);
  return SD.rename(tempPath, path);
}

bool layoutIsValid(const int layout[NUM_CONTROLS])
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (layout[i] < 0 || layout[i] >= NUM_PARAMS || layout[i] == VOLUME_KNOB_PARAM)
    {
      return false;
    }
    for (int j = i + 1; j < NUM_CONTROLS; ++j)
    {
      if (layout[i] == layout[j])
      {
        return false;
      }
    }
  }
  return true;
}

// Opens the patch, or the temp file a save was interrupted after writing.
File openPatchFile(const char *name)
{
  char path[40];
  patchPath(path, sizeof(path), name, "txt");
  if (SD.exists(path))
  {
    return SD.open(path, FILE_READ);
  }
  patchPath(path, sizeof(path), name, "tmp");
  return SD.open(path, FILE_READ);
}

bool loadPatch(const char *name, Patch &patch)
{
  patchDefaults(patch);
  if (!sdReady)
  {
    return false;
  }

  File file = openPatchFile(name);
  if (!file)
  {
    return false;
  }

  char line[64];
  while (file.available())
  {
    const size_t length = file.readBytesUntil('\n', line, sizeof(line) - 1);
    line[length] = '\0';
    char *end = strchr(line, '\r');
    if (end)
    {
      *end = '\0';
    }

    char *equals = strchr(line, '=');
    if (line[0] == '#' || equals == nullptr)
    {
      continue;
    }
    *equals = '\0';
    const char *key = line;
    const char *value = equals + 1;
    int lfo = 0;
    int slot = 0;

    if (strcmp(key, "version") == 0)
    {
      // Written before any params, so an old file is turned away before it sets anything.
      if (atoi(value) < PATCH_FORMAT_VERSION)
      {
        Serial.printf("%s is an old patch format; not loading it\n", name);
        file.close();
        patchDefaults(patch);
        return false;
      }
    }
    else if (strcmp(key, "wave") == 0)
    {
      strlcpy(patch.wave, value, sizeof(patch.wave));
    }
    else if (strcmp(key, "drive_type") == 0)
    {
      const int type = driveTypeFromKey(value);
      if (type >= 0)
      {
        patch.driveType = type;
      }
    }
    else if (isLfoShapeKey(key, &lfo))
    {
      // "lfo.shape=saw"; anything unknown leaves the default.
      const int shape = lfoShapeFromKey(value);
      if (shape >= 0)
      {
        patch.lfoShapes[lfo] = shape;
      }
    }
    else if (lfoTargetFromKey(key, &lfo, &slot))
    {
      // "lfo.target1=cutoff"; anything unknown means none.
      patch.lfoTargets[lfo][slot] = lfoDestFromKey(value);
    }
    else if (strncmp(key, "knob.", 5) == 0)
    {
      const int control = controlFromName(key + 5);
      if (control >= 0)
      {
        patch.controlParam[control] = paramFromKey(value);
      }
    }
    else
    {
      const int param = paramFromKey(key);
      if (param >= 0 && paramDefs[param].inPatches)
      {
        patch.paramValues[param] = constrain(paramDefs[param].fromUnits(strtof(value, nullptr)), 0.0f, 1.0f);
      }
    }
  }
  file.close();

  if (!layoutIsValid(patch.controlParam))
  {
    for (int i = 0; i < NUM_CONTROLS; ++i)
    {
      patch.controlParam[i] = defaultControlParam[i];
    }
  }
  return true;
}

bool dumpPatch(const char *name, Print &out)
{
  if (!sdReady)
  {
    return false;
  }

  File file = openPatchFile(name);
  if (!file)
  {
    return false;
  }
  while (file.available())
  {
    out.write(file.read());
  }
  file.close();
  return true;
}

void listSavedSlots(bool saved[NUM_PATCH_SLOTS + 1])
{
  for (int i = 0; i <= NUM_PATCH_SLOTS; ++i)
  {
    saved[i] = false;
  }
  if (!sdReady)
  {
    return;
  }

  // Slot files are "NN.txt", or "NN.tmp" if a save was cut short.
  File dir = SD.open(PATCH_DIR);
  while (File entry = dir.openNextFile())
  {
    const char *name = entry.name();
    if (isdigit(name[0]) && isdigit(name[1]) && name[2] == '.')
    {
      const int slot = (name[0] - '0') * 10 + (name[1] - '0');
      if (slot >= 1 && slot <= NUM_PATCH_SLOTS)
      {
        saved[slot] = true;
      }
    }
    entry.close();
  }
  dir.close();
}

void listPatches(Print &out)
{
  if (!sdReady)
  {
    out.println("No SD card");
    return;
  }

  File dir = SD.open(PATCH_DIR);
  while (File entry = dir.openNextFile())
  {
    out.println(entry.name());
    entry.close();
  }
  dir.close();
}

// --- The current sound ---

void capturePatch(Patch &patch)
{
  memcpy(patch.paramValues, paramValues, sizeof(patch.paramValues));
  memcpy(patch.controlParam, controlParam, sizeof(patch.controlParam));
  synthWaveText(patch.wave, sizeof(patch.wave));
  memcpy(patch.lfoTargets, lfoTargets, sizeof(patch.lfoTargets));
  memcpy(patch.lfoShapes, lfoShapes, sizeof(patch.lfoShapes));
  patch.driveType = driveType;
}

// The knobs stay where they are physically, so each one has to pick up its new value.
void applyPatch(const Patch &patch, bool withLayout)
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    if (paramDefs[i].inPatches)
    {
      paramValues[i] = patch.paramValues[i];
    }
  }
  if (withLayout)
  {
    memcpy(controlParam, patch.controlParam, sizeof(controlParam));
  }
  memcpy(lfoTargets, patch.lfoTargets, sizeof(lfoTargets));
  memcpy(lfoShapes, patch.lfoShapes, sizeof(lfoShapes));
  driveType = patch.driveType;
  synthSetWaveText(patch.wave);
  allControlsNeedPickup();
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
         memcmp(a.lfoTargets, b.lfoTargets, sizeof(a.lfoTargets)) != 0 ||
         memcmp(a.lfoShapes, b.lfoShapes, sizeof(a.lfoShapes)) != 0 || a.driveType != b.driveType;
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

// --- Settings ---
// The instrument's own settings, kept apart from the sound, so loading a patch leaves them alone.
// Saved like last_used, once they've stopped changing for a while. A key the file doesn't have
// leaves the setting at its default. Patches from before pitch mode moved here still have a
// pitch_mode line, which loading a patch skips.

constexpr const char *SETTINGS_PATH = "/settings.txt";
constexpr const char *SETTINGS_TEMP_PATH = "/settings.tmp";

struct Settings
{
  int bpm;
  int ledMode;
  bool monoOut;
  bool velocityOn;
  int clockMode;

  bool operator!=(const Settings &other) const
  {
    return bpm != other.bpm || ledMode != other.ledMode || monoOut != other.monoOut ||
           velocityOn != other.velocityOn || clockMode != other.clockMode;
  }
};

const char *const ledModeKeys[NUM_LED_MODES] = {"off", "lfo", "beat"};

Settings currentSettings()
{
  return {bpm, ledMode, monoOut, velocityOn, clockMode};
}

Settings settingsSaved;   // what's on the card
Settings settingsPending; // as of the last change
uint32_t settingsChangedMs = 0;

bool saveSettings(const Settings &settings)
{
  SD.remove(SETTINGS_TEMP_PATH);
  File file = SD.open(SETTINGS_TEMP_PATH, FILE_WRITE);
  if (!file)
  {
    return false;
  }
  file.println("# synth-101 settings");
  file.printf("bpm=%d\n", settings.bpm);
  file.printf("led=%s\n", ledModeKeys[settings.ledMode]);
  file.printf("mono=%s\n", settings.monoOut ? "on" : "off");
  file.printf("velocity=%s\n", settings.velocityOn ? "on" : "off");
  file.printf("clock=%s\n", settings.clockMode == CLOCK_INT ? "int" : "auto");
  file.close();
  SD.remove(SETTINGS_PATH);
  return SD.rename(SETTINGS_TEMP_PATH, SETTINGS_PATH);
}

void restoreSettings()
{
  File file = sdReady ? SD.open(SD.exists(SETTINGS_PATH) ? SETTINGS_PATH : SETTINGS_TEMP_PATH, FILE_READ) : File();
  if (file)
  {
    char line[64];
    while (file.available())
    {
      const size_t length = file.readBytesUntil('\n', line, sizeof(line) - 1);
      line[length] = '\0';
      char *end = strchr(line, '\r');
      if (end)
      {
        *end = '\0';
      }
      char *equals = strchr(line, '=');
      if (line[0] == '#' || equals == nullptr)
      {
        continue;
      }
      *equals = '\0';
      const char *key = line;
      const char *value = equals + 1;

      if (strcmp(key, "bpm") == 0)
      {
        bpm = constrain(atoi(value), MIN_BPM, MAX_BPM);
      }
      else if (strcmp(key, "led") == 0)
      {
        for (int mode = 0; mode < NUM_LED_MODES; ++mode)
        {
          if (strcmp(value, ledModeKeys[mode]) == 0)
          {
            ledMode = mode;
          }
        }
      }
      else if (strcmp(key, "mono") == 0)
      {
        monoOut = strcmp(value, "on") == 0;
      }
      else if (strcmp(key, "velocity") == 0)
      {
        velocityOn = strcmp(value, "on") == 0;
      }
      else if (strcmp(key, "clock") == 0)
      {
        clockMode = strcmp(value, "int") == 0 ? CLOCK_INT : CLOCK_AUTO;
      }
    }
    file.close();
    Serial.println("Restored settings");
  }
  settingsSaved = currentSettings();
  settingsPending = settingsSaved;
}

void updateSettings()
{
  static uint32_t lastCheckMs = 0;
  const uint32_t now = millis();
  if (!sdReady || now - lastCheckMs < LAST_USED_CHECK_MS)
  {
    return;
  }
  lastCheckMs = now;

  const Settings current = currentSettings();
  if (current != settingsPending)
  {
    settingsPending = current;
    settingsChangedMs = now;
  }
  else if (now - settingsChangedMs >= LAST_USED_SAVE_DELAY_MS && current != settingsSaved)
  {
    if (saveSettings(current))
    {
      settingsSaved = current;
      Serial.println("Saved settings");
    }
    else
    {
      settingsChangedMs = now; // try again after another delay
      Serial.println("Saving settings failed");
    }
  }
}
